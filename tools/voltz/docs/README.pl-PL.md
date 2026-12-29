# Voltz

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · **Polski** · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Program do kształtowania efektów wibracji z padem w ręku. Gra nie jest potrzebna. Odtwarza je kodem samego moda (`src/shared/effect.cpp` i `rumble.cpp`), więc to, co czuć tutaj, odtwarza też gra.

![Voltz](screenshot.png)

## Uruchomienie

Uruchom `tools\voltz\build.bat`. Buduje `build\Voltz.exe` w tym folderze i otwiera program; z `no-run` tylko buduje. Wymaga tego samego kompilatora co mod. `test.bat` uruchamia jego testy.

## Co potrafi

- Po lewej są efekty moda, takie jak w `rumble.cpp`. Wybierz jeden na początek.
- Oś czasu ma ścieżkę dla każdego silnika. Przeciągaj punkty, żeby zmienić siłę, a uchwyt na linijce, żeby zmienić długość części; Shift porusza obie ścieżki. Podczas odtwarzania przesuwa się wskaźnik. Wszystkie ustawienia są po prawej, we Właściwościach.
- Przycisk z zegarem obok Zatrzymaj sprawia, że Odtwórz czeka od 1 do 60 sekund, ustawianych w polu obok: tyle, ile trwa odłożenie myszy i wzięcie pada. Na osi czasu pojawia się odliczanie, a Zatrzymaj je anuluje. Przycisk na samym padzie zawsze odtwarza od razu.
- Pętla odtwarza efekt raz za razem aż do Zatrzymaj, z przerwą od 0 do 60 sekund między kolejnymi razami. Każde okrążenie odtwarza to, co jest na ekranie, więc zmianę czuć przy następnym. W odróżnieniu od Powtórzeń nie jest zapisywana z efektem.
- A i B przechowują dwie wersje, żeby poczuć jedną po drugiej. Nieużywana jest rysowana linią przerywaną i podpisana nad wykresem. Dopóki A lub B nie zostanie użyte, obie zawierają wybrany efekt.
- Zapisz zachowuje efekt jako plik `.vibe`, jedną linię tekstu, w `Dokumenty\Voltz`.
- Zastosuj w modzie zapisuje efekt w miejsce jednego z efektów moda w `src/shared/rumble.cpp`, po pokazaniu zastępowanej linii. Zbuduj moda, żeby go użyć.
- Kopiuj i Wklej przenoszą linię efektu przez schowek.
- Wzmocnienie i Minimum zmieniają to, jak jeden rodzaj pada (Xbox lub Sony) oddaje wszystkie efekty, dopóki program jest otwarty. Nie zapisują się z efektem.
- Język jest taki jak w Windows i można go zmienić w menu Edycja albo na pasku stanu. Czytniki ekranu nie są obsługiwane.

## Klawisze i pad

Spacja albo X / A odtwarza; Esc albo Kółko / B zatrzymuje. X na klawiaturze albo Kwadrat / X na padzie przełącza A i B. Ctrl+Z cofa, Ctrl+Y ponawia. Ctrl+O otwiera, Ctrl+S zapisuje, Ctrl+Shift+S zapisuje jako, a Ctrl+Enter stosuje w modzie. Ctrl+C i Ctrl+V kopiują i wklejają linię efektu; Insert i Del dodają i usuwają część. Alt lub F10 prowadzi do menu, F1 pokazuje skróty, a Tab i strzałki docierają do każdego elementu. Kółko myszy przewija panel; z Ctrl zmienia liczbę pod myszą.

## Foldery

```
voltz/
├── assets/         ikona, informacje o wersji i manifest
├── build/          to, co zbudowane, poza repozytorium
├── docs/           ta strona w innych językach i obraz powyżej
├── scripts/        szukanie kompilatora, rysowanie ikony
├── src/            program
│   ├── app/        stan i polecenia
│   ├── core/       linie efektów, cofanie i ponawianie
│   ├── i18n/       teksty
│   │   └── lang/   jeden plik na język
│   ├── input/      pady
│   ├── ui/         rysowanie: menu, panele, oś czasu, okna
│   └── main.cpp    okno i jego wejście
├── tests/          testy każdej części programu
├── build.bat       buduje i otwiera
└── test.bat        uruchamia testy
```

Każdy język to plik w `src/i18n/lang`. Nowy to nowy plik w tym miejscu i jego linia w `src/i18n/strings.cpp`.
