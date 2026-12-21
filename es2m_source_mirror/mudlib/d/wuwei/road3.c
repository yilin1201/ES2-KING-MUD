// /d/wuwei/road3.c — 武威軍營：西南官道。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "西南官道");
    set("long", @LONG
官道自此折向西南，路面比先前窄了些，兩側是一望無際的田野，阡陌整齊得像棋盤。田裡農人的身影三三兩兩，與道上疾馳而過的快馬一靜一動，各走各的路，誰也不看誰一眼。
LONG
    );
    set("exits", ([
        "northeast" : __DIR__"road2",
        "southwest" : __DIR__"road4",
    ]));
    set("map/area", "水嵐縣");
    setup();
    replace_program(ROOM);
}
