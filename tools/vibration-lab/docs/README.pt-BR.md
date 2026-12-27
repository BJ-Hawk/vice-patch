# Laboratório de vibração

[English](../README.md) · **Português (Brasil)** · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Uma janela com o código de vibração do mod e controles deslizantes, para moldar efeitos com o controle na mão. Não precisa do jogo.

Rode `tools\vibration-lab\build.bat`. Ele compila `build\vibration-lab\VibrationLab.exe` e abre a janela; com `no-run`, só compila. Precisa do mesmo compilador que o mod.

- Escolha em Effect um dos efeitos do mod, ou transforme-o em um novo.
- Espaço, ou X / A no controle, toca o efeito.
- Um efeito é uma lista de partes. Cada uma tem, para cada lado, uma força no começo e no fim, além de duração, espera antes de começar e tremolo. O lado esquerdo é o motor pesado e o direito é o leve.
- Gain e Minimum ajustam como um tipo de controle (Xbox ou Sony) reproduz todos os efeitos, enquanto o laboratório estiver aberto. Eles não entram na linha copiada.
- A linha na parte de baixo é o efeito como se escreve em `src/shared/rumble.cpp`. Copie para lá para o mod passar a usá-lo.
