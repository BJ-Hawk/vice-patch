#include "input/pads.h"
#include <xinput.h>
#include <cstring>
#include <vector>
#include "app/state.h"
#include "shared/log.h"

// Voltz stands in for the two modules of the mod that its player asks: the log, and which pad is in use.
namespace vp {
void log(const char* fmt, ...) { voltz::g_refused = std::strstr(fmt, "did not take") != nullptr; }
namespace devices {
Kind plugged() { return voltz::g_pad; }
Kind last() { return voltz::g_pad; }
}
}  // namespace vp

namespace vp::voltz {
Pad g_pad = Pad::None;
volatile bool g_refused;

void detect() {
    Pad found = Pad::None;
    XINPUT_STATE state;
    for (DWORD i = 0; i < 4; i++)
        if (XInputGetState(i, &state) == ERROR_SUCCESS) found = Pad::Xbox;
    UINT n = 0;
    if (found == Pad::None && GetRawInputDeviceList(nullptr, &n, sizeof(RAWINPUTDEVICELIST)) == 0 && n) {
        std::vector<RAWINPUTDEVICELIST> list(n);
        if (GetRawInputDeviceList(list.data(), &n, sizeof(RAWINPUTDEVICELIST)) != (UINT)-1)
            for (UINT i = 0; i < n; i++) {
                RID_DEVICE_INFO info{};
                info.cbSize = sizeof info;
                UINT size = sizeof info;
                if (list[i].dwType == RIM_TYPEHID && GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICEINFO, &info, &size) != (UINT)-1 &&
                    info.hid.dwVendorId == 0x054C && info.hid.usUsagePage == 1 && info.hid.usUsage == 5)
                    found = Pad::PlayStation;
            }
    }
    if (found != g_pad) { g_pad = found; g_refused = false; repaint(); }
}

void padButton(int which) {
    if (GetForegroundWindow() != g_window || g_over != Over::None || g_menu >= 0) return;
    if (which == 0) playNow();   // the pad is already in the hands
    else if (which == 1) stop();
    else switchAB();
}

void pollPads() {
    static ULONGLONG looked;
    static WORD held;
    static bool refused;
    ULONGLONG now = GetTickCount64();
    if (now - looked > 1000) { looked = now; detect(); }
    WORD buttons = 0;
    XINPUT_STATE s;
    if (g_pad == Pad::Xbox)
        for (DWORD i = 0; i < 4; i++)
            if (XInputGetState(i, &s) == ERROR_SUCCESS) buttons |= s.Gamepad.wButtons;
    const WORD mine[] = {XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X};
    for (int i = 0; i < 3; i++)
        if ((buttons & mine[i]) && !(held & mine[i])) padButton(i);
    held = buttons;
    if (refused != g_refused) { refused = g_refused; repaint(); }
}

// It depends on the pad and on the report (USB, Bluetooth, or Bluetooth's short one).
int faceByte(const BYTE* report, DWORD length, bool dualSense) {
    if (!length) return -1;
    DWORD at = report[0] == 0x31 ? 9 : report[0] == 0x11 ? 7 : dualSense && length >= 64 ? 8 : 5;
    return length > at ? static_cast<int>(at) : -1;
}

// The face buttons of a Sony pad, read from its input reports.
void rawInput(HRAWINPUT input) {
    UINT size = 0;
    GetRawInputData(input, RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER));
    std::vector<BYTE> buf(size);
    if (!size || GetRawInputData(input, RID_INPUT, buf.data(), &size, sizeof(RAWINPUTHEADER)) != size) return;
    auto* raw = reinterpret_cast<RAWINPUT*>(buf.data());
    if (raw->header.dwType != RIM_TYPEHID) return;
    RID_DEVICE_INFO info{};
    info.cbSize = sizeof info;
    UINT infoSize = sizeof info;
    if (GetRawInputDeviceInfoW(raw->header.hDevice, RIDI_DEVICEINFO, &info, &infoSize) == (UINT)-1 || info.hid.dwVendorId != 0x054C) return;
    bool dualSense = info.hid.dwProductId == 0x0CE6 || info.hid.dwProductId == 0x0DF2;
    const BYTE* report = raw->data.hid.bRawData;
    DWORD length = raw->data.hid.dwSizeHid;
    const int at = faceByte(report, length, dualSense);
    if (at < 0) return;
    static BYTE held;
    BYTE buttons = report[at];
    const BYTE mine[] = {0x20, 0x40, 0x10};   // Cross, Circle, Square
    for (int i = 0; i < 3; i++)
        if ((buttons & mine[i]) && !(held & mine[i])) padButton(i);
    held = buttons;
}
}  // namespace vp::voltz
