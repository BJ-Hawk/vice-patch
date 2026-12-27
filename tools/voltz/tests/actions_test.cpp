// What each command does to the program's state and to its files. Nothing is shown, no dialog is opened and no motor is run.
#include <vector>
#include "check.h"
#include "app/state.h"
#include "core/codec.h"
#include "input/pads.h"

using namespace vp::voltz;
using vp::rumble::code;

// A window station of the test's own has a clipboard of its own: the player's is not touched.
static bool ownClipboard() {
    HWINSTA before = GetProcessWindowStation(), station = CreateWindowStationW(nullptr, 0, WINSTA_ALL_ACCESS, nullptr);
    if (!station || !SetProcessWindowStation(station)) return false;
    wchar_t name[256] = L"";
    GetUserObjectInformationW(station, UOI_NAME, name, sizeof name, nullptr);
    HDESK desk = _wcsicmp(name, L"WinSta0") ? CreateDesktopW(L"voltz-test", nullptr, nullptr, 0, GENERIC_ALL, nullptr) : nullptr;
    if (desk && SetThreadDesktop(desk)) return true;
    SetProcessWindowStation(before);
    return false;
}

static void clipboard(const wchar_t* text) {
    if (!OpenClipboard(g_window)) { CHECK(false); return; }
    EmptyClipboard();
    if (text) {
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (wcslen(text) + 1) * sizeof(wchar_t));
        wcscpy(static_cast<wchar_t*>(GlobalLock(memory)), text);
        GlobalUnlock(memory);
        SetClipboardData(CF_UNICODETEXT, memory);
    }
    CloseClipboard();
}
static std::wstring clipboard() {
    std::wstring text;
    if (!OpenClipboard(g_window)) return text;
    if (HANDLE memory = GetClipboardData(CF_UNICODETEXT)) {
        text = static_cast<const wchar_t*>(GlobalLock(memory));
        GlobalUnlock(memory);
    }
    CloseClipboard();
    return text;
}

// A clean start, as the program makes it.
static void reset() {
    g_history = History();
    g_doc = Doc();
    g_compared = false;
    g_doc.slot[0] = g_doc.slot[1] = {g_table[1], 1, L""};
    g_over = Over::None;
    g_message = Text::Count;
}
static std::string now() { return code(current()); }

static void names() {
    reset();
    static_assert(static_cast<int>(Text::UpdateFailed) - static_cast<int>(Text::Move) == kMods - 1, "a text for each of the mod's effects");
    for (int i = 0; i < kMods; i++) CHECK(modName(i) == tr(static_cast<Text>(static_cast<int>(Text::Move) + i)));
    CHECK(slotName(slot()) == modName(1));
    CHECK(slotName({Effect(), -1, L"C:\\a folder\\My effect.v2.vibe"}) == L"My effect.v2");
    CHECK(slotName({Effect(), -1, L""}) == tr(Text::Untitled));
    CHECK(!modified(slot()) && title() == modName(1) + L" \u2014 Voltz");
    edit([] { part().ms = 90; });
    CHECK(modified(slot()) && title() == L"\u25CF " + modName(1) + L" \u2014 Voltz");
    edit([] { current() = g_table[1]; });
    CHECK(!modified(slot()));
}

static void editing() {
    reset();
    const std::string first = now();
    edit([] { part().left[0] = 80; });
    const std::string second = now();
    undo();
    CHECK(now() == first);
    redo();
    CHECK(now() == second);

    switchAB();
    CHECK(g_doc.ab == 1 && now() == first);
    switchAB();
    copyAB();
    CHECK(code(g_doc.slot[1].effect) == second);
    undo();
    CHECK(code(g_doc.slot[1].effect) == first);

    selectMod(4);
    CHECK(slot().origin == 4 && slot().file.empty() && now() == code(g_table[4]) && g_doc.part == 0);
    undo();
    CHECK(slot().origin == 1);
}

// B shows dashed behind A: what was never put there by hand must not.
static void compared() {
    reset();
    selectMod(0);
    CHECK(code(g_doc.slot[0].effect) == code(g_doc.slot[1].effect) && g_doc.slot[1].origin == 0);
    undo();
    CHECK(g_doc.slot[0].origin == 1 && g_doc.slot[1].origin == 1);
    switchAB();
    selectMod(3);
    switchAB();
    selectMod(2);
    CHECK(g_doc.slot[0].origin == 2 && g_doc.slot[1].origin == 3);   // asked for: each keeps its own
    reset();
    copyAB();
    selectMod(5);
    CHECK(g_doc.slot[0].origin == 5 && g_doc.slot[1].origin == 1);
}

static void parts() {
    reset();
    const int lead = current().parts[0].delay;   // the first part keeps its own: the mod's effects are shaped by hand
    removePart();
    CHECK(current().parts.size() == 1);   // an effect has at least one
    for (int i = 0; i < 20; i++) addPart();
    CHECK(current().parts.size() == 12 && g_doc.part == 11);
    CHECK(current().parts[1].delay == 70 && current().parts[0].delay == lead);
    g_doc.part = 99;
    part();
    CHECK(g_doc.part == 11);
    g_doc.part = -4;
    part();
    CHECK(g_doc.part == 0);
    for (int i = 0; i < 20; i++) removePart();
    CHECK(current().parts.size() == 1 && g_doc.part == 0);

    current() = Effect().ms(10).then(Effect().ms(20)).then(Effect().ms(30));
    g_doc.part = 1;
    addPart();
    CHECK(current().parts.size() == 4 && g_doc.part == 2 && current().parts[2].ms == 20 && current().parts[3].ms == 30);
    removePart();
    CHECK(current().parts.size() == 3 && current().parts[2].ms == 30);
}

static void shapes() {
    const Effect base = Effect().after(30).ms(100).sides(20, 60);
    const Effect want[] = {
        Effect().after(30).ms(100).sides(20, 60),
        Effect().after(30).ms(100).sides(20, 60).fadeOut(),
        Effect().after(30).ms(100).sides(20, 60).fadeIn(),
        Effect().after(30).ms(100).sides(20, 60).swell(),
        Effect().after(30).ms(100).both(60).sweepRight(),
        Effect().after(30).ms(100).both(60).sweepLeft(),
    };
    for (int i = 0; i < 6; i++) {
        reset();
        current() = base;
        shape(i);
        CHECK(now() == code(want[i]));
    }

    reset();
    current() = base.fadeOut();
    shape(0);
    CHECK(now() == code(base));   // flat takes a gradient away

    reset();
    current() = Effect().ms(1).then(base).then(Effect().ms(3));
    g_doc.part = 1;
    shape(3);
    CHECK(current().parts.size() == 4 && current().parts[0].ms == 1 && current().parts[3].ms == 3 && current().parts[1].delay == 30);

    // Swell splits a part: it stops where Add does.
    reset();
    for (int i = 0; i < 10; i++) addPart();
    shape(3);
    CHECK(current().parts.size() == 12);
    const std::string full = now();
    for (int i = 0; i < 30; i++) shape(3);
    CHECK(now() == full);
    Effect back;
    CHECK(parse(now(), back));
}

static void files() {
    const std::wstring dir = scratch(L"library");
    g_library = dir;
    const std::wstring good = dir + L"\\good.vibe", bad = dir + L"\\bad.vibe", big = dir + L"\\big.vibe", long_ = dir + L"\\long.vibe";
    const Effect e = Effect().ms(120).both(40).fadeOut();
    put(good, "\xEF\xBB\xBF" + code(e) + "\r\n\r\n");
    put(bad, "not an effect\r\n");
    put(big, code(e) + std::string((1 << 20) + 1, ' '));
    put(long_, code(e) + std::string(5000, ' ') + ";");

    reset();
    openPath(good);
    CHECK(now() == code(e) && slot().file == good && slot().origin == -1 && !modified(slot()) && slotName(slot()) == L"good");
    const std::string kept = now();
    for (const std::wstring& path : {bad, big, long_, dir + L"\\missing.vibe", std::wstring(dir)}) {
        g_message = Text::Count;
        openPath(path);
        CHECK(g_message == Text::BadFile && g_warn && now() == kept && slot().file == good);
    }

    edit([] { part().ms = 200; });
    CHECK(modified(slot()));
    save();   // the file it came from: no dialog
    CHECK(g_message == Text::Saved && !g_warn && !modified(slot()) && get(good) == now() + "\r\n" && !there(good + L".new"));
    undo();
    CHECK(modified(slot()));   // the file still holds the later one

    const std::string before = get(good);
    SetFileAttributesW(good.c_str(), FILE_ATTRIBUTE_READONLY);
    save();
    CHECK(g_message == Text::SaveFailed && g_warn && get(good) == before && !there(good + L".new"));
    SetFileAttributesW(good.c_str(), FILE_ATTRIBUTE_NORMAL);

    put(dir + L"\\notes.txt", "x");
    put(dir + L"\\another.vibe", "Effect()");
    listFiles();
    CHECK((g_files == std::vector<std::wstring>{L"another.vibe", L"bad.vibe", L"big.vibe", L"good.vibe", L"long.vibe"}));
    g_library = dir + L"\\none";
    listFiles();
    CHECK(g_files.empty());
    g_library = dir;
}

static void deleted() {
    reset();
    const std::wstring dir = scratch(L"deleted"), path = dir + L"\\gone.vibe";
    g_library = dir;
    put(path, "Effect().ms(64).both(30)\r\n");
    openPath(path);
    copyAB();
    const std::string held = now();
    DeleteFileW(path.c_str());
    forget(path);
    CHECK(g_files.empty());
    for (const Slot& s : g_doc.slot) CHECK(s.file.empty() && code(s.effect) == held && slotName(s) == tr(Text::Untitled));

    // One saved from a mod effect goes back to being that effect, changed.
    reset();
    edit([] { part().ms = 99; });
    slot().file = path;
    forget(path);
    CHECK(slot().file.empty() && slotName(slot()) == modName(1) && modified(slot()));
    CHECK(g_doc.slot[1].origin == 1);

    reset();
    recycle();   // nothing to delete
    CHECK(slot().origin == 1);
}

static void table() {
    const std::wstring repo = scratch(L"repo");
    CreateDirectoryW((repo + L"\\src").c_str(), nullptr);
    CreateDirectoryW((repo + L"\\src\\shared").c_str(), nullptr);
    const std::wstring source = repo + L"\\src\\shared\\rumble.cpp";
    const std::string real = get(L"..\\..\\src\\shared\\rumble.cpp");
    SetFileAttributesW(source.c_str(), FILE_ATTRIBUTE_NORMAL);
    put(source, real);

    g_repo.clear();
    loadTable();
    for (int i = 0; i < kMods; i++) CHECK(code(g_table[i]) == code(vp::rumble::effect(kMod[i].pulse)));
    reset();
    askApply();
    CHECK(g_over == Over::None && g_message == Text::NoSource && g_warn);

    g_repo = repo;
    loadTable();
    for (int i = 0; i < kMods; i++) CHECK(code(g_table[i]) == code(vp::rumble::effect(kMod[i].pulse)));
    reset();
    slot().origin = 5;
    askApply();
    CHECK(g_over == Over::Pick && g_target == 5);
    reset();
    slot().origin = -1;
    askApply();
    CHECK(g_over == Over::Pick && g_target == 0);

    reset();
    edit([] { part().ms = 222; });
    g_target = 2;
    applyToMod();
    CHECK(g_message == Text::Applied && slot().origin == 2 && code(g_table[2]) == now() && !modified(slot()));
    Effect read;
    CHECK(readTable(get(source), "Back", read) && code(read) == now() && !there(source + L".new"));
    CHECK(code(g_table[0]) == code(vp::rumble::effect(vp::rumble::Pulse::Move)));

    // A source that cannot be written is left as it was.
    const std::string before = get(source);
    SetFileAttributesW(source.c_str(), FILE_ATTRIBUTE_READONLY);
    edit([] { part().ms = 333; });
    applyToMod();
    CHECK(g_message == Text::ApplyFailed && g_warn && get(source) == before && !there(source + L".new"));
    SetFileAttributesW(source.c_str(), FILE_ATTRIBUTE_NORMAL);

    // A table that no longer has the line is not guessed at.
    put(source, "nothing here");
    applyToMod();
    CHECK(g_message == Text::ApplyFailed && get(source) == "nothing here");
    loadTable();
    for (int i = 0; i < kMods; i++) CHECK(code(g_table[i]) == code(vp::rumble::effect(kMod[i].pulse)));
    DeleteFileW(source.c_str());
    applyToMod();
    CHECK(g_message == Text::ApplyFailed && !there(source));
    g_repo.clear();
}

static void settings() {
    findFolders();
    CHECK(g_settings.rfind(L"\\VicePatch\\Voltz\\settings.ini") == g_settings.size() - 29);
    CHECK(g_library.rfind(L"\\Voltz") == g_library.size() - 6);
    CHECK(there(g_repo + L"\\src\\shared\\rumble.cpp"));   // found from the test's own exe
    g_repo.clear();

    g_settings = scratch(L"settings") + L"\\settings.ini";
    g_library = scratch(L"library");
    wchar_t locale[LOCALE_NAME_MAX_LENGTH] = L"";
    GetUserDefaultLocaleName(locale, LOCALE_NAME_MAX_LENGTH);
    loadSettings();
    CHECK(g_lang == languageFor(locale));   // nothing chosen yet: Windows's
    for (int i = 0; i < kLanguageCount; i++) {
        g_lang = i;
        saveSettings();
        g_lang = (i + 1) % kLanguageCount;
        loadSettings();
        CHECK(g_lang == i);
    }
    g_lang = 0;
}

static void playing() {
    reset();
    g_pad = Pad::None;
    play();
    CHECK(g_message == Text::NoPad && g_warn && g_playEnd == 0);

    // With a pad, on an effect of no strength: the player runs its course and writes nothing to the motors.
    reset();
    current() = Effect().ms(60).then(Effect().after(20).ms(40)).repeat(2, 30);
    g_pad = Pad::Xbox;
    play();
    CHECK(g_playEnd - g_playStart == static_cast<ULONGLONG>(vp::rumble::length(current())));
    CHECK(current().priority == 0);   // the program's priority is the play's alone
    stop();
    CHECK(g_playEnd == 0);
    vp::rumble::finish();
    g_pad = Pad::None;
}

static void waiting() {
    reset();
    g_pad = Pad::None;
    g_waits = false;
    play();
    CHECK(g_message == Text::NoPad && !g_countUntil);   // at once

    reset();
    g_waits = true;
    g_wait = 3;
    const ULONGLONG before = GetTickCount64();
    play();
    CHECK(g_countUntil >= before + 3000 && g_countUntil <= GetTickCount64() + 3000);
    CHECK(g_message == Text::Count && !g_playEnd);   // the pad is not asked for yet
    tick(g_countUntil - 1);
    CHECK(g_countUntil && g_message == Text::Count);
    tick(g_countUntil);
    CHECK(!g_countUntil && g_message == Text::NoPad);

    reset();
    play();
    stop();
    CHECK(!g_countUntil);
    tick(GetTickCount64() + 60000);
    CHECK(g_message == Text::Count);   // Stop called it off

    reset();
    play();
    g_countUntil -= 2000;
    play();
    CHECK(g_countUntil > GetTickCount64() + 2000);   // the count starts over
    playNow();
    CHECK(!g_countUntil && g_message == Text::NoPad);

    // What plays is what is on screen when the time comes.
    reset();
    g_pad = Pad::Xbox;
    current() = Effect().ms(40);   // of no strength: no motor runs
    play();
    CHECK(!g_playEnd);
    current() = Effect().ms(90);
    tick(g_countUntil);
    CHECK(g_playEnd - g_playStart == 90);
    stop();
    vp::rumble::finish();
    g_pad = Pad::None;

    const struct { ULONGLONG left; int shown; } counts[] = {{10000, 10}, {3000, 3}, {2001, 3}, {2000, 2}, {1, 1}};
    for (const auto& one : counts) {
        g_countUntil = 100000 + one.left;
        CHECK(secondsLeft(100000) == one.shown);
    }
    g_countUntil = 5;
    CHECK(secondsLeft(5) == 0 && secondsLeft(9) == 0);
    g_countUntil = 0;
    CHECK(secondsLeft(0) == 0);

    g_settings = scratch(L"wait") + L"\\settings.ini";
    loadSettings();
    CHECK(!g_waits && g_wait == 5);   // nothing chosen: no wait, and five seconds when it is turned on
    for (int seconds : {1, 3, 10, kMostWait}) {
        g_waits = true;
        g_wait = seconds;
        saveSettings();
        g_waits = false;
        g_wait = -1;
        loadSettings();
        CHECK(g_waits && g_wait == seconds);
    }
    for (const wchar_t* junk : {L"0", L"61", L"-3", L"abc", L"99999999999"}) {
        WritePrivateProfileStringW(L"app", L"wait", junk, g_settings.c_str());
        WritePrivateProfileStringW(L"app", L"waits", junk, g_settings.c_str());
        loadSettings();
        CHECK(!g_waits && g_wait >= 1 && g_wait <= kMostWait);
    }
    g_waits = false;
    g_wait = 5;
}

static void looping() {
    reset();
    g_waits = false;
    g_loop = true;
    g_loopGap = 2;
    g_pad = Pad::Xbox;
    current() = Effect().ms(40);   // of no strength: no motor runs
    // Puts the play's end at a time of the test's, and says whether a tick then starts another.
    const ULONGLONG end = 1000000;
    auto plays = [&](ULONGLONG at) {
        g_playStart = 0;
        g_playEnd = end;
        tick(at);
        return g_playStart != 0;
    };
    play();
    CHECK(g_looping && g_playEnd - g_playStart == 40);
    CHECK(!plays(end) && !plays(end + 1999) && plays(end + 2000) && g_looping);
    g_loopGap = 5;
    CHECK(!plays(end + 2000));   // a change to the pause is heeded at once
    g_loopGap = 0;
    CHECK(plays(end));

    // What the pause shows.
    g_loopGap = 3;
    g_playEnd = end;
    CHECK(secondsToNext(end - 1) == 0);   // while it plays
    CHECK(secondsToNext(end) == 3 && secondsToNext(end + 1) == 3 && secondsToNext(end + 1000) == 2 && secondsToNext(end + 3000) == 0);

    stop();
    CHECK(!g_looping && !plays(end + 60000) && secondsToNext(end) == 0);

    play();
    g_loop = false;   // turned off in the middle
    CHECK(!plays(end + 60000) && !g_looping);
    play();
    CHECK(!g_looping && !plays(end + 60000));   // a single play

    // The pad goes away: the loop ends, and says why.
    g_loop = true;
    play();
    g_pad = Pad::None;
    g_message = Text::Count;
    tick(g_playEnd + 60000);
    CHECK(g_message == Text::NoPad && !g_looping);

    // The wait is before the first play alone.
    g_pad = Pad::Xbox;
    g_waits = true;
    g_wait = 3;
    g_loopGap = 1;
    play();
    CHECK(g_countUntil && !g_looping);
    tick(g_countUntil);
    CHECK(!g_countUntil && g_looping && g_playEnd);
    CHECK(plays(end + 1000) && !g_countUntil);
    stop();
    vp::rumble::finish();
    g_pad = Pad::None;
    g_waits = false;

    g_settings = scratch(L"loop") + L"\\settings.ini";
    loadSettings();
    CHECK(!g_loop && g_loopGap == 1);
    for (int gap : {0, 1, 7, kMostGap}) {
        g_loop = true;
        g_loopGap = gap;
        saveSettings();
        g_loop = false;
        g_loopGap = -1;
        loadSettings();
        CHECK(g_loop && g_loopGap == gap);
    }
    for (const wchar_t* junk : {L"61", L"-3", L"abc", L""}) {
        WritePrivateProfileStringW(L"app", L"gap", junk, g_settings.c_str());
        WritePrivateProfileStringW(L"app", L"loop", junk, g_settings.c_str());
        loadSettings();
        CHECK(!g_loop && g_loopGap >= 0 && g_loopGap <= kMostGap);
    }
    g_loop = false;
    g_loopGap = 1;
}

static void pasting() {
    reset();
    edit([] { part().ms = 123; });
    copyLine();
    CHECK(g_message == Text::Copied && clipboard() == line(current()));
    const std::string copied = now();
    reset();
    paste();
    CHECK(now() == copied && g_doc.part == 0);
    undo();
    CHECK(now() == code(g_table[1]));

    const std::wstring huge = L"Effect()" + std::wstring(8000, L' ') + L".ms(5)";
    for (const wchar_t* text : {L"rm -rf", L"Effect().ms(35) \u00e9", static_cast<const wchar_t*>(nullptr), huge.c_str()}) {
        reset();
        clipboard(text);
        paste();
        CHECK(g_message == Text::BadLine && g_warn && now() == code(g_table[1]) && !g_history.canUndo(g_doc));
    }
}

int main() {
    const bool isolated = ownClipboard();
    g_window = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    CHECK(g_window != nullptr);
    g_lang = 0;
    loadTable();

    names();
    editing();
    compared();
    parts();
    shapes();
    files();
    deleted();
    table();
    settings();
    playing();
    waiting();
    looping();
    if (isolated) pasting();
    else std::printf("actions_test: clipboard not checked (no window station of its own here)\n");
    return done("actions_test");
}
