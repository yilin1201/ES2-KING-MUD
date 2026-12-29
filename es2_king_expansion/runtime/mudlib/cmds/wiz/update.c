

#include <action.h>
#include <command.h>

inherit F_CLEAN_UP;

int update_player(object me);

// 忙碌（busy）的內容：start_busy() 用的函式名稱對應到在做什麼。
private mapping busy_name = ([
    "study_content":	"研讀",
    "do_exercise":	"修練內功",
    "do_zazen":		"打坐參禪（zazen）",
    "do_meditation":	"禪坐調息（meditation）",
    "do_prayer":	"祝禱迷羅香",
    "pray_tick":	"祝禱心香",
    "do_fish":		"釣魚",
    "do_sneak":		"潛行",
    "do_backstab":	"偷襲",
    "train_step":	"舉石練功",
    "check_journey":	"趕路",
]);

private string busy_reason(object ob)
{
    mixed b = ob->query_busy();
    string str, key, name;

    if( !b ) return "沒有在忙";
    if( intp(b) ) return sprintf("一時停頓，還要 %d 回合", b);
    str = sprintf("%O", b);
    foreach(key, name in busy_name)
	if( strsrch(str, key) >= 0 ) return name;
    return "做某件事 " + str;
}

// 房間裡的玩家，包括被 NPC 等帶在身上的；被玩家帶著的會跟著那個玩家走，不另外算。
private object *players_inside(object room)
{
    object ob, env, *list = ({});

    foreach(ob in deep_inventory(room)) {
	if( !userp(ob) ) continue;
	env = environment(ob);
	while( env && env != room && !userp(env) ) env = environment(env);
	if( env == room ) list += ({ ob });
    }
    return list;
}

/* 更新前把玩家都移到 VOID_OB：先停下手邊的事，停不下來就強制移走（obj/user.c 的 evacuate()）。
 * 有人移不走就說明原因、把已移走的送回來、傳回 0，不刪房間（使用者指示，2026-12-29）。 */
private int evacuate_players(object *list, object room, string file)
{
    object ob, back, *moved = ({});
    string reason, id, err;
    int was_busy, forced;

    foreach(ob in list) {
	was_busy = ob->is_busy();
	reason = busy_reason(ob);
	id = ob->name(1) + "(" + ob->query("id") + ")";
	ob->set_temp("last_location", file);
	ob->save();
	// 先像 halt 一樣停下動作；停不下來的（停頓、偷襲已出手等）由 evacuate() 強制放下。
	if( was_busy ) catch(ob->interrupt(ob, INTR_HALT));
	if( !ob ) continue;
	forced = ob->is_busy();
	if( err = ob->evacuate(VOID_OB, 1) ) {
	    foreach(back in moved) if( back ) back->move(room, 1);
	    write("停止更新，房間沒有刪除：" + id + "移不走。\n"
		"  當時狀態：" + reason + "\n"
		"  移不走的原因：" + err + "\n");
	    return 0;
	}
	moved += ({ ob });
	if( was_busy ) {
	    write((forced ? "停不下來，已強制移開" : "已停下動作並移開") + id + "：" + reason + "。\n");
	    if( ob != this_player() ) tell_object(ob, "四周景物忽然一陣扭曲﹐你不由得停下了手邊的事。\n");
	}
    }
    return 1;
}

int main(object me, string file)
{
    int i;
    object obj, *inv;
    string err;

    SECURED_WIZARD_COMMAND;

    seteuid(geteuid(me));

    if( !file ) file = me->query("cwf");
    if( !file ) return notify_fail("你要重新編譯什麼檔案﹖\n");

    // We check if the file string with file_size directly here is
    // important because the resolve_path may be buggy that never
    // return correct path, so we preserve the chance to update it
    // by typing its full-name here.

    if( file_size(file) < 0 )
    {
	switch(file)
	{
	case "here" : file = file_name(environment(me)); break;
	case "me" : return update_player(me);
	default:
	    if( (obj = present(file, environment(me)))
	    &&	interactive(obj) )
		return update_player(obj);
	}

	file = resolve_path(me->query("cwd"), file);

	if( file_size(file) < 0 && file[<2..<1] != ".c" ) file += ".c";
	if( file_size(file) < 0 )
	    return notify_fail("沒有 " + file + " 這個檔案。\n");
    }

    if( file==__FILE__ ) {
	write("下一次使用 update 指令將會重新編譯 update 指令。\n");
	destruct(this_object());
	return 1;
    }

    me->set("cwf", file);

    if (obj = find_object(file)) {
	if( obj==environment(me) && file_name(obj)==VOID_OB )
	    return notify_fail("你不能在 VOID_OB 裡重新編譯 VOID_OB。\n");
	inv = players_inside(obj);
	if( !evacuate_players(inv, obj, file) ) return 1;
	destruct(obj);
    }

    if (obj) return notify_fail("無法清除舊程式碼。\n");

    log_file("static/UPDATE",
        sprintf("%s(%s) 編譯 %s at %s\n",
                                me->name(1), geteuid(me), file,ctime(time()) ) );
    write("重新編譯 " + file + " ...\n");
    err = catch(obj = load_object(file));

    if(!err) {
	write("成功。\n");
	i = sizeof(inv);
	while(i--)
	    if( inv[i] && !inv[i]->move(obj, 1) )
		write(inv[i]->name(1) + "(" + inv[i]->query("id") + ")回不到房間裡，留在 " + VOID_OB + "。\n");
    } else
	write("編譯失敗﹕" + err);
                
    return 1;
}

int update_player(object me)
{
    object env, link_ob, obj;

    env = environment(me);

    link_ob = me->link();
    if( !link_ob ) {
	// If update a linkdead player, simply destruct it.
	me->save();
	seteuid(getuid());
	destruct(me);
	return 1;
    }

    seteuid(getuid());
    if( !(obj = LOGIN_D->make_body(link_ob)) )
	return notify_fail("無法複製新的身體物件﹗\n");

    exec(link_ob, me);

    // Make a careful check before copying body.
    if( (string)me->query_save_file() == (string)obj->query_save_file() ) {
	me->save();
	obj->restore();
    }
    seteuid(getuid());
    destruct(me);

    LOGIN_D->enter_world(link_ob, obj, 1);

    write("身體更新完畢。\n\n");
    obj->move(env);
    obj->write_prompt();

    return 1;
}

int help(object me)
{
  write(@HELP
指令格式：update <檔名|here|me|玩家名>
 
這個指令可以更新檔案, 並將新檔的內容載入記憶體內. 若目標為
'here' 則更新所在環境. 若目標為 'me' 則更新自己的人物. 若目
標為玩家則可更新玩家物件.
 
更新房間時, 裡面的玩家會先停下手邊的事 (同 halt), 停不下來的就強
制移開, 更新完再送回來. 有人移不走時會說明原因並停止更新.
 
HELP
    );
    return 1;
}

