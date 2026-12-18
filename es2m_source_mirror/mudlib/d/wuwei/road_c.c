// /d/wuwei/road_c.c — 武威軍營：中軍道。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "中軍道");
    set("long", @LONG
一條寬闊的石板路貫穿營區中央，兩側的營帳排得方方正正，連帳繩的鬆緊都彷彿量過一般。巡營的兵丁成隊走過，靴底踏在石板上，聲音整齊而單調，聽久了竟有幾分催人挺直腰桿。
LONG
    );
    set("exits", ([
        "west" : __DIR__"road_w",
        "east" : __DIR__"road_e",
        "north" : __DIR__"tent_main",
        "south" : __DIR__"yard",
    ]));
    set("objects", ([
        "/d/wuwei/npc/soldier" : 2,
    ]));
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
