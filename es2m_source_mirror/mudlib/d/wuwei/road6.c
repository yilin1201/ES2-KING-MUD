// /d/wuwei/road6.c — 武威軍營：西南官道。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "西南官道");
    set("long", @LONG
官道在此跨過一道淺淺的溪溝，一座青石小橋拱起如弓，橋欄被往來行人磨得油亮，橋腳的石縫間長滿了青苔。溪水潺潺，兩岸蘆葦叢生，水氣帶著幾分涼意，連路上的塵土也比別處輕了許多。
LONG
    );
    set("exits", ([
        "northeast" : __DIR__"road5",
        "southwest" : __DIR__"road7",
    ]));
    set("map/area", "水嵐縣");
    setup();
    replace_program(ROOM);
}
