// /d/wuwei/road2.c — 武威軍營：南郊官道。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "南郊官道");
    set("long", @LONG
官道在這裡微微轉向，路邊立著一塊被磨得模糊的里程石，石面上依稀還認得出「水嵐」兩個字。田埂縱橫，一塊塊田地劃得方方正正，空曠的田野上只有車馬揚起的塵土，久久不散。
LONG
    );
    set("exits", ([
        "north" : __DIR__"road1",
        "southwest" : __DIR__"road3",
    ]));
    set("map/area", "水嵐縣");
    setup();
    replace_program(ROOM);
}
