// For the tests that draw a screen into memory: the window sizes players have, and whether something was drawn and can be clicked.
// Include after the screen's source.
#pragma once

struct WindowSize { int w, h; };
static const WindowSize kSizes[] = {{1280, 720}, {1920, 1080}, {2560, 1080}, {3440, 1440}, {1024, 768}, {3840, 2160}};

static bool painted(Gdiplus::Bitmap& bmp) {
    int opaque = 0;
    for (UINT y = 0; y < bmp.GetHeight(); y += 16)
        for (UINT x = 0; x < bmp.GetWidth(); x += 16) {
            Gdiplus::Color c;
            bmp.GetPixel(static_cast<int>(x), static_cast<int>(y), &c);
            opaque += c.GetA() > 0;
        }
    return opaque > 0;
}
static bool inside(const RECT& r, int w, int h) { return !IsRectEmpty(&r) && r.left >= 0 && r.top >= 0 && r.right <= w && r.bottom <= h; }
static LPARAM middle(const RECT& r) { return MAKELPARAM((r.left + r.right) / 2, (r.top + r.bottom) / 2); }
