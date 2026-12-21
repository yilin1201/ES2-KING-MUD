// 鎮嶽重甲 — 武威軍營軍械（鎮嶽套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_ARMOR;

void create()
{
    set_name("鎮嶽重甲", ({ "zhenyue armor", "armor" }));
    set_weight(12000);
    setup_armor();

    if( !clonep() ) {
        set("unit", "件");
        set("value", 90000);
        set("long",
            "通體以玄鐵鍛成的重甲，肩、胸、腹層層護住，\n"
            "甲面刻著連綿的山嶽紋路，穿上它，便像一座移動的城牆。\n");
        set("wear_as", "armor");
        set("apply_armor/armor", ([
            "armor": 40,
            "parry": 15,
        ]));
    }

    setup();
}
