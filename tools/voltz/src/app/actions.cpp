// The program's state and what each command does to it.
#include "app/state.h"
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <cstring>
#include "core/codec.h"
#include "input/pads.h"

namespace vp::voltz {
const Modded kMod[kMods] = {{"Move", Pulse::Move}, {"Confirm", Pulse::Confirm}, {"Back", Pulse::Back}, {"Left", Pulse::Left},
                            {"Right", Pulse::Right}, {"Notice", Pulse::Notice}, {"Done", Pulse::Done}, {"Failed", Pulse::Failed}};
HWND g_window;
Doc g_doc;
History g_history;
int g_lang, g_focus, g_fileScroll, g_propScroll, g_target, g_menu = -1;
unsigned g_closed;
bool g_active = true;
int g_caption;
Effect g_table[kMods];
std::vector<std::wstring> g_files;
std::wstring g_repo, g_library, g_settings;
Over g_over = Over::None;
Text g_message = Text::Count;
bool g_warn;
ULONGLONG g_messageUntil, g_playStart, g_playEnd;
bool g_waits;
int g_wait = 5;
ULONGLONG g_countUntil;
bool g_loop, g_looping;
int g_loopGap = 1;
std::map<std::wstring, std::wstring> g_saved;   // the line each opened or saved file holds

const wchar_t* tr(Text t) { return kLanguages[g_lang].text[static_cast<int>(t)]; }
Slot& slot() { return g_doc.slot[g_doc.ab]; }
Effect& current() { return slot().effect; }
Part& part() {
    g_doc.part = max(0, min(g_doc.part, static_cast<int>(current().parts.size()) - 1));
    return current().parts[g_doc.part];
}
std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }   // effect lines are ASCII
std::wstring line(const Effect& e) { return wide(rumble::code(e)); }
std::wstring modName(int i) { return tr(static_cast<Text>(static_cast<int>(Text::Move) + i)); }
std::wstring slotName(const Slot& s) {
    if (s.file.empty()) return s.origin < 0 ? tr(Text::Untitled) : modName(s.origin);
    std::wstring name = s.file.substr(s.file.find_last_of(L'\\') + 1);
    return name.substr(0, name.find_last_of(L'.'));
}
bool modified(const Slot& s) {
    if (s.file.empty()) return s.origin >= 0 && line(s.effect) != line(g_table[s.origin]);
    return line(s.effect) != g_saved[s.file];
}
std::wstring title() { return (modified(slot()) ? L"\u25CF " : L"") + slotName(slot()) + L" \u2014 Voltz"; }
void repaint() { if (g_window) InvalidateRect(g_window, nullptr, FALSE); }
void say(Text t, bool warn) { g_message = t; g_warn = warn; g_messageUntil = GetTickCount64() + 6000; repaint(); }

bool readFile(const std::wstring& path, std::string& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart < (1 << 20);
    DWORD got = 0;
    if (ok) {
        out.resize(static_cast<size_t>(size.QuadPart));
        ok = out.empty() || (ReadFile(h, &out[0], static_cast<DWORD>(out.size()), &got, nullptr) && got == out.size());
    }
    CloseHandle(h);
    return ok;
}

// Writes beside the file and then takes its place, so that a failure leaves the file as it was.
bool writeFile(const std::wstring& path, const std::string& data) {
    std::wstring temp = path + L".new";
    HANDLE h = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD put = 0;
    bool ok = WriteFile(h, data.data(), static_cast<DWORD>(data.size()), &put, nullptr) && put == data.size();
    CloseHandle(h);
    ok = ok && MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
    if (!ok) DeleteFileW(temp.c_str());
    return ok;
}

bool readEffect(std::string text, Effect& out) {
    if (text.size() >= 3 && !text.compare(0, 3, "\xEF\xBB\xBF")) text.erase(0, 3);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.pop_back();
    return text.size() < 4096 && parse(text, out);
}

std::wstring source() { return g_repo + L"\\src\\shared\\rumble.cpp"; }

void loadTable() {
    std::string text;
    if (!g_repo.empty()) readFile(source(), text);
    for (int i = 0; i < kMods; i++)
        if (!readTable(text, kMod[i].tag, g_table[i])) g_table[i] = rumble::effect(kMod[i].pulse);
}

void listFiles() {
    g_files.clear();
    WIN32_FIND_DATAW found;
    HANDLE h = FindFirstFileW((g_library + L"\\*.vibe").c_str(), &found);
    if (h == INVALID_HANDLE_VALUE) return;
    do g_files.push_back(found.cFileName); while (FindNextFileW(h, &found));
    FindClose(h);
    std::sort(g_files.begin(), g_files.end());
}

void snapshot() { g_history.record(g_doc); }
void undo() { g_history.undo(g_doc); repaint(); }
void redo() { g_history.redo(g_doc); repaint(); }

// The program's plays are of the highest priority, so that a new try always takes the place of the one before.
void playNow() {
    g_countUntil = 0;
    g_looping = false;   // unless this play goes through
    if (g_pad == Pad::None) { say(Text::NoPad, true); return; }
    Effect e = current();
    e.priority = 2;
    rumble::play(e);
    g_playStart = GetTickCount64();
    g_playEnd = g_playStart + rumble::length(e);
    g_looping = g_loop;
    repaint();
}
void stop() {
    g_countUntil = 0;
    g_looping = false;
    Effect still = Effect().ms(1);
    still.priority = 2;
    rumble::play(still);
    g_playEnd = 0;
    repaint();
}
void play() {
    if (!g_waits) { playNow(); return; }
    stop();
    g_countUntil = GetTickCount64() + g_wait * 1000ull;
    repaint();
}
// The pause is counted from the end of the play, so that a change to it is heeded at once.
static ULONGLONG nextPlay() { return g_looping && g_loop ? g_playEnd + g_loopGap * 1000ull : 0; }
static int seconds(ULONGLONG until, ULONGLONG now) { return until > now ? static_cast<int>((until - now + 999) / 1000) : 0; }
void tick(ULONGLONG now) {
    if (!g_loop) g_looping = false;
    if ((g_countUntil && now >= g_countUntil) || (nextPlay() && now >= nextPlay())) playNow();
}
// An effect can be over in 35 ms, too soon for the buttons to be seen to change: they hold for a moment at least.
bool inPlay(ULONGLONG now) {
    constexpr ULONGLONG kLeastShown = 300;
    return g_countUntil || g_looping || (g_playEnd && now < max(g_playEnd, g_playStart + kLeastShown));
}
int secondsLeft(ULONGLONG now) { return seconds(g_countUntil, now); }
int secondsToNext(ULONGLONG now) { return now < g_playEnd ? 0 : seconds(nextPlay(), now); }

bool g_compared;
void switchAB() { g_compared = true; g_doc.ab = 1 - g_doc.ab; repaint(); }
void copyAB() { g_compared = true; edit([] { g_doc.slot[1 - g_doc.ab] = slot(); }); }
void addPart() {
    if (current().parts.size() >= 12) return;
    edit([] {
        Part next = part();
        next.delay = 70;
        current().parts.insert(current().parts.begin() + ++g_doc.part, next);
    });
}
void removePart() {
    if (current().parts.size() < 2) return;
    edit([] { part(); current().parts.erase(current().parts.begin() + g_doc.part); part(); });
}

// Until A and B are compared, both hold what was taken: otherwise what was there at the start would show dashed behind everything.
static void take(const Slot& taken) {
    edit([&] {
        slot() = taken;
        if (!g_compared) g_doc.slot[1 - g_doc.ab] = taken;
        g_doc.part = 0;
    });
}
void selectMod(int i) { take({g_table[i], i, L""}); }

void openPath(const std::wstring& path) {
    std::string text;
    Effect e;
    if (!readFile(path, text) || !readEffect(text, e)) { say(Text::BadFile, true); return; }
    g_saved[path] = line(e);
    take({e, -1, path});
}

std::wstring askPath(bool save) {
    wchar_t path[MAX_PATH] = L"";
    if (save && !slot().file.empty()) wcsncpy(path, slot().file.c_str(), MAX_PATH - 1);
    OPENFILENAMEW of{sizeof of};
    of.hwndOwner = g_window;
    of.lpstrFilter = L"Vibration (*.vibe)\0*.vibe\0";
    of.lpstrFile = path;
    of.nMaxFile = MAX_PATH;
    of.lpstrInitialDir = g_library.c_str();
    of.lpstrDefExt = L"vibe";
    of.Flags = OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    return (save ? GetSaveFileNameW(&of) : GetOpenFileNameW(&of)) ? path : L"";
}

void save(bool askAlways) {
    CreateDirectoryW(g_library.c_str(), nullptr);
    std::wstring path = askAlways || slot().file.empty() ? askPath(true) : slot().file;
    if (path.empty()) return;
    if (!writeFile(path, rumble::code(current()) + "\r\n")) { say(Text::SaveFailed, true); return; }
    slot().file = path;
    g_saved[path] = line(current());
    listFiles();
    say(Text::Saved);
}
void open() {
    std::wstring path = askPath(false);
    if (!path.empty()) openPath(path);
}
// The file is gone: what was taken from it stays on screen, as something not saved.
void forget(const std::wstring& path) {
    for (Slot& s : g_doc.slot)
        if (s.file == path) s.file.clear();
    g_saved.erase(path);
    listFiles();
}

void recycle() {
    if (slot().file.empty()) return;
    std::wstring from = slot().file + L'\0';   // the list ends in a second null
    SHFILEOPSTRUCTW op{};
    op.hwnd = g_window;
    op.wFunc = FO_DELETE;
    op.pFrom = from.c_str();
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT;
    if (SHFileOperationW(&op) == 0) forget(std::wstring(slot().file));
}

void copyLine() {
    std::wstring text = line(current());
    if (!OpenClipboard(g_window)) return;
    EmptyClipboard();
    if (HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t))) {
        std::memcpy(GlobalLock(memory), text.c_str(), (text.size() + 1) * sizeof(wchar_t));
        GlobalUnlock(memory);
        SetClipboardData(CF_UNICODETEXT, memory);
        say(Text::Copied);
    }
    CloseClipboard();
}

void paste() {
    std::string text;
    if (OpenClipboard(g_window)) {
        if (HANDLE memory = GetClipboardData(CF_UNICODETEXT))
            if (auto* from = static_cast<const wchar_t*>(GlobalLock(memory))) {
                for (size_t i = 0, size = GlobalSize(memory) / sizeof(wchar_t); i < size && from[i] && text.size() <= 4096; i++)
                    text += from[i] < 128 ? static_cast<char>(from[i]) : '?';
                GlobalUnlock(memory);
            }
        CloseClipboard();
    }
    Effect e;
    if (text.size() > 4096 || !readEffect(text, e)) { say(Text::BadLine, true); return; }   // cut short, it is not the line
    edit([&] { current() = e; g_doc.part = 0; });
}

void askApply() {
    if (g_repo.empty()) { say(Text::NoSource, true); return; }
    g_target = max(0, slot().origin);
    g_over = Over::Pick;
    g_focus = 0;
    repaint();
}

void applyToMod() {
    std::string text;
    if (!readFile(source(), text) || !writeTable(text, kMod[g_target].tag, current()) || !writeFile(source(), text)) {
        say(Text::ApplyFailed, true);
        return;
    }
    loadTable();
    slot() = {current(), g_target, slot().file};
    say(Text::Applied);
}

void saveSettings() {
    WritePrivateProfileStringW(L"app", L"language", wide(kLanguages[g_lang].code).c_str(), g_settings.c_str());
    WritePrivateProfileStringW(L"app", L"waits", g_waits ? L"1" : L"0", g_settings.c_str());
    WritePrivateProfileStringW(L"app", L"wait", std::to_wstring(g_wait).c_str(), g_settings.c_str());
    WritePrivateProfileStringW(L"app", L"loop", g_loop ? L"1" : L"0", g_settings.c_str());
    WritePrivateProfileStringW(L"app", L"gap", std::to_wstring(g_loopGap).c_str(), g_settings.c_str());
}

void shape(int which) {
    if (which == 3 && current().parts.size() >= 12) return;
    edit([&] {
        Part p = part();
        int l = max(p.left[0], p.left[1]), r = max(p.right[0], p.right[1]), top = max(l, r);
        Effect one;
        one.parts = {p};
        one = one.sides(l, r);
        if (which == 1) one = one.fadeOut();
        if (which == 2) one = one.fadeIn();
        if (which == 3) one = one.swell();   // two parts: up, then down
        if (which == 4) one = one.both(top).sweepRight();
        if (which == 5) one = one.both(top).sweepLeft();
        auto& parts = current().parts;
        parts.erase(parts.begin() + g_doc.part);
        parts.insert(parts.begin() + g_doc.part, one.parts.begin(), one.parts.end());
    });
}

std::wstring folder(int csidl) {
    wchar_t path[MAX_PATH] = L"";
    SHGetFolderPathW(nullptr, csidl, nullptr, 0, path);
    return path;
}

// The repository the program was built in: the nearest folder above it that holds the mod's effect table.
std::wstring findRepo() {
    wchar_t path[MAX_PATH] = L"";
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring at = path;
    for (int i = 0; i < 6; i++) {
        size_t slash = at.find_last_of(L'\\');
        if (slash == std::wstring::npos) break;
        at.resize(slash);
        if (GetFileAttributesW((at + L"\\src\\shared\\rumble.cpp").c_str()) != INVALID_FILE_ATTRIBUTES) return at;
    }
    return L"";
}

void findFolders() {
    std::wstring data = folder(CSIDL_APPDATA) + L"\\VicePatch";
    CreateDirectoryW(data.c_str(), nullptr);
    data += L"\\Voltz";
    CreateDirectoryW(data.c_str(), nullptr);
    g_settings = data + L"\\settings.ini";
    g_library = folder(CSIDL_PERSONAL) + L"\\Voltz";
    g_repo = findRepo();
}

void loadSettings() {
    wchar_t chosen[16] = L"", locale[LOCALE_NAME_MAX_LENGTH] = L"";
    GetPrivateProfileStringW(L"app", L"language", L"", chosen, 16, g_settings.c_str());
    GetUserDefaultLocaleName(locale, LOCALE_NAME_MAX_LENGTH);
    g_lang = languageFor(*chosen ? chosen : locale);
    g_waits = GetPrivateProfileIntW(L"app", L"waits", 0, g_settings.c_str()) == 1;
    const UINT wait = GetPrivateProfileIntW(L"app", L"wait", 5, g_settings.c_str());
    g_wait = wait >= 1 && wait <= kMostWait ? static_cast<int>(wait) : 5;   // the file may hold anything
    g_loop = GetPrivateProfileIntW(L"app", L"loop", 0, g_settings.c_str()) == 1;
    const UINT gap = GetPrivateProfileIntW(L"app", L"gap", 1, g_settings.c_str());
    g_loopGap = gap <= kMostGap ? static_cast<int>(gap) : 1;
}
}  // namespace vp::voltz
