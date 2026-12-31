#!/usr/bin/env bash
set -euo pipefail
TARGET="${1:-.runtime/es2-king}"
SOURCE="es2_king_expansion/runtime/mudlib"
test -d "$TARGET/mudlib" || { echo "EXPANSION APPLY FAIL：缺少 $TARGET/mudlib，請先建立獨立 Runtime。" >&2; exit 1; }
test -d "$SOURCE"

# KING Hainmay frozen-skill gate／KING 寒梅心法凍結武功保護閘門：
# 舊 king_frozen_baseline 只保存歷史基準；目前 Runtime 已有後續核准的 KING 專屬調整，
# 不可再要求與舊 SHA 完全相同。建置時必須確認歷史基準仍存在、KING 專屬功能仍在，
# 且目前 overlay 沒有被 ES2M 最新來源同名檔案整檔取代。
REPO_ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
KING_HAINMAY_BASELINE="$REPO_ROOT/es2m_snapshot/king_frozen_baseline/daemon/skill/hainmay_force.c"
KING_HAINMAY_OVERLAY="$REPO_ROOT/es2_king_expansion/runtime/mudlib/daemon/skill/hainmay_force.c"
KING_SYNC_SCRIPT="$REPO_ROOT/scripts/sync_es2m_new_files_to_king.py"
if [[ ! -f "$KING_HAINMAY_BASELINE" || ! -f "$KING_HAINMAY_OVERLAY" || ! -f "$KING_SYNC_SCRIPT" ]]; then
  echo "KING HAINMAY BASELINE FAIL／寒梅心法保護失敗：缺少歷史基準、KING overlay 或同步保護腳本。" >&2
  exit 1
fi
# 來源內容偶爾可能與 KING 現行版本完全相同；相同不代表被覆蓋。
# 真正保護條件是同步腳本明確列入凍結清單，且目前 KING 武功專屬功能仍完整。
for rel in "daemon/skill/lunmay.c" "daemon/skill/hainmay_force.c" "daemon/skill/advance_lunmay.c"; do
  if ! grep -Fq "\"$rel\"" "$KING_SYNC_SCRIPT"; then
    echo "KING HAINMAY BASELINE FAIL／同步腳本未保護凍結武功：$rel" >&2
    exit 1
  fi
done
for marker in 'art_id    = "hainmay force";' 'void skill_completed(' 'int do_refresh(' 'int do_recover(' 'int do_mirror('; do
  if ! grep -Fq "$marker" "$KING_HAINMAY_OVERLAY"; then
    echo "KING HAINMAY BASELINE FAIL／KING 寒梅心法缺少專屬功能：$marker" >&2
    exit 1
  fi
done
echo "KING HAINMAY BASELINE PASS／歷史基準保留、同步保護清單有效，KING 寒梅心法功能完整。"
cp -a "$SOURCE/." "$TARGET/mudlib/"

# ES2M Autoload Path Migration／玩家自動載入舊存檔路徑轉換器：
# MOVED_PATH_D 必須在 globals.h 註冊，daemon 與路徑表也必須同時進入 Runtime。
python3 - "$TARGET/mudlib" <<'PY'
from pathlib import Path
import re
import sys
root = Path(sys.argv[1])
globals_h = (root / "include/globals.h").read_text(encoding="utf-8")
if not any(line.strip().startswith('#define MOVED_PATH_D "/adm/daemons/moved_pathd.c"') for line in globals_h.splitlines()):
    raise SystemExit("ES2M_AUTOLOAD_MOVED_PATH_FAIL: MOVED_PATH_D macro missing from globals.h")
for rel in ("adm/daemons/moved_pathd.c", "adm/etc/moved_paths"):
    if not (root / rel).is_file():
        raise SystemExit("ES2M_AUTOLOAD_MOVED_PATH_FAIL: missing " + rel)
print("ES2M_AUTOLOAD_MOVED_PATH_RUNTIME_PASS／宏、daemon 與路徑表完整。")
PY

# ES2M Training Dummy／練武假人：只在生成 Runtime 套用 ES2M 行為，不改寫保存的 Original ES2。
# 此補丁只調整假人命中、防禦、敘述與教學指令；一般戰鬥公式維持原始來源。
python3 - "$TARGET/mudlib" <<'PY'
from pathlib import Path
import re
import sys

root = Path(sys.argv[1])

def source_file(stem):
    # ES2／Neolith 不同基準可能使用 .c 或 .lpc；選擇實際存在的來源檔。
    for suffix in (".c", ".lpc"):
        candidate = root / (stem + suffix)
        if candidate.is_file():
            return candidate
    raise SystemExit("ES2M TRAINING DUMMY FAIL：找不到來源檔 " + stem + "（.c/.lpc）。")

def patch_once(path, marker, transform):
    text = path.read_text()
    if marker in text:
        return
    updated = transform(text)
    if updated == text:
        raise SystemExit("ES2M TRAINING DUMMY FAIL：未能套用 " + marker + "：" + str(path))
    path.write_text(updated)

# Combat daemon／戰鬥精靈：假人必定命中、不閃避、不格擋、不報體力傷勢，
# 但攻擊者仍消耗正常精力，假人仍回報命中供練功系統使用。
combat = source_file("adm/daemons/combatd")
def patch_combat(s):
    # ES2M 來源可能已先行實作部分假人行為；只補缺漏，不重複插入。
    if "string *dummy_hit_msg = ({" not in s:
        anchor = "string *dead_msg = ({"
        if s.count(anchor) != 1:
            raise SystemExit("ES2M TRAINING DUMMY FAIL：combatd dead_msg anchor 數量不符。")
        s = s.replace(anchor, '''/* ES2M TRAINING DUMMY COMBAT／假人命中只顯示簡短訊息，不顯示部位與傷勢。 */
string *dummy_hit_msg = ({
    "結果扎扎實實的命中$n。\\n",
    "結果不偏不倚地擊中$n。\\n",
    "結果「啪」地一聲落在$n上，$n紋風不動。\\n",
});

''' + anchor, 1)

    declaration = "    int ability, strength, damage, gin_cost, force_bonus, dummy;"
    if declaration not in s:
        old = "    int ability, strength, damage, gin_cost, force_bonus;"
        if s.count(old) != 1:
            raise SystemExit("ES2M TRAINING DUMMY FAIL：combatd fight 變數宣告 anchor 數量不符。")
        s = s.replace(old, declaration, 1)

    assignment = '    dummy = victim->query("training_dummy");'
    if assignment not in s:
        anchor = '    me->set_temp("last_action", action);'
        if s.count(anchor) != 1:
            raise SystemExit("ES2M TRAINING DUMMY FAIL：combatd last_action anchor 數量不符。")
        s = s.replace(anchor, anchor + "\n" + assignment, 1)
    if "ES2M TRAINING DUMMY COMBAT" not in s:
        if s.count(assignment) != 1:
            raise SystemExit("ES2M TRAINING DUMMY FAIL：combatd dummy assignment 數量不符。")
        s = s.replace(assignment, "    // ES2M TRAINING DUMMY COMBAT／只有明確標記的訓練假人套用必中規則。\n" + assignment, 1)

    old = "    ability -= random( victim->query_skill(skill) );"
    new = "    if( !dummy ) ability -= random( victim->query_skill(skill) );"
    if new not in s:
        if s.count(old) != 1:
            raise SystemExit("ES2M TRAINING DUMMY FAIL：combatd 命中率 anchor 數量不符。")
        s = s.replace(old, new, 1)

    defense_start = s.find("/* 要求攻擊對象進行防禦。 */")
    defense_end = s.find("/* 傳回非零值", defense_start)
    defense_region = s[defense_start:defense_end] if defense_start >= 0 and defense_end > defense_start else ""
    if "!dummy" not in defense_region:
        anchor = "    if( !victim->is_busy()"
        if s.count(anchor) != 1:
            raise SystemExit("ES2M TRAINING DUMMY FAIL：combatd 防禦 anchor 數量不符。")
        s = s.replace(anchor, "    if( !dummy && !victim->is_busy()", 1)

    if 'if( !action["must_hit"] && !dummy )' not in s and "if( !dummy ) strength -= (int)victim->absorb" not in s:
        anchor = "        strength -= (int)victim->absorb(ability, strength,"
        if s.count(anchor) != 1:
            raise SystemExit("ES2M TRAINING DUMMY FAIL：combatd absorb anchor 數量不符。")
        s = s.replace(anchor, "        if( !dummy ) strength -= (int)victim->absorb(ability, strength,", 1)

    if "if( dummy && stringp(msg) ) {" not in s:
        anchor = '    msg = me->get_combat_message();\n    if( stringp(msg) )'
        replacement = '''    msg = me->get_combat_message();
    // ES2M TRAINING DUMMY COMBAT／假人只顯示出招與簡短命中，不輸出身體部位。
    if( dummy && stringp(msg) ) {
        msg = action["action"];
        msg = replace_string(msg, "$n的$l", "$n");
        msg = replace_string(msg, "$n$l", "$n");
        msg = replace_string(msg, "$l", "$n");
        msg += "﹐" + dummy_hit_msg[random(sizeof(dummy_hit_msg))];
    }
    if( stringp(msg) )'''
        if s.count(anchor) != 1:
            raise SystemExit("ES2M TRAINING DUMMY FAIL：combatd 戰鬥敘述 anchor 數量不符。")
        s = s.replace(anchor, replacement, 1)

    if "damage > 0 && !dummy" not in s and 'damage > 0 && !action["brief"] && !dummy' not in s:
        anchor = "        if( damage > 0 ) report_status(victim);"
        if s.count(anchor) != 1:
            raise SystemExit("ES2M TRAINING DUMMY FAIL：combatd report_status anchor 數量不符。")
        s = s.replace(anchor, "        if( damage > 0 && !dummy ) report_status(victim);", 1)
    return s
patch_once(combat, "ES2M TRAINING DUMMY COMBAT", patch_combat)

# Fight command／切磋指令：假人不需說話或接受挑戰，直接進入練招流程。
fight = source_file("cmds/std/fight")
def patch_fight(s):
    # ES2M 來源若已包含假人分流，只補上驗收標記，避免重複插入。
    existing = '    if( obj->query("training_dummy") ) {'
    if existing in s:
        return s.replace(existing, "    // ES2M TRAINING DUMMY FIGHT／假人是死物，不要求對話或雙方同意。\n" + existing, 1)
    anchor = '    if( obj->query("civilized") ) {'
    if s.count(anchor) != 1:
        raise SystemExit("ES2M TRAINING DUMMY FAIL：fight civilized anchor 數量不符。")
    return s.replace(anchor, '''    // ES2M TRAINING DUMMY FIGHT／假人是死物，不要求對話或雙方同意。
    if( obj->query("training_dummy") ) {
        message_vision("\\n$N在$n前站定，擺開架勢練起招式來。\\n\\n", me, obj);
        me->fight_ob(obj);
        obj->fight_ob(me);
        return 1;
    }

''' + anchor, 1)
patch_once(fight, "ES2M TRAINING DUMMY FIGHT", patch_fight)

# Kill command／正式攻擊指令：假人不喊救命，避免把訓練訊息當成真實敵對 NPC。
kill = source_file("cmds/std/kill")
def patch_kill(s):
    # ES2M 來源若已處理假人喊話，保留既有邏輯並補驗收標記。
    branch = '    if( obj->query("training_dummy") ) {'
    if branch in s:
        return s.replace(branch, "    // ES2M TRAINING DUMMY KILL／假人不喊話，只提示玩家開始練招。\n" + branch, 1)
    pattern = re.compile(r'(?m)^    if\s*\(\s*! ?me->is_fighting\(obj\)\s*\|\|\s*! ?me->is_killing\(obj\)\s*\)\s*\{')
    matches = list(pattern.finditer(s))
    if len(matches) != 1:
        raise SystemExit("ES2M TRAINING DUMMY FAIL：kill 既有戰鬥訊息條件數量不符。")
    replacement = '''    // ES2M TRAINING DUMMY KILL／假人不喊話，只提示玩家開始練招。
    if( obj->query("training_dummy") ) {
        if( !me->is_fighting(obj) )
            message_vision("\\n$N在$n前站定，擺開架勢練起招式來。\\n\\n", me, obj);
    }
    else if( ! me->is_fighting(obj) || ! me->is_killing(obj) ) {'''
    return s[:matches[0].start()] + replacement + s[matches[0].end():]
patch_once(kill, "ES2M TRAINING DUMMY KILL", patch_kill)

# Look command／查看指令：訓練假人不顯示人物外貌與年齡，保留物件說明。
look = source_file("cmds/std/look")
def patch_look(s):
    # ES2M 來源若已排除假人外貌／年齡，保留原邏輯並補驗收標記。
    if '!obj->query("training_dummy")' in s:
        anchor = '    if ((string)obj->query("humanoid")'
        if s.count(anchor) != 1:
            raise SystemExit("ES2M TRAINING DUMMY FAIL：look 假人條件標記 anchor 數量不符。")
        return s.replace(anchor, "    // ES2M TRAINING DUMMY LOOK／假人不顯示外貌與年齡。\n" + anchor, 1)
    pattern = re.compile(r'if\s*\(\s*\(string\)obj->query\("humanoid"\)\s*&&\s*intp\(age\s*=\s*obj->query\("age"\)\)\s*\)\s*\{')
    matches = list(pattern.finditer(s))
    if len(matches) != 1:
        raise SystemExit("ES2M TRAINING DUMMY FAIL：look 外貌／年齡條件數量不符。")
    replacement = '// ES2M TRAINING DUMMY LOOK／假人不顯示外貌與年齡。\nif ((string)obj->query("humanoid") && intp(age = obj->query("age")) && !obj->query("training_dummy")) {'
    return s[:matches[0].start()] + replacement + s[matches[0].end():]
patch_once(look, "ES2M TRAINING DUMMY LOOK", patch_look)

# 必須確認 overlay 已提供假人本體；沒有物件時不能把指令支援誤報為完整功能。
stake = root / "custom/zhenwu/npc/target_stake.c"
dummy_base = root / "feature/npc/dummy.c"
if not stake.is_file() or 'inherit "/feature/npc/dummy";' not in stake.read_text():
    raise SystemExit("ES2M TRAINING DUMMY FAIL：target_stake 未沿用 ES2M 假人共用基底。")
if not dummy_base.is_file() or 'set("training_dummy", 1);' not in dummy_base.read_text():
    raise SystemExit("ES2M TRAINING DUMMY FAIL：Runtime 缺少 ES2M dummy 基底或 training_dummy 標記。")
print("ES2M TRAINING DUMMY APPLY PASS／ES2M 假人基底、fight/kill/look 與戰鬥補丁已套用。")
PY


# ES2M Headless Dance Routing／固定版 Original ES2 使用 cmd_d.c；相容不同來源副檔名。
# 刑天 dance 走種族戰舞；其他種族仍使用 Original EMOTED 通用表情。
COMMAND_D="$TARGET/mudlib/adm/daemons/cmd_d.c"
if [[ ! -f "$COMMAND_D" ]]; then
  COMMAND_D="$TARGET/mudlib/adm/daemons/cmd_d.lpc"
fi
if [[ ! -f "$COMMAND_D" ]]; then
  echo "EXPANSION APPLY FAIL：找不到 cmd_d.c 或 cmd_d.lpc，無法套用刑天 dance 路由。" >&2
  exit 1
fi
python3 - "$COMMAND_D" <<'PY'
from pathlib import Path
import sys

# 以固定版 Original ES2 共用的 find_command 快取路徑錨點插入單一分流。
p = Path(sys.argv[1])
s = p.read_text()
marker = '    p = path - cached_path;'
patch = '''    // ES2M HEADLESS DANCE COMMAND ROUTING／刑天 dance 優先使用種族戰舞；其他種族保留 Original 表情。
    if( verb == "dance" && objectp(this_player())
    &&  this_player()->query("race") == "headless"
    &&  file_size("/cmds/usr/dance.c") > 0)
        return "/cmds/usr/dance";

''' + marker
if 'ES2M HEADLESS DANCE COMMAND ROUTING' not in s:
    if s.count(marker) != 1:
        raise SystemExit('EXPANSION APPLY FAIL：cmd_d 找不到唯一 find_command 快取路徑錨點。')
    s = s.replace(marker, patch, 1)
p.write_text(s)
PY

# ES2M Headless Command Hook／Original EMOTED 在 command fallback 可直接攔截 dance。
# 在角色 command_hook 的「嘗試指令」之前，僅對刑天明確 dispatch ES2M 戰舞，避免被通用表情吞掉。
CHAR_COMMAND="$TARGET/mudlib/feature/char/command.c"
python3 - "$CHAR_COMMAND" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]); s=p.read_text()
marker='''    /* 嘗試指令 */\n    if( stringp(file = find_command(verb)) \n'''
patch='''    /* ES2M HEADLESS DANCE COMMAND HOOK／只對刑天優先使用種族戰舞，其他種族保留 Original emote。 */\n    if( verb == "dance" && query("race") == "headless"\n    &&  file_size("/cmds/usr/dance.c") > 0\n    &&  call_other("/cmds/usr/dance", "main", this_object(), arg));\n\n    /* 嘗試指令 */\n    else if( stringp(file = find_command(verb)) \n'''
if 'ES2M HEADLESS DANCE COMMAND HOOK' not in s:
    if marker not in s: raise SystemExit('EXPANSION APPLY FAIL：找不到 Original command_hook 指令入口。')
    s=s.replace(marker,patch,1)
p.write_text(s)
PY

# ES2M Headless Emote Collision／Original EMOTED 的 dance 與刑天戰舞同名。
# command path 未命中 dance 時，於實際 emote fallback 入口把刑天 dance 交還 ES2M；非刑天完全維持 Original emote。
EMOTE_D_FILE="$TARGET/mudlib/adm/daemons/emoted.c"
python3 - "$EMOTE_D_FILE" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]); s=p.read_text()
marker='''    if( !environment(me) ) return 0;\n\n'''
patch='''    if( !environment(me) ) return 0;\n\n    // ES2M HEADLESS DANCE EMOTE COLLISION／刑天 dance 優先使用種族戰舞。\n    if( !channel_emote && verb == "dance" && me->query_race() == "headless"\n    &&  file_size("/cmds/usr/dance.c") > 0\n    &&  call_other("/cmds/usr/dance", "main", me, arg) )\n        return 1;\n\n'''
if 'ES2M HEADLESS DANCE EMOTE COLLISION' not in s:
    if marker not in s: raise SystemExit('EXPANSION APPLY FAIL：找不到 EMOTED do_emote 入口。')
    s=s.replace(marker,patch,1)
p.write_text(s)
PY

# Message Vision No Hard Wrap／Pinned Original ES2 使用 mudlib/adm/simul_efun/message.c。
# 保留作者明確寫入的換行，只移除 message_vision() 自動增加的固定 70 欄換行。
# 不修改上游來源；只 patch 生成 Runtime，且支援已知原始檔路徑。
MESSAGE_EFUN="$TARGET/mudlib/adm/simul_efun/message.c"
if [[ ! -f "$MESSAGE_EFUN" ]]; then
  MESSAGE_EFUN="$TARGET/mudlib/adm/simul_efun/message.lpc"
fi
if [[ ! -f "$MESSAGE_EFUN" ]]; then
  echo "EXPANSION APPLY FAIL：找不到 simul_efun/message.c 或 message.lpc，無法套用訊息換行修正。" >&2
  exit 1
fi
MESSAGE_NOWRAP_MARKER='ES2-KING MESSAGE VISION NO HARD WRAP'
if ! grep -Fq "$MESSAGE_NOWRAP_MARKER" "$MESSAGE_EFUN"; then
  python3 - "$MESSAGE_EFUN" <<'PY'
from pathlib import Path
import sys

path = Path(sys.argv[1])
text = path.read_text()
# Original ES2／Neolith 不同版本的換行寬度常數不同；以語意錨點匹配，不綁定 70 或 STD_WRAP_WIDTH。
import re
patterns = [
    (r'message\s*\(\s*"vision"\s*,\s*cjk_wrap\s*\(\s*str2\s*,\s*[^,]+,\s*-1\s*\)\s*,\s*you\s*\)\s*;\s*//\s*second-person',
     'message("vision", str2, you); // second-person — ES2-KING MESSAGE VISION NO HARD WRAP'),
    (r'message\s*\(\s*"vision"\s*,\s*cjk_wrap\s*\(\s*str1\s*,\s*[^,]+,\s*-1\s*\)\s*,\s*me\s*\)\s*;\s*//\s*first-person',
     'message("vision", str1, me); // first-person — ES2-KING MESSAGE VISION NO HARD WRAP'),
    (r'message\s*\(\s*"vision"\s*,\s*cjk_wrap\s*\(\s*str3\s*,\s*[^,]+,\s*-1\s*\)\s*,\s*environment\(me\)\s*,\s*\(\{\s*me\s*,\s*you\s*\}\s*\)\s*\)\s*;\s*//\s*third-person',
     'message("vision", str3, environment(me), ({ me, you }) ); // third-person — ES2-KING MESSAGE VISION NO HARD WRAP'),
]
for pattern, replacement in patterns:
    text, count = re.subn(pattern, replacement, text, count=1)
    if count != 1:
        raise SystemExit("EXPANSION APPLY FAIL：找不到 Pinned Original message.c 的對應 message_vision() 輸出錨點：" + pattern)
path.write_text(text)
PY
fi

# KING Skill Cap Exception／KING 創世神 Lv.300 技能上限：
# Original ES2 的 F_SKILL 對所有角色固定 clamp 200；Project Canon 只允許唯一 admin KING 到 300。
# 這個 patch 只套用生成 Runtime，不修改 Original 保存來源；一般玩家仍完整保留 Original 200 上限。
SKILL_FEATURE="$TARGET/mudlib/feature/char/skill.c"
KING_SKILL_CAP_MARKER='ES2-KING OWNER SKILL CAP 300'
if ! grep -Fq "$KING_SKILL_CAP_MARKER" "$SKILL_FEATURE"; then
  python3 - "$SKILL_FEATURE" <<'PY'
from pathlib import Path
import sys

path = Path(sys.argv[1])
text = path.read_text()
needle = 'string best_skill = "";\n'
replacement = '''string best_skill = "";

// ES2-KING OWNER SKILL CAP 300／只允許唯一 admin KING 使用 Project Canon 300。
// 一般玩家與非 admin 的同名物件仍回到 Original 200。
private int es2_king_skill_cap()
{
    if (this_object()->query("id") == "king"
    &&  wiz_level(this_object()) >= wiz_level("(admin)"))
        return 300;
    return 200;
}
'''
if needle not in text:
    raise SystemExit("EXPANSION APPLY FAIL：找不到 Original F_SKILL best_skill anchor。")
text = text.replace(needle, replacement, 1)

needle = '''void set_skill(string skill, int val)
{
    if( val > 200 ) val = 200;
    skills[skill] = val;
    query_personal_skill_cap(skill);   // 得到技能的當下決定個人上限
}
'''
replacement = '''void set_skill(string skill, int val)
{
    int cap = es2_king_skill_cap();
    if( val > cap ) val = cap;
    skills[skill] = val;
    query_personal_skill_cap(skill);   // 保留玩家個別技能上限初始化，再套用 KING 300 級權限。
}
'''
if needle not in text:
    raise SystemExit("EXPANSION APPLY FAIL：找不到 Original set_skill 200 clamp。")
text = text.replace(needle, replacement, 1)

needle = '    return (s > 200) ? 200 : s;\n'
replacement = '    return (s > es2_king_skill_cap()) ? es2_king_skill_cap() : s;\n'
if needle not in text:
    raise SystemExit("EXPANSION APPLY FAIL：找不到 Original query_skill 200 clamp。")
text = text.replace(needle, replacement, 1)

needle = '    if( skills[skill] > 200 ) skills[skill] = 200;\n'
replacement = '''    if( skills[skill] > es2_king_skill_cap() )
        skills[skill] = es2_king_skill_cap();
'''
if needle not in text:
    raise SystemExit("EXPANSION APPLY FAIL：找不到 Original advance_skill 200 clamp。")
text = text.replace(needle, replacement, 1)
path.write_text(text)
PY
fi

# Original Scholar UTF-8 Compatibility／Original 私塾書生回答相容：
# 舊 Big5 Runtime 以 msg[0..1] 擷取一個中文字；UTF-8 下中文字是三個 bytes，
# 因此玩家回答 Original 明列的「想／是／好」永遠無法觸發 set_class("scholar")。
# 只改成等價的字首搜尋，不增加回答、條件、機率或職業內容。
SCHOLAR_TEACHER="$TARGET/mudlib/d/snow/npc/teacher.c"
SCHOLAR_UTF8_MARKER='ES2-KING ORIGINAL SCHOLAR UTF-8 COMPATIBILITY'
if ! grep -Fq "$SCHOLAR_UTF8_MARKER" "$SCHOLAR_TEACHER"; then
  python3 - "$SCHOLAR_TEACHER" <<'PY'
from pathlib import Path
import sys

path = Path(sys.argv[1])
text = path.read_text()
# ES2M 新版已使用 UTF-8 安全的完整字首比較；舊版才需要由 Big5 byte slice 改寫。
needle = '''    if( member_array(msg[0..1], ({"想", "是", "好"})) != -1 ) {
'''
utf8_prefix = '    if( msg[0..strlen(word)-1] == word ) {'
foreach_anchor = '    foreach(word in ({ "想", "是", "好" })) {'
marker = "ES2-KING ORIGINAL SCHOLAR UTF-8 COMPATIBILITY"
if foreach_anchor in text and 'msg[0..strlen(word)-1] == word' in text:
    if marker not in text:
        text = text.replace(foreach_anchor,
            "    // ES2-KING ORIGINAL SCHOLAR UTF-8 COMPATIBILITY／ES2M 已採 UTF-8 完整字首比較。\n" + foreach_anchor, 1)
elif needle in text:
    replacement = '''    // ES2-KING ORIGINAL SCHOLAR UTF-8 COMPATIBILITY
    if( strsrch(msg, "想")==0 || strsrch(msg, "是")==0 || strsrch(msg, "好")==0 ) {'''
    text = text.replace(needle, replacement, 1)
else:
    raise SystemExit("EXPANSION APPLY FAIL：找不到 Original Scholar 回答判斷，亦未發現 ES2M UTF-8 字首比較。")
path.write_text(text)
PY
fi

# Public KING Reservation／公開 KING 帳號保留：既有 login/k/king.o 仍走 Original 密碼登入；
# 只有存檔不存在時才拒絕公開建立，避免無持久磁碟重建後被陌生訪客搶註冊。
# 這是生成 Runtime 的相容層，不回寫或修改 Original ES2 保存來源。
LOGIN_D="$TARGET/mudlib/adm/daemons/logind.c"
RESERVATION_MARKER='ES2-KING PUBLIC OWNER ID RESERVATION'
CLAIM_MARKER='ES2-KING OWNER CLAIM FLOW'

# 舊 Runtime 已有單純 Reservation 時，先移除舊區塊，再加入一次性 Owner Claim 相容層。
if grep -Fq "$RESERVATION_MARKER" "$LOGIN_D" && ! grep -Fq "$CLAIM_MARKER" "$LOGIN_D"; then
  temp_login="$(mktemp)"
  awk -v marker="$RESERVATION_MARKER" '
    index($0, marker) { removing=1; next }
    removing && /^    }$/ { removing=0; skip_blank=1; next }
    removing { next }
    skip_blank && /^$/ { skip_blank=0; next }
    { skip_blank=0; print }
  ' "$LOGIN_D" > "$temp_login"
  chmod --reference="$LOGIN_D" "$temp_login"
  mv "$temp_login" "$LOGIN_D"
fi

if ! grep -Fq "$CLAIM_MARKER" "$LOGIN_D"; then
  # Prototype（函式宣告）維持 LPC 在函式定義前的呼叫相容性。
  prototype_line="$(grep -n -m1 '^private void get_id(string arg, object ob);' "$LOGIN_D" | cut -d: -f1)"
  test -n "$prototype_line" || {
    echo 'EXPANSION APPLY FAIL：找不到 Original get_id 宣告，無法加入 Owner Claim。' >&2
    exit 1
  }
  temp_login="$(mktemp)"
  head -n "$prototype_line" "$LOGIN_D" > "$temp_login"
  printf '%s\n' 'private void get_owner_claim(string token, object ob);' >> "$temp_login"
  tail -n "+$((prototype_line + 1))" "$LOGIN_D" >> "$temp_login"
  chmod --reference="$LOGIN_D" "$temp_login"
  mv "$temp_login" "$LOGIN_D"

  # Claim Session（認領工作階段）只保存在 logind 記憶體，不寫入玩家資料或任何 Log。
  definition_line="$(grep -n -m1 '^private void get_id (string arg, object ob) {' "$LOGIN_D" | cut -d: -f1)"
  test -n "$definition_line" || {
    echo 'EXPANSION APPLY FAIL：找不到 Original get_id 定義，無法加入 Owner Claim。' >&2
    exit 1
  }
  temp_login="$(mktemp)"
  head -n "$((definition_line - 1))" "$LOGIN_D" > "$temp_login"
  cat >> "$temp_login" <<'LPC'
// ES2-KING OWNER CLAIM FLOW／Owner 一次性安全初始化流程。
// Token 只從 Runtime Secret 讀取；不保存、不記錄，也不授予遊戲外基礎設施權限。
private object owner_claim_link;
private int owner_claim_deadline;

private void clear_stale_owner_claim()
{
    if (!objectp(owner_claim_link)
    ||  !interactive(owner_claim_link)
    ||  time() > owner_claim_deadline) {
        owner_claim_link = 0;
        owner_claim_deadline = 0;
    }
}

// Constant-time comparison／固定時間比較：迴圈次數只依兩者最大長度，
// 不在第一個錯誤字元提前返回，也不向 Client 洩漏長度或差異位置。
private int secure_owner_claim_equal(string supplied, string expected)
{
    int i, supplied_length, expected_length, compare_length;
    int supplied_byte, expected_byte, difference;

    supplied_length = strlen(supplied);
    expected_length = strlen(expected);
    compare_length = supplied_length > expected_length ? supplied_length : expected_length;
    difference = supplied_length ^ expected_length;

    for (i = 0; i < compare_length; i++) {
        supplied_byte = i < supplied_length ? supplied[i] : 0;
        expected_byte = i < expected_length ? expected[i] : 0;
        difference |= supplied_byte ^ expected_byte;
    }
    return difference == 0;
}

private int owner_claim_hex_nibble(int value)
{
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}

// Claim Transport Decode／認領傳輸解碼：WebTelnet 只傳送 ASCII hex，避開 Telnet 控制字元。
// 解碼值只存在本次 LPC 呼叫記憶體；不保存、不記錄、不回傳 Client。
private string owner_claim_transport_decode(string value)
{
    int high, i, low;
    string decoded, payload;

    if (strlen(value) < 10 || value[0..9] != "es2claim1:") return 0;
    payload = value[10..];
    if (strlen(payload) % 2) return 0;

    decoded = "";
    for (i = 0; i < strlen(payload); i += 2) {
        high = owner_claim_hex_nibble(payload[i]);
        low = owner_claim_hex_nibble(payload[i + 1]);
        if (high < 0 || low < 0) return 0;
        decoded += sprintf("%c", high * 16 + low);
    }
    return decoded;
}

private void reject_owner_claim(object ob, string diagnostic)
{
    write("\nOwner 初始化驗證失敗。\n\n");
    // Safe Observability／安全可觀測性：只顯示傳輸狀態與長度，不顯示 Token、片段或 Hash。
    if (stringp(diagnostic) && strlen(diagnostic))
        write("Claim 安全診斷：" + diagnostic + "\n\n");
    ob->delete("id");
    logon(ob);
}

private void get_owner_claim(string token, object ob)
{
    int encoded_mode, format_valid, supplied_length;
    string diagnostic, secret, supplied;
    mapping opts;

    write("\n");
    clear_stale_owner_claim();

    // 注意：送出 Claim 後的同一個 Session 可能已經建立 king.o。
    // 這時不能把玩家踢回 logon，否則會形成「Claim → Welcome → ID」輪迴。
    // king.o 是否存在只在 get_id() 決定走既有帳號密碼登入或首次 Claim；
    // 已進入 get_owner_claim() 就完成本次驗證，再直接接 Original confirm_id 流程。

    // 同一時間只允許一個已驗證 Session 進入創角，其他連線一律使用相同失敗訊息。
    if (objectp(owner_claim_link) && owner_claim_link != ob) {
        reject_owner_claim(ob, "狀態=SESSION-BUSY；未執行秘密比較。");
        return;
    }

    secret = envsubst("${ES2_KING_CLAIM_TOKEN:-}");
    encoded_mode = strlen(token) >= 10 && token[0..9] == "es2claim1:";
    supplied = encoded_mode ? owner_claim_transport_decode(token) : token;
    format_valid = stringp(supplied);
    supplied_length = format_valid ? strlen(supplied) : -1;

    if (strlen(secret) < 32 || !format_valid || !secure_owner_claim_equal(supplied, secret)) {
        diagnostic = sprintf(
            "協定=%s；格式=%s；輸入位元組=%d；Runtime 位元組=%d；長度=%s；比較=MISMATCH。",
            encoded_mode ? "HEX-V1" : "RAW",
            format_valid ? "VALID" : "INVALID",
            supplied_length,
            strlen(secret),
            supplied_length == strlen(secret) ? "MATCH" : "MISMATCH"
        );
        token = "";
        supplied = "";
        secret = "";
        reject_owner_claim(ob, diagnostic);
        diagnostic = "";
        return;
    }

    owner_claim_link = ob;
    owner_claim_deadline = time() + LOGIN_TIMEOUT;
    token = "";
    supplied = "";
    secret = "";

    // 驗證成功後直接重用 Original confirm_id → password → character creation 全流程。
    opts = ([
        "prompt": "",
        "options": ({ "Y) 是", "N) 否" }),
        "cursor": 0
    ]);
    confirm_id("Y", opts, ob);
}

LPC
  tail -n "+$definition_line" "$LOGIN_D" >> "$temp_login"
  chmod --reference="$LOGIN_D" "$temp_login"
  mv "$temp_login" "$LOGIN_D"

  insertion_line="$(grep -n -m1 '^    mapping opts = (\[$' "$LOGIN_D" | cut -d: -f1)"
  test -n "$insertion_line" || {
    echo 'EXPANSION APPLY FAIL：找不到 Original 新帳號確認流程，無法安全保留 KING ID。' >&2
    exit 1
  }
  temp_login="$(mktemp)"
  head -n "$((insertion_line - 1))" "$LOGIN_D" > "$temp_login"
  cat >> "$temp_login" <<'LPC'
    // ES2-KING PUBLIC OWNER ID RESERVATION／公開 Owner 帳號保留。
    // 重要：既有 king.o 必須在此之前已被 Original file_size(login_data(arg)) 分支接走。
    // 只有「檔案不存在」的首次 king 才能進 Claim，避免既有帳號被送回初始化輪迴。
    if (arg == "king") {
        if (strlen(envsubst("${ES2_KING_CLAIM_TOKEN:-}")) >= 32) {
            write("\nKING Owner 一次性初始化權杖: ");
            // I_NOECHO | I_NOESC：遮蔽輸入，且禁止 Token 開頭的 ! 被當成命令逃逸。
            input_to("get_owner_claim", 3, ob);
        } else {
            write("\nKING Owner 帳號尚未在此 Runtime 初始化，已拒絕公開註冊。\n\n");
            ob->delete("id");
            logon(ob);
        }
        return;
    }

LPC
  tail -n "+$insertion_line" "$LOGIN_D" >> "$temp_login"
  # mktemp（建立暫存檔）預設為 600；取代 Runtime 原檔前必須保留原有唯讀／穿越安全邊界，
  # 否則 Docker 建置的 root 可讀、非 root 的 es2king 啟動時卻無法載入 logind.c。
  chmod --reference="$LOGIN_D" "$temp_login"
  mv "$temp_login" "$LOGIN_D"
fi

# 舊版 Reservation 會立即 destruct 登入物件並留下 Driver 預設「>」；重複套用新版時就地升級。
legacy_destruct_line="$(awk -v marker="$RESERVATION_MARKER" '
  index($0, marker) { in_reservation=1; next }
  in_reservation && /destruct\(ob\)/ { print NR; exit }
  in_reservation && /^    }/ { exit }
' "$LOGIN_D")"
if [[ -n "$legacy_destruct_line" ]]; then
  temp_login="$(mktemp)"
  head -n "$((legacy_destruct_line - 1))" "$LOGIN_D" > "$temp_login"
  cat >> "$temp_login" <<'LPC'
        // 不銷毀互動登入物件；清除暫存 ID 後回到 Original 登入流程，
        // 讓拒絕訊息與下一個安全提示完整送達 Telnet／WebSocket Client。
        ob->delete("id");
        logon(ob);
LPC
  tail -n "+$((legacy_destruct_line + 1))" "$LOGIN_D" >> "$temp_login"
  chmod --reference="$LOGIN_D" "$temp_login"
  mv "$temp_login" "$LOGIN_D"
fi

# KING Login Provisioning／正式 KING 登入配置：
# 舊版只在 kinghome 指令中套用 8×99 與冷梅武學，造成「測試先執行 kinghome 才 PASS」、
# 但正式既有 KING 正常登入仍保留舊存檔能力。現在在 Original enter_world 完成 exec + setup 後，
# 對唯一已通過 admin 身分的 king 套用同一正式 API，再由 Original SAVE_USER 流程保存。
KING_LOGIN_MARKER='ES2-KING OWNER LOGIN PROVISIONING'
if ! grep -Fq "$KING_LOGIN_MARKER" "$LOGIN_D"; then
  python3 - "$LOGIN_D" <<'PY'
from pathlib import Path
import sys

path = Path(sys.argv[1])
text = path.read_text()
anchor = """    user->setup();
    increment_visitor_count();"""
if text.count(anchor) != 1:
    raise SystemExit("EXPANSION APPLY FAIL：找不到唯一 Original enter_world setup/increment anchor。")
insertion = anchor + """

    // ES2-KING OWNER LOGIN PROVISIONING／只有正式互動 admin KING 會進入此分支。
    // 使用與 kinghome 相同的 daemon API；一般玩家完全不受影響。
    if (user->query("id") == "king"
    &&  wiz_level(user) >= wiz_level("(admin)")) {
        if (!call_other("/adm/daemons/kingd", "apply_creator_profile", user)
        ||  !call_other("/adm/daemons/kingd", "provision_creator_weapons", user)
        ||  !call_other("/adm/daemons/kingd", "provision_creator_relics", user)
        ||  !call_other("/adm/daemons/kingmartiald", "set_cold_plum", user, 300)
        ||  !call_other("/adm/daemons/kingmartiald", "set_creator_core_martial", user, 300)
        ||  !call_other("/adm/daemons/kingmartiald", "set_rulai_shenzhang", user, 300)
        ||  !call_other("/adm/daemons/kingmartiald", "set_daxie", user, 300)) {
            write("KING 正式能力配置失敗，已中止登入以避免錯誤狀態。\\n");
            destruct(ob);
            destruct(user);
            return;
        }
        write("KING 創世神配置已同步：人類族／武者、八項屬性 50、六項狀態 999、五件武器與神之戒已置入物品欄且不自動裝備、冷梅莊武學 300、易筋經 300、霸天煉體訣 300、如來神掌 300、大邪七損刀 300；可用 khome 前往天神殿・無極之境。\\n");
    }"""
text = text.replace(anchor, insertion, 1)
path.write_text(text)
PY
fi

# 已生成過的舊 Runtime 可能沿用 mktemp 的 600；只補讀取權限，不授予任何 group／other 寫入權。
chmod go+r "$LOGIN_D"

# Public Character Creation Compatibility／公開創角相容層：
# WebSocket/Telnet 對 get_char 的 CR（回車）傳輸在 Public iPhone 上不可靠。
# 保留 Original 種族資料與後續 get_gender 流程，只把 Race 入口改成 input_to 文字輸入；
# human/avatar 因此以完整一行傳入，避免再次依賴單鍵 CR／方向鍵。
CHARACTER_COMPAT_MARKER='ES2-KING PUBLIC CHARACTER TEXT INPUT'
if ! grep -Fq "$CHARACTER_COMPAT_MARKER" "$LOGIN_D"; then
  python3 - "$LOGIN_D" <<'PY'
from pathlib import Path
import sys

path = Path(sys.argv[1])
text = path.read_text()
old = '''    mapping opts = ([
        "prompt": "選擇你的角色所屬的種族: ",
        "options": user_race,
        "option_hints": (: call_other, CHAR_D, "hint_user_race" :),
        "cursor": 0
    ]);
    get_char ("get_race", 1, opts, ob);
}

private void get_race (string race, mixed opts, object ob) {
    string choice = cursor_translate (race, opts);
    switch (choice ? choice : race) {'''
new = '''    write ("選擇你的角色所屬的種族：\\n  1. Human（人類）\\n  2. Avatar（人類族）\\n  3. 黑齒\\n  4. 厭火\\n  5. 焦僥\\n  6. 無腸\\n  7. 釘靈\\n  8. 刑天\\n  9. 雨師妾\\n  10. 巫首\\n  11. 夜叉\\n  12. 阿修羅\\n請輸入編號 1-12 或種族 ID: ");
    input_to ("get_race", 0, ob);
}

// ES2-KING PUBLIC CHARACTER TEXT INPUT／Public WebTelnet Race 使用完整文字行，避開 get_char 的 CR 傳輸差異。
private void get_race (string race, object ob) {
    // Numeric Race／數字種族：Public WebTelnet 固定提交 1 或 2；Runtime 再映射回 Original human/avatar。
    // Neolith input_to 第二參數是 flags；要把 ob 傳給 callback 必須使用第三參數。先前 input_to("get_race", ob) 把 object 誤當 flags，造成 Public Race callback 無法取得正確 ob。
    // input_to 回呼取得的是已完成的一行文字；只接受 Public 定義的數字或 Original ID，不把 Telnet 行尾當成角色資料。
    if (race == "1" || race == "人類") race = "human";
    else if (race == "2" || race == "人類族") race = "avatar";
    else if (race == "3" || race == "黑齒") race = "blackteeth";
    else if (race == "4" || race == "厭火") race = "yenhold";
    else if (race == "5" || race == "焦僥") race = "jiaojao";
    else if (race == "6" || race == "無腸") race = "woochan";
    else if (race == "7" || race == "釘靈") race = "dingling";
    else if (race == "8" || race == "刑天") race = "headless";
    else if (race == "9" || race == "雨師妾") race = "rainner";
    else if (race == "10" || race == "巫首") race = "malik";
    else if (race == "11" || race == "夜叉") race = "yaksa";
    else if (race == "12" || race == "阿修羅") race = "ashura";
    switch (race) {'''
modern_race_flow = (
    "private void show_race_menu (object ob)" in text
    and 'input_to ("get_race", ob, list);' in text
    and "private void get_race (string arg, object ob, string *list)" in text
)
if modern_race_flow:
    # ES2M 最新版已具備 input_to 文字輸入與 race list callback；保留其業力選種族流程。
    anchor = "private void show_race_menu (object ob) {"
    if text.count(anchor) != 1:
        raise SystemExit("EXPANSION APPLY FAIL：ES2M show_race_menu anchor 數量不符。")
    text = text.replace(anchor,
        "// ES2-KING PUBLIC CHARACTER TEXT INPUT／ES2M 已使用完整文字輸入與 race list callback。\n" + anchor, 1)
else:
    import re
    race_start = text.find("private void get_race")
    opts_start = text.rfind("mapping opts = ([", 0, race_start) if race_start >= 0 else -1
    switch_match = re.search(r'switch\s*\(\s*choice\s*\?\s*choice\s*:\s*race\s*\)\s*\{', text[race_start:]) if race_start >= 0 else None
    if opts_start < 0 or race_start < 0 or not switch_match:
        raise SystemExit("EXPANSION APPLY FAIL：找不到 Original get_email → get_race Race 區段。")
    switch_end = race_start + switch_match.end()
    text = text[:opts_start] + new + text[switch_end:]
    old_retry = '''        default:
                get_char ("get_race", 1, opts, ob);
                return;
        }
    
        int kar'''
    new_retry = '''        default:
                write ("請輸入編號 1-12 或種族 ID: ");
                input_to ("get_race", 0, ob);
                return;
        }
    
        int kar'''
    start = text.index("// ES2-KING PUBLIC CHARACTER TEXT INPUT")
    tail = text[start:]
    if old_retry not in tail:
        raise SystemExit("EXPANSION APPLY FAIL：找不到 Original get_race retry 區段。")
    tail = tail.replace(old_retry, new_retry, 1)
    text = text[:start] + tail
    text = text.replace('write ("\\r" CLR HIY "選擇 " + choice + " 這個種族會累積 " + kar + " 點業力。\\n" NOR);',
                        'write ("\\r" CLR HIY "選擇 " + (race == "human" ? "Human（人類）" : "Avatar（人類族）") + " 這個種族會累積 " + kar + " 點業力。\\n" NOR);', 1)
path.write_text(text)
PY
fi

# Race Label Migration／種族標籤遷移：已套用舊版 compatibility marker 的 Runtime
# 不會再進入上方區塊；只更新玩家顯示名，不改 Original avatar ID 或初始化規則。
python3 - "$LOGIN_D" <<'PY'
from pathlib import Path
import sys

path = Path(sys.argv[1])
text = path.read_text()
old = '  2. Avatar\\n請輸入編號 1-12 或種族 ID: '
new = '  2. Avatar（人類族）\\n請輸入編號 1-12 或種族 ID: '
if old in text:
    text = text.replace(old, new, 1)
old_mapping = '''    if (race == "1") race = "human";
    else if (race == "2") race = "avatar";'''
new_mapping = '''    if (race == "1" || race == "人類") race = "human";
    else if (race == "2" || race == "人類族") race = "avatar";'''
if old_mapping in text:
    text = text.replace(old_mapping, new_mapping, 1)
path.write_text(text)
PY

# KING Score Grid Bars／KING score 方格狀態條：只修改 Expansion Runtime 顯示層。
# Current／Effective／Maximum 仍沿用 Original tribar_graph 三值語意；不改 Statistic 或 Combat。
# 固定版 Original ES2 使用 score.c；兼容歷史 .lpc 命名。
SCORE_CMD="$TARGET/mudlib/cmds/usr/score.c"
if [[ ! -f "$SCORE_CMD" ]]; then SCORE_CMD="$TARGET/mudlib/cmds/usr/score.lpc"; fi
if [[ ! -f "$SCORE_CMD" ]]; then
  echo "EXPANSION APPLY FAIL：找不到 cmds/usr/score.c 或 score.lpc，無法套用 Score 方格條。" >&2
  exit 1
fi
SCORE_GRID_MARKER='ES2-KING SCORE GRID BARS'
if ! grep -Fq "$SCORE_GRID_MARKER" "$SCORE_CMD"; then
  python3 - "$SCORE_CMD" <<'PY'
from pathlib import Path
import sys

path = Path(sys.argv[1])
text = path.read_text()
text = text.replace(
    'string tribar_graph (string fill_char, string sep, string empty_char, int val, int eff, int max);',
    'string tribar_graph (string fill_char, string sep, string empty_char, int val, int eff, int max);\nstring score_grid_bar (string kind, string color, int val, int eff, int max); // ES2-KING SCORE GRID BARS'
)
text = text.replace(
    'NOR BGRN "%s" NOR "\\n\\n", line,\n        status_color(ob->query_stat("HP"), ob->query_stat_maximum("HP")),\n        ob->query_stat("HP"), ob->query_stat_maximum("HP"),\n        tribar_graph(" ", BRED, " ", ob->query_stat("HP"), ob->query_stat_effective("HP"), ob->query_stat_maximum("HP"))',
    'NOR "%s" NOR "\\n\\n", line,\n        status_color(ob->query_stat("HP"), ob->query_stat_maximum("HP")),\n        ob->query_stat("HP"), ob->query_stat_maximum("HP"),\n        score_grid_bar("HP", HIG, ob->query_stat("HP"), ob->query_stat_effective("HP"), ob->query_stat_maximum("HP"))'
)
text = text.replace(
    'NOR HIY "%s" NOR "\\n", line,\n            status_color (ob->query_stat("gin"), ob->query_stat_maximum ("gin")),\n            ob->query_stat ("gin"), ob->query_stat_maximum ("gin"),\n            tribar_graph ("%", YEL, ">",ob->query_stat ("gin"), ob->query_stat_effective ("gin"), ob->query_stat_maximum ("gin"))',
    'NOR "%s" NOR "\\n", line,\n            status_color (ob->query_stat("gin"), ob->query_stat_maximum ("gin")),\n            ob->query_stat ("gin"), ob->query_stat_maximum ("gin"),\n            score_grid_bar("GIN", HIR, ob->query_stat("gin"), ob->query_stat_effective("gin"), ob->query_stat_maximum("gin"))'
)
text = text.replace(
    'NOR HIR "%s" NOR "\\n", line,\n            status_color (ob->query_stat("kee"), ob->query_stat_maximum ("kee")),\n            ob->query_stat ("kee"), ob->query_stat_maximum ("kee"),\n            tribar_graph ("%", RED, ">", ob->query_stat ("kee"), ob->query_stat_effective ("kee"), ob->query_stat_maximum ("kee"))',
    'NOR "%s" NOR "\\n", line,\n            status_color (ob->query_stat("kee"), ob->query_stat_maximum ("kee")),\n            ob->query_stat ("kee"), ob->query_stat_maximum ("kee"),\n            score_grid_bar("KEE", HIB, ob->query_stat("kee"), ob->query_stat_effective("kee"), ob->query_stat_maximum("kee"))'
)
text = text.replace(
    'NOR HIB "%s" NOR "\\n", line,\n            status_color (ob->query_stat("sen"), ob->query_stat_maximum ("sen")),\n            ob->query_stat ("sen"), ob->query_stat_maximum ("sen"),\n            tribar_graph ("%", BLU, ">", ob->query_stat ("sen"), ob->query_stat_effective ("sen"), ob->query_stat_maximum ("sen"))',
    'NOR "%s" NOR "\\n", line,\n            status_color (ob->query_stat("sen"), ob->query_stat_maximum ("sen")),\n            ob->query_stat ("sen"), ob->query_stat_maximum ("sen"),\n            score_grid_bar("SEN", HIY, ob->query_stat("sen"), ob->query_stat_effective("sen"), ob->query_stat_maximum("sen"))'
)
needle='string tribar_graph (string fill_char, string sep, string empty_char, int val, int eff, int max) {'
helper=r'''// ES2-KING SCORE GRID BARS／純文字單 glyph 獨立方格；保留 Original current/effective/maximum 三值。
string score_grid_bar (string kind, string color, int val, int eff, int max) {
    int i, n_filled, n_effective;
    string bar = "ES2GRID:" + kind + ":";

    if (max <= 0) return "";

    n_filled = val * 28 / max;
    n_effective = eff * 28 / max;
    if (n_filled < 0) n_filled = 0;
    if (n_filled > 28) n_filled = 28;
    if (n_effective < n_filled) n_effective = n_filled;
    if (n_effective > 28) n_effective = 28;

    for (i = 0; i < 28; i++) {
        if (i < n_filled)
            bar += "F";
        else if (i < n_effective)
            bar += "E";
        else
            bar += "M";
    }
    return bar + ":END";
}

'''
if needle not in text:
    raise SystemExit("EXPANSION APPLY FAIL：找不到 Original tribar_graph，無法加入 score 方格條。")
text=text.replace(needle,helper+needle,1)
path.write_text(text)
PY
fi

# Command Reindex Compatibility／固定版 Original ES2 使用 cmd_d.c；兼容歷史 .lpc 命名。
COMMAND_D="$TARGET/mudlib/adm/daemons/cmd_d.c"
if [[ ! -f "$COMMAND_D" ]]; then COMMAND_D="$TARGET/mudlib/adm/daemons/cmd_d.lpc"; fi
if [[ ! -f "$COMMAND_D" ]]; then
  echo "EXPANSION APPLY FAIL：找不到 cmd_d.c 或 cmd_d.lpc，無法套用管理員指令索引。" >&2
  exit 1
fi
COMMAND_REHASH_MARKER='ES2-KING OWNER COMMAND REHASH'
if ! grep -Fq "$COMMAND_REHASH_MARKER" "$COMMAND_D"; then
  python3 - "$COMMAND_D" <<'PY'
from pathlib import Path
import sys

path = Path(sys.argv[1])
text = path.read_text()
marker = '    p = path - cached_path;'
patch = '''    // ES2-KING OWNER COMMAND REHASH／不擴張一般玩家搜尋路徑。
    if (member_array("/cmds/adm/", path) >= 0
    &&  member_array(verb, ({ "admin", "kingcreate", "kinghome", "kingmartial", "kingcanon" })) >= 0
    &&  file_size("/cmds/adm/" + verb + ".c") >= 0)
        cache[verb + ".c"] = ({ "/cmds/adm/" });

    p = path - cached_path;'''
if 'ES2-KING OWNER COMMAND REHASH' not in text:
    if marker not in text:
        raise SystemExit("EXPANSION APPLY FAIL：cmd_d.lpc 找不到 path cache 更新錨點。")
    text = text.replace(marker, patch, 1)
path.write_text(text)
PY
fi

# Selective Binary Cache Invalidation／選擇性二進位快取失效：只移除會遮蔽新版 logind、
# 指令索引或本次 Expansion 武學的特定舊 .b；其餘 Original binary cache 完整保留。
# 下一次 Boot 會重新編譯，COMMAND_D 則沿用 Original 的首次路徑自動 rehash。
for cached_binary in \
  "$TARGET/mudlib/bin/adm/daemons/logind.b" \
  "$TARGET/mudlib/bin/adm/daemons/cmd_d.b" \
  "$TARGET/mudlib/bin/adm/daemons/emoted.b" \
  "$TARGET/mudlib/bin/feature/char/command.b" \
  "$TARGET/mudlib/bin/std/race/humanoid.b" \
  "$TARGET/mudlib/bin/feature/attribute.b" \
  "$TARGET/mudlib/bin/adm/daemons/kingmartiald.b" \
  "$TARGET/mudlib/bin/adm/daemons/kadmind.b" \
  "$TARGET/mudlib/bin/cmds/std/perform.b" \
  "$TARGET/mudlib/bin/daemon/skill/kuxiao_force.b" \
  "$TARGET/mudlib/bin/daemon/skill/qisun_blade.b" \
  "$TARGET/mudlib/bin/daemon/skill/qishang_staff.b" \
  "$TARGET/mudlib/bin/d/arena/skill/lunmay.b" \
  "$TARGET/mudlib/bin/d/arena/npc/mei_hanshuang.b"
do
  if [[ -e "$cached_binary" ]]; then
    unlink "$cached_binary"
  fi
done

# Command Warm Load／指令預先載入：Neolith 第一次 call_other 新增 command object 時可能只完成載入；
# 將四個既有 Owner 指令加入 Generated Runtime preload，確保首次玩家輸入即可執行且無需手動 reload。
PRELOAD_FILE="$TARGET/mudlib/adm/etc/preload"
# Expansion Skill Warm Load／擴充技能預先載入：先註冊哭笑門心法與大邪七損刀，
# 讓第一次 perform 即可載入正確 daemon，不需要 Owner 手動 update／rehash。
for expansion_skill in kuxiao_force qisun_blade qishang_staff; do
  grep -Fqx "/daemon/skill/$expansion_skill" "$PRELOAD_FILE" \
    || printf '%s\n' "/daemon/skill/$expansion_skill" >> "$PRELOAD_FILE"
done
for arena_preload in /d/arena/skill/lunmay /d/arena/npc/mei_hanshuang; do
  grep -Fqx "$arena_preload" "$PRELOAD_FILE" || printf '%s\n' "$arena_preload" >> "$PRELOAD_FILE"
done
for owner_command in admin kingcreate kinghome kingmartial kingcanon kadmin kcreate khome kmartial kcanon kinfo kset kskill kclass kexp kmoney kitem klocate ksave khelp; do
  grep -Fqx "/cmds/adm/$owner_command" "$PRELOAD_FILE" \
    || printf '%s\n' "/cmds/adm/$owner_command" >> "$PRELOAD_FILE"
done

# Owner provisioning／擁有者授權配置：只在獨立 Expansion Runtime 登錄帳號 ID；密碼仍由 Original 登入系統建立、雜湊與驗證。
WIZLIST="$TARGET/mudlib/adm/etc/wizlist"
touch "$WIZLIST"
grep -Fqx 'king (admin)' "$WIZLIST" || printf '%s\n' 'king (admin)' >> "$WIZLIST"
# Expansion PASS 訊息移至所有相容補丁成功後，避免中途錯誤被誤讀為完成。


# KING Omega Display Order／僅針對 KING 的 inventory(i) 與 look 身上裝備。
# 使用獨立 helper，原始 ES2 檔案只在生成 Runtime 套用相容補丁，不改原始碼。
python3 - "$TARGET/mudlib" <<'PY'
from pathlib import Path
import sys
root = Path(sys.argv[1])

# ES2／Neolith 不同版本的檔案副檔名可能不同；選擇 Runtime 實際存在的版本。
def source_file(stem):
    for suffix in (".c", ".lpc"):
        candidate = root / (stem + suffix)
        if candidate.is_file():
            return candidate
    raise SystemExit("OMEGA ORDER FAIL：找不到 Runtime 來源檔 " + stem + "（.c/.lpc）。")

inventory = source_file("cmds/usr/inventory")
look = source_file("cmds/std/look")
marker = "ES2-KING OMEGA CANONICAL DISPLAY ORDER"
needle = "    inv = all_inventory(ob);"
replacement = """    inv = all_inventory(ob);
    // ES2-KING OMEGA CANONICAL DISPLAY ORDER：KING 七件神甲置前並按固定順序。
    if (ob->query("id") == "king")
        inv = call_other("/adm/daemons/omega_sortd", "ordered", inv);"""
s = inventory.read_text()
if marker not in s:
    if s.count(needle) != 1:
        raise SystemExit("OMEGA ORDER FAIL: inventory 原始入口已改動，停止補丁。")
    inventory.write_text(s.replace(needle, replacement, 1))

s = look.read_text()
needle = "    inv = all_inventory (obj);"
replacement = """    inv = all_inventory (obj);
    // ES2-KING OMEGA CANONICAL DISPLAY ORDER：look KING（含本人）同一順序。
    if (!obj->is_corpse() && obj->query("id") == "king")
        inv = call_other("/adm/daemons/omega_sortd", "ordered", inv);"""
if marker not in s:
    if s.count(needle) != 1:
        raise SystemExit("OMEGA ORDER FAIL: look_living 原始入口已改動，停止補丁。")
    look.write_text(s.replace(needle, replacement, 1))
PY

# P0 Inventory Persistence／依 Original F_AUTOLOAD 契約，先針對已確認的 ES2M 雪亭木劍進行最小範圍驗證。
# 不更動原始來源、不對全部物件啟用 autoload，也不保存管理員專用物件。
python3 - "$TARGET/mudlib/d/snow/npc/obj/woodsword.c" <<'PY'
from pathlib import Path
import sys
p = Path(sys.argv[1])
s = p.read_text()
marker = "// ES2-KING P0 WOODSWORD AUTOLOAD"
if marker not in s:
    anchor = 'inherit F_SWORD;'
    if s.count(anchor) != 1 or 'query_autoload(' in s:
        raise SystemExit("P0 AUTOLOAD FAIL: woodsword source contract changed")
    s = s.replace(anchor, anchor + """

// ES2-KING P0 WOODSWORD AUTOLOAD：僅保存實際持有的雪亭木劍，依 Original F_AUTOLOAD 重建。
int query_autoload() { return 1; }
void autoload(string param) { }
""" + marker, 1)
    p.write_text(s)
PY

# KING Cold Login Inventory／避免 admin 路徑或命令快取在登入初期攔截 i/inventory。
# 直接在角色指令入口委派 Original inventory；只影響唯一 admin king，不變更一般玩家指令優先序。
CHAR_COMMAND="$TARGET/mudlib/feature/char/command.c"
python3 - "$CHAR_COMMAND" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]); s=p.read_text()
marker='ES2-KING OWNER COLD LOGIN INVENTORY'
if marker not in s:
    anchor='    verb = query_verb();\n'
    if s.count(anchor)!=1: raise SystemExit('KING INVENTORY PATCH FAIL: command hook anchor changed')
    patch='''    verb = query_verb();

    // ES2-KING OWNER COLD LOGIN INVENTORY：KING 首次登入立即可查背包。
    // 避開 admin 命令路徑/快取差異；實際清單仍由 Original inventory 唯一來源產生。
    if( (verb == "i" || verb == "inventory")
    &&  this_object()->query("id") == "king"
    &&  wiz_level(this_object()) >= wiz_level("(admin)") )
        {
            mixed err;
            int result;
            err = catch(result = (int)call_other("/cmds/usr/inventory", "main", this_object(), arg));
            if( err ) {
                // Original inventory 根因記錄於 Driver log，不輸出到玩家畫面。\n                log_file("king_inventory_error", sprintf("KING inventory error: %O\\n", err));\n                {
                object *items;
                object item;
                string label;
                mixed failure;
                int k;
                items = all_inventory(this_object());
                for(k = 0; k < sizeof(items); k++) {
                item = items[k];
                if(!objectp(item)) continue;
                label = 0;
                failure = catch(label = (string)item->short());
                if(failure || !stringp(label) || label == "") failure = catch(label = (string)item->name());
                if(failure || !stringp(label) || label == "") label = sprintf("item #%d", k+1);
                write(label + "\\n");
                }
                }
                return 1;
            }
            return result;
        }
'''
    s=s.replace(anchor,patch,1)
    p.write_text(s)
PY

# ES2-KING OWNER INVENTORY INPUT BYPASS
# Preserve KING save and user aliases; bypass alias conversion only for owner i/inventory.
USER_INPUT="$TARGET/mudlib/obj/user.c"
python3 - "$USER_INPUT" <<'PY'
from pathlib import Path
import sys
p = Path(sys.argv[1])
s = p.read_text()
anchor = 'string process_input (string str) {'
if s.count(anchor) != 1:
    raise SystemExit('KING inventory input anchor mismatch')
replacement = anchor + '\n    // ES2-KING OWNER INVENTORY INPUT BYPASS\n    if( query("id") == "king" && wiz_level(this_object()) >= wiz_level("(admin)")\n    && (str == "i" || str == "inventory") ) return str;'
p.write_text(s.replace(anchor, replacement, 1))
PY

# Combat score growth is intentionally not injected here.
# Evidence: pinned Original has no generic damaging-hit combat gain; ES2M grants
# combat score on successful dodge/parry and martial-art score only for mapped
# non-basic martial arts. Import that behavior separately from ES2M evidence.


# ES2-KING 武學傷害參數／只修改生成 Runtime，保留 Repository 內 Original ES2 原始來源。
python3 "$(dirname "$0")/apply_king_martial_damage_formula.py" "$TARGET/mudlib"
echo "ES2-KING EXPANSION APPLY PASS／Expansion 與武學傷害參數已套用至獨立 Runtime：$TARGET"
