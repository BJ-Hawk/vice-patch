// The window's areas.
#pragma once
#include "ui/draw.h"
#include "ui/titlebar.h"

namespace vp::voltz {
constexpr Gdiplus::REAL kMinW = 1040, kMinH = 620, kStartW = 1320, kStartH = 820;   // the window, in units
constexpr Gdiplus::REAL kMenuH = kTitleH, kToolH = 42, kStatusH = 24, kLeftW = 236, kRightW = 300;

void render(Gdiplus::Graphics& g, int width, int height);                                     // the whole window, in pixels
void drawGraph(Gdiplus::Graphics& g, const Gdiplus::RectF& r);                                // the timeline
void drawTitleBar(Gdiplus::Graphics& g, Gdiplus::REAL w);                                     // menus, name, window buttons
void drawToolbar(Gdiplus::Graphics& g, Gdiplus::REAL w);
void drawStatus(Gdiplus::Graphics& g, Gdiplus::REAL w, Gdiplus::REAL h);
void drawMenu(Gdiplus::Graphics& g, Gdiplus::REAL w, Gdiplus::REAL h);                        // the open menu
void drawTip(Gdiplus::Graphics& g, Gdiplus::REAL w, Gdiplus::REAL h, ULONGLONG hovered);      // the name of the button under a resting mouse
void drawOverlay(Gdiplus::Graphics& g, Gdiplus::REAL w, Gdiplus::REAL h);                     // the dialog of g_over
bool shortcut(WPARAM key, bool ctrl, bool shift);                                             // runs the menus' command of those keys
std::wstring copyLabel();                                                                     // "Copy to B" or "Copy to A"

struct Command { Text label; int key; bool ctrl, shift; void (*run)(); bool (*ready)(); bool line; };   // line: a separator follows
constexpr int kMenus = 4;
extern const Text kMenuNames[kMenus];
const std::vector<Command>& menu(int i);
std::wstring keys(const Command& c);                                                          // "Ctrl+Shift+S"
}
