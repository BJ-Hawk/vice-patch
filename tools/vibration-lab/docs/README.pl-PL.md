# Laboratorium wibracji

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · **Polski** · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Okno z kodem wibracji moda i suwakami do kształtowania efektów z padem w ręku. Gra nie jest potrzebna.

Uruchom `tools\vibration-lab\build.bat`. Buduje `build\vibration-lab\VibrationLab.exe` i otwiera okno; z `no-run` tylko buduje. Wymaga tego samego kompilatora co mod.

- Wybierz w polu Effect jeden z efektów moda albo zrób z niego nowy.
- Spacja albo X / A na padzie odtwarza efekt.
- Efekt to lista części. Każda ma dla każdej strony siłę na początku i na końcu, a także długość, przerwę przed startem i tremolo. Lewa strona to ciężki silnik, prawa lekki.
- Gain i Minimum zmieniają to, jak jeden rodzaj pada (Xbox lub Sony) oddaje wszystkie efekty, dopóki laboratorium jest otwarte. Nie należą do kopiowanej linii.
- Linia na dole to efekt zapisany tak jak w `src/shared/rumble.cpp`. Skopiuj ją tam, żeby mod go używał.
