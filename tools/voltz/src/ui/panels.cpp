// The panels of the window: the library of effects, the parts and the line of the effect, and its properties.
#include "ui/panels.h"
#include "input/pads.h"

namespace vp::voltz {
using namespace Gdiplus;
namespace {
constexpr REAL kHeadH = 28;

void header(Graphics& g, const RectF& r, Text name) {
    fill(g, r, kHead);
    text(g, tr(name), RectF(r.X + 10, r.Y, r.Width - 80, r.Height), kText, Bold, 12);
}

void listRow(Graphics& g, int id, const RectF& row, const std::wstring& name, const std::wstring& side, bool on, bool changed,
             std::function<void()> choose) {
    const RectF pill(row.X + 6, row.Y + 1, row.Width - 12, row.Height - 2);
    if (on) fill(g, pill, kChosen, kRound);
    else if (g_hover == id) fill(g, pill, kHead, kRound);
    REAL tail = side.empty() ? 8.0f : 56.0f;   // room for a length of five digits
    REAL used = text(g, name, RectF(row.X + 20, row.Y, row.Width - 24 - tail, row.Height), on ? kWhite : kText);
    if (changed) {
        SolidBrush b(on ? kWhite : kAccentLight);
        g.FillEllipse(&b, row.X + 27 + used, row.Y + 9, 6.0f, 6.0f);
    }
    if (!side.empty()) text(g, side, RectF(row.GetRight() - 60, row.Y, 52, row.Height), on ? kWhite : kMuted, Right, 12);
    note(id, row, [choose](PointF) { choose(); });
    ring(g, id, row);
}

void drawLibrary(Graphics& g, const RectF& r) {
    fill(g, r, kPanel);
    header(g, RectF(r.X, r.Y, r.Width, kHeadH), Text::ModEffects);
    REAL y = r.Y + kHeadH + 2;
    for (int i = 0; i < kMods; i++, y += 24) {
        bool on = slot().file.empty() && slot().origin == i;
        listRow(g, IdMod + i, RectF(r.X, y, r.Width, 24), modName(i), std::to_wstring(rumble::length(on ? current() : g_table[i])) + L" ms", on,
                on && modified(slot()), [i] { selectMod(i); });
    }
    y += 6;
    fill(g, RectF(r.X, y, r.Width, 1), kEdge);
    y += 1;
    header(g, RectF(r.X, y, r.Width, kHeadH), Text::MyEffects);
    button(g, IdOpen, RectF(r.GetRight() - 76, y + 3, 22, 22), Icon::Open, L"", open, Normal, Text::Count, std::wstring(tr(Text::Open)) + L"  Ctrl+O");
    button(g, IdSave, RectF(r.GetRight() - 52, y + 3, 22, 22), Icon::Save, L"", [] { save(); }, Normal, Text::Count, std::wstring(tr(Text::Save)) + L"  Ctrl+S");
    button(g, IdDelete, RectF(r.GetRight() - 28, y + 3, 22, 22), Icon::Delete, L"", [] { g_over = Over::Delete; g_focus = 0; repaint(); },
           slot().file.empty() ? Disabled : Normal, Text::Count, tr(Text::Delete));
    y += kHeadH + 2;
    int room = max(1, static_cast<int>((r.GetBottom() - y) / 24)), count = static_cast<int>(g_files.size());
    g_fileScroll = max(0, min(g_fileScroll, count - room));
    if (!count) text(g, tr(Text::Empty), RectF(r.X + 20, y + 2, r.Width - 32, 52), kMuted, Wrap, 12);
    for (int i = g_fileScroll; i < count && i < g_fileScroll + room; i++, y += 24) {
        Slot file;
        file.file = g_library + L"\\" + g_files[i];
        bool on = slot().file == file.file;
        std::wstring path = file.file;
        listRow(g, IdFile + i, RectF(r.X, y, r.Width, 24), slotName(file), L"", on, on && modified(slot()), [path] { openPath(path); });
    }
}

// The parts of the effect, as tabs under the timeline.
void drawParts(Graphics& g, const RectF& r) {
    fill(g, r, kPanel);
    REAL label = text(g, tr(Text::Parts), RectF(r.X + 10, r.Y, 120, r.Height), kMuted, Plain, 12);
    REAL x = r.X + 22 + label, y = r.Y + 5, h = r.Height - 10;
    int count = static_cast<int>(current().parts.size());
    REAL tab = min(84.0f, (r.GetRight() - 74 - x) / max(1, count));
    for (int i = 0; i < count; i++) {
        std::wstring name = std::to_wstring(i + 1) + (tab > 66 ? L" \u00B7 " + std::to_wstring(current().parts[i].ms) + L" ms" : L"");
        button(g, IdPart + i, RectF(x + i * tab, y, tab - 3, h), Icon::None, name, [i] { g_doc.part = i; repaint(); }, i == g_doc.part ? Toggled : Normal);
    }
    x += count * tab + 4;
    button(g, IdAdd, RectF(x, y, 26, h), Icon::Add, L"", addPart, count < 12 ? Normal : Disabled, Text::Count, std::wstring(tr(Text::AddPart)) + L"  Insert");
    button(g, IdRemove, RectF(x + 30, y, 26, h), Icon::Remove, L"", removePart, count > 1 ? Normal : Disabled, Text::Count,
           std::wstring(tr(Text::RemovePart)) + L"  Del");
}

// The effect as the line of code the mod holds it in.
void drawCode(Graphics& g, const RectF& r) {
    fill(g, r, kPanel);
    header(g, RectF(r.X, r.Y, r.Width, kHeadH), Text::Line);
    button(g, IdCopy, RectF(r.GetRight() - 56, r.Y + 3, 22, 22), Icon::Copy, L"", copyLine, Normal, Text::Count, std::wstring(tr(Text::CopyLine)) + L"  Ctrl+C");
    button(g, IdPaste, RectF(r.GetRight() - 30, r.Y + 3, 22, 22), Icon::Paste, L"", paste, Normal, Text::Count, std::wstring(tr(Text::PasteLine)) + L"  Ctrl+V");
    static std::wstring shown;   // whose line the scroll is on: another effect starts from the top
    const std::wstring whose = std::to_wstring(g_doc.ab) + L' ' + std::to_wstring(slot().origin) + L' ' + slot().file;
    if (whose != shown) { shown = whose; g_lineScroll = 0; }
    codeBox(g, IdLine, RectF(r.X + 8, r.Y + kHeadH + 7, r.Width - 16, r.Height - kHeadH - 15), line(current()), kText, g_lineScroll);
}

void drawProperties(Graphics& g, const RectF& r) {
    fill(g, r, kPanel);
    header(g, RectF(r.X, r.Y, r.Width, kHeadH), Text::Properties);
    RectF view(r.X, r.Y + kHeadH, r.Width, r.Height - kHeadH);
    clip(g, view);

    const REAL x = r.X + 10, w = r.Width - 26, labelW = 126;
    REAL y = view.Y + 2 - g_propScroll;
    const Part p = part();
    int id = IdField, section = 0, focusAt = g_keys ? g_focus : 0;
    REAL focusY = -1;
    auto seen = [&](int item, REAL at) { if (item == focusAt) focusY = at; };
    bool folded = false;
    auto title = [&](Text name) {
        int bit = 1 << section, sid = IdSection + section++;
        folded = (g_closed & bit) != 0;
        RectF row(r.X, y + 4, r.Width, 24);
        const bool over = g_hover == sid;   // a title, with no box: it lights up under the mouse
        icon(g, folded ? Icon::Right : Icon::Down, RectF(x - 4, row.Y, 16, row.Height), over ? kWhite : kMuted, 9);
        text(g, tr(name), RectF(x + 16, row.Y, w - 16, row.Height), over ? kWhite : kText, Bold, 12);
        note(sid, row, [bit](PointF) { g_closed ^= bit; repaint(); });
        ring(g, sid, RectF(row.X + 6, row.Y, row.Width - 14, row.Height));
        seen(sid, row.Y);
        y += 32;
        return !folded;
    };
    auto row = [&](Text label, int value, int low, int high, const wchar_t* unit, const Color& tint, std::function<void(int)> set, bool eased = false,
                   Text hint = Text::Count) {
        text(g, tr(label), RectF(x, y, labelW - 8, 22), kMuted, Right, 12);
        seen(id, y);
        field(g, id++, RectF(x + labelW, y, w - labelW, 22), value, low, high, unit, tint, [set](int v) { set(v); repaint(); }, eased, hint);
        y += 25;
    };

    if (title(Text::Strength)) {
        row(Text::LeftStart, p.left[0], 0, 100, L"%", kLeft, [](int v) { part().left[0] = v; });
        row(Text::LeftEnd, p.left[1], 0, 100, L"%", kLeft, [](int v) { part().left[1] = v; });
        row(Text::RightStart, p.right[0], 0, 100, L"%", kRight, [](int v) { part().right[0] = v; });
        row(Text::RightEnd, p.right[1], 0, 100, L"%", kRight, [](int v) { part().right[1] = v; });
    }
    if (title(Text::Timing)) {
        row(Text::Length, p.ms, 10, 1500, L" ms", kAccent, [](int v) { part().ms = v; }, true);
        row(Text::Wait, p.delay, 0, 1000, L" ms", kAccent, [](int v) { part().delay = v; }, true);
    }
    if (title(Text::Texture)) {
        row(Text::Tremolo, p.tremolo, 0, 30, L" Hz", kAccent, [](int v) { part().tremolo = v; }, false, Text::HintTremolo);
        row(Text::TremoloOn, p.duty, 10, 90, L"%", kAccent, [](int v) { part().duty = v; }, false, Text::HintTremolo);
        text(g, tr(Text::Curve), RectF(x, y, w, 20), kMuted, Plain, 12);
        y += 21;
        const Text curves[] = {Text::Even, Text::Late, Text::Early};
        REAL third = (w - 8) / 3;
        for (int i = 0; i < 3; i++) {
            seen(IdCurve + i, y);
            button(g, IdCurve + i, RectF(x + i * (third + 4), y, third, 24), Icon::None, tr(curves[i]),
                   [i] { edit([i] { part().curve = static_cast<Curve>(i); }); }, static_cast<int>(p.curve) == i ? Toggled : Normal, Text::HintCurve);
        }
        y += 28;
    }
    if (title(Text::Shape)) {
        const Text shapes[] = {Text::Flat, Text::FadeOut, Text::FadeIn, Text::Swell, Text::SweepRight, Text::SweepLeft};
        REAL half = (w - 4) / 2;
        for (int i = 0; i < 6; i++) {
            seen(IdShape + i, y + (i / 2) * 28);
            button(g, IdShape + i, RectF(x + (i % 2) * (half + 4), y + (i / 2) * 28, half, 24), Icon::None, tr(shapes[i]), [i] { shape(i); },
                   i == 3 && current().parts.size() >= 12 ? Disabled : Normal);
        }
        y += 84;
    }
    if (title(Text::Whole)) {
        row(Text::Repeats, current().times, 1, 8, L"\u00D7", kAccent, [](int v) { current().times = v; });
        row(Text::Pause, current().gap, 0, 500, L" ms", kAccent, [](int v) { current().gap = v; });
        bool urgent = current().priority > 0;
        RectF box(x + labelW, y + 3, 16, 16), whole(x + labelW, y, w - labelW, 22);
        fill(g, box, urgent ? kAccent : kField, 5);
        outline(g, box, urgent ? kAccent : kBorder, 5);
        if (urgent) icon(g, Icon::Check, box, kWhite, 11);
        text(g, tr(Text::Urgent), RectF(box.X + 24, y, w - labelW - 24, 22), kText, Plain, 12);
        seen(IdUrgent, y);
        note(IdUrgent, whole, [](PointF) { edit([] { current().priority = current().priority ? 0 : 1; }); }, Text::HintUrgent);
        ring(g, IdUrgent, whole);
        y += 26;
    }
    if (title(Text::Calibration)) {
        bool xbox = g_pad == Pad::Xbox;
        rumble::Calibration& c = rumble::calibration(xbox);
        row(Text::Gain, c.gain, 0, 200, L"%", kAccent, [xbox](int v) { rumble::calibration(xbox).gain = v; }, false, Text::HintCalibration);
        row(Text::Minimum, c.minimum, 0, 40, L"%", kAccent, [xbox](int v) { rumble::calibration(xbox).minimum = v; }, false, Text::HintCalibration);
    }
    unclip(g);

    // Scrolling: keep within the content, and bring the control the keyboard is on into view.
    REAL content = y + g_propScroll - view.Y + 8;
    int most = max(0, static_cast<int>(content - view.Height)), before = g_propScroll;
    if (focusY >= 0 && focusY < view.Y) g_propScroll -= static_cast<int>(view.Y - focusY) + 4;
    else if (focusY >= 0 && focusY + 30 > view.GetBottom()) g_propScroll += static_cast<int>(focusY + 30 - view.GetBottom());
    g_propScroll = max(0, min(g_propScroll, most));
    if (g_propScroll != before) repaint();
    if (most > 0) {
        REAL thumb = max(24.0f, view.Height * view.Height / content);
        fill(g, RectF(r.GetRight() - 7, view.Y + (view.Height - thumb) * g_propScroll / most, 5, thumb), kBorder, 2);
    }
}
}  // namespace

void render(Graphics& g, int cw, int ch) {
    REAL w = cw / g_scale, h = ch / g_scale;
    g.Clear(kEdge);   // shows through as the lines between the panels
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.ResetTransform();
    g.ScaleTransform(g_scale, g_scale);
    part();
    g_hits.clear();
    g_cut.clear();
    REAL top = kMenuH + kToolH + 1, bottom = h - kStatusH, centre = kLeftW + 1, width = w - kLeftW - kRightW - 2;
    constexpr REAL code = 92, parts = 36;
    drawTitleBar(g, w);
    drawToolbar(g, w);
    drawLibrary(g, RectF(0, top, kLeftW, bottom - top));
    drawGraph(g, RectF(centre, top, width, bottom - top - code - parts - 2));
    drawParts(g, RectF(centre, bottom - code - parts - 1, width, parts));
    drawCode(g, RectF(centre, bottom - code, width, code));
    drawProperties(g, RectF(w - kRightW, top, kRightW, bottom - top));
    drawStatus(g, w, h);
    if (g_menu >= 0) drawMenu(g, w, h);
    if (g_over != Over::None) drawOverlay(g, w, h);
}
}  // namespace vp::voltz
