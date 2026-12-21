// /d/wuwei/barracks.c — 武威軍營：營舍。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "營舍");
    set("long", @LONG
一排排通鋪以木板搭成，被褥疊得方方正正，像一塊塊豆腐乾。牆上釘著掛兵器的木釘，枕邊壓著家書與護身符，粗糙卻整齊。偶有兵丁坐在鋪沿上擦拭兵器，屋裡靜得出奇，只聽得見布巾摩擦鐵器的沙沙聲。
LONG
    );
    set("exits", ([
        "north" : __DIR__"stable",
        "south" : __DIR__"prison",
    ]));
    set("no_fight", 1);   // 安全區（使用者指示，2026-11-27）
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
