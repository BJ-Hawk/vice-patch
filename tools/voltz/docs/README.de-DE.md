# Voltz

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · **Deutsch** · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Ein Programm, um Vibrationseffekte mit dem Controller in der Hand zu formen. Das Spiel wird nicht gebraucht. Es spielt sie mit dem Code des Mods selbst ab (`src/shared/effect.cpp` und `rumble.cpp`): Was man hier spürt, spielt auch das Spiel.

![Voltz](screenshot.png)

## Starten

Starte `tools\voltz\build.bat`. Es baut `build\Voltz.exe` in diesem Ordner und öffnet das Programm; mit `no-run` wird nur gebaut. Es braucht denselben Compiler wie der Mod. `test.bat` führt seine Prüfungen aus.

## Was es kann

- Links stehen die Effekte des Mods, so wie sie in `rumble.cpp` sind. Wähle einen als Ausgangspunkt.
- Die Zeitleiste hat eine Spur je Motor. Ziehe die Punkte, um die Stärke zu ändern, und den Griff im Lineal für die Länge eines Teils; Umschalt bewegt beide Spuren. Beim Abspielen läuft ein Abspielkopf mit. Alle Einstellungen liegen rechts unter Eigenschaften.
- Die Uhr-Schaltfläche neben Stopp lässt Abspielen 1 bis 60 Sekunden warten, einstellbar im Feld daneben: so lange, bis die Maus losgelassen und der Controller in der Hand ist. Ein Countdown erscheint über der Zeitleiste, Stopp bricht ihn ab. Die Taste am Controller spielt immer sofort ab.
- Die Schleife spielt den Effekt immer wieder bis Stopp, mit einer Pause von 0 bis 60 Sekunden dazwischen. Jede Runde spielt, was auf dem Bildschirm steht, eine Änderung ist also beim nächsten Mal zu spüren. Anders als die Wiederholungen wird sie nicht mit dem Effekt gespeichert.
- A und B halten zwei Fassungen, um eine nach der anderen zu spüren. Die nicht benutzte wird gestrichelt gezeichnet und über dem Diagramm benannt. Solange A oder B noch nicht gewählt wurde, enthalten beide den ausgesuchten Effekt.
- Speichern bewahrt einen Effekt als `.vibe`-Datei auf, eine Textzeile, in `Dokumente\Voltz`.
- In den Mod übernehmen schreibt den Effekt über einen Effekt des Mods in `src/shared/rumble.cpp`, nachdem die ersetzte Zeile gezeigt wurde. Baue den Mod, um ihn zu nutzen.
- Kopieren und Einfügen bringen die Effektzeile durch die Zwischenablage.
- Verstärkung und Minimum ändern, wie eine Art von Controller (Xbox oder Sony) alle Effekte wiedergibt, solange das Programm offen ist. Sie werden nicht mit dem Effekt gespeichert.
- Die Sprache folgt Windows und lässt sich im Menü Bearbeiten oder in der Statusleiste ändern. Screenreader werden nicht unterstützt.

## Tasten und Controller

Die Leertaste oder Kreuz / A spielt ab; Esc oder Kreis / B stoppt. X auf der Tastatur oder Quadrat / X am Controller wechselt zwischen A und B. Strg+Z macht rückgängig, Strg+Y wiederholt. Strg+O öffnet, Strg+S speichert, Strg+Umschalt+S speichert unter, Strg+Eingabe übernimmt in den Mod. Strg+C und Strg+V kopieren und fügen die Effektzeile ein; Einfg und Entf fügen einen Teil hinzu und entfernen ihn. Alt oder F10 führt zu den Menüs, F1 zeigt die Tastenkürzel, und Tab und die Pfeile erreichen jedes Bedienelement. Das Mausrad scrollt ein Feld; mit Strg ändert es die Zahl unter der Maus.

## Ordner

```
voltz/
├── assets/         Icon, Versionsangaben und Manifest
├── build/          das Gebaute, nicht im Repository
├── docs/           diese Seite in den anderen Sprachen und das Bild oben
├── scripts/        den Compiler finden, das Icon zeichnen
├── src/            das Programm
│   ├── app/        Zustand und Befehle
│   ├── core/       Effektzeilen, Rückgängig und Wiederholen
│   ├── i18n/       Texte
│   │   └── lang/   eine Datei je Sprache
│   ├── input/      Controller
│   ├── ui/         Zeichnen: Menüs, Felder, Zeitleiste, Dialoge
│   └── main.cpp    das Fenster und seine Eingaben
├── tests/          Prüfungen aller Teile des Programms
├── build.bat       baut und öffnet
└── test.bat        führt die Prüfungen aus
```

Jede Sprache ist eine Datei in `src/i18n/lang`. Eine neue Sprache ist eine neue Datei dort und ihre Zeile in `src/i18n/strings.cpp`.
