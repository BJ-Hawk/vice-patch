# Laboratoire de vibration

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · **Français** · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Une fenêtre avec le code de vibration du mod et des curseurs, pour façonner des effets manette en main. Le jeu n'est pas nécessaire.

Lancez `tools\vibration-lab\build.bat`. Il compile `build\vibration-lab\VibrationLab.exe` et l'ouvre ; avec `no-run`, il compile seulement. Il faut le même compilateur que pour le mod.

- Choisissez dans Effect un des effets du mod, ou transformez-le en un nouvel effet.
- Espace, ou Croix / A sur la manette, le joue.
- Un effet est une liste de parties. Chacune a, pour chaque côté, une force au début et à la fin, ainsi qu'une durée, une attente avant de commencer et un trémolo. Le côté gauche est le moteur lourd, le droit le moteur léger.
- Gain et Minimum règlent la façon dont un type de manette (Xbox ou Sony) restitue tous les effets, tant que le laboratoire est ouvert. Ils ne font pas partie de la ligne copiée.
- La ligne du bas est l'effet tel qu'il s'écrit dans `src/shared/rumble.cpp`. Copiez-la là pour que le mod l'utilise.
