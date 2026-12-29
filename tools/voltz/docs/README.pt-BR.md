# Voltz

[English](../README.md) · **Português (Brasil)** · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Um programa para moldar efeitos de vibração com o controle na mão. Não precisa do jogo. Ele os toca com o código do próprio mod (`src/shared/effect.cpp` e `rumble.cpp`), então o que se sente aqui é o que o jogo toca.

![Voltz](screenshot.png)

## Como rodar

Rode `tools\voltz\build.bat`. Ele compila `build\Voltz.exe` nesta pasta e abre o programa; com `no-run`, só compila. Precisa do mesmo compilador que o mod. O `test.bat` roda as verificações dele.

## O que ele faz

- Os efeitos do mod ficam na lista à esquerda, como estão no `rumble.cpp`. Escolha um para começar.
- A linha do tempo tem uma faixa para cada motor. Arraste os pontos para mudar a força, e a alça na régua para mudar a duração de uma parte; Shift move as duas faixas. Um cursor acompanha enquanto toca. Todos os ajustes ficam em Propriedades, à direita.
- O botão do relógio, ao lado do Parar, faz o Tocar esperar de 1 a 60 segundos, ajustados no campo ao lado dele: o tempo de largar o mouse e pegar o controle. Uma contagem aparece sobre a linha do tempo e o Parar cancela. O botão do próprio controle sempre toca na hora.
- O loop toca o efeito de novo e de novo até o Parar, com uma pausa de 0 a 60 segundos entre uma execução e outra. Cada volta toca o que está na tela, então uma mudança é sentida na seguinte. Não é salvo com o efeito, ao contrário das Repetições.
- A e B guardam duas versões, para sentir uma depois da outra. A que não está em uso aparece tracejada, com o nome acima do gráfico. Enquanto A ou B não for usado, as duas ficam com o efeito que você escolher.
- Salvar guarda um efeito como arquivo `.vibe`, uma linha de texto, em `Documentos\Voltz`.
- Aplicar no mod grava o efeito sobre um dos efeitos do mod em `src/shared/rumble.cpp`, depois de mostrar a linha que ele substitui. Compile o mod para usar.
- Copiar e Colar levam a linha do efeito pela área de transferência.
- Ganho e Mínimo mudam como um tipo de controle (Xbox ou Sony) reproduz todos os efeitos, enquanto o programa estiver aberto. Não são salvos com o efeito.
- O idioma segue o do Windows e pode ser trocado no menu Editar ou na barra de status. Leitores de tela não são atendidos.

## Teclas e controle

Espaço, ou X / A, toca; Esc, ou Círculo / B, para. X no teclado, ou Quadrado / X no controle, alterna entre A e B. Ctrl+Z desfaz e Ctrl+Y refaz. Ctrl+O abre, Ctrl+S salva, Ctrl+Shift+S salva como e Ctrl+Enter aplica no mod. Ctrl+C e Ctrl+V copiam e colam a linha do efeito; Insert e Del adicionam e removem uma parte. Alt ou F10 chega aos menus, F1 lista os atalhos, e Tab e as setas alcançam todos os controles. A roda rola um painel; com Ctrl, muda o número sob o mouse.

## Pastas

```
voltz/
├── assets/         ícone, informações de versão e manifesto
├── build/          o que é compilado, fora do repositório
├── docs/           esta página nos outros idiomas e a imagem acima
├── scripts/        achar o compilador, desenhar o ícone
├── src/            o programa
│   ├── app/        estado e comandos
│   ├── core/       linhas de efeito, desfazer e refazer
│   ├── i18n/       textos
│   │   └── lang/   um arquivo por idioma
│   ├── input/      controles
│   ├── ui/         desenho: menus, painéis, linha do tempo, diálogos
│   └── main.cpp    a janela e a entrada dela
├── tests/          testes de cada parte do programa
├── build.bat       compila e abre
└── test.bat        roda as verificações
```

Cada idioma é um arquivo em `src/i18n/lang`. Um idioma novo é um arquivo novo ali e a linha dele em `src/i18n/strings.cpp`.
