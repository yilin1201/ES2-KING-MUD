/* 巫師指令 power：替人加持五分鐘。NEW（使用者指示，2026-12-29）
 *   屬性：膂力、膽識、悟性、慧根、定力各 +30（跟五雷術加持同樣五項；機敏、根骨、靈性不加）。
 *   戰鬥：驚異霸甲針＋驚異霸氣針，以針法 200 級替別人施針的數值合計
 *         （daemon/skill/amazing-needle.c 的 needle_apply()）：
 *         霸甲 護甲 50、防禦 40、傷害 10、攻擊 20；霸氣 傷害 50、攻擊 40、護甲 10、防禦 20，合計各 60。
 * 再下一次只重新計時，不會疊加。效果記在 daemon/condition/wizard_power.c。
 */
#include <ansi.h>
#include <command.h>

inherit F_CLEAN_UP;

#define CND       "wizard_power"
#define DURATION  300     // 秒
#define ATTR      30
#define COMBAT    60

int main(object me, string str)
{
    object ob;

    SECURED_ARCH_COMMAND;

    seteuid(ROOT_UID);
    if( !str || str == "" ) return notify_fail("指令格式：power <某人>\n");

    if( str == "me" ) ob = me;
    if( !ob ) ob = present(str, environment(me));
    if( !ob ) ob = LOGIN_D->find_body(str);
    if( !ob || !ob->is_character() ) return notify_fail("找不到這個人。\n");

    ob->set_condition(CND, ([
        "apply": ([
            "str": ATTR, "cor": ATTR, "int": ATTR, "wis": ATTR, "cps": ATTR,
            "attack": COMBAT, "defense": COMBAT, "damage": COMBAT, "armor": COMBAT,
        ]),
        "until":  time() + DURATION,
        "serial": time() * 1000 + random(1000),
    ]));

    message_vision(HIY "$N將神力灌注在$n身上﹐剎時筋骨錚錚作響﹐渾身氣勢暴漲！\n" NOR, me, ob);
    return 1;
}

int help(object me)
{
write(@HELP
指令格式：power <某人>

替某人加持五分鐘：
    膂力、膽識、悟性、慧根、定力     各 +30
    攻擊、防禦、傷害、護甲           各 +60（等於霸甲、霸氣兩針一起）
再下一次會重新計時五分鐘，不會疊加。
HELP
    );
    return 1;
}
