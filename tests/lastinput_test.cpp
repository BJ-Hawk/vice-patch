// Finding the launcher's last-input byte (src/shared/lastinput.cpp): the one address that code stores 1, 2 and 3 to. Here the test itself
// is the host image.
#include "../src/shared/lastinput.cpp"
#include "check.h"

volatile uint8_t g_launcherByte, g_onlyOne;

void setKind(int k) {   // the shape the launcher's code has: mov byte ptr [rip+disp], imm8
    if (k == 1) g_launcherByte = 1;
    else if (k == 2) g_launcherByte = 2;
    else g_launcherByte = 3;
    g_onlyOne = 1;      // a byte that never gets all three is not the one
}

int main() {
    using namespace vp::lastinput;
    setKind(0);
    g_launcherByte = 0;
    CHECK(find() == const_cast<uint8_t*>(&g_launcherByte));
    CHECK(value() == 0);
    note(PlayStationPad);
    CHECK(g_launcherByte == 3 && value() == 3);
    note(KeyboardMouse);
    CHECK(g_launcherByte == 1);
    g_launcherByte = 9;        // not a kind: this is something else, left alone
    note(Pad);
    CHECK(g_launcherByte == 9);
    return report("lastinput_test");
}
