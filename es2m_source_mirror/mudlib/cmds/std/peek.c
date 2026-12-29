// peek.c：偷窺伎倆。NEW
// 設計：docs/PEEK.md（依舊站 peek 重製）
//   盜賊專用。看出同一處的玩家或 NPC 身上帶了哪些東西，裝備著的與沒裝備的各隨機看到幾件。

#include <ansi.h>

inherit F_CLEAN_UP;

#define PEEK_SKILL   "peek"
#define HELP_FILE    "/docs/help/peek.txt"

void create() { seteuid(getuid()); }

// 比照偷襲暗算靠近時的判定：3 × (機敏 + 偷窺伎倆) 對上 警覺 + random(精)。
// 對方昏迷不醒時一定看得到。
int see_through(object me, object victim)
{
    if( !living(victim) ) return 1;
    return 3 * (me->query_attr("dex") + me->query_skill(PEEK_SKILL))
        >= victim->query_ability("awarness") + random(victim->query_stat("gin"));
}

// 只有對清醒的活人下手才算歷練；昏迷的人與練武用的假人學不到東西。
int worth_learning(object victim)
{
    return living(victim) && !victim->query("training_dummy") && !victim->query("TARGET_STAKE");
}

// 裝備著的：看到 random(件數) + 1 件，至少一件，隨機挑選、不重複（使用者指示，2026-12-27）。
object *glimpse_equipped(object *obs)
{
    object *seen, ob;
    int n;

    if( !sizeof(obs) ) return ({});
    seen = ({});
    n = random(sizeof(obs)) + 1;
    while( n-- > 0 ) {
        ob = obs[random(sizeof(obs))];
        seen += ({ ob });
        obs -= ({ ob });
    }
    return seen;
}

// 沒裝備的：從中隨機看到幾件（使用者同意，2026-12-27）：有東西就一定看到一件，
// 其餘每件各有 10 + 偷窺伎倆 / 2 % 的機會看到，伎倆 180 起全部看得到。
object *glimpse_carried(object *obs, int skill)
{
    object *seen, ob;

    if( !sizeof(obs) ) return ({});
    seen = ({ obs[random(sizeof(obs))] });
    foreach(ob in obs - seen)
        if( random(100) < 10 + skill / 2 ) seen += ({ ob });
    return seen;
}

// 裝備著的以「Ｖ」標示，和 look、inventory 一致。看到的錢財是整堆，short() 就是全數。
string item_line(object ob)
{
    if( ob->query("equipped") ) return HIY "Ｖ" + ob->short() + NOR;
    return "　" + ob->short();
}

int main(object me, string arg)
{
    object victim, *inv;
    int learn, skill;

    if( me->query_class() != "thief" && !wizardp(me) )
        return notify_fail("你不是盜賊，不懂得這種窺探他人行囊的門道。\n");
    if( me->query("life_form") == "ghost" )
        return notify_fail("人死了就一了百了，快去找城隍復活吧！\n");
    if( me->query_temp("block_msg/vision") )
        return notify_fail("你現在什麼也看不到！\n");
    if( me->is_busy() )
        return notify_fail("你現在沒有空！\n");
    if( !arg || arg == "" )
        return notify_fail("指令格式：peek <人物>\n");

    victim = present(arg, environment(me));
    if( !victim || !victim->is_character() || victim->is_corpse() || !victim->visible(me) )
        return notify_fail("你想窺探的對象不在這裡。\n");
    if( victim == me )
        return notify_fail("你自己身上有什麼東西，難道還要偷看？\n");
    if( wizardp(victim) && !wizardp(me) )
        return notify_fail("對方身上彷彿籠著一層雲霧，你什麼也瞧不出來。\n");
    if( me->query_stat("fatigue") >= me->query_stat_maximum("fatigue") )
        return notify_fail("你累得兩眼發花，實在沒有精神再去窺探別人。\n");

    // 疲勞每次增加 0 或 1（使用者指示，2026-12-27）。
    if( random(2) ) me->supplement_stat("fatigue", 1);
    me->start_busy(1);
    learn = worth_learning(victim);

    if( !see_through(me, victim) ) {
        // 對方不會察覺（使用者指示，2026-12-27）。
        tell_object(me, victim->name() + "似乎警惕心很高，" + gender_self(me) + "甚麼都沒發現。\n");
        if( learn ) me->improve_skill(PEEK_SKILL, random(me->query_attr("cor")) + 1);
        return 1;
    }

    inv = all_inventory(victim);
    if( !sizeof(inv) )
        tell_object(me, "你經過一番觀察，發現" + victim->name() + "身上什麼也沒帶。\n");
    else {
        skill = me->query_skill(PEEK_SKILL);
        inv = glimpse_equipped(filter_array(inv, (: $1->query("equipped") :)))
            + glimpse_carried(filter_array(inv, (: !$1->query("equipped") :)), skill);
        me->start_more_if_needed("你經過一番觀察，發現" + victim->name() + "身上攜帶這些東西：\n"
            + implode(map_array(inv, (: item_line :)), "\n") + "\n");
    }

    if( learn ) {
        me->improve_skill(PEEK_SKILL, COMBAT_D->int_formula_exp(me));
        // 偷窺能力：random(膽識) + random(悟性) × 2（使用者指示，2026-12-27）；
        // 沿用舊站規則，裝備提升的屬性不算。
        me->gain_score("peek ability", random(me->query_attr("cor", 1))
            + random(me->query_attr("int", 1)) * 2);
    }
    return 1;
}

// help peek 會先找到這個指令，所以直接顯示技能說明檔，內容只維護一份。
int help(object me)
{
    me->start_more_if_needed(read_file(HELP_FILE));
    return 1;
}
