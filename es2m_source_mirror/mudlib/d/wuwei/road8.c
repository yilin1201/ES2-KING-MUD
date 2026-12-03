// /d/wuwei/road8.c — 武威軍營：官道岔口。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "官道岔口");
    set("long", @LONG
官道在這裡分出一條較窄的岔路，岔路盡頭的營門前高高插著軍旗，黑底紅邊，旗上斗大的「武」字老遠便看得見。官道主幹則繼續斜斜地向西南延伸，一路通往京畿。
LONG
    );
    set("exits", ([
        "northeast" : __DIR__"road7",
        "west" : __DIR__"gate",
    ]));
    set("map/area", "水嵐縣");
    setup();
    replace_program(ROOM);
}
