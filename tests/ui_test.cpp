// What the mod's screens share (src/shared/ui.cpp and layered.h): which keys and buttons mean what, the prompts of the bottom bar, and
// where the game's 1080p layout falls on a window. Keys and pad are stand-ins.
#define NOMINMAX
#include <windows.h>
#include <algorithm>
using std::max;
using std::min;
static int g_keys[2];
static SHORT WINAPI fakeKey(int vk) { return vk == g_keys[0] || vk == g_keys[1] ? static_cast<SHORT>(0x8000) : 0; }
#define GetAsyncKeyState fakeKey
#include "../src/shared/ui.cpp"
#include "check.h"
#include "shared/layered.h"

static int g_button = -1, g_direction;
namespace vp::pad {
bool down(Button b) { return static_cast<int>(b) == g_button; }
int direction() { return g_direction; }
int rightDirection() { return 0; }
}

int main() {
    using vp::ui::readKeys;
    auto with = [](int a, int b = 0) { g_keys[0] = a; g_keys[1] = b; return readKeys(); };
    auto k = with(0);
    CHECK(!k.south && !k.east && !k.west && !k.enter && !k.back && !k.extra && !k.click && !k.dir && !k.side);
    CHECK(with(VK_RETURN).enter && with(VK_ESCAPE).back && with(VK_BACK).back && with('X').extra && with(VK_LBUTTON).click);
    CHECK(with(VK_UP).dir == -1 && with('W').dir == -1 && with(VK_DOWN).dir == 1 && with('S').dir == 1);
    CHECK(with(VK_LEFT).side == -1 && with(VK_RIGHT).side == 1);
    with(0);
    g_button = 0;  CHECK(readKeys().south);
    g_button = 1;  CHECK(readKeys().east);
    g_button = 2;  CHECK(readKeys().west);
    g_button = 9;  CHECK(readKeys().side == -1);
    g_button = 10; CHECK(readKeys().side == 1);
    g_button = -1;
    g_direction = -1; CHECK(readKeys().dir == -1 && with('S').dir == -1);   // the pad's up wins over a key held down
    g_direction = 1;  CHECK(with(0).dir == 1);
    g_direction = 0;

    // A prompt is drawn to the left of where it is told to end, and answers clicks over itself.
    Gdiplus::GdiplusStartupInput in;
    ULONG_PTR token;
    CHECK(Gdiplus::GdiplusStartup(&token, &in, nullptr) == Gdiplus::Ok);
    {
        Gdiplus::Bitmap bmp(800, 100, PixelFormat32bppPARGB);
        Gdiplus::Graphics g(&bmp);
        for (vp::Device device : {vp::Device::KeyboardMouse, vp::Device::Pad})
            for (bool ps : {false, true})
                for (int kind = 0; kind < 3; kind++) {
                    RECT hit{};
                    double left = vp::ui::prompt(g, 700, 50, 1.0, L"Update now", kind == 0, device, ps, hit, kind == 2);
                    CHECK(left < 640 && left > 200);
                    CHECK(hit.left < left && hit.right > 700 && hit.top < 50 && hit.bottom > 50);
                }
    }
    // No GdiplusShutdown: ui.cpp keeps its fonts for the life of the process, as in the DLL.

    // The 1920-unit layout: the window's width, held at 21:9 and centred beyond it.
    using vp::layered::frameOf;
    auto wide = frameOf(1920, 1080, 1.0);
    CHECK(wide.u(0) == 0 && wide.u(1920) == 1920 && wide.uw(100) == 100);
    auto ultra = frameOf(2560, 1080, 1.0);
    CHECK(ultra.u(0) == 0 && ultra.u(1920) == 2560);
    auto huge = frameOf(3840, 1080, 1.0);
    CHECK(huge.u(0) == 640 && huge.u(1920) == 3200);
    auto narrow = frameOf(1024, 768, 768.0 / 1080);
    CHECK(narrow.u(0) == 0 && narrow.u(1920) * narrow.s > 1023.9 && narrow.u(1920) * narrow.s < 1024.1);

    HWND game = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 100, 50, 1280, 720, nullptr, nullptr, nullptr, nullptr);
    int x, y, w, h;
    double s, sx;
    CHECK(vp::layered::place(game, 960, 540, 480, 270, false, x, y, w, h, s, &sx));
    CHECK(x == 740 && y == 410 && w == 320 && h == 180);
    CHECK(vp::layered::place(game, 0, 540, 0, 0, true, x, y, w, h, s) && x == 100 && w == 1280 && h == 360);
    MoveWindow(game, 0, 0, 300, 150, FALSE);
    CHECK(!vp::layered::place(game, 0, 0, 0, 0, true, x, y, w, h, s));      // too small to be the game
    CHECK(!vp::layered::place(nullptr, 0, 0, 0, 0, true, x, y, w, h, s));
    DestroyWindow(game);
    return report("ui_test");
}
