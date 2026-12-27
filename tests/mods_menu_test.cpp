// The Mods page's behaviour (src/features/mods-menu): moving, changing values, confirming, restoring and closing. The page's drawing,
// the pad and the keyboard are stand-ins; the filters and the INI file are the real ones.
#include <windows.h>
static int g_heldKey;
static SHORT WINAPI fakeKey(int vk) { return vk == g_heldKey ? static_cast<SHORT>(0x8000) : 0; }
#define GetAsyncKeyState fakeKey
#include "../src/features/mods-menu/mods_menu.cpp"
#include "check.h"

namespace page = vp::mods_menu::page;
static vp::ui::Keys g_keys;
static page::View g_view;
static page::Click g_click = page::Click::None;
static int g_index, g_value, g_hidden, g_holds;
namespace vp {
namespace mods_menu::page {
bool init() { return true; }
bool visible() { return false; }
void show(HWND, const View& v, Device) { g_view = v; }
void hide() { g_hidden++; }
Click click(int& index, int& value) { Click c = g_click; g_click = Click::None; index = g_index; value = g_value; return c; }
}
namespace ui { Keys readKeys() { return g_keys; } }
namespace pad { bool down(Button) { return false; } int sideways() { return 0; } }
namespace inputblock { void install(bool) {} void hold(bool on) { g_holds += on ? 1 : -1; } }
namespace gamelang { void start() {} const wchar_t* detected() { return nullptr; } }
}

int main() {
    using namespace vp;
    std::wstring dir = testDir(L"mods_menu");
    openLog(dir.c_str());
    const std::wstring locale = L"en-US";
    Context c{{}, true, nullptr, true, Device::KeyboardMouse, locale, 1000};
    auto tick = [&] { mods_menu::feature.tick(c); c.now += 16; };
    auto press = [&](void (*set)(ui::Keys&)) { g_keys = {}; set(g_keys); tick(); g_keys = {}; tick(); };
    auto value = [&](int row) { return g_view.items[row].value; };
    auto saved = [&](const wchar_t* key) { return settings::getInt(L"Vice Patch", key, -1, -1, 100); };

    CHECK(filters::feature.init() && mods_menu::feature.init());   // the filters read their saved values first, as in the DLL
    tick();
    CHECK(!mods_menu::isOpen() && g_view.items.empty());

    g_keys.enter = true;                     // the key that opened the page is still down
    mods_menu::open();
    CHECK(mods_menu::isOpen() && g_holds == 1);
    tick();
    CHECK(g_view.title == L"Mods" && g_view.tabs.size() == 1 && g_view.tabs[0] == L"Vice Patch");
    CHECK(g_view.items.size() == 8);         // a heading, five filters, a heading, the update switch
    CHECK(g_view.selected == 1 && value(1) == 10 && value(7) == 1);
    g_keys = {};
    tick();

    press([](ui::Keys& k) { k.dir = 1; });
    CHECK(g_view.selected == 2);
    press([](ui::Keys& k) { k.dir = -1; });
    press([](ui::Keys& k) { k.dir = -1; });
    CHECK(g_view.selected == 7);             // wraps, skipping the headings
    press([](ui::Keys& k) { k.dir = 1; });
    CHECK(g_view.selected == 1);

    // Left lowers a filter; held, it repeats after a moment and then faster.
    g_heldKey = VK_LEFT;
    tick();
    CHECK(value(1) == 9 && saved(L"vignette") == 90);
    c.now += 300; tick();
    CHECK(value(1) == 9);
    c.now += 100; tick();
    CHECK(value(1) == 8);
    c.now += 90; tick();
    CHECK(value(1) == 7);
    g_heldKey = 0; tick();
    g_heldKey = 'D'; tick();
    CHECK(value(1) == 8 && filters::kept(filters::Vignette) == 80);
    g_heldKey = 0; tick();

    press([](ui::Keys& k) { k.extra = true; });
    CHECK(value(1) == 10 && saved(L"vignette") == 100);   // back to the default

    // The update switch.
    press([](ui::Keys& k) { k.dir = -1; });
    CHECK(g_view.selected == 7);
    press([](ui::Keys& k) { k.south = true; });
    CHECK(value(7) == 0 && saved(L"updates") == 0);
    press([](ui::Keys& k) { k.enter = true; });
    CHECK(value(7) == 1 && saved(L"updates") == 1);

    // The mouse.
    g_click = page::Click::Slider; g_index = 2; g_value = 500; tick();
    CHECK(g_view.selected == 2 && value(2) == 5 && saved(L"colourFilter") == 50);
    g_click = page::Click::Slider; g_index = 2; g_value = 5000; tick();
    CHECK(value(2) == 10);
    g_click = page::Click::Step; g_index = 3; g_value = -1; tick();
    CHECK(value(3) == 9);
    g_click = page::Click::Row; g_index = 5; tick();
    CHECK(g_view.selected == 5);
    g_click = page::Click::Restore; g_index = 0; tick();
    CHECK(value(5) == 10);

    press([](ui::Keys& k) { k.back = true; });
    CHECK(!mods_menu::isOpen() && g_hidden == 1 && g_holds == 0);
    mods_menu::open();
    tick();
    c.pauseMenuOpen = false;                 // the game left its pause menu: so does the page
    tick();
    CHECK(!mods_menu::isOpen() && g_holds == 0);
    return report("mods_menu_test");
}
