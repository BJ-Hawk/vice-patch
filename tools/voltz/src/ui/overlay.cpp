// The dialogs that come up over the window: the languages, the questions before writing or deleting, the shortcuts and the about box.
#include "ui/panels.h"

namespace vp::voltz {
using namespace Gdiplus;
// While a dialog is up, only what is on it answers.
void drawOverlay(Graphics& g, REAL w, REAL h) {
    g_hits.clear();
    fill(g, RectF(0, 0, w, h), Color(130, 0, 0, 0));
    auto close = [] { g_over = Over::None; repaint(); };
    note(0, RectF(0, 0, w, h), [close](PointF) { close(); });
    auto panel = [&](REAL pw, REAL ph, const std::wstring& name) {
        RectF r((w - pw) / 2, (h - ph) / 2, pw, ph);
        fill(g, r, kPanel, kRoundBig);
        outline(g, r, kBorder, kRoundBig);
        note(0, r, [](PointF) {});
        text(g, name, RectF(r.X + 16, r.Y + 4, pw - 60, 30), kText, Bold);
        fill(g, RectF(r.X + 1, r.Y + 37, pw - 2, 1), kEdge);
        button(g, IdOver + 99, RectF(r.GetRight() - 34, r.Y + 6, 26, 26), Icon::Close, L"", close, Normal);
        return r;
    };
    // Buttons at the foot, from the right.
    auto foot = [&](const RectF& r, int id, const std::wstring& label, std::function<void()> click, Look look, REAL& right) {
        REAL bw = max(96.0f, buttonWidth(g, Icon::None, label));
        right -= bw;
        button(g, id, RectF(right, r.GetBottom() - 40, bw, 28), Icon::None, label, std::move(click), look);
        right -= 8;
    };
    if (g_over == Over::Languages) {
        int half = (kLanguageCount + 1) / 2;
        RectF r = panel(440, 56 + half * 30.0f, tr(Text::LanguageItem));
        for (int i = 0; i < kLanguageCount; i++) {
            RectF row(r.X + 12 + (i / half) * 210.0f, r.Y + 46 + (i % half) * 30.0f, 206, 28);
            int id = IdOver + i;
            bool on = i == g_lang;
            if (on) fill(g, row, kChosen, kRound);
            else if (g_hover == id) fill(g, row, kHover, kRound);
            if (on) icon(g, Icon::Check, RectF(row.X + 4, row.Y, 20, row.Height), kWhite, 12);
            text(g, kLanguages[i].name, RectF(row.X + 28, row.Y, row.Width - 32, row.Height), on ? kWhite : kText, Plain, 13, kLanguages[i].font);
            note(id, row, [i](PointF) { g_lang = i; saveSettings(); g_over = Over::None; repaint(); });
            ring(g, id, row);
        }
    } else if (g_over == Over::Pick) {
        RectF r = panel(420, 46 + kMods * 30.0f + 52, tr(Text::ApplyTitle));
        for (int i = 0; i < kMods; i++) {
            RectF row(r.X + 12, r.Y + 46 + i * 30.0f, r.Width - 24, 28);
            int id = IdOver + i;
            if (i == g_target) fill(g, row, kChosen, kRound);
            else if (g_hover == id) fill(g, row, kHover, kRound);
            text(g, modName(i), RectF(row.X + 12, row.Y, row.Width - 24, row.Height), i == g_target ? kWhite : kText);
            note(id, row, [i](PointF) { g_target = i; g_over = Over::Replace; g_focus = g_beforeScroll = g_afterScroll = 0; repaint(); });
            ring(g, id, row);
        }
        REAL right = r.GetRight() - 12;
        foot(r, IdOver + 20, tr(Text::Cancel), close, Normal, right);
    } else if (g_over == Over::Replace) {
        RectF r = panel(760, 300, tr(Text::ReplaceTitle));
        text(g, modName(g_target), RectF(r.X + 16, r.Y + 46, 500, 22), kText, Bold);
        auto code = [&](REAL y, Text label, int id, const std::wstring& s, const Color& color, int& first) {
            text(g, tr(label), RectF(r.X + 16, y, 90, 18), kMuted, Plain, 12);
            codeBox(g, id, RectF(r.X + 16, y + 20, r.Width - 32, 56), s, color, first, 12);
        };
        code(r.Y + 74, Text::Before, IdOver + 30, line(g_table[g_target]), kMuted, g_beforeScroll);
        code(r.Y + 160, Text::After, IdOver + 31, line(current()), kText, g_afterScroll);
        REAL right = r.GetRight() - 12;
        foot(r, IdOver + 21, tr(Text::Write), [] { g_over = Over::None; applyToMod(); repaint(); }, Primary, right);
        foot(r, IdOver + 20, tr(Text::Cancel), close, Normal, right);
    } else if (g_over == Over::Delete) {
        RectF r = panel(520, 150, tr(Text::DeleteTitle));
        text(g, slot().file.substr(slot().file.find_last_of(L'\\') + 1), RectF(r.X + 16, r.Y + 52, r.Width - 32, 24), kMuted);
        REAL right = r.GetRight() - 12;
        foot(r, IdOver + 2, tr(Text::Recycle), [] { g_over = Over::None; recycle(); repaint(); }, Danger, right);
        foot(r, IdOver + 1, tr(Text::Cancel), close, Normal, right);
    } else if (g_over == Over::Keys) {
        std::vector<const Command*> list;
        for (int i = 0; i < kMenus; i++)
            for (const Command& c : menu(i))
                if (c.key) list.push_back(&c);
        RectF r = panel(460, 46 + list.size() * 24.0f + 60, tr(Text::Shortcuts));
        REAL y = r.Y + 46;
        for (const Command* c : list) {
            text(g, tr(c->label), RectF(r.X + 16, y, 280, 24), kText);
            text(g, keys(*c), RectF(r.GetRight() - 156, y, 140, 24), kMuted, Right);
            y += 24;
        }
        text(g, tr(Text::HintKeys), RectF(r.X + 16, y + 8, r.Width - 32, 40), kMuted, Wrap, 12);
    } else {
        RectF r = panel(420, 210, tr(Text::About));
        static HICON mark = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON, 64, 64, LR_DEFAULTCOLOR));
        HDC dc = g.GetHDC();
        int side = static_cast<int>(64 * g_scale + 0.5f);
        DrawIconEx(dc, static_cast<int>((r.X + 20) * g_scale), static_cast<int>((r.Y + 56) * g_scale), mark, side, side, 0, nullptr, DI_NORMAL);
        g.ReleaseHDC(dc);
        text(g, L"Voltz", RectF(r.X + 104, r.Y + 54, 280, 28), kText, Bold, 18);
        text(g, L"1.0.0  \u00B7  HexAbyss  \u00B7  MIT", RectF(r.X + 104, r.Y + 82, 280, 20), kMuted, Plain, 12);
        text(g, tr(Text::AboutText), RectF(r.X + 104, r.Y + 106, 296, 44), kText, Wrap, 12);
        REAL right = r.GetRight() - 12;
        foot(r, IdOver + 1, L"OK", close, Primary, right);
    }
}
}  // namespace vp::voltz
