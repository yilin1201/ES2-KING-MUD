#!/usr/bin/env python3
"""將最新 ES2M master mudlib 中 Runtime 缺少的檔案安全補入；絕不覆蓋既有檔案。"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
from pathlib import Path


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def sync_missing_files(source: Path, runtime: Path) -> dict:
    if not source.is_dir():
        raise FileNotFoundError(f"ES2M_MASTER_SOURCE_MISSING: {source}")
    if not runtime.is_dir():
        raise FileNotFoundError(f"ES2M_RUNTIME_MISSING: {runtime}")

    report = {
        "status": "ES2M_MASTER_MISSING_FILES_SYNC_PASS",
        "source_file_count": 0,
        "copied_new_count": 0,
        "already_matching_count": 0,
        "preserved_conflict_count": 0,
        "copied_new": [],
        "preserved_conflicts": [],
    }

    for src in sorted(p for p in source.rglob("*") if p.is_file()):
        rel = src.relative_to(source)
        dst = runtime / rel
        report["source_file_count"] += 1

        if not dst.exists():
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, dst)
            report["copied_new_count"] += 1
            report["copied_new"].append(str(rel))
            continue

        source_hash = sha256(src)
        runtime_hash = sha256(dst)
        if source_hash == runtime_hash:
            report["already_matching_count"] += 1
        else:
            # Original ES2 與 KING 自訂內容不可被無聲覆蓋；列出差異供後續三方整合。
            report["preserved_conflict_count"] += 1
            report["preserved_conflicts"].append({
                "path": str(rel),
                "source_sha256": source_hash,
                "runtime_sha256": runtime_hash,
            })

    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True,
                        help="es2m_source_mirror/mudlib：最新 ES2M master")
    parser.add_argument("--runtime", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()

    result = sync_missing_files(args.source, args.runtime)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n",
                           encoding="utf-8")
    print("ES2M_MASTER_RUNTIME_OVERLAY",
          json.dumps({k: result[k] for k in (
              "source_file_count", "copied_new_count",
              "already_matching_count", "preserved_conflict_count")},
              ensure_ascii=False))
    print("ES2M_MASTER_RUNTIME_OVERLAY_PASS: missing files copied; existing files preserved")


if __name__ == "__main__":
    main()
