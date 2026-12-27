// The vibration lab: shapes an effect by hand and plays it on the pad, without the game. It runs the mod's own effect and player code
// (src/shared/effect.cpp and rumble.cpp) and shows the line that builds what was made. Build and open it with build.bat, next to this file.
#include <windows.h>
#include <commctrl.h>
#include <xinput.h>
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>
#include "shared/devices.h"
#include "shared/log.h"
#include "shared/rumble.h"
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

using vp::rumble::Curve;
using vp::rumble::Effect;
using vp::rumble::Part;
using vp::rumble::Pulse;

static SRWLOCK g_noteLock = SRWLOCK_INIT;
static char g_note[200];   // the player's last message, from its own thread

// The lab stands in for the two modules of the mod the player asks: the log, and which pad is in use.
namespace vp {
void log(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    AcquireSRWLockExclusive(&g_noteLock);
    vsnprintf(g_note, sizeof g_note, fmt, a);
    ReleaseSRWLockExclusive(&g_noteLock);
    va_end(a);
}
namespace devices {
Kind plugged() {
    XINPUT_STATE s;
    for (DWORD i = 0; i < 4; i++)
        if (XInputGetState(i, &s) == ERROR_SUCCESS) return Kind::Xbox;
    return Kind::PlayStation;
}
Kind last() { return plugged(); }
}
}  // namespace vp

namespace {
enum { LeftStart, LeftEnd, RightStart, RightEnd, Duration, Wait, Tremolo, Duty, Repeats, Pause, Gain, Minimum, kSliders };
enum { IdPreset = 100, IdParts, IdAdd, IdRemove, IdCurve, IdUrgent, IdPlay, IdStop, IdCopy, IdFlat, IdFadeOut, IdFadeIn, IdSwell, IdRight, IdLeft };

struct Slider { const wchar_t* label; int low, high; HWND bar, value; };
Slider g_sliders[kSliders] = {
    {L"Left, start", 0, 100}, {L"Left, end", 0, 100}, {L"Right, start", 0, 100}, {L"Right, end", 0, 100},
    {L"Length (ms)", 10, 1500}, {L"Wait before (ms)", 0, 1000}, {L"Tremolo (Hz)", 0, 30}, {L"Tremolo on (%)", 10, 90},
    {L"Repeats", 1, 8}, {L"Pause between (ms)", 0, 500}, {L"Gain (%)", 0, 200}, {L"Minimum (%)", 0, 40},
};

struct Preset { const wchar_t* name; Pulse pulse; };
const Preset kPresets[] = {
    {L"Move (change of option)", Pulse::Move}, {L"Confirm", Pulse::Confirm}, {L"Back", Pulse::Back}, {L"L1", Pulse::Left},
    {L"R1", Pulse::Right}, {L"Update page appears", Pulse::Notice}, {L"Update done", Pulse::Done}, {L"Update failed", Pulse::Failed},
};

HWND g_window, g_preset, g_parts, g_curve, g_urgent, g_line, g_status;
HFONT g_font;
int g_dpi = 96;
Effect g_effect;
int g_part;
int g_padShown = -1;   // whose calibration the sliders show: 0 Sony, 1 Xbox

int S(int v) { return MulDiv(v, g_dpi, 96); }
RECT graphRect() { return {S(470), S(16), S(884), S(250)}; }

HWND make(const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id = 0) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, S(x), S(y), S(w), S(h), g_window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             GetModuleHandleW(nullptr), nullptr);
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
    return c;
}

void label(const wchar_t* text, int x, int y, int w) { make(L"STATIC", text, 0, x, y, w, 20); }

void slider(int i, int x, int y, int labelWidth) {
    Slider& s = g_sliders[i];
    label(s.label, x, y + 4, labelWidth);
    s.bar = make(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, x + labelWidth, y, 280, 28);
    SendMessageW(s.bar, TBM_SETRANGEMIN, FALSE, s.low);
    SendMessageW(s.bar, TBM_SETRANGEMAX, TRUE, s.high);
    SendMessageW(s.bar, TBM_SETPAGESIZE, 0, s.high > 100 ? 10 : 5);
    s.value = make(L"STATIC", L"", SS_RIGHT, x + labelWidth + 282, y + 4, 42, 20);
}

int get(int i) { return static_cast<int>(SendMessageW(g_sliders[i].bar, TBM_GETPOS, 0, 0)); }
void set(int i, int v) { SendMessageW(g_sliders[i].bar, TBM_SETPOS, TRUE, v); }

// Everything that shows the effect, but not the sliders that shape it.
void show() {
    for (int i = 0; i < kSliders; i++) SetWindowTextW(g_sliders[i].value, std::to_wstring(get(i)).c_str());
    SendMessageW(g_parts, LB_RESETCONTENT, 0, 0);
    for (size_t i = 0; i < g_effect.parts.size(); i++) {
        const Part& p = g_effect.parts[i];
        wchar_t text[120];
        swprintf(text, 120, L"%zu.  %d ms    left %d to %d    right %d to %d", i + 1, p.ms, p.left[0], p.left[1], p.right[0], p.right[1]);
        SendMessageW(g_parts, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
    }
    SendMessageW(g_parts, LB_SETCURSEL, g_part, 0);
    std::string code = vp::rumble::code(g_effect);
    SetWindowTextW(g_line, std::wstring(code.begin(), code.end()).c_str());
    RECT r = graphRect();
    r.bottom += S(30);
    InvalidateRect(g_window, &r, FALSE);
}

// The sliders take the values of the chosen part.
void load() {
    g_part = (std::max)(0, (std::min)(g_part, static_cast<int>(g_effect.parts.size()) - 1));
    const Part& p = g_effect.parts[g_part];
    const int values[] = {p.left[0], p.left[1], p.right[0], p.right[1], p.ms, p.delay, p.tremolo, p.duty, g_effect.times, g_effect.gap};
    for (int i = LeftStart; i <= Pause; i++) set(i, values[i]);
    SendMessageW(g_curve, CB_SETCURSEL, static_cast<int>(p.curve), 0);
    SendMessageW(g_urgent, BM_SETCHECK, g_effect.priority ? BST_CHECKED : BST_UNCHECKED, 0);
    show();
}

// The chosen part takes the values of the sliders.
void store() {
    Part& p = g_effect.parts[g_part];
    p.left[0] = get(LeftStart);
    p.left[1] = get(LeftEnd);
    p.right[0] = get(RightStart);
    p.right[1] = get(RightEnd);
    p.ms = get(Duration);
    p.delay = get(Wait);
    p.tremolo = get(Tremolo);
    p.duty = get(Duty);
    p.curve = static_cast<Curve>(SendMessageW(g_curve, CB_GETCURSEL, 0, 0));
    g_effect.times = get(Repeats);
    g_effect.gap = get(Pause);
    g_effect.priority = SendMessageW(g_urgent, BM_GETCHECK, 0, 0) == BST_CHECKED ? 1 : 0;
    vp::rumble::Calibration& c = vp::rumble::calibration(g_padShown == 1);
    c.gain = get(Gain);
    c.minimum = get(Minimum);
    show();
}

void shape(int id) {
    Part& p = g_effect.parts[g_part];
    int l = (std::max)(p.left[0], p.left[1]), r = (std::max)(p.right[0], p.right[1]), both = (std::max)(l, r);
    Effect one;
    one.parts = {p};
    one = one.sides(l, r);
    if (id == IdFadeOut) one = one.fadeOut();
    if (id == IdFadeIn) one = one.fadeIn();
    if (id == IdRight) one = one.both(both).sweepRight();
    if (id == IdLeft) one = one.both(both).sweepLeft();
    if (id == IdSwell) one = one.swell();   // two parts: up, then down
    g_effect.parts.erase(g_effect.parts.begin() + g_part);
    g_effect.parts.insert(g_effect.parts.begin() + g_part, one.parts.begin(), one.parts.end());
    load();
}

// Lab pulses are of the highest priority, so that a new try always takes the place of the one before.
void tryOut(Effect e) {
    e.priority = 2;
    vp::rumble::play(e);
}

void copyLine() {
    std::string code = vp::rumble::code(g_effect);
    std::wstring text(code.begin(), code.end());
    if (!OpenClipboard(g_window)) return;
    EmptyClipboard();
    if (HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t))) {
        memcpy(GlobalLock(memory), text.c_str(), (text.size() + 1) * sizeof(wchar_t));
        GlobalUnlock(memory);
        SetClipboardData(CF_UNICODETEXT, memory);
    }
    CloseClipboard();
}

// The strength of each side over the effect's time, 0 at the bottom and 100 % at the top.
void graph(HDC screen) {
    RECT r = graphRect();
    int w = r.right - r.left, h = r.bottom - r.top, foot = S(24);
    HDC dc = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateCompatibleBitmap(screen, w, h + foot);
    HGDIOBJ oldBmp = SelectObject(dc, bmp), oldFont = SelectObject(dc, g_font);
    RECT all{0, 0, w, h + foot}, area{0, 0, w, h};
    FillRect(dc, &all, GetSysColorBrush(COLOR_BTNFACE));
    FillRect(dc, &area, GetSysColorBrush(COLOR_WINDOW));
    HPEN grid = CreatePen(PS_SOLID, 1, RGB(225, 225, 230));
    HGDIOBJ oldPen = SelectObject(dc, grid);
    for (int i = 1; i < 4; i++) { MoveToEx(dc, 0, h * i / 4, nullptr); LineTo(dc, w, h * i / 4); }
    const COLORREF colours[2] = {RGB(214, 51, 132), RGB(13, 148, 136)};
    int total = vp::rumble::length(g_effect);
    for (int side = 1; side >= 0; side--) {   // left on top
        std::vector<POINT> line;
        for (int x = 0; x < w; x++) {
            vp::rumble::Level level = vp::rumble::sample(g_effect, static_cast<int>(static_cast<long long>(x) * total / w));
            line.push_back({x, h - 1 - (side ? level.right : level.left) * (h - 2) / 255});
        }
        HPEN pen = CreatePen(PS_SOLID, S(2), colours[side]);
        SelectObject(dc, pen);
        Polyline(dc, line.data(), static_cast<int>(line.size()));
        SelectObject(dc, grid);
        DeleteObject(pen);
    }
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, colours[0]);
    TextOutW(dc, 0, h + S(5), L"Left (heavy)", 12);
    SetTextColor(dc, colours[1]);
    TextOutW(dc, S(110), h + S(5), L"Right (light)", 13);
    SetTextColor(dc, GetSysColor(COLOR_BTNTEXT));
    std::wstring ms = L"Top is 100 %. Whole length " + std::to_wstring(total) + L" ms";
    RECT right{S(200), h + S(5), w, h + foot};
    DrawTextW(dc, ms.c_str(), -1, &right, DT_RIGHT | DT_SINGLELINE);
    BitBlt(screen, r.left, r.top, w, h + foot, dc, 0, 0, SRCCOPY);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldFont);
    SelectObject(dc, oldBmp);
    DeleteObject(grid);
    DeleteObject(bmp);
    DeleteDC(dc);
}

void build() {
    label(L"Effect", 16, 20, 90);
    g_preset = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 130, 16, 220, 240, IdPreset);
    for (const Preset& p : kPresets) SendMessageW(g_preset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(p.name));
    label(L"Parts, in order", 16, 52, 110);
    g_parts = make(L"LISTBOX", L"", LBS_NOTIFY | WS_BORDER | WS_VSCROLL | WS_TABSTOP, 130, 50, 232, 76, IdParts);
    make(L"BUTTON", L"Add part", WS_TABSTOP, 370, 50, 86, 28, IdAdd);
    make(L"BUTTON", L"Remove", WS_TABSTOP, 370, 82, 86, 28, IdRemove);
    for (int i = LeftStart; i <= Pause; i++) slider(i, 16, 134 + i * 30, 114);
    label(L"Gradient curve", 16, 442, 110);
    g_curve = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 130, 438, 220, 120, IdCurve);
    for (const wchar_t* c : {L"Even", L"Holds, then changes fast", L"Changes fast, then settles"}) SendMessageW(g_curve, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(c));
    g_urgent = make(L"BUTTON", L"Urgent: ordinary pulses do not cut it off", BS_AUTOCHECKBOX | WS_TABSTOP, 130, 470, 320, 24, IdUrgent);
    label(L"Shape the part", 16, 506, 110);
    const wchar_t* shapes[] = {L"Flat", L"Fade out", L"Fade in", L"Swell", L"Sweep to right", L"Sweep to left"};
    for (int i = 0; i < 6; i++) make(L"BUTTON", shapes[i], WS_TABSTOP, 130 + (i % 3) * 110, 502 + (i / 3) * 34, 106, 28, IdFlat + i);

    make(L"BUTTON", L"Play  (Space, or Cross / A on the pad)", BS_DEFPUSHBUTTON | WS_TABSTOP, 470, 290, 310, 40, IdPlay);
    make(L"BUTTON", L"Stop", WS_TABSTOP, 788, 290, 96, 40, IdStop);
    g_status = make(L"STATIC", L"", 0, 470, 338, 414, 36);
    label(L"Calibration of this kind of pad", 470, 380, 300);
    slider(Gain, 470, 402, 90);
    slider(Minimum, 470, 432, 90);
    label(L"The line that builds this effect", 470, 474, 300);
    g_line = make(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_BORDER | WS_VSCROLL | WS_TABSTOP, 470, 496, 414, 80);
    make(L"BUTTON", L"Copy line", WS_TABSTOP, 470, 584, 120, 30, IdCopy);
}

// Which pad is there, and what the player last said about it. The calibration sliders follow the pad.
void watch() {
    static bool wasA;
    XINPUT_STATE s;
    bool a = false, xbox = vp::devices::plugged() == vp::devices::Kind::Xbox;
    for (DWORD i = 0; i < 4; i++) a = a || (XInputGetState(i, &s) == ERROR_SUCCESS && (s.Gamepad.wButtons & XINPUT_GAMEPAD_A));
    if (a && !wasA) tryOut(g_effect);
    wasA = a;
    if (g_padShown != static_cast<int>(xbox)) {
        g_padShown = xbox;
        set(Gain, vp::rumble::calibration(xbox).gain);
        set(Minimum, vp::rumble::calibration(xbox).minimum);
        show();
    }
    static std::wstring said;
    AcquireSRWLockShared(&g_noteLock);
    std::string note = g_note;
    ReleaseSRWLockShared(&g_noteLock);
    std::wstring now = std::wstring(xbox ? L"Pad: Xbox (XInput)." : L"Pad: PlayStation (HID).") + L" " + std::wstring(note.begin(), note.end());
    if (now != said) SetWindowTextW(g_status, (said = now).c_str());
}

// Cross on a Sony pad, read from its input reports, so the effect can be tried with both hands on the pad.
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
    // Where the face buttons are: it depends on the pad and on the report (USB, Bluetooth, or Bluetooth's short one).
    DWORD at = report[0] == 0x31 ? 9 : report[0] == 0x11 ? 7 : dualSense && length >= 64 ? 8 : 5;
    if (length <= at) return;
    static bool was;
    bool cross = (report[at] & 0x20) != 0;
    if (cross && !was) tryOut(g_effect);
    was = cross;
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_HSCROLL:
        if (l) store();
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(w), code = HIWORD(w);
        if (id == IdPreset && code == CBN_SELCHANGE) {
            g_effect = vp::rumble::effect(kPresets[SendMessageW(g_preset, CB_GETCURSEL, 0, 0)].pulse);
            g_part = 0;
            load();
        } else if (id == IdParts && code == LBN_SELCHANGE) {
            g_part = static_cast<int>(SendMessageW(g_parts, LB_GETCURSEL, 0, 0));
            load();
        } else if ((id == IdCurve && code == CBN_SELCHANGE) || (id == IdUrgent && code == BN_CLICKED)) store();
        else if (code != BN_CLICKED) break;
        else if (id == IdAdd) {
            Part next = g_effect.parts[g_part];
            next.delay = 70;
            g_effect.parts.insert(g_effect.parts.begin() + ++g_part, next);
            load();
        } else if (id == IdRemove && g_effect.parts.size() > 1) {
            g_effect.parts.erase(g_effect.parts.begin() + g_part);
            load();
        } else if (id >= IdFlat && id <= IdLeft) shape(id);
        else if (id == IdPlay) tryOut(g_effect);
        else if (id == IdStop) tryOut(Effect().ms(1));
        else if (id == IdCopy) copyLine();
        return 0;
    }
    case WM_TIMER: watch(); return 0;
    case WM_INPUT: rawInput(reinterpret_cast<HRAWINPUT>(l)); break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        graph(dc);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_DESTROY:
        vp::rumble::play(Effect().ms(1).urgent());
        vp::rumble::finish();   // no motor is left running behind a closed window
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int shown) {
    SetProcessDPIAware();
    HDC screen = GetDC(nullptr);
    g_dpi = GetDeviceCaps(screen, LOGPIXELSX);
    ReleaseDC(nullptr, screen);
    INITCOMMONCONTROLSEX controls{sizeof controls, ICC_BAR_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    NONCLIENTMETRICSW metrics{sizeof metrics};
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof metrics, &metrics, 0);
    g_font = CreateFontIndirectW(&metrics.lfMessageFont);

    WNDCLASSW wc{};
    wc.lpfnWndProc = proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wc.lpszClassName = L"VicePatchVibrationLab";
    RegisterClassW(&wc);
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT r{0, 0, S(900), S(626)};
    AdjustWindowRectEx(&r, style, FALSE, 0);
    g_window = CreateWindowExW(0, wc.lpszClassName, L"Vice Patch vibration lab", style, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                               nullptr, nullptr, instance, nullptr);
    build();
    SendMessageW(g_preset, CB_SETCURSEL, 1, 0);
    g_effect = vp::rumble::effect(Pulse::Confirm);
    load();
    watch();
    SetTimer(g_window, 1, 30, nullptr);
    RAWINPUTDEVICE pad{1, 5, 0, g_window};
    RegisterRawInputDevices(&pad, 1, sizeof pad);
    ShowWindow(g_window, shown);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_SPACE) {   // Space plays, whatever control has the focus
            if (!(msg.lParam & (1 << 30))) tryOut(g_effect);
            continue;
        }
        if (msg.message == WM_KEYUP && msg.wParam == VK_SPACE) continue;
        if (IsDialogMessageW(g_window, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
