# Vibration lab

A window with the mod's vibration code and sliders, to shape effects with the pad in hand. The game is not needed.

Run `tools\vibration-lab\build.bat`. It builds `build\vibration-lab\VibrationLab.exe` and opens it; with `no-run` it only builds. It needs the same compiler as the mod.

- Pick one of the mod's effects, or change it into a new one.
- Space, or Cross / A on the pad, plays it.
- An effect is a list of parts. Each has a strength at its start and at its end for each side, a length, a wait before it and a tremolo.
- Gain and minimum adjust how one kind of pad (Xbox or Sony) renders every effect, for as long as the lab is open.
- The line at the bottom is the effect as written in `src/shared/rumble.cpp`. Copy it there to make the mod use it.
