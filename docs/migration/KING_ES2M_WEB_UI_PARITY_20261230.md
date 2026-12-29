# ES2-KING 完整對齊 ES2M WebMUD 介面與格式

- 日期：2026-12-30
- 狀態：IMPLEMENTATION BASELINE
- 工作分支：`web/es2m-ui-parity-20261230`
- 基礎分支：`build/original-es2-races-phase2`
- 基礎 HEAD：`85467dc89a324d169283359395b59e6a811dfc37`
- ES2M UI 母版：`wolfer168/es2-webmud` / `main`
- 本次讀取的 ES2M HEAD：`da223903cd311056bf254465f7c65b9263331453`

## 1. 目標

將 ES2-KING 的玩家端 Web 介面與 ES2M WebMUD 對齊，包含頁面結構、視覺樣式、互動方式、響應式版面、前端模組組織及靜態資源格式。不得只保留目前單一終端頁面而宣稱完成。

## 2. ES2M 母版介面範圍

以 ES2M `web/` 作為 UI 母版，盤點並移植其完整玩家介面及相依模組，至少涵蓋：

- 登入／進入遊戲主視覺與玩家遊戲主畫面。
- 左側導覽、遊戲訊息／終端、指令列及連線狀態。
- 角色狀態 HUD、Score 資訊呈現。
- 周邊地圖、世界地圖、地圖視窗與定位。
- 聊天頻道、回報板、文章編輯器。
- 觸發器、計時器、自動化、設定及計算機。
- 圖鑑／Codex、內容檢視及其他 ES2M 玩家端頁面。
- 手機、平板、桌面響應式行為、字型、圖像、CSS、JS 模組及必要靜態資料。

ES2M 管理工作台、來源瀏覽器及稽核工具應先與玩家端分開盤點；不得把只供開發者使用的工具誤放入一般玩家導覽。管理端是否公開，依 KING 現有權限模型與管理者權限實作。

## 3. 架構原則

1. Neolith／LPC Runtime 仍是遊戲規則與角色狀態的唯一權威來源。
2. Web UI 僅負責呈現、輸入、導覽與將使用者操作送往既有 Runtime／受控 Bridge；不得在瀏覽器重寫戰鬥、屬性、技能、任務、物品或角色成長規則。
3. 保留 KING 現有 WebSocket/Telnet Bridge 的 session 隔離、續接權杖、密碼遮蔽、Owner Claim 保護及手機輸入相容能力；將 ES2M UI 接到 KING Bridge，不能用母版的連線端點覆蓋 KING 的安全實作。
4. ES2M API／WebHUD 命令若與 KING Runtime 不相容，須建立相容層並以實際 Runtime 回應為準；不可只複製畫面造成按鈕失效。
5. 保留 KING 專屬內容、Khome／梅寒霜、冷梅劍法、傲劍訣、KING 武學及既有資料分層。
6. 已凍結的冷梅、傲劍訣、KING 武學演出及 Score UI 維持現狀；除 Blocking Regression 外不重做。介面移植不得順手改寫這些凍結項目。
7. 原 WebTelnet 終端相容入口保留，直到新 UI 功能逐項完成 parity 驗收。
8. PR #13 維持 OPEN／NOT MERGED；本工作不合併 main。

## 4. 實作階段

### UI-0：母版盤點與 KING 相容盤點
- 固定本次 ES2M commit，列出 `web/`、`server/`、圖片、字型、地圖資料及所有靜態頁面。
- 列出 KING 現有 `webtelnet/`、Docker、Render 路由及安全機制。
- 建立 ES2M UI 模組到 KING Bridge／Runtime 的相容矩陣。
- 標記不可直接搬移的 ES2M 本機管理端點、開發工具及環境假設。

### UI-1：玩家端主框架
- 移植登入／進入頁、主版面、導覽、終端顯示、指令輸入、字型、圖像及 CSS。
- 接通 KING 現有 WebSocket Bridge。
- 保留密碼、Owner Claim、角色建立及 reconnect 行為。

### UI-2：狀態、地圖及視窗
- 移植 HUD、地圖、浮動視窗、聊天、回報板及編輯器。
- 逐項確認所需 WebHUD 指令在 KING Runtime 存在且輸出格式相容。
- 不可用假資料填補未實作功能。

### UI-3：其餘玩家工具與響應式
- 移植自動化、計時器、計算機、圖鑑等玩家功能。
- 驗證手機、平板、桌面版面與觸控操作。

### UI-4：驗收及切換
- 以 ES2M 母版畫面與互動逐項比對。
- 驗證登入、建角、續接、輸入、HUD、移動、聊天、地圖及各工具。
- 保留舊入口作 fallback；只有通過完整驗收才切換 Render 預設入口。
- 實際部署狀態只依 Render deployment 與公開健康檢查回報。

## 5. 驗收規則

每一功能需分別標記：
- `SOURCE_MATCH`：來源檔與 UI 母版一致或有明確差異說明。
- `BRIDGE_CONNECTED`：操作確實送達 KING Bridge。
- `RUNTIME_CONFIRMED`：KING Runtime 回傳正確結果。
- `MOBILE_PASS`：手機版可操作。
- `DESKTOP_PASS`：桌面版可操作。

靜態複製、檔案存在或建置成功，不等於功能完成。未驗證者標示 `OPEN`，不得標記 PASS。

## 6. 本次基準觀察

- ES2M `main` 本次讀取 HEAD：`da223903cd311056bf254465f7c65b9263331453`。
- ES2M 完整 repository tree：5,675 個項目；玩家 UI 主要位於 `web/`，Bridge／服務端主要位於 `server/`。
- KING 工作基礎分支 HEAD：`85467dc89a324d169283359395b59e6a811dfc37`。
- KING 現行玩家入口位於 `webtelnet/public/index.html`，目前是終端式介面，並非 ES2M 完整多面板 WebMUD。
- KING 現行 Docker／Render 啟動流程以 `webtelnet/` 為入口；移植時需整合路由與服務，不可直接覆蓋整個伺服器目錄。
- 本文件建立只代表工作基準完成，不代表 UI 已移植或 Render 已部署。
