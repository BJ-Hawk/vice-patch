// The pad in use: finding it, and its face buttons, which play and stop from where the hands are.
#pragma once
#include <windows.h>
#include "shared/devices.h"

namespace vp::voltz {
using Pad = devices::Kind;
extern Pad g_pad;
extern volatile bool g_refused;   // the player's last word on the pad: it did not take a report

void detect();
void pollPads();                  // call often
void rawInput(HRAWINPUT input);   // for WM_INPUT
void padButton(int which);        // a face button just pressed: 0 plays, 1 stops, 2 goes between A and B
// Where the face buttons are in a Sony pad's input report, -1 if it is too short to have them.
int faceByte(const BYTE* report, DWORD length, bool dualSense);
}
