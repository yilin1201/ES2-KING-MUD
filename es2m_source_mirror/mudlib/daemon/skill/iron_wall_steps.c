/*---
description: 鐵壁身法。武威軍營軍人的閃躲步法，軍陣中進退有度、穩紮穩打；
             任務三（糧倉失火）的獎勵，限武威軍營軍人。設計見 docs/martial_arts/鐵壁身法.md。
---*/
#include <ansi.h>
inherit SKILL;

#define FACTION "soldier.wuwei"

/* 閃避敘述：接在對方出招敘述後面，只有閃過時才出現。$N 是出招的人，$n 是閃避的人。 */
string *dodge_actions = ({
    "$n雙足釘地一沉﹐上身微微後仰﹐$N這一招擦著衣襟過去",
    "$n踏著方正的步子斜退半步﹐不慌不忙地讓開了這招",
    "$n腰胯一擰﹐肩頭順勢一卸﹐把$N的勁道引向了身側",
    "$n進一步退兩步﹐步步踩在要緊的方位上﹐$N的攻勢全落了空",
    "$n沉肩墜肘﹐腳下移了三寸﹐便讓這一招差之毫釐",
    "$n穩穩側過身﹐像一堵牆在轉角處讓開﹐$N撲了個空",
});

private void create()
{
    seteuid(getuid());
    DAEMON_D->register_skill_daemon("iron_wall_steps");
    setup();
}

int valid_enable(string usage)
{
    return usage == "dodge";
}

/* 學習條件：武威軍營的軍人（使用者定案，2026-11-30）；取得靠任務三，武者轉任的軍人學不到。 */
int valid_learn(object me)
{
    if( me->query("custom_faction") != FACTION )
        return notify_fail("鐵壁身法只有武威軍營的軍人才能修練。\n");
    if( me->query("soldier/from_fighter") )
        return notify_fail("你不是從平民入伍的﹐鐵壁身法的路數你學不來。\n");
    return 1;
}

// 學成：照一般門檻累積到 10 級時 gain，直接練成 10 級。
int query_entry_level() { return 10; }

void skill_completed(object me, string sk)
{
    tell_object(me, HIY "你終於練成鐵壁身法。\n" NOR);
}

/* 每級獎勵（超過學成等級才給）：武術造詣 等級 × 10；41 級起武學之道 (等級 - 40) × 10；
 * 精上限 +1、氣上限 +1（iron_wall_steps/growth_level 記錄已給到第幾級）。 */
void skill_advanced(object me, string sk)
{
    int lv, done;

    if( !userp(me) ) return;
    lv = me->query_skill("iron_wall_steps", 1);
    if( lv <= 10 ) return;
    me->gain_score("martial art", lv * 10);
    if( lv > 40 ) me->gain_score("martial mastery", (lv - 40) * 10);

    if( !(done = me->query("iron_wall_steps/growth_level")) ) done = 10;
    if( done >= lv ) return;
    me->set("iron_wall_steps/growth_level", lv);
    for(done++; done <= lv; done++) {
        me->advance_stat("gin", 1);
        me->advance_stat("kee", 1);
    }
}

/* 閃避機率照 ES2 原本的公式，步法只提供有效閃躲值；這裡先選好一句閃避敘述。 */
int dodge_using(object me, int ability, int strength, object from)
{
    object attacker;

    if( objectp(me) && objectp(from) ) {
        attacker = from;
        if( !from->is_character()
        &&  objectp(environment(from)) && environment(from)->is_character() )
            attacker = environment(from);

        if( attacker->is_character() && attacker != me )
            attacker->set_temp("defend_message",
                dodge_actions[random(sizeof(dodge_actions))]);
    }

    return me->query_skill("dodge");
}
