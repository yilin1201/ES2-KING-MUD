// rank.c — 武威軍營的軍階（軍人共通，含武者轉任的軍人與振武軍營的軍人）。
// 軍階依戰場功勳（military service）換算，不用升遷手續；軍餉、軍槍、軍械才限武威軍營軍人。
// 設計見 docs/AREA_WUWEI.md 第四節、docs/WUWEI_RANK_AND_GEAR.md。

#include <ansi.h>
#include "/d/wuwei/wuwei.h"

// 第 1～10 階；第 0 格不用。
private string *RANK_NAME = ({ 0, "侍衛", "守備", "游擊", "參領", "參將", "副將", "統領", "總兵", "將軍", "都督" });
private int *MERIT = ({ 0, 0, 1000, 4000, 12000, 30000, 50000, 80000, 120000, 170000, 250000 });
// 每歲軍餉：第 1～5 階是碎銀（兩），第 6～10 階是黃金（兩）。
private int *SALARY = ({ 0, 20, 40, 80, 150, 300, 4, 6, 10, 15, 25 });

void create() { seteuid(getuid()); }

int max_rank() { return 10; }

// 玩家（或軍人 NPC）的軍階，1～10。不是軍人的人也算第 1 階（只供派差等用途）。
int query_rank(object who)
{
    int merit, r;

    merit = who->query_score("military service");
    for( r = 10; r > 1; r-- )
        if( merit >= MERIT[r] ) return r;
    return 1;
}

string rank_name(int r)
{
    if( r < 1 ) r = 1;
    if( r > 10 ) r = 10;
    return RANK_NAME[r];
}

int rank_merit(int r) { return (r >= 1 && r <= 10) ? MERIT[r] : 0; }

// 軍槍階段：侍衛～游擊一階、參領與參將二階、副將與統領三階、總兵以上四階。
int spear_stage(int r)
{
    if( r <= 3 ) return 1;
    if( r <= 5 ) return 2;
    if( r <= 7 ) return 3;
    return 4;
}

string salary_text(int r)
{
    return (r <= 5 ? "碎銀" : "黃金") + chinese_number(SALARY[r]) + "兩";
}

// 發一歲的軍餉。
void pay_salary(object who, int r)
{
    object money;

    if( r < 1 ) r = 1;
    if( r > 10 ) r = 10;
    money = new(r <= 5 ? "/obj/money/silver" : "/obj/money/gold");
    money->set_amount(SALARY[r]);
    if( !money->move(who) ) money->move(environment(who));
}

// 稱號帶軍階：武威軍營的軍人，稱號「武威軍營＋軍階」。
void refresh_title(object who)
{
    if( !userp(who) || who->query("custom_faction") != FACTION ) return;
    who->set("title", "武威軍營" + rank_name(query_rank(who)));
}
