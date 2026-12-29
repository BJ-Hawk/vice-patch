// What the game gets to see while the mod holds its input (src/shared/inputblock.cpp): the launcher's GameInput reading, XInput and SDL,
// each fed by a stand-in instead of a real device.
#include <windows.h>
#include <tlhelp32.h>
#include <string>
#include <vector>

// The search for the reading table sees made-up modules: a host, and the others the process would list.
struct FakeModule { BYTE* base; std::wstring path; };
static BYTE* g_host;
static std::vector<FakeModule> g_modules;
static size_t g_next;
// Where the supported build imports GameInputCreate, written out rather than taken from the code, so that a changed constant is noticed.
static const size_t kGameImportsCreateAt = 0x06793f10;
static HMODULE WINAPI fakeHandle(LPCWSTR name) { return name ? ::GetModuleHandleW(name) : reinterpret_cast<HMODULE>(g_host); }
static HANDLE WINAPI fakeSnapshot(DWORD, DWORD) { return CreateEventW(nullptr, FALSE, FALSE, nullptr); }
static BOOL fill(MODULEENTRY32W* m) {
    if (g_next >= g_modules.size()) return FALSE;
    m->modBaseAddr = g_modules[g_next].base;
    wcscpy_s(m->szExePath, g_modules[g_next].path.c_str());
    g_next++;
    return TRUE;
}
static BOOL WINAPI fakeFirst(HANDLE, MODULEENTRY32W* m) { g_next = 0; return fill(m); }
static BOOL WINAPI fakeNext(HANDLE, MODULEENTRY32W* m) { return fill(m); }
// The game image the engine's functions are looked for in; 0 until a scenario has one.
static uintptr_t g_gameBase;
namespace game { uintptr_t base() { return g_gameBase; } }
#define GetModuleHandleW fakeHandle
#define CreateToolhelp32Snapshot fakeSnapshot
#undef Module32FirstW
#undef Module32NextW
#define Module32FirstW fakeFirst
#define Module32NextW fakeNext
#include "../src/shared/inputblock.cpp"
#undef GetModuleHandleW
#include "check.h"

using vp::inputblock::g_xinput;
using vp::inputblock::g_sdlButton;
using vp::inputblock::g_sdlAxis;
using vp::inputblock::xinputState;
using vp::inputblock::sdlButton;
using vp::inputblock::sdlAxis;

namespace {
PadState g_real;
bool __stdcall fakePad(void*, PadState* out) { *out = g_real; return true; }
struct Key { uint32_t scan, point; uint8_t vk; bool dead; };
std::vector<Key> g_keys;
uint32_t __stdcall fakeKeyCount(void*) { return static_cast<uint32_t>(g_keys.size()); }
uint32_t __stdcall fakeKeyState(void*, uint32_t n, void* out) {
    uint32_t i = 0;
    for (; i < n && i < g_keys.size(); i++) static_cast<Key*>(out)[i] = g_keys[i];
    return i;
}
WORD g_xButtons;
DWORD WINAPI fakeXInput(DWORD, XINPUT_STATE* out) { *out = {}; out->Gamepad.wButtons = g_xButtons; out->Gamepad.sThumbLY = 30000; return ERROR_SUCCESS; }
bool g_sdlDown;
bool fakeSdlButton(void*, int) { return g_sdlDown; }
int16_t fakeSdlAxis(void*, int) { return 1234; }

PadState pad() { PadState s{}; padState(nullptr, &s); return s; }
WORD xbuttons() { XINPUT_STATE s{}; xinputState(0, &s); return s.Gamepad.wButtons; }
uint32_t keys(std::vector<uint8_t>* vks = nullptr) {
    Key out[8];
    uint32_t n = keyState(nullptr, 8, out);
    if (vks) { vks->clear(); for (uint32_t i = 0; i < n; i++) vks->push_back(out[i].vk); }
    return n;
}
// Headers, a code section and a data section; with `table`, the data holds one of the shape the search looks for.
BYTE* image(bool table) {
    auto* m = static_cast<BYTE*>(VirtualAlloc(nullptr, kGameImportsCreateAt + 0x1000, MEM_RESERVE, PAGE_READWRITE));   // room for the game's import
    VirtualAlloc(m, 0x3000, MEM_COMMIT, PAGE_READWRITE);
    reinterpret_cast<IMAGE_DOS_HEADER*>(m)->e_lfanew = 0x80;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(m + 0x80);
    nt->FileHeader.NumberOfSections = 2;
    nt->FileHeader.SizeOfOptionalHeader = sizeof nt->OptionalHeader;
    IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < 2; i++) {
        sec[i].VirtualAddress = 0x1000 * (i + 1);
        sec[i].Misc.VirtualSize = 0x1000;
        sec[i].Characteristics = IMAGE_SCN_MEM_READ | (i == 0 ? IMAGE_SCN_MEM_EXECUTE : 0);
    }
    if (table) {
        auto* t = reinterpret_cast<uintptr_t*>(m + 0x2040);
        auto code = reinterpret_cast<uintptr_t>(m + 0x1000);
        for (int i = 0; i < 25; i++) t[i] = code;   // the unused kinds all point at one function
        for (int i : {0, 3, 14, 15, 22}) t[i] = code + 0x10 * (i + 1);
    }
    return m;
}
uintptr_t* tableOf(BYTE* m) { return reinterpret_cast<uintptr_t*>(m + 0x2040); }

// Puts `value` where the supported build imports GameInputCreate, and returns that entry.
uintptr_t* importCreate(BYTE* m, uintptr_t value) {
    auto* entry = reinterpret_cast<uintptr_t*>(m + kGameImportsCreateAt);
    VirtualAlloc(entry, sizeof *entry, MEM_COMMIT, PAGE_READWRITE);
    *entry = value;
    return entry;
}

// Installs afresh over made-up modules; the three functions of the reading go back to the stand-ins afterwards.
void installOver(BYTE* host, std::vector<FakeModule> modules) {
    g_host = host;
    g_modules = std::move(modules);
    g_installed = false;
    g_tries = 0;
    g_nextTry = 0;
    g_createSlot = nullptr;
    vp::inputblock::install();
    CHECK(g_installed);
    g_pad = fakePad;
    g_keyCount = fakeKeyCount;
    g_keyState = fakeKeyState;
}

HRESULT __stdcall fakeCreate(void** out) { *out = &g_next; return S_OK; }

// Launchers whose game reads the table itself: nothing about them changes.
void leavesTheOthersAlone() {
    BYTE* game = image(true);
    uintptr_t own = reinterpret_cast<uintptr_t>(game + 0x1060);
    uintptr_t* entry = importCreate(game, own);
    installOver(game, {{game, L"C:\\game\\game.exe"}});
    CHECK(!g_createSlot);
    vp::inputblock::heartbeat();
    vp::inputblock::sync(true);
    CHECK(*entry == own);                                // the game's import is not touched
    g_real = {};
    PadState out{};
    CHECK(padState(nullptr, &out));                       // and an untouched reading is still handed over
}

// A launcher that asks a mod for the pad only while the game's GameInputCreate is not its own.
void asksOnlyWhileNeeded() {
    namespace ib = vp::inputblock;
    BYTE* launcher = image(true);
    BYTE* game = image(false);
    uintptr_t own = reinterpret_cast<uintptr_t>(launcher + 0x1060);
    uintptr_t* entry = importCreate(game, own);
    installOver(game, {{game, L"C:\\game\\game.exe"}, {launcher, L"C:\\game\\launcher.dll"}});
    CHECK(g_createSlot == entry);

    const auto mine = reinterpret_cast<uintptr_t>(&ib::create);
    ib::release();
    ib::heartbeat();
    ib::sync(false);
    CHECK(*entry == own);                                // in play, with nothing of ours up
    ib::sync(true);
    CHECK(*entry == mine);                               // the pause menu: read from now on
    g_real = {0x4, 0, 0, 0, 0, 0, 0};
    PadState out{};
    uint32_t buttons;
    float lx, ly;
    CHECK(!padState(nullptr, &out));                      // nothing to change: the launcher keeps its own reading
    CHECK(ib::gameRead(buttons, lx, ly) && buttons == 0x4);   // but we have seen it
    ib::sync(false);
    CHECK(*entry == own);

    ib::press(0x4);                                      // a press of ours (the title screen)
    ib::sync(false);
    g_real = {};
    CHECK(*entry == mine && padState(nullptr, &out) && out.buttons == 0x4);
    ib::press(0);
    ib::sync(false);
    CHECK(*entry == own);

    ib::hold(true);                                      // a panel of ours
    ib::sync(false);
    g_real.buttons = 0x4;
    CHECK(*entry == mine && padState(nullptr, &out) && out.buttons == 0);
    ib::hold(false);
    g_keysQuietUntil = 0;
    ib::sync(false);
    CHECK(*entry == mine);                               // still held: hidden until it is let go
    CHECK(padState(nullptr, &out) && out.buttons == 0);
    g_real.buttons = 0;
    padState(nullptr, &out);
    ib::sync(false);
    CHECK(*entry == own);

    ib::sync(true);                                      // another mod takes the import after us: it keeps it
    *entry = own + 0x10;
    ib::sync(false);
    CHECK(*entry == own + 0x10);

    void* made = nullptr;
    g_create = fakeCreate;
    CHECK(ib::create(&made) == S_OK && made == &g_next);   // ours only passes the call on
    g_createSlot = nullptr;
}

// Nothing where the import should be (not the game's image after all): nothing is read there and nothing is taken.
void leavesAnUnmappedImport() {
    BYTE* launcher = image(true);
    BYTE* game = image(false);
    installOver(game, {{game, L"C:\\game\\game.exe"}, {launcher, L"C:\\game\\launcher.dll"}});
    CHECK(!g_createSlot);
}

// Another mod already took the import: the launcher asks that one, and we leave it be.
void leavesAnotherModsImport() {
    BYTE* launcher = image(true);
    BYTE* game = image(false);
    BYTE* mod = image(false);
    uintptr_t theirs = reinterpret_cast<uintptr_t>(mod + 0x1060);
    uintptr_t* entry = importCreate(game, theirs);
    installOver(game, {{game, L"C:\\game\\game.exe"}, {launcher, L"C:\\game\\launcher.dll"}});
    CHECK(!g_createSlot);
    vp::inputblock::sync(true);
    CHECK(*entry == theirs);
}

// What a launcher with functions of its own leaves in the game's pad object and key table, written out as the game has them
// rather than taken from the code: button 5 is B, 6 is A, 12 is up, 15 is left; sticks are down-positive.
EnginePad g_engine;
int g_engineKeyTable;
void __fastcall launcherPad(EnginePad* pad) { *pad = g_engine; pad->buttons = pad->pressed; }
void __fastcall launcherKeys() {
    auto* t = reinterpret_cast<uint8_t*>(g_gameBase + 0x09ab17e8) + 256 * g_engineKeyTable;
    memset(t, 0, 256);
    t[VK_UP] = t[VK_DOWN] = t['A'] = 0x80;
    *reinterpret_cast<uint32_t*>(g_gameBase + 0x09ab1ae8) = g_engineKeyTable;
}

// A game image with the two functions: as the game has them (their first pushes, undone here before going on to the stand-in),
// with a launcher's jump in their place, or as something else altogether.
enum class Functions { Game, Launcher, Other };
BYTE* engineImage(Functions how, bool table = false) {
    auto* m = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x09ab3000, MEM_RESERVE, PAGE_READWRITE));
    BYTE* plain = image(table);
    VirtualAlloc(m, 0x3000, MEM_COMMIT, PAGE_READWRITE);
    memcpy(m, plain, 0x3000);
    if (table) for (int i = 0; i < 25; i++) tableOf(m)[i] += m - plain;   // its entries point into this image's code
    VirtualAlloc(m + 0x09ab1000, 0x1000, MEM_COMMIT, PAGE_READWRITE);
    const uint8_t pushes[12] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53};
    const uint8_t pops[12] = {0x5B, 0x5D, 0x5F, 0x5E, 0x41, 0x5C, 0x41, 0x5D, 0x41, 0x5E, 0x41, 0x5F};
    const uint8_t jump[6] = {0xFF, 0x25, 0, 0, 0, 0};
    for (auto f : {std::make_pair(0x007a4150, reinterpret_cast<uintptr_t>(&launcherPad)),
                   std::make_pair(0x043a1c30, reinterpret_cast<uintptr_t>(&launcherKeys))}) {
        BYTE* at = m + f.first;
        VirtualAlloc(at, 48, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (how == Functions::Other) { memset(at, 0xC3, 16); continue; }
        if (how == Functions::Game) {
            memcpy(at, pushes, sizeof pushes);
            memcpy(at + 12, pops, sizeof pops);
            at += 24;
        }
        memcpy(at, jump, sizeof jump);
        memcpy(at + 6, &f.second, sizeof f.second);
    }
    return m;
}

void installOn(BYTE* game) {
    g_gameBase = reinterpret_cast<uintptr_t>(game);
    g_host = game;
    g_modules = {{game, L"C:\\game\\game.exe"}};
    g_installed = false;
    g_engineOn = false;
    g_tableReadAt = 0;
    g_tries = 0;
    g_nextTry = 0;
    g_createSlot = nullptr;
    vp::inputblock::install();
}

void changesTheEnginesPad(Functions how) {
    namespace ib = vp::inputblock;
    BYTE* game = engineImage(how);                         // no reading table: the game's own pad is all there is
    installOn(game);
    CHECK(g_engineOn && !ib::canPress());                  // without a table a press does not reach the title screen

    auto update = reinterpret_cast<EnginePadFn>(game + 0x007a4150);
    auto readKeys = reinterpret_cast<EngineKeysFn>(game + 0x043a1c30);
    EnginePad pad{};
    auto read = [&] { update(&pad); return pad.pressed; };
    g_engine = {};
    g_engine.there = 1;
    g_engine.pressed = 1u << 6 | 1u << 15;
    g_engine.amount[6] = 0.4f;
    g_engine.amount[15] = 1;
    g_engine.ly = -0.9f;                                   // pushed up
    ib::release();
    ib::heartbeat();
    CHECK(read() == (1u << 6 | 1u << 15) && pad.amount[6] == 0.4f && pad.ly == -0.9f);   // nothing asked: as it was
    uint32_t buttons;
    float lx, ly;
    CHECK(ib::gameRead(buttons, lx, ly) && buttons == (0x4 | 0x100) && ly == 0.9f);

    ib::hold(true);
    ib::heartbeat();
    CHECK(read() == 0 && pad.buttons == 0 && pad.amount[6] == 0 && pad.ly == 0);
    CHECK(ib::gameRead(buttons, lx, ly) && buttons == (0x4 | 0x100));   // we still see it
    ib::hold(false);
    ib::heartbeat();
    CHECK(read() == 0);                                    // held since the panel: hidden until let go
    g_engine.pressed = 0;
    read();
    g_engine.pressed = 1u << 5;
    CHECK(read() == 1u << 5);

    g_engine.pressed = 1u << 12;
    ib::maskMove(true, false);
    ib::heartbeat();
    CHECK(read() == 0 && pad.ly == 0);
    ib::release();

    g_engine.pressed = 0;
    ib::press(0x4);                                        // the title screen
    CHECK(read() == 1u << 6 && pad.buttons == 1u << 6 && pad.amount[6] == 1);
    ib::press(0);

    g_engine.there = 0;                                    // an object without a pad is not touched
    g_engine.pressed = 1u << 6;
    ib::hold(true);
    ib::heartbeat();
    CHECK(read() == 1u << 6);
    ib::hold(false);
    g_keysQuietUntil = 0;

    auto* keys = game + 0x09ab17e8;
    ib::release();
    ib::heartbeat();
    g_engineKeyTable = 1;
    readKeys();
    CHECK(keys[256 + VK_UP] && keys[256 + 'A']);
    ib::maskMove(true, false);
    ib::heartbeat();
    readKeys();
    CHECK(!keys[256 + VK_UP] && keys[256 + VK_DOWN] && keys[256 + 'A']);
    ib::release();
    ib::hold(true);
    ib::heartbeat();
    g_engineKeyTable = 0;
    readKeys();
    CHECK(!keys[VK_UP] && !keys[VK_DOWN] && !keys['A']);
    ib::hold(false);
    g_keysQuietUntil = 0;
    g_held = 0;
}

// A game that reads through the table: the change is made there, and the pad object is left as it came.
void leavesTheTablesReadingsToTheTable() {
    namespace ib = vp::inputblock;
    BYTE* game = engineImage(Functions::Game, true);
    uintptr_t reading = tableOf(game)[22];
    installOn(game);
    CHECK(g_engineOn && g_installed && ib::canPress() && tableOf(game)[22] != reading);
    g_pad = fakePad;
    g_keyCount = fakeKeyCount;
    g_keyState = fakeKeyState;
    auto update = reinterpret_cast<EnginePadFn>(game + 0x007a4150);
    EnginePad obj{};
    g_engine = {};
    g_engine.there = 1;
    g_engine.pressed = 1u << 6;
    g_real = {0x4, 0, 0, 0, 0, 0, 0};
    ib::hold(true);
    ib::heartbeat();
    CHECK(pad().buttons == 0);                             // hidden where the game reads it
    update(&obj);
    CHECK(obj.pressed == 1u << 6);                         // and not a second time, which would forget what is held
    uint32_t buttons;
    float lx, ly;
    CHECK(ib::gameRead(buttons, lx, ly) && buttons == 0x4);
    g_tableReadAt = 0;                                     // the game no longer reads through it
    update(&obj);
    CHECK(obj.pressed == 0);
    ib::hold(false);
    g_keysQuietUntil = 0;
    g_held = 0;
}

// A launcher that reads the pads itself: its table is taken too. Before the player has a pad the game asks the launcher's own function for
// one, and the launcher only sees our press there through what we took.
void takesTheLaunchersTableToo() {
    BYTE* game = engineImage(Functions::Launcher, true);
    uintptr_t reading = tableOf(game)[22];
    installOn(game);
    CHECK(g_engineOn && g_installed && vp::inputblock::canPress() && tableOf(game)[22] != reading);
}

// Functions that are neither the game's nor a jump: the reading table is used, as before.
void fallsBackToTheTable() {
    BYTE* game = engineImage(Functions::Other, true);
    uintptr_t reading = tableOf(game)[22];
    installOn(game);
    CHECK(g_installed && !g_engineOn && tableOf(game)[22] != reading);
    CHECK(game[0x007a4150] == 0xC3);
    g_gameBase = 0;
    g_host = nullptr;
    g_modules.clear();
}

void findsTheTable() {
    BYTE* with = image(true);
    BYTE* other = image(true);
    BYTE* without = image(false);

    g_host = with;                                   // most launchers: in the host, and no other module is asked
    g_modules = {{with, L"C:\\game\\game.exe"}, {other, L"C:\\game\\other.dll"}};
    CHECK(findReadingTable() == tableOf(with));

    g_host = without;                                // the host has none: the one in the launcher's DLL
    g_modules = {{without, L"C:\\game\\game.exe"}, {other, L"C:\\game\\launcher.dll"}};
    CHECK(findReadingTable() == tableOf(other));

    g_modules.push_back({with, L"C:\\game\\second.dll"});   // two of them: no telling which the game reads
    CHECK(findReadingTable() == nullptr);

    wchar_t windows[MAX_PATH];
    GetWindowsDirectoryW(windows, MAX_PATH);
    g_modules = {{other, std::wstring(windows) + L"\\System32\\some.dll"}};   // Windows' own are left out
    CHECK(findReadingTable() == nullptr);

    DWORD old;
    VirtualProtect(other + 0x2000, 0x1000, PAGE_NOACCESS, &old);   // a page that cannot be read is skipped, not touched
    g_modules = {{other, L"C:\\game\\launcher.dll"}};
    CHECK(findReadingTable() == nullptr);
    g_host = nullptr;
    g_modules.clear();
}
}  // namespace

int main() {
    findsTheTable();
    leavesTheOthersAlone();
    asksOnlyWhileNeeded();
    leavesAnUnmappedImport();
    leavesAnotherModsImport();
    changesTheEnginesPad(Functions::Game);
    changesTheEnginesPad(Functions::Launcher);
    leavesTheTablesReadingsToTheTable();
    takesTheLaunchersTableToo();
    fallsBackToTheTable();
    namespace ib = vp::inputblock;
    g_pad = fakePad;
    g_keyCount = fakeKeyCount;
    g_keyState = fakeKeyState;
    g_xinput = fakeXInput;
    g_sdlButton = fakeSdlButton;
    g_sdlAxis = fakeSdlAxis;
    g_real = {0x4, 0.5f, 0.5f, 0.2f, 0.9f, 0, -0.7f};
    g_keys = {{0, 0, VK_UP, false}, {0, 0, VK_DOWN, false}, {0, 0, 'A', false}};
    ib::heartbeat();

    // Nothing asked: the game sees everything.
    CHECK(pad().buttons == 0x4 && pad().ly == 0.9f);
    CHECK(keys() == 3 && keyCount(nullptr) == 3);
    g_xButtons = XINPUT_GAMEPAD_A;
    CHECK(xbuttons() == XINPUT_GAMEPAD_A);
    g_sdlDown = true;
    CHECK(sdlButton(nullptr, 0) && sdlAxis(nullptr, 0) == 1234);

    // What the loop reads is the pad before any change.
    uint32_t buttons;
    float lx, ly;
    ib::set(true);
    ib::heartbeat();
    PadState s = pad();
    CHECK(s.buttons == 0 && s.ly == 0 && s.lt == 0);
    CHECK(ib::gameRead(buttons, lx, ly) && buttons == 0x4 && ly == 0.9f && ib::gameRightY() == -0.7f);
    CHECK(keys() == 0 && keyCount(nullptr) == 0);
    CHECK(xbuttons() == 0);
    CHECK(!sdlButton(nullptr, 0) && sdlAxis(nullptr, 0) == 0);

    // A button held while blocked stays hidden until it is let go, then works again.
    ib::set(false);
    ib::heartbeat();
    CHECK(pad().buttons == 0);
    CHECK(xbuttons() == 0);
    CHECK(!sdlButton(nullptr, 0));
    CHECK(keys() == 0);                  // the keyboard stays quiet a moment after the panel closes
    g_real.buttons = 0; g_xButtons = 0; g_sdlDown = false;
    pad(); xbuttons(); sdlButton(nullptr, 0);
    g_real.buttons = 0x4; g_xButtons = XINPUT_GAMEPAD_A; g_sdlDown = true;
    CHECK(pad().buttons == 0x4 && xbuttons() == XINPUT_GAMEPAD_A && sdlButton(nullptr, 0));
    CHECK(sdlButton(nullptr, 64) && sdlButton(nullptr, -1));   // out of the table: passed through

    // Screens and questions stack: the input comes back only when the last one lets go, and set() does not undo a hold.
    ib::release();
    g_real.buttons = 0; pad();
    ib::hold(true);
    ib::hold(true);
    ib::set(false);
    ib::release();
    ib::heartbeat();
    g_real.buttons = 0x4;
    CHECK(pad().buttons == 0);
    ib::hold(false);
    ib::heartbeat();
    CHECK(pad().buttons == 0);
    ib::hold(false);
    ib::hold(false);                     // one too many does not go negative
    ib::hold(true);
    ib::heartbeat();
    CHECK(pad().buttons == 0);
    ib::hold(false);
    ib::release();
    g_real.buttons = 0; pad();

    // Masking one direction hides only that one, on the D-pad, the stick and the keys.
    g_real = {0x40 | 0x80, 0, 0, 0, 0.9f, 0, 0};
    ib::maskMove(true, false);
    ib::heartbeat();
    s = pad();
    CHECK(s.buttons == 0x80 && s.ly == 0);
    std::vector<uint8_t> vks;
    CHECK(keys(&vks) == 2 && vks[0] == VK_DOWN && vks[1] == 'A');
    g_xButtons = XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN;
    CHECK(xbuttons() == XINPUT_GAMEPAD_DPAD_DOWN);
    g_real.ly = -0.9f;
    ib::maskMove(false, true);
    ib::heartbeat();
    s = pad();
    CHECK(s.buttons == 0x40 && s.ly == 0);
    CHECK(keys(&vks) == 2 && vks[0] == VK_UP);
    ib::release();

    // Buttons the mod presses are added to what the game reads.
    g_real = {};
    ib::press(0x4);
    CHECK(pad().buttons == 0x4);
    ib::press(0);
    CHECK(pad().buttons == 0);

    // If the mod's loop stalls, the game is not left without input.
    ib::set(true);
    ib::hold(true);
    ib::heartbeat();
    g_real.buttons = 0x8;
    Sleep(400);
    CHECK(pad().buttons == 0x8 && keys() == 3);
    return report("inputblock_test");
}
