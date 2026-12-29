# Voltz

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · **繁體中文**

一個手持手把調整震動效果的程式，不需要遊戲。它用模組自己的程式碼（`src/shared/effect.cpp` 和 `rumble.cpp`）播放效果，因此這裡感受到的就是遊戲裡播放的。

![Voltz](screenshot.png)

## 執行

執行 `tools\voltz\build.bat`。它會在本資料夾中編譯 `build\Voltz.exe` 並開啟；加上 `no-run` 則只編譯。需要與模組相同的編譯器。`test.bat` 執行它的檢查。

## 功能

- 左側依 `rumble.cpp` 中的寫法列出模組的效果。選一個作為起點。
- 時間軸為每個馬達提供一條軌道。拖曳控制點改變強度，拖曳尺規上的控點改變段落長度；按住 Shift 同時移動兩條軌道。播放時有播放指標隨之移動。全部設定在右側的「屬性」中。
- 開啟「停止」旁邊的時鐘按鈕後，播放會先等待 1 到 60 秒（在旁邊的欄位設定），讓你有時間放下滑鼠、拿起手把。時間軸上會顯示倒數，按「停止」取消。手把上的按鍵一律立即播放。
- 循環播放會一直重播效果直到按「停止」，兩次之間可停頓 0 到 60 秒。每一輪播放的都是畫面上的內容，所以改動在下一輪就能感覺到。它和「重複次數」不同，不會隨效果儲存。
- A 和 B 儲存兩個版本，可以先後感受。未使用的那個用虛線繪製，名稱顯示在圖表上方。在第一次使用 A 或 B 之前，兩者都是你選取的效果。
- 「儲存」把效果儲存為 `.vibe` 檔案（一行文字），位於 `文件\Voltz`。
- 「套用到模組」先顯示將被取代的程式行，然後把效果寫到 `src/shared/rumble.cpp` 中的某個模組效果上。編譯模組後生效。
- 「複製」和「貼上」透過剪貼簿傳遞效果程式行。
- 「增益」和「最小值」在程式開啟期間改變某一類手把（Xbox 或 Sony）呈現所有效果的方式，不隨效果儲存。
- 語言跟隨 Windows，可在「編輯」功能表或狀態列中切換。不支援螢幕閱讀器。

## 按鍵與手把

空白鍵或叉鍵 / A 播放，Esc 或圓圈 / B 停止。鍵盤上的 X 或手把的方塊 / X 切換 A 和 B。Ctrl+Z 復原，Ctrl+Y 重做，Ctrl+O 開啟，Ctrl+S 儲存，Ctrl+Shift+S 另存新檔，Ctrl+Enter 套用到模組。Ctrl+C 和 Ctrl+V 複製、貼上效果程式行；Insert 和 Del 新增、移除段落。Alt 或 F10 進入功能表，F1 列出快速鍵，Tab 和方向鍵可到達所有控制項。滾輪捲動面板；按住 Ctrl 時改變滑鼠下的數值。

## 資料夾

```
voltz/
├── assets/         圖示、版本資訊和資訊清單
├── build/          編譯產物，不在儲存庫中
├── docs/           本頁的其他語言版本和上面的圖片
├── scripts/        尋找編譯器、繪製圖示
├── src/            程式
│   ├── app/        狀態與命令
│   ├── core/       效果程式行、復原與重做
│   ├── i18n/       文字
│   │   └── lang/   每種語言一個檔案
│   ├── input/      手把
│   ├── ui/         介面繪製：功能表、面板、時間軸、對話框
│   └── main.cpp    視窗及其輸入
├── tests/          程式各部分的檢查
├── build.bat       編譯並開啟
└── test.bat        執行檢查
```

每種語言是 `src/i18n/lang` 中的一個檔案。新增語言就是在那裡建立新檔案，並在 `src/i18n/strings.cpp` 中加入一行。
