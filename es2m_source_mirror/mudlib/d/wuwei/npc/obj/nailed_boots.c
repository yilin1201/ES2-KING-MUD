// 釘靴 — 任務三的奸細穿的靴子，靴底釘著鐵釘（docs/AREA_WUWEI.md 任務三）。
#include <armor.h>

inherit F_FEET_EQ;

void create()
{
    set_name("釘靴", ({ "nailed boots", "boots" }));
    set_weight(2000);
    setup_feet_eq();

    if( !clonep() ) {
        set("unit", "雙");
        set("value", 500);
        set("long", "一雙厚底的軍靴，靴底釘著一排鐵釘，走起路來喀喀作響。\n");
        set("wear_as", "feet_eq");
        set("apply_armor/feet_eq", ([
            "armor": 3,
        ]));
    }

    setup();
}
