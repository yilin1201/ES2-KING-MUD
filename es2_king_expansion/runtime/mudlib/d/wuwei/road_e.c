// /d/wuwei/road_e.c — 武威軍營：東營道。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "東營道");
    set("long", @LONG
東邊的營道上飄著鐵鏽與藥草混雜的氣味，路邊堆著幾垛新削的箭杆與捆好的長槍，牆角的藥渣掃成一堆，隱約透出苦味。往來的兵丁神色各異，有人扛著軍械匆匆而過，也有人攙著同袍慢慢地走。
LONG
    );
    set("exits", ([
        "west" : __DIR__"road_c",
        "east" : __DIR__"hospital",
        "south" : __DIR__"yard_e",
    ]));
    set("objects", ([
        "/d/wuwei/npc/soldier" : 2,
    ]));
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
