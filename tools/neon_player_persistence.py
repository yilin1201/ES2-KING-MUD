#!/usr/bin/env python3
"""將 MUDLIB 玩家存檔以 gzip tar 快照保存至 Neon。

重要安全規則：
- 啟動時只在本機尚無玩家 .o 存檔時還原，絕不覆蓋既有玩家存檔。
- 只讀取／寫入既有 public.es2_persistence_snapshots 資料表，不執行 DDL。
- 上傳前確認快照含有 user/login 存檔；空資料不得覆蓋 Neon 正式快照。
- tar 解壓時拒絕絕對路徑、..、符號連結及特殊檔案。
"""
from __future__ import annotations

import argparse
import hashlib
import io
import os
import shutil
import signal
import tarfile
import tempfile
import time
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[1]
MUDLIB = ROOT / "source" / "upstream" / "mudlib"
DATA_DIR = MUDLIB / "data"
SLOT = os.environ.get("ES2_PERSISTENCE_SLOT", "production")
INTERVAL = max(30, int(os.environ.get("ES2_PERSISTENCE_INTERVAL_SECONDS", "60")))
STOPPING = False


def log(message: str) -> None:
    print(f"[neon-player-persistence] {message}", flush=True)


def player_save_files(data_dir: Path):
    """只列出角色本體與登入連結存檔，不輸出任何玩家 ID。"""
    for category in ("user", "login"):
        root = data_dir / category
        if root.is_dir():
            yield from root.glob("*/*.o")


def has_player_saves(data_dir: Path) -> bool:
    return any(p.is_file() and p.stat().st_size > 0 for p in player_save_files(data_dir))


def _tar_filter(member: tarfile.TarInfo):
    # 玩家資料不應包含連結或特殊裝置；暫存檔可能是尚未完成的存檔。
    if member.issym() or member.islnk() or member.isdev():
        return None
    if member.isfile() and (".tmp" in Path(member.name).name):
        return None
    return member


def build_archive(data_dir: Path) -> bytes:
    """建立以 data/ 為根目錄的 gzip tar；不追蹤符號連結。"""
    if not data_dir.is_dir():
        raise RuntimeError(f"玩家資料目錄不存在：{data_dir}")
    buffer = io.BytesIO()
    with tarfile.open(fileobj=buffer, mode="w:gz", compresslevel=6) as archive:
        archive.add(data_dir, arcname="data", recursive=True, filter=_tar_filter)
    return buffer.getvalue()


def _validate_members(members: list[tarfile.TarInfo]) -> None:
    if not members:
        raise RuntimeError("Neon 快照是空的，拒絕還原")
    for member in members:
        name = PurePosixPath(member.name)
        if name.is_absolute() or ".." in name.parts:
            raise RuntimeError("Neon 快照含不安全路徑，拒絕還原")
        if not name.parts or name.parts[0] != "data":
            raise RuntimeError("Neon 快照不是 data/ 根目錄格式，拒絕還原")
        if member.issym() or member.islnk() or member.isdev():
            raise RuntimeError("Neon 快照含連結或特殊檔案，拒絕還原")
        if not (member.isdir() or member.isfile()):
            raise RuntimeError("Neon 快照含不支援的檔案型態，拒絕還原")


def restore_archive(archive_bytes: bytes, data_dir: Path) -> bool:
    """只在本機沒有任何玩家 .o 存檔時，還原 user/login/mail。"""
    if has_player_saves(data_dir):
        log("本機已有玩家存檔，跳過 Neon 還原以避免覆蓋")
        return False

    data_dir.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="es2-neon-restore-") as temp:
        staging = Path(temp)
        with tarfile.open(fileobj=io.BytesIO(archive_bytes), mode="r:gz") as archive:
            members = archive.getmembers()
            _validate_members(members)
            archive.extractall(path=staging, members=members, filter="data")

        staged_data = staging / "data"
        if not staged_data.is_dir() or not has_player_saves(staged_data):
            raise RuntimeError("Neon 快照內找不到有效玩家存檔，拒絕還原")

        # 只還原玩家資料相關目錄；不以舊快照覆蓋 board 等其他執行期資料。
        for category in ("user", "login", "mail"):
            source = staged_data / category
            if source.is_dir():
                shutil.copytree(source, data_dir / category, dirs_exist_ok=True, copy_function=shutil.copy2)

    if not has_player_saves(data_dir):
        raise RuntimeError("Neon 還原後仍找不到玩家存檔")
    log("Neon 玩家存檔還原完成")
    return True


def db_connect():
    dsn = os.environ.get("DATABASE_URL", "").strip()
    if not dsn:
        raise RuntimeError("Render 未設定 DATABASE_URL；為避免無持久化保護而啟動，停止服務")
    import psycopg2  # Docker image installs Ubuntu's python3-psycopg2 package.
    return psycopg2.connect(dsn, connect_timeout=10)


def fetch_snapshot() -> bytes | None:
    with db_connect() as connection:
        with connection.cursor() as cursor:
            cursor.execute(
                "SELECT archive, checksum, size_bytes "
                "FROM public.es2_persistence_snapshots WHERE slot = %s",
                (SLOT,),
            )
            row = cursor.fetchone()
    if row is None:
        log(f"Neon slot={SLOT} 尚無快照；不建立空快照")
        return None
    archive_bytes = bytes(row[0])
    checksum = hashlib.sha256(archive_bytes).hexdigest()
    if checksum != row[1] or len(archive_bytes) != int(row[2]):
        raise RuntimeError("Neon 玩家快照 checksum／size_bytes 驗證失敗，拒絕還原")
    return archive_bytes


def restore_from_neon() -> None:
    if has_player_saves(DATA_DIR):
        log("偵測到本機既有玩家存檔，不讀取舊快照")
        return

    last_error = None
    archive_bytes = None
    for attempt in range(1, 31):
        try:
            archive_bytes = fetch_snapshot()
            break
        except Exception as error:
            last_error = error
            log(f"Neon 連線／讀取重試 {attempt}/30：{error}")
            time.sleep(2)
    if archive_bytes is None:
        if last_error:
            raise RuntimeError(f"Neon 快照讀取失敗：{last_error}") from last_error
        return
    restore_archive(archive_bytes, DATA_DIR)


def write_snapshot(archive_bytes: bytes) -> None:
    import psycopg2
    checksum = hashlib.sha256(archive_bytes).hexdigest()
    with db_connect() as connection:
        with connection.cursor() as cursor:
            cursor.execute(
                """
                INSERT INTO public.es2_persistence_snapshots
                    (slot, archive, checksum, size_bytes, updated_at)
                VALUES (%s, %s, %s, %s, NOW())
                ON CONFLICT (slot) DO UPDATE SET
                    archive = EXCLUDED.archive,
                    checksum = EXCLUDED.checksum,
                    size_bytes = EXCLUDED.size_bytes,
                    updated_at = NOW()
                """,
                (SLOT, psycopg2.Binary(archive_bytes), checksum, len(archive_bytes)),
            )


def snapshot_once() -> bool:
    if not has_player_saves(DATA_DIR):
        log("沒有可用 user/login 玩家存檔；保留 Neon 既有快照不變")
        return False
    archive_bytes = build_archive(DATA_DIR)
    checksum = hashlib.sha256(archive_bytes).hexdigest()
    write_snapshot(archive_bytes)
    log(f"玩家存檔快照已寫入 Neon：{len(archive_bytes)} bytes，sha256={checksum[:16]}…")
    return True


def on_signal(_signum, _frame):
    global STOPPING
    STOPPING = True


def sync_loop() -> None:
    signal.signal(signal.SIGTERM, on_signal)
    signal.signal(signal.SIGINT, on_signal)
    while not STOPPING:
        try:
            snapshot_once()
        except Exception as error:
            # 暫時性資料庫故障不讓遊戲中斷；下個週期重試。
            log(f"快照同步失敗，保留本機存檔並稍後重試：{error}")
        for _ in range(INTERVAL):
            if STOPPING:
                break
            time.sleep(1)
    # entrypoint 會先停止 Neolith，再送 SIGTERM 給本程序，最後快照不會與遊戲寫檔競爭。
    try:
        snapshot_once()
    except Exception as error:
        log(f"關機最後快照失敗：{error}")
    log("持久化程序已停止")


def main() -> int:
    parser = argparse.ArgumentParser(description="ES2-KING Neon 玩家存檔持久化")
    parser.add_argument("mode", choices=("restore", "sync"))
    args = parser.parse_args()
    if args.mode == "restore":
        restore_from_neon()
        return 0
    sync_loop()
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as error:
        log(f"FATAL：{error}")
        raise SystemExit(1)
