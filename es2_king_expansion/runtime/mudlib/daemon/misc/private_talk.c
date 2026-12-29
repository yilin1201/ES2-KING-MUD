// /daemon/misc/private_talk.c — 指名對象的說話（幫派、密語、隊伍），隱形時照樣送達（使用者指示，2026-12-29）。
//
// 收訊息的一方（feature/char/message.c）看不見說話的人時，會把訊息丟掉。
// 這裡在送出的那一刻先解除隱形，送完馬上恢復；同一房間的人不會察覺。
// 獨立成一個檔案：身分令牌是玩家上線時自動載入的，沒有權限改玩家身上的設定（obj/user.c 的保護）。

private void create() { seteuid(getuid()); }

// 由 me 說話，把 msg 送給 target（一個人或一群人）；msgclass 是訊息類別，玩家可用它擋訊息。
void send(object me, string msgclass, string msg, mixed target)
{
    mixed invis, err;

    if( !me || !target ) return;
    if( invis = me->query("invis") ) me->set("invis", 0);
    // 送的途中出錯也一定要恢復隱形。
    err = catch(message(msgclass, msg, target));
    if( invis && me ) me->set("invis", invis);
    if( err ) error(err);
}
