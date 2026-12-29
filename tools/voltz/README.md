# Voltz

**English** · [Português (Brasil)](docs/README.pt-BR.md) · [Português (Portugal)](docs/README.pt-PT.md) · [Español (España)](docs/README.es-ES.md) · [Español (México)](docs/README.es-MX.md) · [Français](docs/README.fr-FR.md) · [Deutsch](docs/README.de-DE.md) · [Italiano](docs/README.it-IT.md) · [Polski](docs/README.pl-PL.md) · [Русский](docs/README.ru-RU.md) · [한국어](docs/README.ko-KR.md) · [简体中文](docs/README.zh-CN.md) · [繁體中文](docs/README.zh-TW.md)

A program to shape vibration effects with the pad in hand. The game is not needed. It plays them with the mod's own code (`src/shared/effect.cpp` and `rumble.cpp`), so what is felt here is what the game plays.

![Voltz](docs/screenshot.png)

## Run

Run `tools\voltz\build.bat`. It builds `build\Voltz.exe` in this folder and opens it; with `no-run` it only builds. It needs the same compiler as the mod. `test.bat` runs its checks.

## What it does

- The mod's effects are listed on the left, as they are in `rumble.cpp`. Pick one to start from.
- The timeline has a track for each motor. Drag the points to change the strength, and the handle on the ruler to change the length of a part; Shift moves both tracks. A playhead follows while it plays. Every setting is under Properties, on the right.
- The clock button beside Stop makes Play wait from 1 to 60 seconds, set in the field next to it, for the time it takes to put the mouse down and pick up the pad. A countdown shows over the timeline and Stop cancels it. The pad's own button always plays at once.
- Loop plays the effect again and again until Stop, with a pause of 0 to 60 seconds between one play and the next. Each round plays what is on screen, so a change is felt on the next one. It is not saved with the effect, unlike Repeats.
- A and B hold two versions, to feel one after the other. The one not in use is drawn dashed and named above the graph. Until A or B is first asked for, both hold the effect you pick.
- Save keeps an effect as a `.vibe` file, one line of text, in `Documents\Voltz`.
- Apply to mod writes the effect over one of the mod's in `src/shared/rumble.cpp`, after showing the line it replaces. Build the mod to use it.
- Copy and Paste move the effect line through the clipboard.
- Gain and Minimum change how one kind of pad (Xbox or Sony) renders every effect, for as long as the program is open. They are not saved with the effect.
- The language follows Windows and can be changed in the Edit menu or on the status bar. Screen readers are not supported.

## Keys and pad

Space, or Cross / A, plays; Esc, or Circle / B, stops. X, or Square / X on the pad, switches A and B. Ctrl+Z undoes and Ctrl+Y redoes. Ctrl+O opens, Ctrl+S saves, Ctrl+Shift+S saves as and Ctrl+Enter applies to the mod. Ctrl+C and Ctrl+V copy and paste the effect line; Insert and Del add and remove a part. Alt or F10 reaches the menus, F1 lists the shortcuts, and Tab and the arrows reach every control. The wheel scrolls a panel; with Ctrl it changes the number under the mouse.

## Folders

```
voltz/
├── assets/         icon, version information and manifest
├── build/          what is built, not in the repository
├── docs/           this page in the other languages, and the picture above
├── scripts/        finding the compiler, drawing the icon
├── src/            the program
│   ├── app/        state and commands
│   ├── core/       effect lines, undo and redo
│   ├── i18n/       texts
│   │   └── lang/   one file per language
│   ├── input/      pads
│   ├── ui/         drawing: menus, panels, timeline, dialogs
│   └── main.cpp    the window and its input
├── tests/          checks of every part of the program
├── build.bat       builds and opens
└── test.bat        runs the checks
```

Each language is a file in `src/i18n/lang`. A new one is a new file there and its line in `src/i18n/strings.cpp`.
