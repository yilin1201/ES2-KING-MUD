// /d/wuwei/road1.c — 武威軍營：南郊官道。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "南郊官道");
    set("long", @LONG
出了水嵐南門，一條夯得結實的官道向南延伸，路面被車輪碾出兩道深淺不一的轍痕。道旁垂柳一棵接著一棵，樹蔭下常有挑擔的小販歇腳，叫賣聲與城門口的人語混在一處，走得愈遠才漸漸稀薄。
LONG
    );
    set("exits", ([
        "north" : "/d/swaylan/south_gate",
        "south" : __DIR__"road2",
    ]));
    set("map/area", "水嵐縣");
    setup();
    replace_program(ROOM);
}
