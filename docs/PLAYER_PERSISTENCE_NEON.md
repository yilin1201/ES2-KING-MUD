# ES2-KING 玩家存檔持久化（Neon）

## 架構
- GitHub `yilin1201/ES2-KING-MUD` main：只管理程式碼與遊戲內容。
- Render：執行 Neolith、WebMUD bridge 與玩家存檔同步程序。
- Neon `ES2-KING`：保存 `public.es2_persistence_snapshots` `production` slot 的 gzip tar 快照。

## 啟動順序
1. Render 容器啟動時先連線 Neon，讀取 production 快照。
2. 驗證 SHA-256 與 `size_bytes`。
3. 只有在本機完全沒有 `.o 玩家存檔時才還原 user/login/mail；已有存檔就跳過，絕不覆蓋。
4. 還原成功後才啟動 Neolith，避免登入早於存檔還原。
5. Neolith ready 後每 60 秒封存 `mudlib/data` 並以單筆 UPSERT 寫回 Neon。
6. 關機時先停止 Neolith，再執行最後一次快照。

## 防護
- 不執行資料表 DDL，也不刪除或清空 Neon 資料。
- 沒有可用玩家存檔時不更新 Neon，避免空快照覆蓋正式資料。
- 快照 checksum 或 tar 路徑驗證失敗時停止啟動，不以空白角色資料繼續運作。
- tar 解壓拒絕絕對路徑、`..`、符號連結與特殊檔案。
- Neon 暫時連線失敗時同步程序保留本機存檔並持續重試。

## 首次部署注意
Neon 目前 production 快照時間為 2026-12-29。Render 服務沒有設定 persistent disk，且舊版程式沒有連接 Neon。首次部署新持久化程式前，必須先確認舊 Render 容器內是否還有 2026-12-29 之後的新角色存檔，並先將其匯出／保存；否則新容器只能還原 Neon 現有舊快照，可能缺少較新的玩家進度。未完成此項資料保全前，不應觸發 Render 部署。
