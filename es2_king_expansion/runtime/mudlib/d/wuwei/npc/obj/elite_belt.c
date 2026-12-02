// 銳士腰帶 — 武威軍營軍械（銳士套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_WAIST_EQ;

void create()
{
    set_name("銳士腰帶", ({ "elite belt", "belt" }));
    set_weight(800);
    setup_waist_eq();

    if( !clonep() ) {
        set("unit", "條");
        set("value", 6000);
        set("long",
            "寬皮腰帶上嵌著幾枚銅釘，腰側留有掛囊與短刀的環扣。\n");
        set("wear_as", "waist_eq");
        set("apply_armor/waist_eq", ([
            "armor": 6,
        ]));
    }

    setup();
}
