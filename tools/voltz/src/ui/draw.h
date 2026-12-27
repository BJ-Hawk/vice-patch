// The window's own controls. The window is drawn whole on each change; while drawing, every control notes where it is and what it
// does (g_hits), and the mouse and the keys are answered from those notes. Places and sizes are in units of one pixel at 96 DPI:
// the window's scale is the monitor's, never the window's size.
// Include before any other GDI+ user: its headers need min and max, which app/state.h gives.
#pragma once
#include "app/state.h"
#include <gdiplus.h>
#include <functional>

namespace vp::voltz {
// Neutral greys and one accent, the purple. Pink and blue, its neighbours on the colour wheel, only tell the left motor from the right one.
const Gdiplus::Color kFrame(255, 31, 31, 31), kPanel(255, 37, 37, 38), kCanvas(255, 27, 27, 28), kHead(255, 45, 45, 47), kField(255, 53, 53, 56),
    kHover(255, 62, 62, 66), kEdge(255, 17, 17, 17), kBorder(255, 72, 72, 76), kText(255, 228, 228, 230), kMuted(255, 176, 176, 180),
    kDim(255, 106, 106, 110), kAccent(255, 126, 82, 255), kAccentLight(255, 184, 164, 255), kChosen(255, 82, 58, 170), kWhite(255, 255, 255, 255), kLeft(255, 240, 110, 180),
    kRight(255, 80, 180, 245), kWarn(255, 255, 176, 56), kDanger(255, 214, 58, 66);

// The symbols of Segoe MDL2 Assets, the icon font of Windows.
enum class Icon : wchar_t { None = 0, Play = 0xE768, Stop = 0xE71A, Undo = 0xE7A7, Redo = 0xE7A6, Copy = 0xE8C8, Paste = 0xE77F, Add = 0xE710,
                            Remove = 0xE738, Save = 0xE74E, Open = 0xE8E5, Delete = 0xE74D, Pad = 0xE7FC, Timer = 0xE916, Loop = 0xE8EE, Down = 0xE70D, Right = 0xE76C,
                            Check = 0xE73E, Close = 0xE8BB, Globe = 0xE774, Apply = 0xE898, Minimize = 0xE921, Maximize = 0xE922, Restore = 0xE923 };

struct Hit {
    int id;                              // 0: the mouse alone
    Gdiplus::RectF r;
    std::function<void(Gdiplus::PointF)> press;
    std::function<void(Gdiplus::PointF)> drag;
    std::function<void(int)> nudge;      // a field's arrows and the wheel
    Text hint;                           // for the status bar
    std::wstring tip;                    // the name of a button that shows only its symbol
    bool wheel = false;                  // the wheel alone moves it (a box that scrolls), through nudge
};
enum { IdLanguage = 1, IdMenu = 10, IdItem = 20, IdMod = 100, IdFile = 200, IdSave = 300, IdOpen, IdDelete, IdA, IdB, IdCopyAB, IdUndo, IdRedo, IdPlay,
       IdStop, IdWait = 320, IdWaitFor, IdLoop = 324, IdGap, IdPart = 400, IdAdd = 450, IdRemove, IdField = 500, IdCurve = 600, IdShape = 610, IdUrgent = 620, IdCopy = 630, IdPaste, IdApply,
       IdSection = 640, IdLine = 660, IdOver = 700 };

extern std::vector<Hit> g_hits;
extern std::function<void(Gdiplus::PointF)> g_dragging;
extern int g_hover;
extern bool g_keys;                      // the keyboard moved last: the focus is shown
extern Gdiplus::REAL g_scale, g_view;    // g_view: the timeline's span, held while dragging
extern int g_lineScroll, g_beforeScroll, g_afterScroll;   // the first line shown: the effect's, and the two of the question before writing
extern Gdiplus::RectF g_clip;            // what is drawn and answers, when set (Width > 0)
extern std::vector<std::wstring> g_cut;  // the texts the last drawing could not show whole

constexpr Gdiplus::REAL kRound = 8, kRoundBig = 12;   // the corners: of a control, and of what holds controls

enum Style { Plain = 0, Bold = 1, Centre = 2, Right = 4, Wrap = 8, Mono = 16 };
// Normal is flat until the mouse is on it. A rectangle at rest says more: the one to press (Primary, Danger) or the one chosen (Toggled).
enum Look { Normal, Primary, Toggled, Disabled, Danger };

void clip(Gdiplus::Graphics& g, const Gdiplus::RectF& r);
void unclip(Gdiplus::Graphics& g);
void fill(Gdiplus::Graphics& g, const Gdiplus::RectF& r, const Gdiplus::Color& c, Gdiplus::REAL radius = 0);
void outline(Gdiplus::Graphics& g, const Gdiplus::RectF& r, const Gdiplus::Color& c, Gdiplus::REAL radius = 0);
// Text in a box, centred in its height, cut with an ellipsis if it does not fit. Returns the width it took.
Gdiplus::REAL text(Gdiplus::Graphics& g, const std::wstring& s, const Gdiplus::RectF& r, const Gdiplus::Color& color, int style = Plain,
                   Gdiplus::REAL size = 13, const wchar_t* face = nullptr);
Gdiplus::REAL textWidth(Gdiplus::Graphics& g, const std::wstring& s, int style = Plain, Gdiplus::REAL size = 13);
void icon(Gdiplus::Graphics& g, Icon which, const Gdiplus::RectF& r, const Gdiplus::Color& color, Gdiplus::REAL size = 14);
void note(int id, const Gdiplus::RectF& r, std::function<void(Gdiplus::PointF)> press, Text hint = Text::Count,
          std::function<void(Gdiplus::PointF)> drag = nullptr, std::function<void(int)> nudge = nullptr, std::wstring tip = L"");
void ring(Gdiplus::Graphics& g, int id, const Gdiplus::RectF& r);
// A button with a symbol, a label or both. With an empty label, `tip` names it.
void button(Gdiplus::Graphics& g, int id, const Gdiplus::RectF& r, Icon symbol, const std::wstring& label, std::function<void()> click, Look look = Normal,
            Text hint = Text::Count, const std::wstring& tip = L"");
Gdiplus::REAL buttonWidth(Gdiplus::Graphics& g, Icon symbol, const std::wstring& label);
// A number that is also its own track: drag across it. `eased` gives the low end more room, for lengths.
void field(Gdiplus::Graphics& g, int id, const Gdiplus::RectF& r, int value, int low, int high, const wchar_t* unit, const Gdiplus::Color& tint,
           std::function<void(int)> set, bool eased = false, Text hint = Text::Count);
// A line of code in lines of at most `columns` characters: broken before a dot or after a space, or anywhere if neither is there.
std::vector<std::wstring> wrapCode(const std::wstring& s, size_t columns);
// The line of an effect in a box. When it does not fit it scrolls, from `first`, and takes the keyboard's focus as `id`.
void codeBox(Gdiplus::Graphics& g, int id, const Gdiplus::RectF& box, const std::wstring& s, const Gdiplus::Color& color, int& first,
             Gdiplus::REAL size = 13);
}
