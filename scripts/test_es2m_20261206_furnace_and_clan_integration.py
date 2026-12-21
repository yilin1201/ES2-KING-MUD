#!/usr/bin/env python3
"""ES2M 2026-12-06 丹爐規則與新增幫派內容的 KING Runtime 整合檢查。"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "es2m_source_mirror" / "mudlib"
RUNTIME = ROOT / "es2_king_expansion" / "runtime" / "mudlib"

FURNACE_FILES = (
    "daemon/misc/heat_b.h",
    "daemon/misc/heat_commands.c",
    "obj/alchemist/heat_furnace.c",
)
CLAN_FILES = (
    "cmds/arch/clanset.c",
    "d/clan/arena_e.c",
    "d/clan/arena_w.c",
    "d/clan/clan_room.h",
    "d/clan/hall.c",
    "d/clan/herb_n.c",
    "d/clan/herb_s.c",
    "d/clan/vault.c",
    "daemon/board/clan_board.c",
    "daemon/misc/clan_d.c",
)

def read(root: Path, rel: str) -> str:
    path = root / rel
    assert path.is_file(), f"MISSING: {path.relative_to(ROOT)}"
    return path.read_text(encoding="utf-8")

def main() -> None:
    # 來源鏡像與 KING Runtime 的丹爐核心檔案必須一致，避免只更新鏡像未進 Runtime。
    for rel in FURNACE_FILES:
        assert read(SOURCE, rel) == read(RUNTIME, rel), f"FURNACE_SOURCE_RUNTIME_MISMATCH: {rel}"

    header = read(RUNTIME, "daemon/misc/heat_b.h")
    commands = read(RUNTIME, "daemon/misc/heat_commands.c")
    furnace = read(RUNTIME, "obj/alchemist/heat_furnace.c")
    assert '#define NOT_SET_UP "這座丹爐還沒架穩，放不進東西。"' in header
    guard = 'if (dest->is_heat_furnace() && !dest->query_direction())'
    assert guard in commands
    assert commands.index(guard) < commands.index('if (item == "all") {'), "put all must reject once before item iteration"
    assert "if (!direction) return notify_fail(NOT_SET_UP" in furnace
    assert "if (sizeof(all_inventory(ob)))" in furnace
    assert furnace.index("if (sizeof(all_inventory(ob)))") < furnace.index("ob->take_down();")
    assert "裡還有東西，得先取出來才能請下來。" in furnace

    # 8 個新增幫派核心檔案都必須進入 KING Runtime。
    for rel in CLAN_FILES:
        read(SOURCE, rel)
        read(RUNTIME, rel)

    # 本次其餘新增內容（丹藥、NPC、軍書與資料檔）也逐項確認存在。
    for rel in (
        "custom/item/pill/chaos_pill.c",
        "custom/item/pill/providence_pill.c",
        "custom/wizroom/npc/pill_boy.c",
        "custom/zhenwu/npc/obj/qiyong_military_manual.c",
        "d/snowkeep/npc/obj/yulan_military_treatise.c",
    ):
        assert (SOURCE / rel).is_file(), f"SOURCE_MISSING: {rel}"
        assert (RUNTIME / rel).is_file(), f"KING_RUNTIME_MISSING: {rel}"

    # .o 是來源資料鏡像中的編譯資料，不當作 LPC Runtime overlay 檔案複製。
    for rel in ("data/chinese.o", "data/emoted.o"):
        assert (SOURCE / rel).is_file(), f"SOURCE_DATA_MISSING: {rel}"

    print("ES2M_20261206_KING_INTEGRATION_PASS furnace=3/3 clan_core=10/10 lpc_new_files=5/5 source_data=2/2")
    print("STATUS=SOURCE_RUNTIME_STATIC_CONTRACT; GAMEPLAY_REQUIRES_DRIVER_E2E")

if __name__ == "__main__":
    main()
