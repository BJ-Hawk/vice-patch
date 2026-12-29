// What the "Exit game" row opens: the game's own screen with "Save and quit", "Cancel" and "Quit without saving" (held), and what
// each of them does (quit_screen.cpp).
#pragma once
#include "shared/feature.h"
#include "strings.h"

namespace vp::exit_game::quit_screen {
void install();
void setText(const strings::Text& text);   // the words in the game's language; kept by address, so a row of the string table
bool open();     // game thread; false when the screen cannot be shown, and the caller asks its own question
bool isOpen();
void tick(const Context& c);
}
