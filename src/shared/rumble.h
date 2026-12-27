// Vibrations of the pad used last, for what the player does on the mod's own screens (see rumble.cpp). What a vibration is, and how one
// is written, is in effect.h.
#pragma once
#include <windows.h>
#include <cstdint>
#include <vector>
#include "shared/effect.h"

namespace vp::rumble {
enum class Pulse { Move, Confirm, Back, Notice, Done, Failed, Left, Right };   // Left and Right: one side only, for L1 and R1
const Effect& effect(Pulse p);   // what each of them feels like
void play(Pulse p);              // on the pad used last; nothing for the keyboard or mouse
void play(const Effect& e);      // the same, for any effect; it replaces the one going on unless that one has a higher priority
void finish();                   // waits for the pad to rest: before the game is closed, so that no motor is left running
Calibration& calibration(bool xbox);   // Xbox pads, or Sony's

// The output report a Sony pad takes to run its motors (0..255), by product id and link. Empty for a product it does not know.
// `newVibration`: the second vibration mode of a DualSense, which its firmware has from 2.21 on. A DualShock 4 has only one.
// `release`: gives the motors of a DualSense back. While a report holds them, the haptics the game plays as sound stay off.
std::vector<uint8_t> sonyReport(uint16_t product, bool bluetooth, uint8_t strong, uint8_t weak, uint8_t sequence, bool newVibration = false, bool release = false);
}
