// Xbox pads are driven through XInput. Sony's pads are driven as the launcher reads them, straight over HID: the DualSense and the
// DualShock 4 take an output report whose layout depends on the link (USB or Bluetooth). Only the motors are set in it, so the light
// bar and the player lights stay as they are. The layouts are those of Linux's hid-playstation driver.
#include "shared/rumble.h"
#include <windows.h>
#include <hidsdi.h>
#include <xinput.h>
#include <algorithm>
#include <cstring>
#include <cwctype>
#include <string>
#include "shared/devices.h"
#include "shared/log.h"

namespace vp::rumble {
namespace {
struct Step { uint8_t strong, weak; uint16_t ms; };   // strong: the heavy motor; weak: the light, quick one
// Kept soft and all the same short length: they answer a press, they are not the game's rumble. A change of option is the faintest.
constexpr uint16_t kShort = 35;
constexpr Step kMove[] = {{0, 22, kShort}};
constexpr Step kConfirm[] = {{16, 45, kShort}};
constexpr Step kBack[] = {{0, 35, kShort}};
constexpr Step kNotice[] = {{20, 45, kShort}, {0, 0, 90}, {20, 45, kShort}};
constexpr Step kDone[] = {{0, 35, kShort}, {0, 0, 70}, {35, 60, kShort}};
constexpr Step kFailed[] = {{70, 40, kShort}};
constexpr Step kLeft[] = {{40, 0, kShort}};    // the left motor is the heavier one, so it takes a little more to feel like the right
constexpr Step kRight[] = {{0, 35, kShort}};
constexpr DWORD kWriteMs = 50;   // the longest a report is waited on

const Step* g_steps;   // the pulse going on, null when the motors rest
int g_count, g_at;
ULONGLONG g_until;
bool g_xbox;           // the pad the pulse is on

struct Sony { HANDLE handle = INVALID_HANDLE_VALUE; uint16_t product = 0; bool bluetooth = false; size_t length = 0; } g_sony;
uint8_t g_sequence;

bool knownSony(DWORD p) { return p == 0x0CE6 || p == 0x0DF2 || p == 0x05C4 || p == 0x09CC || p == 0x0BA0; }

// The first of Sony's pads Windows lists, opened for writing.
bool openSony() {
    UINT n = 0;
    if (GetRawInputDeviceList(nullptr, &n, sizeof(RAWINPUTDEVICELIST)) != 0 || !n) return false;
    std::vector<RAWINPUTDEVICELIST> list(n);
    if (GetRawInputDeviceList(list.data(), &n, sizeof(RAWINPUTDEVICELIST)) == (UINT)-1) return false;
    for (UINT i = 0; i < n; i++) {
        RID_DEVICE_INFO info{};
        info.cbSize = sizeof info;
        UINT size = sizeof info;
        if (list[i].dwType != RIM_TYPEHID || GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICEINFO, &info, &size) == (UINT)-1) continue;
        if (info.hid.dwVendorId != 0x054C || !knownSony(info.hid.dwProductId) || info.hid.usUsagePage != 1 || info.hid.usUsage != 5) continue;
        wchar_t path[512];
        UINT chars = 512;
        if (GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICENAME, path, &chars) == (UINT)-1) continue;
        HANDLE h = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
        if (h == INVALID_HANDLE_VALUE) continue;
        PHIDP_PREPARSED_DATA parsed;
        HIDP_CAPS caps{};
        if (HidD_GetPreparsedData(h, &parsed)) {
            HidP_GetCaps(parsed, &caps);
            HidD_FreePreparsedData(parsed);
        }
        std::wstring lower = path;
        for (wchar_t& c : lower) c = static_cast<wchar_t>(towlower(c));
        g_sony = {h, static_cast<uint16_t>(info.hid.dwProductId), lower.find(L"{00001124-") != std::wstring::npos, caps.OutputReportByteLength};
        return true;
    }
    return false;
}

void closeSony() {
    if (g_sony.handle != INVALID_HANDLE_VALUE) CloseHandle(g_sony.handle);
    g_sony.handle = INVALID_HANDLE_VALUE;
}

// Says how the pad took the report, once for each change, so that a log tells why a pad stays still.
void note(DWORD error) {
    static DWORD said = ~0u;
    if (error == said) return;
    said = error;
    if (error) log("rumble: the Sony pad did not take the report (error %lu)", error);
    else log("rumble: Sony pad %04x over %s", g_sony.product, g_sony.bluetooth ? "Bluetooth" : "USB");
}

void writeSony(uint8_t strong, uint8_t weak) {
    if (g_sony.handle == INVALID_HANDLE_VALUE && !openSony()) return;
    std::vector<uint8_t> report = sonyReport(g_sony.product, g_sony.bluetooth, strong, weak, g_sequence++);
    if (report.size() < g_sony.length) report.resize(g_sony.length);   // Windows wants the length of the pad's longest report
    OVERLAPPED o{};
    o.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    DWORD sent = 0;
    BOOL ok = WriteFile(g_sony.handle, report.data(), static_cast<DWORD>(report.size()), nullptr, &o);
    if (ok || GetLastError() == ERROR_IO_PENDING) {
        if (WaitForSingleObject(o.hEvent, kWriteMs) != WAIT_OBJECT_0) CancelIoEx(g_sony.handle, &o);
        ok = GetOverlappedResult(g_sony.handle, &o, &sent, TRUE);
    }
    note(ok ? 0 : GetLastError());
    CloseHandle(o.hEvent);
}

void motors(uint8_t strong, uint8_t weak) {
    if (!g_xbox) { writeSony(strong, weak); return; }
    XINPUT_VIBRATION v{static_cast<WORD>(strong * 257), static_cast<WORD>(weak * 257)};
    for (DWORD i = 0; i < 4; i++) XInputSetState(i, &v);   // an empty slot just says no
}

void stop() {
    if (!g_steps) return;
    g_steps = nullptr;
    motors(0, 0);
    closeSony();   // opened again for the next pulse, so a pad that was unplugged is not held on to
}

uint32_t crc32(const uint8_t* data, size_t size, uint32_t crc) {
    for (size_t i = 0; i < size; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
    }
    return crc;
}

// Over Bluetooth a report ends in a checksum of itself and of the byte that says it is an output report (0xA2).
void seal(std::vector<uint8_t>& r) {
    const uint8_t kind = 0xA2;
    uint32_t crc = ~crc32(r.data(), r.size() - 4, crc32(&kind, 1, 0xFFFFFFFFu));
    for (int i = 0; i < 4; i++) r[r.size() - 4 + i] = static_cast<uint8_t>(crc >> (8 * i));
}
}  // namespace

std::vector<uint8_t> sonyReport(uint16_t product, bool bluetooth, uint8_t strong, uint8_t weak, uint8_t sequence) {
    std::vector<uint8_t> r;
    if (product == 0x0CE6 || product == 0x0DF2) {   // DualSense and DualSense Edge
        r.assign(bluetooth ? 78 : 48, 0);
        size_t at = 1;
        r[0] = 0x02;
        if (bluetooth) { r[0] = 0x31; r[1] = static_cast<uint8_t>(sequence << 4); r[2] = 0x10; at = 3; }
        r[at] = 0x03;   // the two motors are what is written, in the pad's plain vibration mode
        r[at + 2] = weak;
        r[at + 3] = strong;
    } else if (product == 0x05C4 || product == 0x09CC || product == 0x0BA0) {   // DualShock 4, and its wireless adaptor
        r.assign(bluetooth ? 78 : 32, 0);
        size_t at = 1;
        r[0] = 0x05;
        if (bluetooth) { r[0] = 0x11; r[1] = 0xC0; at = 3; }
        r[at] = 0x01;   // only the motors are written
        r[at + 3] = weak;
        r[at + 4] = strong;
    } else {
        return r;
    }
    if (bluetooth) seal(r);
    return r;
}

void play(Pulse p) {
    devices::Kind pad = devices::last();
    if (pad == devices::Kind::None) pad = devices::plugged();
    if (pad != devices::Kind::Xbox && pad != devices::Kind::PlayStation) return;
    if (g_steps && g_xbox != (pad == devices::Kind::Xbox)) stop();
    g_xbox = pad == devices::Kind::Xbox;
    switch (p) {
    case Pulse::Move: g_steps = kMove; g_count = 1; break;
    case Pulse::Confirm: g_steps = kConfirm; g_count = 1; break;
    case Pulse::Back: g_steps = kBack; g_count = 1; break;
    case Pulse::Notice: g_steps = kNotice; g_count = 3; break;
    case Pulse::Done: g_steps = kDone; g_count = 3; break;
    case Pulse::Failed: g_steps = kFailed; g_count = 1; break;
    case Pulse::Left: g_steps = kLeft; g_count = 1; break;
    case Pulse::Right: g_steps = kRight; g_count = 1; break;
    }
    g_at = 0;
    g_until = GetTickCount64() + g_steps[0].ms;
    motors(g_steps[0].strong, g_steps[0].weak);
}

void tick(ULONGLONG now) {
    if (!g_steps || now < g_until) return;
    if (++g_at >= g_count) { stop(); return; }
    g_until = now + g_steps[g_at].ms;
    motors(g_steps[g_at].strong, g_steps[g_at].weak);
}

void finish() {
    while (g_steps) {
        Sleep(5);
        tick(GetTickCount64());
    }
}
}  // namespace vp::rumble
