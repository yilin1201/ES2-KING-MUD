inherit F_CLEAN_UP;

// 所有的毒（condition 名稱），heal 一次全部清掉（使用者指示，2026-12-29）。
// 新增毒的時候要加進來，tests/test_wizard_heal_poison.py 會檢查有沒有漏。
private string *POISONS = ({
    "poison",               // 一般的毒
    "blue_venom",           // 藍涎刀
    "hundred_poison",       // 百鬒寒鳩劍
    "maggot_poison",        // 骨蛆針
    "phoenix_poison",
    "rain_poison",          // 雨毒
    "skull_heart_poison",
    "wraith_poison",
    "blackteeth_gnaw",      // 黑齒族咬傷
});

// 其他負面狀態，也一併清掉（使用者指示，2026-12-29）。
private string *AILMENTS = ({
    "wuto_weaken_str",      // 五敗針法暫時削減的屬性：膂力、膽識、根骨、機敏、定力
    "wuto_weaken_cor",
    "wuto_weaken_con",
    "wuto_weaken_dex",
    "wuto_weaken_cps",
    "drunk",                // 喝醉
});

// 清掉 ob 身上 list 裡的狀態，傳回清了幾種。
private int cure(object ob, string *list)
{
    string cnd;
    int n;

    foreach(cnd in list)
        if( ob->query_condition(cnd) ) {
            ob->delete_condition(cnd);
            n++;
        }
    return n;
}

/* 清掉不是 condition 的負面狀態，傳回清了幾種（使用者指示，2026-12-29）。
 * 停頓只清「停幾回合」的那種（被震住、施招後等）；研讀、打坐、修練內功是自己在做的事，不打斷。 */
private int cure_temp(object ob)
{
    int n, sap;

    // 道術的餘火（daemon/skill/taoism-spells.c）
    if( ob->query_temp("taoism/burn") ) {
        ob->delete_temp("taoism/burn");
        n++;
    }
    // 太陰七損鞭的手麻（daemon/skill/moon_whip.c）：把被減的攻擊能力值還回去
    if( sap = ob->query_temp("moon_whip/sapped") ) {
        ob->add_temp("apply/attack", sap);
        ob->delete_temp("moon_whip/sapped");
        n++;
    }
    // 天邪虎嘯後的內息不順（daemon/skill/celestial_force.c）
    if( ob->query_temp("celestial/roar_blocked") ) {
        ob->delete_temp("celestial/roar_blocked");
        n++;
    }
    if( ob->is_busy() && intp(ob->query_busy()) ) {
        ob->interrupt(ob, "*heal");
        n++;
    }
    return n;
}

int main(object me, string str)
{
    object ob;
    int fatigue;
    string msg;

    seteuid(ROOT_UID);
    if(!str) return notify_fail("指令格式: heal <使用者>\n");

    ob = present(str, environment(me));
    if( !ob ) ob = LOGIN_D->find_body(str);
    if( !ob ) ob = me;

    // 先解毒再治療，免得治好之後毒又發作。
    msg = "$N用巫師的神力治療$n的傷勢";
    if( cure(ob, POISONS) ) msg += "，並化盡了體內的毒素";
    if( cure(ob, AILMENTS) + cure_temp(ob) ) msg += "，身上的不適也一掃而空";

    ob->heal_stat("gin", 9999);
    ob->heal_stat("kee", 9999);
    ob->heal_stat("sen", 9999);
    ob->heal_stat("HP", 9999);

    ob->supplement_stat("gin", 9999);
    ob->supplement_stat("kee", 9999);
    ob->supplement_stat("sen", 9999);
    ob->supplement_stat("HP", 9999);

    // 疲勞降 100（最低到 0）；沒有疲勞這項數值的 NPC 不處理。
    if( ob->query_stat_maximum("fatigue") > 0 ) {
        fatigue = ob->query_stat("fatigue") - 100;
        ob->set_stat_current("fatigue", fatigue < 0 ? 0 : fatigue);
    }

    // 精氣神補滿之後才叫醒，不然馬上又會昏過去；昏迷的人看不到訊息，所以先叫醒。
    if( ob->is_character() && !living(ob) ) ob->revive();

    // ok ..
    message_vision(msg + "。\n", me, ob);
    return 1;
}

int help(object me)
{
write(@HELP
指令格式 : heal <某人>

此指令可讓你(妳)將某人的精、氣、神、形體完全恢復，並降低疲勞 100；
身上中的毒不論幾種，都會一次全部清除，
五敗針法削減的屬性、醉意、餘火燒灼、手麻、內息不順與停頓也一併消除，
昏迷的人會立刻醒來。研讀、打坐等自己在做的事不會被打斷。
HELP
    );
    return 1;
}

