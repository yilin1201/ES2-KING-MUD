// 鎮嶽斷嶽槍 — 武威軍營軍械（鎮嶽套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <weapon.h>

inherit F_PIKE;

void create()
{
    set_name("鎮嶽斷嶽槍", ({ "zhenyue pike", "pike" }));
    set_weight(20000);
    init_damage(5, 13, 100, 8, "twohanded pike");

    if( !clonep() ) {
        set("wield_as", "twohanded pike");
        set("unit", "把");
        set("value", 95000);
        set("long",
            "通體烏鐵的長槍，槍頭寬厚如斧，槍桿沉重，\n"
            "傳說一槍刺出，足以截斷山崖，因此得名。\n");
        set("apply_weapon/twohanded pike", ([
            "parry": 15,
            "attack": 15,
        ]));
    }
    setup();
}
