# Voltz

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · **Italiano** · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Un programma per modellare effetti di vibrazione con il controller in mano. Il gioco non serve. Li riproduce con il codice della mod stessa (`src/shared/effect.cpp` e `rumble.cpp`), quindi ciò che si sente qui è ciò che riproduce il gioco.

![Voltz](screenshot.png)

## Avvio

Avvia `tools\voltz\build.bat`. Compila `build\Voltz.exe` in questa cartella e lo apre; con `no-run` compila soltanto. Richiede lo stesso compilatore della mod. `test.bat` esegue le sue verifiche.

## Cosa fa

- A sinistra ci sono gli effetti della mod, come sono in `rumble.cpp`. Scegline uno da cui partire.
- La linea del tempo ha una traccia per ogni motore. Trascina i punti per cambiare la forza e la maniglia sul righello per cambiare la durata di una parte; Maiusc muove entrambe le tracce. Durante la riproduzione scorre una testina. Tutte le regolazioni sono in Proprietà, a destra.
- Il pulsante con l'orologio, accanto a Ferma, fa aspettare Riproduci da 1 a 60 secondi, impostati nel campo vicino: il tempo di lasciare il mouse e prendere il controller. Sopra la linea temporale compare un conto alla rovescia e Ferma lo annulla. Il tasto del controller riproduce sempre subito.
- Il loop riproduce l'effetto ancora e ancora fino a Ferma, con una pausa da 0 a 60 secondi tra una volta e l'altra. Ogni giro riproduce ciò che è sullo schermo, quindi una modifica si sente al giro dopo. Non viene salvato con l'effetto, a differenza delle Ripetizioni.
- A e B tengono due versioni, per sentirne una dopo l'altra. Quella non in uso è tratteggiata e indicata sopra il grafico. Finché non si chiede A o B, entrambe contengono l'effetto scelto.
- Salva conserva un effetto in un file `.vibe`, una riga di testo, in `Documenti\Voltz`.
- Applica alla mod scrive l'effetto sopra uno di quelli della mod in `src/shared/rumble.cpp`, dopo aver mostrato la riga che sostituisce. Compila la mod per usarlo.
- Copia e Incolla passano la riga dell'effetto per gli appunti.
- Guadagno e Minimo cambiano come un tipo di controller (Xbox o Sony) rende tutti gli effetti, finché il programma è aperto. Non vengono salvati con l'effetto.
- La lingua segue quella di Windows e si cambia nel menu Modifica o nella barra di stato. I lettori di schermo non sono supportati.

## Tasti e controller

Spazio, o Croce / A, riproduce; Esc, o Cerchio / B, ferma. X sulla tastiera, o Quadrato / X sul controller, passa tra A e B. Ctrl+Z annulla e Ctrl+Y ripete. Ctrl+O apre, Ctrl+S salva, Ctrl+Maiusc+S salva con nome e Ctrl+Invio applica alla mod. Ctrl+C e Ctrl+V copiano e incollano la riga dell'effetto; Ins e Canc aggiungono e tolgono una parte. Alt o F10 porta ai menu, F1 elenca le scorciatoie, e Tab e le frecce raggiungono tutti i comandi. La rotellina scorre un pannello; con Ctrl cambia il numero sotto il mouse.

## Cartelle

```
voltz/
├── assets/         icona, informazioni di versione e manifesto
├── build/          ciò che viene compilato, fuori dal repository
├── docs/           questa pagina nelle altre lingue e l'immagine qui sopra
├── scripts/        trovare il compilatore, disegnare l'icona
├── src/            il programma
│   ├── app/        stato e comandi
│   ├── core/       righe di effetto, annulla e ripeti
│   ├── i18n/       testi
│   │   └── lang/   un file per lingua
│   ├── input/      controller
│   ├── ui/         disegno: menu, pannelli, linea del tempo, finestre
│   └── main.cpp    la finestra e i suoi input
├── tests/          verifiche di ogni parte del programma
├── build.bat       compila e apre
└── test.bat        esegue le verifiche
```

Ogni lingua è un file in `src/i18n/lang`. Una nuova è un nuovo file lì e la sua riga in `src/i18n/strings.cpp`.
