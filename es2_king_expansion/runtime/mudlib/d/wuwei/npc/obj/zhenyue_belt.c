// 鎮嶽腰帶 — 武威軍營軍械（鎮嶽套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_WAIST_EQ;

void create()
{
    set_name("鎮嶽腰帶", ({ "zhenyue belt", "belt" }));
    set_weight(800);
    setup_waist_eq();

    if( !clonep() ) {
        set("unit", "條");
        set("value", 25000);
        set("long",
            "玄鐵片連綴而成的腰帶，扣環以山形收尾，勒在腰間，立時覺得腰桿硬了幾分。\n");
        set("wear_as", "waist_eq");
        set("apply_armor/waist_eq", ([
            "armor": 14,
            "con": 2,
        ]));
    }

    setup();
}
