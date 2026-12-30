# mods-menu

[English](../README.md) · **Português (Brasil)** · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

A página Mods, aberta pela linha "Mods" que o `exit-game` desenha acima de "Sair do jogo". Normalmente ela é a própria tela de Configurações do jogo mostrando as configurações do Vice Patch (`shared/nativesettings.cpp`).

- A linha "Mods" é uma cópia de Configurações, então o Aceitar nela é deixado para o jogo, que abre as Configurações. O mod faz hook nas duas funções que preenchem essa tela, e ela mostra uma única aba, Vice Patch, com os filtros de tela sob um título e a verificação de atualizações sob outro. A linha "Mods" de um extensor de scripts também é uma cópia de Configurações, mas o extensor fica com o aperto para uma página dele, então o mod manda esse aperto para o jogo por fora do hook do extensor (`hook::pastHooks`).
- As linhas são criadas pelo construtor de linhas do próprio jogo, com números do mod como valores e os textos de `strings.cpp`. O jogo desenha as linhas, a nota da linha selecionada e os comandos dos botões, e as move e altera como as dele.
- Nada feito ali chega às configurações do jogo: o aviso de valor alterado e os dois botões de restaurar têm hook, e os dois voltam os padrões do mod (10 em cada filtro, a verificação de atualizações ligada).
- Uma mudança é salva na hora no `hexabyss-update.ini`, na thread do próprio mod.

## A página própria do mod

Usada quando a tela do jogo não pode ser: quando as funções do jogo não são as esperadas ou quando as linhas de pausa são desenhadas por cima do jogo. Ela é desenhada como a página de Configurações do próprio jogo (o layout, as cores e os controles foram medidos nela em 1080p): o título no canto superior esquerdo, os mods como abas inclinadas abaixo dele, as configurações do mod selecionado como linhas à esquerda, uma nota sobre a linha selecionada à direita, a posição na lista ("2 / 5") no canto inferior esquerdo e os comandos no canto inferior direito.

- É uma única janela transparente sobre toda a janela do jogo, que nunca toma o foco (`page.cpp`). Enquanto está aberta, `inputblock::hold` mantém a entrada de controle e teclado longe do jogo. A tecla que a abriu não conta até ser solta.
- Linhas: um título abre um grupo; uma configuração é um controle deslizante (de 0 até um máximo, com o número), uma chave (a palavra e uma pílula), uma escolha (a opção, "n / total" e setas) ou um botão de opção (um círculo com um ponto). Uma linha desativada fica apagada e é pulada. Uma lista longa rola, com uma barra fina à direita.
- Teclas: cima e baixo (direcional, analógico, setas, W e S) movem e dão a volta; esquerda e direita (direcional, analógico, setas, A e D) mudam um valor e repetem enquanto pressionadas; confirmar vira uma chave, vai para a próxima opção de uma escolha ou marca um botão de opção; X (ou o botão oeste do controle) volta a linha ao padrão; os botões superiores ou Q e E mudam de mod; Esc, Backspace ou o botão voltar fecham. O mouse clica nas linhas, no trilho do controle deslizante, nas setas, nas abas e nos comandos.
- As abas e suas linhas são montadas a cada tick em `mods_menu.cpp` a partir do estado dos próprios mods, então um valor alterado em qualquer lugar aparece na hora. A aba do Vice Patch tem os filtros de tela (`features/filters`), cada um um controle deslizante de 0 (desligado) a 10 (o do próprio jogo), e abaixo deles um título Atualizações com uma chave, "Verificar ao iniciar". Ela é o `updates=` na seção `[Vice Patch]` do `hexabyss-update.ini`, junto dos filtros (1 ligado, 0 desligado), e é lida quando o jogo inicia, então a mudança vale a partir da próxima vez. O arquivo explica cada configuração em comentários (`src/settings_layout.cpp`), e um valor alterado aqui mantém a explicação.
- As palavras vêm de `strings.cpp`, no idioma do jogo, como a linha de saída. As traduções são deste projeto.

Para testar os controles: coloque um arquivo vazio chamado `vicepatch-preview.on` na pasta mods e reinicie o jogo. Uma segunda aba, "Preview", mostra então todos os tipos de linha com um estado próprio que não é salvo. A prévia só aparece na página própria do mod.

Mais adiante: outros mods poderão listar a própria aba. Hoje só o Vice Patch tem uma.
