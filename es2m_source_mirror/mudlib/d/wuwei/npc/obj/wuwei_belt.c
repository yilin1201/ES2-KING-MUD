// 武威腰帶 — 武威軍營軍械（武威套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_WAIST_EQ;

void create()
{
    set_name("武威腰帶", ({ "wuwei belt", "belt" }));
    set_weight(800);
    setup_waist_eq();

    if( !clonep() ) {
        set("unit", "條");
        set("value", 1500);
        set("long",
            "一條寬寬的牛皮腰帶，帶扣上鑄著一個小小的「武」字。\n");
        set("wear_as", "waist_eq");
        set("apply_armor/waist_eq", ([
            "armor": 3,
        ]));
    }

    setup();
}
