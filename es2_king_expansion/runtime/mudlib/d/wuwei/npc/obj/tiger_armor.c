// 虎賁鱗甲 — 武威軍營軍械（虎賁套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_ARMOR;

void create()
{
    set_name("虎賁鱗甲", ({ "tiger armor", "armor" }));
    set_weight(5000);
    setup_armor();

    if( !clonep() ) {
        set("unit", "件");
        set("value", 52000);
        set("long",
            "以一片片鐵鱗疊成的重甲，胸前鑄著猛虎撲食的紋樣，\n"
            "披在身上沉甸甸的，卻護得周身嚴嚴實實。\n");
        set("wear_as", "armor");
        set("apply_armor/armor", ([
            "armor": 32,
            "parry": 10,
        ]));
    }

    setup();
}
