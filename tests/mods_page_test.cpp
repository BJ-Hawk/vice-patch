// The Mods page drawn into memory (src/features/mods-menu/page.cpp), with every kind of row, at the sizes players use: it draws, and a
// click on the prompts, rows and sliders says which one it was. No window is shown.
#include "../src/features/mods-menu/page.cpp"
#include "check.h"
#include "draw.h"

int main() {
    namespace pg = vp::mods_menu::page;
    CHECK(pg::init() && !pg::visible());
    pg::View v;
    v.title = L"Mods";
    v.tabs = {L"Vice Patch", L"Preview"};
    auto item = [&](pg::Kind kind, int value, int max, bool enabled = true) { v.items.push_back({kind, L"Настройка 設定 설정", L"Option", value, max, enabled}); };
    item(pg::Kind::Heading, 0, 10);
    item(pg::Kind::Slider, 4, 10);
    item(pg::Kind::Toggle, 1, 1);
    item(pg::Kind::Choice, 2, 4);
    item(pg::Kind::Radio, 1, 1);
    item(pg::Kind::Slider, 3, 10, false);
    for (int i = 0; i < 12; i++) item(pg::Kind::Slider, i % 11, 10);
    v.detailTitle = L"Slider";
    v.detailText = L"A note about the selected row.\n\nWith a second paragraph.";
    v.restore = L"Restore default";
    v.back = L"Back";

    for (const WindowSize& size : kSizes) {
        double s = size.h / 1080.0;
        for (int selected : {1, 3, 17}) {   // the last one makes the list scroll
            v.selected = selected;
            for (vp::Device device : {vp::Device::KeyboardMouse, vp::Device::Pad}) {
                Gdiplus::Bitmap bmp(size.w, size.h, PixelFormat32bppPARGB);
                renderPage(bmp, size.w, size.h, s, v, device);
                CHECK(painted(bmp));
                CHECK(inside(g_back, size.w, size.h) && inside(g_restore, size.w, size.h));
                CHECK(!g_rows.empty() && g_rows.size() == g_rowIndex.size() && g_tabs.size() == 2);
            }
            int index, value;
            auto clicked = [&](LPARAM at) { proc(g_win.hwnd, WM_LBUTTONDOWN, 0, at); return pg::click(index, value); };
            CHECK(clicked(middle(g_back)) == pg::Click::Back);
            CHECK(clicked(middle(g_restore)) == pg::Click::Restore);
            CHECK(clicked(middle(g_tabs[1])) == pg::Click::Tab && index == 1);
            for (size_t i = 0; i < g_rows.size(); i++) {
                int row = g_rowIndex[i];
                CHECK(v.items[row].kind != pg::Kind::Heading);
                // Only what of the list is in view answers: a row scrolled out of it is not there to be clicked.
                CHECK(g_rows[i].top >= static_cast<LONG>(kClipTop * s) && g_rows[i].bottom <= static_cast<LONG>(kListBottom * s) && g_rows[i].bottom > g_rows[i].top);
                auto shown = [&](const RECT& r) {   // a control that is all there, not under the list's edge
                    POINT p{(r.left + r.right) / 2, (r.top + r.bottom) / 2};
                    return !IsRectEmpty(&r) && PtInRect(&g_rows[i], p);
                };
                pg::Click c = clicked(MAKELPARAM(g_rows[i].left + 4, (g_rows[i].top + g_rows[i].bottom) / 2));   // on the row's name
                if (v.items[row].kind == pg::Kind::Radio) CHECK(c == pg::Click::Step && index == row && value == 0);   // all of it chooses
                else CHECK(c == pg::Click::Row && index == row);
                if (shown(g_tracks[i])) CHECK(clicked(middle(g_tracks[i])) == pg::Click::Slider && index == row && value > 450 && value < 550);
                if (shown(g_nexts[i])) CHECK(clicked(middle(g_nexts[i])) == pg::Click::Step && value == 1);
                if (shown(g_prevs[i])) CHECK(clicked(middle(g_prevs[i])) == pg::Click::Step && value == -1);
            }
            CHECK(pg::click(index, value) == pg::Click::None);
        }
    }
    return report("mods_page_test");
}
