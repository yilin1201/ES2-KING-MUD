// /d/wuwei/tent_staff.c — 武威軍營：軍師帳。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "軍師帳");
    set("long", @LONG
帳中四壁堆滿竹簡與卷冊，一張長案上擺著硯臺、算籌與一盤擺到一半的沙盤，案角壓著一冊翻舊的名冊。墨香與炭火氣混在一處，四下十分安靜，只聽得見紙頁翻動的細響。
LONG
    );
    set("exits", ([
        "west" : __DIR__"tent_main",
        "east" : __DIR__"armory",
    ]));
    set("objects", ([
        "/d/wuwei/npc/han_muzhi" : 1,
    ]));
    set("map/area", "武威軍營");
    setup();
}

varargs int do_look(object me, string arg)
{
    if( arg == "名冊" ) {
        write("名冊上每個名字旁都有一行簽押的小字，字跡各異，\n"
              "有的方正，有的飛揚，筆畫收尾處各有各的習慣。\n");
        return 1;
    }
    return ::do_look(me, arg);
}
