# 震動實驗室

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · **繁體中文**

一個帶有模組震動程式碼和滑桿的視窗，手持手把即可調整效果，不需要遊戲。

執行 `tools\vibration-lab\build.bat`。它會編譯 `build\vibration-lab\VibrationLab.exe` 並開啟；加上 `no-run` 則只編譯。需要與模組相同的編譯器。

- 在 Effect 中選擇模組的某個效果，或把它改成新的效果。
- 按空白鍵，或手把上的叉鍵 / A 鍵播放。
- 一個效果由若干段組成。每段包含左右兩側各自的起始強度和結束強度、長度、開始前的等待時間以及顫動。左側是重馬達，右側是輕馬達。
- Gain 和 Minimum 調整某一類手把（Xbox 或 Sony）呈現所有效果的方式，僅在實驗室開啟期間有效。它們不包含在複製的程式行中。
- 底部的程式行就是該效果在 `src/shared/rumble.cpp` 中的寫法。複製過去，模組就會使用它。
