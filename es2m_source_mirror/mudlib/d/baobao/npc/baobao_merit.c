/* /d/baobao/npc/baobao_merit.c — 八寶樓人物共用：被殺時給軍人戰場功勳（使用者指示，2026-12-27）。
 *
 * 八寶樓的人物都在自己的基底後面再繼承這個檔案：
 *     inherit "/custom/legacy_npc/legacy_npc";
 *     inherit "/d/baobao/npc/baobao_merit";
 *
 * 戰場功勳直接用土匪檔（/feature/npc/bandit.c）的 killed_by()：等級 × 倍數，只有軍人拿得到，
 * 土匪檔的公式改了，這裡也跟著改。
 * 只借用功勳，出手方式照舊：不先偷襲（下方 aggressive_attack() 傳回 0，由戰鬥程式直接下殺手）；
 * 土匪檔預設主動攻擊，原本不主動攻擊的人物要在 create() 裡 set("attitude", "peaceful")。
 */
inherit "/feature/npc/bandit.c";

int aggressive_attack(object ob) { return 0; }
