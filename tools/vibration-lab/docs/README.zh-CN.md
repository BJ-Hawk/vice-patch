# 振动实验室

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · **简体中文** · [繁體中文](README.zh-TW.md)

一个带有模组振动代码和滑块的窗口，手持手柄即可调整效果，不需要游戏。

运行 `tools\vibration-lab\build.bat`。它会编译 `build\vibration-lab\VibrationLab.exe` 并打开；加上 `no-run` 则只编译。需要与模组相同的编译器。

- 在 Effect 中选择模组的某个效果，或把它改成新的效果。
- 按空格键，或手柄上的叉键 / A 键播放。
- 一个效果由若干段组成。每段包含左右两侧各自的起始强度和结束强度、时长、开始前的等待时间以及颤动。左侧是重马达，右侧是轻马达。
- Gain 和 Minimum 调整某一类手柄（Xbox 或 Sony）呈现所有效果的方式，仅在实验室打开期间有效。它们不包含在复制的代码行中。
- 底部的代码行就是该效果在 `src/shared/rumble.cpp` 中的写法。复制过去，模组就会使用它。
