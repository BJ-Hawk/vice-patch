# mods-menu

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · **Polski** · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Strona Mods, otwierana z wiersza „Mods”, który `exit-game` rysuje nad „Wyjdź z gry”. Zwykle jest to ekran Ustawień samej gry pokazujący ustawienia Vice Patch (`shared/nativesettings.cpp`).

- Wiersz „Mods” jest kopią Ustawień, więc zatwierdzenie na nim zostaje dla gry, która otwiera Ustawienia. Mod zakłada hooki na dwie funkcje wypełniające ten ekran, a ten pokazuje jedną kartę, Vice Patch, z filtrami ekranu pod jednym nagłówkiem i sprawdzaniem aktualizacji pod drugim. Wiersz „Mods” rozszerzenia skryptów też jest kopią Ustawień, ale rozszerzenie zatrzymuje naciśnięcie dla własnej strony, więc mod wysyła je do gry z pominięciem hooka rozszerzenia (`hook::pastHooks`).
- Wiersze tworzy kreator wierszy samej gry, z liczbami moda jako wartościami i tekstami z `strings.cpp`. Gra rysuje wiersze, uwagę o zaznaczonym wierszu i podpowiedzi przycisków, a porusza się po nich i zmienia je jak własne.
- Nic z tego nie trafia do ustawień gry: powiadomienie o zmienionej wartości i oba przyciski przywracania mają hooki, a oba przywracają domyślne wartości moda (10 dla każdego filtra, sprawdzanie aktualizacji włączone).
- Zmiana jest od razu zapisywana w `hexabyss-update.ini`, na własnym wątku moda.

## Własna strona moda

Używana, gdy ekranu gry nie da się użyć: gdy funkcje gry nie są tymi oczekiwanymi albo gdy wiersze pauzy są rysowane na wierzchu gry. Jest narysowana jak strona Ustawień samej gry (układ, kolory i kontrolki zmierzono na niej w 1080p): tytuł u góry po lewej, pod nim mody jako pochylone karty, ustawienia wybranego moda jako wiersze po lewej, uwaga o zaznaczonym wierszu po prawej, pozycja na liście („2 / 5”) u dołu po lewej i podpowiedzi u dołu po prawej.

- To jedno przezroczyste okno nad całym oknem gry, które nigdy nie przejmuje fokusu (`page.cpp`). Gdy jest otwarte, `inputblock::hold` nie dopuszcza do gry sygnałów z pada i klawiatury. Klawisz, który je otworzył, nie liczy się, dopóki nie zostanie puszczony.
- Wiersze: nagłówek otwiera grupę; ustawienie to suwak (od 0 do maksimum, z liczbą), przełącznik (słowo i pigułka), wybór (opcja, „n / liczba” i strzałki) albo przycisk opcji (kółko z kropką). Wyłączony wiersz jest blady i pomijany. Długa lista przewija się, z cienkim paskiem po prawej.
- Klawisze: góra i dół (krzyżak, gałka, strzałki, W i S) przesuwają i zawijają; lewo i prawo (krzyżak, gałka, strzałki, A i D) zmieniają wartość i powtarzają przy przytrzymaniu; zatwierdzenie przełącza przełącznik, przechodzi do następnej opcji wyboru albo zaznacza przycisk opcji; X (lub zachodni przycisk pada) przywraca wierszowi wartość domyślną; bumpery albo Q i E zmieniają moda; Esc, Backspace lub przycisk wstecz zamykają. Myszą można klikać wiersze, tor suwaka, strzałki, karty i podpowiedzi.
- Karty i ich wiersze są budowane w każdym ticku w `mods_menu.cpp` ze stanu samych modów, więc wartość zmieniona gdziekolwiek widać od razu. Karta Vice Patch ma filtry ekranu (`features/filters`), każdy to suwak od 0 (wyłączony) do 10 (filtr gry), a pod nimi nagłówek Aktualizacje z jednym przełącznikiem, „Sprawdzaj przy starcie”. To `updates=` w sekcji `[Vice Patch]` pliku `hexabyss-update.ini`, obok filtrów (1 włączone, 0 wyłączone), czytane przy starcie gry, więc zmiana liczy się od następnego uruchomienia. Plik objaśnia każde ustawienie w komentarzach (`src/settings_layout.cpp`), a wartość zmieniona tutaj zachowuje swoje objaśnienie.
- Słowa pochodzą z `strings.cpp`, w języku gry, tak jak wiersz wyjścia. Tłumaczenia są tego projektu.

Aby wypróbować kontrolki: włóż do folderu mods pusty plik o nazwie `vicepatch-preview.on` i uruchom grę ponownie. Druga karta, „Preview”, pokazuje wtedy każdy rodzaj wiersza z własnym stanem, który nie jest zapisywany. Podgląd widać tylko na własnej stronie moda.

Później: inne mody będą mogły dodać własne karty. Dziś ma ją tylko Vice Patch.
