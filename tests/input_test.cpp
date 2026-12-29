// Which kind of input was used last (src/shared/input.cpp), with stand-ins for the devices and for the launcher's last-input byte.
#include "../src/shared/input.cpp"
#include "check.h"
#include <vector>

static vp::devices::Kind g_last, g_plugged;
static std::vector<int> g_notes;
namespace vp::devices {
void start() {}
void poll() {}
Kind last() { return g_last; }
Kind plugged() { return g_plugged; }
}
namespace vp::lastinput {
void note(Kind kind) { g_notes.push_back(kind); }
}

int main() {
    using vp::Device;
    using K = vp::devices::Kind;
    vp::updateInput();
    CHECK(vp::lastDevice() == Device::KeyboardMouse && !vp::lastPadIsPlayStation());
    CHECK(g_notes == std::vector<int>{vp::lastinput::KeyboardMouse});

    g_plugged = K::PlayStation;          // before any input, the pad that is plugged in counts
    vp::updateInput();
    CHECK(vp::lastDevice() == Device::Pad && vp::lastPadIsPlayStation());
    CHECK(g_notes.back() == vp::lastinput::PlayStationPad);
    vp::updateInput();
    CHECK(g_notes.size() == 2);          // nothing changed: the byte is not written again

    g_last = K::KeyboardMouse;           // input wins over what is only plugged in
    vp::updateInput();
    CHECK(vp::lastDevice() == Device::KeyboardMouse && !vp::lastPadIsPlayStation());
    g_last = K::Xbox;
    vp::updateInput();
    CHECK(vp::lastDevice() == Device::Pad && !vp::lastPadIsPlayStation() && g_notes.back() == vp::lastinput::Pad);

    CHECK(!vp::pointerHidden());
    vp::hidePointer(true);
    CHECK(vp::pointerHidden());
    vp::hidePointer(false);
    CHECK(!vp::pointerHidden());
    return report("input_test");
}
