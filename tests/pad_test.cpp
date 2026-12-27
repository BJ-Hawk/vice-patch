// What the mod reads from a pad (src/shared/pad.cpp): the buttons the game read, XInput and the Sony pads Windows lists. XInput and the
// device list are stand-ins, so a pad plugged into the machine running the test changes nothing.
#include <windows.h>
#include <xinput.h>
#include <cstdint>

static XINPUT_GAMEPAD g_x;
static bool g_xOn;
static DWORD WINAPI fakeGetState(DWORD index, XINPUT_STATE* st) {
    if (index || !g_xOn) return ERROR_DEVICE_NOT_CONNECTED;
    *st = {};
    st->Gamepad = g_x;
    return ERROR_SUCCESS;
}
static DWORD g_vendor, g_product;   // the one HID device listed, none when 0
static UINT WINAPI fakeList(RAWINPUTDEVICELIST* list, UINT* count, UINT) {
    UINT n = g_vendor ? 1 : 0;
    if (list && n) { list[0] = {}; list[0].dwType = RIM_TYPEHID; }
    *count = n;
    return list ? n : 0;
}
static UINT WINAPI fakeInfo(HANDLE, UINT, void* data, UINT*) {
    auto* info = static_cast<RID_DEVICE_INFO*>(data);
    info->hid.dwVendorId = g_vendor;
    info->hid.dwProductId = g_product;
    info->hid.usUsagePage = 1;
    info->hid.usUsage = 5;
    return sizeof *info;
}
#define XInputGetState fakeGetState
#define GetRawInputDeviceList fakeList
#define GetRawInputDeviceInfoW fakeInfo
#include "../src/shared/pad.cpp"
#include "check.h"

static bool g_reading;
static uint32_t g_held;
static float g_lx, g_ly, g_ry;
namespace vp::inputblock {
bool gameRead(uint32_t& buttons, float& lx, float& ly) {
    if (!g_reading) return false;
    buttons = g_held; lx = g_lx; ly = g_ly;
    return true;
}
float gameRightY() { return g_reading ? g_ry : 0.0f; }
}

int main() {
    using namespace vp::pad;
    CHECK(!connected() && !playStation());
    CHECK(direction() == 0 && sideways() == 0 && !down(Button::South));
    CHECK(describe() == " nothing");

    // The bits the game reads, one by one.
    g_reading = true;
    const struct { Button b; uint32_t bit; } game[] = {{Button::South, 0x4}, {Button::East, 0x8}, {Button::West, 0x10},
                                                       {Button::LeftShoulder, 0x400}, {Button::RightShoulder, 0x800}, {Button::RightStick, 0x2000}};
    for (const auto& a : game) {
        g_held = a.bit;
        for (const auto& b : game) CHECK(down(b.b) == (a.b == b.b));
    }
    g_held = 0x40;  CHECK(direction() == -1);
    g_held = 0x80;  CHECK(direction() == 1);
    g_held = 0x100; CHECK(sideways() == -1);
    g_held = 0x200; CHECK(sideways() == 1);
    g_held = 0;
    g_ly = 0.6f;  CHECK(direction() == -1);   // sticks are up-positive
    g_ly = -0.6f; CHECK(direction() == 1);
    g_ly = 0.4f;  CHECK(direction() == 0);
    g_ly = 0;
    g_lx = -0.6f; CHECK(sideways() == -1);
    g_lx = 0.6f;  CHECK(sideways() == 1);
    g_lx = 0;
    g_ry = 0.6f;  CHECK(rightDirection() == -1 && direction() == 0);   // each stick answers for itself
    g_ry = -0.6f; CHECK(rightDirection() == 1 && direction() == 0);
    g_ry = 0.4f;  CHECK(rightDirection() == 0);
    g_ry = 0;
    g_ly = 0.6f;  CHECK(rightDirection() == 0);
    g_ly = 0;
    g_reading = false;

    // XInput.
    g_xOn = true;
    CHECK(connected() && !playStation());
    g_x = {}; g_x.wButtons = XINPUT_GAMEPAD_A;
    CHECK(down(Button::South) && !down(Button::East));
    g_x.wButtons = XINPUT_GAMEPAD_DPAD_UP;    CHECK(direction() == -1);
    g_x.wButtons = XINPUT_GAMEPAD_DPAD_DOWN;  CHECK(direction() == 1);
    g_x.wButtons = XINPUT_GAMEPAD_DPAD_LEFT;  CHECK(sideways() == -1);
    g_x.wButtons = XINPUT_GAMEPAD_DPAD_RIGHT; CHECK(sideways() == 1);
    g_x = {}; g_x.sThumbRY = 20000;  CHECK(rightDirection() == -1 && direction() == 0);
    g_x.sThumbRY = -20000;           CHECK(rightDirection() == 1 && direction() == 0);
    g_x = {};
    uint64_t still = signature();
    g_x.sThumbLX = 8000;
    CHECK(signature() == still && sideways() == 0);   // drift is not a movement
    g_x.sThumbLX = 20000;
    CHECK(signature() != still && sideways() == 1);
    g_x = {}; g_x.wButtons = XINPUT_GAMEPAD_B;
    CHECK(signature() != still);
    g_xOn = false;

    // Sony's pads are told by vendor and product.
    g_vendor = 0x054C;
    for (DWORD product : {0x05C4, 0x09CC, 0x0BA0, 0x0CE6, 0x0DF2}) {
        g_product = product;
        CHECK(playStation() && connected());
    }
    g_product = 0x0001;
    CHECK(!playStation() && !connected());
    g_vendor = 0x045E; g_product = 0x0CE6;
    CHECK(!playStation());
    return report("pad_test");
}
