#!/usr/bin/env python3
"""五堂鎮（武當區域）來源與 Runtime 拓樸閘門；不代表 Gameplay PASS。"""
import argparse
import re
from pathlib import Path

OPPOSITE = {
    "north": ("south",), "south": ("north",), "east": ("west",), "west": ("east",),
    "northeast": ("southwest",), "southwest": ("northeast",),
    "northwest": ("southeast",), "southeast": ("northwest",), "up": ("down",), "down": ("up",),
    # 一般室內出口維持 in/out；ES2M 五堂鎮涼亭另以 enter/out 成對連接。
    "in": ("out",), "out": ("in", "enter"), "enter": ("out",),
    "northdown": ("southup",), "southup": ("northdown",),
    # ES2M 鯉君渡：southdown 與 ferry_dock 的 northup 為成對坡道出口。
    "southdown": ("northup",), "northup": ("southdown",),
}
ONE_WAY = {("temple_road_s", "dark_alley_e"), ("yan_gate", "temple_road_n"), ("temple_yard", "temple")}
BOAT_ROOMS = {"ferry_boat_huang", "ferry_boat_ro"}
# ES2M 個別乘客實例房間，不屬於五堂鎮固定地圖房間清冊。
INSTANCE_ROOMS = {"rickshaw_fire": "老火的車", "rickshaw_mouse": "小鼠兒的車"}


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def exits(room: Path) -> dict[str, str]:
    match = re.search(r'set\("exits", \(\[(.*?)\]\)\);', read(room), re.S)
    if not match:
        return {}
    return dict(re.findall(r'"([a-z]+)"\s*:\s*(?:__DIR__)?"([^"]+)"', match.group(1)))


def literal_dependencies(path: Path, mudlib: Path) -> set[str]:
    code = read(path)
    dependencies = set()
    for item in re.findall(r'__DIR__\s*"([^"]+)"', code):
        candidate = path.parent / item
        if not candidate.suffix:
            candidate = candidate.with_suffix(".c")
        dependencies.add(candidate.relative_to(mudlib).as_posix())
    for item in re.findall(r'"(/(?:d|obj|custom)/[^"\\s]+)"', code):
        # 目錄前綴（例如 /d/wutang/）是區域常數，不是 LPC 檔案相依；
        # 不可把它錯誤補成 d/wutang/.c。只驗證實際檔案路徑。
        if item.endswith("/"):
            continue
        candidate = item.lstrip("/")
        if not Path(candidate).suffix:
            candidate += ".c"
        dependencies.add(candidate)
    return dependencies


def validate_tree(mudlib: Path, require_runtime_link: bool, expected_room_count: int, expected_npc_count: int, expected_boat_count: int, expected_object_count: int) -> None:
    area = mudlib / "d/wutang"
    all_root_files = sorted(area.glob("*.c"))
    boat_rooms = [p for p in all_root_files if p.stem in BOAT_ROOMS]
    rooms = [p for p in all_root_files if p.stem not in BOAT_ROOMS | set(INSTANCE_ROOMS)]
    instance_rooms = [p for p in all_root_files if p.stem in INSTANCE_ROOMS]
    npcs = sorted((area / "npc").glob("*.c"))
    objects = sorted((area / "obj").glob("*.c"))
    assert len(rooms) == expected_room_count, f"ES2M_WUTANG_ROOM_COUNT: {len(rooms)} expected={expected_room_count}"
    assert len(npcs) == expected_npc_count, f"ES2M_WUTANG_NPC_COUNT: {len(npcs)} expected={expected_npc_count}"
    # may_yin_fong.c 是 KING Expansion 保留 NPC，不要求它出現在 ES2M master source mirror。
    if require_runtime_link:
        assert (area / "npc" / "may_yin_fong.c").is_file(), "KING_WUTANG_MAY_YIN_FONG_MISSING"
    assert len(objects) == expected_object_count, (
        f"ES2M_WUTANG_OBJECT_COUNT: {len(objects)} expected={expected_object_count}"
    )
    assert len(boat_rooms) == expected_boat_count, (
        f"ES2M_WUTANG_BOAT_ROOM_COUNT: {len(boat_rooms)} expected={expected_boat_count}"
    )
    for instance in instance_rooms:
        code = read(instance)
        assert 'set("map/area", "人力車");' in code, f"ES2M_WUTANG_RICKSHAW_AREA_MISSING: {instance.name}"
        assert f'set("map/layer", "{INSTANCE_ROOMS[instance.stem]}");' in code, f"ES2M_WUTANG_RICKSHAW_LAYER_MISSING: {instance.name}"
        assert 'set("no_fight", 1);' in code, f"ES2M_WUTANG_RICKSHAW_NO_FIGHT_MISSING: {instance.name}"
        assert 'set("exits"' not in code, f"ES2M_WUTANG_RICKSHAW_INSTANCE_MUST_NOT_HAVE_EXITS: {instance.name}"

    for boat in boat_rooms:
        code = read(boat)
        assert 'set("map/area", "羿水");' in code, f"ES2M_WUTANG_BOAT_AREA_MISSING: {boat.name}"
        assert 'set("no_fight", 1);' in code, f"ES2M_WUTANG_BOAT_NO_FIGHT_MISSING: {boat.name}"
        assert 'set("map/layer", ' in code, f"ES2M_WUTANG_BOAT_LAYER_MISSING: {boat.name}"
        assert 'set("exits"' not in code, f"ES2M_WUTANG_BOAT_MUST_NOT_HAVE_EXITS: {boat.name}"

    room_names = {path.stem for path in rooms}
    for room in rooms:
        code = read(room)
        assert 'set("map/area", "五堂鎮");' in code, f"ES2M_WUTANG_AREA_MISSING: {room.name}"
        for direction, target in exits(room).items():
            if target.startswith("/"):
                external = mudlib / target.lstrip("/")
                if not external.suffix:
                    external = external.with_suffix(".c")
                assert external.is_file(), f"ES2M_WUTANG_EXTERNAL_EXIT_MISSING: {room.name}:{target}"
                continue
            assert target in room_names, f"ES2M_WUTANG_BROKEN_EXIT: {room.name}:{direction}:{target}"
            target_exits = exits(area / f"{target}.c")
            reverse_matches = [
                reverse for reverse in OPPOSITE[direction]
                if target_exits.get(reverse) == room.stem
            ]
            back = reverse_matches[0] if reverse_matches else None
            assert (
                reverse_matches
                or (room.stem, target) in ONE_WAY
                or (target, room.stem) in ONE_WAY
            ), f"ES2M_WUTANG_ONE_WAY: {room.stem}:{direction}:{target}:{back}"
        for npc in re.findall(r'__DIR__"npc/([a-z_]+)"', code):
            assert (area / "npc" / f"{npc}.c").is_file(), f"ES2M_WUTANG_MISSING_NPC: {room.name}:{npc}"

    for source in sorted(area.rglob("*.c")):
        for dependency in literal_dependencies(source, mudlib):
            assert (mudlib / dependency).is_file(), f"ES2M_WUTANG_MISSING_DEPENDENCY: {source.name}:{dependency}"
    assert exits(area / "entrance.c").get("north") == "/custom/zhenwu/room/gate"
    if require_runtime_link:
        gate = read(mudlib / "custom/zhenwu/room/gate.c")
        assert '"south" : "/d/wutang/entrance"' in gate, "ES2M_WUTANG_ZHENWU_LINK_MISSING"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, type=Path)
    parser.add_argument("--runtime", type=Path)
    parser.add_argument("--current-source", type=Path, help="Latest ES2M source mirror for room inventory comparison")
    parser.add_argument("--include-expansion-boats", action="store_true", help="Include explicitly tracked KING Expansion ferry rooms and ferryman NPCs in the expected Runtime inventory")
    parser.add_argument("--include-expansion-npcs", action="store_true", help="Include explicitly tracked KING Expansion NPCs in the expected Runtime inventory")
    parser.add_argument("--expansion-source", type=Path, default=Path(__file__).resolve().parents[1] / "es2_king_expansion/runtime/mudlib", help="KING Expansion files that are intentionally retained in Runtime")
    args = parser.parse_args()
    source_area = args.source / "d/wutang"
    source_boat_count = sum(1 for p in source_area.glob("*.c") if p.stem in BOAT_ROOMS)
    source_instance_count = sum(1 for p in source_area.glob("*.c") if p.stem in INSTANCE_ROOMS)
    source_room_count = len(list(source_area.glob("*.c"))) - source_boat_count - source_instance_count
    source_npc_count = len(list((source_area / "npc").glob("*.c")))
    source_object_count = len(list((source_area / "obj").glob("*.c")))
    validate_tree(args.source, False, source_room_count, source_npc_count, source_boat_count, source_object_count)
    runtime_room_count = source_room_count
    runtime_npc_count = source_npc_count
    runtime_boat_count = source_boat_count
    runtime_object_count = source_object_count
    if args.runtime:
        runtime_area = args.runtime / "d/wutang"
        runtime_boat_count = sum(1 for p in runtime_area.glob("*.c") if p.stem in BOAT_ROOMS)
        runtime_instance_count = sum(1 for p in runtime_area.glob("*.c") if p.stem in INSTANCE_ROOMS)
        runtime_room_count = len(list(runtime_area.glob("*.c"))) - runtime_boat_count - runtime_instance_count
        runtime_npc_count = len(list((runtime_area / "npc").glob("*.c")))
        if args.current_source:
            current_area = args.current_source / "d/wutang"
            current_boat_names = {p.name for p in current_area.glob("*.c") if p.stem in BOAT_ROOMS}
            # KING Expansion／羿水渡船與船夫不屬於 ES2M 上游清冊；最終 Runtime gate 必須一併保留。
            expansion_boat_names = set()
            expansion_npc_names = set()
            if args.include_expansion_boats or args.include_expansion_npcs:
                expansion_area = args.expansion_source / "d/wutang"
                if args.include_expansion_boats:
                    expansion_boat_names = {p.name for p in expansion_area.glob("*.c") if p.stem in BOAT_ROOMS}
                if args.include_expansion_npcs:
                    expansion_npc_names = {p.name for p in (expansion_area / "npc").glob("*.c")}
            expected_boat_names = current_boat_names | expansion_boat_names
            current_room_names = {p.name for p in current_area.glob("*.c") if p.stem not in set(BOAT_ROOMS) | set(INSTANCE_ROOMS)}
            current_instance_names = {p.name for p in current_area.glob("*.c") if p.stem in INSTANCE_ROOMS}
            runtime_instance_names = {p.name for p in runtime_area.glob("*.c") if p.stem in INSTANCE_ROOMS}
            assert runtime_instance_names == current_instance_names, (
                "ES2M_WUTANG_RUNTIME_INSTANCE_INVENTORY_MISMATCH: "
                f"runtime={sorted(runtime_instance_names)} expected={sorted(current_instance_names)}"
            )
            current_npc_names = {p.name for p in (current_area / "npc").glob("*.c")}
            current_object_names = {p.name for p in (current_area / "obj").glob("*.c")}
            expansion_object_names = {p.name for p in (args.expansion_source / "d/wutang/obj").glob("*.c")} if args.expansion_source.exists() else set()
            expected_object_names = current_object_names | expansion_object_names
            runtime_object_names = {p.name for p in (runtime_area / "obj").glob("*.c")}
            runtime_object_count = len(expected_object_names)
            assert runtime_object_names == expected_object_names, (
                "ES2M_WUTANG_RUNTIME_OBJECT_INVENTORY_MISMATCH: "
                f"runtime={sorted(runtime_object_names)} expected_source_plus_expansion={sorted(expected_object_names)}"
            )
            expected_npc_names = current_npc_names | expansion_npc_names
            assert runtime_room_count == len(current_room_names), (
                f"ES2M_WUTANG_RUNTIME_ROOM_COUNT: {runtime_room_count} expected_current_source={len(current_room_names)}"
            )
            assert runtime_boat_count == len(expected_boat_names), (
                f"ES2M_WUTANG_RUNTIME_BOAT_COUNT: {runtime_boat_count} expected_upstream_plus_expansion={len(expected_boat_names)}"
            )
            assert runtime_npc_count == len(expected_npc_names), (
                f"ES2M_WUTANG_RUNTIME_NPC_COUNT: runtime={runtime_npc_count} "
                f"expected_upstream_plus_expansion={len(expected_npc_names)} "
                f"runtime_names={sorted(p.name for p in (runtime_area / 'npc').glob('*.c'))} "
                f"expected_names={sorted(expected_npc_names)}"
            )
        else:
            assert runtime_room_count == source_room_count, f"ES2M_WUTANG_RUNTIME_ROOM_COUNT: {runtime_room_count}"
            assert runtime_npc_count == source_npc_count, f"ES2M_WUTANG_RUNTIME_NPC_COUNT: {runtime_npc_count}"
            assert runtime_boat_count == source_boat_count, f"ES2M_WUTANG_RUNTIME_BOAT_COUNT: {runtime_boat_count}"
        validate_tree(args.runtime, True, runtime_room_count, runtime_npc_count, runtime_boat_count, runtime_object_count)
        if args.current_source:
            runtime_room_names = {p.name for p in runtime_area.glob("*.c") if p.stem not in set(BOAT_ROOMS) | set(INSTANCE_ROOMS)}
            runtime_boat_names = {p.name for p in runtime_area.glob("*.c") if p.stem in BOAT_ROOMS}
            runtime_npc_names = {p.name for p in (runtime_area / "npc").glob("*.c")}
            assert runtime_room_names == current_room_names, "ES2M_WUTANG_RUNTIME_ROOM_INVENTORY_MISMATCH"
            assert runtime_boat_names == expected_boat_names, (
                "ES2M_WUTANG_RUNTIME_BOAT_INVENTORY_MISMATCH: "
                f"runtime={sorted(runtime_boat_names)} expected_upstream_plus_expansion={sorted(expected_boat_names)}"
            )
            assert runtime_npc_names == expected_npc_names, (
                "ES2M_WUTANG_RUNTIME_NPC_INVENTORY_MISMATCH: "
                f"runtime={sorted(runtime_npc_names)} expected_upstream_plus_expansion={sorted(expected_npc_names)}"
            )
    print(
        f"ES2M WUTANG TOPOLOGY PASS／來源 {source_room_count} 房間、{source_npc_count} NPC；"
        f"Runtime {runtime_room_count} 鎮區房間、{runtime_npc_count} NPC、"
        f"{runtime_boat_count} 艘羿水渡船、{runtime_object_count} 物件及振武入口引用閉合。"
    )


if __name__ == "__main__":
    main()
