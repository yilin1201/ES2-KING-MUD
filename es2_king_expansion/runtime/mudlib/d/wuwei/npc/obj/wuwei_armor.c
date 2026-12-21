// 武威皮甲 — 武威軍營軍械（武威套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_ARMOR;

void create()
{
    set_name("武威皮甲", ({ "wuwei armor", "armor" }));
    set_weight(5000);
    setup_armor();

    if( !clonep() ) {
        set("unit", "件");
        set("value", 8000);
        set("long",
            "以硬牛皮縫成的軍甲，胸前釘著一排鐵片，雖然樸實，卻很耐用。\n");
        set("wear_as", "armor");
        set("apply_armor/armor", ([
            "armor": 12,
        ]));
    }

    setup();
}
