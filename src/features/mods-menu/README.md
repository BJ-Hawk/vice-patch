# mods-menu

**English** · [Português (Brasil)](docs/README.pt-BR.md) · [Português (Portugal)](docs/README.pt-PT.md) · [Español (España)](docs/README.es-ES.md) · [Español (México)](docs/README.es-MX.md) · [Français](docs/README.fr-FR.md) · [Deutsch](docs/README.de-DE.md) · [Italiano](docs/README.it-IT.md) · [Polski](docs/README.pl-PL.md) · [Русский](docs/README.ru-RU.md) · [한국어](docs/README.ko-KR.md) · [简体中文](docs/README.zh-CN.md) · [繁體中文](docs/README.zh-TW.md)

The Mods page, opened from the "Mods" row that `exit-game` draws above "Exit game". Normally it is the game's own Settings screen showing Vice Patch's settings (`shared/nativesettings.cpp`).

- The "Mods" row is a copy of Settings, so the Accept on it is left to the game, which opens Settings. The mod hooks the two functions that fill that screen, and it shows one tab, Vice Patch, with the screen filters under one heading and the update check under another. A script extender's "Mods" row is a copy of Settings too, but the extender keeps the press for a page of its own, so the mod sends that press to the game past the extender's hook (`hook::pastHooks`).
- The rows are made by the game's own row maker, with numbers of the mod's as their values and the words of `strings.cpp`. The game draws them, the note on the selected row and the button prompts, and moves and changes them as its own.
- Nothing done there reaches the game's settings: the notice of a changed value, Restore Default and Restore All are hooked, and the two Restores put back the mod's defaults (10 for each filter, the update check on).
- A change is saved at once to `hexabyss-update.ini`, on the mod's own thread.

## The mod's own page

Used when the game's screen cannot be: when the game's functions are not the expected ones, or when the pause rows are drawn over the game. It is drawn like the game's own Settings page (the layout, colours and controls were measured from it at 1080p): the title at the top left, the mods as slanted tabs under it, the selected mod's settings as rows on the left, a note on the selected row on the right, the place in the list ("2 / 5") at the bottom left and the prompts at the bottom right.

- It is one transparent window over the whole game window that never takes focus (`page.cpp`). While it is open `inputblock::hold` keeps pad and keyboard input from the game. The key that opened it does not count until it is let go.
- Rows: a heading opens a group; a setting is a slider (0 to a top, with the number), a switch (the word and a pill), a choice (the option, "n / count" and arrows) or a radio (a circle with a dot). A disabled row is faint and skipped. A long list scrolls, with a thin bar at its right.
- Keys: up and down (D-pad, stick, arrows, W and S) move and wrap; left and right (D-pad, stick, arrows, A and D) change a value and repeat while held; confirm flips a switch, goes to a choice's next option or chooses a radio; X (or the pad's West button) puts the row back to its default; the shoulder buttons or Q and E change mod; Esc, Backspace or the back button close. The mouse clicks rows, the slider's track, arrows, tabs and prompts.
- The tabs and their rows are built every tick in `mods_menu.cpp` from the mods' own state, so a value changed anywhere shows at once. Vice Patch's tab has the screen filters (`features/filters`), each a slider from 0 (off) to 10 (the game's own), and under them an Updates heading with one switch, "Check at startup". It is `updates=` in the `[Vice Patch]` section of `hexabyss-update.ini`, next to the filters (1 on, 0 off), and is read when the game starts, so a change counts from the next start. The file explains each setting in comments (`src/settings_layout.cpp`), and a value changed here keeps its explanation.
- The words come from `strings.cpp`, in the game's language like the Exit row. The translations are this project's.

Trying the controls: put an empty file called `vicepatch-preview.on` in the mods folder and restart the game. A second tab, "Preview", then shows every kind of row with state of its own that is not saved. The preview shows only on the mod's own page.

Later: other mods can list their own tab. Today only Vice Patch has one.
