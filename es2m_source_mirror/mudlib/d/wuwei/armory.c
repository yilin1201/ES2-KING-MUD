// /d/wuwei/armory.c — 武威軍營：軍械庫。房間敘述見 docs/AREA_WUWEI.md 第十節。

#include <room.h>

inherit ROOM;

void create()
{
    set("short", "軍械庫");
    set("long", @LONG
庫房以厚木與青磚砌成，門窗都釘著鐵條。架上長槍、腰刀與盔甲分門別類排得整整齊齊，桐油與鐵鏽的氣味撲面而來。櫃臺後的牆上掛著一塊木牌，密密麻麻刻著各階軍職與相應的軍械，旁邊另釘了幾張記帳的紙。
LONG
    );
    set("exits", ([
        "west" : __DIR__"tent_staff",
        "south" : __DIR__"hospital",
    ]));
    set("objects", ([
        "/d/wuwei/npc/sun_jigu" : 1,
    ]));
    set("map/area", "武威軍營");
    setup();
    replace_program(ROOM);
}
