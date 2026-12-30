// The page on the game's Settings screen (src/shared/nativesettings.cpp): nothing done on it reaches the game's settings, and only the
// screen that was asked for is taken. The game's functions are stand-ins.
#include "../src/shared/nativesettings.cpp"
#include "check.h"

using namespace vp::nativesettings;

static int g_told, g_restored, g_filled, g_tabs;
static uint64_t told(void*, void*, void*, void*) { g_told++; return 0; }
static uint64_t restored(void*, void*, void*, void*) { g_restored++; return 0; }
static uint64_t filled(void*, void*, void*, void*) { g_filled++; return 0; }
static void cleared(void*) {}
static void* boundWith() { return nullptr; }
static void bound(void*, int, void*, void*, const uint32_t*) {}
static void added(void*, const uint32_t*, uint32_t, uint32_t, uint32_t) { g_tabs++; }
static int g_drawn, g_marked;
static void drawn(void*) { g_drawn++; }
static void marked(void*) { g_marked++; }
// A row of ours on the page, and the one the screen has selected.
struct OurRow { uint8_t bytes[0x90]{}; };
static void* g_selected;
static bool rowAt(void*, uint32_t, void** row, int*, int*) { return (*row = g_selected) != nullptr; }

// Rows of the game's tabs, as findSources reads them: kind, hidden, not at its default, what it is about.
struct FakeRow {
    uint8_t bytes[0x70]{};
    FakeRow(uintptr_t kind, bool hidden, bool changed, uintptr_t field) {
        memcpy(bytes, &kind, sizeof kind);
        memcpy(bytes + 0x40, &field, sizeof field);
        bytes[0x38] = hidden;
        bytes[0x3A] = changed;
        bytes[0x6A] = 1;
    }
};
static FakeRow g_stock[] = {{kSwitchVt, false, true, 1}, {kSwitchVt, false, false, 2}, {kSwitchVt, true, false, 3},
                            {kFractionVt, false, true, 4}, {kFractionVt, true, false, 5}};
static void* g_stockList[] = {&g_stock[0], &g_stock[1], &g_stock[2], &g_stock[3], &g_stock[4]};
static uint8_t g_stockHeading[kHeadingSize];
static uint64_t stockTab(void* rows, void*, void*, void*) {
    const uint32_t one = 1, count = 5;
    void* list = g_stockList;
    void* heading = g_stockHeading;
    memcpy(g_stockHeading + 4, &count, sizeof count);
    memcpy(g_stockHeading + 8, &list, sizeof list);
    memcpy(static_cast<uint8_t*>(rows) + kHeadings, &one, sizeof one);
    memcpy(static_cast<uint8_t*>(rows) + kHeadingList, &heading, sizeof heading);
    return 0;
}

int main() {
    vp::openLog(testDir(L"nativesettings").c_str());
    g_valueChanged = told;
    g_restoreAll = g_restoreOne = restored;
    g_fillTabs = filled;
    g_fn.clearTabs = cleared;
    g_fn.bindWith = boundWith;
    g_fn.bind = bound;
    g_fn.addTab = added;

    const Page page{L"Vice Patch", {{L"Vignette", L"help", 7, 10, 10, L"Filters"}, {L"Updates", L"help", 1, 1, 1, L"Updates"}}, 2};
    CHECK(!arm(page));                       // the hooks are not in: the mod's own page is used
    g_ok = true;

    CHECK(!arm(Page{L"Vice Patch", {{L"Vignette", L"help", 7, 10, 10}}, 1}));   // a row with no heading above it

    static uint8_t screen[0x2000];
    fillTabsDetour(screen, nullptr, nullptr, nullptr);
    CHECK(g_filled == 1 && g_tabs == 0);     // nothing was asked for: the game's tabs
    CHECK(arm(page));
    fillTabsDetour(screen, nullptr, nullptr, nullptr);
    CHECK(g_filled == 1 && g_tabs == 1);     // ours
    fillTabsDetour(screen, nullptr, nullptr, nullptr);
    CHECK(g_filled == 2 && g_tabs == 1);     // once
    CHECK(arm(page));
    g_armedAt = GetTickCount64() - 2 * kArmedMs;
    fillTabsDetour(screen, nullptr, nullptr, nullptr);
    CHECK(g_filled == 3 && g_tabs == 1);     // Settings opened long after: the game's

    // Restore is the game's on its own screen; on ours it puts our rows back to their defaults.
    restoreAllDetour(screen, nullptr, nullptr, nullptr);
    restoreOneDetour(screen, nullptr, nullptr, nullptr);
    CHECK(g_restored == 2);
    *reinterpret_cast<uint32_t*>(screen + kScreenRows + kRowsTab) = kTab;
    g_fn.rowAt = rowAt;
    g_fn.redraw = drawn;
    g_fn.markChanged = marked;
    CHECK(arm(Page{L"Vice Patch", {{L"A", L"help", 3, 10, 10, L"Filters"}, {L"B", L"help", 4, 10, 10}, {L"C", L"help", 0, 1, 1}}, 3}));
    static OurRow ours[3];
    for (int i = 0; i < 3; i++) g_widgets[i] = &ours[i];
    int put = -1;
    g_selected = &ours[1];
    restoreOneDetour(screen, nullptr, nullptr, nullptr);
    CHECK(take(1, put) && put == 10 && !take(0, put) && !take(2, put));   // the selected row alone
    // The row is left as drawn, so the game finds the value apart from it and draws it again.
    CHECK(g_values[1] == 10 && g_floats[1] == 10 && !memcmp(ours[1].bytes, OurRow{}.bytes, sizeof ours[1].bytes));
    restoreAllDetour(screen, nullptr, nullptr, nullptr);
    CHECK(take(0, put) && put == 10 && take(2, put) && put == 1 && !take(1, put));
    const int before = g_drawn;
    restoreAllDetour(screen, nullptr, nullptr, nullptr);
    CHECK(g_drawn == before && g_restored == 2);   // nothing left to put back

    // A change of ours is kept from the game and handed to the mod once; one of the game's goes through.
    int value = -1, gameValue = 0;
    CHECK(!take(0, value));
    g_values[0] = 3;
    valueChangedDetour(&g_values[0], nullptr, nullptr, nullptr);
    CHECK(g_told == 0 && take(0, value) && value == 3 && !take(0, value) && !take(1, value));
    valueChangedDetour(&gameValue, nullptr, nullptr, nullptr);
    CHECK(g_told == 1);
    g_values[0] = 99;
    valueChangedDetour(&g_values[0], nullptr, nullptr, nullptr);
    CHECK(take(0, value) && value == 10);    // never past the row's range
    g_fraction[0] = true;                    // a row made from a slider of fractions
    g_floats[0] = 6.6f;
    valueChangedDetour(&g_floats[0], nullptr, nullptr, nullptr);
    CHECK(g_told == 1 && take(0, value) && value == 7);

    // The screen is marked once, a moment after a change, so the game offers Restore without the page being left.
    const auto changeAndAsk = [&](int rowsAsked) {
        valueChangedDetour(&g_floats[0], nullptr, nullptr, nullptr);
        for (int i = 0; i < rowsAsked; i++) take(i, value);
    };
    g_recheckAt = 0;
    g_marked = 0;
    changeAndAsk(2);
    CHECK(g_marked == 0);                    // the game has not drawn the row again yet
    g_recheckAt = 1;                         // long enough ago
    take(0, value);
    take(1, value);
    CHECK(g_marked == 1);
    *reinterpret_cast<uint32_t*>(screen + kScreenRows + kRowsTab) = 0;   // the screen shows a tab of the game's by now
    changeAndAsk(0);
    g_recheckAt = 1;
    take(0, value);
    CHECK(g_marked == 1);

    // What our rows are made from: nothing the game hides, and a setting at its default before one that was changed.
    g_fillRows = stockTab;
    static uint8_t rows[0x400];
    Sources found{};
    findSources(rows, nullptr, nullptr, found);
    CHECK(found.toggle.field == reinterpret_cast<void*>(2));
    CHECK(found.fraction.field == reinterpret_cast<void*>(4) && !found.slider.field);
    return report("nativesettings_test");
}
