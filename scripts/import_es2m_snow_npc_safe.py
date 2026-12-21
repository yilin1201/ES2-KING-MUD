#!/usr/bin/env python3
"""ES2M 雪亭 NPC 缺檔保守導入：最新 master 優先，封存只補 master 已移除 NPC。"""
import argparse
import json
import shutil
from pathlib import Path
from audit_es2m_snow_npc_batch import NPCS, audit


def stage(snapshot: Path, runtime: Path, archive: Path | None = None):
    review = audit(snapshot, runtime, archive)
    result = {"staged": [], "preserved_existing": [], "dependency_review": [],
              "archived_fallback": [],
              "status": "FILE_STAGE_ONLY_NOT_GAMEPLAY_PASS"}
    for row in review["records"]:
        rel = Path(row["source"])
        latest = snapshot / rel
        source = latest if latest.is_file() else (
            archive / rel if archive is not None and (archive / rel).is_file() else None)
        target = runtime / rel
        if source is None:
            raise FileNotFoundError(str(latest))
        source_kind = row.get("source_kind", "LATEST_ES2M_MASTER")
        if target.exists():
            result["preserved_existing"].append(str(rel))
        elif row["missing_dependencies"] or row["staged_dependencies"]:
            result["dependency_review"].append({
                "file": str(rel),
                "source_kind": source_kind,
                "missing": row["missing_dependencies"],
                "staged_dependencies": row["staged_dependencies"]})
        else:
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, target)
            if source_kind == "ARCHIVED_ES2M_FALLBACK":
                result["archived_fallback"].append(str(rel))
            else:
                result["staged"].append(str(rel))
    return result


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--snapshot", required=True, type=Path,
                   help="最新 ES2M master source mirror")
    p.add_argument("--archive", type=Path,
                   help="最新 master 缺檔時使用的歷史 ES2M 封存快照")
    p.add_argument("--runtime", required=True, type=Path)
    p.add_argument("--output", required=True, type=Path)
    a = p.parse_args()
    result = stage(a.snapshot, a.runtime, a.archive)
    a.output.parent.mkdir(parents=True, exist_ok=True)
    a.output.write_text(json.dumps(result, ensure_ascii=False, indent=2)+"\n")
    print("ES2M_SNOW_NPC_SAFE_STAGE", json.dumps({
        k: len(v) for k,v in result.items() if isinstance(v,list)},ensure_ascii=False))


if __name__ == "__main__":
    main()
