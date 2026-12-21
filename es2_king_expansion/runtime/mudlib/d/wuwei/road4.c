// /d/wuwei/road4.c — 武威軍營：驛亭。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "驛亭");
    set("long", @LONG
道旁搭著一座簡陋的驛亭，茅草頂歪歪斜斜，亭下幾條長凳旁擱著一口粗陶茶缸，缸沿搭著一隻木舀。店小二守著一口冒著熱氣的蒸籠，吆喝聲不高不低。過路的行商與江湖客三三兩兩歇在亭下，低聲說著前路的見聞，茶香混著馬汗氣味，倒也熱絡。
LONG
    );
    set("exits", ([
        "northeast" : __DIR__"road3",
        "southwest" : __DIR__"road5",
    ]));
    set("objects", ([
        "/d/wuwei/npc/waiter" : 1,
        "/d/wuwei/obj/tea_jar" : 1,
    ]));
    set("map/area", "水嵐縣");
    setup();
    replace_program(ROOM);
}
