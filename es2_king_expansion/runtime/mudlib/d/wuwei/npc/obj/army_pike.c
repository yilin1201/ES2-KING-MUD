/* 武威軍槍 — 武威軍營軍人向軍需官領取的綁定兵器（docs/WUWEI_RANK_AND_GEAR.md 第二節）。
 *
 * 一人一把，階段（一～四階）依軍階決定；晉階跨過階段時，軍需官收回並刪除舊槍、發新槍。
 * 名稱可由玩家自取，記在主人身上（wuwei/spear/name），換槍、補領都沿用。
 * 綁定做法同雨師妾的小蛇（custom/race/obj/rainner_snake.c）：不能丟棄、給人、放進容器、被偷或賣掉，
 * 昏倒、死亡時拿不走、不掉進屍體，其他人無法裝備；登出時以 query_autoload() 存下階段與主人。
 */
#include <weapon.h>

inherit F_PIKE;

// 各階：({ 倍數, 範圍, 加成, 固定, 招架, 重量, 預設名稱, 說明 })
private mixed *STAGE = ({
    0,
    ({ 4, 11,  80,  4,  0, 15000, "武威制式槍",
       ({ "軍中發給新兵的制式長槍，槍桿近尾處烙著持槍人的軍籍，\n", "領了這桿槍，便再也離不開身。\n" }) }),
    ({ 5, 10, 100,  6,  3, 15700, "武威銳士槍",
       ({ "槍頭較制式槍更為修長，槍桿以老白蠟木削成，近尾處烙著持槍人的軍籍。\n" }) }),
    ({ 4, 14, 100,  7,  6, 17100, "武威虎賁槍",
       ({ "槍頭鑄成虎牙之形，槍纓是一綹紅毛，槍桿尾端烙著持槍人的軍籍。\n" }) }),
    ({ 5, 13, 100, 10, 10, 20000, "武威鎮嶽槍",
       ({ "通體烏鐵，槍頭寬厚，槍桿尾端烙著持槍人的軍籍與一座小小的山形印。\n" }) }),
});

private string owner_id;
private int stage;

void apply_stage(int s)
{
    mixed *st;
    object owner;
    string nm;

    if( s < 1 || s > 4 ) s = 1;
    stage = s;
    st = STAGE[s];
    if( query("equipped") ) this_object()->unequip();

    init_damage(st[0], st[1], st[2], st[3], "twohanded pike");
    set_weight(st[5]);
    set("apply_weapon/twohanded pike", st[4] > 0 ? ([ "parry": st[4] ]) : ([ ]));

    nm = st[6];
    if( owner_id && objectp(owner = environment()) && owner->query("id") == owner_id
    &&  stringp(owner->query("wuwei/spear/name")) && owner->query("wuwei/spear/name") != "" )
        nm = owner->query("wuwei/spear/name");
    set_name(nm, ({ "army pike", "pike" }));
    set("long", implode(st[7], ""));
}

void create()
{
    stage = 1;
    set_weight(15000);
    apply_stage(1);
    set("wield_as", "twohanded pike");
    set("unit", "把");
    set("value", 0);
    set("no_drop", "這桿軍槍烙著你的軍籍﹐不能離身。\n");
    set("no_steal", 1);
    set("army_pike", 1);
    setup();
}

int query_stage() { return stage; }
string query_owner_id() { return owner_id; }

// 領槍：軍需官先指定階段與主人，再把槍交給主人。
void set_stage(int s) { apply_stage(s); }

void set_owner(object who)
{
    owner_id = who->query("id");
    apply_stage(stage);
}

// 玩家改名後（軍需官問過名字），重新套用名稱。
void refresh_name() { apply_stage(stage); }

string query_autoload() { return stage + "," + owner_id; }

void autoload(string param)
{
    int s;
    string id;

    if( sscanf(param, "%d,%s", s, id) == 2 ) {
        owner_id = id;
        apply_stage(s);
    }
}

// 只能待在主人身上（owner_id 還沒指定時，例如剛產生、剛從存檔還原，什麼都可以放）。
varargs int move(mixed dest, int silently)
{
    if( stringp(dest) ) dest = find_object(dest);
    if( owner_id && (!objectp(dest) || !userp(dest) || dest->query("id") != owner_id) )
        return notify_fail("這桿軍槍烙著主人的軍籍﹐不肯離開。\n");
    return ::move(dest, silently);
}

varargs int wield(string as_skill)
{
    object owner = environment();

    if( !owner_id || !owner || owner->query("id") != owner_id )
        return notify_fail("這桿軍槍只認得自己的主人。\n");
    return ::wield(as_skill);
}
