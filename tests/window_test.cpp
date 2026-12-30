// Which window is the game's (src/shared/window.cpp): the largest visible one of this process that is not the mod's own thread's and does not let clicks through.
#include <atomic>
#include <cstdio>
#include "check.h"
#include "shared/window.h"

static std::atomic<HWND> g_small, g_big, g_hidden, g_overlay;
static std::atomic<bool> g_ready;

static HWND make(int w, int h, bool shown) {   // far off the screen, so nothing flashes
    return CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"", WS_POPUP | (shown ? WS_VISIBLE : 0), -30000, -30000, w, h, nullptr, nullptr, nullptr, nullptr);
}
static DWORD WINAPI gameThread(LPVOID) {
    g_small = make(100, 100, true);
    g_big = make(800, 600, true);
    g_hidden = make(1600, 900, false);
    // A script extender's overlay: over the game, as large as it or larger, and letting clicks through.
    g_overlay = CreateWindowExW(WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"STATIC", L"",
                                WS_POPUP | WS_VISIBLE, -30000, -30000, 900, 700, g_big, nullptr, nullptr, nullptr);
    g_ready = true;
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) DispatchMessageW(&m);
    return 0;
}

int main() {
    CHECK(vp::gameWindow() == nullptr);
    HWND own = make(2000, 1200, true);
    CHECK(vp::gameWindow() == nullptr);   // the mod's own windows are never the game
    DWORD id;
    HANDLE t = CreateThread(nullptr, 0, gameThread, nullptr, 0, &id);
    while (!g_ready) Sleep(5);
    CHECK(vp::gameWindow() == g_big.load());
    PostThreadMessageW(id, WM_QUIT, 0, 0);
    WaitForSingleObject(t, 5000);
    CloseHandle(t);
    DestroyWindow(own);
    return report("window_test");
}
