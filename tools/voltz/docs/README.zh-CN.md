# Voltz

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · **简体中文** · [繁體中文](README.zh-TW.md)

一个手持手柄调整振动效果的程序，不需要游戏。它用模组自己的代码（`src/shared/effect.cpp` 和 `rumble.cpp`）播放效果，因此这里感受到的就是游戏里播放的。

![Voltz](screenshot.png)

## 运行

运行 `tools\voltz\build.bat`。它会在本文件夹中编译 `build\Voltz.exe` 并打开；加上 `no-run` 则只编译。需要与模组相同的编译器。`test.bat` 运行它的检查。

## 功能

- 左侧按 `rumble.cpp` 中的写法列出模组的效果。选一个作为起点。
- 时间轴为每个马达提供一条轨道。拖动控制点改变强度，拖动标尺上的手柄改变段的时长；按住 Shift 同时移动两条轨道。播放时有播放指针随之移动。全部设置在右侧的“属性”中。
- 打开“停止”旁边的时钟按钮后，播放会先等待 1 到 60 秒（在旁边的框里设置），让你有时间放下鼠标、拿起手柄。时间轴上会显示倒计时，按“停止”取消。手柄上的按键始终立即播放。
- 循环播放会一直重放效果直到按“停止”，两次之间可停顿 0 到 60 秒。每一轮播放的都是屏幕上的内容，所以改动在下一轮就能感觉到。它与“重复次数”不同，不会随效果保存。
- A 和 B 保存两个版本，可以先后感受。未使用的那个用虚线绘制，名称显示在图表上方。在第一次使用 A 或 B 之前，两者都是你选中的效果。
- “保存”把效果保存为 `.vibe` 文件（一行文本），位于 `文档\Voltz`。
- “应用到模组”先显示将被替换的代码行，然后把效果写到 `src/shared/rumble.cpp` 中的某个模组效果上。编译模组后生效。
- “复制”和“粘贴”通过剪贴板传递效果代码行。
- “增益”和“最小值”在程序打开期间改变某一类手柄（Xbox 或 Sony）呈现所有效果的方式，不随效果保存。
- 语言跟随 Windows，可在“编辑”菜单或状态栏中切换。不支持屏幕阅读器。

## 按键与手柄

空格或叉键 / A 播放，Esc 或圆圈 / B 停止。键盘上的 X 或手柄的方块 / X 切换 A 和 B。Ctrl+Z 撤销，Ctrl+Y 重做，Ctrl+O 打开，Ctrl+S 保存，Ctrl+Shift+S 另存为，Ctrl+Enter 应用到模组。Ctrl+C 和 Ctrl+V 复制、粘贴效果代码行；Insert 和 Del 添加、删除段。Alt 或 F10 进入菜单，F1 列出快捷键，Tab 和方向键可到达所有控件。滚轮滚动面板；按住 Ctrl 时改变鼠标下的数值。

## 文件夹

```
voltz/
├── assets/         图标、版本信息和清单
├── build/          编译产物，不在仓库中
├── docs/           本页的其他语言版本和上面的图片
├── scripts/        查找编译器、绘制图标
├── src/            程序
│   ├── app/        状态与命令
│   ├── core/       效果代码行、撤销与重做
│   ├── i18n/       文本
│   │   └── lang/   每种语言一个文件
│   ├── input/      手柄
│   ├── ui/         界面绘制：菜单、面板、时间轴、对话框
│   └── main.cpp    窗口及其输入
├── tests/          程序各部分的检查
├── build.bat       编译并打开
└── test.bat        运行检查
```

每种语言是 `src/i18n/lang` 中的一个文件。新增语言就是在那里新建文件，并在 `src/i18n/strings.cpp` 中添加一行。
