/* 巫師 power 指令（cmds/arch/power.c）給的加持。NEW（使用者指示，2026-12-29）
 * 加成、計時、重新登入補回、時間到結束都沿用 wuto_effect.c 的共用邏輯。
 * 跟五雷術、驚異二針各記各的，可以同時存在，互不影響。 */
#include <ansi.h>

inherit "/daemon/condition/wuto_effect";

void end_message(object me, mapping data)
{
    tell_object(me, HIY "你身上的神力漸漸散去﹐氣血也慢慢平復下來。\n" NOR);
}
