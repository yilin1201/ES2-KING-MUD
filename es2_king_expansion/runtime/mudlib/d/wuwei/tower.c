// /d/wuwei/tower.c — 武威軍營：瞭望箭樓。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "瞭望箭樓");
    set("long", @LONG
木梯陡峭，一路盤旋到樓頂，樓上闢出一圈寬寬的箭臺，四面都鑿著射孔。極目遠眺，官道像一條灰白的帶子向東北蜿蜒而去，盡頭依稀是水嵐城的輪廓，四周田野平曠，一覽無遺。
LONG
    );
    set("exits", ([
        "down" : __DIR__"tent_main",
    ]));
    set("map/layer", "箭樓");
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
