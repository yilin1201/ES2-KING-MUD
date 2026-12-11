// 銳士戰靴 — 武威軍營軍械（銳士套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_FEET_EQ;

void create()
{
    set_name("銳士戰靴", ({ "elite boots", "boots" }));
    set_weight(3000);
    setup_feet_eq();

    if( !clonep() ) {
        set("unit", "雙");
        set("value", 10000);
        set("long",
            "鞋底釘了防滑的鐵片，鞋面包著一層硬皮，踩在石地上腳步格外沉穩。\n");
        set("wear_as", "feet_eq");
        set("apply_armor/feet_eq", ([
            "armor": 10,
        ]));
    }

    setup();
}
