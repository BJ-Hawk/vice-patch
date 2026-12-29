// The game's own full-screen alert, with words of ours. The buttons, their pictures for pad and keyboard, and the "press and
// hold" are the game's.
#pragma once
#include <string>

namespace vp::nativealert {
struct Page {
    std::wstring title, body;
    std::wstring buttons[3];   // confirm, back and the third button (X / Square); an empty one is left out
    unsigned char hold = 0;    // bit i: buttons[i] must be held
};
bool install();   // checks the game's functions and hooks them; false (and nothing shown, ever) when they are not the expected ones
// Game thread only: shows `page` now. When its first button is pressed, `after` takes its place at once, so no frame shows without
// a screen (an empty title: the screen just closes, as with the other buttons).
bool open(const Page& page, const Page& after);
// Any thread: shown, or taken down, the next time one of the game's threads gets here (pump).
void put(const Page& page, const Page& after = {});
void close();
void pump();      // call on the game's threads
bool isOpen();
int take();       // the button pressed, 0 to 2, once; -1 when none
}
