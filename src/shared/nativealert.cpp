// The game shows its alert through one call: a heading hash, the body's text and up to five button hashes with a mask of the ones
// that must be held. A second function hears the button pressed, and a third runs while the alerts are on screen. All of them run
// on the game's threads; the mod's loop only leaves requests here.
#include "shared/nativealert.h"
#include <windows.h>
#include <intrin.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include "shared/game.h"
#include "shared/hook.h"
#include "shared/log.h"
#include "shared/texthook.h"

namespace vp::nativealert {
namespace {
constexpr uintptr_t kManager = 0x53D54B0, kPush = 0x23598B0, kRemove = 0x2358900, kEvent = 0x2358620, kTick = 0x0CAC2C0;
const uint8_t kManagerBytes[] = {0x48, 0x8B, 0x05, 0x41, 0xF9, 0xA4, 0x04, 0xC3};
const uint8_t kPushBytes[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x50};
const uint8_t kRemoveBytes[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20};
const uint8_t kEventBytes[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38};
const uint8_t kTickBytes[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xE0, 0x00, 0x00, 0x00};
constexpr uint32_t kActions[3] = {0xBECD815A, 0x946F81F8, 0x2C7A6CD3};   // confirm, back, third
constexpr uint32_t kBackground = 0x9E2894F1;   // one of the game's own alert pictures
constexpr int kTitleSlot = 2;                  // text slots: the heading, then the three buttons (0 and 1 are the pause rows)

struct Buttons { uint32_t labels[5]; uint8_t hold; uint8_t pad[3]; };
static_assert(sizeof(Buttons) == 0x18);
using ManagerFn = void* (*)();
using PushFn = uint64_t (*)(void*, uint32_t, const char*, const Buttons*, uint8_t, uint32_t);
using RemoveFn = void (*)(void*, uint64_t);
using HookedFn = uint64_t (*)(void*, void*, void*, void*);

HookedFn g_event, g_tick;
bool g_installed;
std::atomic<uint64_t> g_handle;   // the screen that is up, 0 when none
std::atomic<int> g_choice{-1};
enum class Request { None, Show, Close };
std::atomic<Request> g_request{Request::None};
std::mutex g_mutex;               // the two pages below
Page g_next, g_after;             // what pump() shows; what replaces the screen when its first button is pressed

bool same(uintptr_t rva, const uint8_t* bytes, size_t n) {
    uint8_t seen[24];
    return game::copy(seen, game::base() + rva, n) && !memcmp(seen, bytes, n);
}

// The game's screen calls need one of its own threads: its thread block carries the thread id at +0x1454.
bool onGameThread() {
    __try {
        auto* tls = reinterpret_cast<const uintptr_t*>(__readgsqword(0x58));
        return tls && tls[0] && *reinterpret_cast<const uint32_t*>(tls[0] + 0x1454) != 0xFFFFFFFF;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

uint64_t push(const char* body, const Buttons& buttons) {
    __try {
        void* manager = reinterpret_cast<ManagerFn>(game::base() + kManager)();
        return manager ? reinterpret_cast<PushFn>(game::base() + kPush)(manager, texthook::hash(kTitleSlot), body, &buttons, 0, kBackground) : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { log("nativealert: opening faulted"); return 0; }
}

void removeScreen(uint64_t handle) {
    __try {
        void* manager = reinterpret_cast<ManagerFn>(game::base() + kManager)();
        if (manager && handle) reinterpret_cast<RemoveFn>(game::base() + kRemove)(manager, handle);
    } __except (EXCEPTION_EXECUTE_HANDLER) { log("nativealert: closing faulted"); }
}

// Game thread: puts the page on screen, over the one that is up, which is then taken down.
bool present(const Page& page) {
    texthook::set(kTitleSlot, page.title.c_str());
    Buttons buttons{};
    for (int i = 0; i < 3; i++) {
        if (page.buttons[i].empty()) continue;
        texthook::set(kTitleSlot + 1 + i, page.buttons[i].c_str());
        buttons.labels[i] = texthook::hash(kTitleSlot + 1 + i);
    }
    buttons.hold = page.hold;
    char body[1024] = {};
    WideCharToMultiByte(CP_UTF8, 0, page.body.c_str(), -1, body, sizeof body - 1, nullptr, nullptr);
    const uint64_t old = g_handle.load(), handle = push(body, buttons);
    if (!handle) return false;
    g_handle = handle;
    if (old != handle) removeScreen(old);
    log("nativealert: screen up (%llx)", handle);
    return true;
}

// Which screen a press was on and which button; false when it cannot be read.
bool readPress(const void* payload, uint64_t& handle, uint32_t& action) {
    __try {
        if (!payload) return false;
        handle = *reinterpret_cast<const uint64_t*>(static_cast<const uint8_t*>(payload) + 8);
        action = *reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(payload) + 0x10);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

uint64_t eventDetour(void* manager, void* payload, void* c, void* d) {
    uint64_t handle = 0;
    uint32_t action = 0;
    if (!readPress(payload, handle, action)) handle = 0;
    const uint64_t result = g_event(manager, payload, c, d);
    if (handle && handle == g_handle.load()) {
        for (int i = 0; i < 3; i++) {
            if (action != kActions[i]) continue;
            log("nativealert: button %d", i);
            Page after;
            if (i == 0) { std::lock_guard<std::mutex> lock(g_mutex); after = g_after; }
            g_handle = 0;
            removeScreen(handle);
            if (!after.title.empty()) present(after);
            g_choice = i;
            break;
        }
    }
    return result;
}

uint64_t tickDetour(void* manager, void* b, void* c, void* d) {
    pump();
    return g_tick(manager, b, c, d);
}
}  // namespace

bool install() {
    if (g_installed) return true;
    if (!game::base()) return false;
    if (!same(kManager, kManagerBytes, sizeof kManagerBytes) || !same(kPush, kPushBytes, sizeof kPushBytes) ||
        !same(kRemove, kRemoveBytes, sizeof kRemoveBytes)) {
        log("nativealert: the game's alert functions are not the expected ones");
        return false;
    }
    // The two hooked functions may already be another mod's: installOrChain keeps both.
    g_installed = texthook::install() &&
                  hook::installOrChain(game::base() + kEvent, kEventBytes, 6, reinterpret_cast<void*>(&eventDetour),
                                       reinterpret_cast<void**>(&g_event)) &&
                  hook::installOrChain(game::base() + kTick, kTickBytes, 6, reinterpret_cast<void*>(&tickDetour),
                                       reinterpret_cast<void**>(&g_tick));
    log(g_installed ? "nativealert: ready" : "nativealert: the hooks could not be installed");
    return g_installed;
}

bool open(const Page& page, const Page& after) {
    if (!g_installed || !onGameThread()) return false;
    { std::lock_guard<std::mutex> lock(g_mutex); g_after = after; }
    g_request = Request::None;
    g_choice = -1;
    return present(page);
}

void put(const Page& page, const Page& after) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_next = page;
    g_after = after;
    g_request = Request::Show;
}

void close() { g_request = Request::Close; }

void pump() {
    if (g_request.load() == Request::None || !onGameThread()) return;
    Page page;
    Request request;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        request = g_request.exchange(Request::None);
        page = g_next;
    }
    if (request == Request::Show) {
        if (!present(page)) log("nativealert: the screen could not be shown");
    } else if (request == Request::Close) {
        removeScreen(g_handle.exchange(0));
    }
}

bool isOpen() { return g_handle.load() != 0; }

int take() { return g_choice.exchange(-1); }
}  // namespace vp::nativealert
