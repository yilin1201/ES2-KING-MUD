/* 歲痕槍 — 武威軍營主將宗定遠的兵器。唯一，槍類目前最強。數值見 docs/WUWEI_RANK_AND_GEAR.md 第四節。 */
#include <ansi.h>
#include <weapon.h>

// 唯一性：世上（玩家身上、容器、地上、當鋪）只會有一把；主將重生時
// 若它還在，主將就不會拿到，改拿百煉鐵槍（d/wuwei/npc/obj/bailian_pike）。
inherit F_UNIQUE;
inherit F_PIKE;

void create()
{
    set_name("\x1b[1;30m歲痕槍\x1b[m", ({ "suihen pike", "suihen", "pike" }));
    set_weight(21000);
    init_damage(5, 17, 150, 12, "twohanded pike");

    if( !clonep() ) {
        set("wield_as", "twohanded pike");
        set("unit", "把");
        set("value", 100000);
        set("long",
            "槍桿以百煉精鐵鑄成，通體烏沉沉的，近槍尖處刻著一道道細密的刻痕，\n"
            "每鎮守一年便添一道，如今已密密麻麻。\n"
            "槍纓被血浸得暗紅，洗不去，也沒人想洗。\n");
        set("apply_weapon/twohanded pike", ([
            "parry": 20,
            "attack": 20,
            "cor": 2,
        ]));
    }
    setup();
}
