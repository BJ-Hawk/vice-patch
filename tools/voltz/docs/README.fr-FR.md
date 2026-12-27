# Voltz

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · **Français** · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · [한국어](README.ko-KR.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

Un programme pour façonner des effets de vibration, manette en main. Le jeu n'est pas nécessaire. Il les joue avec le code du mod lui-même (`src/shared/effect.cpp` et `rumble.cpp`) : ce qu'on sent ici est ce que le jeu joue.

![Voltz](screenshot.png)

## Lancement

Lancez `tools\voltz\build.bat`. Il compile `build\Voltz.exe` dans ce dossier et l'ouvre ; avec `no-run`, il compile seulement. Il faut le même compilateur que pour le mod. `test.bat` lance ses vérifications.

## Ce qu'il fait

- Les effets du mod sont listés à gauche, tels qu'ils sont dans `rumble.cpp`. Choisissez-en un comme point de départ.
- La ligne de temps a une piste par moteur. Faites glisser les points pour changer la force, et la poignée sur la règle pour changer la durée d'une partie ; Maj déplace les deux pistes. Une tête de lecture avance pendant le jeu. Tous les réglages sont dans Propriétés, à droite.
- Le bouton à l'horloge, à côté d'Arrêter, fait attendre Jouer de 1 à 60 secondes, réglées dans le champ voisin : le temps de lâcher la souris et de prendre la manette. Un compte à rebours s'affiche sur la chronologie et Arrêter l'annule. Le bouton de la manette joue toujours tout de suite.
- La boucle rejoue l'effet jusqu'à Arrêter, avec une pause de 0 à 60 secondes entre deux lectures. Chaque tour joue ce qui est à l'écran : un changement se sent au tour suivant. Elle n'est pas enregistrée avec l'effet, contrairement aux Répétitions.
- A et B gardent deux versions, pour sentir l'une après l'autre. Celle qui n'est pas active est dessinée en pointillés et nommée au-dessus du graphique. Tant que ni A ni B n'a été demandé, les deux contiennent l'effet choisi.
- Enregistrer conserve un effet dans un fichier `.vibe`, une ligne de texte, dans `Documents\Voltz`.
- Appliquer au mod écrit l'effet à la place d'un de ceux du mod dans `src/shared/rumble.cpp`, après avoir montré la ligne remplacée. Compilez le mod pour l'utiliser.
- Copier et Coller font passer la ligne de l'effet par le presse-papiers.
- Gain et Minimum changent la façon dont un type de manette (Xbox ou Sony) restitue tous les effets, tant que le programme est ouvert. Ils ne sont pas enregistrés avec l'effet.
- La langue suit celle de Windows et se change dans le menu Édition ou dans la barre d'état. Les lecteurs d'écran ne sont pas pris en charge.

## Touches et manette

Espace, ou Croix / A, joue ; Échap, ou Rond / B, arrête. X au clavier, ou Carré / X à la manette, passe de A à B. Ctrl+Z annule et Ctrl+Y rétablit. Ctrl+O ouvre, Ctrl+S enregistre, Ctrl+Maj+S enregistre sous et Ctrl+Entrée applique au mod. Ctrl+C et Ctrl+V copient et collent la ligne de l'effet ; Inser et Suppr ajoutent et retirent une partie. Alt ou F10 mène aux menus, F1 liste les raccourcis, et Tab et les flèches atteignent toutes les commandes. La molette fait défiler un panneau ; avec Ctrl, elle change le nombre sous la souris.

## Dossiers

```
voltz/
├── assets/         icône, informations de version et manifeste
├── build/          ce qui est compilé, hors du dépôt
├── docs/           cette page dans les autres langues et l'image ci-dessus
├── scripts/        trouver le compilateur, dessiner l'icône
├── src/            le programme
│   ├── app/        état et commandes
│   ├── core/       lignes d'effet, annuler et rétablir
│   ├── i18n/       textes
│   │   └── lang/   un fichier par langue
│   ├── input/      manettes
│   ├── ui/         dessin : menus, panneaux, ligne de temps, dialogues
│   └── main.cpp    la fenêtre et ses entrées
├── tests/          tests de chaque partie du programme
├── build.bat       compile et ouvre
└── test.bat        lance les vérifications
```

Chaque langue est un fichier dans `src/i18n/lang`. Une nouvelle langue est un nouveau fichier à cet endroit et sa ligne dans `src/i18n/strings.cpp`.
