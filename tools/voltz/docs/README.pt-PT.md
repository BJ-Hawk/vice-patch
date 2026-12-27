# Voltz

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · **Português (Portugal)** · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Um programa para moldar efeitos de vibração com o comando na mão. Não é preciso o jogo. Reproduz-os com o código do próprio mod (`src/shared/effect.cpp` e `rumble.cpp`), por isso o que se sente aqui é o que o jogo reproduz.

![Voltz](screenshot.png)

## Como executar

Execute `tools\voltz\build.bat`. Compila `build\Voltz.exe` nesta pasta e abre o programa; com `no-run`, apenas compila. Precisa do mesmo compilador que o mod. O `test.bat` executa as suas verificações.

## O que faz

- Os efeitos do mod estão na lista à esquerda, tal como estão no `rumble.cpp`. Escolha um para começar.
- A linha temporal tem uma pista para cada motor. Arraste os pontos para mudar a força, e a pega na régua para mudar a duração de uma parte; Shift move as duas pistas. Um cursor acompanha a reprodução. Todos os ajustes estão em Propriedades, à direita.
- O botão do relógio, ao lado de Parar, faz Reproduzir esperar de 1 a 60 segundos, definidos no campo ao lado: o tempo de largar o rato e pegar no comando. Aparece uma contagem sobre a linha do tempo e Parar cancela-a. O botão do próprio comando reproduz sempre de imediato.
- O ciclo reproduz o efeito uma e outra vez até Parar, com uma pausa de 0 a 60 segundos entre uma reprodução e outra. Cada volta reproduz o que está no ecrã, por isso uma alteração sente-se na seguinte. Não é guardado com o efeito, ao contrário das Repetições.
- A e B guardam duas versões, para sentir uma depois da outra. A que não está em uso aparece a tracejado, com o nome por cima do gráfico. Enquanto A ou B não for usado, as duas ficam com o efeito que escolher.
- Guardar guarda um efeito como ficheiro `.vibe`, uma linha de texto, em `Documentos\Voltz`.
- Aplicar no mod grava o efeito sobre um dos efeitos do mod em `src/shared/rumble.cpp`, depois de mostrar a linha que substitui. Compile o mod para o usar.
- Copiar e Colar levam a linha do efeito pela área de transferência.
- Ganho e Mínimo mudam a forma como um tipo de comando (Xbox ou Sony) reproduz todos os efeitos, enquanto o programa estiver aberto. Não são guardados com o efeito.
- O idioma segue o do Windows e pode ser mudado no menu Editar ou na barra de estado. Os leitores de ecrã não são suportados.

## Teclas e comando

Espaço, ou X / A, reproduz; Esc, ou Círculo / B, para. X no teclado, ou Quadrado / X no comando, alterna entre A e B. Ctrl+Z anula e Ctrl+Y refaz. Ctrl+O abre, Ctrl+S guarda, Ctrl+Shift+S guarda como e Ctrl+Enter aplica no mod. Ctrl+C e Ctrl+V copiam e colam a linha do efeito; Insert e Del adicionam e removem uma parte. Alt ou F10 chega aos menus, F1 lista os atalhos, e Tab e as setas chegam a todos os controlos. A roda desloca um painel; com Ctrl, muda o número sob o rato.

## Pastas

```
voltz/
├── assets/         ícone, informações de versão e manifesto
├── build/          o que é compilado, fora do repositório
├── docs/           esta página nos outros idiomas e a imagem acima
├── scripts/        encontrar o compilador, desenhar o ícone
├── src/            o programa
│   ├── app/        estado e comandos
│   ├── core/       linhas de efeito, anular e refazer
│   ├── i18n/       textos
│   │   └── lang/   um ficheiro por idioma
│   ├── input/      comandos de jogo
│   ├── ui/         desenho: menus, painéis, linha temporal, diálogos
│   └── main.cpp    a janela e a respetiva entrada
├── tests/          testes de cada parte do programa
├── build.bat       compila e abre
└── test.bat        executa as verificações
```

Cada idioma é um ficheiro em `src/i18n/lang`. Um idioma novo é um ficheiro novo aí e a respetiva linha em `src/i18n/strings.cpp`.
