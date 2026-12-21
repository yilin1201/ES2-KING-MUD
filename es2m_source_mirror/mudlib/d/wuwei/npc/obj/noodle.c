// noodle.c — 陽春麵：武威驛亭店小二賣的現煮麵食。

inherit COMBINED_ITEM;
inherit F_FOOD;

void create()
{
	set_name("陽春麵", ({ "noodle" }) );
	if( !clonep() ) {
		set("unit", "些");
		set("base_unit", "碗");
		set("base_value", 30);
		set("base_weight", 300);
		set("food_stuff", 100);
		set("long", "驛亭裡現煮的陽春麵，清湯寡水，撒著幾點蔥花，趕路的人吃來最實在。\n");
	}
	setup();
}
