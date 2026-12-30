// The Mods page, opened from the pause menu's Mods row (see README.md in this folder).
#pragma once
#include "shared/feature.h"

namespace vp::mods_menu {
void open();       // the page comes up; the game's input is hidden until it is closed
bool isOpen();
// Game thread, from the Accept on the Mods row: true when the Settings screen the game opens next shows the mod's settings, and the
// Accept is to be left to the game.
bool openNative();
extern const Feature feature;
}
