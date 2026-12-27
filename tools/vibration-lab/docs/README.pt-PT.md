# Laboratório de vibração

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · **Português (Portugal)** · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Uma janela com o código de vibração do mod e controlos deslizantes, para moldar efeitos com o comando na mão. Não é preciso o jogo.

Execute `tools\vibration-lab\build.bat`. Compila `build\vibration-lab\VibrationLab.exe` e abre a janela; com `no-run`, apenas compila. Precisa do mesmo compilador que o mod.

- Escolha em Effect um dos efeitos do mod, ou transforme-o num novo.
- Espaço, ou X / A no comando, reproduz o efeito.
- Um efeito é uma lista de partes. Cada uma tem, para cada lado, uma força no início e no fim, além de duração, espera antes de começar e tremolo. O lado esquerdo é o motor pesado e o direito é o leve.
- Gain e Minimum ajustam a forma como um tipo de comando (Xbox ou Sony) reproduz todos os efeitos, enquanto o laboratório estiver aberto. Não fazem parte da linha copiada.
- A linha em baixo é o efeito tal como se escreve em `src/shared/rumble.cpp`. Copie-a para lá para o mod a passar a usar.
