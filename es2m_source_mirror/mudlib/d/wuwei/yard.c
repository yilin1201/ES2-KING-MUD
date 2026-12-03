// /d/wuwei/yard.c — 武威軍營：校場。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "校場");
    set("long", @LONG
偌大的校場方圓百步，黃土夯得平整堅實，場心插著一桿高高的帥旗。一隊隊兵丁列陣操演，槍尖如林，步伐落地如悶雷滾過，連場邊的拴馬樁彷彿也隨之微微顫動。口令聲一起一落，不帶半點拖沓。
LONG
    );
    set("exits", ([
        "east" : __DIR__"yard_e",
        "west" : __DIR__"yard_w",
        "north" : __DIR__"road_c",
    ]));
    set("objects", ([
        "/d/wuwei/npc/captain" : 2,
    ]));
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
