# Voltz

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · **Español (México)** · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Un programa para dar forma a efectos de vibración con el control en la mano. No se necesita el juego. Los reproduce con el código del propio mod (`src/shared/effect.cpp` y `rumble.cpp`), así que lo que se siente aquí es lo que reproduce el juego.

![Voltz](screenshot.png)

## Cómo se ejecuta

Ejecuta `tools\voltz\build.bat`. Compila `build\Voltz.exe` en esta carpeta y lo abre; con `no-run` solo compila. Requiere el mismo compilador que el mod. `test.bat` corre sus verificaciones.

## Qué hace

- Los efectos del mod aparecen a la izquierda, tal como están en `rumble.cpp`. Elige uno para empezar.
- La línea de tiempo tiene una pista para cada motor. Arrastra los puntos para cambiar la fuerza y el controlador de la regla para cambiar la duración de una parte; Shift mueve ambas pistas. Un cursor avanza mientras suena. Todos los ajustes están en Propiedades, a la derecha.
- El botón del reloj, junto a Detener, hace que Probar espere de 1 a 60 segundos, ajustados en el campo de al lado: lo que se tarda en soltar el mouse y tomar el control. Aparece una cuenta regresiva sobre la línea de tiempo y Detener la cancela. El botón del propio control siempre actúa al momento.
- El bucle prueba el efecto una y otra vez hasta usar Detener, con una pausa de 0 a 60 segundos entre una vez y otra. Cada vuelta usa lo que hay en pantalla, así que un cambio se nota en la siguiente. No se guarda con el efecto, a diferencia de las Repeticiones.
- A y B guardan dos versiones, para sentir una después de la otra. La que no está en uso se dibuja punteada y su nombre aparece arriba de la gráfica. Hasta que se pida A o B por primera vez, las dos tienen el efecto que elijas.
- Guardar conserva un efecto como archivo `.vibe`, una línea de texto, en `Documentos\Voltz`.
- Aplicar al mod escribe el efecto sobre uno de los del mod en `src/shared/rumble.cpp`, después de mostrar la línea que reemplaza. Compila el mod para usarlo.
- Copiar y Pegar llevan la línea del efecto por el portapapeles.
- Ganancia y Mínimo cambian cómo un tipo de control (Xbox o Sony) reproduce todos los efectos, mientras el programa esté abierto. No se guardan con el efecto.
- El idioma sigue al de Windows y se puede cambiar en el menú Editar o en la barra de estado. No es compatible con lectores de pantalla.

## Teclas y control

La barra espaciadora, o Cruz / A, lo prueba; Esc, o Círculo / B, lo detiene. X en el teclado, o Cuadrado / X en el control, alterna entre A y B. Ctrl+Z deshace y Ctrl+Y rehace. Ctrl+O abre, Ctrl+S guarda, Ctrl+Shift+S guarda como y Ctrl+Enter lo aplica al mod. Ctrl+C y Ctrl+V copian y pegan la línea del efecto; Insert y Supr agregan y quitan una parte. Alt o F10 lleva a los menús, F1 muestra los atajos, y Tab y las flechas llegan a todos los controles. La rueda desplaza un panel; con Ctrl cambia el número bajo el mouse.

## Carpetas

```
voltz/
├── assets/         ícono, información de versión y manifiesto
├── build/          lo que se compila, fuera del repositorio
├── docs/           esta página en los otros idiomas y la imagen de arriba
├── scripts/        encontrar el compilador, dibujar el ícono
├── src/            el programa
│   ├── app/        estado y comandos
│   ├── core/       líneas de efecto, deshacer y rehacer
│   ├── i18n/       textos
│   │   └── lang/   un archivo por idioma
│   ├── input/      controles
│   ├── ui/         dibujo: menús, paneles, línea de tiempo, diálogos
│   └── main.cpp    la ventana y su entrada
├── tests/          pruebas de cada parte del programa
├── build.bat       compila y abre
└── test.bat        corre las verificaciones
```

Cada idioma es un archivo en `src/i18n/lang`. Uno nuevo es un archivo nuevo ahí y su línea en `src/i18n/strings.cpp`.
