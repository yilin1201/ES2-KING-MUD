/*---
description: 武威槍法（NEW 新版武功寫法）。武威軍營的軍陣之槍，只用雙手槍，講紀律、穩健；
             也能 enable 在招架上，格擋力道比一般格擋大，但不超過強力格擋。
             設計見 docs/martial_arts/武威槍法.md。
---*/
#include <ansi.h>
#include "/std/martial_art.h"

inherit "/std/martial_art";

#define FACTION "soldier.wuwei"
#define MOVE(x) "『" x "』"

private void create()
{
    seteuid(getuid());

    art_id    = "wuwei_pike";
    art_name  = "武威槍法";
    art_usage = "twohanded pike";
    art_desc  = "武威軍營的軍陣之槍。講究紀律與穩健，進退有度，"
                + "一桿長槍直進橫拒、分鋒掃蕩，守得住也打得出去；也能當招架用，格擋格外沉穩。";
    art_bonus = 0;

    moves = ({
        ([ "name": "長槍直進", "lvl": 0,  "attack": 7, "defense": 4, "force": 0, "bonus": 0,  "damage_type": "刺傷",
           "action": "$N雙手持槍前跨一步﹐腰胯一沉﹐" MOVE("長槍直進") "平平地刺向$n的$l" ]),
        ([ "name": "橫槍拒馬", "lvl": 0,  "attack": 6, "defense": 6, "force": 0, "bonus": 0,  "damage_type": "刺傷",
           "action": "$N槍桿橫在身前﹐左足釘地一招" MOVE("橫槍拒馬") "猛地向前一送﹐槍尖挑向$n的$l" ]),
        ([ "name": "左右分鋒", "lvl": 5,  "attack": 7, "defense": 4, "force": 1, "bonus": 0,  "damage_type": "刺傷",
           "action": "$N腰身一擰﹐槍尖朝左一晃又朝右一點﹐" MOVE("左右分鋒") "虛實莫測地直取$n的$l" ]),
        ([ "name": "平地風掃", "lvl": 10, "attack": 6, "defense": 5, "force": 1, "bonus": 0,  "damage_type": "瘀傷",
           "action": "$N一個墊步搶到近前﹐槍桿貼地一撥﹐使出" MOVE("平地風掃") "勾向$n的$l" ]),
        ([ "name": "抖槍破甲", "lvl": 20, "attack": 8, "defense": 3, "force": 2, "bonus": 5,  "damage_type": "刺傷",
           "action": "$N雙臂一送一收﹐" MOVE("抖槍破甲") "手腕猛抖﹐槍尖震出一團寒芒扎向$n的$l" ]),
        ([ "name": "陣前一擊", "lvl": 30, "attack": 6, "defense": 3, "force": 3, "bonus": 10, "damage_type": "刺傷",
           "action": "$N退半步蓄勢﹐忽地踏前雙手一送﹐" MOVE("陣前一擊") "快如驚雷般貫向$n的$l" ]),
    });

    /* 練成 10 級，練成時定力 +1、膽識 +1（見 skill_completed）。 */
    art_entry     = 10;
    art_entry_msg = "你終於練成了武威槍法。\n";

    /* 每級武術造詣 等級 × 10；41 級起武學之道 (等級 - 40) × 10（比照穹槍訣）。 */
    ma_coef  = 10;
    mm_start = 41;
    mm_minus = 40;
    mm_coef  = 10;

    DAEMON_D->register_skill_daemon("wuwei_pike");
    setup();
}

/* 雙手槍，也能當招架。 */
int valid_enable(string usage) { return usage == "twohanded pike" || usage == "parry"; }

/* 學習條件：武威軍營的軍人，不是武者轉任的（使用者定案，2026-11-26）。 */
int valid_learn(object me)
{
    if( !is_faction(me, FACTION) )
        return notify_fail("你不是武威軍營的軍人﹐武威槍法的路數你學不來。\n");
    if( me->query("soldier/from_fighter") )
        return notify_fail("你不是從平民入伍的﹐武威槍法的路數你學不來。\n");
    return 1;
}

/* 招架：拆招敘述（$n 是招架者，$N 是攻擊者）。沒有拿雙手槍時用系統預設敘述。 */
string parry_message(object me, object attacker, int full)
{
    object w;
    string wn;

    w = me->query_temp("weapon/twohanded pike");
    if( !objectp(w) ) return 0;
    wn = w->name();
    return ({
        "$n雙手橫槍一架﹐" + wn + "穩穩迎住$N的來勢",
        "$n退半步沉腰﹐" + wn + "往前一送﹐將$N的攻勢頂了回去",
        "$n槍桿一豎一旋﹐" + wn + "撥開了$N這一招",
        "$n腳下釘地一沉﹐" + wn + "平平壓住$N的兵刃",
    })[random(4)];
}

/* 格擋力道上限的倍率（feature/char/combat.c 的 parry_attack() 會詢問；使用者定案，2026-11-30）：
 * 略遜於強力格擋（對手有內功 ×5、沒有 ×2）：對手有內功 ×3，沒有 ×2。
 * 學過強力格擋的人不再加成（避免兩個疊起來超過強力格擋），倍率只取強力格擋的。 */
int parry_multiplier(object me)
{
    object ob;

    if( me->query_learn("heavy_parry") ) return 1;
    foreach(ob in me->query_enemy())
        if( objectp(ob) && ob->query_skill("force") > 0 ) return 3;
    return 2;
}

/* 練成：定力 +1、膽識 +1。 */
void skill_completed(object me, string skill)
{
    ::skill_completed(me, skill);
    if( !userp(me) || me->query("wuwei_pike/entry_bonus") ) return;
    me->set("wuwei_pike/entry_bonus", 1);
    me->set_attr("cps", me->query_attr("cps", 1) + 1);
    me->set_attr("cor", me->query_attr("cor", 1) + 1);
    tell_object(me, HIY "你的定力與膽識都提高了！\n" NOR);
}

/* 30、70、110、150、190 級定力 +1；40、80、120、160、200 級膽識 +1（各只給一次，使用者定案，2026-11-30）。 */
void skill_advanced(object me, string skill)
{
    int lv;

    ::skill_advanced(me, skill);
    if( !userp(me) ) return;
    lv = me->query_skill("wuwei_pike", 1);
    foreach(int step in ({ 30, 70, 110, 150, 190 })) {
        if( lv < step || me->query("wuwei_pike/cps_" + step) ) continue;
        me->set("wuwei_pike/cps_" + step, 1);
        me->set_attr("cps", me->query_attr("cps", 1) + 1);
        tell_object(me, HIY "你的定力提高了！\n" NOR);
    }
    foreach(int step in ({ 40, 80, 120, 160, 200 })) {
        if( lv < step || me->query("wuwei_pike/cor_" + step) ) continue;
        me->set("wuwei_pike/cor_" + step, 1);
        me->set_attr("cor", me->query_attr("cor", 1) + 1);
        tell_object(me, HIY "你的膽識提高了！\n" NOR);
    }
}
