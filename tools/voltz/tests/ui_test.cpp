// The window drawn into memory, in every language, size and state, and its controls pressed where they were drawn.
#include <set>
#include <vector>
#include "check.h"
#include "input/pads.h"
#include "ui/panels.h"

using namespace vp::voltz;
using namespace Gdiplus;
using vp::rumble::code;

static int width, height;   // of the last drawing, in units

static void draw(REAL w = kStartW, REAL h = kStartH, REAL scale = 1) {
    g_scale = scale;
    width = static_cast<int>(w);
    height = static_cast<int>(h);
    const int pw = static_cast<int>(w * scale), ph = static_cast<int>(h * scale);
    HDC screen = GetDC(nullptr), memory = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, pw, ph);
    HGDIOBJ old = SelectObject(memory, bitmap);
    {
        Graphics g(memory);
        render(g, pw, ph);
        drawTip(g, w, h, 0);
    }
    SelectObject(memory, old);
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);
}

static const Hit* find(int id) {
    for (const Hit& h : g_hits)
        if (h.id == id) return &h;
    return nullptr;
}
static PointF middle(const RectF& r) { return PointF(r.X + r.Width / 2, r.Y + r.Height / 2); }
// Presses a control as the mouse does, on a copy of its note: drawing again replaces the notes.
static bool press(int id, PointF* at = nullptr) {
    const Hit* h = find(id);
    if (!h || !h->press) return false;
    const Hit copy = *h;
    copy.press(at ? *at : middle(copy.r));
    return true;
}
static void hold(bool shift) {
    BYTE keys[256] = {};
    if (shift) keys[VK_SHIFT] = 0x80;
    SetKeyboardState(keys);
}

static void reset() {
    g_history = History();
    g_doc = Doc();
    g_compared = false;
    g_doc.slot[0] = g_doc.slot[1] = {g_table[1], 1, L""};
    g_over = Over::None;
    g_menu = -1;
    g_hover = g_focus = 0;
    g_keys = false;
    g_closed = 0;
    g_fileScroll = g_propScroll = 0;
    g_message = Text::Count;
    g_waits = false;
    g_wait = 5;
    g_countUntil = 0;
    g_loop = g_looping = false;
    g_loopGap = 1;
    g_pad = Pad::None;
    g_refused = false;
}

// Every control is inside the window, has a number of its own and covers no other.
static void sound(const char* what) {
    std::vector<const Hit*> seen;
    std::set<int> ids;
    for (const Hit& h : g_hits) {
        if (!h.id) continue;
        bool ok = ids.insert(h.id).second && h.press;
        if (h.r.Width > 0 && h.r.Height > 0) {
            ok = ok && h.r.X >= 0 && h.r.Y >= 0 && h.r.GetRight() <= width + 0.5f && h.r.GetBottom() <= height + 0.5f;
            for (const Hit* other : seen) {
                RectF both;
                if (RectF::Intersect(both, h.r, other->r) && both.Width > 0.5f && both.Height > 0.5f) ok = false;
            }
            seen.push_back(&h);
        }
        if (!ok) {
            std::printf("%s %s %dx%d: control %d is wrong (%g,%g %gx%g)\n", kLanguages[g_lang].code, what, width, height, h.id, h.r.X, h.r.Y, h.r.Width, h.r.Height);
            failed++;
        }
    }
}
static void whole(const char* what) {
    for (const std::wstring& s : g_cut) {
        if (width == static_cast<int>(kMinW) && s == tr(Text::HintKeys)) continue;   // the status bar may cut its hint; F1 shows it whole
        char utf8[512] = "";
        WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, utf8, sizeof utf8 - 1, nullptr, nullptr);
        std::printf("%s %s %dx%d: cut: %s\n", kLanguages[g_lang].code, what, width, height, utf8);
        failed++;
    }
}

static void everyScreen() {
    const struct { REAL w, h, scale; } sizes[] = {{kMinW, kMinH, 1}, {kStartW, kStartH, 1}, {1920, 1040, 1}, {kMinW, kMinH, 1.5f}, {kStartW, kStartH, 2}};
    const char* menus[] = {"File", "Edit", "Playback", "Help"};
    const char* dialogs[] = {"", "languages", "pick", "replace", "delete", "keys", "about"};
    for (g_lang = 0; g_lang < kLanguageCount; g_lang++)
        for (const auto& size : sizes) {
            reset();
            for (int i = 0; i < 11; i++) addPart();   // a line far too long for its boxes
            draw(size.w, size.h, size.scale);
            sound("main");
            whole("main");
            for (g_menu = 0; g_menu < kMenus; g_menu++) {
                draw(size.w, size.h, size.scale);
                sound(menus[g_menu]);
                whole(menus[g_menu]);
                for (const Hit& h : g_hits) CHECK(!h.id || (h.id >= IdMenu && h.id < IdMod));   // the menus alone answer
                CHECK(find(IdItem));
            }
            g_menu = -1;
            slot().file = g_library + L"\\name.vibe";
            for (int over = 1; over <= static_cast<int>(Over::About); over++) {
                g_over = static_cast<Over>(over);
                draw(size.w, size.h, size.scale);
                sound(dialogs[over]);
                whole(dialogs[over]);
                for (const Hit& h : g_hits) CHECK(!h.id || h.id >= IdOver);   // the dialog alone answers
                CHECK(find(IdOver + 99));
            }
        }
    g_lang = 0;
}

static void everyStatus() {
    const Text messages[] = {Text::Applied, Text::ApplyFailed, Text::NoSource, Text::BadLine, Text::BadFile, Text::Copied, Text::Saved, Text::SaveFailed, Text::NoPad};
    for (g_lang = 0; g_lang < kLanguageCount; g_lang++) {
        reset();
        for (Text message : messages) {
            g_message = message;
            draw(kStartW, kStartH);
            whole("message");
        }
        g_message = Text::Count;
        for (Pad pad : {Pad::Xbox, Pad::PlayStation})
            for (bool refused : {false, true}) {
                g_pad = pad;
                g_refused = refused;
                draw(kStartW, kStartH);
                sound("pad");
                whole("pad");
            }
        g_pad = Pad::None;
        g_refused = false;
        // The hints of the status bar.
        draw(kStartW, kStartH);
        std::vector<int> hinted;
        for (const Hit& h : g_hits)
            if (h.id && h.hint != Text::Count) hinted.push_back(h.id);
        CHECK(!hinted.empty());
        for (int id : hinted) {
            g_hover = id;
            draw(kStartW, kStartH);
            whole("hint");
        }
    }
    g_lang = 0;
}

static void manyThings() {
    reset();
    for (int i = 0; i < 31; i++) current() = current().then(Effect().ms(35).both(10));   // more than Add allows: from a file
    g_doc.part = 31;
    draw(kMinW, kMinH);
    sound("32 parts");
    CHECK(find(IdPart + 31));
    CHECK(!find(IdAdd));
    CHECK(press(IdPart + 3) && g_doc.part == 3);

    reset();
    g_files.clear();
    for (int i = 0; i < 60; i++) g_files.push_back(L"effect " + std::to_wstring(100 + i) + L" with a very long name that goes on and on.vibe");
    g_fileScroll = 1000;
    draw(kMinW, kMinH);
    sound("60 files");
    CHECK(g_fileScroll > 0 && g_fileScroll < 60 && find(IdFile + 59) && !find(IdFile));
    g_fileScroll = -5;
    draw();
    CHECK(g_fileScroll == 0 && find(IdFile));
    g_files.clear();

    // Folded sections take their controls away.
    reset();
    draw();
    CHECK(find(IdField) && find(IdShape) && find(IdCurve) && find(IdUrgent));
    for (int i = 0; i < 6; i++) {
        CHECK(press(IdSection + i));
        draw();
    }
    CHECK(!find(IdField) && !find(IdShape) && !find(IdCurve) && !find(IdUrgent));
    CHECK(press(IdSection));
    draw();
    CHECK(find(IdField));

    // On the smallest window the properties scroll, and the keyboard reaches all of them.
    reset();
    draw(kMinW, kMinH);
    std::vector<int> ids;
    for (const Hit& h : g_hits)
        if (h.id >= IdField && h.id < IdOver) ids.push_back(h.id);
    CHECK(ids.size() > 20);
    g_keys = true;
    for (int id : ids) {
        if (id == IdAdd || id == IdRemove || id == IdCopy || id == IdPaste || id == IdApply) continue;
        g_focus = id;
        draw(kMinW, kMinH);
        draw(kMinW, kMinH);
        const Hit* h = find(id);
        CHECK(h && h->r.Height > 0);
    }
    g_keys = false;
    g_propScroll = 100000;
    draw(kMinW, kMinH);
    const int most = g_propScroll;
    CHECK(most > 0 && most < 100000);
    g_propScroll = -50;
    draw(kMinW, kMinH);
    CHECK(g_propScroll == 0);
}

// The four points of the chosen part, in the order they are drawn: left start, left end, right start, right end.
static std::vector<Hit> points() {
    std::vector<Hit> out;
    for (const Hit& h : g_hits)
        if (!h.id && h.drag && h.r.Width == 16 && h.r.Height == 16) out.push_back(h);
    return out;
}
static int strength(int point) { return point < 2 ? part().left[point] : part().right[point - 2]; }

static void graph() {
    for (int point = 0; point < 4; point++) {
        reset();
        current() = Effect().ms(200).sides(60, 35).endingAt(45, 70);
        draw();
        const std::vector<Hit> all = points();
        CHECK(all.size() == 4);
        if (all.size() != 4) return;
        const Hit hit = all[point];
        const int was = strength(point);
        hit.press(middle(hit.r));
        hit.drag(middle(hit.r));   // held where it is
        CHECK(strength(point) >= was - 1 && strength(point) <= was + 1);
        hit.drag(PointF(hit.r.X, -500));
        CHECK(strength(point) == 100);
        hit.drag(PointF(hit.r.X, 5000));
        CHECK(strength(point) == 0);
        for (int other = 0; other < 4; other++)
            if (other != point) CHECK(strength(other) != 0 && strength(other) != 100);
        undo();
        CHECK(strength(point) == was);   // the whole drag is one step

        hold(true);
        hit.press(middle(hit.r));
        hit.drag(PointF(hit.r.X, -500));
        hold(false);
        CHECK(part().left[point % 2] == 100 && part().right[point % 2] == 100);   // Shift: both motors
    }

    // The grip on the ruler changes the length.
    reset();
    current() = Effect().ms(200).both(40);
    draw();
    Hit grip{};
    for (const Hit& h : g_hits)
        if (!h.id && h.drag && h.r.Width == 16 && h.r.Height != 16) grip = h;
    CHECK(grip.drag != nullptr);
    if (grip.drag) {
        grip.press(middle(grip.r));
        grip.drag(middle(grip.r));
        CHECK(part().ms >= 198 && part().ms <= 202);
        grip.drag(PointF(middle(grip.r).X + 100, 0));
        CHECK(part().ms > 200);
        grip.drag(PointF(100000, 0));
        CHECK(part().ms == 1500);
        grip.drag(PointF(-100000, 0));
        CHECK(part().ms == 1);
        undo();
        CHECK(part().ms == 200);
    }
    g_dragging = nullptr;

    // A click on a part's stretch of the timeline picks it, and A is drawn over B without trouble.
    reset();
    current() = Effect().ms(100).both(20).then(Effect().after(100).ms(100).both(60));
    draw();
    sound("two parts");
    std::vector<Hit> spans;
    for (const Hit& h : g_hits)
        if (!h.id && !h.drag && h.press && h.r.Y > kMenuH + kToolH && h.r.X > kLeftW && h.r.GetRight() < kStartW - kRightW && h.r.Height > 100) spans.push_back(h);
    CHECK(spans.size() == 2);
    if (spans.size() == 2) {
        spans[1].press(middle(spans[1].r));
        CHECK(g_doc.part == 1);
    }
}

static void fields() {
    // Left start, left end, right start, right end, length, wait, tremolo, tremolo on, repeats, pause, gain, minimum.
    const struct { int low, high; } range[] = {{0, 100}, {0, 100}, {0, 100}, {0, 100}, {10, 1500}, {0, 1000}, {0, 30}, {10, 90}, {1, 8}, {0, 500}, {0, 200}, {0, 40}};
    auto value = [](int i) {
        const Part& p = part();
        const vp::rumble::Calibration& c = vp::rumble::calibration(false);
        const int values[] = {p.left[0], p.left[1], p.right[0], p.right[1], p.ms, p.delay, p.tremolo, p.duty, current().times, current().gap, c.gain, c.minimum};
        return values[i];
    };
    const vp::rumble::Calibration before = vp::rumble::calibration(false);
    for (int i = 0; i < 12; i++) {
        reset();
        draw();
        const Hit* found = find(IdField + i);
        CHECK(found && found->nudge && found->drag);
        if (!found) return;
        const Hit hit = *found;
        hit.press(PointF(hit.r.X, hit.r.Y));
        CHECK(value(i) == range[i].low);
        hit.drag(PointF(hit.r.GetRight() + 400, hit.r.Y));
        CHECK(value(i) == range[i].high);
        hit.drag(PointF(hit.r.X - 400, hit.r.Y));
        CHECK(value(i) == range[i].low);
        g_dragging = nullptr;
        for (int by : {100000, -100000}) {
            draw();
            const Hit again = *find(IdField + i);
            again.nudge(by);
            CHECK(value(i) == (by > 0 ? range[i].high : range[i].low));
        }
        draw();
        find(IdField + i)->nudge(1);
        CHECK(value(i) == range[i].low + 1);
    }
    CHECK(find(IdField + 12) == nullptr);
    vp::rumble::calibration(false) = before;
}

static void controls() {
    reset();
    draw();
    CHECK(press(IdA + 1) && g_doc.ab == 1);
    draw();
    CHECK(copyLabel().find(L"A") != std::wstring::npos && copyLabel().find(L"{0}") == std::wstring::npos);
    CHECK(press(IdA) && g_doc.ab == 0);
    CHECK(!find(IdUndo) && !find(IdRedo) && !find(IdDelete));   // nothing to do, so nothing answers

    for (int i = 0; i < kMods; i++) {
        draw();
        CHECK(press(IdMod + i) && slot().origin == i && code(current()) == code(g_table[i]));
    }

    reset();
    draw();
    CHECK(press(IdAdd) && current().parts.size() == 2);
    draw();
    CHECK(press(IdRemove) && current().parts.size() == 1);
    for (int i = 0; i < 3; i++) {
        draw();
        CHECK(press(IdCurve + i) && part().curve == static_cast<Curve>(i));
    }
    draw();
    CHECK(press(IdUrgent) && current().priority == 1);
    draw();
    CHECK(press(IdUrgent) && current().priority == 0);
    draw();
    CHECK(press(IdShape + 3) && current().parts.size() == 2);
    draw();
    CHECK(press(IdUndo) && current().parts.size() == 1);
    draw();
    CHECK(press(IdRedo) && current().parts.size() == 2);
    draw();
    CHECK(press(IdPlay) && g_message == Text::NoPad);
    draw();
    CHECK(!press(IdStop) && press(IdPlay));   // still: Play answers, Stop does not
    g_pad = Pad::PlayStation;
    current() = Effect().ms(35);   // of no strength: nothing reaches a motor
    g_focus = IdPlay;
    draw();
    CHECK(press(IdPlay) && inPlay(GetTickCount64()));
    CHECK(!inPlay(GetTickCount64() + 1000));   // over by itself, but not at once
    CHECK(inPlay(g_playStart + 200) && !inPlay(g_playStart + 300));
    draw();
    CHECK(!press(IdPlay) && g_focus == IdStop);
    CHECK(press(IdStop) && g_playEnd == 0 && !inPlay(GetTickCount64()));
    draw();
    CHECK(press(IdPlay) && g_focus == IdPlay);
    stop();
    g_pad = Pad::None;
    for (int i = 0; i < kMenus; i++) {
        g_menu = -1;
        draw();
        CHECK(press(IdMenu + i) && g_menu == i);
        draw();
        CHECK(press(IdMenu + i) && g_menu == -1);
    }

    // With twelve parts, Add and Swell no longer answer.
    reset();
    for (int i = 0; i < 11; i++) addPart();
    draw();
    CHECK(!find(IdAdd) && !find(IdShape + 3) && find(IdShape + 2));

    // The buttons that show only a symbol have a name.
    reset();
    slot().file = g_library + L"\\x.vibe";
    addPart();
    addPart();
    undo();
    draw();
    for (int id : {static_cast<int>(IdOpen), static_cast<int>(IdSave), static_cast<int>(IdDelete), static_cast<int>(IdUndo), static_cast<int>(IdRedo),
                   static_cast<int>(IdAdd), static_cast<int>(IdRemove), static_cast<int>(IdCopy), static_cast<int>(IdPaste)}) {
        const Hit* h = find(id);
        CHECK(h && !h->tip.empty());
        g_hover = id;
        draw();
    }
}

static void dialogs() {
    reset();
    g_settings = scratch(L"ui-settings") + L"\\settings.ini";
    for (int i = 0; i < kLanguageCount; i++) {
        g_over = Over::Languages;
        draw();
        CHECK(press(IdOver + i) && g_lang == i && g_over == Over::None);
        const int chosen = g_lang;
        g_lang = 0;
        loadSettings();
        CHECK(g_lang == chosen);
    }
    g_lang = 0;

    reset();
    g_over = Over::Pick;
    draw();
    for (int i = 0; i < kMods; i++) CHECK(find(IdOver + i));
    CHECK(press(IdOver + 6) && g_over == Over::Replace && g_target == 6);
    draw();
    CHECK(press(IdOver + 20) && g_over == Over::None);   // Cancel writes nothing

    g_repo = scratch(L"ui-repo");   // an empty folder: Write fails and says so
    g_over = Over::Replace;
    draw();
    CHECK(press(IdOver + 21) && g_over == Over::None && g_message == Text::ApplyFailed);
    g_repo.clear();

    for (int over = 1; over <= static_cast<int>(Over::About); over++) {
        g_over = static_cast<Over>(over);
        draw();
        CHECK(press(IdOver + 99) && g_over == Over::None);
        g_over = static_cast<Over>(over);
        draw();
        PointF outside(2, 2);
        CHECK(!g_hits.empty() && g_hits[0].press);
        const Hit veil = g_hits[0];
        veil.press(outside);
        CHECK(g_over == Over::None);
    }
}

static void wrapping() {
    CHECK((wrapCode(L"", 10) == std::vector<std::wstring>{L""}));
    CHECK((wrapCode(L"abcde", 5) == std::vector<std::wstring>{L"abcde"}));
    CHECK((wrapCode(L"abc.def.gh", 5) == std::vector<std::wstring>{L"abc", L".def", L".gh"}));   // before a dot
    CHECK((wrapCode(L"ab, cdef", 5) == std::vector<std::wstring>{L"ab, ", L"cdef"}));            // after a space
    CHECK((wrapCode(L"abcdefgh", 3) == std::vector<std::wstring>{L"abc", L"def", L"gh"}));       // nowhere else to
    CHECK((wrapCode(L"a.b", 0) == std::vector<std::wstring>{L"a", L".", L"b"}));

    Effect e = Effect().ms(1500).left(100).fadeOut().along(Curve::Decelerate).tremolo(30, 90);
    for (int i = 0; i < 31; i++) e = e.then(Effect().after(70).right(14));
    const std::wstring all = line(e);
    for (size_t columns = 1; columns <= 200; columns++) {
        std::wstring joined;
        for (const std::wstring& one : wrapCode(all, columns)) {
            CHECK(!one.empty() && one.size() <= columns);
            joined += one;
        }
        CHECK(joined == all);   // nothing is lost on the way
    }
}

// The line of a long effect scrolls, in its panel and in the question before writing over one of the mod's.
static void longLines() {
    auto make = [] {
        Effect e = Effect().ms(35).sides(6, 18);
        for (int i = 0; i < 11; i++) e = e.then(Effect().after(70).ms(35).right(14).fadeOut().along(Curve::Accelerate));
        return e;   // twelve parts, the most the program builds
    };
    reset();
    draw();
    CHECK(!find(IdLine) && g_lineScroll == 0);   // a short one has nothing to scroll

    current() = make();
    for (const REAL w : {kMinW, 1920.0f}) {
        g_lineScroll = 0;
        draw(w, kMinH);
        sound("long line");
        whole("long line");
        const Hit* found = find(IdLine);
        CHECK(found && found->wheel && found->nudge);
        if (!found) return;
        const Hit box = *found;
        box.nudge(-1);
        CHECK(g_lineScroll == 1);
        box.nudge(1);
        CHECK(g_lineScroll == 0);
        box.nudge(10);
        draw(w, kMinH);
        CHECK(g_lineScroll == 0);   // there is nothing above the first
        find(IdLine)->nudge(-100000);
        draw(w, kMinH);
        const int last = g_lineScroll;
        CHECK(last > 0 && last < 100000);
        whole("long line, at its end");
        draw(w, kMinH);
        CHECK(g_lineScroll == last);
    }
    switchAB();
    draw();
    CHECK(g_lineScroll == 0);   // another effect starts from the top
    switchAB();

    g_table[0] = make();
    g_over = Over::Pick;
    g_beforeScroll = g_afterScroll = 7;
    draw();
    CHECK(press(IdOver) && g_over == Over::Replace && g_beforeScroll == 0 && g_afterScroll == 0);
    draw();
    sound("replace, long");
    whole("replace, long");
    CHECK(find(IdOver + 30) && find(IdOver + 31));
    if (find(IdOver + 30) && find(IdOver + 31)) {
        find(IdOver + 30)->nudge(-2);
        CHECK(g_beforeScroll == 2 && g_afterScroll == 0);   // each on its own
        find(IdOver + 31)->nudge(-100000);
        draw();
        CHECK(g_beforeScroll == 2 && g_afterScroll > 0 && g_afterScroll < 100000);
        whole("replace, at the end");
    }
    g_over = Over::None;
    loadTable();
}

// The wait before Play: its control in the toolbar and the countdown over the timeline.
static void countdown() {
    reset();
    draw();
    CHECK(find(IdWait) && !find(IdWait)->tip.empty() && !find(IdWaitFor));   // off: the seconds do not answer
    CHECK(press(IdWait) && g_waits);
    g_waits = false;
    loadSettings();
    CHECK(g_waits);   // remembered
    draw();
    const Hit* found = find(IdWaitFor);
    CHECK(found && found->drag && found->nudge);
    if (!found) return;
    const Hit seconds = *found;
    seconds.press(PointF(seconds.r.X, seconds.r.Y));
    CHECK(g_wait == 1);
    seconds.drag(PointF(seconds.r.GetRight() + 500, seconds.r.Y));
    CHECK(g_wait == kMostWait);
    g_dragging = nullptr;
    draw();
    find(IdWaitFor)->nudge(-1);
    CHECK(g_wait == kMostWait - 1);
    g_countUntil = GetTickCount64() + 5000;
    draw();
    CHECK(press(IdWait) && !g_waits && !g_countUntil);   // turning it off calls the count off
    g_lang = 0;
    for (g_lang = 0; g_lang < kLanguageCount; g_lang++) {
        reset();
        g_waits = g_loop = true;
        g_wait = kMostWait;
        draw(kMinW, kMinH);
        CHECK(press(IdPlay) && secondsLeft(GetTickCount64()) == kMostWait);
        for (const REAL w : {kMinW, kStartW}) {
            draw(w, kMinH);
            sound("countdown");
            whole("countdown");
        }
        CHECK(find(IdWait) && !find(IdWait)->tip.empty());
        g_hover = IdWait;
        draw(kStartW, kStartH);
        whole("wait, hint");
        CHECK(press(IdStop) && !g_countUntil);
    }
    g_lang = 0;
    reset();
    saveSettings();
}

// The loop's button, the pause beside it and what is shown during the pause.
static void loop() {
    reset();
    draw();
    CHECK(find(IdLoop) && !find(IdLoop)->tip.empty() && !find(IdGap));   // off: the pause does not answer
    CHECK(press(IdLoop) && g_loop);
    g_loop = false;
    loadSettings();
    CHECK(g_loop);   // remembered
    draw();
    const Hit* found = find(IdGap);
    CHECK(found && found->drag && found->nudge);
    if (!found) return;
    const Hit gap = *found;
    gap.press(PointF(gap.r.X, gap.r.Y));
    CHECK(g_loopGap == 0);
    gap.drag(PointF(gap.r.GetRight() + 500, gap.r.Y));
    CHECK(g_loopGap == kMostGap);
    g_dragging = nullptr;
    draw();
    find(IdGap)->nudge(-1);
    CHECK(g_loopGap == kMostGap - 1);
    for (g_lang = 0; g_lang < kLanguageCount; g_lang++) {
        reset();
        g_loop = g_looping = true;
        g_loopGap = kMostGap;
        g_playEnd = GetTickCount64();   // in the pause after a play
        for (const REAL w : {kMinW, kStartW}) {
            draw(w, kMinH);
            sound("loop");
            whole("loop");
        }
        g_hover = IdLoop;
        draw(kStartW, kStartH);
        whole("loop, hint");
    }
    g_lang = 0;
    reset();
    g_loop = g_looping = true;
    draw();
    CHECK(press(IdLoop) && !g_loop && !g_looping);   // turning it off ends it
    reset();
    saveSettings();
}

static void commands() {
    std::set<std::wstring> used;
    int count = 0;
    for (int i = 0; i < kMenus; i++)
        for (const Command& c : menu(i)) {
            count++;
            CHECK(c.run && c.ready);
            if (c.key) CHECK(used.insert(keys(c)).second);   // no two commands on the same keys
            else CHECK(keys(c).empty());
        }
    CHECK(count == 19);
    for (const wchar_t* name : {L"Ctrl+O", L"Ctrl+S", L"Ctrl+Shift+S", L"Ctrl+Enter", L"Alt+F4", L"Ctrl+Z", L"Ctrl+Y", L"Ctrl+C", L"Ctrl+V", L"Insert", L"Del",
                                L"Space", L"Esc", L"X", L"F1"})
        CHECK(used.count(name) == 1);

    reset();
    CHECK(!shortcut('Q', false, false) && !shortcut('S', false, false) && !shortcut(VK_F4, false, false));
    CHECK(shortcut('X', false, false) && g_doc.ab == 1);
    CHECK(shortcut(VK_INSERT, false, false) && current().parts.size() == 2);
    CHECK(shortcut(VK_DELETE, false, false) && current().parts.size() == 1);
    CHECK(shortcut(VK_DELETE, false, false) && current().parts.size() == 1);   // taken, but there is nothing to remove
    CHECK(shortcut('Z', true, false) && current().parts.size() == 2);
    CHECK(shortcut('Y', true, false) && current().parts.size() == 1);
    CHECK(shortcut(VK_F1, false, false) && g_over == Over::Keys);
    CHECK(shortcut(VK_SPACE, false, false) && g_message == Text::NoPad);
}

int main() {
    GdiplusStartupInput startup;
    ULONG_PTR token;
    GdiplusStartup(&token, &startup, nullptr);
    hold(false);
    g_lang = 0;
    g_library = scratch(L"ui-library");
    g_settings = scratch(L"ui-settings") + L"\\settings.ini";
    loadTable();   // with no repository: the table the program was built with
    g_repo = L"";

    everyScreen();
    everyStatus();
    manyThings();
    graph();
    fields();
    controls();
    dialogs();
    wrapping();
    longLines();
    countdown();
    loop();
    commands();
    return done("ui_test");
}
