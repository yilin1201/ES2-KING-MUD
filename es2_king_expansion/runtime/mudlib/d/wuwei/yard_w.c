// /d/wuwei/yard_w.c — 武威軍營：校場西。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "校場西");
    set("long", @LONG
校場西頭砌著一座高臺，臺基以大塊青石壘成，一道石階陡陡地盤旋而上，階面被往來的靴底磨出了淺淺的凹痕。臺下的空地被踏得寸草不生，地上依稀還看得出畫過陣圖的線痕，雖已磨淡，仍是橫平豎直。
LONG
    );
    set("exits", ([
        "east" : __DIR__"yard",
        "north" : __DIR__"road_w",
        "westup" : __DIR__"muster",
    ]));
    set("objects", ([
        "/d/wuwei/npc/jiang_changying" : 1,
    ]));
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
