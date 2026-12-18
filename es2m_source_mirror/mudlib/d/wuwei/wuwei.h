// wuwei.h — 武威軍營共用定義。設計見 docs/AREA_WUWEI.md、docs/WUWEI_RANK_AND_GEAR.md。
#ifndef WUWEI_H
#define WUWEI_H

#define FACTION        "soldier.wuwei"     // 武威軍營的門派記號（custom_faction）
#define RANK_D         "/d/wuwei/rank"     // 軍階換算（軍人共通）
#define ARMY_PIKE      "/d/wuwei/npc/obj/army_pike"
#define TIGER_TALLY    "/d/wuwei/npc/obj/tiger_tally"

// 任務三（糧倉失火）：進度與線索記在玩家身上
#define GS_STAGE       "wuwei/granary/stage"   // 0 沒開始、1 受命、2 查完糧倉、3 取得密信、4 密信交給軍師（奸細出現）、5 奸細現形、6 打倒奸細
#define GS_FIRE        "wuwei/granary/fire"    // 找到火摺子
#define GS_SHOE        "wuwei/granary/shoe"    // 看過鞋印
#define GS_DONE        "wuwei/granary/done"    // 已完成（一生一次）

#endif
