# Laboratorio de vibración

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · **Español (México)** · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Una ventana con el código de vibración del mod y controles deslizantes, para dar forma a los efectos con el control en la mano. No se necesita el juego.

Ejecuta `tools\vibration-lab\build.bat`. Compila `build\vibration-lab\VibrationLab.exe` y lo abre; con `no-run` solo compila. Requiere el mismo compilador que el mod.

- Elige en Effect uno de los efectos del mod, o conviértelo en uno nuevo.
- La barra espaciadora, o Cruz / A en el control, lo reproduce.
- Un efecto es una lista de partes. Cada una tiene, para cada lado, una fuerza al inicio y al final, además de duración, espera antes de empezar y trémolo. El lado izquierdo es el motor pesado y el derecho, el ligero.
- Gain y Minimum ajustan cómo un tipo de control (Xbox o Sony) reproduce todos los efectos, mientras el laboratorio esté abierto. No son parte de la línea copiada.
- La línea de abajo es el efecto tal como se escribe en `src/shared/rumble.cpp`. Cópiala ahí para que el mod lo use.
