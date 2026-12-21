#!/usr/bin/env python3
"""ES2M 最新 master 世界區域覆蓋率閘門。

驗證 source mirror 的全部 d/ 區域與共享資料目錄都已出現在 Runtime。
專用區域仍先走既有安全導入器；其餘缺檔由通用 master overlay 補入。
既有 Original／KING 同名內容保留，差異另由完整 overlay audit 記錄。
"""
from __future__ import annotations

import argparse
from pathlib import Path

SPECIAL_HANDLERS = {
    "lee": "scripts/import_es2m_world_zones_safe.py",
    "oldpine": "scripts/import_es2m_world_zones_safe.py",
    "wutang": "scripts/import_es2m_world_zones_safe.py",
    "snow": "scripts/import_es2m_snow_rooms_safe.py",
}
SHARED_DIRS = {"npc", "obj"}
GENERIC_HANDLER = "scripts/import_es2m_master_missing_files.py"


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--snapshot", type=Path, required=True,
                        help="最新 ES2M master source mirror mudlib")
    parser.add_argument("--runtime", type=Path, required=True,
                        help="Neolith Runtime mudlib")
    args = parser.parse_args()

    root = args.snapshot.resolve() / "d"
    runtime_root = args.runtime.resolve() / "d"
    if not root.is_dir():
        raise SystemExit("ES2M_WORLD_COVERAGE_FAIL: source mirror d/ missing")
    if not runtime_root.is_dir():
        raise SystemExit("ES2M_WORLD_COVERAGE_FAIL: runtime d/ missing")

    source_dirs = sorted(p for p in root.iterdir() if p.is_dir())
    zones = [p for p in source_dirs if p.name not in SHARED_DIRS]
    shared = [p for p in source_dirs if p.name in SHARED_DIRS]
    missing_dirs = [p.name for p in source_dirs if not (runtime_root / p.name).is_dir()]
    missing_files = [
        str(p.relative_to(args.snapshot.resolve()))
        for p in root.rglob("*") if p.is_file()
        and not (runtime_root / p.relative_to(root)).is_file()
    ]

    print("ES2M_WORLD_COVERAGE")
    print(f"zones={','.join(p.name for p in zones)}")
    print(f"shared_dirs={','.join(p.name for p in shared)}")
    print(f"runtime_zone_dirs={len([p for p in zones if (runtime_root / p.name).is_dir()])}")
    print(f"missing_dirs={len(missing_dirs)} missing_files={len(missing_files)}")

    if missing_dirs:
        raise SystemExit("ES2M_WORLD_COVERAGE_FAIL: missing runtime directories: " +
                         ", ".join(missing_dirs))
    if missing_files:
        raise SystemExit("ES2M_WORLD_COVERAGE_FAIL: missing runtime files: " +
                         ", ".join(missing_files[:50]))

    for zone in zones:
        files = list((zone).rglob("*.c"))
        if not files:
            raise SystemExit(
                f"ES2M_WORLD_COVERAGE_FAIL: zone has no LPC source: {zone.name}"
            )
        handler = SPECIAL_HANDLERS.get(zone.name, GENERIC_HANDLER)
        print(f"{zone.name}: files={len(files)} handler={handler}")

    for shared_dir in shared:
        files = list(shared_dir.rglob("*"))
        file_count = sum(1 for p in files if p.is_file())
        print(f"shared/{shared_dir.name}: files={file_count} handler={GENERIC_HANDLER}")

    print("ES2M_WORLD_COVERAGE_STATIC_PASS")


if __name__ == "__main__":
    main()
