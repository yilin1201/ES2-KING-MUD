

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

    message("system", "遊戲重新啟動﹐請稍候一分鐘再 login 。\n", users() );

    user = users();
    for(i=0; i<sizeof(user); i++) {
        if( !environment(user[i]) ) continue;
        user[i]->save();
    }

    // 結束代碼不是 0，主機（systemd 的 Restart=on-failure）才會自動開回來（使用者指示，2026-12-29）。
    shutdown(75);
    return 1;
}
int help (object me)
{
        write(@HELP
指令格式: restart
 
馬上重新起動遊戲, 不倒數。關閉後主機會自動把遊戲開回來。
要倒數請用 reboot。
 
HELP
);
        return 1;
}
 

