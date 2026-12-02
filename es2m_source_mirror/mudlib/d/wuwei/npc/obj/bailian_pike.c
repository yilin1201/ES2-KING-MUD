/* 百煉鐵槍 — 歲痕槍被取走時，武威軍營主將改拿的替代槍。數值見 docs/WUWEI_RANK_AND_GEAR.md 第四節。 */
#include <weapon.h>

inherit F_PIKE;

void create()
{
    set_name("百煉鐵槍", ({ "bailian pike", "pike" }));
    set_weight(18000);
    init_damage(5, 14, 100, 9, "twohanded pike");

    if( !clonep() ) {
        set("wield_as", "twohanded pike");
        set("unit", "把");
        set("value", 40000);
        set("long",
            "以百煉精鐵鍛成的長槍，槍頭修長，槍桿勻稱沉手，是武威軍中少見的好兵器。\n");
        set("apply_weapon/twohanded pike", ([
            "parry": 15,
            "attack": 10,
        ]));
    }
    setup();
}
