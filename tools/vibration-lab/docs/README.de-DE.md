# Vibrationslabor

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · **Deutsch** · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Ein Fenster mit dem Vibrationscode des Mods und Schiebereglern, um Effekte mit dem Controller in der Hand zu formen. Das Spiel wird nicht gebraucht.

Starte `tools\vibration-lab\build.bat`. Es baut `build\vibration-lab\VibrationLab.exe` und öffnet das Fenster; mit `no-run` wird nur gebaut. Es braucht denselben Compiler wie der Mod.

- Wähle unter Effect einen der Effekte des Mods oder mach daraus einen neuen.
- Die Leertaste oder Kreuz / A am Controller spielt ihn ab.
- Ein Effekt ist eine Liste von Teilen. Jeder hat für jede Seite eine Stärke am Anfang und am Ende, dazu eine Länge, eine Wartezeit davor und ein Tremolo. Links sitzt der schwere Motor, rechts der leichte.
- Gain und Minimum passen an, wie eine Art von Controller (Xbox oder Sony) alle Effekte wiedergibt, solange das Labor offen ist. Sie gehören nicht zur kopierten Zeile.
- Die Zeile unten ist der Effekt so, wie er in `src/shared/rumble.cpp` steht. Kopiere sie dorthin, damit der Mod ihn verwendet.
