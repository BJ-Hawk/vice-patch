// The timeline: a track for each motor under a ruler, the points that shape the chosen part, and the playhead.
#include "ui/panels.h"
#include <cmath>

namespace vp::voltz {
using namespace Gdiplus;
namespace {
int niceAbove(REAL v) {
    for (int step : {100, 150, 200, 300, 500, 750, 1000, 1500, 2000, 3000, 5000, 7500, 10000, 15000, 20000, 30000})
        if (step >= v) return step;
    return static_cast<int>(v);
}
}  // namespace

void drawGraph(Graphics& g, const RectF& r) {
    fill(g, r, kCanvas);
    const Effect e = current();
    const Effect& other = g_doc.slot[1 - g_doc.ab].effect;
    const int length = rumble::length(e);
    constexpr REAL kNames = 156, kTop = 30, kRuler = 24;

    // The document: its name, and how long it lasts.
    fill(g, RectF(r.X, r.Y, r.Width, kTop), kPanel);
    const REAL named = text(g, (modified(slot()) ? L"\u25CF " : L"") + slotName(slot()), RectF(r.X + 10, r.Y, r.Width - 190, kTop), kText, Bold);
    if (line(other) != line(e)) {   // what the dashed lines are
        const REAL at = r.X + 10 + named + 18, room = r.GetRight() - 180 - at - 26;
        Pen dashed(kMuted, 1);
        dashed.SetDashStyle(DashStyleDash);
        g.DrawLine(&dashed, at, r.Y + kTop / 2, at + 20, r.Y + kTop / 2);
        if (room > 40)
            text(g, std::wstring(g_doc.ab ? L"A: " : L"B: ") + slotName(g_doc.slot[1 - g_doc.ab]), RectF(at + 26, r.Y, room, kTop), kMuted, Plain, 12);
    }
    if (const int next = secondsToNext(GetTickCount64())) {   // the loop's pause: how long to the next play
        icon(g, Icon::Loop, RectF(r.GetRight() - 170, r.Y, 18, kTop), kAccentLight, 12);
        text(g, std::to_wstring(next) + L" s", RectF(r.GetRight() - 148, r.Y, 40, kTop), kAccentLight, Plain, 12);
    }
    text(g, std::to_wstring(length) + L" ms", RectF(r.GetRight() - 110, r.Y, 100, kTop), kMuted, Right, 12);

    REAL left = r.X + kNames, width = r.Width - kNames - 24, rulerY = r.Y + kTop, lanesY = rulerY + kRuler;
    REAL lane = (r.GetBottom() - lanesY - 1) / 2;
    fill(g, RectF(r.X, rulerY, r.Width, kRuler), kPanel);
    fill(g, RectF(r.X, lanesY - 1, r.Width, 1), kEdge);

    REAL view = g_dragging && g_view > 0 ? g_view : static_cast<REAL>(niceAbove(max(length, rumble::length(other)) * 1.25f));
    auto x = [&](REAL t) { return left + min(1.0f, t / view) * width; };
    auto y = [&](int side, REAL percent) { return lanesY + side * (lane + 1) + lane - 10 - percent / 100 * (lane - 20); };

    Pen grid(Color(255, 44, 44, 46)), tick(kBorder);
    for (int i = 0; i <= 10; i++) {
        REAL at = x(view * i / 10);
        g.DrawLine(&grid, at, lanesY, at, r.GetBottom());
        g.DrawLine(&tick, at, lanesY - (i % 2 ? 5.0f : 9.0f), at, lanesY - 1);
        if (i % 2 == 0 && i < 10) text(g, std::to_wstring(static_cast<int>(view * i / 10 + 0.5f)), RectF(at + 3, rulerY + 1, 48, 15), kMuted, Plain, 11);
    }
    text(g, L"ms", RectF(x(view) - 18, rulerY + 1, 36, 15), kMuted, Centre, 11);

    // The names of the tracks.
    for (int side = 0; side < 2; side++) {
        REAL top = lanesY + side * (lane + 1);
        fill(g, RectF(r.X, top, kNames - 34, lane), kPanel);
        fill(g, RectF(r.X + 10, top + 10, 9, 9), side ? kRight : kLeft, 4);
        text(g, tr(side ? Text::Right : Text::Left), RectF(r.X + 26, top + 5, kNames - 62, min(lane - 6, 38.0f)), kText, Wrap, 12);
        for (int percent = 0; percent <= 100; percent += 50) {
            g.DrawLine(&grid, left, y(side, static_cast<REAL>(percent)), r.GetRight(), y(side, static_cast<REAL>(percent)));
            text(g, std::to_wstring(percent) + L"%", RectF(r.X + kNames - 34, y(side, static_cast<REAL>(percent)) - 8, 31, 16), kDim, Right, 10);
        }
        if (side) fill(g, RectF(r.X, top - 1, r.Width, 1), kEdge);
    }

    // Where each part sits, in the first time round. A click picks it.
    REAL at = 0;
    for (size_t i = 0; i < e.parts.size(); i++) {
        REAL from = at + e.parts[i].delay, to = from + e.parts[i].ms;
        at = to;
        RectF span(x(from), lanesY, max(2.0f, x(to) - x(from)), r.GetBottom() - lanesY);
        if (static_cast<int>(i) == g_doc.part) {
            fill(g, span, Color(46, kAccent.GetR(), kAccent.GetG(), kAccent.GetB()));
            fill(g, RectF(span.X, lanesY - 4, span.Width, 3), kAccent);
        }
        note(0, span, [i](PointF) { g_doc.part = static_cast<int>(i); repaint(); });
    }

    auto levels = [&](const Effect& effect, int side, std::vector<PointF>& out) {
        int total = rumble::length(effect);
        for (REAL px = 0; px <= width; px += 1) {
            int t = static_cast<int>(px / width * view);
            if (t >= total) break;
            rumble::Level v = rumble::sample(effect, t);
            out.push_back({left + px, y(side, (side ? v.right : v.left) * 100.0f / 255)});
        }
    };
    for (int side = 0; side < 2; side++) {
        const Color& color = side ? kRight : kLeft;
        std::vector<PointF> before, now;
        if (line(other) != line(e)) levels(other, side, before);
        if (before.size() > 1) {
            Pen pen(Color(160, color.GetR(), color.GetG(), color.GetB()), 1);
            pen.SetDashStyle(DashStyleDash);
            g.DrawLines(&pen, before.data(), static_cast<INT>(before.size()));
        }
        levels(e, side, now);
        if (now.size() < 2) continue;
        std::vector<PointF> area = now;
        area.push_back({now.back().X, y(side, 0)});
        area.push_back({now.front().X, y(side, 0)});
        SolidBrush wash(Color(78, color.GetR(), color.GetG(), color.GetB()));
        g.FillPolygon(&wash, area.data(), static_cast<INT>(area.size()));
        Pen pen(color, 2);
        g.DrawLines(&pen, now.data(), static_cast<INT>(now.size()));
    }

    // The points of the chosen part, at its start and its end on each track. Shift moves both tracks together.
    REAL from = 0;
    for (int i = 0; i <= g_doc.part; i++) from += e.parts[i].delay + (i < g_doc.part ? e.parts[i].ms : 0);
    const Part p = e.parts[g_doc.part];
    REAL to = from + p.ms;
    for (int side = 0; side < 2; side++)
        for (int end = 0; end < 2; end++) {
            REAL cx = x(end ? to : from), cy = y(side, static_cast<REAL>(side ? p.right[end] : p.left[end]));
            RectF dot(cx - 4, cy - 4, 8, 8);
            fill(g, dot, kCanvas, 4);
            outline(g, dot, side ? kRight : kLeft, 4);
            // By value: the drag runs after this function has returned.
            auto move = [side, end, zero = y(side, 0), tall = lane - 20](PointF m) {
                int v = static_cast<int>(max(0.0f, min(100.0f, (zero - m.Y) / tall * 100)) + 0.5f);
                Part& target = part();
                if (GetKeyState(VK_SHIFT) < 0) target.left[end] = target.right[end] = v;
                else (side ? target.right : target.left)[end] = v;
                repaint();
            };
            note(0, RectF(cx - 8, cy - 8, 16, 16), [view](PointF) { snapshot(); g_view = view; }, Text::HintGraph, move);
        }

    // The end of the part, dragged along the ruler to change its length.
    REAL ex = x(to), perMs = width / view;
    Pen edge(Color(150, 214, 214, 214), 1);
    g.DrawLine(&edge, ex, lanesY, ex, r.GetBottom());
    RectF grip(ex - 4, lanesY - 12, 8, 12);
    fill(g, grip, kText, 4);
    note(0, RectF(ex - 8, rulerY, 16, kRuler), [view](PointF) { snapshot(); g_view = view; }, Text::HintGraph, [=](PointF m) {
        part().ms = max(1, min(1500, static_cast<int>((m.X - left) / perMs - from + 0.5f)));
        repaint();
    });

    ULONGLONG now = GetTickCount64();
    if (const int left_s = secondsLeft(now)) {
        const REAL bw = min(380.0f, r.Width - 40);
        const RectF box(r.X + (r.Width - bw) / 2, r.Y + (r.Height - 150) / 2, bw, 150);
        fill(g, box, kPanel, kRoundBig);
        outline(g, box, kAccent, kRoundBig);
        text(g, std::to_wstring(left_s), RectF(box.X, box.Y + 10, bw, 84), kWhite, Centre | Bold, 64);
        text(g, tr(Text::GetReady), RectF(box.X + 16, box.Y + 96, bw - 32, 40), kText, Centre | Wrap);
    }
    if (now < g_playEnd) {
        REAL head = x(static_cast<REAL>(now - g_playStart));
        fill(g, RectF(head, rulerY, 1, r.GetBottom() - rulerY), kWhite);
        PointF mark[] = {{head - 5, rulerY}, {head + 6, rulerY}, {head + 0.5f, rulerY + 7}};
        SolidBrush white(kWhite);
        g.FillPolygon(&white, mark, 3);
    }
}
}  // namespace vp::voltz
