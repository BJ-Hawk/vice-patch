// When the game counts as started (src/shared/gamestart.cpp), which is what begins the startup's two blocks.
#include "../src/shared/gamestart.cpp"
#include "check.h"

int main() {
    const std::wstring locale = L"en-US";
    vp::Context c{{}, false, nullptr, true, vp::Device::KeyboardMouse, locale, 1000};
    using vp::gamestart::started;
    using vp::gamestart::tick;
    using vp::gamestart::titleUp;
    const HWND window = reinterpret_cast<HWND>(1);

    c.state.hudTitle = 1;
    tick(c);
    CHECK(!started() && !titleUp());      // no window yet

    c.window = window;
    c.focused = false;
    tick(c);
    CHECK(!started() && !titleUp());      // the game is not in front
    c.focused = true;
    c.pauseMenuOpen = true;
    tick(c);
    CHECK(!started());                    // the pause menu is not the title screen
    c.pauseMenuOpen = false;
    c.state.hudTitle = 0;
    c.now = 1000 + 59999;
    tick(c);
    CHECK(!started());

    // The window goes away and comes back: the minute starts again.
    c.window = nullptr;
    tick(c);
    c.window = window;
    c.now = 100000;
    tick(c);
    c.now = 100000 + 59999;
    tick(c);
    CHECK(!started());
    c.now = 100000 + 60000;
    tick(c);
    CHECK(started() && !titleUp());       // no title screen was ever seen: started all the same

    c.state.hudTitle = 1;
    tick(c);
    CHECK(started() && titleUp());
    c.state.hudTitle = 0;
    tick(c);
    CHECK(started() && !titleUp());       // once started it stays started
    return report("gamestart_test");
}
