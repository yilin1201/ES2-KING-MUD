// 虎賁破陣槍 — 武威軍營軍械（虎賁套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <weapon.h>

inherit F_PIKE;

void create()
{
    set_name("虎賁破陣槍", ({ "tiger pike", "pike" }));
    set_weight(17100);
    init_damage(4, 14, 90, 5, "twohanded pike");

    if( !clonep() ) {
        set("wield_as", "twohanded pike");
        set("unit", "把");
        set("value", 52000);
        set("long",
            "槍頭呈三稜錐形，鋒銳無比，槍纓以虎尾毛染紅，\n"
            "專為衝陣破敵而鍛，一槍遞出，勁風先至。\n");
        set("apply_weapon/twohanded pike", ([
            "parry": 10,
            "attack": 10,
        ]));
    }
    setup();
}
