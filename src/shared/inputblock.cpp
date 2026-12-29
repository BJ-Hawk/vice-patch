#include "shared/inputblock.h"
#include <windows.h>
#include <xinput.h>
#include <tlhelp32.h>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include "shared/game.h"
#include "shared/hook.h"
#include "shared/log.h"

namespace {
// The launcher's GameInput reading (the object the game gets a pad's or the keyboard's state from) has one table of 25 entries,
// in the order of Microsoft's public header. The ones used here are:
constexpr int kKeyCount = 14, kKeyState = 15, kGamepadState = 22;
constexpr uintptr_t kCreateImport = 0x06793f10;   // where the supported game build imports GameInputCreate (GameInput.dll, ordinal 1)
struct PadState { uint32_t buttons; float lt, rt, lx, ly, rx, ry; };

using KeyCountFn = uint32_t(__stdcall*)(void*);
using KeyStateFn = uint32_t(__stdcall*)(void*, uint32_t, void*);
using PadFn = bool(__stdcall*)(void*, PadState*);

KeyCountFn g_keyCount;
KeyStateFn g_keyState;
PadFn g_pad;
bool g_installed;
int g_tries;
ULONGLONG g_nextTry;
std::atomic<bool> g_blockOn, g_maskUpOn, g_maskDownOn;
std::atomic<int> g_holds;   // screens and questions that keep all input from the game; release() and set() leave them alone
std::atomic<ULONGLONG> g_beat;   // the loop's last tick: if it stalls, whatever it asked to hide is shown to the game again
constexpr ULONGLONG kStallMs = 250;
bool alive() { return GetTickCount64() - g_beat < kStallMs; }
std::atomic<ULONGLONG> g_keysQuietUntil;   // the keyboard stays blocked a moment after the panel closes
std::atomic<uint32_t> g_inject;            // pad buttons added to what the game reads
std::atomic<uint32_t> g_held;              // pad buttons pressed while blocked, hidden until they are let go

void (*g_onRead)();
std::atomic<uint32_t> g_padCalls, g_padPressed, g_keyCalls, g_keysSeen, g_stateCalls;
std::atomic<uint32_t> g_lastButtons;
std::atomic<uint32_t> g_seenButtons;   // the pad as the game read it, before our changes (see gameRead)
std::atomic<float> g_seenLx, g_seenLy, g_seenRy;
std::atomic<ULONGLONG> g_seenAt;
std::atomic<ULONGLONG> g_tableReadAt;   // when the game last read a pad through the reading table
bool g_engineOn;                        // the game's own pad and key functions are hooked

bool blockOn() { return (g_blockOn || g_holds > 0) && alive(); }
bool maskUp() { return g_maskUpOn && alive(); }
bool maskDown() { return g_maskDownOn && alive(); }
bool keysBlocked() { return blockOn() || GetTickCount64() < g_keysQuietUntil; }

uint32_t __stdcall keyCount(void* self) {
    g_keyCalls++;
    if (!keysBlocked()) return g_keyCount(self);
    g_keysSeen += g_keyCount(self);
    return 0;
}
uint32_t __stdcall keyState(void* self, uint32_t n, void* out) {
    g_stateCalls++;
    if (keysBlocked()) return 0;
    uint32_t got = g_keyState(self, n, out);
    bool up = maskUp(), down = maskDown();
    if (!(up || down) || !out) return got;
    struct Key { uint32_t scan, point; uint8_t vk; bool dead; };   // the launcher's KeyState, 12 bytes
    auto* keys = static_cast<Key*>(out);
    uint32_t kept = 0;
    for (uint32_t i = 0; i < got && i < n; i++)
        {
        uint8_t vk = keys[i].vk;
        if (!((down && (vk == VK_DOWN || vk == 'S')) || (up && (vk == VK_UP || vk == 'W')))) keys[kept++] = keys[i];
    }
    return kept;
}

// A launcher whose table is in a DLL of its own reads the pad and the keys through it only while the game's GameInputCreate is not
// its own, and leaves the mouse to whoever took it. So the import is pointed here while there is something to read or change, and
// given back after (see sync). Null with the launchers whose game reads the table itself.
using CreateFn = HRESULT(__stdcall*)(void**);
CreateFn g_create;          // the launcher's own
uintptr_t* g_createSlot;

// Notes what the game is about to read and changes it as asked. False when there was nothing to change.
bool rewrite(PadState& out) {
    g_seenButtons = out.buttons;
    g_seenLx = out.lx;
    g_seenLy = out.ly;
    g_seenRy = out.ry;
    g_seenAt = GetTickCount64();
    out.buttons |= g_inject;
    uint32_t real = out.buttons;
    g_padCalls++;
    if (real) { g_padPressed++; g_lastButtons = real; }
    uint32_t held = g_held & real;   // a button let go is no longer hidden
    bool block = blockOn();
    if (block) held |= real;       // every button pressed while the panel is up stays hidden until it is let go
    g_held = held;
    bool change = block || held || g_inject || maskUp() || maskDown();
    if (block) out = PadState{};
    else {
        out.buttons = real & ~held;
        if (maskDown()) {
            out.buttons &= ~0x80u;    // the launcher's DOWN bit
            if (out.ly < 0) out.ly = 0;   // sticks are up-positive
        }
        if (maskUp()) {
            out.buttons &= ~0x40u;    // UP
            if (out.ly > 0) out.ly = 0;
        }
    }
    return change;
}

bool __stdcall padState(void* self, PadState* out) {
    bool ok = g_pad(self, out);
    g_tableReadAt = GetTickCount64();
    if (void (*fn)() = g_onRead) fn();
    if (!ok || !out) return ok;
    bool change = rewrite(*out);
    // Asked for by us only (see g_createSlot): "no reading" leaves the launcher with its own when there is nothing to change.
    if (g_createSlot && !change) return false;
    return ok;
}

// Where the game takes its input, whatever it came from: the functions that fill the game's pad object and key tables. A launcher
// may read the devices its own way, and even put its own functions in these ones' place, but it has to leave the result where the
// game looks for it. The reading table is still used where the game reads through it, because the game also reads a pad directly
// before a player has one (the title screen); where it does not, the pad object is changed instead.
constexpr uintptr_t kPadUpdate = 0x007a4150, kKeyboardRead = 0x043a1c30, kKeyTables = 0x09ab17e8, kKeyTable = 0x09ab1ae8;
constexpr uint8_t kEngineHead[12] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53};   // both begin so
struct EnginePad {   // the game's pad object, as far as it is used here
    uint8_t head[0x30];
    uint32_t buttons, before;
    float lx, ly, rx, ry;   // down-positive
    float amount[16];       // 0 and 1 are the triggers, the rest how far each button is pressed
    uint8_t middle[0x45c - 0x88];
    uint8_t there;          // 1 when this object has a pad
    uint8_t tail[0x4a8 - 0x45d];
    uint32_t pressed;       // bit n: button n is down
};
static_assert(offsetof(EnginePad, amount) == 0x48 && offsetof(EnginePad, there) == 0x45c && offsetof(EnginePad, pressed) == 0x4a8,
              "the game's offsets");
struct EngineButton { int n; uint32_t bit; };   // the game's number for a button, and GameInput's bit
constexpr EngineButton kEngineButtons[] = {{2, 0x400}, {3, 0x800}, {4, 0x20},  {5, 0x8},   {6, 0x4},   {7, 0x10},  {8, 0x2},
                                           {9, 0x1000}, {10, 0x2000}, {11, 0x1}, {12, 0x40}, {13, 0x200}, {14, 0x80}, {15, 0x100}};

using EnginePadFn = void(__fastcall*)(EnginePad*);
using EngineKeysFn = void(__fastcall*)();
EnginePadFn g_enginePad;
EngineKeysFn g_engineKeys;

void __fastcall enginePad(EnginePad* pad) {
    g_enginePad(pad);
    // A reading that came through the table has been seen and changed there already.
    if (pad->there != 1 || GetTickCount64() - g_tableReadAt < 500) return;
    PadState s{0, pad->amount[0], pad->amount[1], pad->lx, -pad->ly, pad->rx, -pad->ry};
    for (const EngineButton& b : kEngineButtons) if (pad->pressed & (1u << b.n)) s.buttons |= b.bit;
    if (void (*fn)() = g_onRead) fn();
    if (!rewrite(s)) return;
    for (const EngineButton& b : kEngineButtons) {
        bool on = (s.buttons & b.bit) != 0;
        if (on == ((pad->pressed & (1u << b.n)) != 0)) continue;
        pad->pressed ^= 1u << b.n;
        pad->amount[b.n] = on ? 1.0f : 0.0f;
    }
    pad->buttons = pad->pressed;
    pad->amount[0] = s.lt;
    pad->amount[1] = s.rt;
    pad->lx = s.lx;
    pad->ly = -s.ly;
    pad->rx = s.rx;
    pad->ry = -s.ry;
}

void __fastcall engineKeys() {
    g_engineKeys();
    uintptr_t base = game::base();
    auto* down = reinterpret_cast<uint8_t*>(base + kKeyTables) + 256 * (*reinterpret_cast<uint32_t*>(base + kKeyTable) & 1);
    if (keysBlocked()) { memset(down, 0, 256); return; }
    if (maskUp()) down[VK_UP] = down['W'] = 0;
    if (maskDown()) down[VK_DOWN] = down['S'] = 0;
}

struct Range { uintptr_t from, to; };

// The reading table has a fixed shape: unused kinds all point at one function, in runs, around the three used entries.
// The used entries may be swapped by another mod, so they need only be executable
// code somewhere, not inside the host image.
bool execMem(uintptr_t a) {
    MEMORY_BASIC_INFORMATION mbi;
    return VirtualQuery(reinterpret_cast<void*>(a), &mbi, sizeof mbi) && mbi.State == MEM_COMMIT &&
           (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
}
bool looksLikeReadingTable(const uintptr_t* p, const std::vector<Range>& code) {
    auto inCode = [&](uintptr_t a) { for (const Range& r : code) if (a >= r.from && a < r.to) return true; return false; };
    uintptr_t none = p[7];
    if (!inCode(none)) return false;
    for (int i = 7; i <= 13; i++) if (p[i] != none) return false;
    for (int i = 16; i <= 21; i++) if (p[i] != none) return false;
    if (p[23] != none || p[24] != none) return false;
    for (int i : {0, 3, kKeyCount, kKeyState, kGamepadState}) if (p[i] == none || !(inCode(p[i]) || execMem(p[i]))) return false;
    return p[kKeyCount] != p[kKeyState] && p[kKeyState] != p[kGamepadState];
}

bool readable(const MEMORY_BASIC_INFORMATION& mbi) { return mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)); }

// Adds the tables found in [from, to), reading only the pages that can be read.
void scan(uintptr_t from, uintptr_t to, const std::vector<Range>& code, std::vector<uintptr_t*>& found) {
    MEMORY_BASIC_INFORMATION mbi;
    uintptr_t start = from;
    for (uintptr_t at = from; at < to;) {
        bool ok = VirtualQuery(reinterpret_cast<void*>(at), &mbi, sizeof mbi) && readable(mbi);
        uintptr_t next = ok ? reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize : at;
        if (ok && next < to) { at = next; continue; }   // the readable run goes on
        uintptr_t end = ok ? to : at;
        for (uintptr_t a = (start + 7) & ~uintptr_t(7); a + 25 * 8 <= end; a += 8)
            if (looksLikeReadingTable(reinterpret_cast<const uintptr_t*>(a), code)) found.push_back(reinterpret_cast<uintptr_t*>(a));
        if (ok) break;
        start = at = (at & ~uintptr_t(0xFFF)) + 0x1000;   // past the page that cannot be read
    }
}

void tablesIn(uintptr_t base, std::vector<uintptr_t*>& found, bool logRanges) {
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    auto sec = IMAGE_FIRST_SECTION(nt);
    std::vector<Range> code, data;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        Range r{base + sec[i].VirtualAddress, base + sec[i].VirtualAddress + sec[i].Misc.VirtualSize};
        if (sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) code.push_back(r);
        else if (sec[i].Characteristics & IMAGE_SCN_MEM_READ) data.push_back(r);
    }
    if (logRanges) {
        vp::log("inputblock: %zu code and %zu data ranges in the host image", code.size(), data.size());
        for (const Range& r : data) vp::log("inputblock:   data %p-%p", reinterpret_cast<void*>(r.from), reinterpret_cast<void*>(r.to));
    }
    for (const Range& r : data) scan(r.from, r.to, code, found);
}

// The table is in the host image with most launchers. One that keeps the game's image apart from its own code has it in a DLL of
// its own, so when the host has none the other modules are searched, Windows' own left out.
uintptr_t* findReadingTable() {
    auto host = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    static bool rangesLogged;
    std::vector<uintptr_t*> found;
    tablesIn(host, found, !rangesLogged);
    rangesLogged = true;
    vp::log("inputblock: %zu candidate reading tables in the host image", found.size());
    if (found.empty()) {
        wchar_t windows[MAX_PATH];
        UINT wl = GetWindowsDirectoryW(windows, MAX_PATH);
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, GetCurrentProcessId());
        if (snap != INVALID_HANDLE_VALUE) {
            MODULEENTRY32W m = {sizeof m};
            for (BOOL ok = Module32FirstW(snap, &m); ok; ok = Module32NextW(snap, &m)) {
                auto base = reinterpret_cast<uintptr_t>(m.modBaseAddr);
                if (base != host && (!wl || _wcsnicmp(m.szExePath, windows, wl) != 0)) tablesIn(base, found, false);
            }
            CloseHandle(snap);
        }
        vp::log("inputblock: %zu candidate reading tables in the other modules", found.size());
    }
    return found.size() == 1 ? found[0] : nullptr;
}

uintptr_t allocationOf(uintptr_t a) {
    MEMORY_BASIC_INFORMATION mbi;
    return VirtualQuery(reinterpret_cast<void*>(a), &mbi, sizeof mbi) ? reinterpret_cast<uintptr_t>(mbi.AllocationBase) : 0;
}

// Keeps the game's import of GameInputCreate to ask through, when the table is in another module and the import is that module's own.
// The image such a launcher makes of the game can leave this import out of the list Windows reads, so its place is known like the
// game's other addresses; what is there has to point into the table's module, or nothing is taken.
void findCreate(const uintptr_t* table) {
    auto at = reinterpret_cast<uintptr_t>(table);
    auto host = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if (allocationOf(at) == allocationOf(host)) return;
    auto slot = reinterpret_cast<uintptr_t*>(host + kCreateImport);
    MEMORY_BASIC_INFORMATION mbi;
    bool there = VirtualQuery(slot, &mbi, sizeof mbi) && readable(mbi);
    if (!there || !*slot || allocationOf(*slot) != allocationOf(at)) {
        vp::log("inputblock: GameInputCreate cannot be taken (%p holds %p, table %p), the pad will not be reached through the table",
                static_cast<void*>(slot), reinterpret_cast<void*>(there ? *slot : 0), static_cast<const void*>(table));
        return;
    }
    g_create = reinterpret_cast<CreateFn>(*slot);
    g_createSlot = slot;
    vp::log("inputblock: the pad is asked for through GameInputCreate while needed");
}

// The game's own two functions, or whatever a launcher or a mod put in their place: hooked as they are, or behind that jump.
bool hookEngine() {
    uintptr_t base = game::base();
    if (!base || !vp::hook::installOrChain(base + kPadUpdate, kEngineHead, sizeof kEngineHead, reinterpret_cast<void*>(&enginePad),
                                           reinterpret_cast<void**>(&g_enginePad)))
        return false;
    bool keys = vp::hook::installOrChain(base + kKeyboardRead, kEngineHead, sizeof kEngineHead, reinterpret_cast<void*>(&engineKeys),
                                         reinterpret_cast<void**>(&g_engineKeys));
    vp::log("inputblock: installed on the game's own pad%s", keys ? " and keys" : ", the keys not found");
    return true;
}

bool swap(uintptr_t* slot, void* mine, void** original) {
    DWORD old;
    if (!VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old)) return false;
    *original = reinterpret_cast<void*>(*slot);
    *slot = reinterpret_cast<uintptr_t>(mine);
    VirtualProtect(slot, sizeof *slot, old, &old);
    return true;
}
}  // namespace

namespace vp::inputblock {
void install(bool keepTrying) {
    if (g_installed || g_tries >= (keepTrying ? 15 : 3) || GetTickCount64() < g_nextTry) return;
    g_nextTry = GetTickCount64() + 2000;
    g_tries++;
    if (!g_engineOn) g_engineOn = hookEngine();
    uintptr_t* t = findReadingTable();
    if (!t) {
        log("inputblock: no reading table (attempt %d): %s", g_tries,
            g_engineOn ? "the game's own pad is used" : "the game's buttons will still reach it behind our panels");
        return;
    }
    bool ok = swap(&t[kKeyCount], reinterpret_cast<void*>(&keyCount), reinterpret_cast<void**>(&g_keyCount)) &&
              swap(&t[kKeyState], reinterpret_cast<void*>(&keyState), reinterpret_cast<void**>(&g_keyState)) &&
              swap(&t[kGamepadState], reinterpret_cast<void*>(&padState), reinterpret_cast<void**>(&g_pad));
    g_installed = ok;
    if (ok) findCreate(t);
    log("inputblock: %s", ok ? "installed" : "the table could not be written");
}

void report() {
    log("inputblock: in the last second the game read the pad %u times (%u with a button down, last %08x) and the keyboard %u times (%u key reads, %u keys hidden)",
        g_padCalls.exchange(0), g_padPressed.exchange(0), g_lastButtons.load(), g_keyCalls.exchange(0), g_stateCalls.exchange(0), g_keysSeen.exchange(0));
}

namespace {
HRESULT __stdcall create(void** out) { return g_create(out); }
}  // namespace

bool canPress() { return g_installed; }

void sync(bool reading) {
    if (!g_createSlot) return;
    bool wanted = reading || g_blockOn || g_holds > 0 || g_inject || g_held || g_maskUpOn || g_maskDownOn || GetTickCount64() < g_keysQuietUntil;
    auto mine = reinterpret_cast<uintptr_t>(&create), theirs = reinterpret_cast<uintptr_t>(g_create);
    uintptr_t from = wanted ? theirs : mine, to = wanted ? mine : theirs;
    DWORD old;
    // Only over what we know: a mod that took the import after us keeps it.
    if (*g_createSlot != from || !VirtualProtect(g_createSlot, sizeof *g_createSlot, PAGE_READWRITE, &old)) return;
    InterlockedCompareExchangePointer(reinterpret_cast<void**>(g_createSlot), reinterpret_cast<void*>(to), reinterpret_cast<void*>(from));
    VirtualProtect(g_createSlot, sizeof *g_createSlot, old, &old);
}

bool gameRead(uint32_t& buttons, float& lx, float& ly) {
    if (GetTickCount64() - g_seenAt > 500) return false;
    buttons = g_seenButtons;
    lx = g_seenLx;
    ly = g_seenLy;
    return true;
}

float gameRightY() { return GetTickCount64() - g_seenAt > 500 ? 0.0f : g_seenRy.load(); }

void onGameRead(void (*fn)()) { g_onRead = fn; }

void press(unsigned buttons) { g_inject = buttons; }

namespace {
HHOOK g_msgHook;
// Escape also reaches the game as a window message, which the input table above does not cover: while a panel of ours has the
// input, the message is turned into a null one before the window sees it (the panel reads the key itself).
LRESULT CALLBACK dropEscape(int code, WPARAM wParam, LPARAM lParam) {
    MSG* m = reinterpret_cast<MSG*>(lParam);
    if (code >= 0 && wParam == PM_REMOVE && keysBlocked()) {
        bool esc = false;
        if (m->message == WM_KEYDOWN || m->message == WM_KEYUP || m->message == WM_SYSKEYDOWN || m->message == WM_SYSKEYUP) esc = m->wParam == VK_ESCAPE;
        else if (m->message == WM_INPUT) {   // the launcher reads the keyboard from raw input
            RAWINPUT in;
            UINT size = sizeof in;
            esc = GetRawInputData(reinterpret_cast<HRAWINPUT>(m->lParam), RID_INPUT, &in, &size, sizeof(RAWINPUTHEADER)) != (UINT)-1 &&
                  in.header.dwType == RIM_TYPEKEYBOARD && in.data.keyboard.VKey == VK_ESCAPE;
        }
        if (esc) m->message = WM_NULL;
    }
    return CallNextHookEx(g_msgHook, code, wParam, lParam);
}
}  // namespace

namespace {
SHORT (WINAPI* g_asyncKey)(int);
SHORT WINAPI asyncKey(int vk) { return vk == VK_ESCAPE && keysBlocked() ? 0 : g_asyncKey(vk); }

DWORD (WINAPI* g_xinput)(DWORD, XINPUT_STATE*);
WORD g_xHeld;   // like g_held, for the pad as XInput gives it
// An Xbox pad is also read straight through XInput: the same hiding as padState's, so the game sees nothing of it while a panel is up.
DWORD WINAPI xinputState(DWORD index, XINPUT_STATE* out) {
    DWORD r = g_xinput(index, out);
    if (r != ERROR_SUCCESS || !out) return r;
    WORD real = out->Gamepad.wButtons;
    WORD held = g_xHeld & real;
    bool block = blockOn();
    if (block) held |= real;
    g_xHeld = held;
    if (block) {
        XINPUT_GAMEPAD zero{};
        out->Gamepad = zero;
    } else {
        out->Gamepad.wButtons = real & ~held;
        if (maskDown()) { out->Gamepad.wButtons &= ~XINPUT_GAMEPAD_DPAD_DOWN; if (out->Gamepad.sThumbLY < 0) out->Gamepad.sThumbLY = 0; }
        if (maskUp()) { out->Gamepad.wButtons &= ~XINPUT_GAMEPAD_DPAD_UP; if (out->Gamepad.sThumbLY > 0) out->Gamepad.sThumbLY = 0; }
    }
    return r;
}

// Points the host's import of `real` at `mine` (only the host's own calls: this DLL's are not touched).
bool hookImport(void* real, void* mine) {
    if (!real) return false;
    auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return false;
    bool done = false;
    for (auto d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name; d++) {
        auto thunk = reinterpret_cast<uintptr_t*>(base + d->FirstThunk);
        for (; *thunk; thunk++) {
            DWORD old;
            if (*thunk != reinterpret_cast<uintptr_t>(real) || !VirtualProtect(thunk, sizeof *thunk, PAGE_READWRITE, &old)) continue;
            *thunk = reinterpret_cast<uintptr_t>(mine);
            VirtualProtect(thunk, sizeof *thunk, old, &old);
            done = true;
        }
    }
    return done;
}

// The launcher's own SDL reading of a pad (it imports these two): the same hiding again, button by button.
bool (*g_sdlButton)(void*, int);
int16_t (*g_sdlAxis)(void*, int);
uint64_t g_sdlHeld;   // bit n: button n was pressed while a panel was up and has not been let go
bool sdlButton(void* pad, int button) {
    bool real = g_sdlButton(pad, button);
    if (button < 0 || button > 63) return real;
    uint64_t bit = 1ULL << button;
    if (blockOn()) {
        if (real) { g_sdlHeld |= bit; }
        return false;
    }
    if (!real) g_sdlHeld &= ~bit;
    return real && !(g_sdlHeld & bit);
}
int16_t sdlAxis(void* pad, int axis) { return blockOn() ? 0 : g_sdlAxis(pad, axis); }

bool hookSdl() {
    HMODULE m = GetModuleHandleW(L"SDL3.dll");
    if (!m) return false;
    g_sdlButton = reinterpret_cast<decltype(g_sdlButton)>(GetProcAddress(m, "SDL_GetGamepadButton"));
    g_sdlAxis = reinterpret_cast<decltype(g_sdlAxis)>(GetProcAddress(m, "SDL_GetGamepadAxis"));
    bool b = hookImport(reinterpret_cast<void*>(g_sdlButton), reinterpret_cast<void*>(&sdlButton));
    return hookImport(reinterpret_cast<void*>(g_sdlAxis), reinterpret_cast<void*>(&sdlAxis)) || b;
}

bool hookAsyncKey() {
    void* real = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetAsyncKeyState"));
    g_asyncKey = reinterpret_cast<SHORT (WINAPI*)(int)>(real);
    return hookImport(real, reinterpret_cast<void*>(&asyncKey));
}

bool hookXInput() {
    HMODULE m = GetModuleHandleW(L"xinput1_4.dll");
    void* real = m ? reinterpret_cast<void*>(GetProcAddress(m, "XInputGetState")) : nullptr;
    g_xinput = reinterpret_cast<decltype(g_xinput)>(real);
    return hookImport(real, reinterpret_cast<void*>(&xinputState));
}
}  // namespace

void guardWindow(HWND window) {
    if (g_msgHook || !window) return;
    log("inputblock: Escape polling %s", hookAsyncKey() ? "guarded" : "not found in the host's imports");
    log("inputblock: SDL %s", hookSdl() ? "guarded" : "not found in the host's imports");
    log("inputblock: XInput %s", hookXInput() ? "guarded" : "not found in the host's imports");
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&dropEscape), &self);
    g_msgHook = SetWindowsHookExW(WH_GETMESSAGE, dropEscape, self, GetWindowThreadProcessId(window, nullptr));
    log("inputblock: Escape guard %s", g_msgHook ? "set" : "could not be set");
}


void maskMove(bool up, bool down) { g_maskUpOn = up; g_maskDownOn = down; }

void heartbeat() { g_beat = GetTickCount64(); }

void hold(bool on) {
    if (on) g_holds++;
    else if (g_holds > 0 && --g_holds == 0) g_keysQuietUntil = GetTickCount64() + 300;
}

void release() {
    g_blockOn = false;
    g_maskUpOn = g_maskDownOn = false;
    g_held = 0;
    g_keysQuietUntil = 0;
}

void set(bool on) {
    if (g_blockOn && !on) g_keysQuietUntil = GetTickCount64() + 300;
    g_blockOn = on;
}
}  // namespace vp::inputblock
