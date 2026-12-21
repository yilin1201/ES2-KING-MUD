// 鎮嶽戰靴 — 武威軍營軍械（鎮嶽套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_FEET_EQ;

void create()
{
    set_name("鎮嶽戰靴", ({ "zhenyue boots", "boots" }));
    set_weight(3000);
    setup_feet_eq();

    if( !clonep() ) {
        set("unit", "雙");
        set("value", 42000);
        set("long",
            "玄鐵包底的戰靴，靴面刻著山紋，踏地時如巨石落地，穩穩當當。\n");
        set("wear_as", "feet_eq");
        set("apply_armor/feet_eq", ([
            "armor": 22,
        ]));
    }

    setup();
}
