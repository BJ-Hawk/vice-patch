# Funciones

[English](../../FEATURES.md) · [Português (Brasil)](../pt-BR/FEATURES.md) · [Português (Portugal)](../pt-PT/FEATURES.md) · **Español (España)** · [Español (México)](../es-MX/FEATURES.md) · [Français](../fr-FR/FEATURES.md) · [Deutsch](../de-DE/FEATURES.md) · [Italiano](../it-IT/FEATURES.md) · [Polski](../pl-PL/FEATURES.md) · [Русский](../ru-RU/FEATURES.md) · [한국어](../ko-KR/FEATURES.md) · [简体中文](../zh-CN/FEATURES.md) · [繁體中文](../zh-TW/FEATURES.md)

Todo lo que hace Vice Patch, una sección por función. Cada función tiene además un README en su carpeta de `src/features/` con los detalles de cómo funciona.

| Función | Qué hace |
|---|---|
| [Salir del juego](#salir-del-juego) | una fila "Salir del juego" al final del menú de pausa |
| [Página Mods](#página-mods) | una fila "Mods" encima de Salir y una página con los ajustes de cada mod |
| [Filtros de pantalla](#filtros-de-pantalla) | quita la viñeta, el tono de color, el grano, los efectos de lente y el espejismo de calor del juego |
| [Saltar el inicio](#saltar-el-inicio) | pasa sola la pantalla de título oscura |
| [Puntero con mando](#puntero-con-mando) | oculta el puntero del ratón mientras se usa un mando |
| [Vibración](#vibración) | el mando responde a lo que haces en las pantallas de Vice Patch |

El idioma del juego se lee del texto de su propio menú de pausa, así que la fila Salir del juego y su pregunta siguen el idioma elegido en el juego.

## Salir del juego

El menú de pausa no tiene forma de salir del juego. Esto añade una fila al final de la lista, después de Mods.

- Selecciónala bajando desde Mods o subiendo desde Mapa, con la cruceta, el stick o las flechas. También vale un clic.
- El resaltado del propio juego abandona la fila donde estaba, así que solo una fila parece seleccionada.
- Confirmar abre una pregunta al estilo de las de guardar y cargar del juego. Sí cierra la ventana del juego como su botón de cerrar; No vuelve al menú.
- Las indicaciones muestran letras de Xbox, símbolos de PlayStation o teclas, según lo último que usaste.
- Mientras la pregunta está abierta el juego no recibe entrada, así que responder no pulsa también un botón del menú.

Detalles: [src/features/exit-game/README.md](../../../src/features/exit-game/docs/README.es-ES.md).

## Saltar el inicio

El juego se abre en una pantalla oscura y espera un botón. El parche sabe por la memoria del juego que esa apertura está en pantalla y pulsa el botón por ti, primero con el mando y con Mayús como alternativa. Después, el juego muestra las indicaciones del dispositivo que tienes (mando de PlayStation o de Xbox).

Detalles: [src/features/skip-start/README.md](../../../src/features/skip-start/docs/README.es-ES.md).

## Puntero con mando

El puntero del ratón se queda en pantalla mientras juegas con un mando. Se oculta con la primera entrada del mando y vuelve con la primera entrada de teclado o ratón. En la pantalla de título también se mantiene oculto, sea cual sea el dispositivo.

Detalles: [src/features/pad-cursor/README.md](../../../src/features/pad-cursor/docs/README.es-ES.md).

## Página Mods

Una fila "Mods" queda encima de "Salir del juego" al final del menú de pausa. Confirmarla (o hacer clic) abre una página hecha como la de Ajustes del juego: los mods son las pestañas de arriba, los ajustes del mod seleccionado son las filas de la izquierda y a la derecha hay una nota sobre la fila seleccionada.

- Arriba y abajo cambian de fila, izquierda y derecha cambian un valor (manteniendo, se repiten), los botones superiores o Q y E cambian de mod, el botón o la tecla X devuelve la fila a su valor por defecto, y Atrás cierra la página.
- Todo se puede pulsar también con el ratón. La página tiene deslizadores, interruptores, elecciones y botones de opción, al estilo del juego.
- La pestaña de Vice Patch tiene los filtros de pantalla y, debajo, "Buscar al iniciar" (Actualizaciones). Las elecciones se guardan en `hexabyss-update.ini`, que explica cada una en comentarios por si prefieres editarlo a mano.
- La página está en el idioma del juego y cubre el menú de pausa mientras está abierta; el juego no recibe entrada entretanto.

Detalles: [src/features/mods-menu/README.md](../../../src/features/mods-menu/docs/README.es-ES.md).

## Filtros de pantalla

El juego pone una viñeta oscura en los bordes y la parte superior de la pantalla, un tono cálido amarillo verdoso sobre la imagen y, en algunos efectos, grano, franjas y distorsión de lente y espejismo de calor sobre el suelo caliente. Cada uno tiene un deslizador en la pestaña de Vice Patch de la página Mods: 0 lo quita, 10 mantiene el del juego (el valor por defecto). La elección se recuerda.

Detalles: [src/features/filters/README.md](../../../src/features/filters/docs/README.es-ES.md).

## Vibración

Cuando juegas con un mando, las pantallas propias de Vice Patch responden con un pulso corto de sus motores.

- Página Mods: un pulso al abrirse, en cada movimiento entre filas, en cada cambio de valor y al volver. L1 (LB) se nota en el lado izquierdo del mando y R1 (RB) en el derecho.
- Salir del juego: un pulso cuando se abre la pregunta, y al responder Sí o No.
- Página de actualización: un pulso doble cuando aparece, un pulso en cada elección y uno al final que indica si la actualización ha funcionado.
- El teclado y el ratón nunca hacen vibrar el mando, y no hay ningún ajuste para desactivar la vibración.
- Está pensada para mandos Xbox, DualSense, DualSense Edge y DualShock 4, por USB o Bluetooth. De momento se ha probado en un DualSense por USB.

Detalles: [DEVELOPING.md](DEVELOPING.md).
