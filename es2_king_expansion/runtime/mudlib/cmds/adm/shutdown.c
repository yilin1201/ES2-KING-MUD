

#include <command.h>

inherit F_CLEAN_UP;

int
main(object me, string arg)
{
    string wiz_status;
    object *user, link_ob;
    int i;

    SECURED_ADMIN_COMMAND;

    seteuid(geteuid(this_player(1)));

    message("system", "遊戲關閉。\n", users() );

    user = users();
    for(i=0; i<sizeof(user); i++) {
        if( !environment(user[i]) ) continue;
        user[i]->save();
    }

    // 結束代碼 0 是正常關閉，主機不會自動開回來（使用者指示，2026-12-29）。
    shutdown(0);
    return 1;
}
int help (object me)
{
        write(@HELP
指令格式: shutdown
 
馬上關閉遊戲。關閉後不會自己開回來, 要到主機上手動啟動。
 
HELP
);
        return 1;
}
 

