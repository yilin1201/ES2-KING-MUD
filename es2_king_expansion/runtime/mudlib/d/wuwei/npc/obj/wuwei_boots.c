// 武威軍靴 — 武威軍營軍械（武威套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_FEET_EQ;

void create()
{
    set_name("武威軍靴", ({ "wuwei boots", "boots" }));
    set_weight(2000);
    setup_feet_eq();

    if( !clonep() ) {
        set("unit", "雙");
        set("value", 2500);
        set("long",
            "厚底的牛皮軍靴，鞋幫縫得密密實實，走遠路也不磨腳。\n");
        set("wear_as", "feet_eq");
        set("apply_armor/feet_eq", ([
            "armor": 4,
        ]));
    }

    setup();
}
