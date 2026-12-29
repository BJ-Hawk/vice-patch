// The title row the program draws in place of Windows's own, and what each point of it answers as.
#pragma once
#include <windows.h>

namespace vp::voltz {
constexpr float kTitleH = 34, kCaptionW = 46, kGripH = 4;   // in units; the grip is the strip that resizes from the top

// The HT code of a point. `onControl`: a menu is under it. HTCLIENT is left to the window's own controls.
inline int titleHit(float x, float y, float width, bool maximized, bool onControl) {
    if (!maximized && y < kGripH) return x < kGripH * 2 ? HTTOPLEFT : x >= width - kGripH * 2 ? HTTOPRIGHT : HTTOP;
    if (y >= kTitleH) return HTCLIENT;
    if (x >= width - kCaptionW) return HTCLOSE;
    if (x >= width - kCaptionW * 2) return HTMAXBUTTON;   // Windows 11 shows its snap layouts over this one
    if (x >= width - kCaptionW * 3) return HTMINBUTTON;
    return onControl ? HTCLIENT : HTCAPTION;
}
}
