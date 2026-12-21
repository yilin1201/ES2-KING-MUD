# KING 全面 Web 化遷移計畫

> 狀態：ARCHITECTURE BASELINE（架構基準，尚非完成實作）
> 日期：2026-12-20
> 目標：將 ES2-KING 從以終端機為主要操作介面的 MUD，演進為完整瀏覽器原生 Web MUD。

## 1. 核心原則

1. 保留 Original ES2 與 ES2-KING Expansion 的資料分層、來源標記與既有遊戲規則。
2. LPC／Neolith Runtime 在第一階段繼續作為權威遊戲邏輯來源；Web 前端不得自行複製或推測戰鬥、屬性、技能、任務與角色成長規則。
3. Web 化是介面與服務架構的逐步遷移，不是刪除 LPC 原始碼後重新猜寫一套遊戲。
4. 舊 WebTelnet 終端作為相容與除錯入口保留，直到原生 Web 功能逐項達到 parity（功能等價）並通過驗收。
5. 既有 KING 專屬內容、冷梅系統、KING 武學與已凍結 UI／演出不可因 Web 化而被覆蓋或改寫。
6. PR #13 維持 OPEN；任何合併 main 的操作都必須另有明確授權。

## 2. 現況基準

目前 Render Web Service 以 Docker 啟動 Neolith MUD Runtime，並透過 `webtelnet/` 提供瀏覽器 WebSocket/Telnet Bridge 與終端式前端。這代表目前已能從瀏覽器連入遊戲，但尚不等於完整 Web 原生介面。

目前可見的 WebTelnet 功能包括：
- WebSocket 連線與終端輸出。
- ANSI 顏色呈現及既有 Score 特殊顯示。
- 登入密碼遮蔽與 Owner Claim 欄位保護。
- 角色建立的部分單鍵輔助。
- 手機輸入列與終端顯示調整。

## 3. 目標架構

### 3.1 前端（Browser Web App）
- 響應式 Web UI，支援 iPhone、平板與桌面。
- 登入／註冊／角色選擇。
- 遊戲主畫面：場景、出口、人物與 NPC、事件訊息。
- 角色 HUD：精氣神、屬性、狀態、經驗與基本資訊。
- 背包、裝備、武器、技能、武學、任務、地圖與社交介面。
- 指令輸入保留，作為進階操作及舊 MUD 指令相容方式。
- 所有遊戲文字與資料以安全文字節點呈現，不把遊戲輸出當 HTML 執行。

### 3.2 遊戲服務層（Game Gateway）
- 維持 WebSocket 即時連線。
- 驗證玩家 session 與角色操作權限。
- 將 Web UI 動作轉成既有 MUD 指令或受控 RPC。
- 將遊戲事件轉成結構化訊息供前端顯示。
- 不在 Gateway 重寫遊戲規則；權威狀態由 Neolith／LPC Runtime 提供。

### 3.3 遊戲 Runtime 與資料
- 第一階段保留 Neolith／LPC Runtime。
- 盤點角色、物品、任務、地圖及帳號資料的實際儲存位置與生命週期。
- 若引入 PostgreSQL，僅存放已明確定義的 Web session、非權威快取、稽核或新服務資料；不得未經遷移設計就建立第二份互相衝突的角色權威資料。
- 任何資料遷移都要有備份、回復與相容策略。

## 4. 分階段執行

### W0 — Source Sync & Runtime Baseline
- 完成 ES2M 最新來源鏡像、差異報告及 KING overlay 同步。
- 確認 Khome／梅寒霜、既有 KING 專屬內容與凍結武學未受破壞。
- 確認 Neolith Runtime、WebSocket Bridge、登入與角色建立目前可用狀態。
- Render 部署必須依實際 build/deploy 結果回報，不以靜態檢查代替 Runtime PASS。

### W1 — Web UI Foundation
- 建立前端應用骨架、路由、登入狀態與遊戲主版面。
- 保留現有 WebTelnet 相容入口。
- 定義前端事件 schema、錯誤處理、斷線重連與 session 安全規則。

### W2 — Character & World Interface
- 角色資訊、狀態 HUD、場景敘述、出口與移動。
- 以 Runtime 回傳結果為準，不自行推算屬性或移動結果。

### W3 — Inventory, Equipment & Skills
- 背包、裝備、武器、技能與武學查詢／操作。
- 每個操作對應既有遊戲命令或已驗證 API，逐項建立 parity 測試。

### W4 — Combat, Quest & Social
- 戰鬥事件、招式演出、任務進度、NPC 對話、聊天與社交。
- 保留原始輸出與既有武功演出語意，不任意縮短或重寫戰鬥訊息。

### W5 — Admin, Observability & Cutover
- 管理介面、權限、稽核、健康狀態與錯誤追蹤。
- 完成桌面／手機端 E2E 測試、回歸測試與備援驗證。
- 原生 Web UI 達到驗收條件後，才把它設為預設入口；WebTelnet 仍可保留為相容工具。

## 5. 驗收門檻

- 登入、角色建立、重新連線與角色狀態一致。
- 場景移動、NPC 互動、物品操作、技能學習、戰鬥與任務均由 Runtime 正確處理。
- 手機與桌面主要流程均可操作。
- 無未授權資料寫入、角色資料分叉或敏感資訊外洩。
- 舊 WebTelnet 與新 UI 同時操作時，不會產生重複指令或狀態競爭。
- Regression、Runtime、E2E 與部署健康檢查均有可追溯 PASS 證據。

## 6. 明確不做的事

- 不直接刪除或大規模改寫 Original ES2 LPC。
- 不把 ES2M 新資料誤標成 Original ES2 Confirmed。
- 不以假資料或前端硬編碼假裝功能已完成。
- 不在尚未完成資料權威性盤點前，讓瀏覽器資料庫取代遊戲 Runtime。
- 不合併 PR #13，也不覆蓋 KING 專屬內容。

## 7. 下一個執行工作

先完成 W0：取得 ES2M 最新來源的完整同步結果、核對 KING overlay 報告，再建立可重現的 Runtime／Web baseline。W0 未通過前，不切換正式服務入口，也不宣稱全面 Web 化完成。

## 8. ES2M 母版同步基準（2026-12-21）

- Original ES2M 上游來源：`wolfer168/es2-webmud` 的 `main`，固定考證版本 `70adc9fa0efa152ed57f39bd36c3ac19893bd18e`。
- 完整來源鏡像：2,785 個檔案；KING 同路徑資料一律以 ES2M master 為準，新增來源檔直接匯入，差異檔依來源覆蓋。
- 最新匯入分類：新增 2、覆蓋 3、已一致 2,757；23 個 KING-only 檔案保留在 Expansion 分層，不冒稱 Original ES2M。
- 振武軍營練武假人改採 ES2M `/feature/npc/dummy` 共用基底，並同步 `feature/char/condition.c` 的 training-dummy 狀態保護；Expansion 內同路徑也維持 ES2M master 格式。
- Render Web Service 使用 KING 開發分支的 Docker Runtime；環境變數與 Owner Claim Secret 不以資料同步流程覆蓋。部署狀態只依 Render 實際 deployment 與公開健康檢查回報。
- PR #13 維持 OPEN／NOT MERGED。
