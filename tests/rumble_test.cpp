// The pad's vibration (src/shared/effect.cpp and rumble.cpp): what an effect does over time, the report each Sony pad takes, which pad
// gets a pulse and that its motors rest afterwards. XInput and the pad in use are stand-ins, so no pad moves.
#include <windows.h>
#include <xinput.h>
#include <vector>
struct Told { WORD left, right; };
static std::vector<Told> g_told;   // what slot 0's motors were told; written by the driving thread, read once it rests
static DWORD WINAPI fakeSet(DWORD index, XINPUT_VIBRATION* v) {
    if (!index) g_told.push_back({v->wLeftMotorSpeed, v->wRightMotorSpeed});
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

using namespace vp::rumble;
using vp::devices::Kind;

static int motor(int percent) { return (percent * 255 + 50) / 100; }

static void effects() {
    Effect flat = Effect().ms(100).sides(100, 40);
    CHECK(length(flat) == 100 && sample(flat, 0).left == 255 && sample(flat, 99).left == 255 && sample(flat, 0).right == motor(40));
    CHECK(sample(flat, 100).left == 0 && sample(flat, -1).left == 0);

    Effect fading = Effect().ms(100).left(100).fadeOut();
    CHECK(sample(fading, 0).left == 255 && sample(fading, 50).left == motor(50) && sample(fading, 99).left <= motor(2));
    Effect rising = Effect().ms(100).right(80).fadeIn();
    CHECK(sample(rising, 0).right == 0 && sample(rising, 50).right == motor(40));
    CHECK(sample(fading.along(Curve::Accelerate), 50).left == motor(75));    // holds on, then drops
    CHECK(sample(fading.along(Curve::Decelerate), 50).left == motor(25));    // drops at once, then tails off

    Effect swelling = Effect().ms(200).both(60).swell();
    CHECK(length(swelling) == 200 && sample(swelling, 0).left == 0 && sample(swelling, 100).left == motor(60) && sample(swelling, 150).left == motor(30));

    Effect sweeping = Effect().ms(100).both(50).sweepRight();
    CHECK(sample(sweeping, 0).left == motor(50) && sample(sweeping, 0).right == 0 && sample(sweeping, 50).left == sample(sweeping, 50).right);
    CHECK(sample(sweeping, 99).left <= motor(1) && sample(sweeping, 99).right >= motor(49));
    CHECK(sample(Effect().ms(100).both(50).sweepLeft(), 0).right == motor(50));

    Effect twice = Effect().after(10).ms(20).left(50).repeat(2, 30);
    CHECK(length(twice) == 90);
    CHECK(!sample(twice, 5).left && sample(twice, 15).left && !sample(twice, 45).left && !sample(twice, 65).left && sample(twice, 75).left);

    Effect shaking = Effect().ms(200).left(50).tremolo(10, 30);   // 100 ms turns, on for the first 30
    CHECK(sample(shaking, 0).left && !sample(shaking, 30).left && sample(shaking, 100).left && !sample(shaking, 199).left);

    Effect two = Effect().ms(10).left(20).then(Effect().after(5).ms(10).right(30).urgent());
    CHECK(length(two) == 25 && two.priority == 1 && sample(two, 0).left && !sample(two, 12).left && sample(two, 20).right);

    Level l = calibrate({100, 0}, {100, 20});
    CHECK(l.left == 51 + 100 * 204 / 255 && l.right == 0);   // silence stays silence, whatever the minimum
    CHECK(calibrate({200, 255}, {50, 0}).left == 100 && calibrate({200, 255}, {200, 0}).right == 255);

    CHECK(code(Effect().ms(35).left(16)) == "Effect().ms(35).left(16)");
    CHECK(code(Effect().ms(150).both(60).fadeOut().along(Curve::Decelerate)) == "Effect().ms(150).both(60).fadeOut().along(Curve::Decelerate)");
    CHECK(code(Effect().ms(35).right(14).then(Effect().after(70).ms(35).sides(14, 24)).urgent()) ==
          "Effect().ms(35).right(14).then(Effect().after(70).ms(35).sides(14, 24)).urgent()");
    CHECK(code(Effect().ms(80).sides(10, 0).endingAt(0, 20).tremolo(8, 40).repeat(3, 25)) ==
          "Effect().ms(80).left(10).endingAt(0, 20).tremolo(8, 40).repeat(3, 25)");
}

static void reports() {
    std::vector<uint8_t> r = sonyReport(0x0CE6, false, 200, 20, 5);
    CHECK(r.size() == 48 && r[0] == 0x02 && r[1] == 0x03 && r[2] == 0 && r[3] == 20 && r[4] == 200);
    r = sonyReport(0x0DF2, true, 200, 20, 5);
    CHECK(r.size() == 78 && r[0] == 0x31 && r[1] == 0x50 && r[2] == 0x10 && r[3] == 0x03 && r[5] == 20 && r[6] == 200);
    CHECK(r[74] == 0x10 && r[75] == 0x06 && r[76] == 0xA4 && r[77] == 0xE4);   // CRC-32 of 0xA2 and the first 74 bytes
    r = sonyReport(0x0CE6, false, 200, 20, 5, true);   // the second vibration mode: its flag is further in, the first one's is off
    CHECK(r.size() == 48 && r[1] == 0x02 && r[39] == 0x04 && r[3] == 20 && r[4] == 200);
    r = sonyReport(0x0CE6, true, 200, 20, 5, true);
    CHECK(r.size() == 78 && r[3] == 0x02 && r[41] == 0x04 && r[5] == 20 && r[6] == 200);
    r = sonyReport(0x0CE6, false, 0, 0, 0, true, true);   // letting go: no flag of either mode
    CHECK(r.size() == 48 && r[0] == 0x02 && !r[1] && !r[39]);
    for (uint16_t product : {0x05C4, 0x09CC, 0x0BA0}) {
        r = sonyReport(product, false, 200, 20, 0);
        CHECK(r.size() == 32 && r[0] == 0x05 && r[1] == 0x01 && r[4] == 20 && r[5] == 200);
    }
    r = sonyReport(0x09CC, true, 200, 20, 0);
    CHECK(r.size() == 78 && r[0] == 0x11 && r[1] == 0xC0 && r[3] == 0x01 && r[6] == 20 && r[7] == 200);
    CHECK(r[74] == 0x3F && r[75] == 0xC5 && r[76] == 0xBD && r[77] == 0xBB);
    CHECK(sonyReport(0x1234, false, 1, 1, 0).empty());
}

// What the pad was told by the time it rests again.
static std::vector<Told> felt() {
    finish();
    std::vector<Told> told = g_told;
    g_told.clear();
    return told;
}

// The mod's own effects are shaped by hand in Voltz, so what they feel like is not checked: the player is, with effects made here.
static void pads() {
    const Effect press = Effect().ms(35).sides(6, 18), heavy = Effect().ms(35).left(16), light = Effect().ms(35).right(14);
    const Effect alarm = Effect().ms(105).sides(27, 16).urgent(), twice = Effect().ms(35).sides(8, 18).repeat(2, 90);

    // Only a pad in use shakes: not before any pad, and not while the keyboard or mouse is what the player uses.
    play(press);
    CHECK(felt().empty());
    g_last = Kind::KeyboardMouse;
    g_plugged = Kind::Xbox;
    play(press);
    CHECK(felt().empty());
    g_last = Kind::None;   // a pad plugged in and nothing pressed yet counts
    play(press);
    std::vector<Told> told = felt();
    CHECK(told.size() == 2 && told[0].left == motor(6) * 257 && told[0].right == motor(18) * 257 && !told[1].left && !told[1].right);
    g_last = Kind::Xbox;

    // Each side of an effect reaches its own motor.
    play(heavy);
    told = felt();
    CHECK(told.size() == 2 && told[0].left && !told[0].right);
    play(light);
    told = felt();
    CHECK(told.size() == 2 && !told[0].left && told[0].right);

    // Every one of the mod's own is felt, and leaves the motors still.
    for (int i = 0; i <= static_cast<int>(Pulse::Right); i++) {
        play(static_cast<Pulse>(i));
        Sleep(static_cast<DWORD>(length(effect(static_cast<Pulse>(i)))) + 50);
        told = felt();
        CHECK(!told.empty() && !told.back().left && !told.back().right);
    }

    // A double tap is felt twice, and every effect ends with the motors still.
    ULONGLONG began = GetTickCount64();
    play(twice);
    told = felt();
    CHECK(told.size() == 4 && told[0].right && !told[1].right && told[2].right && !told[3].right);
    CHECK(GetTickCount64() - began >= 140);

    // A gradient is told to the pad in steps.
    play(Effect().ms(120).left(80).fadeOut());
    told = felt();
    CHECK(told.size() > 5 && told[0].left > told[told.size() / 2].left && !told.back().left);

    // An ordinary pulse does not cut an urgent one off; an urgent one cuts an ordinary one.
    play(alarm);
    play(heavy);
    told = felt();
    CHECK(told.size() == 2 && told[0].left == motor(27) * 257);
    play(Effect().ms(60).left(50));
    play(alarm);
    told = felt();
    CHECK(told.size() >= 2 && told[told.size() - 2].left == motor(27) * 257);

    // finish() cuts a long effect short, and leaves nothing running.
    play(Effect().ms(60000).left(50));
    began = GetTickCount64();
    told = felt();
    CHECK(GetTickCount64() - began < 2000 && !told.empty() && !told.back().left);
}

// The last thing a DualSense is told after an effect: with the motors still held, the game's own haptics would stay off.
static void letGo() {
    wchar_t path[MAX_PATH + 8];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    wcscat(path, L".pad");   // a file stands in for the pad: it keeps what was written last
    HANDLE pad = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_FLAG_OVERLAPPED, nullptr);
    CHECK(pad != INVALID_HANDLE_VALUE);
    if (pad == INVALID_HANDLE_VALUE) return;   // with no stand-in, the effect would reach a real pad
    g_sony = {pad, 0x0CE6, false, 48, true};
    g_last = Kind::PlayStation;
    play(Effect().ms(35).both(50));
    finish();
    uint8_t told[48] = {};
    DWORD got = 0;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    ReadFile(file, told, sizeof told, &got, nullptr);
    CloseHandle(file);
    DeleteFileW(path);
    CHECK(got == 48 && told[0] == 0x02 && !told[1] && !told[39]);
}

int main() {
    effects();
    reports();
    pads();
    letGo();
    return report("rumble_test");
}
