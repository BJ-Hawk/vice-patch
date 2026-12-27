// Which row of the pause list is selected, and drawing it plain while one of ours is lit (src/shared/pausemenu.cpp). The list is plain
// memory laid out as the code reads it.
#include "../src/shared/pausemenu.cpp"
#include "check.h"
#include <cstdlib>
#include <thread>

static uint8_t* g_fakeImage;
static uintptr_t g_list, g_component;
static void (*g_read)();
namespace game {
uintptr_t base() { return reinterpret_cast<uintptr_t>(g_fakeImage); }
bool copy(void* dst, uintptr_t src, size_t n) {
    __try { memcpy(dst, reinterpret_cast<const void*>(src), n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
uintptr_t hudComponent(uint32_t) { return g_component; }
}
namespace vp::pausehook { uintptr_t list() { return g_list; } }
namespace vp::inputblock { void onGameRead(void (*fn)()) { g_read = fn; } }

namespace {
using namespace vp::pausemenu;
template <class T> T& field(void* n, size_t off) { return *reinterpret_cast<T*>(static_cast<uint8_t*>(n) + off); }
void* node(uintptr_t vtable) {
    void* n = calloc(1, 0x200);
    field<uint64_t>(n, 0) = reinterpret_cast<uintptr_t>(g_fakeImage) + vtable;
    return n;
}
struct List {
    void* self = node(0x100);
    void** rows = static_cast<void**>(calloc(64, sizeof(void*)));
    void* highlight[64] = {};
    List(int count) {
        field<int32_t>(self, kChildrenCount) = count;
        field<void*>(self, kChildren) = rows;
        for (int i = 0; i < count; i++) {
            void* row = node(kRowWidget);
            void** kids = static_cast<void**>(calloc(1, sizeof(void*)));
            highlight[i] = node(kHighlight);
            kids[0] = highlight[i];
            field<uint8_t>(row, 0x155) = 1;
            field<int32_t>(row, kChildrenCount) = 1;
            field<void*>(row, kChildren) = kids;
            rows[i] = row;
        }
        select(-1);
    }
    uint32_t& key(int i) { return field<uint32_t>(highlight[i], 0x12c); }
    void select(int which) {
        for (int i = 0; i < field<int32_t>(self, kChildrenCount); i++) if (highlight[i]) key(i) = i == which ? 0xAAAA : 0x1111;
    }
    uintptr_t at() const { return reinterpret_cast<uintptr_t>(self); }
};
}  // namespace

int main() {
    g_fakeImage = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x700000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    reinterpret_cast<IMAGE_DOS_HEADER*>(g_fakeImage)->e_lfanew = 0x80;
    reinterpret_cast<IMAGE_NT_HEADERS*>(g_fakeImage + 0x80)->OptionalHeader.SizeOfImage = 0x10000000;
    g_fakeImage[kRefreshState] = 0xC3;   // the game's redraw: nothing to do here

    CHECK(selectedRow() == -1 && !listVisible() && !alive() && !known());

    List six(6);
    g_list = six.at();
    six.select(3);
    CHECK(listVisible() && alive() && known() && selectedRow() == 3);
    six.select(0); CHECK(selectedRow() == 0);
    six.select(5); CHECK(selectedRow() == 5);
    six.select(-1);
    CHECK(selectedRow() == -1);              // none stands out
    six.select(2);
    six.key(4) = 0xBBBB;
    CHECK(selectedRow() == -1);              // two stand out: the menu is between states
    six.select(2);

    // A submenu hides the rows: the list stands but is not on screen.
    for (int i = 0; i < 6; i++) field<uint8_t>(six.rows[i], 0x155) = 0;
    CHECK(!listVisible() && alive());
    for (int i = 0; i < 6; i++) field<uint8_t>(six.rows[i], 0x155) = 1;

    // The selected row is given an unselected neighbour's look, and gets its own back.
    six.select(3);
    CHECK(!deselect(-1) && !deselect(6));
    CHECK(deselect(3) && g_read);
    g_read();                                // the game reads the pad: the change is applied there
    CHECK(six.key(3) == 0x1111);
    std::atomic<bool> done{false};
    std::thread padThread([&] { while (!done) { g_read(); Sleep(5); } });
    restore();
    done = true;
    padThread.join();
    CHECK(six.key(3) == 0xAAAA);

    // The game's six and the two added rows; a hidden panel that follows the rows is not one.
    List eight(9);
    field<uint64_t>(eight.rows[8], 0) = reinterpret_cast<uintptr_t>(g_fakeImage) + 0x200;
    g_list = eight.at();
    eight.select(6);
    CHECK(selectedRow() == 6);
    eight.select(7);
    CHECK(selectedRow() == 7);

    List five(5);
    g_list = 0;
    g_addr = five.at();
    CHECK(selectedRow() == -1 && !listVisible());   // too few rows: not the pause list

    // Without the hook's note, the list is searched for from the pause component.
    List found(6);
    found.select(1);
    void* component = node(0x300);
    void* holder = node(0x400);
    field<void*>(component, 3 * 8) = holder;
    field<void*>(holder, 5 * 8) = found.self;
    g_component = reinterpret_cast<uintptr_t>(component);
    g_addr = 0;
    search();
    for (int i = 0; i < 500 && g_searching; i++) Sleep(10);
    CHECK(!g_searching && known() && selectedRow() == 1);
    g_addr = 0;
    CHECK(selectedRow() == 1);                      // by the path, without searching again
    return report("pausemenu_test");
}
