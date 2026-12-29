#include "shared/game.h"
#include <windows.h>
#include <cstring>
#include "shared/log.h"
#include "shared/pausecode.h"

namespace {
// The supported build, as its PE header says (link time and image size).
constexpr uint32_t kBuildStamp = 0x6af783d4, kImageSize = 0x0b06d000;
// When the header does not say it, the code does: functions this mod uses, most of which have to be where the build has them. Their
// first bytes are left out, because a launcher or another mod writes its jump there.
struct Code { uintptr_t at; const uint8_t* bytes; size_t size; };
using namespace vp::pausehook;
const Code kCode[] = {{kParse, kParseBytes, sizeof kParseBytes},       {kAttach, kAttachBytes, sizeof kAttachBytes},
                      {kIsPanel, kIsPanelBytes, sizeof kIsPanelBytes}, {kCopy, kCopyBytes, sizeof kCopyBytes},
                      {kInsert, kInsertBytes, sizeof kInsertBytes},    {kRoute, kRouteBytes, sizeof kRouteBytes}};
constexpr size_t kJump = 5;
constexpr int kEnough = 3;
// The other check of the releases up to 1.2.0, kept so that no image they accepted is refused.
constexpr uintptr_t kLookPull = 0x00e4e3d0;
constexpr uint8_t kPrologue[8] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53};
constexpr uintptr_t kFrontend = 0x09848c01, kUserPause = 0x0abbe2e0, kMenuPause = 0x0abbe2e1, kSysPause = 0x07446278,
                    kExtraPause = 0x07453ed0;
constexpr uintptr_t kHudManager = 0x0999abd8, kHudStateVfn = 0x04df8430;
constexpr uint32_t kHudPauseMenu = 0x01c46ad2, kHudShopMenu = 0x4ce02008, kHudTitle = 0xbaab6434;   // joaat hashes of the HUD components
uintptr_t g_base;

template <class T> bool peek(uintptr_t addr, T& out) {
    __try { out = *reinterpret_cast<const volatile T*>(addr); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// Whether n bytes at addr are committed and readable. The scan below touches many images that are smaller than the offset it
// reads, and a read that faults (even a caught one) shows up in the launcher's log as a first-chance exception.
bool readable(uintptr_t addr, size_t n) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery(reinterpret_cast<void*>(addr), &mbi, sizeof mbi)) return false;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return addr + n <= reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
}

bool plausible(uint64_t p) { return p >= 0x10000 && (p >> 47) == 0 && (p & 3) == 0; }

// The HUD manager keeps its components in a table sorted by hash, 16 bytes an entry. A component shows when its
// state byte says so (the title's own test).
uint64_t findComponent(uint32_t hash) {
    uint64_t mgr, entries;
    uint16_t count;
    if (!peek(g_base + kHudManager, mgr) || !plausible(mgr) || !peek(mgr + 0x20, entries) || !peek(mgr + 0x28, count) ||
        count < 1 || count > 4096 || !plausible(entries))
        return 0;
    size_t lo = 0, hi = count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        uint32_t h;
        if (!peek(entries + mid * 16, h)) return 0;
        if (h < hash) { lo = mid + 1; continue; }
        if (h > hash) { hi = mid; continue; }
        uint64_t comp;
        return peek(entries + mid * 16 + 8, comp) && plausible(comp) ? comp : 0;
    }
    return 0;
}

bool hudShows(uint32_t hash) {
    uint64_t mgr, entries;
    uint16_t count;
    if (!peek(g_base + kHudManager, mgr) || !plausible(mgr) || !peek(mgr + 0x20, entries) || !peek(mgr + 0x28, count) ||
        count < 1 || count > 4096 || !plausible(entries))
        return false;
    size_t lo = 0, hi = count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        uint32_t h;
        if (!peek(entries + mid * 16, h)) return false;
        if (h < hash) { lo = mid + 1; continue; }
        if (h > hash) { hi = mid; continue; }
        uint64_t comp, vtbl, fn;
        uint8_t kind;
        uint16_t flag;
        uint32_t vis;
        if (!peek(entries + mid * 16 + 8, comp) || !plausible(comp) || !peek(comp, vtbl) || !plausible(vtbl) ||
            !peek(vtbl + 0x28, fn) || fn != g_base + kHudStateVfn || !peek(comp + 0x3a, kind) || kind != 2 ||
            !peek(comp + 0x38, flag) || flag != 0 || !peek(comp + 0x34, vis))
            return false;
        return (vis & 2) != 0 || (vis & 1) == 0;
    }
    return false;
}

bool headerMatches(uintptr_t base) {
    IMAGE_DOS_HEADER dos;
    IMAGE_NT_HEADERS64 nt;
    return game::copy(&dos, base, sizeof dos) && game::copy(&nt, base + dos.e_lfanew, sizeof nt) &&
           nt.FileHeader.TimeDateStamp == kBuildStamp && nt.OptionalHeader.SizeOfImage == kImageSize;
}

int codeMatches(uintptr_t base) {
    int n = 0;
    for (const Code& c : kCode) {
        uint8_t found[32];
        size_t size = c.size - kJump;
        if (game::copy(found, base + c.at + kJump, size) && !memcmp(found, c.bytes + kJump, size)) n++;
    }
    return n;
}

bool prologueMatches(uintptr_t base) {
    uint8_t found[sizeof kPrologue];
    return game::copy(found, base + kLookPull, sizeof found) && !memcmp(found, kPrologue, sizeof found);
}

// Whether the code there can be run. A launcher may keep a second copy of the game, byte for byte, that it only reads: that is
// not the game being played, and its state says nothing.
bool runs(uintptr_t addr) {
    MEMORY_BASIC_INFORMATION mbi;
    return VirtualQuery(reinterpret_cast<void*>(addr), &mbi, sizeof mbi) && mbi.State == MEM_COMMIT &&
           (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
}

// Any of the three is enough, in code that can be run. The functions count for a launcher that runs its own copy of the game,
// with another header. `matches`, when given, gets how many of them are there.
bool isGame(uintptr_t base, int* matches = nullptr) {
    uint16_t mz;
    if (!readable(base, 2) || !peek(base, mz) || mz != 0x5A4D) return false;
    int n = codeMatches(base);
    if (matches) *matches = n;
    return (n >= kEnough || headerMatches(base) || prologueMatches(base)) && runs(base + kLookPull);
}

bool take(uintptr_t base) {
    MEMORY_BASIC_INFORMATION mbi{};
    VirtualQuery(reinterpret_cast<void*>(base), &mbi, sizeof mbi);
    g_base = base;
    vp::log("game image at %p (header %s, %d of %d functions, %s memory)", reinterpret_cast<void*>(base),
            headerMatches(base) ? "matches" : "differs", codeMatches(base), static_cast<int>(ARRAYSIZE(kCode)),
            mbi.Type == MEM_IMAGE ? "image" : mbi.Type == MEM_MAPPED ? "mapped" : "private");
    return true;
}
}  // namespace

namespace game {
uintptr_t base() { return g_base; }

// The memory scans probe tens of thousands of addresses that are not mapped. A caught fault still counts as a first-chance
// exception (the launcher logs each one and the game slows to a crawl), so the region is checked first; each thread remembers the last.
bool copy(void* dst, uintptr_t src, size_t n) {
    thread_local uintptr_t lo, hi;
    for (size_t done = 0; done < n;) {
        uintptr_t at = src + done;
        if (at < lo || at >= hi) {
            MEMORY_BASIC_INFORMATION mbi;
            lo = hi = 0;
            if (!VirtualQuery(reinterpret_cast<void*>(at), &mbi, sizeof mbi) || mbi.State != MEM_COMMIT ||
                (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
                return false;
            lo = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
            hi = lo + mbi.RegionSize;
        }
        size_t part = n - done < hi - at ? n - done : hi - at;
        __try { memcpy(static_cast<char*>(dst) + done, reinterpret_cast<const void*>(at), part); }
        __except (EXCEPTION_EXECUTE_HANDLER) { lo = hi = 0; return false; }
        done += part;
    }
    return true;
}
uintptr_t hudComponent(uint32_t hash) { return g_base ? findComponent(hash) : 0; }
// Finds the title's image. It is mapped by the launcher's own loader, so it is not in the module list: look at the start of
// every allocation for a PE header with the game's code inside. Of several, the one loaded as a program wins over a mapped or
// private one, wherever each is.
bool attach() {
    if (g_base) return true;
    static int closest = -1;   // the most functions an image has had, as last logged: what a report of "not found" is read by
    if (isGame(0x140000000ull)) return g_base = 0x140000000ull, vp::log("game image at the preferred base"), true;
    MEMORY_BASIC_INFORMATION mbi;
    int best = -1;
    void* bestAt = nullptr;
    uintptr_t other = 0;   // the game, but not loaded as a program: taken when none is
    for (uintptr_t p = 0x10000; p < 0x7FFFFFFE0000ull && VirtualQuery(reinterpret_cast<void*>(p), &mbi, sizeof mbi); p += mbi.RegionSize) {
        uintptr_t at = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
        uint16_t mz;
        if (mbi.State != MEM_COMMIT || mbi.AllocationBase != mbi.BaseAddress || !peek(at, mz) || mz != 0x5A4D) continue;
        int n = 0;
        if (isGame(at, &n)) {
            if (mbi.Type == MEM_IMAGE) return take(at);
            if (!other) other = at;
        }
        if (n > best) best = n, bestAt = mbi.BaseAddress;
    }
    if (other) return take(other);
    if (best > closest) {
        closest = best;
        vp::log("no game image found yet: the closest, at %p, has %d of %d functions%s", bestAt, best, static_cast<int>(ARRAYSIZE(kCode)),
                best >= kEnough && !runs(reinterpret_cast<uintptr_t>(bestAt) + kLookPull) ? ", in memory that does not run" : "");
    }
    return false;
}

bool read(State& s) {
    if (!(g_base && peek(g_base + kFrontend, s.frontend) && peek(g_base + kUserPause, s.userPause) &&
          peek(g_base + kMenuPause, s.menuPause) && peek(g_base + kSysPause, s.sysPause) &&
          peek(g_base + kExtraPause, s.extraPause)))
        return false;
    s.hudPause = hudShows(kHudPauseMenu);
    s.hudShop = hudShows(kHudShopMenu);
    s.hudTitle = hudShows(kHudTitle);
    return true;
}

// The pause menu is the HUD component that the launcher also uses to tell it apart. The other bytes are logged to check this.
bool pauseMenuOpen(const State& s) { return s.hudPause != 0; }
}  // namespace game
