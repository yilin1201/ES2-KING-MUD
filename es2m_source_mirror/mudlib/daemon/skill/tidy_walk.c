/*---
description: 天邪凌潮功（tidy walk）。雪吟莊的縱躍閃躲之法，五式取凌潮心法的潮水意象；
             沒有特殊能力，閃避機率照 ES2 原本公式。
             設計見 docs/martial_arts/雪吟莊_武功.md（使用者定案，2026-12-27）。
---*/
#include <ansi.h>
inherit SKILL;

#define FACTION "fighter.snow"

/* 閃避敘述：接在對方出招敘述後面，只有閃過時才出現。
 * $N 是出招的人，$n 是閃避的人。五式閃避率相當，隨機選一句。 */
string *dodge_actions = ({
    "$n腳跟一旋﹐使出「潮生半月」身子斜斜盪開﹐$N這招撲了個空",
    "$n不待$N招老﹐一式「千尺退潮」倏地向後滑出丈許",
    "$n雙足一蹬縱上半空﹐一招「凌空踏浪」﹐落地時已在$N身後",
    "$n貼著$N的來勢一個迴旋﹐正是「暗潮回瀾」﹐這一招擦著衣角落了空",
    "$n足下連點﹐「疊浪千重」身影忽左忽右﹐$N竟不知該往哪裡出手",
});

private void create()
{
    seteuid(getuid());
    DAEMON_D->register_skill_daemon("tidy walk");
    setup();
}

int valid_enable(string usage)
{
    return usage == "dodge";
}

/* 學習條件：雪吟莊弟子（拜師就能學）。 */
int valid_learn(object me)
{
    if( userp(me) && me->query("custom_faction") != FACTION )
        return notify_fail("你不是雪吟莊弟子﹐無法修練天邪凌潮功。\n");
    return 1;
}

// 學成：照一般門檻累積到 10 級時 gain，直接練成 10 級。
int query_entry_level() { return 10; }

void skill_completed(object me, string sk)
{
    tell_object(me, HIY "你練成了天邪凌潮功。\n" NOR);
}

/* 每級獎勵（學成那一級起）：武術造詣 等級 × 10；41 級起武學之道 (等級 - 40) × 10。 */
void skill_advanced(object me, string sk)
{
    int lv;

    if( !userp(me) ) return;
    lv = me->query_skill("tidy walk", 1);
    if( lv < 10 ) return;
    me->gain_score("martial art", lv * 10);
    if( lv > 40 ) me->gain_score("martial mastery", (lv - 40) * 10);
}

/*
 * 閃避機率照 ES2 原本的公式，身法只提供有效閃避值。
 * 這裡先選好一句閃避敘述交給出招的一方；戰鬥程式只有在真的閃過時
 * 才會把這句接到出招敘述後面。
 */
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
