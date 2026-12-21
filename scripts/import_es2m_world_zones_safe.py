#!/usr/bin/env python3
"""Safely stage ES2M world zones: latest master first, archived fallback only for removed files.

Evidence-first rules:
- Never overwrite a Runtime file with different bytes unless it is proven identical
  to the pinned Original baseline.
- Prefer the latest ES2M master source mirror.
- Use the frozen ES2M archive only when a file is absent from latest master.
- Follow literal LPC file references and require their targets to exist in
  latest master, archive, or Runtime.
- External/unknown dynamic references are reported, not invented.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import posixpath
import shutil
from pathlib import Path

ZONE_DIRS = (Path("d/lee"), Path("d/oldpine"), Path("d/wutang"))

# 已知存在於 KING Runtime 的同名覆蓋：只保留現有版本並記錄雙方 SHA256。
PRESERVE_EXISTING_CONFLICTS = {
    Path("d/lee/creek.c"), Path("d/lee/pawnshop.c"), Path("d/lee/square_c.c"),
    Path("d/lee/square_s.c"), Path("d/lee/watermelon_n1.c"), Path("d/lee/watermelon_s3.c"),
    Path("d/lee/wroad3.c"), Path("d/lee/square_w.c"),
    Path("d/oldpine/npc/kao_shen.c"), Path("d/oldpine/npc/squirrel.c"),
    Path("d/lee/npc/li_ban_xian.c"), Path("d/lee/obj/heaven_dew.c"),
    Path("d/wutang/npc/apprentice.c"), Path("d/wutang/npc/guard.c"),
    Path("d/wutang/npc/guo_boo.c"), Path("d/wutang/npc/huang.c"),
    Path("d/wutang/npc/young_man.c"),
    Path("d/lee/obj/brow_staff.c"), Path("d/lee/obj/flour.c"),
    Path("d/lee/obj/salt.c"), Path("d/lee/obj/sugar.c"),
    Path("d/lee/obj/waterskin.c"), Path("d/wutang/npc/may_yin_fong.c"),
}

LITERAL_LOCAL = __import__("re").compile(r'__DIR__\s*"([^"]+)"')
LITERAL_ABSOLUTE = __import__("re").compile(r'"(/(?:d|custom|obj)/[^"\s]+)')


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def normalize_target(source_rel: Path, raw: str) -> Path | None:
    raw = raw.strip()
    if not raw or raw.endswith("/"):
        return None
    rel = Path(raw.lstrip("/")) if raw.startswith("/") else source_rel.parent / raw
    if rel.suffix == "":
        rel = rel.with_suffix(".c")
    rel = Path(*posixpath.normpath(rel.as_posix()).split("/"))
    if rel.is_absolute() or any(part == ".." for part in rel.parts):
        return None
    return rel


def source_for(rel: Path, snapshot: Path, archive: Path | None):
    latest = snapshot / rel
    if latest.is_file():
        return latest, "LATEST_ES2M_MASTER"
    if archive is not None and (archive / rel).is_file():
        return archive / rel, "ARCHIVED_ES2M_FALLBACK"
    return None, "MISSING"


def literal_dependencies(rel: Path, code: str) -> set[Path]:
    deps: set[Path] = set()
    for raw in LITERAL_LOCAL.findall(code):
        target = normalize_target(rel, raw)
        if target:
            deps.add(target)
    for raw in LITERAL_ABSOLUTE.findall(code):
        target = normalize_target(rel, raw)
        if target:
            deps.add(target)
    return deps


def seed_files(snapshot: Path, zones: tuple[Path, ...], archive: Path | None) -> set[Path]:
    result: set[Path] = set()
    for zone in zones:
        latest_root = snapshot / zone
        archive_root = archive / zone if archive is not None else None
        if not latest_root.is_dir() and (archive_root is None or not archive_root.is_dir()):
            raise FileNotFoundError(f"ES2M zone missing from master and archive: {zone}")
        for root in (latest_root, archive_root):
            if root is None or not root.is_dir():
                continue
            for path in root.rglob("*.c"):
                rel = path.relative_to(snapshot if root == latest_root else archive)
                selected, _ = source_for(rel, snapshot, archive)
                if selected is not None:
                    result.add(rel)
    return result


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--snapshot", type=Path, required=True,
                        help="最新 ES2M master source mirror mudlib")
    parser.add_argument("--archive", type=Path,
                        help="最新 master 缺檔時使用的歷史 ES2M 封存快照")
    parser.add_argument("--runtime", type=Path, required=True)
    parser.add_argument("--base", type=Path, help="Pinned Original ES2 mudlib baseline")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--zones", nargs="+", default=[str(p) for p in ZONE_DIRS])
    args = parser.parse_args()

    snapshot = args.snapshot.resolve()
    archive = args.archive.resolve() if args.archive else None
    runtime = args.runtime.resolve()
    base = args.base.resolve() if args.base else None
    zones = tuple(Path(z) for z in args.zones)

    queue = list(sorted(seed_files(snapshot, zones, archive)))
    planned: set[Path] = set(queue)
    result = {
        "status": "FILE_STAGE_ONLY_NOT_GAMEPLAY_PASS",
        "zones": [str(z) for z in zones],
        "staged": [], "identical": [], "conflicts_review": [],
        "preserved_existing": [], "replaced_original": [],
        "archived_fallback": [], "resolved_dependencies": [],
        "unresolved_dependencies": [],
    }

    while queue:
        rel = queue.pop(0)
        src, source_kind = source_for(rel, snapshot, archive)
        dst = runtime / rel
        if src is None:
            result["unresolved_dependencies"].append(
                {"source": str(rel), "target": str(rel), "reason": "master_and_archive_missing"})
            continue

        if dst.is_file():
            source_sha, runtime_sha = sha256(src), sha256(dst)
            if source_sha == runtime_sha:
                result["identical"].append(str(rel))
            elif rel in PRESERVE_EXISTING_CONFLICTS:
                result["preserved_existing"].append({
                    "path": str(rel), "source_kind": source_kind,
                    "source_sha256": source_sha, "runtime_sha256": runtime_sha,
                    "status": "PRESERVED_KING_OVERLAY_NOT_GAMEPLAY_PASS"})
            elif base is not None and (base / rel).is_file():
                base_sha = sha256(base / rel)
                if runtime_sha == base_sha:
                    result["replaced_original"].append({
                        "path": str(rel), "base_sha256": base_sha,
                        "source_sha256": source_sha, "runtime_sha256": runtime_sha,
                        "source_kind": source_kind,
                        "status": "SAFE_REPLACE_UNMODIFIED_ORIGINAL"})
                elif source_sha == base_sha:
                    result["preserved_existing"].append({
                        "path": str(rel), "source_kind": source_kind,
                        "source_sha256": source_sha, "runtime_sha256": runtime_sha,
                        "base_sha256": base_sha,
                        "status": "PRESERVED_RUNTIME_OVERLAY_NOT_GAMEPLAY_PASS"})
                else:
                    result["conflicts_review"].append(str(rel))
            else:
                result["conflicts_review"].append(str(rel))
        else:
            result["staged"].append(str(rel))
            if source_kind == "ARCHIVED_ES2M_FALLBACK":
                result["archived_fallback"].append(str(rel))

        code = src.read_text(encoding="utf-8", errors="strict")
        for dep in sorted(literal_dependencies(rel, code)):
            dep_src, dep_kind = source_for(dep, snapshot, archive)
            dep_dst = runtime / dep
            if dep_dst.is_file():
                result["resolved_dependencies"].append(
                    {"source": str(rel), "target": str(dep), "location": "runtime"})
            elif dep_src is not None:
                if dep not in planned:
                    planned.add(dep)
                    queue.append(dep)
                result["resolved_dependencies"].append(
                    {"source": str(rel), "target": str(dep), "location": dep_kind})
            else:
                result["unresolved_dependencies"].append(
                    {"source": str(rel), "target": str(dep), "reason": "not_found"})

    if result["conflicts_review"]:
        raise SystemExit("ES2M_WORLD_CONFLICT_REVIEW: " + ", ".join(result["conflicts_review"]))
    if result["unresolved_dependencies"]:
        raise SystemExit("ES2M_WORLD_UNRESOLVED_DEPENDENCIES: " + ", ".join(
            f'{row["source"]}->{row["target"]}' for row in result["unresolved_dependencies"]))

    replace_original = {Path(row["path"]) for row in result["replaced_original"]}
    for rel in sorted(planned):
        src, _ = source_for(rel, snapshot, archive)
        dst = runtime / rel
        if dst.is_file() and rel not in replace_original:
            continue
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, dst)

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n",
                           encoding="utf-8")
    print("ES2M_WORLD_ZONE_STAGE", json.dumps({
        "zones": [str(z) for z in zones], "planned_files": len(planned),
        "staged": len(result["staged"]), "identical": len(result["identical"]),
        "archived_fallback": len(result["archived_fallback"]),
        "dependencies": len(result["resolved_dependencies"]),
    }, ensure_ascii=False))


if __name__ == "__main__":
    main()
