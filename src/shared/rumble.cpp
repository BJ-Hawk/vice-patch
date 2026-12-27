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

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

namespace vp::rumble {
namespace {
constexpr DWORD kWriteMs = 50;   // the longest a report is waited on
constexpr LONGLONG kSampleTicks = 50000;   // the effect is read every 5 ms (in 100 ns)

// What is playing, shared between the mod's thread and the one that drives the pad.
SRWLOCK g_lock = SRWLOCK_INIT;
Effect g_effect;
bool g_playing, g_xbox;
LARGE_INTEGER g_start;
HANDLE g_wake, g_rest;   // something new to play; the pad is still (manual reset)
Calibration g_calibration[2];
struct Sony { HANDLE handle = INVALID_HANDLE_VALUE; uint16_t product = 0; bool bluetooth = false; size_t length = 0; bool newVibration = false; } g_sony;
uint8_t g_sequence;   // the driving thread's own, as the pad's handle is

bool knownSony(DWORD p) { return p == 0x0CE6 || p == 0x0DF2 || p == 0x05C4 || p == 0x09CC || p == 0x0BA0; }

// Whether a DualSense's firmware has the second vibration mode (its feature report 0x20 says which it has). The Edge always does.
// Asked once for each pad plugged in: a pad is opened again for every effect.
bool hasNewVibration(uint16_t product, const std::wstring& path, size_t length) {
    if (product == 0x0DF2) return true;
    if (product != 0x0CE6) return false;
    static std::wstring asked;
    static bool answer;
    if (path == asked) return answer;
    std::vector<uint8_t> info((std::max)(length, size_t{64}));
    info[0] = 0x20;
    // Its own handle: HidD_GetFeature waits for the answer, which the one the motors are written to, being asynchronous, would not.
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    const bool read = HidD_GetFeature(h, info.data(), static_cast<ULONG>(info.size()));
    CloseHandle(h);
    if (!read) return false;
    asked = path;
    return answer = (info[44] | info[45] << 8) >= 0x0215;
}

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
        const uint16_t product = static_cast<uint16_t>(info.hid.dwProductId);
        g_sony = {h, product, lower.find(L"{00001124-") != std::wstring::npos, caps.OutputReportByteLength,
                  hasNewVibration(product, lower, caps.FeatureReportByteLength)};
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
    else log("rumble: Sony pad %04x over %s%s", g_sony.product, g_sony.bluetooth ? "Bluetooth" : "USB", g_sony.newVibration ? ", new vibration" : "");
}

void writeSony(uint8_t strong, uint8_t weak, bool release = false) {
    if (g_sony.handle == INVALID_HANDLE_VALUE && !openSony()) return;
    std::vector<uint8_t> report = sonyReport(g_sony.product, g_sony.bluetooth, strong, weak, g_sequence++, g_sony.newVibration, release);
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

void motors(bool xbox, Level level) {
    if (!xbox) { writeSony(level.left, level.right); return; }
    XINPUT_VIBRATION v{static_cast<WORD>(level.left * 257), static_cast<WORD>(level.right * 257)};
    for (DWORD i = 0; i < 4; i++) XInputSetState(i, &v);   // an empty slot just says no
}

int elapsed() {
    LARGE_INTEGER now, rate;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&rate);
    return static_cast<int>((now.QuadPart - g_start.QuadPart) * 1000 / rate.QuadPart);
}

// Reads the effect as time goes and tells the pad when the strength changes. It has a thread of its own because the mod's loop is too
// coarse for a gradient, and because writing to a pad can take a while.
DWORD WINAPI drive(LPVOID) {
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (!timer) timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);   // an older Windows: coarser steps
    Level now;
    bool onXbox = false;   // the pad `now` was told to
    for (;;) {
        AcquireSRWLockExclusive(&g_lock);
        bool xbox = g_xbox;
        Level next;
        if (g_playing) {
            int t = elapsed();
            if (t >= length(g_effect)) g_playing = false;
            else next = calibrate(sample(g_effect, t), g_calibration[xbox ? 1 : 0]);
        }
        bool playing = g_playing;
        ReleaseSRWLockExclusive(&g_lock);

        if (xbox != onXbox && (now.left || now.right)) { motors(onXbox, {}); now = {}; }   // the player took up another pad
        if (next.left != now.left || next.right != now.right) motors(xbox, next);
        now = next;
        onXbox = xbox;

        if (playing) {
            LARGE_INTEGER due;
            due.QuadPart = -kSampleTicks;
            SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
            HANDLE either[2] = {g_wake, timer};
            WaitForMultipleObjects(2, either, FALSE, 50);
        } else {
            if (g_sony.handle != INVALID_HANDLE_VALUE) writeSony(0, 0, true);   // or the game's own haptics stay off (the pause menu's)
            closeSony();   // opened again for the next effect, so a pad that was unplugged is not held on to
            AcquireSRWLockExclusive(&g_lock);
            if (!g_playing) SetEvent(g_rest);
            ReleaseSRWLockExclusive(&g_lock);
            WaitForSingleObject(g_wake, INFINITE);
        }
    }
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

std::vector<uint8_t> sonyReport(uint16_t product, bool bluetooth, uint8_t strong, uint8_t weak, uint8_t sequence, bool newVibration, bool release) {
    std::vector<uint8_t> r;
    if (product == 0x0CE6 || product == 0x0DF2) {   // DualSense and DualSense Edge
        r.assign(bluetooth ? 78 : 48, 0);
        size_t at = 1;
        r[0] = 0x02;
        if (bluetooth) { r[0] = 0x31; r[1] = static_cast<uint8_t>(sequence << 4); r[2] = 0x10; at = 3; }
        if (!release) {   // with neither flag set, the report changes nothing and the motors are let go
            r[at] = newVibration ? 0x02 : 0x03;   // the two motors are what is written, as plain vibration
            if (newVibration) r[at + 38] = 0x04;   // in the mode that follows low strengths better
            r[at + 2] = weak;
            r[at + 3] = strong;
        }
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

const Effect& effect(Pulse p) {
    // In the order of Pulse, shaped by hand in Voltz. They answer the mod's own screens: they are not the game's rumble.
    static const Effect effects[] = {
        Effect().after(41).ms(150).left(0).endingAt(10, 10).tremolo(15, 80),                 // Move
        Effect().after(41).ms(130).sides(5, 50).endingAt(0, 100).tremolo(30, 90),            // Confirm
        Effect().after(41).ms(130).sides(5, 50).endingAt(0, 100).tremolo(30, 90),            // Back
        Effect().ms(35).sides(8, 18).repeat(2, 90).urgent(),                                 // Notice
        Effect().ms(35).left(20).then(Effect().after(70).ms(113).right(100).endingAt(0, 60).along(Curve::Decelerate)).urgent(),    // Done
        Effect().ms(105).sides(27, 16).urgent(),                                             // Failed
        Effect().after(41).ms(49).right(50).endingAt(0, 100).tremolo(30, 90).then(Effect().after(41).ms(78).left(100).tremolo(30, 90)),    // Left
        Effect().after(41).ms(49).left(25).endingAt(50, 0).tremolo(30, 90).then(Effect().after(41).ms(98).right(100).endingAt(0, 60).along(Curve::Decelerate).tremolo(30, 90)),    // Right
    };
    return effects[static_cast<int>(p)];
}

void play(Pulse p) { play(effect(p)); }

void play(const Effect& e) {
    devices::Kind pad = devices::last();
    if (pad == devices::Kind::None) pad = devices::plugged();
    if (pad != devices::Kind::Xbox && pad != devices::Kind::PlayStation) return;
    if (!g_wake) {
        g_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        g_rest = CreateEventW(nullptr, TRUE, TRUE, nullptr);
        CloseHandle(CreateThread(nullptr, 0, drive, nullptr, 0, nullptr));
    }
    AcquireSRWLockExclusive(&g_lock);
    if (!g_playing || e.priority >= g_effect.priority) {
        g_effect = e;
        g_xbox = pad == devices::Kind::Xbox;
        g_playing = true;
        QueryPerformanceCounter(&g_start);
        ResetEvent(g_rest);
        SetEvent(g_wake);
    }
    ReleaseSRWLockExclusive(&g_lock);
}

void finish() {
    if (!g_rest || WaitForSingleObject(g_rest, 500) == WAIT_OBJECT_0) return;
    AcquireSRWLockExclusive(&g_lock);   // a long one is cut short
    g_playing = false;
    SetEvent(g_wake);
    ReleaseSRWLockExclusive(&g_lock);
    WaitForSingleObject(g_rest, 500);
}

Calibration& calibration(bool xbox) { return g_calibration[xbox ? 1 : 0]; }
}  // namespace vp::rumble
