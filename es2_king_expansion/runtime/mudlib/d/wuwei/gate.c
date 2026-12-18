// /d/wuwei/gate.c — 武威軍營：轅門。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "轅門");
    set("long", @LONG
營門前左右各插著一面高大的軍旗，黑底紅邊，正中繡著斗大的「武」字，旗杆粗如碗口。削尖的拒馬橫在路心，只留出一輛馬車通行的缺口，持槍守兵分立兩側，目光冷硬。門內操練聲隱隱傳來，整齊得像出自一人之口。
LONG
    );
    set("exits", ([
        "east" : __DIR__"road8",
        "west" : __DIR__"yard_e",
        "south" : __DIR__"recruit",
    ]));
    set("objects", ([
        "/d/wuwei/npc/gate_guard" : 2,
    ]));
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
