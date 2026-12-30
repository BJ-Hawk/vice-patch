// The exit screen's answers (src/features/exit-game/quit_screen.cpp): nothing closes the game but "Quit without saving" or a
// confirmed save. The game's screen, the save, the close request and the key press are stand-ins.
#include <windows.h>
#include <string>
#include <vector>

static std::vector<bool> g_keys;   // Escape going down (true) and up
static UINT fakeSendInput(UINT, INPUT* in, int) { g_keys.push_back(!(in->ki.dwFlags & KEYEVENTF_KEYUP)); return 1; }
#define SendInput fakeSendInput
#include "../src/features/exit-game/quit_screen.cpp"
#include "check.h"

static int g_closedGame, g_screenCloses, g_requests, g_pressed = -1;
static bool g_canOpen = true, g_canRequest = true, g_up;
static std::wstring g_shown;   // the title of the last page put up
static vp::exit_game::autosave::Outcome g_outcome = vp::exit_game::autosave::Outcome::None;

namespace vp {
namespace nativealert {
bool install() { return true; }
bool open(const Page& page, const Page&) { if (g_canOpen) { g_shown = page.title; g_up = true; } return g_canOpen; }
void put(const Page& page, const Page&) { g_shown = page.title; g_up = true; }
void close() { g_screenCloses++; g_up = false; }
void pump() {}
bool isOpen() { return g_up; }
int take() { int p = g_pressed; g_pressed = -1; return p; }
}
namespace exit_game::autosave {
bool request() { g_requests++; return g_canRequest; }
Outcome poll() { Outcome o = g_outcome; g_outcome = Outcome::None; return o; }
}
namespace rumble { void play(Pulse) {} }
void closeGame(HWND, ULONGLONG) { g_closedGame++; }
}

int main() {
    using namespace vp;
    using exit_game::autosave::Outcome;
    namespace qs = exit_game::quit_screen;
    openLog(testDir(L"quit_screen").c_str());
    const std::wstring locale = L"en-US";
    Context c{{}, true, reinterpret_cast<HWND>(1), true, Device::Pad, locale, 1000};
    const exit_game::strings::Text& t = exit_game::strings::get(L"en-US");
    auto run = [&](ULONGLONG ms) { for (ULONGLONG end = c.now + ms; c.now < end; c.now += 16) qs::tick(c); };
    auto open = [&] { c.pauseMenuOpen = true; g_keys.clear(); g_screenCloses = g_requests = 0; CHECK(qs::open()); run(100); };
    auto press = [&](int button) { g_pressed = button; g_up = false; qs::tick(c); };

    CHECK(!qs::open());                       // no words yet
    qs::setText(t);
    g_canOpen = false;
    CHECK(!qs::open());                       // the screen cannot be shown: the caller asks its own question
    g_canOpen = true;

    open();
    CHECK(g_shown == t.title && !g_closedGame && g_keys.empty());
    press(1);                                 // Cancel
    run(3000);
    CHECK(!g_closedGame && !g_requests && g_keys.empty());

    open();                                   // the pause menu closed under the question (Start): the question goes too
    c.pauseMenuOpen = false;
    run(100);
    CHECK(g_screenCloses == 1 && !g_closedGame);

    open();
    press(2);                                 // Quit without saving
    CHECK(g_closedGame == 1 && !g_requests);
    g_closedGame = 0;

    // Save and quit: Escape until the menu closes, then the save, and the game closes only once it is confirmed.
    open();
    press(0);
    run(400);
    CHECK(g_keys.size() == 2 && g_keys[0] && !g_keys[1] && !g_requests);
    c.pauseMenuOpen = false;
    run(100);
    CHECK(g_requests == 1 && !g_closedGame);
    run(5000);
    CHECK(!g_closedGame);                     // no answer yet: nothing closes
    g_outcome = Outcome::Observed;
    run(100);
    CHECK(g_closedGame == 1);
    run(3000);
    CHECK(g_closedGame == 1);
    g_closedGame = 0;

    // A save confirmed at once still leaves the saving screen long enough to be read.
    open();
    press(0);
    c.pauseMenuOpen = false;
    run(100);
    g_outcome = Outcome::Observed;
    run(1200);
    CHECK(!g_closedGame);
    run(600);
    CHECK(g_closedGame == 1);
    g_closedGame = 0;

    // A save that is not confirmed keeps the game open and says so; trying again works from there.
    open();
    press(0);
    c.pauseMenuOpen = false;
    run(100);
    g_outcome = Outcome::Failed;
    run(3000);
    CHECK(!g_closedGame && g_shown == t.failedTitle);
    g_requests = 0;
    press(0);
    run(500);
    CHECK(g_requests == 1 && !g_closedGame);
    g_outcome = Outcome::Failed;
    run(100);
    press(2);
    CHECK(g_closedGame == 1);
    g_closedGame = 0;

    // A save that cannot even be asked for.
    g_canRequest = false;
    open();
    press(0);
    c.pauseMenuOpen = false;
    run(100);
    CHECK(!g_closedGame && g_shown == t.failedTitle);
    g_canRequest = true;
    press(1);

    // The menu does not close: the screen is taken down after two presses, and after four the flow gives up, without saving.
    open();
    press(0);
    run(10000);
    CHECK(g_screenCloses == 1 && g_keys.size() == 8 && !g_requests && !g_closedGame && g_shown == t.failedTitle);
    press(1);

    // Out of focus no key is sent to whatever window is in front.
    open();
    c.focused = false;
    press(0);
    run(3000);
    CHECK(g_keys.empty() && g_shown != t.failedTitle);
    run(20000);                               // it does not wait for ever: the screen says so and takes an answer
    CHECK(g_keys.empty() && g_shown == t.failedTitle && !g_closedGame && !g_requests);
    return report("quit_screen_test");
}
