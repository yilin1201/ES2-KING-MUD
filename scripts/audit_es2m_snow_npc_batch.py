#!/usr/bin/env python3
"""ES2M Snow NPC batch gate: 最新 master 優先，歷史封存只補 master 已移除的 NPC。"""
import argparse
import json
import re
from pathlib import Path

NPCS = ("alchemist", "child", "foreman", "gammer", "garrison",
        "girl", "guard", "herbalist", "innkeeper", "junkman")
ROOT = Path(__file__).resolve().parents[1]
SNAPSHOT = ROOT / "es2m_snapshot/mudlib"


def audit(snapshot: Path, runtime: Path, archive: Path | None = None):
    records = []
    source_roots = [snapshot] + ([archive] if archive is not None else [])
    for name in NPCS:
        rel = Path("d/snow/npc") / (name + ".c")
        latest_src, dst = snapshot / rel, runtime / rel
        source = latest_src if latest_src.is_file() else (
            archive / rel if archive is not None and (archive / rel).is_file() else None)
        source_kind = ("LATEST_ES2M_MASTER" if source == latest_src else
                       "ARCHIVED_ES2M_FALLBACK" if source is not None else "MISSING")
        row = {"npc": name, "source": str(rel), "source_present": source is not None,
               "source_kind": source_kind, "runtime_present": dst.is_file(),
               "missing_dependencies": [], "staged_dependencies": [],
               "decision": "BLOCKED"}
        if source is not None:
            code = source.read_text(encoding="utf-8")
            # Only literal dependencies can be proved by this audit.
            local = re.findall(r'__DIR__\s*"([^"]+)"', code)
            absolute = re.findall(r'(?<![\w/])"(/(?:obj|d|custom)/[\w/]+)"', code)
            deps = set()
            for item in local:
                candidate = rel.parent / item
                if not item.startswith("../"):
                    if any((root / (str(candidate) + ".c")).is_file() or
                           (runtime / (str(candidate) + ".c")).is_file()
                           for root in source_roots):
                        deps.add(Path(str(candidate) + ".c"))
                    elif any((root / candidate).is_dir() for root in source_roots) or (runtime / candidate).is_dir():
                        continue
                    else:
                        deps.add(Path(str(candidate) + ".c"))
            for item in absolute:
                deps.add(Path(item.lstrip("/") + ".c"))
            row["missing_dependencies"] = sorted(
                str(p) for p in deps if not (runtime / p).is_file()
                and not any((root / p).is_file() for root in source_roots)
            )
            row["staged_dependencies"] = sorted(
                str(p) for p in deps if not (runtime / p).is_file()
                and any((root / p).is_file() for root in source_roots)
            )
            row["literal_dependencies"] = sorted(str(p) for p in deps)
            row["decision"] = ("DEPENDENCY_REVIEW" if row["missing_dependencies"] else
                               "REVIEW_EXISTING" if dst.is_file() else
                               "STAGED_DEPENDENCIES" if row["staged_dependencies"] else
                               "SOURCE_PRESENT_RUNTIME_ABSENT")
        records.append(row)
    return {"status": "STATIC_INVENTORY_ONLY_NOT_RUNTIME_PASS",
            "npc_count": len(NPCS), "records": records}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--snapshot", type=Path, default=SNAPSHOT,
                        help="最新 ES2M master source mirror")
    parser.add_argument("--archive", type=Path,
                        help="最新 master 缺檔時使用的歷史 ES2M 封存快照")
    parser.add_argument("--runtime", type=Path, required=True)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if not args.runtime.is_dir():
        parser.error("runtime mudlib directory must exist")
    result = audit(args.snapshot, args.runtime, args.archive)
    data = json.dumps(result, ensure_ascii=False, indent=2) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(data, encoding="utf-8")
    print(data)
    if any(not row["source_present"] for row in result["records"]):
        raise SystemExit("ES2M_SNOW_NPC_SOURCE_INCOMPLETE")


if __name__ == "__main__":
    main()
