# Sviluppo

[English](../../DEVELOPING.md) · [Português (Brasil)](../pt-BR/DEVELOPING.md) · [Português (Portugal)](../pt-PT/DEVELOPING.md) · [Español (España)](../es-ES/DEVELOPING.md) · [Español (México)](../es-MX/DEVELOPING.md) · [Français](../fr-FR/DEVELOPING.md) · [Deutsch](../de-DE/DEVELOPING.md) · **Italiano** · [Polski](../pl-PL/DEVELOPING.md) · [Русский](../ru-RU/DEVELOPING.md) · [한국어](../ko-KR/DEVELOPING.md) · [简体中文](../zh-CN/DEVELOPING.md) · [繁體中文](../zh-TW/DEVELOPING.md)

## Organizzazione

```
src
├── main.cpp          l'ingresso della DLL (disattiva il salto del titolo e la riga di uscita del launcher) e il ciclo; non conosce nessuna funzione
├── features.cpp      l'elenco delle funzioni, una riga ciascuna
├── features.h
├── shared            codice usato da più di una funzione
│   ├── devices.cpp
│   ├── diagnostic.cpp
│   ├── effect.cpp
│   ├── extenderrows.cpp
│   ├── feature.h
│   ├── game.cpp
│   ├── gamelang.cpp
│   ├── gamestart.cpp
│   ├── hook.cpp
│   ├── inifile.cpp
│   ├── input.cpp
│   ├── inputblock.cpp
│   ├── lastinput.cpp
│   ├── layered.h
│   ├── log.cpp
│   ├── nativealert.cpp
│   ├── nativesettings.cpp
│   ├── pad.cpp
│   ├── palms.cpp
│   ├── palms_data.cpp
│   ├── pausehook.cpp
│   ├── pausemenu.cpp
│   ├── question.cpp
│   ├── rumble.cpp
│   ├── settings.cpp
│   ├── texthook.cpp
│   ├── ui.cpp
│   ├── window.cpp
│   └── update        l'aggiornamento: controllare, scaricare, sostituire file (nessun disegno)
└── features          una cartella per correzione, ognuna con il suo README.md
    ├── exit-game
    ├── filters
    ├── mods-menu
    ├── pad-cursor
    ├── skip-start
    └── update
tests                 le verifiche eseguite da test.bat
scripts               sign-update.ps1, che firma una release
tools                 programmi per lavorare al mod, nessuno finisce nella DLL (tools/docs/README.it-IT.md)
```

`main.cpp` avvia un thread che chiama una volta l'`init` di ogni funzione e poi il suo `tick` in un ciclo. Una `Feature` è un nome, un `init`, un `tick` e, facoltativamente, uno `start`, un `busy` e un indicatore `first` (vedi `src/shared/feature.h`). L'avvio del gioco ha due blocchi: le funzioni marcate `first` partono quando il gioco si è avviato (`gamestart.cpp`) e le altre solo quando nessuna di quelle è più `busy`. Oggi il primo blocco è l'aggiornamento più il pad cursor (il puntatore deve restare nascosto sopra la pagina di aggiornamento). L'input del gioco viene trovato e nascosto al gioco appena si avvia, così le pagine del primo blocco possono impedirgli di reagire.

Per aggiungere una correzione, crea `src/features/<name>/`, scrivi una `Feature` e aggiungila a `src/features.cpp`. `build.bat` compila ogni cartella per conto suo, quindi i nomi dei file possono ripetersi tra le funzioni. L'unica eccezione a "ogni cartella da sola" è `src/shared/update/`, che `build.bat` elenca su una riga propria.

## Codice condiviso

| File | Cosa offre |
|---|---|
| `game.cpp` | lo stato del gioco letto dalla memoria |
| `window.cpp` | trovare la finestra del gioco e sapere se è in primo piano |
| `devices.cpp` | il dispositivo dell'ultimo input vero, individuato dal mod stesso: tastiera e mouse tramite hook di basso livello, controller tramite XInput e Windows.Gaming.Input (PlayStation distinto da Xbox dal produttore) |
| `input.cpp` | l'ultimo dispositivo di input (tastiera o mouse contro controller, e quale controller) per i comandi a schermo e il puntatore, a partire da `devices.cpp` |
| `pad.cpp` | i pulsanti del controller tramite SDL3 e XInput, per i tasti a cui rispondono le nostre schermate |
| `inputblock.cpp` | nascondere l'input al gioco su ogni percorso (la tabella del launcher, le funzioni di controller e tastiera del gioco, SDL, XInput, messaggi e lettura della tastiera) e aggiungere pulsanti del controller a ciò che legge |
| `pausehook.cpp` | aggiungere righe alla lista di pausa del gioco mentre la costruisce, distinguerle da quelle di altri mod , seguire il focus del gioco e notare la conferma su di esse (il metodo è in [PAUSE-MENU-ROWS.md](PAUSE-MENU-ROWS.md)) |
| `extenderrows.cpp` | chiedere le due righe di pausa a uno script extender quando ne è caricato uno con righe proprie |
| `texthook.cpp` | testi nostri per le etichette del gioco |
| `pausemenu.cpp` | quale riga di pausa è selezionata e (per il ripiego) disegnare una riga come non selezionata con il codice del gioco |
| `gamelang.cpp` | la lingua impostata nel gioco, letta dalla sua impostazione, altrimenti dedotta dalle parole del menu di pausa |
| `lastinput.cpp` | il byte che dice quale tipo di dispositivo è stato usato per ultimo: viene solo scritto, così i comandi del gioco seguono il dispositivo trovato da `devices.cpp` |
| `gamestart.cpp` | quando il gioco si è avviato (compare il componente HUD dell'apertura, letto dalla memoria del gioco), cosa che fa partire i blocchi di avvio, e se l'apertura è a schermo |
| `settings.cpp` | cosa ha scelto il giocatore, in `hexabyss-update.ini` nella cartella mods: la lingua, la proposta della stella e i numeri di ogni mod |
| `inifile.cpp` | impagina una sezione di quel file con un titolo e una descrizione sopra ogni gruppo di impostazioni e una spiegazione dopo ogni valore, così si può modificare a mano (`setValue` conserva la spiegazione quando un valore cambia); `src/settings_layout.cpp` elenca i gruppi della sezione Vice Patch (una funzione che vi salva una nuova impostazione aggiunge il suo gruppo) e `main.cpp` lo esegue una volta all'inizio |
| `ui.cpp` | il font dei titoli del gioco, i comandi della barra in basso e i tasti e pulsanti che rispondono |
| `question.cpp` | il pannello di domanda nello stile del gioco, con le risposte, usato da Esci dal gioco e dall'aggiornamento |
| `nativealert.cpp` | l'avviso a tutto schermo del gioco con testi e pulsanti nostri, usato da Esci dal gioco |
| `nativesettings.cpp` | la schermata Impostazioni del gioco con una pagina nostra: righe create dal costruttore di righe del gioco, senza toccare le impostazioni del gioco |
| `effect.cpp` | che cos'è una vibrazione, a prescindere dal controller: la forza di ogni motore nel tempo, scritta in una riga, come `Effect().ms(35).right(9)` |
| `rumble.cpp` | riproduce le vibrazioni sul controller in uso, da un thread proprio (XInput per Xbox, report HID di output per i controller Sony), e contiene la tabella degli effetti della mod, che una schermata chiede per nome, come in `rumble::play(rumble::Pulse::Move)`; [Voltz](../../../tools/voltz/docs/README.it-IT.md) li prova senza il gioco |
| `layered.h` | posizionare una finestra trasparente sul layout 1080p del gioco e disegnarci dentro |
| `palms.cpp`, `palms_data.cpp` | le sagome di palme delle pagine a schermo intero, da due maschere |
| `update/` | trovare una release più recente, verificare e sostituire i file, e come i mod di uno stesso processo condividono il controllo (vedi [UPDATING.md](UPDATING.md)) |
| `hook.cpp`, `log.cpp` | gli hook (anche su una funzione che un altro mod ha già agganciato, con più mod che installano insieme) e il log |

## Compilare e provare

`build.bat` produce `build\dist\VicePatch.dll`. Chiudi il gioco, copia la DLL nella sua cartella `mods`, avvia il gioco. Il log è `VicePatch.log` accanto alla DLL, e quello dell'esecuzione precedente è `VicePatch.previous.log`.

`test.bat` compila ed esegue le verifiche, che non richiedono il gioco.

## Trappole

- `windows.h` definisce `near` e `small`; non usarli come nomi.
- Definisci `NOMINMAX` e usa `std::min` e `std::max` con GDI+.
- `__try` funziona solo in funzioni piccole senza oggetti C++ da srotolare.
- La disposizione in memoria del gioco viene da una sola versione. Se una tabella non si trova, la funzione lo registra e non fa nulla.
- Altri mod agganciano le stesse funzioni, spesso nello stesso istante. Usa `hook::installOrChain`, che legge i primi byte una volta e scrive solo se sono invariati, e non contare sull'ordine di esecuzione degli hook.
- Le righe aggiunte alla lista di pausa si trovano dalla loro etichetta, mai da una posizione nella lista: anche altri mod aggiungono righe, prima e dopo.
