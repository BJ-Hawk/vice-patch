# mods-menu

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · **Português (Portugal)** · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

A página Mods, aberta pela linha "Mods" que o `exit-game` desenha por cima de "Sair do jogo". Normalmente é o próprio ecrã de Configurações do jogo a mostrar as definições do Vice Patch (`shared/nativesettings.cpp`).

- A linha "Mods" é uma cópia das Configurações, por isso o Aceitar nela é deixado para o jogo, que abre as Configurações. O mod faz hook nas duas funções que preenchem esse ecrã, e ele mostra um único separador, Vice Patch, com os filtros de ecrã sob um título e a verificação de atualizações sob outro. A linha "Mods" de um extensor de scripts também é uma cópia das Configurações, mas o extensor fica com a pressão para uma página dele, por isso o mod envia-a ao jogo por fora do hook do extensor (`hook::pastHooks`).
- As linhas são criadas pelo construtor de linhas do próprio jogo, com números do mod como valores e os textos de `strings.cpp`. O jogo desenha as linhas, a nota da linha selecionada e os comandos dos botões, e move-as e altera-as como as dele.
- Nada do que se faz ali chega às definições do jogo: o aviso de valor alterado e os dois botões de repor têm hook, e os dois repõem as predefinições do mod (10 em cada filtro, a verificação de atualizações ligada).
- Uma alteração é guardada na hora no `hexabyss-update.ini`, na thread do próprio mod.

## A página própria do mod

Usada quando o ecrã do jogo não pode ser: quando as funções do jogo não são as esperadas ou quando as linhas de pausa são desenhadas por cima do jogo. É desenhada como a página de Configurações do próprio jogo (a disposição, as cores e os controlos foram medidos nela a 1080p): o título no canto superior esquerdo, os mods como separadores inclinados por baixo, as definições do mod selecionado como linhas à esquerda, uma nota sobre a linha selecionada à direita, a posição na lista ("2 / 5") no canto inferior esquerdo e os comandos no canto inferior direito.

- É uma única janela transparente sobre toda a janela do jogo, que nunca toma o foco (`page.cpp`). Enquanto está aberta, `inputblock::hold` mantém a entrada de comando e teclado longe do jogo. A tecla que a abriu não conta até ser largada.
- Linhas: um título abre um grupo; uma definição é um controlo deslizante (de 0 até um máximo, com o número), um interruptor (a palavra e uma pílula), uma escolha (a opção, "n / total" e setas) ou um botão de opção (um círculo com um ponto). Uma linha desativada fica esbatida e é saltada. Uma lista longa desloca-se, com uma barra fina à direita.
- Teclas: cima e baixo (direcional, manípulo, setas, W e S) movem e dão a volta; esquerda e direita (direcional, manípulo, setas, A e D) mudam um valor e repetem enquanto premidas; confirmar muda um interruptor, passa à opção seguinte de uma escolha ou marca um botão de opção; X (ou o botão oeste do comando) repõe a linha na predefinição; os botões superiores ou Q e E mudam de mod; Esc, Backspace ou o botão voltar fecham. O rato clica nas linhas, na calha do controlo deslizante, nas setas, nos separadores e nos comandos.
- Os separadores e as suas linhas são construídos a cada tick em `mods_menu.cpp` a partir do estado dos próprios mods, por isso um valor alterado em qualquer lado aparece logo. O separador do Vice Patch tem os filtros de ecrã (`features/filters`), cada um um controlo deslizante de 0 (desligado) a 10 (o do próprio jogo), e por baixo um título Atualizações com um interruptor, "Verificar ao iniciar". É o `updates=` na secção `[Vice Patch]` do `hexabyss-update.ini`, junto dos filtros (1 ligado, 0 desligado), e é lido quando o jogo arranca, por isso a alteração conta a partir do arranque seguinte. O ficheiro explica cada definição em comentários (`src/settings_layout.cpp`), e um valor alterado aqui mantém a explicação.
- As palavras vêm de `strings.cpp`, no idioma do jogo, como a linha de saída. As traduções são deste projeto.

Para experimentar os controlos: coloque um ficheiro vazio chamado `vicepatch-preview.on` na pasta mods e reinicie o jogo. Um segundo separador, "Preview", mostra então todos os tipos de linha com um estado próprio que não é guardado. A pré-visualização só aparece na página própria do mod.

Mais tarde: outros mods poderão listar o seu próprio separador. Hoje só o Vice Patch tem um.
