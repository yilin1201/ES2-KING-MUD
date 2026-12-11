// /d/wuwei/muster.c — 武威軍營：點兵臺。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "點兵臺");
    set("long", @LONG
站在這座用幾百塊巨石砌成的點兵臺上﹐望著下面士兵在飛揚塵土中操練﹐確實有一種難以名狀的感覺。這種感覺再加上軍營裡獨有的戰鼓聲以及從不停斷的喊殺聲﹐真的猶如在空中觀看一場千軍萬馬的混戰一般。
LONG
    );
    set("exits", ([
        "eastdown" : __DIR__"yard_w",
    ]));
    set("map/layer", "點兵臺");
    set("objects", ([
        "/d/wuwei/npc/fan_tieshan" : 1,
    ]));
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
