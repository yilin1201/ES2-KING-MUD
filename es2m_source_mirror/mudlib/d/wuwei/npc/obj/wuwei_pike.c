// 武威長槍 — 武威軍營軍械（武威套）。數值與價格見 docs/WUWEI_RANK_AND_GEAR.md。
#include <weapon.h>

inherit F_PIKE;

void create()
{
    set_name("武威長槍", ({ "wuwei pike", "pike" }));
    set_weight(15000);
    init_damage(4, 10, 80, 3, "twohanded pike");

    if( !clonep() ) {
        set("wield_as", "twohanded pike");
        set("unit", "把");
        set("value", 12000);
        set("long",
            "丈餘的白蠟桿長槍，鐵槍頭磨得雪亮，是武威營步卒的制式兵器。\n");
    }
    setup();
}
