// The game fills its Settings screen with two functions: one adds the tabs, the other the rows of the tab on show. When a page of
// ours was asked for, the first adds our tab alone and the second, for that tab, builds rows with the game's own row maker: each
// takes its kind (switch or slider) from a row of one of the game's tabs, with a number of ours as the value. The game then draws
// and drives them as its own. The game has sliders of whole and of fractional numbers: the first kind is preferred.
// Three more functions are hooked so that nothing done on our page reaches the game's settings: the notice of a changed value,
// and Restore Default and Restore All, which there put back the defaults of our own rows. The notice is also what has the game
// work out again which of those two can be used, so after a change of ours the screen is marked for that.
#include "shared/nativesettings.h"
#include <windows.h>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "shared/game.h"
#include "shared/hook.h"
#include "shared/log.h"
#include "shared/texthook.h"

namespace vp::nativesettings {
namespace {
constexpr uintptr_t kFillTabs = 0x23A5590, kFillRows = 0x239D470, kValueChanged = 0x23A3420, kRestoreAll = 0x23A6F10, kRestoreOne = 0x23A70B0;
constexpr uintptr_t kClearTabs = 0x5999FC0, kBindWith = 0x0787A40, kBind = 0x038AB60, kAddTab = 0x23A5790, kHeading = 0x239E120,
                    kMakeRow = 0x23A1050, kGrow = 0x22BE480, kCount = 0x239E0A0, kRowsCount = 0x230F020, kRowsChanged = 0x5A0ECA0,
                    kRowAt = 0x239C580, kRedraw = 0x23A66D0, kMarkChanged = 0x23A5D10;
constexpr uintptr_t kSwitchVt = 0x61CAE80, kSliderVt = 0x61CACA0, kFractionVt = 0x61CAE20;
const uint8_t kFillTabsBytes[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x58, 0x48, 0x89, 0xCE, 0x48, 0x81, 0xC1, 0xD8, 0x0E};
const uint8_t kFillRowsBytes[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xB8};
const uint8_t kValueChangedBytes[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x48, 0x48, 0x8D, 0x7C, 0x24, 0x30, 0x48, 0x89, 0xCE};
const uint8_t kRestoreAllBytes[] = {0x56, 0x48, 0x83, 0xEC, 0x50, 0x48, 0x89, 0xCE, 0x48, 0x8D, 0x4C, 0x24, 0x28};
const uint8_t kRestoreOneBytes[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x58, 0x48, 0x8D, 0x44, 0x24, 0x28};
const uint8_t kClearTabsBytes[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x48};
const uint8_t kBindWithBytes[] = {0x48, 0x8B, 0x05, 0x61, 0xD3, 0x69, 0x09, 0xC3};
const uint8_t kBindBytes[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x44, 0x24, 0x70};
const uint8_t kAddTabBytes[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x40};
const uint8_t kHeadingBytes[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x85, 0xD2};
const uint8_t kMakeRowBytes[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x01};
const uint8_t kGrowBytes[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x4C, 0x8D, 0x74, 0x24, 0x20};
const uint8_t kCountBytes[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCF};
const uint8_t kRowsCountBytes[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x89, 0xD6};
const uint8_t kRowsChangedBytes[] = {0xE9, 0x0B, 0x00, 0x00, 0x00};
const uint8_t kRowAtBytes[] = {0x56, 0x57, 0x48, 0x81, 0xEC, 0x98, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x84, 0x24};
const uint8_t kRedrawBytes[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x18, 0x07};
const uint8_t kMarkChangedBytes[] = {0xC6, 0x81, 0x8C, 0x1B, 0x00, 0x00, 0x01, 0xC3};

// The screen (the argument of the tab functions and of Restore) and its list of rows.
constexpr size_t kScreenBound = 0xE00, kScreenTabs = 0xED8, kScreenRows = 0x1008, kScreenCurrent = 0x1B6C, kScreenFocus = 0x1B70;
constexpr size_t kRowsChangedAt = 0x228, kRowsTab = 0x22C, kHeadings = 0x21C, kHeadingList = 0x220, kHeadingSize = 0x20;
constexpr size_t kRowField = 0x40, kRowType = 0x48, kRowValue = 0x50;

// Our tab's key, and what the game's own tabs are added with.
constexpr uint32_t kTab = 0x56505401, kTabToken = 0x1723E64B, kTabStyle = 0xE4DF46D5, kCurrentKey = 0xB565DA65;
constexpr uint32_t kGameTabs[] = {0x8CB118F1, 0xBD09C566, 0xE1FAE40B, 0xB2A81841, 0x85556C49, 0x1B243ADF, 0xB86613FF};   // where the kinds of row are taken from
constexpr int kTextSlot = 8;   // the tab, then a heading, a label and a help for each row (0 to 7 are the pause rows and the alert)
constexpr int rowSlot(int row) { return kTextSlot + 1 + 3 * row; }
static_assert(rowSlot(kRows) <= texthook::kSlots);
constexpr ULONGLONG kArmedMs = 2000;   // the screen is filled right after the Accept; a later Settings screen is the game's
constexpr ULONGLONG kRecheckMs = 50;   // by then the game has drawn a changed row again, where it notes what is off its default

using HookedFn = uint64_t (*)(void*, void*, void*, void*);
using VoidFn = void (*)(void*);
using BindWithFn = void* (*)();
using BindFn = void (*)(void*, int, void*, void*, const uint32_t*);
using AddTabFn = void (*)(void*, const uint32_t*, uint32_t, uint32_t, uint32_t);
using HeadingFn = void* (*)(void*, const uint32_t*);
using MakeRowFn = void* (*)(const void*);
using GrowFn = void (*)(void*, uint32_t);
using CountFn = int (*)(void*, uint32_t*);
using RowsCountFn = void (*)(void*, uint32_t);
using RowsChangedFn = void (*)(void*, uint32_t, uint32_t);
using RowAtFn = bool (*)(void*, uint32_t, void**, int*, int*);

struct Game {
    VoidFn clearTabs;
    BindWithFn bindWith;
    BindFn bind;
    AddTabFn addTab;
    HeadingFn heading;
    MakeRowFn makeRow;
    GrowFn grow;
    CountFn count;
    RowsCountFn rowsCount;
    RowsChangedFn rowsChanged;
    RowAtFn rowAt;           // the row at a place in the list
    VoidFn redraw;           // the screen, after a value was put back
    VoidFn markChanged;      // only raises a flag: on its next frame the screen works out which Restore can be used
} g_fn;

HookedFn g_fillTabs, g_fillRows, g_valueChanged, g_restoreAll, g_restoreOne;
uintptr_t g_base;
bool g_tried;
std::atomic<bool> g_ok{false};          // the hooks are all in and none of the building faulted
std::atomic<ULONGLONG> g_armedAt{0};
int g_values[kRows];                     // the game edits these in place
float g_floats[kRows];                   // or these, for a row made from a slider of fractions
bool g_fraction[kRows];
int g_max[kRows];
bool g_headed[kRows];                    // a heading starts above the row
int g_def[kRows];
void* g_widgets[kRows];                  // our rows as they are on the page
int g_count;
std::atomic<unsigned> g_dirty{0};        // bit i: the player changed row i
std::atomic<void*> g_screen{nullptr};    // the Settings screen our page was last put on
std::atomic<ULONGLONG> g_recheckAt{0};   // when to mark it, 0 when nothing of ours changed since

template <class T> T& at(void* base, size_t offset) { return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + offset); }

struct RowSource { void* field; void* type; void* value; int rank; };   // the game's row maker reads the first three
struct Sources { RowSource toggle, slider, fraction; };

// Which of our rows a value is, -1 for one of the game's.
int ours(const void* value) {
    for (int i = 0; i < kRows; i++)
        if (value == &g_values[i] || value == &g_floats[i]) return i;
    return -1;
}

bool ourScreen(void* screen) {
    __try { return screen && at<uint32_t>(screen, kScreenRows + kRowsTab) == kTab; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

bool fillTabs(void* screen) {
    __try {
        g_screen = screen;
        g_fn.clearTabs(static_cast<uint8_t*>(screen) + kScreenTabs);
        const uint32_t current = kCurrentKey, tab = kTab;
        g_fn.bind(static_cast<uint8_t*>(screen) + kScreenCurrent, -1, g_fn.bindWith(), static_cast<uint8_t*>(screen) + kScreenBound, &current);
        g_fn.addTab(screen, &tab, kTabToken, texthook::hash(kTextSlot), kTabStyle);
        log("nativesettings: the Settings screen that opened shows our page");
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { log("nativesettings: adding the tab faulted"); return false; }
}

// A switch and the two sliders of the game's, from tabs of its own that are filled for the look. A row made from one the game
// hides is hidden too, so only shown ones count; among those, one at its default is preferred.
void findSources(void* rows, void* a, void* b, Sources& found) {
    for (uint32_t tab : kGameTabs) {
        if (found.toggle.rank == 2 && found.slider.rank == 2) return;
        g_fillRows(rows, &tab, a, b);
        const uint32_t headings = at<uint32_t>(rows, kHeadings);
        auto* list = at<uint8_t*>(rows, kHeadingList);
        for (uint32_t h = 0; list && h < headings && h < 64; h++) {
            void* heading = list + h * kHeadingSize;
            const uint32_t count = at<uint32_t>(heading, 4);
            void** row = at<void**>(heading, 8);
            for (uint32_t i = 0; row && i < count && i < 128; i++) {
                if (!row[i] || at<uint8_t>(row[i], 0x38)) continue;
                const uintptr_t vt = at<uintptr_t>(row[i], 0) - g_base;
                RowSource* into = vt == kSwitchVt && at<uint8_t>(row[i], 0x6A) ? &found.toggle
                                  : vt == kSliderVt ? &found.slider : vt == kFractionVt ? &found.fraction : nullptr;
                const int rank = at<uint8_t>(row[i], 0x3A) ? 1 : 2;
                if (into && rank > into->rank) *into = {at<void*>(row[i], kRowField), at<void*>(row[i], kRowType), nullptr, rank};
            }
        }
    }
}

// The range a row of ours has, and the value it shows.
void setNumbers(void* row, int i) {
    if (g_max[i] == 1) {
        at<uint8_t>(row, 0x69) = 0;              // lowest
        at<uint8_t>(row, 0x6A) = 1;              // highest
    } else if (g_fraction[i]) {
        float* n = &at<float>(row, 0x68);        // value, lowest, highest, step, then the value and the range from the lowest
        n[0] = g_floats[i]; n[1] = 0; n[2] = static_cast<float>(g_max[i]); n[3] = 1; n[4] = n[0]; n[5] = n[2];
    } else {
        int* n = &at<int>(row, 0x68);
        n[0] = g_values[i]; n[1] = 0; n[2] = g_max[i]; n[3] = 1; n[4] = n[0]; n[5] = g_max[i];
    }
}

int number(int i) { return g_fraction[i] ? static_cast<int>(std::lround(g_floats[i])) : g_values[i]; }

void changed(int i) {
    g_dirty |= 1u << i;
    g_recheckAt = GetTickCount64() + kRecheckMs;
}

void recheck() {
    ULONGLONG at = g_recheckAt.load();
    if (!at || GetTickCount64() < at || !g_recheckAt.compare_exchange_strong(at, 0)) return;
    void* screen = g_screen.load();
    __try { if (ourScreen(screen)) g_fn.markChanged(screen); } __except (EXCEPTION_EXECUTE_HANDLER) { log("nativesettings: marking the screen faulted"); }
}

// Puts a row of ours back to its default; false when it is there already. Only the value changes: the game draws a row again
// when it finds the value apart from what the row holds, so writing the row here would leave the old position on screen.
bool restore(int i) {
    if (number(i) == g_def[i]) return false;
    g_values[i] = g_def[i];
    g_floats[i] = static_cast<float>(g_def[i]);
    changed(i);
    return true;
}

// Restore All, or Restore Default for the selected row. The screen is then drawn again, as the game does after its own.
void restoreOurs(void* screen, bool all) {
    __try {
        void* selected = nullptr;
        int section = 0, place = 0;
        if (!all) g_fn.rowAt(static_cast<uint8_t*>(screen) + kScreenRows, at<uint32_t>(screen, kScreenFocus), &selected, &section, &place);
        bool any = false;
        for (int i = 0; i < g_count; i++)
            if (all || (selected && g_widgets[i] == selected)) any |= restore(i);
        if (any) g_fn.redraw(screen);
    } __except (EXCEPTION_EXECUTE_HANDLER) { log("nativesettings: restoring faulted"); }
}

bool fillRows(void* rows, void* a, void* b) {
    __try {
        Sources sources{};
        findSources(rows, a, b, sources);
        uint32_t tab = kTab;
        g_fillRows(rows, &tab, a, b);          // empties the list and notes that our tab is on show
        void* heading = nullptr;
        memset(g_widgets, 0, sizeof g_widgets);
        for (int i = 0; i < g_count; i++) {
            if (g_headed[i]) {
                const uint32_t key[2] = {texthook::hash(rowSlot(i)), 1000u - i};   // the heading and its place
                heading = g_fn.heading(rows, key);
            }
            if (!heading) return false;
            const bool isSwitch = g_max[i] == 1;
            g_fraction[i] = !isSwitch && !sources.slider.field;
            RowSource source = isSwitch ? sources.toggle : g_fraction[i] ? sources.fraction : sources.slider;
            const uintptr_t kind = isSwitch ? kSwitchVt : g_fraction[i] ? kFractionVt : kSliderVt;
            if (!source.field) { log("nativesettings: the game has no %s to take", isSwitch ? "switch" : "slider"); continue; }
            source.value = g_fraction[i] ? static_cast<void*>(&g_floats[i]) : &g_values[i];
            void* row = g_fn.makeRow(&source);
            if (!row || at<uintptr_t>(row, 0) - g_base != kind || at<void*>(row, kRowValue) != source.value) {
                log("nativesettings: row %d was not made", i);
                continue;
            }
            void** vtable = *static_cast<void***>(row);
            reinterpret_cast<VoidFn>(vtable[7])(row);    // reads the value into the row
            reinterpret_cast<VoidFn>(vtable[8])(row);    // and works out whether it shows
            at<uint32_t>(row, 0x18) = 1000 - i;          // its place
            at<uint32_t>(row, 0x1C) = texthook::hash(rowSlot(i) + 1);
            at<uint32_t>(row, 0x20) = texthook::hash(rowSlot(i) + 2);
            at<uint32_t>(row, 0x24) = 0;
            setNumbers(row, i);
            if (at<uint8_t>(row, 0x38)) log("nativesettings: the game hides row %d", i);
            uint32_t& room = at<uint32_t>(heading, 0);
            uint32_t& count = at<uint32_t>(heading, 4);
            if (count >= room) g_fn.grow(heading, room ? room * 2 : 4);
            if (count < room) at<void**>(heading, 8)[count++] = g_widgets[i] = row;
        }
        uint32_t selectable = 0;
        const int total = g_fn.count(rows, &selectable);
        g_fn.rowsCount(rows, total >= 2 ? total - 1 : total);
        g_fn.rowsChanged(static_cast<uint8_t*>(rows) + kRowsChangedAt, selectable, 0);
        log("nativesettings: %u rows on the page, sliders of %s", selectable, sources.slider.field ? "whole numbers" : "fractions");
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_ok = false; log("nativesettings: building the rows faulted"); return false; }
}

uint64_t fillTabsDetour(void* screen, void* a, void* b, void* c) {
    const ULONGLONG armed = g_armedAt.exchange(0);
    if (armed && g_ok && GetTickCount64() - armed < kArmedMs && fillTabs(screen)) return 0;
    return g_fillTabs(screen, a, b, c);
}

uint64_t fillRowsDetour(void* rows, void* tab, void* a, void* b) {
    if (tab && *static_cast<const uint32_t*>(tab) == kTab && fillRows(rows, a, b)) return 0;
    return g_fillRows(rows, tab, a, b);
}

uint64_t valueChangedDetour(void* value, void* a, void* b, void* c) {
    const int row = ours(value);
    if (row < 0) return g_valueChanged(value, a, b, c);
    changed(row);   // the game is told nothing: the value is not one of its settings
    return 0;
}

uint64_t restoreAllDetour(void* screen, void* a, void* b, void* c) {
    if (!ourScreen(screen)) return g_restoreAll(screen, a, b, c);
    restoreOurs(screen, true);
    return 0;
}

uint64_t restoreOneDetour(void* screen, void* a, void* b, void* c) {
    if (!ourScreen(screen)) return g_restoreOne(screen, a, b, c);
    restoreOurs(screen, false);
    return 0;
}

// The build's own bytes, or the jump another mod's hook starts with.
bool there(uintptr_t rva, const uint8_t* bytes, size_t n) {
    uint8_t seen[24];
    return game::copy(seen, g_base + rva, n) && (!memcmp(seen, bytes, n) || seen[0] == 0xE9);
}

template <class Fn> bool take(Fn& fn, uintptr_t rva, const uint8_t* bytes, size_t n) {
    fn = reinterpret_cast<Fn>(g_base + rva);
    return there(rva, bytes, n);
}
}  // namespace

bool install() {
    if (g_tried) return g_ok;
    g_base = game::base();
    if (!g_base || !texthook::install()) return false;
    g_tried = true;
#define VP_TAKE(fn, name) take(g_fn.fn, name, name##Bytes, sizeof name##Bytes)
    const bool found = VP_TAKE(clearTabs, kClearTabs) && VP_TAKE(bindWith, kBindWith) && VP_TAKE(bind, kBind) && VP_TAKE(addTab, kAddTab) &&
                       VP_TAKE(heading, kHeading) && VP_TAKE(makeRow, kMakeRow) && VP_TAKE(grow, kGrow) && VP_TAKE(count, kCount) &&
                       VP_TAKE(rowsCount, kRowsCount) && VP_TAKE(rowsChanged, kRowsChanged) && VP_TAKE(rowAt, kRowAt) && VP_TAKE(redraw, kRedraw) &&
                       VP_TAKE(markChanged, kMarkChanged);
#undef VP_TAKE
    auto in = [](uintptr_t rva, const uint8_t* bytes, size_t stolen, void* detour, HookedFn& original) {
        return hook::installOrChain(g_base + rva, bytes, stolen, detour, reinterpret_cast<void**>(&original));
    };
    // The guards of the game's settings go in first: with any hook missing nothing of ours is ever shown.
    g_ok = found && in(kValueChanged, kValueChangedBytes, 6, reinterpret_cast<void*>(&valueChangedDetour), g_valueChanged) &&
           in(kRestoreAll, kRestoreAllBytes, 5, reinterpret_cast<void*>(&restoreAllDetour), g_restoreAll) &&
           in(kRestoreOne, kRestoreOneBytes, 6, reinterpret_cast<void*>(&restoreOneDetour), g_restoreOne) &&
           in(kFillRows, kFillRowsBytes, 6, reinterpret_cast<void*>(&fillRowsDetour), g_fillRows) &&
           in(kFillTabs, kFillTabsBytes, 6, reinterpret_cast<void*>(&fillTabsDetour), g_fillTabs);
    log(g_ok ? "nativesettings: ready" : "nativesettings: the game's Settings functions are not the expected ones");
    return g_ok;
}

bool arm(const Page& page) {
    if (!g_ok || page.count < 1 || page.count > kRows || !page.rows[0].heading) return false;
    texthook::set(kTextSlot, page.tab);
    for (int i = 0; i < page.count; i++) {
        g_headed[i] = page.rows[i].heading != nullptr;
        texthook::set(rowSlot(i), page.rows[i].heading);
        texthook::set(rowSlot(i) + 1, page.rows[i].label);
        texthook::set(rowSlot(i) + 2, page.rows[i].help);
        g_values[i] = page.rows[i].value;
        g_floats[i] = static_cast<float>(page.rows[i].value);
        g_fraction[i] = false;
        g_max[i] = page.rows[i].max;
        g_def[i] = page.rows[i].def;
    }
    g_count = page.count;
    g_armedAt = GetTickCount64();
    return true;
}

bool take(int row, int& value) {
    recheck();   // asked for on every tick of the mod's
    if (row < 0 || row >= kRows || !(g_dirty.fetch_and(~(1u << row)) & (1u << row))) return false;
    value = number(row);
    if (value < 0) value = 0;
    if (value > g_max[row]) value = g_max[row];
    log("nativesettings: row %d changed to %d", row, value);
    return true;
}
}  // namespace vp::nativesettings
