// The title row the program draws: what each of its points answers as to Windows.
#include "check.h"
#include "ui/titlebar.h"

using namespace vp::voltz;

int main() {
    CHECK(titleHit(500, 20, 1000, false, false) == HTCAPTION);   // drags the window
    CHECK(titleHit(60, 20, 1000, false, true) == HTCLIENT);      // a menu answers
    CHECK(titleHit(500, 100, 1000, false, false) == HTCLIENT);
    CHECK(titleHit(999, 0, 1000, true, false) == HTCLOSE);       // maximized: the corner closes

    for (float width : {1040.0f, 1320.0f, 2560.0f})
        for (int zoomed = 0; zoomed < 2; zoomed++)
            for (float y = 0; y < kTitleH + 4; y += 0.5f)
                for (float x = 0; x < width; x += 0.5f) {
                    const int hit = titleHit(x, y, width, zoomed != 0, false);
                    int want;
                    if (!zoomed && y < kGripH) want = x < kGripH * 2 ? HTTOPLEFT : x >= width - kGripH * 2 ? HTTOPRIGHT : HTTOP;
                    else if (y >= kTitleH) want = HTCLIENT;
                    else if (x >= width - kCaptionW) want = HTCLOSE;
                    else if (x >= width - 2 * kCaptionW) want = HTMAXBUTTON;
                    else if (x >= width - 3 * kCaptionW) want = HTMINBUTTON;
                    else want = HTCAPTION;
                    if (hit != want) {
                        std::printf("(%g, %g) of %g: %d, not %d\n", x, y, width, hit, want);
                        return 1;
                    }
                }
    return done("titlebar_test");
}
