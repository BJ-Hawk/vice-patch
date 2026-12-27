// The update page drawn into memory (src/features/update/screen.cpp), at the sizes players use and in every language: it draws, its
// prompts, tabs and rows are on the screen, and a click on each says which one it was. No window is shown.
#include "../src/features/update/screen.cpp"
#include "check.h"
#include "draw.h"
#include "features/update/strings.h"

int main() {
    namespace sc = vp::update_feature::screen;
    namespace st = vp::update_feature::strings;
    CHECK(sc::init() && !sc::visible());
    for (int lang = 0; lang < st::count(); lang++) {
        const st::Text& t = st::get(st::lang(lang).code);
        sc::View v;
        v.prefix = L"Mods /";
        v.title = t.title;
        for (int i = 0; i < st::count(); i++) v.languages.push_back(st::lang(i).name);
        v.languageSelected = lang;
        v.rows = {{L"Vice Patch", L"", sc::Tone::Plain}, {L"Another Mod", L"", sc::Tone::Working, 0.5},
                  {L"Third", L"", sc::Tone::Done}, {L"Fourth", L"", sc::Tone::Failed}, {L"Fifth", L"", sc::Tone::Waiting}};
        v.detailTitle = L"Vice Patch";
        v.facts = {{t.installed, L"1.0.0"}, {t.newVersion, L"1.1.0"}};
        for (int i = 0; i < 40; i++) v.notes.push_back({i % 5, L"A line of the release notes that is long enough to wrap onto a second line in the card."});
        v.sections[0] = t.sectionNew; v.sections[1] = t.sectionBetter; v.sections[2] = t.sectionFix; v.sections[3] = t.sectionThanks;
        v.message = t.doneBody;
        v.yes = t.update;
        v.no = t.later;
        v.extra = t.star;
        for (const WindowSize& size : kSizes) {
            if (lang != 0 && size.w != 1280 && size.w != 1920) continue;   // the extreme sizes once
            double s = size.h / 1080.0;
            for (vp::Device device : {vp::Device::KeyboardMouse, vp::Device::Pad}) {
                Gdiplus::Bitmap bmp(size.w, size.h, PixelFormat32bppPARGB);
                renderScreen(bmp, size.w, size.h, s, v, device);
                CHECK(painted(bmp));
                CHECK(inside(g_yes, size.w, size.h) && inside(g_no, size.w, size.h) && inside(g_extra, size.w, size.h));
                CHECK(!g_rows.empty() && sc::notesMax() > 0);
            }
            auto clicked = [&](const RECT& r) { proc(g_win.hwnd, WM_LBUTTONDOWN, 0, middle(r)); return sc::click(); };
            CHECK(clicked(g_yes) == 1 && clicked(g_no) == 2 && clicked(g_extra) == 5);
            for (size_t i = 0; i < g_rows.size(); i++) CHECK(clicked(g_rows[i]) == 10 + static_cast<int>(i));
            for (size_t i = 0; i < g_tabs.size(); i++) if (!IsRectEmpty(&g_tabs[i])) CHECK(clicked(g_tabs[i]) == 100 + static_cast<int>(i));
            CHECK(sc::click() == 0);
        }
    }
    // Nothing to answer: nothing to click.
    sc::View empty;
    Gdiplus::Bitmap bmp(1920, 1080, PixelFormat32bppPARGB);
    renderScreen(bmp, 1920, 1080, 1.0, empty, vp::Device::KeyboardMouse);
    CHECK(IsRectEmpty(&g_yes) && IsRectEmpty(&g_no) && IsRectEmpty(&g_extra) && sc::notesMax() == 0);

    proc(g_win.hwnd, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA * 2), 0);
    CHECK(sc::wheel() == 2 && sc::wheel() == 0);
    return report("update_screen_test");
}
