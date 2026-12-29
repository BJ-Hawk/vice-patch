// The pad's buttons, and what the program tells the mod's player about the pad. No motor is run.
#include "check.h"
#include "app/state.h"
#include "input/pads.h"
#include "shared/log.h"

using namespace vp::voltz;

static void reports() {
    BYTE report[80] = {};
    auto at = [&](BYTE id, DWORD length, bool dualSense) {
        report[0] = id;
        return faceByte(report, length, dualSense);
    };
    CHECK(at(0x01, 64, true) == 8);    // DualSense, USB
    CHECK(at(0x31, 78, true) == 9);    // DualSense, Bluetooth
    CHECK(at(0x01, 10, true) == 5);    // DualSense, Bluetooth's short report
    CHECK(at(0x01, 64, false) == 5);   // DualShock 4, USB
    CHECK(at(0x11, 78, false) == 7);   // DualShock 4, Bluetooth
    CHECK(at(0x01, 6, false) == 5);
    CHECK(at(0x01, 5, false) == -1);   // too short to hold them
    CHECK(at(0x31, 9, true) == -1);
    CHECK(at(0x11, 7, false) == -1);
    CHECK(faceByte(nullptr, 0, false) == -1);
}

static void player() {
    g_refused = false;
    vp::log("rumble: the Sony pad did not take the report (error %lu)", 5ul);
    CHECK(g_refused);
    vp::log("rumble: Sony pad %04x over %s", 0, "USB");
    CHECK(!g_refused);
    for (Pad pad : {Pad::None, Pad::Xbox, Pad::PlayStation}) {
        g_pad = pad;
        CHECK(vp::devices::plugged() == pad && vp::devices::last() == pad);
    }
    g_pad = Pad::None;
}

static void buttons() {
    g_doc = Doc();
    HWND other = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);

    // Another program in front: the pad is its business.
    g_window = other;
    g_message = Text::Count;
    for (int i = 0; i < 3; i++) padButton(i);
    CHECK(g_doc.ab == 0 && g_message == Text::Count);

    // In front, whatever window that is here.
    g_window = GetForegroundWindow();
    padButton(2);
    CHECK(g_doc.ab == 1);
    padButton(2);
    CHECK(g_doc.ab == 0);
    padButton(0);
    CHECK(g_message == Text::NoPad);
    g_playEnd = 1;
    padButton(1);
    CHECK(g_playEnd == 0);

    // The pad is in the hands: its button does not wait, and takes the place of a play that was.
    g_waits = true;
    play();
    CHECK(g_countUntil);
    g_message = Text::Count;
    padButton(0);
    CHECK(!g_countUntil && g_message == Text::NoPad);
    play();
    padButton(1);
    CHECK(!g_countUntil);
    g_waits = false;
    // And it loops like Play, until the pad's Stop.
    g_loop = true;
    g_pad = Pad::Xbox;
    current() = vp::rumble::Effect().ms(20);   // of no strength: no motor runs
    padButton(0);
    CHECK(g_looping);
    padButton(1);
    CHECK(!g_looping);
    g_loop = false;
    g_pad = Pad::None;
    vp::rumble::finish();

    g_over = Over::Languages;
    padButton(2);
    g_over = Over::None;
    g_menu = 0;
    padButton(2);
    g_menu = -1;
    CHECK(g_doc.ab == 0);

    g_window = other;
    rawInput(nullptr);   // no report: nothing happens
    g_message = Text::Count;
    detect();
    CHECK(g_pad == Pad::None || g_pad == Pad::Xbox || g_pad == Pad::PlayStation);
    for (int i = 0; i < 3; i++) pollPads();
    CHECK(g_doc.ab == 0 && g_message == Text::Count);
    g_window = nullptr;
    DestroyWindow(other);
}

int main() {
    reports();
    player();
    buttons();
    return done("pads_test");
}
