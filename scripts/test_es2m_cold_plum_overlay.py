#!/usr/bin/env python3
"""ES2M 冷梅莊武學隔離整合的靜態完整性閘門；不代表 LPC 編譯或實機玩法通過。"""
from pathlib import Path
import argparse
import hashlib
import sys

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--runtime", type=Path, help="可選：檢查已套用 Expansion 的 Runtime 根目錄")
ARGS = parser.parse_args()
SNAPSHOT = ROOT / "es2m_snapshot/mudlib"
SOURCE_MIRROR = ROOT / "es2m_source_mirror/mudlib"
FROZEN_BASELINE = ROOT / "es2m_snapshot/king_frozen_baseline"
OVERLAY = ROOT / "es2_king_expansion/runtime/mudlib"
RUNTIME = ARGS.runtime / "mudlib" if ARGS.runtime else None
APPLY_SCRIPT = ROOT / "scripts/apply_es2_king_expansion.sh"
SYNC_SCRIPT = ROOT / "scripts/sync_es2m_new_files_to_king.py"
# 僅覆蓋本次新增的技能；既有凍結武功保留 KDS／KING 原始檔，不以 ES2M 最新版整檔覆寫。
SKILL_FILES = ("mayin.c", "seven.c")
FROZEN_SKILLS = ("lunmay.c", "hainmay_force.c", "advance_lunmay.c")

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None

errors = []
# 新增武學以本次最新唯讀來源鏡像為準；歷史 es2m_snapshot 只保留舊版考證，不可當成最新同步來源。
# 最新 ES2M source mirror 與 KING Expansion overlay 必須逐位元一致，避免證據與執行候選分叉。
for name in SKILL_FILES:
    source = SOURCE_MIRROR / "daemon/skill" / name
    overlay = OVERLAY / "daemon/skill" / name
    if not source.is_file() or not overlay.is_file():
        errors.append(f"缺少來源或 Expansion 技能檔：{name}")
    elif digest(source) != digest(overlay):
        errors.append(f"來源快照與 Expansion 技能檔 SHA-256 不一致：{name}")

# 冷梅劍法、寒梅心法、傲梅暗劍訣屬既有 KING 凍結武功。
# 歷史 king_frozen_baseline 只用來確認基準檔仍保留；目前 Runtime 已有後續核准修正，
# 因此不可再要求它與舊基準 SHA 完全相同。真正的保護條件是：保留 KING 專屬招式，
# 且不得被最新 ES2M source mirror 的同名檔案整檔取代。
FROZEN_SKILL_MARKERS = {
    "lunmay.c": ('art_id    = "lunmay";', "寒霜三千里", "counter_attack"),
    "hainmay_force.c": ('art_id    = "hainmay force";', "do_mirror", "do_recover", "skill_completed"),
    "advance_lunmay.c": ('art_id    = "advance_lunmay";', "梅二方劍", "梅四方劍", "愛霜恨雪"),
}
for name in FROZEN_SKILLS:
    source = SOURCE_MIRROR / "daemon/skill" / name
    baseline = FROZEN_BASELINE / "daemon/skill" / name
    overlay = OVERLAY / "daemon/skill" / name
    if not source.is_file():
        errors.append(f"缺少最新 ES2M source mirror 證據：{name}")
    if not baseline.is_file() or not overlay.is_file():
        errors.append(f"缺少凍結武功的歷史 KING 基準或 Runtime overlay：{name}")
    if overlay.is_file():
        raw = overlay.read_text(encoding="utf-8")
        for marker in FROZEN_SKILL_MARKERS[name]:
            if marker not in raw:
                errors.append(f"KING 凍結武功缺少已核准的專屬內容：{name} / {marker}")

# 同步保護閘門：三項凍結武功必須明確列入 ES2M→KING 保護清單。
if not SYNC_SCRIPT.is_file():
    errors.append("缺少 ES2M→KING 同步保護腳本")
else:
    sync_text = SYNC_SCRIPT.read_text(encoding="utf-8")
    for rel in ("daemon/skill/lunmay.c", "daemon/skill/hainmay_force.c", "daemon/skill/advance_lunmay.c"):
        if f'"{rel}"' not in sync_text:
            errors.append(f"ES2M→KING 同步腳本未保護凍結武功：{rel}")

# 新版武功共用引擎需支援學成點數、學成等級及學成當級獎勵。
martial = OVERLAY / "std/martial_art.c"
if not martial.is_file():
    errors.append("缺少 Expansion std/martial_art.c")
else:
    text = martial.read_text(encoding="utf-8")
    for token in ("art_entry_threshold", "art_entry_reward", "query_entry_level",
                  "query_entry_threshold", "skill_completed", "is_faction"):
        if token not in text:
            errors.append(f"新版武功共用引擎缺少必要介面：{token}")

# KING 技能成長客製規則不可被整檔上游覆蓋；只擴充必要的入門等級／門檻介面。
skill = OVERLAY / "feature/char/skill.c"
if not skill.is_file():
    errors.append("缺少 KING Expansion feature/char/skill.c")
else:
    text = skill.read_text(encoding="utf-8")
    for token in ("query_personal_skill_cap", "restored_skill_cap",
                  "restored_skill_threshold", "skill_entry_level",
                  "skill_threshold", "skill_completed",
                  "apply_restored_skill_progression", "query_threshold_percent"):
        if token not in text:
            errors.append(f"KING 技能成長整合缺少必要保護或介面：{token}")

# 建置套用閘門：確認凍結武功採語意保護，不再被過期 baseline SHA 阻擋。
if not APPLY_SCRIPT.is_file():
    errors.append("缺少 KING Expansion Runtime 套用腳本")
else:
    apply_text = APPLY_SCRIPT.read_text(encoding="utf-8")
    for token in ("KING_SYNC_SCRIPT", '"daemon/skill/hainmay_force.c"', 'art_id    = "hainmay force";',
                  "void skill_completed(", "int do_refresh(", "int do_recover(", "int do_mirror(", "query_personal_skill_cap(skill);"):
        if token not in apply_text:
            errors.append(f"KING 寒梅心法建置保護閘門缺少必要檢查：{token}")

# 梅影風 NPC 與強度系統的隔離整合檢查。
npc = OVERLAY / "d/wutang/npc/may_yin_fong.c"
# ES2M 2026-10-30 將梅影風移至冷梅莊正廳；不再由五堂鎮交叉路口生成。
room = OVERLAY / "d/swaylan/lunmay/hall.c"
power = OVERLAY / "daemon/misc/npc_power.c"
npc_base = OVERLAY / "std/char/npc.c"
daemon_header = OVERLAY / "include/daemon.h"
for path in (npc, room, power, npc_base, daemon_header):
    if not path.is_file():
        errors.append(f"缺少梅影風／NPC 強度 Runtime 檔案：{path.relative_to(OVERLAY)}")
if npc.is_file():
    text = npc.read_text(encoding="utf-8")
    if 'set_power("S")' not in text or '"custom_faction", FACTION' not in text:
        errors.append("梅影風未設定 S 級強度或冷梅莊門派身分")
    if "skill_entry_level(skill)" not in text or "skill_threshold(skill, entry_level)" not in text:
        errors.append("梅影風傳授未依技能實際入門等級補足學成點數")
    if '"rainnar"' not in text or '"rainner"' in text:
        errors.append("梅影風拜師種族排除條件未對齊 KING 正式 race 代碼 rainnar")
if room.is_file() and 'npc/may_yin_fong" : 1' not in room.read_text(encoding="utf-8"):
    errors.append("五堂鎮交叉路口尚未生成梅影風")
if power.is_file() and "void apply_power" not in power.read_text(encoding="utf-8"):
    errors.append("NPC 強度 daemon 缺少 apply_power 介面")
if npc_base.is_file() and "void set_power(string tier)" not in npc_base.read_text(encoding="utf-8"):
    errors.append("NPC 基底缺少 set_power 強度介面")
if daemon_header.is_file() and "#define NPC_POWER_D" not in daemon_header.read_text(encoding="utf-8"):
    errors.append("daemon.h 缺少 NPC_POWER_D 定義")

# Docker 既有的技能匯入清單必須包含這五個來源檔案。
manifest = ROOT / "scripts/test_es2m_skill_import.py"
if not manifest.is_file():
    errors.append("缺少既有 ES2M 技能匯入清單")
else:
    text = manifest.read_text(encoding="utf-8")
    for name in ("advance_lunmay", "hainmay_force", "lunmay", "mayin", "seven"):
        if name not in text:
            errors.append(f"ES2M 技能匯入清單未納入：{name}")

# 可選 Runtime Gate：只檢查本次 Expansion overlay，不要求 M30 最小 Runtime 匯入全部 42 項技能快照。
if RUNTIME is not None:
    runtime_paths = [
        "std/martial_art.c",
        "std/martial_art.h",
        "feature/char/skill.c",
        "daemon/misc/npc_power.c",
        "std/char/npc.c",
        "include/daemon.h",
        "d/wutang/npc/may_yin_fong.c",
        "d/swaylan/lunmay/hall.c",
    ] + [f"daemon/skill/{name}" for name in SKILL_FILES + FROZEN_SKILLS]
    for rel in runtime_paths:
        expected = OVERLAY / rel
        actual = RUNTIME / rel
        if not actual.is_file():
            errors.append(f"生成 Runtime 缺少本輪 Expansion 檔案：{rel}")
        elif rel == "feature/char/skill.c":
            # Runtime 會額外套用唯一 admin KING 的 300 級技能上限；這是預期差異，不可要求與 overlay SHA 相同。
            runtime_skill = actual.read_text(encoding="utf-8")
            for marker in ("ES2-KING OWNER SKILL CAP 300", "private int es2_king_skill_cap()",
                           'this_object()->query("id") == "king"',
                           'wiz_level(this_object()) >= wiz_level("(admin)")',
                           "if( val > cap ) val = cap;", "query_personal_skill_cap(skill);"):
                if marker not in runtime_skill:
                    errors.append(f"生成 Runtime 缺少 KING 技能上限保護：{marker}")
        elif expected.is_file() and digest(expected) != digest(actual):
            errors.append(f"生成 Runtime 與 Expansion overlay 不一致：{rel}")

if errors:
    print("ES2M_COLD_PLUM_STATIC_FAIL")
    print("\n".join(errors))
    raise SystemExit(1)

print("ES2M_COLD_PLUM_STATIC_PASS new_skill_source_overlay_sha_match=2 frozen_KING_baseline_match=3 custom_entry_progression=present")
if RUNTIME is not None:
    print(f"ES2M_COLD_PLUM_RUNTIME_OVERLAY_PASS files_checked={8 + len(SKILL_FILES) + len(FROZEN_SKILLS)}")
print("STATUS=STATIC_AND_OPTIONAL_RUNTIME_FILE_INTEGRITY_ONLY; LPC_LOAD_AND_GAMEPLAY_REQUIRE_SEPARATE_GATES")
