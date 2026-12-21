// 虎賁戰靴 — 武威軍營軍械（虎賁套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_FEET_EQ;

void create()
{
    set_name("虎賁戰靴", ({ "tiger boots", "boots" }));
    set_weight(3000);
    setup_feet_eq();

    if( !clonep() ) {
        set("unit", "雙");
        set("value", 24000);
        set("long",
            "精鋼包頭的戰靴，鞋底嵌著鐵釘，踏在地上沉如擂鼓。\n");
        set("wear_as", "feet_eq");
        set("apply_armor/feet_eq", ([
            "armor": 15,
        ]));
    }

    setup();
}
