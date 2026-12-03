// 銳士鎖甲 — 武威軍營軍械（銳士套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <armor.h>

inherit F_ARMOR;

void create()
{
    set_name("銳士鎖甲", ({ "elite armor", "armor" }));
    set_weight(8000);
    setup_armor();

    if( !clonep() ) {
        set("unit", "件");
        set("value", 25000);
        set("long",
            "一件環環相扣的鎖子甲，內襯厚棉，肩頭加了一副小小的鐵肩，\n"
            "是從營中好手裡挑出來的銳士才配得上的甲冑。\n");
        set("wear_as", "armor");
        set("apply_armor/armor", ([
            "armor": 24,
            "parry": 5,
        ]));
    }

    setup();
}
