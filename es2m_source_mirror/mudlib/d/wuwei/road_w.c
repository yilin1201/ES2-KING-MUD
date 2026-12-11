// /d/wuwei/road_w.c — 武威軍營：西營道。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "西營道");
    set("long", @LONG
西邊的營道被馬蹄與輪轍壓得坑坑窪窪，空氣裡混著草料的清氣與柴煙味，聞著竟有幾分人間煙火。牆根下橫七豎八地擱著拴馬的木樁與喂料的石槽，磨得光溜溜的，一看便知用了許多年頭。
LONG
    );
    set("exits", ([
        "east" : __DIR__"road_c",
        "west" : __DIR__"stable",
        "north" : __DIR__"kitchen",
        "south" : __DIR__"yard_w",
    ]));
    set("objects", ([
        "/d/wuwei/npc/soldier" : 2,
    ]));
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
