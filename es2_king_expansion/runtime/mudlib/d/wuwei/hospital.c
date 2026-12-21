// /d/wuwei/hospital.c — 武威軍營：傷兵營。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "傷兵營");
    set("long", @LONG
營帳裡擺著一排排草墊床鋪，躺著不少裹著繃帶的傷兵，低低的呻吟與藥罐的咕嚕聲此起彼落。濃重的藥味裡摻著一絲血腥氣，連空氣都彷彿沉了幾分，倒讓人不由得放輕了腳步。
LONG
    );
    set("exits", ([
        "north" : __DIR__"armory",
        "west" : __DIR__"road_e",
    ]));
    set("no_fight", 1);   // 安全區（使用者指示，2026-11-27）
    set("objects", ([
        "/d/wuwei/npc/hua_jisheng" : 1,
    ]));
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
