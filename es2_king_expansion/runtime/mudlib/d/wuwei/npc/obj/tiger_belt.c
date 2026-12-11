// 虎賁腰帶 — 武威軍營軍械（虎賁套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_WAIST_EQ;

void create()
{
    set_name("虎賁腰帶", ({ "tiger belt", "belt" }));
    set_weight(800);
    setup_waist_eq();

    if( !clonep() ) {
        set("unit", "條");
        set("value", 15000);
        set("long",
            "黑皮為底，帶扣是一隻張口的虎頭，咬著一枚小小的銅環。\n");
        set("wear_as", "waist_eq");
        set("apply_armor/waist_eq", ([
            "armor": 10,
            "con": 1,
        ]));
    }

    setup();
}
