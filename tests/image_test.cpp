// Recognising the game image (src/shared/game.cpp) in memory laid out like it. Nothing needs the game.
//
// The addresses and bytes below are written out on purpose instead of taken from the sources: they are what releases have accepted, and
// a change there that stops accepting one of them has to fail here. Change them only together with the supported build.
#include "../src/shared/game.cpp"
#include "check.h"

namespace {
constexpr uint32_t kReleaseStamp = 0x6af783d4, kReleaseSize = 0x0b06d000;
constexpr uintptr_t kReleasePrologueAt = 0x00e4e3d0;
const uint8_t kReleasePrologue[8] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53};
// The same function as a launcher with a mouse-look hook leaves it (issue 76): a jump over five bytes, the last three as they were.
const uint8_t kHookedPrologue[8] = {0xe9, 0x4b, 0x90, 0x2a, 0x0a, 0x57, 0x55, 0x53};

struct Function { uintptr_t at; const char* bytes; size_t size; };
#define FUNCTION(at, bytes) {at, bytes, sizeof bytes - 1}
const Function kFunctions[] = {
    FUNCTION(0x4062610, "\x55\x41\x57\x41\x56\x41\x55\x41\x54\x56\x57\x53\x48\x81\xEC\xA8\x00\x00\x00"),   // parse the layout
    FUNCTION(0x57E5AB0, "\x41\x57\x41\x56\x56\x57\x53\x48\x83\xEC\x50\x80\xB9\x7E\x01\x00\x00\x00"),       // attach a widget
    FUNCTION(0x0593240, "\x56\x57\x48\x83\xEC\x28\x48\x8D\x7C\x24\x24\x48\x89\xCE\x48\x89\xF9"),           // is it a panel
    FUNCTION(0x40786E0, "\x41\x57\x41\x56\x56\x57\x53\x48\x83\xEC\x20\x48\x89\xCF\xB9\x68\x00\x00\x00"),   // copy a source element
    FUNCTION(0x4FB59E0, "\x56\x57\x48\x83\xEC\x28\x48\x39\xCA\x74\x38\x48\x89\xD6\x48\x89\xCF"),           // link it after another
    FUNCTION(0x22BEE30, "\x56\x57\x53\x48\x83\xEC\x30\x48\x89\xCF\x48\x89\xD6\x8B\x49\x1C"),               // route a command
};
constexpr int kAll = static_cast<int>(sizeof kFunctions / sizeof kFunctions[0]);
const uint8_t kSomeJump[5] = {0xe9, 0x4b, 0x90, 0x2a, 0x0a};

int g_faults;
LONG WINAPI countFaults(EXCEPTION_POINTERS* e) {
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION) g_faults++;
    return EXCEPTION_CONTINUE_SEARCH;
}

uint8_t* g_image;
uintptr_t at() { return reinterpret_cast<uintptr_t>(g_image); }

void header(uint32_t stamp, uint32_t size) {
    auto& dos = *reinterpret_cast<IMAGE_DOS_HEADER*>(g_image);
    dos.e_magic = IMAGE_DOS_SIGNATURE;
    dos.e_lfanew = 0x80;
    auto& nt = *reinterpret_cast<IMAGE_NT_HEADERS64*>(g_image + 0x80);
    nt.FileHeader.TimeDateStamp = stamp;
    nt.OptionalHeader.SizeOfImage = size;
}

// The first `count` functions as the build has them, the others not there; each with or without a jump over its start.
void functions(int count, bool jumped) {
    for (int i = 0; i < kAll; i++) {
        memset(g_image + kFunctions[i].at, 0, kFunctions[i].size);
        if (i >= count) continue;
        memcpy(g_image + kFunctions[i].at, kFunctions[i].bytes, kFunctions[i].size);
        if (jumped) memcpy(g_image + kFunctions[i].at, kSomeJump, sizeof kSomeJump);
    }
}

void prologue(const uint8_t* bytes) {
    if (bytes) memcpy(g_image + kReleasePrologueAt, bytes, 8);
    else memset(g_image + kReleasePrologueAt, 0, 8);
}

// Each way the game has been recognised has to keep working on its own.
void everyWayAlone() {
    header(kReleaseStamp, kReleaseSize); functions(0, false); prologue(nullptr);
    CHECK(isGame(at()));                  // the supported header, whatever the code says
    prologue(kHookedPrologue);
    CHECK(isGame(at()));                  // 1.1.1: the header, with a hook on the function
    header(0, 0); prologue(kReleasePrologue);
    CHECK(isGame(at()));                  // up to 1.2.0: a rewritten header, the function untouched
    prologue(kHookedPrologue); functions(kAll, false);
    CHECK(isGame(at()));                  // issue 76: another header and a hooked function
    prologue(nullptr); functions(kAll, true);
    CHECK(isGame(at()));                  // another header and a jump over every one of the pause menu's functions
    functions(3, true);
    CHECK(isGame(at()));                  // half of them rewritten whole
}

void whatIsNotTheGame() {
    header(0, 0); prologue(nullptr); functions(0, false);
    CHECK(!isGame(at()));                 // another program
    functions(2, false);
    CHECK(!isGame(at()));                 // too few functions to tell
    prologue(kHookedPrologue); functions(0, false);
    CHECK(!isGame(at()));                 // a hooked function alone says nothing
    header(kReleaseStamp, kReleaseSize + 0x1000); prologue(nullptr);
    CHECK(!isGame(at()));                 // the stamp without the size
    header(kReleaseStamp + 1, kReleaseSize);
    CHECK(!isGame(at()));                 // the size without the stamp
    header(kReleaseStamp, kReleaseSize);
    reinterpret_cast<IMAGE_DOS_HEADER*>(g_image)->e_magic = 0;
    CHECK(!isGame(at()));                 // no PE header at all
    CHECK(!isGame(0));
}

// Looking must not fault, even caught: the launcher logs each one and the game slows to a crawl.
void lookingNeverFaults() {
    header(0, 0); prologue(nullptr); functions(0, false);
    void* page = VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);   // ends long before the offsets that are read
    memcpy(page, g_image, 0x1000);
    g_faults = 0;
    CHECK(!isGame(reinterpret_cast<uintptr_t>(page)));
    CHECK(!isGame(at()));
    CHECK(!game::attach());
    CHECK(g_faults == 0);
    VirtualFree(page, 0, MEM_RELEASE);
}
}  // namespace

int main() {
    g_image = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x6000000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));   // past the furthest function
    AddVectoredExceptionHandler(1, countFaults);
    everyWayAlone();
    whatIsNotTheGame();
    lookingNeverFaults();
    header(0, 0); prologue(kHookedPrologue); functions(kAll, false);
    CHECK(game::attach() && game::base() == at());   // the scan finds it too, not only the check
    return report("image_test");
}
