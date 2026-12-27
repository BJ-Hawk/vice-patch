# Laboratorio di vibrazione

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · **Italiano** · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Una finestra con il codice di vibrazione della mod e dei cursori, per modellare gli effetti con il controller in mano. Il gioco non serve.

Avvia `tools\vibration-lab\build.bat`. Compila `build\vibration-lab\VibrationLab.exe` e lo apre; con `no-run` compila soltanto. Richiede lo stesso compilatore della mod.

- Scegli in Effect uno degli effetti della mod, o trasformalo in uno nuovo.
- La barra spaziatrice, o Croce / A sul controller, lo riproduce.
- Un effetto è un elenco di parti. Ognuna ha, per ciascun lato, una forza all'inizio e alla fine, oltre a una durata, un'attesa prima di partire e un tremolo. Il lato sinistro è il motore pesante, il destro quello leggero.
- Gain e Minimum regolano come un tipo di controller (Xbox o Sony) rende tutti gli effetti, finché il laboratorio è aperto. Non fanno parte della riga copiata.
- La riga in basso è l'effetto come si scrive in `src/shared/rumble.cpp`. Copiala lì perché la mod lo usi.
