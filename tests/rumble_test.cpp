// The pad's vibration (src/shared/rumble.cpp): the report each Sony pad takes, which pad gets a pulse and when the motors rest. XInput
// and the pad in use are stand-ins, so no pad moves.
#include <windows.h>
#include <xinput.h>
#include <vector>
static std::vector<WORD> g_left;   // what the heavy (left) motor was told, for slot 0
static WORD g_right;               // and the light (right) one, last
static int g_writes;
static DWORD WINAPI fakeSet(DWORD index, XINPUT_VIBRATION* v) {
    g_writes++;
    if (!index) { g_left.push_back(v->wLeftMotorSpeed); g_right = v->wRightMotorSpeed; }
    return ERROR_SUCCESS;
}
#define XInputSetState fakeSet
#include "../src/shared/rumble.cpp"
#include "check.h"

static vp::devices::Kind g_last = vp::devices::Kind::None, g_plugged = vp::devices::Kind::None;
namespace vp::devices {
Kind last() { return g_last; }
Kind plugged() { return g_plugged; }
}

int main() {
    using namespace vp::rumble;
    using vp::devices::Kind;

    std::vector<uint8_t> r = sonyReport(0x0CE6, false, 200, 20, 5);
    CHECK(r.size() == 48 && r[0] == 0x02 && r[1] == 0x03 && r[2] == 0 && r[3] == 20 && r[4] == 200);
    r = sonyReport(0x0DF2, true, 200, 20, 5);
    CHECK(r.size() == 78 && r[0] == 0x31 && r[1] == 0x50 && r[2] == 0x10 && r[3] == 0x03 && r[5] == 20 && r[6] == 200);
    CHECK(r[74] == 0x10 && r[75] == 0x06 && r[76] == 0xA4 && r[77] == 0xE4);   // CRC-32 of 0xA2 and the first 74 bytes
    for (uint16_t product : {0x05C4, 0x09CC, 0x0BA0}) {
        r = sonyReport(product, false, 200, 20, 0);
        CHECK(r.size() == 32 && r[0] == 0x05 && r[1] == 0x01 && r[4] == 20 && r[5] == 200);
    }
    r = sonyReport(0x09CC, true, 200, 20, 0);
    CHECK(r.size() == 78 && r[0] == 0x11 && r[1] == 0xC0 && r[3] == 0x01 && r[6] == 20 && r[7] == 200);
    CHECK(r[74] == 0x3F && r[75] == 0xC5 && r[76] == 0xBD && r[77] == 0xBB);
    CHECK(sonyReport(0x1234, false, 1, 1, 0).empty());

    // Only a pad in use shakes: not before any pad, and not while the keyboard or mouse is what the player uses.
    play(Pulse::Confirm);
    CHECK(g_writes == 0);
    g_last = Kind::KeyboardMouse;
    g_plugged = Kind::Xbox;
    play(Pulse::Confirm);
    CHECK(g_writes == 0);
    g_last = Kind::None;   // a pad plugged in and nothing pressed yet counts
    play(Pulse::Confirm);
    CHECK(g_writes == 4 && g_left.back() == kConfirm[0].strong * 257);

    // The motors rest when the pulse is over, once.
    ULONGLONG now = GetTickCount64();
    tick(now);
    CHECK(g_writes == 4);
    tick(now + 1000);
    CHECK(g_writes == 8 && g_left.back() == 0);
    tick(now + 2000);
    CHECK(g_writes == 8);

    // A pattern of several steps goes through them.
    g_last = Kind::Xbox;
    g_left.clear();
    play(Pulse::Done);
    for (now = GetTickCount64() + 1000; g_steps; now += 1000) tick(now);
    CHECK((g_left == std::vector<WORD>{0, 0, static_cast<WORD>(kDone[2].strong * 257), 0}));

    // finish() does not return with a motor running.
    g_left.clear();
    ULONGLONG began = GetTickCount64();
    play(Pulse::Confirm);
    finish();
    CHECK(g_left.back() == 0 && GetTickCount64() - began >= kConfirm[0].ms);

    // A new pulse takes the place of the one going on.
    play(Pulse::Failed);
    play(Pulse::Move);
    CHECK(g_steps == kMove && g_left.back() == 0);   // the move is the light motor alone
    finish();

    // L1 and R1 shake one side each.
    play(Pulse::Left);
    CHECK(g_left.back() > 0 && g_right == 0);
    play(Pulse::Right);
    CHECK(g_left.back() == 0 && g_right > 0);
    finish();
    return report("rumble_test");
}
