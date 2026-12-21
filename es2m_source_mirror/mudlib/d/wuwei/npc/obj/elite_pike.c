// 銳士破甲槍 — 武威軍營軍械（銳士套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <weapon.h>

inherit F_PIKE;

void create()
{
    set_name("銳士破甲槍", ({ "elite pike", "pike" }));
    set_weight(15700);
    init_damage(5, 10, 100, 4, "twohanded pike");

    if( !clonep() ) {
        set("wield_as", "twohanded pike");
        set("unit", "把");
        set("value", 25000);
        set("long",
            "槍頭窄而厚實，帶著三道血槽，專為刺穿敵人甲冑而鍛，\n"
            "槍桿以老白蠟木削成，握在手裡又沉又穩。\n");
        set("apply_weapon/twohanded pike", ([
            "parry": 5,
        ]));
    }
    setup();
}
