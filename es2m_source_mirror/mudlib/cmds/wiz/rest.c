// /cmds/wiz/rest.c — 巫師直接復活在場的鬼魂玩家，並讓他處於潛行狀態（使用者指示，2026-12-27）。
//
// - 復活沿用 CHAR_D->make_living()，跟 resurrect 指令一樣立即醒著；差別是只找在場的人，復活後多了潛行。
// - 潛行用遊戲現有的躲藏狀態（pending/hidden），數值遠高於任何警覺，不會被看見。
// - 走路離開（go）、動手攻擊等，遊戲原本就會清掉躲藏。被抓走、傳送這類不經過 go 的移動不會清，
//   所以這裡每 2 秒看一次，人不在原地就清掉，免得一直帶著看不見的狀態到處跑。

#include <ansi.h>
#include <command.h>

inherit F_CLEAN_UP;

// 佛化（daemon/condition/fohua.c）用 100000，這裡差一點，才認得出是自己給的。
#define HIDDEN          99999
#define CHECK_DELAY     2

private mapping watching = ([]);    // 復活的玩家 : 復活時所在的地方

void create() { seteuid(getuid()); }

// 還有人要看著時不能被清掉。
int clean_up()
{
    if( sizeof(watching) ) return 1;
    return ::clean_up();
}

void check_moved()
{
    object ob;

    foreach(ob in keys(watching)) {
        if( !objectp(ob) ) continue;
        // 躲藏已經被清掉，或換成玩家自己的潛行：不必再看。
        if( ob->query_temp("pending/hidden") != HIDDEN ) {
            map_delete(watching, ob);
            continue;
        }
        if( environment(ob) == watching[ob] ) continue;
        ob->delete_temp("pending/hidden");
        map_delete(watching, ob);
    }
    watching = filter(watching, (: objectp($1) :));
    if( sizeof(watching) ) call_out("check_moved", CHECK_DELAY);
}

int main(object me, string arg)
{
    object ob, *obs;

    SECURED_WIZARD_COMMAND;

    if( !arg ) return notify_fail("指令格式: rest <玩家 ID>\n");
    if( !environment(me) ) return notify_fail("這裡沒有這個玩家。\n");

    // 只找玩家，免得找到同名的屍體或人物。
    obs = filter(all_inventory(environment(me)), (: userp($1) && $1->id($(arg)) :));
    if( !sizeof(obs) ) return notify_fail("這裡沒有這個玩家。\n");
    ob = obs[0];

    if( ob->query("life_form") != "ghost" )
        return notify_fail(ob->name() + "並沒有死，不需要復活。\n");

    seteuid(getuid());
    // 幫眾還陽：信物整理成剛好一個（與廟裡的漩渦相同）。
    "/daemon/misc/clan_d"->ensure_symbol(ob);
    if( !CHAR_D->make_living(ob) ) return notify_fail("復活沒有成功。\n");

    // make_living() 會清空暫存狀態，所以潛行要在復活之後才設。
    ob->set_temp("pending/hidden", HIDDEN);
    watching[ob] = environment(ob);
    if( find_call_out("check_moved") < 0 ) call_out("check_moved", CHECK_DELAY);

    // 只有當事人與巫師知道，不讓在場的人發現。
    tell_object(ob, HIY "\n一股暖流湧遍全身，你又活了過來。\n" NOR
        "你屏息藏身暗處，只要不離開原地，便沒有人會發覺。\n");
    if( ob != me )
        tell_object(me, "你讓" + ob->name() + "活了過來，並隱去了身形。\n");

    log_file("static/REST", sprintf("%s(%s) rest %s(%s) 在 %s at %s\n",
        me->name(1), geteuid(me), ob->name(1), geteuid(ob),
        file_name(environment(ob)), ctime(time())));
    return 1;
}

int help(object me)
{
    write(@HELP
指令格式 : rest <玩家 ID>

立即復活在場的鬼魂玩家，並讓他處於潛行狀態，在場的人不會察覺。
潛行狀態在他離開原地後解除；動手攻擊也會現身。

不在場的玩家請先用 summon 抓過來，或改用 resurrect（復活後不潛行）。
HELP
    );
    return 1;
}
