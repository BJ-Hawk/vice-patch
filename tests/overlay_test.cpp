// The two rows drawn over the game when its own cannot be used (src/features/exit-game/overlay.cpp): drawn into memory in every
// language, and which one the pointer is over.
#include "../src/features/exit-game/overlay.cpp"
#include "check.h"
#include "draw.h"
#include "features/update/strings.h"

int main() {
    namespace ov = vp::exit_game::overlay;
    CHECK(ov::init());
    for (int lang = 0; lang < vp::update_feature::strings::count(); lang++) {
        const auto& t = strings::get(vp::update_feature::strings::lang(lang).code);
        for (bool selected : {false, true})
            for (bool mods : {false, true}) {
                Gdiplus::Bitmap bmp(480, 64, PixelFormat32bppPARGB);
                {
                    Gdiplus::Graphics g(&bmp);
                    renderRow(g, 480, 64, 1.0, mods ? L"Mods" : t.row, selected, mods);
                }
                CHECK(painted(bmp));
            }
    }
    // The seventh and eighth places of the pause menu, in a window of 1920 x 1080 and in one stretched to 2560.
    HWND game = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 1920, 1080, nullptr, nullptr, nullptr, nullptr);
    CHECK(ov::rowAt(game, {200, 680}) == 0 && ov::rowAt(game, {200, 750}) == 1);
    CHECK(ov::rowAt(game, {200, 600}) == -1 && ov::rowAt(game, {600, 680}) == -1 && ov::rowAt(game, {200, 715}) == -1);
    MoveWindow(game, 0, 0, 2560, 1080, FALSE);
    CHECK(ov::rowAt(game, {600, 680}) == 0 && ov::rowAt(game, {700, 680}) == -1);
    CHECK(ov::rowAt(nullptr, {200, 680}) == -1);
    DestroyWindow(game);
    return report("overlay_test");
}
