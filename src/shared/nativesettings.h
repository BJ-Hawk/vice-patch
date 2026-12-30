// The game's own Settings screen with a page of ours in it: one tab of headings, switches and sliders that edit numbers of ours.
// The game draws all of it, the description of the selected row and the button prompts included. See nativesettings.cpp.
#pragma once

namespace vp::nativesettings {
constexpr int kRows = 8;
struct Row {
    const wchar_t* label;
    const wchar_t* help;
    int value, max;   // max 1: a switch; more: a slider from 0 to max
    int def;          // what Restore Default and Restore All put back
    const wchar_t* heading = nullptr;   // one that starts above this row; the first row has to have one
};
struct Page {
    const wchar_t* tab;
    Row rows[kRows];
    int count;
};
bool install();   // checks the game's functions and hooks them; false (and arm() refuses) when they are not the expected ones
// Game thread, from the Accept on a pause row that is a copy of Settings: the Settings screen the game opens next shows `page`.
bool arm(const Page& page);
// Any thread: true once after the player changed that row, with its number. Ask on every tick: this is also where the screen
// is told to work out again which Restore can be used.
bool take(int row, int& value);
}
