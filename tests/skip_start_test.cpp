// Passing the title screen (src/features/skip-start). The pad, the game's input and the launcher's byte are stand-ins, and SendInput too,
// so no key is ever sent to the machine running the test.
#include <windows.h>
static int g_sent;
static UINT WINAPI fakeSend(UINT n, INPUT*, int) { g_sent++; return n; }
#define SendInput fakeSend
#include "../src/features/skip-start/skip_start.cpp"
#include "check.h"
#include <vector>

static bool g_up, g_pad, g_hidden, g_canPress = true;
static std::vector<unsigned> g_pressed;
namespace vp {
namespace gamestart { bool titleUp() { return g_up; } }
namespace pad { bool connected() { return g_pad; } }
namespace inputblock { void install(bool) {} void press(unsigned b) { g_pressed.push_back(b); } bool canPress() { return g_canPress; } }
namespace lastinput { void watch() {} void note(Kind) {} }
void hidePointer(bool on) { g_hidden = on; }
bool lastPadIsPlayStation() { return false; }
}

int main() {
    const std::wstring locale = L"en-US";
    vp::Context c{{}, false, nullptr, true, vp::Device::KeyboardMouse, locale, 10000};
    auto tick = [&](ULONGLONG now) { c.now = now; vp::skip_start::feature.tick(c); };

    tick(10000);
    CHECK(!g_hidden && !g_sent && g_pressed.empty());   // no title screen: nothing happens

    g_up = true;
    tick(11000);
    CHECK(g_hidden && g_sent == 2);                     // Shift, down and up
    tick(11499);
    CHECK(g_sent == 2);                                 // not before the game had time to take it
    tick(11500);
    CHECK(g_sent == 4);

    g_pad = true;
    tick(12000);
    CHECK(g_sent == 4 && g_pressed == std::vector<unsigned>{0x4});   // with a pad, its A
    tick(12149);
    CHECK(g_pressed.size() == 1);
    tick(12150);
    CHECK(g_pressed.back() == 0);                       // let go

    g_canPress = false;                                 // a pad, but no way to add its A to what the game reads: Shift
    tick(12650);
    CHECK(g_sent == 6 && g_pressed.size() == 2);
    g_canPress = true;

    for (int i = 2; i <= 300; i++) tick(12150 + i * 500);
    size_t presses = 0;
    for (unsigned b : g_pressed) presses += b != 0;
    CHECK(presses + g_sent / 2 == 120);                 // it gives up in the end

    g_up = false;
    tick(1000000);
    CHECK(!g_hidden);
    return report("skip_start_test");
}
