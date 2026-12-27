# Vibration lab

**English** · [Português (Brasil)](docs/README.pt-BR.md) · [Português (Portugal)](docs/README.pt-PT.md) · [Español (España)](docs/README.es-ES.md) · [Español (México)](docs/README.es-MX.md) · [Français](docs/README.fr-FR.md) · [Deutsch](docs/README.de-DE.md) · [Italiano](docs/README.it-IT.md) · [Polski](docs/README.pl-PL.md) · [Русский](docs/README.ru-RU.md) · [한국어](docs/README.ko-KR.md) · [简体中文](docs/README.zh-CN.md) · [繁體中文](docs/README.zh-TW.md)

A window with the mod's vibration code and sliders, to shape effects with the pad in hand. The game is not needed.

Run `tools\vibration-lab\build.bat`. It builds `build\vibration-lab\VibrationLab.exe` and opens it; with `no-run` it only builds. It needs the same compiler as the mod.

- Pick one of the mod's effects in Effect, or change it into a new one.
- Space, or Cross / A on the pad, plays it.
- An effect is a list of parts. Each has a strength at its start and at its end for each side, a length, a wait before it and a tremolo. The left side is the heavy motor and the right side the light one.
- Gain and Minimum adjust how one kind of pad (Xbox or Sony) renders every effect, for as long as the lab is open. They are not part of the copied line.
- The line at the bottom is the effect as written in `src/shared/rumble.cpp`. Copy it there to make the mod use it.
