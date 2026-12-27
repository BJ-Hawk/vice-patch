// Short vibrations of the pad used last, for what the player does on the mod's own screens (see rumble.cpp).
// Everything here runs on the mod's thread.
#pragma once
#include <windows.h>
#include <cstdint>
#include <vector>

namespace vp::rumble {
enum class Pulse { Move, Confirm, Back, Notice, Done, Failed, Left, Right };   // Left and Right: one side only, for L1 and R1
void play(Pulse p);            // on the pad used last; nothing for the keyboard or mouse. A new pulse replaces the one going on
void tick(ULONGLONG now);      // the loop calls this every turn: it moves a pulse along and ends it
void finish();                 // waits for the pulse to end: before the game is closed, so that no motor is left running

// The output report a Sony pad takes to run its motors (0..255), by product id and link. Empty for a product it does not know.
std::vector<uint8_t> sonyReport(uint16_t product, bool bluetooth, uint8_t strong, uint8_t weak, uint8_t sequence);
}
