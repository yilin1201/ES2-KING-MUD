// /d/wuwei/road7.c — 武威軍營：西南官道。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "西南官道");
    set("long", @LONG
道旁立著一座夯土的烽燧，頂上的瞭望口黑黝黝的，像一隻沉默的眼睛，牆根下還堆著幾捆沒燒完的柴草。四野空曠，只有官道一路向前伸去，沿途連棵遮蔭的樹也難找見。
LONG
    );
    set("exits", ([
        "northeast" : __DIR__"road6",
        "southwest" : __DIR__"road8",
    ]));
    set("map/area", "水嵐縣");
    setup();
    replace_program(ROOM);
}
