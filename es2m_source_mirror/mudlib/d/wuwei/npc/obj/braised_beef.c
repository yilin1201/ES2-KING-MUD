// braised_beef.c — 滷牛肉。驛亭店小二賣，比白切肉略貴、回復氣血略多（docs/AREA_WUWEI.md）。

inherit COMBINED_ITEM;
inherit F_FOOD;

void create()
{
	set_name("滷牛肉", ({ "braised beef", "beef" }) );
	if( !clonep() ) {
		set("unit", "堆");
		set("base_unit", "片");
		set("base_value", 300);
		set("base_weight", 400);
		set("heal_kee", 15);
		set("food_stuff", 90);
		set("long", "切成厚片的滷牛肉，醬色紅亮，香氣撲鼻。\n");
	}
	setup();
}
