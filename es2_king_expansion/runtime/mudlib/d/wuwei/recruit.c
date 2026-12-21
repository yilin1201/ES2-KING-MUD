// /d/wuwei/recruit.c — 武威軍營：徵兵處。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "徵兵處");
    set("long", @LONG
轅門內側搭著一間營房，門前立著一塊半人高的青石，石面磨得發亮，刻滿了密密麻麻的名字。牆上貼著幾張泛黃的告示，字跡方正有力。前來報名的後生在此排著隊，神色裡有緊張，也有按捺不住的興奮。
LONG
    );
    set("exits", ([
        "north" : __DIR__"gate",
    ]));
    set("objects", ([
        "/d/wuwei/npc/lu_zhaoyuan" : 1,
        "/d/wuwei/obj/recruit_stone" : 1,
    ]));
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
