// /d/wuwei/road5.c — 武威軍營：西南官道。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "西南官道");
    set("long", @LONG
官道兩旁每隔數十步便立著一根漆成暗紅的界樁，樁頭烙著軍營的印記，顯見此處已在武威軍營的轄地之內。路面上留著整齊的馬蹄印，一排一排，與先前散漫的車轍截然不同。
LONG
    );
    set("exits", ([
        "northeast" : __DIR__"road4",
        "southwest" : __DIR__"road6",
    ]));
    set("map/area", "水嵐縣");
    setup();
    replace_program(ROOM);
}
