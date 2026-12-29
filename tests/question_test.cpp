// The question panel (src/shared/question.cpp): drawn into memory in every language, and how it is answered. The keys are stand-ins and
// no window is shown.
#define NOMINMAX
#include <windows.h>
#include <algorithm>
using std::max;
using std::min;
static int g_key;
static SHORT WINAPI fakeKey(int vk) { return vk == g_key ? static_cast<SHORT>(0x8000) : 0; }
#define GetAsyncKeyState fakeKey
#include "../src/shared/ui.cpp"
#include "../src/shared/question.cpp"
#include "check.h"
#include "draw.h"
#include "features/exit-game/strings.h"
#include "features/update/strings.h"

static int g_button = -1, g_holds;
static std::vector<vp::rumble::Pulse> g_pulses;
namespace vp {
namespace pad { bool down(Button b) { return static_cast<int>(b) == g_button; } int direction() { return 0; } int rightDirection() { return 0; } }
namespace inputblock { void install(bool) {} void hold(bool on) { g_holds += on ? 1 : -1; } }
bool lastPadIsPlayStation() { return false; }
namespace rumble { void play(Pulse p) { g_pulses.push_back(p); } }
}

int main() {
    using namespace vp;
    CHECK(question::init() && question::init() && !question::isOpen());
    for (int lang = 0; lang < update_feature::strings::count(); lang++) {
        const auto& t = exit_game::strings::get(update_feature::strings::lang(lang).code);
        question::open({t.title, t.body, t.yes, t.no});
        for (const WindowSize& size : kSizes) {
            int h = size.h * 323 / 1080;
            for (Device device : {Device::KeyboardMouse, Device::Pad}) {
                Gdiplus::Bitmap bmp(size.w, h, PixelFormat32bppPARGB);
                renderDialog(bmp, size.w, h, size.h / 1080.0, device);
                CHECK(painted(bmp) && inside(g_yes, size.w, h) && inside(g_no, size.w, h) && g_yes.right <= g_no.left + 40);
            }
        }
        question::close();
    }
    CHECK(g_holds == 0);

    CHECK(question::poll(nullptr, Device::Pad) == question::Answer::None);   // closed: no answer
    g_key = VK_RETURN;                                                      // held as it opens
    question::open({L"t", L"b", L"Yes", L"No"});
    CHECK(question::isOpen() && g_holds == 1);
    CHECK(question::poll(nullptr, Device::Pad) == question::Answer::None);
    auto press = [](int key, int button = -1) {
        g_key = 0; g_button = -1;
        question::poll(nullptr, Device::Pad);
        g_key = key; g_button = button;
        return question::poll(nullptr, Device::Pad);
    };
    CHECK(g_pulses.empty());
    CHECK(press(VK_RETURN) == question::Answer::Yes && g_pulses.back() == rumble::Pulse::Confirm);
    CHECK(press(0, 0) == question::Answer::Yes);       // the pad's South
    CHECK(press(VK_ESCAPE) == question::Answer::No && g_pulses.back() == rumble::Pulse::Back);
    CHECK(g_pulses.size() == 3);                        // one for each answer
    CHECK(press(0, 1) == question::Answer::No);        // East
    g_key = 0; g_button = -1;
    Gdiplus::Bitmap bmp(1920, 323, PixelFormat32bppPARGB);
    renderDialog(bmp, 1920, 323, 1.0, Device::KeyboardMouse);
    proc(g_dlg.hwnd, WM_LBUTTONDOWN, 0, middle(g_yes));
    CHECK(question::poll(nullptr, Device::KeyboardMouse) == question::Answer::Yes);
    proc(g_dlg.hwnd, WM_LBUTTONDOWN, 0, middle(g_no));
    CHECK(question::poll(nullptr, Device::KeyboardMouse) == question::Answer::No);
    question::close();
    question::close();
    CHECK(!question::isOpen() && g_holds == 0);
    return report("question_test");
}
