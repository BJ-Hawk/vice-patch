// What the game gets to see while the mod holds its input (src/shared/inputblock.cpp): the launcher's GameInput reading, XInput and SDL,
// each fed by a stand-in instead of a real device.
#include "../src/shared/inputblock.cpp"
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
}  // namespace

int main() {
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
