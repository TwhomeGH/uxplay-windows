# ChangeHistory

## 2026.11.29 15:10 收斂音訊輸出、HUD 傳輸資訊與診斷檢視器

**類型**: 修正／新增

### 問題 - AirPlay 音訊在 `wasapisink sync=true` 路徑可能完全沒有輸出，HUD 只有 AAC-ELD／ct／spf，`level` 也一直顯示 `-1`；診斷檢視器固定佔用 8766，關閉 App 後還會留下 process

### 修改 - 音訊預設改為 arrival + 200ms jitter buffer，AirPlay timestamps 保留為診斷選項；補上 WASAPI endpoint 選擇與實際裝置回讀；修正 level peak 解析；counter 停住只記錄診斷，不自動重啟管線；HUD 增加 Audio link（received/dequeued、resend、gap、age、level）

- 音訊 renderer 增加可重啟 API 與 jitter queue；移除 audio pipeline 強制 system clock
- `audio level` 解析加入 serialized fallback，修正 `level=-1`
- HUD 以 received 是否前進區分 idle 與真正需要提示的 age
- 診斷檢視器改用 18766／可設定 port、Windows exclusive bind，並由 App 管理子程序
- VS Code CMake Tools 使用獨立 `build/vscode`，帶入 Bonjour SDK 與 UCRT64 環境

建置成功；i18n 檢查 319/319 通過。音訊 jitter／endpoint 的長時間穩定性仍需持續觀察。

**相關檔案**:

- `libuxplay/renderers/audio_renderer.c`
- `src/mainwindow.cpp`
- `src/settings.cpp`
- `scripts/diagnostic_viewer.py`
- `.vscode/settings.json`

---

## 2026.11.22 03:17 收斂 API 文件測試並停止累積磁碟副本

**類型**: 修正

### 問題 - 文件協調器回歸測試每輪保留隨機目錄，後續整組回收設計又引入不必要的移除提示

### 修改 - 十項建置與發佈邏輯改用記憶體檔案系統；原生鎖測試重用固定鎖檔，移除工作區清除與回收流程

連續兩輪各十一項測試通過，既有測試產物與正式文件 state.json 保持不變。記憶體測試不代表 Windows 真實目錄替換或外部占用已驗收；未執行 App 建置或實機串流驗收。

**相關文件**:

- Testing/README.md
- Testing/test_api_docs.py

---

## 2026.11.22 02:49 修正設定儲存自我占用並移除直接覆寫備援

**類型**: 修正

### 問題 - 設定內容比對用的讀取 handle 尚未關閉，Windows 原子替換因此存取被拒，隨後又以直接截斷覆寫掩蓋失敗

### 根因 - QFile existing 的生命週期延伸到 QSaveFile commit 之後；Text 寫入還會將 LF 轉成 CRLF，影響下次內容比對

### 修改 - 抽出正式原子儲存函式，以獨立作用域關閉讀取 handle 後才提交，內容相同時不重寫

八支原生回歸、固定 build/dev 執行檔建置與 API 文件產生通過。測試僅使用工作區副本；未改動使用者真正設定檔或 ACL，亦未宣稱排除所有外部程序占用與權限問題。

- 停用 direct write fallback，檢查完整寫入與 commit，真正失敗時回傳 false 並保留原有設定
- 使用原始 JSON bytes 寫入，新增外部占用保留、解除占用重試、CRLF 相容與失敗路徑回歸

**相關文件**:

- src/settingsfile.h
- Testing/README.md

---

## 2026.11.22 02:36 新增 API 增量建置與 VSCode 快速檢查偵錯入口

**類型**: 新增

### 問題 - 兩套 API 每次都完整產生，缺少可快速檢查過期狀態與追查差異的 VSCode 入口

### 修改 - PowerShell 與 CI 共用內容雜湊協調器，依 Doxygen 版本、來源與標籤相依增量產生，提供唯讀 Check 與強制 Force

十一項協調器回歸通過，實際兩套文件建置及最新狀態檢查通過。宣告差異報告包含變更前後內容，不視為完整 ABI 檢查；產物以 metadata 快取加速，來源仍讀內容雜湊。候選與先前產物保留於忽略的 build 目錄，不自動清理。Windows 短暫拒絕搬移時重試，持續失敗仍回報並還原。

- VSCode 新增 docs check／rebuild 工作與 Debug API docs check 偵錯，錯誤位置接到問題面板，App 原有 F5 流程不變
- 候選文件零警告與跨站連結驗證後才替換，保留前一版並在替換失敗時還原，以作業系統鎖避免並行寫入

**相關文件**:

- scripts/build_docs.ps1
- scripts/build_api_docs.py
- docs/DEVELOPERS-GUIDE.md

---

## 2026.11.22 02:12 新增獨立 HUD 與舊原生疊層的即時切換

**類型**: 新增

### 問題 - 舊 HudOverlay 草稿尚未接入，HUD 只能使用獨立視窗

### 修改 - 新增 HUD 顯示方式選項，hud.mode 保存 window 或 overlay，舊設定與無效模式預設使用獨立視窗

七支原生回歸通過，包含 50 輪疊層附著／換 owner／銷毀；302 項翻譯完整，兩套 Doxygen 零警告，固定 build/dev 執行檔建置通過。D3D11 實際串流重疊呈現與視覺定位仍待驗收，未宣稱舊疊層可避免所有呈現停滯。

- 接回原生疊層，切換及關閉時解除 HWND 附著與停止 timer；影片 owner 銷毀後清除失效 handle
- 補齊中文 API 註釋、五項 UI 翻譯與 HWND 生命週期回歸，Runtime Debug 顯示 HUD 模式
- CMake 配置固定更新編譯資料庫，避免 VSCode 沿用舊檔而漏掉已接入的 hudoverlay.cpp

**相關文件**:

- src/hudoverlay.h
- Testing/README.md
- docs/DEVELOPERS-GUIDE.md

---

## 2026.11.22 01:58 補齊 VSCode 未建置草稿的 Qt 標頭解析路徑

**類型**: 修正

### 問題 - hudoverlay.cpp 沒有編譯資料庫項目，IntelliSense 備援路徑找不到 QObject、QRegularExpression 與 QTimer

### 根因 - 備援 includePath 只有 UCRT64 include 根目錄，缺少 Qt6 模組與 mkspecs

### 修改 - 沿用 msys2.prefix 補入 Qt6、Core、Gui、Widgets、Network 與 win32-g++ 路徑，對齊 Unicode 巨集

依同一份備援設定執行 hudoverlay.cpp 的 g++ 語法檢查通過；未加入主程式建置，亦未修改生成的 compile_commands.json。尚未直接觀測 VSCode 重讀後的診斷畫面。

**相關文件**:

- .vscode/c_cpp_properties.json
- docs/DEVELOPERS-GUIDE.md

---

## 2026.11.22 01:55 建立修改時補齊註釋的維護規則

**類型**: 文件

### 問題 - 既有程式缺少必要註釋，API 索引可產生但不能代表契約完整

### 修改 - TODO 列入改哪裡補哪裡的中文註釋規則，明確要求參數、單位、擁有權、執行緒與設計原因

- 依日誌、GPU 探測、啟停生命週期、設定與診斷排定優先順序，保留實際補齊項目未完成狀態

**相關文件**: TODO.md

---

## 2026.11.22 01:48 掛載 App 與引擎 API 至 changelogkit

**類型**: 新增

### 問題 - 兩套 Doxygen 產物尚未接到 changelogkit，且原本放在匯出清理範圍內

### 根因 - 缺少 tool.changelog.api 設定，Doxygen 產物與靜態 export 共用 _site

### 修改 - Doxygen 來源改至 build/doxygen，主專案掛載 app 與 libuxplay 兩個 API，明確啟用 embed

已驗證動態掛載 HTTP 200、主專案與引擎獨立匯出、API 下拉與交叉連結，以及匯出後來源產物仍存在。預覽輸出使用新的 build 子目錄，未清理既有 _site。

- 引擎保留自身建置產物，整合腳本整理成相鄰目錄，維持本機與匯出的 Doxygen 交叉連結
- 文件腳本及 CI 預建輸出父目錄並更新 artifact 位置，開發指南列出先建置再匯出的順序

**相關文件**:

- .changelog.toml
- docs/DEVELOPERS-GUIDE.md

---

## 2026.11.22 01:35 拆分 App 與 libuxplay API 文件入口

**類型**: 新增

### 問題 - App API 與底層引擎參考混在同一設定，核心 RTP 與 NTP 未納入

### 根因 - 只有主專案 Doxygen 入口，子模組缺少獨立文件與歷史設定

### 修改 - 主 App 只產生宿主 API，先建置 libuxplay 標籤檔再建立跨專案連結

本機兩套 Doxygen 均零警告，入口相對連結、引擎核心索引與 changelogkit 文件分類已驗證。未宣稱底層所有既有標頭皆完成參數文件，亦未改變執行期行為。

- 文件腳本與 VSCode 提供獨立引擎入口，CI 同時產生並保存兩套文件
- libuxplay 自行維護 API 導讀、公開介面註解、changelogkit 歷史與待辦

**相關文件**:

- docs/API-GUIDE.md
- libuxplay/docs/API-GUIDE.md
- docs/DEVELOPERS-GUIDE.md

---

## 2026.11.22 01:10 背景批次日誌與開發收束

**類型**: 修正

### 問題 - 日誌同步寫入與主控台刷新可能阻塞音訊接收

### 根因 - Qt handler 每則同步寫入並 flush；libuxplay 又在 App 回呼前重複 printf 與 fflush，繞過高頻過濾

### 修改 - 主控台、檔案寫入與輪替移至單一背景執行緒，每 250 ms 或 64 KiB 批次輸出

正常關閉等待排空，fatal 與診斷匯出採有限時間等待。強制終止仍可能失去尾端紀錄。六支原生回歸程式通過；實機長時間音訊、重連與 virtual camera 端到端驗收仍未完成。

- 佇列上限 4096 則／4 MiB，滿載時略過一般訊息並記錄摘要，錯誤優先保留
- 嵌入 App 時由回呼統一輸出；補包等高頻 Debug 每五秒摘要，engine-trace 才保留完整文字
- Runtime Debug 顯示排隊量、略過量與批次數；新增集中回歸入口與固定 VSCode dev 流程說明

**相關文件**:

- Testing/README.md
- docs/DEVELOPERS-GUIDE.md

---

## 2026.11.21 修正稀疏音訊缺口與重傳排空

明確無內容的 RTP 封包保留其序號，避免後續誤認為丟包。缺包等待增加
350 ms 單調時鐘上限，移除三秒備援；一般資料、重傳回覆與 select timeout
都可驅動排空。同一缺口補包要求至少間隔 20 ms，避免 timeout 輪詢放大補包量。

8-byte 空重傳回覆改為記錄無 RTP 音訊標頭，移除誤導的 seqnum=0。
RTP 取樣率換算改用浮點除法；每秒記錄抵達與交付的映射時間戳落後量，
交付時另記錄本機佇列等待。13 秒落後的實機根因仍待新診斷確認。

新增時限邊界、明確無內容、補包節流，以及控制回覆／timeout 排空測試。
測試使用替代加解密與模擬 socket 事件，不代表實際 AAC／喇叭播放已驗收。

---

## 2026.11.21 限制 GPU 診斷探測並補齊執行緒回收

Runtime Debug 每秒更新原本都會為所有硬體 adapter 建立 D3D11 裝置，
造成反覆驅動載入／卸載與工作執行緒建立。GPU 清單與解碼能力改為程序內
共用一次探測快照；GPU 變更後需重啟程式。

音訊 RTP 與 NTP 執行緒自行退出後，stop 原本會略過 join 與 socket 清理；
改依 joined 狀態回收，並避免重複 stop 同時 join。

GPU 1000 輪重讀未新增探測裝置，RTP／NTP 各 100 輪回收測試通過。
尚未驗證實際串流的長時間執行緒／記憶體趨勢，音訊連續性也尚未驗收。

---

## 2026.11.21 修正音訊缺包等待與診斷顯示

**類型**: 修正

音訊缺包等待改依 RTP 序號距離限制，不再以 dequeue 呼叫次數累計；
逾期缺口可在同次呼叫跳過並繼續輸出。備援恢復保留已收到的音訊，
移除以未取出封包誤判播放故障的兩秒管線重啟。

flush 保留音訊輸出統計；診斷將 `decoded` 更名為 `dequeued`，
`out_age_ms` 改為具單位的 `output_age`，未知值顯示「尚無輸出資料」。
此時間代表距最後一次 level 觀測的時間，並非喇叭延遲。

新增 `Testing/audio_buffer_test.c` 回歸測試，緩衝測試與程式編譯／連結通過；
iPad 連續出聲與實際缺包情境尚待驗收。

---

## 2026.11.18 07:00 新增 Windows 11 虛擬攝影機 spike 與 frame pipe

**類型**: 新增

### 問題（virtual camera）

AirPlay 目前只能經 GStreamer 影片視窗輸出；要做 OBS／Zoom 的
virtual camera，需要 Media Foundation 媒體來源與跨 process 的 frame
通道。

### 根因（virtual camera）

Windows 11 的 virtual camera media source 由 Frame Server 載入，與 GUI
process 不同，不能直接共用 GStreamer buffer；且媒體來源 COM DLL 需要
HKLM 註冊。

### 修改（virtual camera）

以官方 Microsoft Windows-Camera sample 建置 media source，加入 named
pipe `\\.\pipe\uxplay-vcam-frame-v1` 接收 NV12 frame；新增
`virtualcam/`、建置腳本與測試 producer。

ffmpeg 已可擷取 `SWVCamMediaSource` 的動態畫面；AirPlay renderer 已加入
`-vcam` 與 `appsink` 分支，下一步是 iPad 端到端驗證。

---

## 2026.11.17 11:18 定位 textoverlay 為畫面只出第一張的根因

**類型**: 修正

### 問題 - AirPlay 影片經常只呈現第一張，音訊正常；先前曾誤歸因於 H.265、HUD 與影片視窗遮擋

### 根因 - decodebin 輸出 probe 顯示 decoded_frames 持續增加，textoverlay 的 overlay_in 也增加，但 overlay_out 固定為 1；移除 textoverlay 後 frames 恢復 30–60fps

### 修改 - 從 AirPlay mirror pipeline 移除 textoverlay，暫時停用 HUD UI；保留解碼／overlay probe 與 FPS 統計

相同 GStreamer 1.28.3 的 videotestsrc + textoverlay 最小測試正常，因此是 AirPlay／appsrc 組合的特定問題；後續改用 cairooverlay 或 native overlay

---

## 2026.11.17 10:34 修正 HUD 與 HEVC 的錯誤歸因

**類型**: 修正

### 問題 - 先前把 H.265 只出第一個 frame 歸因於 HUD 與 textoverlay，並在 HEVC 時自動停用 HUD；後續 log 顯示 HUD 關閉時 H.264／H.265 仍會 frames=1

### 根因 - H.264／H.265 共用影片視窗與 D3D11 sink；重建影片視窗後同一 H.265 可恢復 33–60fps，指向 present／occlusion lifecycle，而非 HUD

### 修改 - 移除 HEVC 自動停用 HUD 與誤導提示；保留 HUD 可與 H.264／HEVC 使用；後續改查 video sink／window 狀態

pipeline watchdog 仍維持保守門檻，不再自動切換 codec

---

## 2026.11.17 07:19 調整 pipeline watchdog 為保守門檻

**類型**: 修正

### 問題 - H.265 只出第一個 frame 時，watchdog 約 6 秒就重建，且第二次自動切回 H.264；短暫 decoder 延遲被誤判為不可用

### 根因 - 原本以 frame_age >5 秒、連續 2 次取樣判定 stall，對 H.265 初始解碼與延遲過於激進；自動 fallback 又放大了誤判

### 修改 - 改為 frame_age >20 秒、streaming 超過 20 秒、連續 3 次取樣才重建；移除自動 codec fallback，保留手動切換與重建

H.264 仍是預設；H.265 保留，不再因一次延遲自動降級

---

## 2026.11.17 07:06 H.265 連續 stall 自動回退 H.264

**類型**: 修正

### 問題 - H.265 在 HUD 關閉時仍可能只呈現第一個 frame，watchdog 每 6～15 秒重建，使用者看到反覆斷線

### 根因 - H.265 pipeline 的解碼／呈現路徑仍不穩定；僅靠重建無法保證恢復

### 修改 - H.265 連續兩次 pipeline stall 時自動把 codec 切回 H.264、儲存設定並重建，並以 tray 訊息告知；H.264 維持預設

保留手動切回 H.265 的能力；log 不再把自動重建標成 manual

---

## 2026.11.17 06:52 新增即時診斷視窗與音訊封包統計

**類型**: 功能

### 問題 - 排查 AirPlay 時只有 HUD 與匯出檔，缺少可即時查看的完整狀態；H.265 搭配 HUD 又會在第一個 frame 後凍結

### 根因 - HUD textoverlay 與 H.265 pipeline 不相容；音訊重送與封包交付沒有可觀測計數

### 修改 - 新增 Diagnostics Window（Overview／Video／Audio／Network／Events、Copy／Save）、音訊 RTP 封包與重送統計，並在 HEVC + height >1080 時自動停用 HUD

主視窗、tray 與 --diagnostics 都能開啟；Audio 頁顯示 received／delivered／resend requests／empty resend responses／bytes；HEVC 選項保留但標示 experimental

---

## 2026.11.17 03:35 加入 pipeline stall 重建與 debug log 降噪

**類型**: 修正 · **檔案**: `libuxplay/renderers/video_renderer.c、libuxplay/renderers/video_renderer.h、libuxplay/uxplay.cpp、libuxplay/uxplay_api.h、src/mainwindow.cpp、src/mainwindow.h、src/airplayworker.cpp、src/airplayworker.h、scripts/dev_run.sh、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - RTP 有進但畫面停住

HEVC 連線會出現 RTP 持續進來但只 presented 1 frame，frame age 持續增加；
同時 `--engine-debug` 的每包 RTP、`/feedback` 與 HTTP 細節讓 log 難以閱讀。

### 根因 - watchdog 覆蓋不足

既有 watchdog 只涵蓋無 codec 或無 video packet，無法區分「有 input 但
pipeline 不輸出」。`--engine-debug` 直接啟用 engine 的逐包 debug log。

### 修改 - 新增 input heartbeat

video_renderer 增加 input frame 計數與 age；stats tick 比對 input 與
presented。

建置通過；log 已顯示過濾提示。實際 stall 重建仍需 iPad 重現驗證。

- input 持續增加且 presented frame age > 5 秒連續 2 次時，記錄
  `pipeline_stall` 並自動重建 engine worker；每連線最多 3 次，暫停／鎖定
  不觸發
- `AirPlayWorker` 過濾每包 RTP、`/feedback`、HTTP 連線細節；新增
  `--engine-trace` 保留完整輸出
- `dev_run.sh` 支援 `--engine-trace`；文件說明 log 等級與 D3D11 對照建議

實測修正：第一版 stall 條件誤寫成 `frames > 1`，但實際凍結正好是
`frames=1`，已改為 `frames > 0`；log filter 也補上 engine 訊息前導換行與
`Received video streaming performance info packet` 前綴。

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.17 01:43 以 named mutex 修正單一實例競態

**類型**: 修正 · **檔案**: `src/main.cpp、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - dev 重建或強制結束後，第二個 uxplay-windows process 仍可能啟動，兩個 engine 同時佔用 AirPlay／mDNS

### 根因 - 檔案互斥與 abandoned mutex

QLockFile 的 stale 判定會在 getLockInfo() 失敗時移除仍然存活的 lock；以檔案作為
互斥不是原子的。改用 named mutex 後又發現：以 CreateMutex(TRUE) 取得既有
mutex 時不會接手 terminated process 留下的 abandoned mutex，必須用
WaitForSingleObject() 判斷 WAIT_ABANDONED。

### 修改 - kernel mutex

Windows 改用 Local named mutex 作為唯一實例保證，kernel 在 process 結束時
自動釋放；abandoned mutex 由 WaitForSingleObject() 接手。

建置通過；實測：

- 第二個 instance 啟動後退出，只留一個 process。
- 強制結束第一個 process 後立即重開，新 process 可取得 mutex 並啟動。
- `--restart` 由新 process `58748` 接手，舊 process 結束。
- `--stop`／`--start` IPC 正常。

- 一般第二次啟動透過既有 QLocalServer 呼叫 show；--restart 等待舊 process
  釋放 mutex 後接手
- 保留非 Windows 的 QLockFile fallback；移除舊 lock 檔案依賴

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.17 01:28 設定變更改為 pending 並只重啟引擎 worker

**類型**: 功能 · **檔案**: `src/mainwindow.h、src/mainwindow.cpp、translations/uxplay-windows_zh_TW.ts、build/fillts.py、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - 設定變更只提示重啟整個 App

變更 AirPlay 名稱、解析度、renderer、codec、BLE 或全螢幕時，UI 只提示
重新啟動整個 App，沒有 pending 狀態與單一套用入口。

### 根因

各設定 handler 直接存檔並顯示 restart 訊息；引擎啟動參數與目前執行中
的 worker 沒有可比較的基線。

### 修改

新增 applied 引擎參數基線與 pending 狀態；受影響設定變更後顯示黃色提示
列與「套用並重新啟動引擎」。

建置通過；實測全螢幕設定顯示 pending，套用後 args 加入 -fs，engine
重新啟動且 pending 列消失。

- 套用只 stopServer/startServer，重建 engine worker，不重啟 App
- AirPlay 名稱變更不再 restartApplication；HUD、診斷、OBS 等執行期設定
  維持立即套用
- zh_TW 翻譯更新為 228/228，新增 pending 與 apply 文案

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.17 00:57 nightly 改為唯一 tag 並保留最近 10 個

**類型**: CI · **檔案**: `.github/workflows/build_uxplay-windows-v2.yml、.github/workflows/build-uxplay-windows-arm64.yml、README.md、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - nightly 直接刪除並覆蓋固定 tag；取消或失敗可能留下空 release，且無法保留歷史建置

### 根因 - publish 先刪除 nightly-build-* 再重建，tag 是單一可變指標

### 修改 - 唯一 nightly tag

publish 使用 `nightly-x64-<timestamp>-r<run>`／`nightly-arm64-...` 唯一 tag。

YAML parse 與 markdownlint 通過；遠端 run 已驗證：

- x64 run `43913607610` 成功，建立 `nightly-x64-20261116-170655-r39`。
- arm64 run `43913607523` 成功，建立 `nightly-arm64-20261116-171220-r39`。
- 新 release 均為 prerelease；x64 資產為 zip／MSI，arm64 為 arm64 zip／MSI。
- 舊 `nightly-build-x64`／`nightly-build-arm64` 保持不動。
- 目前少於 10 個，prune 尚未有實際刪除案例；邏輯待累積到第 11 個時驗證。

- 建立新 release 後，用 gh release list 篩選同架構，只保留最近 10 個，舊的才刪除
- 不再刪除 nightly-build-x64／arm64；README 改連到 releases 搜尋

**相關文件**: README.md、docs/DEVELOPERS-GUIDE.md

---

## 2026.11.17 00:53 改寫 README 為維護中 fork 入口

**類型**: 文件 · **檔案**: `README.md`

### 問題 - README 最上方是過期的 4 May 2026 公告；releases 連結指向上游；功能與 nightly 說明不符目前 fork

### 根因 - README 沿用上游內容，沒有隨 fork 的功能、release 與文件入口更新

### 修改 - 移除 diff 樣式公告，改為 maintained fork 說明與 x64／arm64 nightly 連結

markdownlint 通過；release tag 與資產名稱已對照 GitHub API。

- 補功能、安裝、需求、用法、診斷、已知限制、開發與 issue 入口
- 同步目前 nightly 資產名稱與 experimental USB 限制

**相關文件**: README.md

---

## 2026.11.17 00:50 拆分 nightly build 與 publish

**類型**: CI · **檔案**: `.github/workflows/build_uxplay-windows-v2.yml、.github/workflows/build-uxplay-windows-arm64.yml、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - 建置與發佈耦合

建置與 release 更新在同一個 job；取消長時間建置若發生在刪除 release 之後，
可能留下沒有 nightly 或半完成 release 的狀態。

### 根因 - release 步驟直接依賴同一個 job 的產物，且刪除／建立 tag 不是原子操作

### 修改 - build job 只負責建置、打包、上傳 zip／MSI artifact，權限改為 contents: read

YAML parse 通過；publish 仍保留先刪舊 release 的既有行為，下一步改為 idempotent。

- publish job needs: build，下載 artifact 後才執行 release 刪除、tag 更新與建立
- 取消 build 不會開始 publish；workflow concurrency 仍使用 cancel-in-progress=false

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.17 00:42 加固 CI：路徑過濾、concurrency 與 timeout

**類型**: CI · **檔案**: `.github/workflows/build_uxplay-windows-v2.yml、.github/workflows/build-uxplay-windows-arm64.yml、.github/workflows/docs.yml、.github/workflows/checks.yml`

### 問題

push main 的每次變更都可能啟動完整 x64／arm64 nightly；同一 nightly tag 可被
重疊的 run 競爭；文件／檢查 workflow 沒有取消舊 run。

### 根因 - workflow 沒有 paths 過濾、concurrency 與 timeout；release 步驟直接刪除並重建固定 tag

### 修改 - build workflows 忽略 docs／Markdown／issue template 變更

YAML parse 通過；未變更 release 的刪除／建立流程，仍有非原子失敗風險。

- nightly-x64／nightly-arm64 使用 concurrency，cancel-in-progress=false，避免重疊 release
- docs／checks 使用 cancel-in-progress=true，並加 timeout
- docs 在 src／libuxplay 變更時重建 API

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.17 00:28 新增 Doxygen 文件 CI

**類型**: CI · **檔案**: `.github/workflows/docs.yml、.github/workflows/checks.yml、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - API 文件只在開發機產生，沒有 CI 驗證，容易與 Doxyfile 脫節

### 根因 - 既有 workflow 只負責 x64／arm64 建置與 nightly，未涵蓋文件

### 修改 - 新增 docs workflow：push／PR 變更 docs、Doxyfile、build_docs.ps1 時產生 API

本機 Doxygen 產生 _site/api/index.html，warnings 0；YAML parse 通過。

- CI 建立 _site、執行 doxygen、驗證 index 存在、Doxygen warning 非空即失敗
- 上傳 api-reference artifact，保留 14 天；文件 PR 不觸發 nightly
- 新增 checks workflow：PR／手動執行時在 Ubuntu 安裝 qt6-l10n-tools 並跑嚴格 i18n 檢查，不建置、不發 release

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.17 00:23 新增開發導覽、Doxygen API 與 VS Code 工作

**類型**: 文件 · **檔案**: `Doxyfile、docs/API-GUIDE.md、scripts/build_docs.ps1、.vscode/tasks.json、docs/DEVELOPERS-GUIDE.md、.gitignore、TODO.md`

### 問題 - 開發入口分散，缺少程式碼模組導覽與 API 參考；i18n／docs 指令只能手動記

### 根因 - 沒有 Doxygen 設定與 VS Code task；文件只有零散章節

### 修改 - 新增 Doxygen 設定與 API-GUIDE 模組地圖、生命週期、註解策略

Doxygen 產生 _site/api/index.html，warnings 0；tasks JSON／markdownlint 通過。

- 新增 build_docs.ps1（本機 Doxygen 或 Docker fallback）
- VS Code tasks：i18n 更新／檢查、docs api、diagnostics viewer

**相關文件**: docs/API-GUIDE.md

---

## 2026.11.17 00:08 加入 i18n 規範與 CI 翻譯檢查

**類型**: 維護 · **檔案**: `translations/README.md、scripts/check_i18n.py、translations/i18n.json、.github/workflows、ucrt_x64_dependencies.txt、clangarm64_dependencies.txt、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - 英文原文直接作為 Qt key，缺少 placeholder／裸 UI 字串檢查，CI 未阻擋缺翻譯

### 根因 - Qt lupdate 只產生 catalog；沒有規範與自動化 gate

### 修改 - 新增 translations/README.md 規範（key、context、placeholder、禁止拼接）

check_i18n.py 228/228 通過；markdownlint 與 YAML parse 通過。

- check_i18n.py 加入 placeholder 比對與裸 UI 字串掃描（allowlist 在 i18n.json）
- 無 lupdate 時不再用不可靠的 regex 比對 source key，改為黃色警告並跳過；
  `--require-lupdate` 讓 CI 在缺少 lupdate 時失敗
- 輸出以 `[ERROR]` 紅色、`[WARN]` 黃色、`[OK]` 綠色區分；支援 `--color`
- x64／arm64 CI 加入 qt6-tools／declarative 與 `check_i18n.py --require-lupdate` 步驟

**相關文件**: translations/README.md

---

## 2026.11.16 23:17 加入中文本地化與診斷檢視器入口

**類型**: 功能 · **檔案**: `CMakeLists.txt、translations/uxplay-windows_zh_TW.ts、translations/i18n.json、src/main.cpp、src/mainwindow.cpp、src/diagnosticsexportdialog.cpp、scripts/check_i18n.py、scripts/diagnostic_viewer.*、docs/DEVELOPERS-GUIDE.md`

### 問題 - UI 只有英文；翻譯缺少 key 檢查；診斷檢視器只能手動執行且不會 reload

### 根因 - 沒有 QTranslator/語言設定；沒有 catalog 驗證；viewer 只有 snapshot

### 修改 - 加入 zh_TW .ts、CMake 翻譯 target、system/en/zh_TW 語言設定與 --lang

建置通過；--lang=zh_TW 實測中文 UI；checker 228/228 translated；`--lang=fr` 實測退回英文 source。

- 缺翻譯 fallback 英文 source；checker 檢查缺 key／空翻譯／多餘 key
- 硬編碼 UI 字串轉為 `tr()`（主視窗、tray、USB、Bonjour、Clean Output、診斷對話框）
- tray 加入 Open Diagnostics Viewer；viewer 加入 reload endpoint

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.16 22:37 HUD 欄位選擇、解碼器資訊與診斷摘要

**類型**: 功能 · **檔案**: `libuxplay/uxplay.cpp、src/settings.h、src/settings.cpp、src/mainwindow.h、src/mainwindow.cpp、src/logging.cpp、src/diagnostics.cpp、docs/DEVELOPERS-GUIDE.md`

### 問題 - HUD 無法只顯示需要的欄位；Decoder／Renderer 空白；日誌保留短、設定高頻寫入、診斷包不好讀

### 根因 - HUD 固定欄位；decoder/renderer 只在啟動時回報；日誌 2MB×3；每次套用直接同步 save

### 修改 - HUD fields 勾選清單（tray 與主視窗 Fields...），settings hud.fields

建置通過；已確認無 Saved settings 高頻洗版，summary/timeline 已產生。

- video_set_codec 回報 decoder/renderer
- 日誌 8MB×5；stats 以 key=value 記錄，低 FPS 產生 event
- settings.save 比對內容避免重複寫入；runtime apply 與落盤分離，1.2s debounce
- 診斷包新增 summary.txt 與 timeline.txt，README 指向摘要

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.16 00:22 影片視窗改為一次性置前，always-on-top 可選

**類型**: 改善 · **檔案**: `src/settings.h、src/settings.cpp、src/mainwindow.h、src/mainwindow.cpp、docs/DEVELOPERS-GUIDE.md`

### 問題 - 影片視窗固定 topmost 會一直壓在其他視窗上

### 根因 - 新視窗直接設為 HWND_TOPMOST 且不還原

### 修改 - 新影片視窗只做一次 TOPMOST→NOTOPMOST 拉到上層

建置通過；待連線確認預設不固定置頂。

- tray 新增 Video always on top 開關，預設關閉
- settings.json video_window.always_on_top 持久化

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.16 00:16 dev build 直接啟動支援 Qt platform plugin

**類型**: 修正 · **檔案**: `scripts/dev_build.sh、docs/DEVELOPERS-GUIDE.md`

### 問題 - 直接雙擊 build/dev/uxplay-windows.exe 出現 no Qt platform plugin could be initialized

### 根因 - qwindows.dll 只在 MSYS2 prefix，直接啟動沒有 QT_PLUGIN_PATH

### 修改 - dev_build 複製 qwindows.dll 到 build/dev/platforms

已直接啟動驗證程序存活。

- qt.conf 改用相對 Plugins=.

**相關文件**: scripts/dev_build.sh

---

## 2026.11.16 00:11 修正 HUD 邊距變更時的 segfault

**類型**: 修正 · **檔案**: `libuxplay/renderers/video_renderer.c`

### 問題 - 調整 HUD margin 時發生 segmentation fault

### 根因 - renderer destroy 後 renderer_type 與 hud_overlay 指標未清空，HUD 更新仍存取已釋放物件

### 修改 - destroy 時 unref hud_overlay 並設為 NULL

建置通過；待實測調整 margin 與 stop/start。

- destroy 後清空 renderer_type、n_renderers 與 HUD cache

**相關文件**: libuxplay/renderers/video_renderer.c

---

## 2026.11.13 01:05 HUD 支援可設定 X／Y 邊距

**類型**: 功能 · **檔案**: `libuxplay/renderers/video_renderer.c、libuxplay/renderers/video_renderer.h、libuxplay/uxplay.cpp、libuxplay/uxplay_api.h、src/settings.h、src/settings.cpp、src/mainwindow.h、src/mainwindow.cpp`

### 問題 - HUD 的 x/y 只能固定常數，無法依狀態列或畫面調整

### 根因 - textoverlay xpad/ypad 寫死在 engine

### 修改 - settings.json hud.margin_x／margin_y，預設 8／72

建置通過；待連線確認設定值生效。

- 主視窗新增 HUD margin X／Y spinbox，即時儲存
- engine API 接受 xpad/ypad 並更新 textoverlay

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.13 01:01 HUD 再下移避開狀態列

**類型**: 改善 · **檔案**: `libuxplay/renderers/video_renderer.c`

### 問題 - HUD 第一行仍與 iPad 狀態列重疊

### 根因 - ypad 32 仍不足

### 修改 - HUD ypad 改為 72

待連線確認第一行在狀態列下方。

**相關文件**: libuxplay/renderers/video_renderer.c

---

## 2026.11.13 00:58 HUD 下移與影片視窗置頂

**類型**: 改善 · **檔案**: `libuxplay/renderers/video_renderer.c、src/mainwindow.cpp`

### 問題 - HUD 與 iPad 頂端狀態列重疊；影片視窗可能留在其他視窗下面

### 根因 - ypad 只有 8；背景程序 SetForegroundWindow 常被 Windows 拒絕

### 修改 - HUD ypad 改為 32

建置通過；待連線確認 HUD 不重疊且影片在上層。

- 新影片視窗設為 HWND_TOPMOST
- AttachThreadInput 輔助 SetForegroundWindow／BringWindowToTop

**相關文件**: src/mainwindow.cpp

---

## 2026.11.13 00:53 新增可見重建按鈕與視窗置前

**類型**: 改善 · **檔案**: `src/mainwindow.h、src/mainwindow.cpp、src/main.cpp`

### 問題 - 畫面凍結只能從 tray 找重建；影片／設定視窗可能在背景被誤認為沒開

### 根因 - 重建只有 tray action；視窗顯示沒有強制置前

### 修改 - 主視窗新增 Rebuild AirPlay stream 按鈕

建置通過；待使用者實測影片與設定視窗置前。

- 新影片視窗顯示時 restore／raise／foreground
- tray 新增 Show Settings；tray 點擊在背景時改為置前
- showAndRaise 使用 HWND_TOPMOST→NOTOPMOST 與 SetForegroundWindow

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.13 00:19 HUD 加深色背景與顏色區分

**類型**: 改善 · **檔案**: `libuxplay/renderers/video_renderer.c、src/mainwindow.cpp`

### 問題 - HUD 在亮色畫面上不易閱讀，文字顏色單一

### 根因 - 只使用單一白色文字，背景 shading 太淡

### 修改 - shading-value 200、draw-outline，深色半透明文字底

建置通過；待連線確認背景與顏色。

- Pango markup：標籤灰色、值白色、Status 綠色、警告橘／紅
- HUD 內容保持精簡

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.13 00:14 加入 FPS 與 frame 交付統計

**類型**: 功能 · **檔案**: `libuxplay/renderers/video_renderer.c、libuxplay/renderers/video_renderer.h、libuxplay/uxplay.cpp、libuxplay/uxplay_api.h、src/mainwindow.h、src/mainwindow.cpp、docs/DEVELOPERS-GUIDE.md`

### 問題 - HUD 沒有目前 FPS、frame interval、last frame age，無法判斷交付是否正常

### 根因 - 只有 media info，沒有 sink 實際 frame 統計

### 修改 - video sink pad probe 計算 presented frame

建置通過；待 iPad 連線確認數值。

- get_uxplay_frame_stats 回傳 count 與 last frame age
- GUI 每秒計算 FPS／interval，HUD 顯示 FPS 與 age

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.13 00:12 dev build 先停止舊 instance

**類型**: 修正 · **檔案**: `scripts/dev_build.sh、docs/DEVELOPERS-GUIDE.md`

### 問題 - dev_build 先連結 exe，舊 process 仍鎖檔，造成 Permission denied

### 根因 - 自動停止只加在 dev_run，build 階段沒有停舊 process

### 修改 - dev_build 在 configure/build 前停止同路徑 dev instance

實測 build + run 成功，PID 更新。

- 仍只比對 build-tree exe，不影響安裝版

**相關文件**: scripts/dev_build.sh

---

## 2026.11.12 23:58 修正 release 缺少 textoverlay plugin

**類型**: 修正 · **檔案**: `stuff/dll.txt、make_release_CI.sh、make_release_CI_arm64.sh`

### 問題 - nightly zip 有 pango DLL，但沒有 libgstpango.dll，安裝版 textoverlay 無法使用

### 根因 - stuff/dll.txt 沒有列 libgstpango.dll

### 修改 - dll.txt 加入 /ucrt64/lib/gstreamer-1.0/libgstpango.dll

現有 nightly 已下載驗證缺 plugin；重新 push 讓 CI 重建。

- x64／arm64 release smoke test 加入 textoverlay

**相關文件**: stuff/dll.txt

---

## 2026.11.12 23:37 精簡 HUD 文字

**類型**: 改善 · **檔案**: `src/mainwindow.cpp`

### 問題 - Audio Format 等欄位太長，HUD 佔滿畫面

### 根因 - HUD 直接使用完整 Media Info 字串

### 修改 - HUD 改為 Video／Output／Decoder／Renderer／Audio 精簡欄位

建置通過；待連線確認畫面寬度。

- Audio 只顯示 codec、ct、spf；完整格式留在托盤／diagnostics
- Output 與 requested 合併成一行

**相關文件**: src/mainwindow.cpp

---

## 2026.11.12 23:37 dev run 自動停止舊 instance

**類型**: 改善 · **檔案**: `scripts/dev_run.sh、scripts/dev_build.sh、docs/DEVELOPERS-GUIDE.md`

### 問題 - 每次重跑 dev build 都要手動停舊 uxplay-windows，否則檔案被鎖或連到舊版本

### 根因 - run-dev 與 dev_run 直接啟動，沒有先清理同路徑 process

### 修改 - dev_run.sh 啟動前停止同 dev exe 路徑的舊 instance

實測 PID 47540 → 55484，新 build 正常 ready。

- run-dev.cmd 產生器加入同樣的 path-aware stop
- 不影響 Program Files 的正式安裝版

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 23:34 修正 HUD 多行文字靠左排列

**類型**: 修正 · **檔案**: `libuxplay/renderers/video_renderer.c`

### 問題 - HUD 多行文字每一行仍置中，沒有靠左

### 根因 - textoverlay 的 line-alignment 預設 center，只設 halignment=left 不夠

### 修改 - 設定 line-alignment=left；右上／右下時設 right

建置通過；待連線確認多行文字左緣對齊。

**相關文件**: libuxplay/renderers/video_renderer.c

---

## 2026.11.12 23:29 修正 textoverlay enum 屬性設定

**類型**: 修正 · **檔案**: `libuxplay/renderers/video_renderer.c`

### 問題 - GLib 警告 halignment/valignment 值為負，HUD 位置無效

### 根因 - g_object_set varargs 把字串當成 enum 整數傳入

### 修改 - 改用 gst_util_set_object_arg 設定 halignment/valignment

建置通過；待連線確認四角位置且 console 無 GObject-CRITICAL。

- 快取 HUD 文字與位置，避免每 250ms 重設相同屬性
- 重建 pipeline 時清除快取，確保新 overlay 重新套用

**相關文件**: libuxplay/renderers/video_renderer.c

---

## 2026.11.12 22:56 HUD 四角位置與無 codec 重建

**類型**: 修正 · **檔案**: `libuxplay/lib/raop_rtp_mirror.c、libuxplay/renderers/video_renderer.c、libuxplay/renderers/video_renderer.h、libuxplay/uxplay.cpp、libuxplay/uxplay_api.h、src/mainwindow.h、src/mainwindow.cpp、src/settings.cpp、docs/DEVELOPERS-GUIDE.md`

### 問題 - HUD 文字位置只能左上／右上；reconnect 常常只出聲、沒有 video format

### 根因 - textoverlay 只設定左右；mirror thread 沒有 codec 起始 timeout

### 修改 - HUD 支援四角：top-left／top-right／bottom-left／bottom-right

建置通過；待 iPad 驗證四角位置與 audio-only reconnect 是否自動恢復。

- set_uxplay_hud_text 增加 vertical 參數，對應 valignment
- 6 秒內沒有 video codec 時重建 mirror 連線

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 22:38 HUD 改用 GStreamer textoverlay

**類型**: 修正 · **檔案**: `libuxplay/renderers/video_renderer.c、libuxplay/renderers/video_renderer.h、libuxplay/uxplay_api.h、libuxplay/uxplay.cpp、src/mainwindow.cpp、src/mainwindow.h、CMakeLists.txt、docs/DEVELOPERS-GUIDE.md`

### 問題 - 獨立 HUD 閃爍、位置亂飄；SetParent 成 child 後 Qt geometry 與 Windows 衝突

### 根因 - Qt top-level widget 當成 foreign Win32 child，D3D 疊層不穩

### 修改 - mirror pipeline 加入 textoverlay name=hud_overlay

建置通過；待 iPad 連線確認文字出現在影片左上／右上。

- engine API set_uxplay_hud_text；GUI 直接更新 overlay 文字
- 移除獨立 MediaInfoHud 視窗與 child 定位
- tray 左上／右上改對應 halignment

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 22:23 HUD 改為影片視窗子視窗

**類型**: 修正 · **檔案**: `src/mediainfohud.h、src/mediainfohud.cpp、src/mainwindow.cpp`

### 問題 - HUD 與影片視窗是兩個獨立 top-level window，拖動時靠輪詢追

### 根因 - HUD 建立為 Qt::Tool 獨立視窗，只用 SetWindowPos 定位

### 修改 - 以 SetParent 將 HUD 掛成影片視窗的 Win32 child

待 iPad 連線實測 d3d11/d3d12 sink 是否會蓋掉 child；若蓋掉改用 textoverlay。

- 拖動時由 Windows 自動跟隨；縮放仍由定位更新
- 停止／斷線／停用 HUD 時 detach，避免隨父視窗銷毀
- SetParent 失敗時回退獨立視窗定位

**相關文件**: src/mediainfohud.cpp

---

## 2026.11.12 20:22 加入 AirPlay 凍結 watchdog 與重建

**類型**: 修正 · **檔案**: `libuxplay/lib/raop_rtp_mirror.c、src/mainwindow.cpp、src/mainwindow.h、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - 投屏畫面定格但聲音仍在，沒有自動重建機制

### 根因 - mirror thread 持續執行，但 client 停止送 video packet；沒有 timeout

### 修改 - engine 在 codec 已設定後 8 秒無 video packet 時重建 mirror 連線

建置通過；待實機重現定格驗證 8 秒重建 log。

- video_stream_suspended 期間不觸發，避免誤判暫停
- tray 新增 Rebuild AirPlay stream，手動重啟 engine
- 文件記錄 watchdog 與手動重建

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 20:13 顯示實際與請求解析度

**類型**: 功能 · **檔案**: `src/settings.h、src/settings.cpp、src/mainwindow.h、src/mainwindow.cpp、docs/DEVELOPERS-GUIDE.md`

### 問題 - 無法確定目前實際套用的串流寬高，Native 也被 preset 覆寫成 1280x720

### 根因 - 只有設定值，沒有 requested/actual 對照；Native 與 preset 共用 width/height

### 修改 - Media Info HUD 與主視窗顯示 Output／Requested 寬高

主視窗實測 Native 2360x1640，Output waiting (requested 2360x1640)。

- Native 使用獨立 native_width／native_height，preset 不再覆寫
- Custom 編輯後切回 Native 可更新 Native 尺寸

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 20:05 修正 HUD 跟隨影片視窗

**類型**: 修正 · **檔案**: `src/mainwindow.cpp、src/mediainfohud.cpp`

### 問題 - HUD 位置不會即時跟隨影片視窗，拖動後才突然移動

### 根因 - 列舉到隱藏的 GStreamer renderer 視窗；1 秒輪詢＋Qt move 對透明 tool window 有延遲

### 修改 - 只選可見且尺寸合理的 renderer 視窗，優先 AirPlay Video Stream

待 iPad 重連驗證：HUD 是否持續跟著拖動與縮放。

- HUD 改用原生 SetWindowPos 跟隨，輪詢降到 250ms

**相關文件**: src/mainwindow.cpp

---

## 2026.11.12 05:02 新增 Media Info HUD 疊層

**類型**: 功能 · **檔案**: `src/mediainfohud.h、src/mediainfohud.cpp、src/mainwindow.h、src/mainwindow.cpp、src/settings.h、src/settings.cpp、CMakeLists.txt、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - Media Info 只能在托盤查看，觀察時要一直找選單

### 根因 - 沒有影片視窗上的即時資訊層

### 修改 - 新增 MediaInfoHud：半透明、always-on-top、點擊穿透

主視窗 checkbox 已驗證；疊層需 iPad 連線後實測位置與穿透。

- 主視窗 checkbox 與 tray 開關，tray 可選左上／右上
- 顯示 Client／Status／Video／Decoder／Renderer／Audio
- settings.json 新增 hud.enabled／hud.corner，預設關閉

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 04:59 記住 AirPlay 影片視窗幾何

**類型**: 功能 · **檔案**: `src/settings.h、src/settings.cpp、src/mainwindow.h、src/mainwindow.cpp`

### 問題 - 每次重連 AirPlay 視窗都回到預設大小，使用者要重新拖動縮放

### 根因 - GStreamer 建立原生 HWND，GUI 只改標題，沒有幾何記憶

### 修改 - settings.json 新增 video_window（x／y／width／height／remember）

待 iPad 重連驗證：視窗比例、拖動後 settings 寫入、重連還原。

- 第一次依串流比例 fit；之後套用上次幾何
- 1 秒輪詢視窗位置大小，變更即儲存；離開螢幕時重新 fit

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 04:45 新增 720p 解析度與 no-display 實驗結果

**類型**: 功能 · **檔案**: `src/settings.cpp、src/mainwindow.cpp、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - -s 只有 Native／1080p／1440p／4K，缺少 720p 低負載測試；no -s 行為未知

### 根因 - 解析度選單沒有 720p；省略 displays 的 client 行為尚未驗證

### 修改 - 新增 720p（1280x720）選項與 engine args

720p 可補低負載測試；no-display 實驗已還原，未進主線。

- 修正 updateResolutionControls 的 1080p／1440p 尺寸對應
- 記錄 omit displays 會讓 iPad 連上後立即斷線

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 04:28 補 h265 無 -s 的明確 log

**類型**: 修正 · **檔案**: `libuxplay/uxplay.cpp`

### 問題 - 直接跑 h265 而沒有 -s 時，只會默默套用 1080p 預設

### 根因 - 預設解析度與 HEVC capability 的關係沒有在 log 說明

### 修改 - 無 -s 且 h265 時記錄 1920x1080 與 H.264 預期

GUI 的 Native 仍送 -s 2360x1640@60，不會走這條路徑。

- 提示 HEVC 需要 -s height>1080

**相關文件**: libuxplay/uxplay.cpp

---

## 2026.11.12 04:22 修正 h265 不再自動變成 4K

**類型**: 修正 · **檔案**: `libuxplay/uxplay.cpp、libuxplay/README.txt、docs/DEVELOPERS-GUIDE.md`

### 問題 - 沒有 -s 時 h265 會把預設解析度改成 4K，造成 Auto 意外的 3108x2160

### 根因 - 把 codec capability 和 resolution default 綁在一起

### 修改 - h265 只宣告 HEVC；無 -s 時預設固定 1920x1080

GUI 啟動 args 為 -s 2360x1640@60；實測 H.265 2360x1640；自動 4K fallback 已移除。

- HEVC 必須明確請求 height >1080；GUI Native 預設 2360x1640
- 更新 -h 說明與 libuxplay README

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 04:15 移除 Auto，Native 成為預設解析度

**類型**: 修正 · **檔案**: `src/settings.h、src/settings.cpp、src/mainwindow.cpp、docs/DEVELOPERS-GUIDE.md`

### 問題 - Auto 實質是不送 -s，HEVC 下會變 4K，和「自動選原生」的預期相反

### 根因 - 解析度選單用 Auto 命名一個 client default 行為

### 修改 - 移除 Auto 選項；Native (device) 成為預設 2360x1640

啟動 args 為 -s 2360x1640@60；settings mode=native；HEVC 實際 2360x1640。

- 舊 auto 設定遷移為 native
- 文件改為 Native 預設與 Custom 調整方式

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 04:11 新增 Native 原生解析度模式

**類型**: 功能 · **檔案**: `src/settings.cpp、src/mainwindow.cpp、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - Auto 在 HEVC 下請求 4K，實際變成 3108x2160，不是裝置原生尺寸

### 根因 - AirPlay 沒有查詢原生解析度的欄位；Auto 只代表不送 -s

### 修改 - 新增 Native (device) 模式，送出設定的 width x height

實測 iPad13,18：-s 2360x1640@60 得到 h265 2360x1640；UI 顯示 Native (device)。

- Auto 標示為 client default；Native 停用寬高欄位
- 文件說明 Native 是設定請求，不是自動查詢

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 03:56 釐清 HEVC 只在超過 1080p 時啟用

**類型**: 修正 · **檔案**: `src/mainwindow.cpp、src/mainwindow.h、docs/DEVELOPERS-GUIDE.md`

### 問題 - 預設 HEVC 但 1080p 實際顯示 H.264，UI 容易誤解

### 根因 - AirPlay client 依請求高度選擇 codec；height<=1080 時送 H.264，server 無法強制

### 修改 - Video Codec 選項標示 needs >1080p，並加動態提示

實測 Media Info：H.264、Stream Size 1554x1080，log 有 `-h265`；
UxPlay README 1149-1153 與 issue #233 證實需 height>1080。
Audio Codec 現在為 AAC-ELD。

- 選 HEVC 但解析度不足時，tray 提示將使用 H.264
- 文件補充 Apple client 行為與 4K／1440p 條件

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 03:52 新增 HEVC／H.264 視訊編碼偏好

**類型**: 功能 · **檔案**: `src/settings.cpp、src/settings.h、src/mainwindow.cpp、src/mainwindow.h、src/diagnostics.cpp、docs/DEVELOPERS-GUIDE.md`

### 問題 - HEVC 只能透過 extra_args 的 -h265，沒有 UI，也無法表達 H.264 偏好

### 根因 - video codec 沒有結構化設定

### 修改 - settings.json 新增 video.codec=hevc／h264，預設 hevc

實測 h264：args 無 -h265；hevc：args 有 -h265；畫面顯示 HEVC / H.265 (default)。

- 主視窗 Video Codec 下拉選單；變更提示重啟
- engineArguments 管理 -h265；extra_args 不再保留
- diagnostics 的 settings.redacted 顯示 video.codec

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 03:46 修正 audio codec 標示

**類型**: 修正 · **檔案**: `libuxplay/uxplay.cpp`

### 問題 - Audio Codec 把 ALAC 與 AAC-ELD 對調，且缺少 AAC-LC／PCM

### 根因 - audio_get_format 的 ct 標籤映射錯誤

### 修改 - ct=2 → ALAC、ct=8 → AAC-ELD、ct=4 → AAC-LC、ct=1 → PCM

以 audio_renderer／raop_rtp 的定義為準；下次 ct=8 應顯示 AAC-ELD，而非 ALAC。

- unknown ct 顯示實際 ct 值，不再只寫 Unknown

**相關文件**: libuxplay/uxplay.cpp

---

## 2026.11.12 03:42 限制診斷包保留數量

**類型**: 修正 · **檔案**: `src/diagnostics.cpp、docs/DEVELOPERS-GUIDE.md`

### 問題 - 每次 Save Diagnostics 都累積 folder／zip，磁碟可能無限增長

### 根因 - 沒有診斷包的 retention policy

### 修改 - 每次匯出後只保留最近 10 組 folder／zip

實測 15 組 → 10 組；log 顯示 Pruned old diagnostics entries: 6。

- bundle timestamp 加入毫秒，避免同秒覆蓋
- 記憶體 3000 events／1800 metrics、日誌 2MB × 3 的上限維持不變

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 03:15 新增日誌選單與診斷資料夾入口

**類型**: 功能 · **檔案**: `src/logging.cpp、src/logging.h、src/mainwindow.cpp、src/mainwindow.h、docs/DEVELOPERS-GUIDE.md`

### 問題 - Open Log 固定用系統關聯開啟，且沒有診斷資料夾入口

### 根因 - 只有單一 QDesktopServices 開啟，沒有 Open With 與資料夾動作

### 修改 - Open Log 改為日誌選單與資料夾入口

實測 UI：Open Log 有下拉箭頭；USB not started；重啟無 USB 通知。

- Open Log 選單：Open Log／Open Log With...／Open Log Folder／
  Open Diagnostics Folder
- tray 新增 Logs & Diagnostics 子選單
- Open Log 使用 InstantPopup，點擊即展開選單
- Open Log With 使用 rundll32 OpenAs_RunDLL；診斷資料夾不存在時建立

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 03:08 USB 不再隨啟動自動 preflight

**類型**: 修正 · **檔案**: `src/mainwindow.cpp、docs/DEVELOPERS-GUIDE.md、usbcapture/spike/README.md`

### 問題 - obs.mode=window 每次重啟自動偵測 USB，失敗時反覆發通知

### 根因 - 把輸出模式偏好當成 capture 啟動指令

### 修改 - 移除啟動時自動 startUsbObs；只在 Connect／選 Clean window／--usb-obs 啟動

重啟後 log 無 usb-device／Clean Output；usb_procs=0；obs.mode=window 保留為偏好。

- tray toggle 依實際 running 判斷，不再把偏好當成執行中
- UI 顯示 USB: not started (press Connect)；文件更新

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 03:05 加入診斷包與近期診斷記錄

**類型**: 功能 · **檔案**: `src/diagnostics.cpp、src/diagnostics.h、src/mainwindow.cpp、src/mainwindow.h、src/settings.cpp、src/settings.h、src/main.cpp、CMakeLists.txt、.github/ISSUE_TEMPLATE/bug_report.yml、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - 異常發生時只能靠長 soak 或使用者描述，沒有可交付的近期證據

### 根因 - 缺少結構化事件／指標 ring buffer 與診斷 bundle

### 修改 - DiagnosticsRecorder 保留最近 30 分鐘事件與 1Hz 指標

實測 zip 890KB；manifest app_version `edbd077-dirty`、GStreamer 1.28.3；
redaction scan 無 agp05／UDID／MAC／display name；YAML parse ok。

- Save Diagnostics 產生 zip：manifest／events／metrics／logs／settings／system
- redact 裝置名稱、UDID、MAC、IPv4 與使用者路徑
- tray／主視窗／--save-diagnostics 入口與 Keep diagnostics 開關
- 新增 GitHub bug report issue template

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 01:48 新增 AirPlay soak 監測腳本

**類型**: 工具 · **檔案**: `scripts/airplay_soak.ps1、docs/DEVELOPERS-GUIDE.md`

### 問題 - AirPlay 穩定度沒有可重複的長時間監測

### 根因 - 只靠肉眼與 log，沒有 RSS／CPU 趨勢

### 修改 - 新增 PowerShell soak 腳本，取樣 RSS／CPU／threads／handles 與 log error

1 分鐘自測：6 samples、RSS 392.3→392.5MB、CPU 全核平均 0.8%、0 errors；60 分鐘監測已啟動。

- 輸出 CSV 與 report 到 build/diagnostics
- 文件補執行方式與判讀方式

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 01:44 定位 AirPlay 主線與 USB 可選

**類型**: 文件 · **檔案**: `TODO.md`

### 問題 - USB 探索容易發散，需要固定產品優先順序

### 根因 - USB 供電與驅動限制多；AirPlay 才是主要使用路徑

### 修改 - TODO 加註 AirPlay 預設／主線、USB optional／experimental

USB 保持 obs.mode=off 預設，不阻塞 AirPlay。

- 新增 Phase 2D AirPlay 穩定度：soak、reconnect、網路、sleep、音訊、健康狀態

**相關文件**: TODO.md

---

## 2026.11.12 01:18 補充 USB 模式採購與接線建議

**類型**: 文件 · **檔案**: `docs/DEVELOPERS-GUIDE.md、usbcapture/spike/README.md、TODO.md`

### 問題 - USB 模式需要同時供電，但沒有採購與線材指引

### 根因 - 一般 USB 分線器易被誤解；PC 只有 USB-A 時 C-C 線不能直接接

### 修改 - 新增採購清單：downstream 供電 hub、30W PD、A-C／C-C 線

驗證以 app 狀態列 charging 且瓦數大於 10W 為準。

- 說明被動 Y 線、無電源 hub、只往 upstream 供電 dock 的風險
- 補桌機只有 USB-A 的接法與驗證方式
- 釐清供電不足是 USB-A 埠 500mA 上限，不是線材只有傳輸功能
- 說明 AI Charging／BC 1.2 是 5V 增流，不是 PD

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 01:09 顯示 iPad 電池與 USB 供電狀態

**類型**: 功能 · **檔案**: `src/usbdeviceconnector.cpp、src/usbdeviceconnector.h、src/mainwindow.cpp、docs/DEVELOPERS-GUIDE.md、usbcapture/spike/README.md、TODO.md`

### 問題 - USB 模式會邊用邊掉電，但 app 沒有揭露供電不足

### 根因 - PC USB 埠只給 5V／0.5A／3W，app 沒有讀電池與 adapter 資訊

### 修改 - preflight 讀 com.apple.mobile.battery 與 diagnostics battery single

實測 `AdapterDetails` 5000mV／500mA／3W、`Amperage` -1976mA、
`BatteryIsCharging=false`；停止 live 只降低負載，不恢復充電；
preflight 顯示
`USB ready: iPad · 50% · not charging · 3W adapter`。

- 狀態列顯示電量、是否充電、adapter 瓦數；未充電顯示橘色
- tray 低電／未充電警告，明示 USB 佔用唯一埠
- 明示 USB 佔用唯一埠：停止串流只降低負載，不會恢復充電
- 文件補供電拓撲與 PD dock 注意事項

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 00:53 加入 USB 連線與配對入口

**類型**: 功能 · **檔案**: `src/usbdeviceconnector.cpp、src/usbdeviceconnector.h、src/usbpython.cpp、src/usbpython.h、src/mainwindow.cpp、src/mainwindow.h、src/usbobscontroller.cpp、CMakeLists.txt、docs/DEVELOPERS-GUIDE.md、usbcapture/spike/README.md、TODO.md`

### 問題 - OBS 模式有了，但沒有偵測／配對／掛 DDI 的 USB 入口

### 根因 - USB 模式直接啟動 sidecar，失敗原因只留在 log

### 修改 - 新增 UsbDeviceConnector preflight：usbmux → lockdown pair → amfi → mounter

實測 00:51:09 開始檢查，00:51:17 USB ready，00:51:22 串流開始；狀態列顯示 USB ready: iPad。

- 主視窗 USB 狀態列與 Connect／Reconnect 按鈕
- window 模式先 preflight，ready 才啟動 Clean Output
- 共用 UsbPython 解析 UXPLAY_USB_PYTHON

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 00:43 規範 OBS 輸出模式設定

**類型**: 功能 · **檔案**: `src/settings.cpp、src/settings.h、src/mainwindow.cpp、src/mainwindow.h、docs/DEVELOPERS-GUIDE.md、usbcapture/spike/README.md、TODO.md`

### 問題 - OBS 輸出只有 --usb-obs 隱藏開關，使用者無法在設定中選擇

### 根因 - 沒有持久化的模式 schema，start/stop 與設定狀態不一致

### 修改 - settings.json 新增 obs.mode（off／window；camera 保留）

實測 `--usb-obs` 寫入 `obs.mode=window` 並自動啟動；關閉 clean
window 後回到 `off`、USB 子程序停止；正常啟動預設不啟動 USB。

- 主視窗 OBS output group 與下拉選單；預設 off
- 選 window 啟動、off 停止；關閉 clean window 回 off
- --usb-obs 選擇 window 並持久化

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.12 00:32 Clean Output 支援拖曳與縮放

**類型**: 修正 · **檔案**: `src/cleanoutputwindow.cpp、src/cleanoutputwindow.h、usbcapture/spike/README.md、TODO.md`

### 問題 - Clean Output 無邊框但無法移動或縮放

### 根因 - frameless 視窗沒有標題列與系統 resize 邊框

### 修改 - 左鍵拖曳呼叫 startSystemMove

實測視窗 (338,108) → (458,168)；大小 1243x864 → 1363x914。

- 8 px 邊緣呼叫 startSystemResize
- 右鍵選單補 Move／Resize fallback

**相關文件**: usbcapture/spike/README.md

---

## 2026.11.12 00:24 實作 USB Clean Output 視窗與 --usb-obs

**類型**: 功能 · **檔案**: `src/cleanoutputwindow.cpp、src/cleanoutputwindow.h、src/usbobscontroller.cpp、src/usbobscontroller.h、src/mainwindow.cpp、src/mainwindow.h、src/main.cpp、CMakeLists.txt、docs/DEVELOPERS-GUIDE.md、usbcapture/spike/README.md、TODO.md`

### 問題 - USB 畫面只能在 browser viewer 看，不能當 OBS 來源

### 根因 - browser viewer 有 chrome 與 device frame，且沒有原生輸出視窗

### 修改 - 新增 frameless Clean Output 視窗與固定標題

實測視窗標題正確、60 fps、無外框；OBS Window Capture 可直接選。音訊尚未解碼。

- UsbObsController 啟動 sidecar／bridge／GStreamer
- rotation 用 /codec、crop 用 h265 caps
- --usb-obs、tray、主視窗入口與 IPC
- 修正 GStreamer bus 跨執行緒 QTimer

**相關文件**: usbcapture/spike/README.md

---

## 2026.11.12 00:10 實測 USB CoreDevice 到 GStreamer 的 bridge 與 rotation

**類型**: 研究 · **檔案**: `usbcapture/spike/README.md、TODO.md`

### 問題 - browser viewer 不能作為 OBS 輸出，rotation 也未套用

### 根因 - raw HEVC 是 1648x2384 portrait，display 1640x2360，rotation -90

### 修改 - bridge 實測 240+ access units，live d3d11videosink 播放成功

iPad 重插後 usbmux 恢復；PnP present 但 idevice_id 空時，重插可 reset mux。Clean Output 尚未實作。

- videoflip counterclockwise 讓 UI 正立
- videocrop right=8 bottom=12 還原 1640x2360
- 更新 spike README 與 TODO

**相關文件**: usbcapture/spike/README.md

---

## 2026.11.12 00:02 加入 USB CoreDevice 串流到 GStreamer 的 bridge 原型

**類型**: 研究 · **檔案**: `usbcapture/spike/tools/stream_to_tcp.py、usbcapture/spike/README.md、TODO.md`

### 問題 - Clean Output 需要原生 video，而不是 browser viewer

### 根因 - browser viewer 有 device frame、Windows 無音訊，rotation 又依賴事件時序

### 修改 - 新增 /stream.bin → Annex-B TCP bridge

bridge 尚未實測，iPad 目前未連接；GStreamer 外掛檢查通過。

- 從 /codec hvcC 取 VPS/SPS/PPS
- GStreamer tcpclientsrc → h265parse → avdec_h265 管道
- rotation 以 display.rotation 為準，clean output 不畫外框

**相關文件**: usbcapture/spike/README.md

---

## 2026.11.11 23:46 完成 USB 擷取 spike：QuickTime 不可行、CoreDevice 可用

**類型**: 研究 · **檔案**: `usbcapture/spike/README.md、usbcapture/spike/tools、TODO.md`

### 問題 - Windows 上沒有可用的 USB 擷取路徑

### 根因 - Apple UMDF filter 阻擋 user mode；iOS 27 QT subclass 改為 0xFD

### 修改 - 記錄四組 USB config 與 QT interface ff/fd

5 秒影片 1646 packets／1.8 MB，HEVC Main 1648x2384，ffmpeg 與
GStreamer 均可解碼；5 秒音訊 504 packets，PT=101 AAC-ELD。
QuickTime 路徑需 libusb0 upper filter 與簽章 driver；CoreDevice 需
Developer Mode + DDI（iOS 27+）。

- 驗證 Apple filter 拒絕 WinUSB 開啟（ERROR_NOT_SUPPORTED）
- 以 CoreDevice display 擷取 5 秒 HEVC 與 AAC-ELD
- 加入 pyusb／WinUSB／RTP 工具

**相關文件**: usbcapture/spike/README.md

---

## 2026.11.11 23:33 加入 quicktime_video_hack Windows patch 與擷取結果

**類型**: 維護 · **檔案**: `usbcapture/spike/README.md、usbcapture/spike/capture.ps1、usbcapture/spike/patches/quicktime_video_hack-windows.patch`

### 問題 - quicktime_video_hack 在 Windows 無法建置，也無法直接做 live QuickTime 擷取

### 根因 - gstadapter 依賴 Linux-only GStreamer；Windows 無 Unix usbmuxd socket

### 修改 - 移除 gstadapter 與 GStreamer 命令，保留 AVFileWriter 的 record 路徑

patched build 成功；實際 `record` 回報 `libusb: i/o error` 與
`dial unix /var/run/usbmuxd`。iPad 已配對成功
（`00008101-000531C2229B001E` / iOS 27.3）；`pymobiledevice3` 只有
DVT screenshot，沒有 live stream。結論：Windows 需另寫 backend，
或改用 Linux/macOS 做協議 spike。

- 以 CGO + libusb 成功建置 patched tool
- spike capture 改用 record，並補 UCRT64 PATH

**相關文件**: usbcapture/spike/README.md

---

## 2026.11.11 23:14 修正 USB 擷取依賴並加入 spike 腳本

**類型**: 維護 · **檔案**: `usbcapture/CMakeLists.txt、usbcapture/spike/README.md、usbcapture/spike/check_env.ps1、usbcapture/spike/capture.ps1、usbcapture/spike/.gitignore`

### 問題 - USB spike 的 libusbmuxd pkg-config 名稱錯誤，且 Windows quicktime_video_hack 無法建置

### 根因 - MSYS2 模組是 libusbmuxd-2.0；quicktime_video_hack 依賴 Linux-only gst

### 修改 - CMake 改用 libusbmuxd-2.0；ENABLE_USB_CAPTURE=ON 可完整建置 usbcapture

`libimobiledevice` 1.3.0／`libusbmuxd` 2.1.1 已安裝；Apple Mobile Device
Service running；iPad 尚未被 `idevice_id` 看到（需解鎖／信任）；
`quicktime_video_hack` 在 Windows 因 gst build constraints 失敗，
README 建議 `pymobiledevice3` 或 Linux/macOS。

- 新增 spike 的環境檢查、擷取腳本與 Windows 限制說明

**相關文件**: usbcapture/spike/README.md

---

## 2026.11.11 23:07 建立 usbcapture 骨架與 USB 擷取開關

**類型**: 維護 · **檔案**: `usbcapture/CMakeLists.txt、usbcapture/README.md、usbcapture/include/usbcapture/capture.h、usbcapture/include/usbcapture/device.h、usbcapture/include/usbcapture/session.h、usbcapture/src/capture.cpp、usbcapture/src/device.cpp、usbcapture/src/session.cpp、usbcapture/src/usbmuxd_client.cpp、usbcapture/src/quicktime_session.cpp、usbcapture/src/pipeline.cpp、usbcapture/tests/README.md、CMakeLists.txt、docs/DEVELOPERS-GUIDE.md、TODO.md`

### 問題 - USB 模式沒有獨立邊界，容易和 AirPlay engine 混在一起

### 根因 - AirPlay 走 IP/mDNS，USB 走 QuickTime/usbmuxd，是不同協定

### 修改 - 新增 top-level usbcapture library、公開 API、README 與測試計畫

`isBackendAvailable()` 回 false、`createSession()` 回 nullptr；預設 dev
build 成功；`usbcapture` 原始碼在 UCRT64 以 `-fsyntax-only` 通過；
`libimobiledevice`／`libusbmuxd` 尚未安裝，`ENABLE_USB_CAPTURE=ON`
會停在 pkg-config。

- CMake 加 ENABLE_USB_CAPTURE（預設 OFF），AirPlay-only build 不受影響
- TODO 新增 Phase 5 USB spike 項目

**相關文件**: usbcapture/README.md

---

## 2026.11.11 21:42 修正 arm64 nightly 的 pacman 下載逾時

**類型**: 修正 · **檔案**: `.github/workflows/build-uxplay-windows-arm64.yml、.github/workflows/build_uxplay-windows-v2.yml、docs/DEVELOPERS-GUIDE.md`

### 問題 - arm64 nightly 在 install build dependencies 失敗，後續 release 步驟全被跳過

### 根因 - pacman 從 ftp2.osuosl.org 下載 clang-aarch64 套件時低於 1 B/s，10 秒後逾時

### 修改 - 固定 mirror.msys2.org，pacman 加 --disable-download-timeout 並重試 3 次

run 43030360402 在 13:36:43 出現 `failed retrieving ... Operation too slow`；
x64 run 43030360409 成功並已顯示台北時間。推送後重跑 nightly 驗證 arm64。

- x64 套用同樣的 mirror／重試設定

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.11 21:34 Nightly release 改用台北時間與 AM/PM

**類型**: 改進 · **檔案**: `.github/workflows/build_uxplay-windows-v2.yml、.github/workflows/build-uxplay-windows-arm64.yml、docs/DEVELOPERS-GUIDE.md`

### 問題 - Nightly release 的 Build time 是 UTC 24 小時制

### 根因 - workflow 用 Get-Date().ToUniversalTime() 並固定 UTC

### 修改 - 改用 Taipei Standard Time、12 小時制 AM/PM，並標註 UTC+8/Asia/Taipei

本機驗證 UTC 13:33:22 → 2026-11-11 09:33:22 PM；推送後 nightly x64/arm64 會重建 release。

- release 標題改為 `Nightly Build <sha> - <time>`

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.11 18:45 修正 VS Code F5 的 0xc0000135

**類型**: 修正 · **檔案**: `.vscode/launch.json、scripts/dev_build.sh、docs/DEVELOPERS-GUIDE.md`

### 問題 - VS Code F5 以 gdb 啟動 dev exe 時，程式以 0xc0000135 退出

### 根因 - launch 的 PATH 未帶進 inferior；dev build 未自帶 DLL 與 plugins

### 修改 - dev_build.sh 把 UCRT64 DLL、qt.conf、GStreamer plugins 放進 build/dev

先前 F5 的 debug console 顯示 gdb 啟動後 app 以 0xc0000135
退出；修正後 `build/dev` 有 349 個 DLL、`qt.conf` 與
`lib/gstreamer-1.0`。F5 已能啟動 app，log 於 18:43:26 出現
`Starting UxPlay engine`；gdb 也已在 `src/main.cpp:34` 成功停下。
VS Code 的停止/重啟會讓最後的 process 檢查為 0。

- launch.json 改用固定 UCRT64 路徑，並用 setupCommands 設定 inferior 環境

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.11 18:31 新增 VS Code F5 偵錯設定

**類型**: 維護 · **檔案**: `.vscode/launch.json、.vscode/tasks.json、.vscode/settings.json、.vscode/c_cpp_properties.json、docs/DEVELOPERS-GUIDE.md、scripts/dev_build.sh`

### 問題 - VS Code 沒有 launch/tasks，F5 不能直接建置並用 gdb 跑 dev 產物

### 根因 - 原本只有 run-dev.cmd 與 dev_run.sh，UCRT64 gdb 也未安裝

### 修改 - 新增 build-dev task 與 gdb launch config，環境與 run-dev.cmd 一致

安裝 UCRT64 gdb 17.2。以 gdb batch 在 `src/main.cpp:34` 設中斷點，成功停在
`qMain` 內的 `isUxPlayProcess`；bt 為 `isUxPlayProcess` → `qMain` →
`qtEntryPoint`。task 的 `MSYSTEM=UCRT64` 命令完成 configure 與 57 個 target；
四個 `.vscode` JSON 均可解析。VS Code F5 由使用者實際按鍵確認。

- IntelliSense 改用 build/dev/compile_commands.json 與 UCRT64 g++
- dev_build.sh --clean 失敗時提示資料夾被占用與 BUILD_DIR 替代方案

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.11 18:10 修正強制結束後 stale lock 阻擋啟動

**類型**: 修正 · **檔案**: `src/main.cpp`

### 問題 - 強制結束 uxplay-windows 後再啟動，可能卡在 already running

### 根因 - QLockFile 的 PID 可能已被其他行程重用，或行程已死但 lock 仍存在

### 修改 - 取得 lock 的 PID，確認是否為 uxplay-windows；失效時移除 lock 並重試

以 Stop-Process 強制結束 build/dev，lock 仍存在；下一次啟動成功取得 lock，PID 由 14428 變為 56440。

- lock PID 等於目前行程時也視為 stale

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.11 18:10 Phase 2B：設定收斂為 settings.json

**類型**: 功能 · **檔案**: `src/settings.h、src/settings.cpp、src/mainwindow.cpp、src/mainwindow.h、CMakeLists.txt、docs/DEVELOPERS-GUIDE.md`

### 問題 - 設定分散在 QSettings 與 arguments.txt，啟動時要逐項 remove/append 參數

### 根因 - UI 與引擎各自維護同一組選項

arguments.txt 的 managed args 與 UI 值會衝突，applyXxxArgs 只能事後修補。

### 修改 - 新增 AppSettings：settings.json 為唯一引擎／UI 設定來源

以 build/dev 實測：遷移後 `settings.json` 正確、`arguments.txt.migrated`
存在、QSettings 引擎 key 清除；預設引擎參數為
`-h265 -fps 60 -n uxplay-test -nh -s 1920x1080@60 -ble ... -d`；
改成 1440p／d3d12／fullscreen 後重啟，參數變為
`-fs -vs d3d12videosink -s 2560x1440@60`。
Stop/Start 後 JSON `server_enabled` 正確切換。

- 舊 QSettings／arguments.txt 一次性遷移；arguments.txt 改名為 .migrated
- 引擎參數由模型產生；移除 applyDisplayNameArg／applyRendererAndFullscreenArgs／applyResolutionArgs
- server_enabled 與 Start/Stop 熱啟停寫回 settings.json

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.11 08:26 Nightly release 加入 SHA、run 連結與最近 10 筆 commit

**類型**: 維護 · **檔案**: `.github/workflows/build_uxplay-windows-v2.yml、.github/workflows/build-uxplay-windows-arm64.yml、docs/DEVELOPERS-GUIDE.md`

### 問題 - Release 標題時間空白，tag 停在舊 commit

### 根因 - PowerShell step 用了 bash 的 date 與輸出語法

Workflow 在 PowerShell step 用 bash 的 `date` 與
`$GITHUB_OUTPUT`；固定 tag 沒有更新到當前 commit。

### 修改 - 改用 PowerShell 產生 UTC 時間與完整／短 SHA

tag 仍為 nightly-build-x64／arm64，assets 名稱不變；release 的建立
日期會是當晚。正式版本、Core／Exp 分類仍留到 Phase 3。

- release 名稱與內文加入 commit、run 連結、架構、最近 10 筆 commit
- 每晚刪除重建 nightly release，tag 指向當前 SHA
- fetch-depth 改為 20 取得 commit log

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.11 08:21 MSI 建立固定防火牆規則並清理舊 build 規則

**類型**: 修正 · **檔案**: `product.wxs、scripts/build_msi.ps1、scripts/clean_firewall_rules.ps1、.github/workflows/build_uxplay-windows-v2.yml、.github/workflows/build-uxplay-windows-arm64.yml、docs/DEVELOPERS-GUIDE.md、README.md`

### 問題 - 每次換 build 目錄就多一組 Windows 防火牆規則

### 根因 - Windows 防火牆以執行檔完整路徑辨識程式

build/dev、build/fix、build/phase2a、Temp 解壓都是不同程式，因此各自建立規則；程式本身沒有建立規則。

### 修改 - MSI 透過 WiX Firewall extension 建立一組 uxplay-windows group 規則

本機 MSI 已含 Wix5FirewallException table 與 install／uninstall custom
actions；CI 同步加入 WixToolset.Firewall.wixext。舊規則是 Windows
依程式路徑自動建立，不是 App 寫入。

- 新增 clean_firewall_rules.ps1，保留 MSI group、移除舊 build／Temp 規則
- 文件改為固定使用 build/dev，BUILD_DIR 只做一次性隔離

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.11 08:21 Phase 2A：引擎支援熱啟停與崩潰 backoff

**類型**: 功能 · **檔案**: `libuxplay/uxplay.cpp、libuxplay/uxplay_api.h、src/airplayworker.cpp、src/airplayworker.h、src/mainwindow.cpp、src/mainwindow.h、src/main.cpp`

### 問題 - Start/Stop 只能重啟整個 App，引擎停止不乾淨

stop_uxplay 走 QueuedConnection 永遠不會被 worker 執行，cleanup 又直接 exit(0)。

### 根因 - AirPlayWorker 沒有 Qt event loop，Queued 訊號不會派送

worker 的 run() 是自訂阻塞迴圈，GUI 端只能用 Direct call 或引擎自己的 shutdown 狀態。

### 修改 - 引擎改為單次 start_uxplay，stop 由引擎 thread 自行拆除

以 build/phase2a 連續 Stop/Start 5 次：每次都重新
Initialized server socket(s)、register_dnssd、UxPlay engine ready，
App 全程存活，無 terminate。ready 回呼在引擎真正就緒後才發出，
UI 不再提前顯示 started。

- 新增 ready callback、reset_engine_options／reset_uxplay_state
- cleanup 移除 exit，錯誤改回傳負數 exit code
- GUI 直接呼叫 stopAirplay 並等待，崩潰 backoff 1／2／5／10 秒
- 新增 --start／--stop IPC，托盤 Start/Stop 改為熱切換

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.11 06:57 修正安裝包缺少 FFmpeg DLL 導致引擎啟動即退出

**類型**: 修正 · **檔案**: `make_release_CI.sh、make_release_CI_arm64.sh、product.wxs`

### 問題 - MSI 安裝後啟動，引擎在 gstreamer_init() 失敗並退出

### 根因 - FFmpeg 版本漂移，dll.txt 仍列舊版

CI 的 GStreamer 使用 avcodec-63／avformat-63／avutil-61，但
stuff/dll.txt 仍列 62／60／11；舊檔不存在，新檔又不在清單中，
libgstlibav.dll 被 GStreamer blacklist。

### 修改 - release 腳本改用 objdump 依賴閉包並在打包後驗證 plugin

以 objdump 解析 app、Qt／GStreamer DLL 與 plugin 的匯入表，
遞迴複製所有存在於 MSYS2 prefix 的 DLL；打包後逐一檢查非系統
匯入是否齊全，並用 gst-inspect 驗證 appsrc、avdec_h264、
playbin、autovideosink、h264parse 可載入。本機以 UCRT64 的
libgstlibav.dll 模擬，closure 收集 114 個 DLL，blacklist 為 0，
avdec_h264 可載入。

- 讓 arm64 腳本依 MSYSTEM_PREFIX 改寫 dll.txt 的 /ucrt64 路徑
- 缺少的 dll.txt 項目改為警告，不再靜默跳過
- MSI 允許同版本升級，nightly 同版本可直接覆蓋

**相關文件**: docs/DEVELOPERS-GUIDE.md

---

## 2026.11.11 06:03 修正 AirPlay 快速重連後畫面定格

**類型**: 修正 · **檔案**: `libuxplay/lib/raop_rtp_mirror.c`

### 問題 - iPad 斷線後快速重連，畫面停在上一幀

### 根因 - mirror thread 自行結束時 joined 仍為 0，start 因此直接 return

### 修改 - stop() 即使 running=false 也 join，start() 回收上一個 thread

- 新增 stopping 狀態，並在 concurrent stop 時等待
- start 被跳過時記錄 running/joined/stopping

### 驗證 - 快速重連

- `BUILD_DIR=build/fix bash scripts/dev_build.sh` 建置通過。
- 已用 iPad 停止／重啟鏡像實測：第二次連線恢復正常，畫面不再定格。

**相關文件**: [開發者指南](DEVELOPERS-GUIDE.md)

---

## 2026.11.11 05:56 修正 dev exe 直接啟動缺少 libgcc_s_seh-1.dll

**類型**: 修正 · **檔案**: `scripts/dev_build.sh、docs/DEVELOPERS-GUIDE.md`

### 問題 - 直接雙擊 build/dev/uxplay-windows.exe 會找不到 libgcc_s_seh-1.dll

### 根因 - dev exe 動態連結 MinGW runtime，啟動環境沒有 MSYS2 PATH

Explorer／debugger 不繼承 MSYS2 PATH；Qt6Core 與 GStreamer 也依賴同一個 DLL。

### 修改 - dev_build.sh 產生 build/dev/run-dev.cmd，設定 PATH／QT_PLUGIN_PATH／GST_PLUGIN_PATH

- 指南補上直接啟動、debugger 環境與疑難排解

**相關文件**: [開發者指南](DEVELOPERS-GUIDE.md)

---

## 2026.11.11 05:52 新增本地建置／除錯腳本與開發者指南

**類型**: 文件 · **檔案**: `scripts/dev_build.sh、scripts/dev_run.sh、docs/DEVELOPERS-GUIDE.md、.markdownlint.json、src/main.cpp、src/mainwindow.cpp、TODO.md`

### 問題 - 本地 debug 要手動設 PATH／Qt plugin／GStreamer／Bonjour SDK，開發指南只提到 make_release.sh

### 根因 - 沒有 dev build 入口；App 會強制覆寫 GST_PLUGIN_PATH，也沒有把 -d 傳給引擎的簡便方式

### 修改 - 新增 dev_build/dev_run 腳本與 --engine-debug

- App 只在 bundled plugin 存在時覆寫 GST_PLUGIN_PATH，dev build 改用 MSYS2 plugin
- 改寫 DEVELOPERS-GUIDE 為本地開發單一入口，並補上狀態位置、重置與疑難排解

**相關文件**:

- [建置文件](BUILDING.md)
- [待辦清單](../TODO.md)

---

## 2026.11.11 05:41 Phase 1：連線事件、引擎日誌與單一實例

**類型**: 功能 · **檔案**: `src/mainwindow.cpp、src/airplayworker.cpp、src/main.cpp、src/logging.cpp、src/logging.h、libuxplay/uxplay.cpp、libuxplay/uxplay_api.h、CMakeLists.txt、TODO.md`

### 問題 - UI 只看得到 running/streaming 的推測狀態；引擎錯誤與連線事件不可見，多開會搶埠，Bonjour 停止時只能失敗

### 根因 - 引擎的 conn_init／conn_destroy／report_client_request 與日誌沒有接到 GUI；沒有單一實例；只檢查服務存在

### 修改 - 接上連線事件與引擎日誌，新增 rolling log 與 Open Log

- tray Start/Stop（以 App 重啟套用）、狀態圖示與 tooltip、單一實例叫回既有視窗
- Bonjour 改檢查執行狀態並嘗試啟動；主視窗顯示最後錯誤

### 驗證 - Phase 1

- `ninja -C build/ucrt64` 建置通過。
- 實機啟動：Bonjour running、engine 啟動、`register_dnssd` 成功，日誌寫入 `%LOCALAPPDATA%\leapbtw\uxplay-windows\logs\uxplay-windows.log`。
- 第二實例會退出並叫回既有視窗；`--restart` 實例可在舊行程結束後接手。
- `server_enabled=false` 時不啟動引擎，主視窗顯示「AirPlay stopped」。

**相關文件**: [待辦清單](../TODO.md)

---

## 2026.11.11 05:11 接入 changelogkit 並建立 TODO 路線圖

**類型**: 工具 · **檔案**: `.changelog.toml、docs/ChangeHistory.md、TODO.md`

### 問題 - 改動紀錄與待辦散落在 commit 與對話中，缺少可瀏覽的變更歷史與集中待辦

### 根因 - 專案先前沒有 changelogkit 設定，也沒有根目錄 TODO.md

### 修改 - 接入 changelogkit 並建立 AirPlay 改進路線圖

- 新增 `.changelog.toml`：history 指向 `docs/ChangeHistory.md`、todo 指向 `TODO.md`。
- 新增 `docs/ChangeHistory.md`（由 changelogkit 維護）與根目錄 `TODO.md` 分期清單。

**相關文件**:

- [開發者指南](DEVELOPERS-GUIDE.md)
- [待辦清單](../TODO.md)

---
