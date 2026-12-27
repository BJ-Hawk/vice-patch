// The newest of keyboard, Xbox pad and PlayStation pad (src/shared/devices.cpp). The times are set by hand; no device is read.
#include "../src/shared/devices.cpp"
#include "check.h"

int main() {
    using namespace vp::devices;
    CHECK(last() == Kind::None && plugged() == Kind::None);
    g_kbmAt = 10;
    CHECK(last() == Kind::KeyboardMouse);
    g_padAt[1] = 20;
    CHECK(last() == Kind::Xbox);
    g_padAt[2] = 30;
    CHECK(last() == Kind::PlayStation);
    g_kbmAt = 40;
    CHECK(last() == Kind::KeyboardMouse);
    g_padAt[2] = 40;                     // at the same moment the pad wins: a press is what a remapper also types
    CHECK(last() == Kind::PlayStation);

    g_xinputOn = true;
    CHECK(plugged() == Kind::Xbox);      // a pad only XInput sees
    g_plugged = Kind::PlayStation;
    CHECK(plugged() == Kind::PlayStation);
    return report("devices_test");
}
