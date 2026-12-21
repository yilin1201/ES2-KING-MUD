#!/usr/bin/env python3
"""ES2M 雪亭工頭與木箱：優先採最新 master，僅對 master 缺檔使用明確標記的歷史封存來源。"""
import argparse
import hashlib
import shutil
from pathlib import Path

PAIRS = (
    ("d/snow/npc/obj/crate.c", "ES2M crate／木箱"),
    ("d/snow/npc/foreman.c", "ES2M foreman／工頭"),
)

def import_foreman(snapshot: Path, runtime: Path, archive: Path | None = None):
    # 先完成整組來源檢查，避免複製到一半才發現缺檔。
    selected = {}
    for rel, _ in PAIRS:
        latest = snapshot / rel
        archived = archive / rel if archive is not None else None
        if latest.is_file():
            selected[rel] = (latest, "LATEST_ES2M_MASTER")
        elif archived is not None and archived.is_file():
            selected[rel] = (archived, "ARCHIVED_ES2M_FALLBACK")
        else:
            raise FileNotFoundError(f"ES2M_FOREMAN_SOURCE_MISSING: {rel}")

    # 保守策略：如果 Runtime 已有同名物件或 NPC，絕不覆蓋。
    result = []
    for rel, label in PAIRS:
        source, source_kind = selected[rel]
        target = runtime / rel
        if target.exists():
            source_hash = hashlib.sha256(source.read_bytes()).hexdigest()
            runtime_hash = hashlib.sha256(target.read_bytes()).hexdigest()
            state = "IDENTICAL" if source_hash == runtime_hash else "DIFF_REVIEW"
            result.append(
                f"ES2M_FOREMAN_{state}[{source_kind}]: {rel} "
                f"source_sha256={source_hash} runtime_sha256={runtime_hash}")
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)
        result.append(f"ES2M_FOREMAN_STAGED[{source_kind}]: {rel} ({label})")
    return result

if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--snapshot", type=Path, required=True,
                   help="最新 ES2M master source mirror")
    p.add_argument("--archive", type=Path,
                   help="僅在最新 master 缺檔時使用的歷史 ES2M 封存快照")
    p.add_argument("--runtime", type=Path, required=True)
    a = p.parse_args()
    if not a.runtime.is_dir():
        p.error("Runtime mudlib must exist")
    for message in import_foreman(a.snapshot, a.runtime, a.archive):
        print(message)
    print("ES2M_FOREMAN_FILE_GATE_PASS: latest master preferred; archived fallback explicit; existing runtime preserved; gameplay NOT verified")
