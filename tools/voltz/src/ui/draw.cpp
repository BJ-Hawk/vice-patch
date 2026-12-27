// Drawing the controls of ui/draw.h. Text goes through GDI, with ClearType, as the system's own programs draw it.
#include "ui/draw.h"
#include <cmath>
#include <map>
#include <tuple>

namespace vp::voltz {
using namespace Gdiplus;
std::vector<Hit> g_hits;
std::function<void(PointF)> g_dragging;
int g_hover;
bool g_keys;
REAL g_scale = 1, g_view;
RectF g_clip;
int g_lineScroll, g_beforeScroll, g_afterScroll;
std::vector<std::wstring> g_cut;

namespace {
int pixels(REAL units) { return static_cast<int>(std::floor(units * g_scale + 0.5f)); }

// Kept for the life of the program: a handful of faces and sizes.
HFONT font(const wchar_t* face, int height, int weight, bool smooth) {
    static std::map<std::tuple<std::wstring, int, int>, HFONT> made;
    HFONT& f = made[{face, height, weight}];
    if (!f) f = CreateFontW(-height, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                            smooth ? ANTIALIASED_QUALITY : CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
    return f;
}

// Draws or measures on the device context under the Graphics. Returns the width, in units.
REAL write(Graphics& g, const std::wstring& s, const RectF* r, const Color& color, int style, REAL size, const wchar_t* face, bool symbol) {
    if (!face) face = style & Mono ? L"Consolas" : kLanguages[g_lang].font;
    HFONT f = font(face, pixels(size), style & Bold ? FW_SEMIBOLD : FW_NORMAL, symbol);
    HDC dc = g.GetHDC();
    int saved = SaveDC(dc);
    SelectObject(dc, f);
    SIZE extent{};
    GetTextExtentPoint32W(dc, s.c_str(), static_cast<int>(s.size()), &extent);
    REAL width = extent.cx / g_scale;
    if (r && r->Width > 0 && r->Height > 0) {
        if (g_clip.Width > 0)
            IntersectClipRect(dc, pixels(g_clip.X), pixels(g_clip.Y), pixels(g_clip.GetRight()), pixels(g_clip.GetBottom()));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(color.GetR(), color.GetG(), color.GetB()));
        RECT box{pixels(r->X), pixels(r->Y), pixels(r->GetRight()), pixels(r->GetBottom())};
        UINT flags = DT_NOPREFIX | (style & Centre ? DT_CENTER : style & Right ? DT_RIGHT : DT_LEFT);
        if (style & Wrap) {
            flags |= DT_WORDBREAK;
            RECT need = box;
            DrawTextW(dc, s.c_str(), -1, &need, flags | DT_CALCRECT);
            int spare = (box.bottom - box.top) - (need.bottom - need.top);
            if (spare < 0 || need.right > box.right) g_cut.push_back(s);
            if (spare > 0) box.top += spare / 2;
        } else {
            flags |= DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS;
            if (!symbol && extent.cx > box.right - box.left) g_cut.push_back(s);
        }
        DrawTextW(dc, s.c_str(), -1, &box, flags);
        width = min(width, r->Width);
    }
    RestoreDC(dc, saved);
    g.ReleaseHDC(dc);
    return width;
}

void rounded(GraphicsPath& path, const RectF& r, REAL radius) {
    REAL d = min(radius * 2, min(r.Width, r.Height));
    path.AddArc(r.X, r.Y, d, d, 180, 90);
    path.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    path.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    path.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    path.CloseFigure();
}
}  // namespace

void clip(Graphics& g, const RectF& r) { g_clip = r; g.SetClip(r); }
void unclip(Graphics& g) { g_clip = RectF(); g.ResetClip(); }

void fill(Graphics& g, const RectF& r, const Color& c, REAL radius) {
    SolidBrush b(c);
    if (radius <= 0) { g.FillRectangle(&b, r); return; }
    GraphicsPath p;
    rounded(p, r, radius);
    g.FillPath(&b, &p);
}
void outline(Graphics& g, const RectF& r, const Color& c, REAL radius) {
    Pen pen(c, 1);
    RectF in(r.X + 0.5f, r.Y + 0.5f, r.Width - 1, r.Height - 1);
    if (radius <= 0) { g.DrawRectangle(&pen, in); return; }
    GraphicsPath p;
    rounded(p, in, radius);
    g.DrawPath(&pen, &p);
}

REAL text(Graphics& g, const std::wstring& s, const RectF& r, const Color& color, int style, REAL size, const wchar_t* face) {
    return write(g, s, &r, color, style, size, face, false);
}
REAL textWidth(Graphics& g, const std::wstring& s, int style, REAL size) { return write(g, s, nullptr, Color(), style, size, nullptr, false); }
void icon(Graphics& g, Icon which, const RectF& r, const Color& color, REAL size) {
    write(g, std::wstring(1, static_cast<wchar_t>(which)), &r, color, Centre, size, L"Segoe MDL2 Assets", true);
}

void note(int id, const RectF& r, std::function<void(PointF)> press, Text hint, std::function<void(PointF)> drag, std::function<void(int)> nudge,
          std::wstring tip) {
    RectF seen = r;
    if (g_clip.Width > 0 && !RectF::Intersect(seen, r, g_clip)) seen = RectF(r.X, r.Y, 0, 0);   // out of sight: the keyboard still reaches it
    g_hits.push_back({id, seen, std::move(press), std::move(drag), std::move(nudge), hint, std::move(tip)});
}
void ring(Graphics& g, int id, const RectF& r) {
    if (g_keys && g_focus == id) outline(g, RectF(r.X - 1, r.Y - 1, r.Width + 2, r.Height + 2), kWhite, kRound + 1);
}

REAL buttonWidth(Graphics& g, Icon symbol, const std::wstring& label) {
    if (label.empty()) return 28;
    return textWidth(g, label) + (symbol == Icon::None ? 20 : 40);
}

void button(Graphics& g, int id, const RectF& r, Icon symbol, const std::wstring& label, std::function<void()> click, Look look, Text hint,
            const std::wstring& tip) {
    bool hover = g_hover == id && look != Disabled;
    if (look == Primary) fill(g, r, hover ? Color(255, 144, 106, 255) : kAccent, kRound);
    else if (look == Danger) fill(g, r, hover ? Color(255, 232, 78, 84) : kDanger, kRound);
    else if (look == Toggled) fill(g, r, kChosen, kRound);
    else if (hover) fill(g, r, kField, kRound);
    Color ink = look == Primary || look == Danger || look == Toggled ? kWhite : look == Disabled ? kDim : kText;
    if (label.empty()) {
        icon(g, symbol, r, ink);
    } else if (symbol == Icon::None) {
        text(g, label, RectF(r.X + 4, r.Y, r.Width - 8, r.Height), ink, Centre);
    } else {
        REAL wide = min(textWidth(g, label), r.Width - 34), x = r.X + (r.Width - wide - 22) / 2;
        icon(g, symbol, RectF(x, r.Y, 16, r.Height), ink, 12);
        text(g, label, RectF(x + 22, r.Y, wide + 1, r.Height), ink);
    }
    if (look != Disabled) note(id, r, [click](PointF) { click(); }, hint, nullptr, nullptr, tip);
    ring(g, id, r);
}

void field(Graphics& g, int id, const RectF& r, int value, int low, int high, const wchar_t* unit, const Color& tint, std::function<void(int)> set,
           bool eased, Text hint) {
    REAL t = static_cast<REAL>(value - low) / (high - low);
    t = max(0.0f, min(1.0f, t));
    if (eased) t = std::sqrt(t);
    fill(g, r, kField, kRound);
    if (t > 0) {
        g.SetClip(RectF(r.X, r.Y, r.Width * t, r.Height), CombineModeIntersect);
        // The full colour, darkened only as far as the white number on it needs (4.5:1): mixed with the grey it looked washed out.
        auto light = [](BYTE v) { return std::pow(v / 255.0f, 2.2f); };
        float Y = 0.2126f * light(tint.GetR()) + 0.7152f * light(tint.GetG()) + 0.0722f * light(tint.GetB());
        float k = min(1.0f, std::pow(0.175f / Y, 1 / 2.2f));
        fill(g, r, Color(255, static_cast<BYTE>(tint.GetR() * k), static_cast<BYTE>(tint.GetG() * k), static_cast<BYTE>(tint.GetB() * k)), kRound);
        if (g_clip.Width > 0) g.SetClip(g_clip); else g.ResetClip();
    }
    if (g_hover == id) outline(g, r, kBorder, kRound);
    text(g, std::to_wstring(value) + unit, r, kWhite, Centre, 12);
    auto from = [=](PointF p) {
        REAL at = max(0.0f, min(1.0f, (p.X - r.X) / r.Width));
        if (eased) at *= at;
        set(low + static_cast<int>(at * (high - low) + 0.5f));
    };
    note(id, r, [from](PointF p) { snapshot(); from(p); }, hint, from, [=](int by) { snapshot(); set(max(low, min(high, value + by))); });
    ring(g, id, r);
}
std::vector<std::wstring> wrapCode(const std::wstring& s, size_t columns) {
    std::vector<std::wstring> lines;
    columns = max<size_t>(1, columns);
    size_t from = 0;
    while (s.size() - from > columns) {
        size_t cut = from + columns;   // where the next line starts
        while (cut > from + 1 && s[cut] != L'.' && s[cut - 1] != L' ') cut--;
        if (cut <= from + 1) cut = from + columns;
        lines.push_back(s.substr(from, cut - from));
        from = cut;
    }
    lines.push_back(s.substr(from));
    return lines;
}

void codeBox(Graphics& g, int id, const RectF& box, const std::wstring& s, const Color& color, int& first, REAL size) {
    fill(g, box, kCanvas, kRound);
    const REAL row = size + 2, wide = box.Width - 28;
    const REAL each = textWidth(g, std::wstring(50, L'0'), Mono, size) / 50;   // every character is as wide
    const std::vector<std::wstring> lines = wrapCode(s, static_cast<size_t>(wide / each));
    const int count = static_cast<int>(lines.size()), rows = max(1, static_cast<int>((box.Height - 4) / row)), most = max(0, count - rows);
    first = max(0, min(first, most));
    REAL y = box.Y + (box.Height - min(count, rows) * row) / 2;
    for (int i = first; i < count && i < first + rows; i++, y += row) text(g, lines[i], RectF(box.X + 10, y, wide + 1, row), color, Mono, size);
    if (!most) return;
    const REAL track = box.Height - 8, thumb = max(10.0f, track * rows / count);
    fill(g, RectF(box.GetRight() - 8, box.Y + 4 + (track - thumb) * first / most, 4, thumb), kBorder, 2);
    note(id, box, [](PointF) {}, Text::Count, nullptr, [at = &first](int by) { *at -= by; repaint(); });
    g_hits.back().wheel = true;
    ring(g, id, box);
}
}  // namespace vp::voltz
