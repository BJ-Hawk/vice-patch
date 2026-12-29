// The frame around the work: the title bar with its menus, the toolbar, the status bar and the tooltips.
#include "ui/panels.h"
#include "input/pads.h"

namespace vp::voltz {
using namespace Gdiplus;
namespace {
bool always() { return true; }
bool hasFile() { return !slot().file.empty(); }
bool hasSource() { return !g_repo.empty(); }
bool canUndo() { return g_history.canUndo(g_doc); }
bool canRedo() { return g_history.canRedo(g_doc); }
bool canAdd() { return current().parts.size() < 12; }
bool canRemove() { return current().parts.size() > 1; }

void askDelete() { g_over = Over::Delete; g_focus = 0; repaint(); }
void ask(Over what) { g_over = what; g_focus = 0; repaint(); }
}  // namespace

const Text kMenuNames[kMenus] = {Text::MenuFile, Text::MenuEdit, Text::MenuPlayback, Text::MenuHelp};

const std::vector<Command>& menu(int i) {
    static const std::vector<Command> menus[kMenus] = {
        {{Text::Open, 'O', true, false, open, always, false},
         {Text::Save, 'S', true, false, [] { save(); }, always, false},
         {Text::SaveAs, 'S', true, true, [] { save(true); }, always, false},
         {Text::Delete, 0, false, false, askDelete, hasFile, true},
         {Text::Apply, VK_RETURN, true, false, askApply, hasSource, true},
         {Text::Exit, VK_F4, false, false, [] { PostMessageW(g_window, WM_CLOSE, 0, 0); }, always, false}},   // Alt+F4, the system's
        {{Text::Undo, 'Z', true, false, undo, canUndo, false},
         {Text::Redo, 'Y', true, false, redo, canRedo, true},
         {Text::CopyLine, 'C', true, false, copyLine, always, false},
         {Text::PasteLine, 'V', true, false, paste, always, true},
         {Text::AddPart, VK_INSERT, false, false, addPart, canAdd, false},
         {Text::RemovePart, VK_DELETE, false, false, removePart, canRemove, true},
         {Text::LanguageItem, 0, false, false, [] { ask(Over::Languages); }, always, false}},
        {{Text::Play, VK_SPACE, false, false, play, always, false},
         {Text::Stop, VK_ESCAPE, false, false, stop, always, true},
         {Text::SwitchAB, 'X', false, false, switchAB, always, false},
         {Text::CopyTo, 0, false, false, copyAB, always, false}},
        {{Text::Shortcuts, VK_F1, false, false, [] { ask(Over::Keys); }, always, false},
         {Text::About, 0, false, false, [] { ask(Over::About); }, always, false}},
    };
    return menus[i];
}

std::wstring keys(const Command& c) {
    if (!c.key) return L"";
    std::wstring name = c.key == VK_SPACE ? L"Space" : c.key == VK_ESCAPE ? L"Esc" : c.key == VK_RETURN ? L"Enter" : c.key == VK_INSERT ? L"Insert"
                        : c.key == VK_DELETE ? L"Del" : c.key == VK_F1 ? L"F1" : c.key == VK_F4 ? L"Alt+F4" : std::wstring(1, static_cast<wchar_t>(c.key));
    return std::wstring(c.ctrl ? L"Ctrl+" : L"") + (c.shift ? L"Shift+" : L"") + name;
}

bool shortcut(WPARAM key, bool ctrl, bool shift) {
    for (int i = 0; i < kMenus; i++)
        for (const Command& c : menu(i))
            if (c.key && c.key != VK_F4 && static_cast<WPARAM>(c.key) == key && c.ctrl == ctrl && c.shift == shift) {
                if (c.ready()) c.run();
                return true;
            }
    return false;
}

std::wstring copyLabel() {
    std::wstring label = tr(Text::CopyTo);
    size_t mark = label.find(L"{0}");
    if (mark != std::wstring::npos) label.replace(mark, 3, g_doc.ab ? L"A" : L"B");
    return label;
}

void drawTitleBar(Graphics& g, REAL w) {
    fill(g, RectF(0, 0, w, kMenuH), kFrame);
    // The icon at the system's small size, so that it is drawn from a frame made for it.
    const int side = static_cast<int>(16 * g_scale + 0.5f);
    static int loaded;
    static HICON mark;
    if (side != loaded) mark = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON, loaded = side, side, LR_SHARED));
    HDC dc = g.GetHDC();
    DrawIconEx(dc, static_cast<int>(11 * g_scale), static_cast<int>((kMenuH - 16) / 2 * g_scale), mark, side, side, 0, nullptr, DI_NORMAL);
    g.ReleaseHDC(dc);
    REAL x = 36;
    for (int i = 0; i < kMenus; i++) {
        std::wstring name = tr(kMenuNames[i]);
        RectF r(x, 5, textWidth(g, name) + 18, kMenuH - 10);
        if (g_menu == i || g_hover == IdMenu + i) fill(g, r, kHover, kRound);
        text(g, name, r, g_active ? kText : kDim, Centre);
        note(IdMenu + i, r, [i](PointF) { g_menu = g_menu == i ? -1 : i; repaint(); });
        ring(g, IdMenu + i, r);
        x += r.Width;
    }

    // The name in the middle of the window, moved aside if the menus reach it.
    std::wstring name = title();
    REAL wide = textWidth(g, name, Plain, 12) + 2, from = max((w - wide) / 2, x + 16), to = w - kCaptionW * 3 - 12;
    if (to > from) text(g, name, RectF(from, 0, min(wide, to - from), kMenuH), g_active ? kMuted : kDim, Plain, 12);

    const int codes[] = {HTMINBUTTON, HTMAXBUTTON, HTCLOSE};
    const Icon symbols[] = {Icon::Minimize, g_window && IsZoomed(g_window) ? Icon::Restore : Icon::Maximize, Icon::Close};
    for (int i = 0; i < 3; i++) {
        RectF r(w - kCaptionW * (3 - i), 0, kCaptionW, kMenuH);
        const bool over = g_caption == codes[i];
        if (over) fill(g, r, i == 2 ? Color(255, 196, 43, 28) : kHover);
        icon(g, symbols[i], r, over ? kWhite : g_active ? kText : kDim, 10);
    }
}

void drawMenu(Graphics& g, REAL w, REAL h) {
    // While a menu is up, only the menu bar and its items answer; a press anywhere else closes it.
    std::vector<Hit> bar;
    for (const Hit& hit : g_hits)
        if (hit.id >= IdMenu && hit.id < IdMenu + kMenus) bar.push_back(hit);
    g_hits.clear();
    note(0, RectF(0, 0, w, h), [](PointF) { g_menu = -1; repaint(); });
    g_hits.insert(g_hits.end(), bar.begin(), bar.end());

    const std::vector<Command>& list = menu(g_menu);
    auto label = [](const Command& c) { return c.label == Text::CopyTo ? copyLabel() : std::wstring(tr(c.label)); };
    REAL names = 0, shortcuts = 0, height = 8;
    for (const Command& c : list) {
        names = max(names, textWidth(g, label(c)));
        shortcuts = max(shortcuts, textWidth(g, keys(c), Plain, 12));
        height += c.line ? 35.0f : 26.0f;
    }
    REAL x = bar.empty() ? 36 : bar[g_menu].r.X;
    RectF panel(x, kMenuH, max(220.0f, names + shortcuts + 76), height);
    fill(g, panel, kHead, kRoundBig);
    outline(g, panel, kBorder, kRoundBig);
    note(0, panel, [](PointF) {});
    REAL y = panel.Y + 4;
    int id = IdItem;
    for (const Command& c : list) {
        RectF row(panel.X + 4, y, panel.Width - 8, 26);
        bool ready = c.ready(), on = ready && (g_hover == id || (g_keys && g_focus == id));
        if (on) fill(g, row, kAccent, kRound);
        text(g, label(c), RectF(row.X + 24, y, names + 4, 26), ready ? (on ? kWhite : kText) : kDim);
        text(g, keys(c), RectF(row.X + 24, y, row.Width - 36, 26), on ? kWhite : ready ? kMuted : kDim, Right, 12);
        if (ready) {
            auto run = c.run;
            note(id, row, [run](PointF) { g_menu = -1; repaint(); run(); });
        }
        id++;
        y += 26;
        if (c.line) {
            fill(g, RectF(panel.X + 10, y + 4, panel.Width - 20, 1), kBorder);
            y += 9;
        }
    }
}

void drawToolbar(Graphics& g, REAL w) {
    REAL y = kMenuH, bh = 28, by = y + 7, x = 10;
    fill(g, RectF(0, y, w, kToolH), kFrame);
    fill(g, RectF(0, y, w, 1), kEdge);
    auto put = [&](int id, Icon symbol, const std::wstring& label, std::function<void()> click, Look look, const std::wstring& tip) {
        RectF r(x, by, buttonWidth(g, symbol, label), bh);
        button(g, id, r, symbol, label, std::move(click), look, Text::Count, tip);
        x += r.Width + 4;
    };
    auto gap = [&] {
        fill(g, RectF(x + 5, by + 4, 1, bh - 8), kBorder);
        x += 15;
    };
    const bool busy = inPlay(GetTickCount64());
    if (g_focus == (busy ? IdPlay : IdStop)) g_focus = busy ? IdStop : IdPlay;   // the keyboard stays on the one that answers
    put(IdPlay, Icon::Play, tr(Text::Play), play, busy ? Disabled : Primary, L"");
    put(IdStop, Icon::Stop, tr(Text::Stop), stop, busy ? Primary : Disabled, L"");
    x += 4;
    // The wait before Play and the loop: a button that turns it on, with its seconds beside it.
    auto timed = [&](int id, Icon symbol, Text name, Text hint, bool on, int* seconds, int low, int high, std::function<void()> flip) {
        button(g, id, RectF(x, by, 30, bh), symbol, L"", std::move(flip), on ? Toggled : Normal, hint, tr(name));
        const RectF box(x + 33, by, 58, bh);
        if (on) field(g, id + 1, box, *seconds, low, high, L" s", kAccent, [seconds](int v) { *seconds = v; saveSettings(); repaint(); }, true, hint);
        else button(g, id + 1, box, Icon::None, std::to_wstring(*seconds) + L" s", [] {}, Disabled);
        x = box.GetRight() + 8;
    };
    timed(IdWait, Icon::Timer, Text::Delay, Text::HintDelay, g_waits, &g_wait, 1, kMostWait,
          [] { g_waits = !g_waits; if (!g_waits) g_countUntil = 0; saveSettings(); repaint(); });
    timed(IdLoop, Icon::Loop, Text::Loop, Text::HintLoop, g_loop, &g_loopGap, 0, kMostGap,
          [] { g_loop = !g_loop; if (!g_loop) g_looping = false; saveSettings(); repaint(); });
    x -= 8;
    gap();
    // A and B, side by side as one control.
    for (int i = 0; i < 2; i++) {
        RectF r(x, by, 34, bh);
        button(g, IdA + i, r, Icon::None, i ? L"B" : L"A", [i] { if (i != g_doc.ab) switchAB(); }, g_doc.ab == i ? Toggled : Normal);
        x += 37;
    }
    x += 5;
    put(IdCopyAB, Icon::Copy, copyLabel(), copyAB, Normal, L"");
    gap();
    put(IdUndo, Icon::Undo, L"", undo, g_history.canUndo(g_doc) ? Normal : Disabled, std::wstring(tr(Text::Undo)) + L"  Ctrl+Z");
    put(IdRedo, Icon::Redo, L"", redo, g_history.canRedo(g_doc) ? Normal : Disabled, std::wstring(tr(Text::Redo)) + L"  Ctrl+Y");

    REAL apply = buttonWidth(g, Icon::Apply, tr(Text::Apply));
    button(g, IdApply, RectF(w - apply - 10, by, apply, bh), Icon::Apply, tr(Text::Apply), askApply, g_repo.empty() ? Disabled : Normal, Text::HintApply);
}

void drawStatus(Graphics& g, REAL w, REAL h) {
    REAL y = h - kStatusH;
    fill(g, RectF(0, y, w, kStatusH), kFrame);
    fill(g, RectF(0, y, w, 1), kEdge);

    std::wstring language = kLanguages[g_lang].name;
    REAL lw = textWidth(g, language, Plain, 12) + 36;
    RectF lang(w - lw - 4, y + 2, lw, kStatusH - 4);
    if (g_hover == IdLanguage) fill(g, lang, kHover, kRound);
    icon(g, Icon::Globe, RectF(lang.X + 4, lang.Y, 18, lang.Height), kMuted, 12);
    text(g, language, RectF(lang.X + 26, lang.Y, lang.Width - 28, lang.Height), kText, Plain, 12);
    note(IdLanguage, lang, [](PointF) { g_over = Over::Languages; g_focus = 0; repaint(); });
    ring(g, IdLanguage, lang);

    bool ready = g_pad != Pad::None && !g_refused;
    std::wstring pad = g_pad == Pad::Xbox ? L"Xbox \u00B7 XInput" : g_pad == Pad::PlayStation ? L"PlayStation \u00B7 HID" : tr(Text::NoPad);
    if (g_refused && g_pad != Pad::None) pad = tr(Text::PadRefused);
    REAL pw = textWidth(g, pad, Plain, 12) + 30, px = lang.X - pw - 8;
    icon(g, Icon::Pad, RectF(px, y, 18, kStatusH), ready ? kAccentLight : kWarn, 13);
    text(g, pad, RectF(px + 24, y, pw - 24, kStatusH), ready ? kText : kWarn, Plain, 12);

    Text show = Text::HintKeys;
    Color color = kMuted;
    for (const Hit& hit : g_hits)
        if (hit.id && hit.id == (g_keys ? g_focus : g_hover) && hit.hint != Text::Count) show = hit.hint;
    if (g_message != Text::Count) { show = g_message; color = g_warn ? kWarn : kAccentLight; }
    text(g, tr(show), RectF(10, y, px - 26, kStatusH), color, Plain, 12);
}

void drawTip(Graphics& g, REAL w, REAL h, ULONGLONG hovered) {
    int id = g_keys ? g_focus : g_hover;   // at once for the keyboard, after a rest for the mouse
    if (!g_keys && GetTickCount64() - hovered < 500) return;
    for (const Hit& hit : g_hits) {
        if (hit.id != id || hit.tip.empty()) continue;
        REAL tw = textWidth(g, hit.tip, Plain, 12) + 16, x = max(4.0f, min(hit.r.X, w - tw - 4));
        REAL y = hit.r.GetBottom() + 6 + 24 > h ? hit.r.Y - 30 : hit.r.GetBottom() + 6;
        RectF box(x, y, tw, 24);
        fill(g, box, kHead, kRound);
        outline(g, box, kBorder, kRound);
        text(g, hit.tip, box, kText, Centre, 12);
        return;
    }
}
}  // namespace vp::voltz
