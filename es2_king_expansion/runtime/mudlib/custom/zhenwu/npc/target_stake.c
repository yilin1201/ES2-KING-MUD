#include <ansi.h>
inherit "/feature/npc/dummy";

void create()
{
    set_name("假人", ({ "target stake", "stake" }));
    set_race("human");
    set_class("commoner");
    set_level(20);
    set("training_dummy", 1);
    set("long", "這是一具軍營內供新兵練武的粗麻木樁，樁身佈滿刀痕與箭孔。它被牢牢固定在地面，不會還手，也不會因操練而損壞，正適合反覆磨練基本招式。\n");
    setup();
}

/* ES2-KING Expansion：保留訓練木樁的既有互動，不覆寫 ES2M 基礎物件結構。 */
int accept_fight(object who) { return 1; }
void accept_kill(object ob) { }
void fight_ob(object ob) { }
void kill_ob(object ob) { }
int defend(int ability, int strength, object from) { return 0; }
int absorb(int ability, int strength, object from) { return 0; }
int resist_damage(int damage, object from_ob) { return 0; }
varargs int receive_damage(int damage, object from, object attacker)
{
    if( damage < 1 ) damage = 1;
    return damage;
}
void die() { }
