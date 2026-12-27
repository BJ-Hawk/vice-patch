// The screen filters (src/features/filters): finding the game's values by name, keeping part of them, and the choice saved in the INI.
#include "../src/features/filters/filters.cpp"
#include "check.h"
#include <cmath>

namespace {
uint64_t standInUpdate(void*) { return 0x1234; }
bool near_(float a, float b) { return std::fabs(a - b) < 0.0001f; }
}

int main() {
    using namespace vp::filters;
    // What the build has and the releases hook. A change here is a change of game build.
    const uint8_t expected[16] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x48, 0xC5, 0xF8, 0x29};
    CHECK(kUpdate == 0x052a9590 && kFrame == 0x0ab48d40 && kNames == 0x0764b2c8 && kNameCount == 0x0764b2d0);
    CHECK(!memcmp(kUpdateBytes, expected, sizeof expected));
    CHECK(joaat("postfx_noise") == joaat("PostFX_Noise"));

    // The keys are what players have in their INI: renaming one loses their choice.
    const wchar_t* keys[] = {L"vignette", L"colourFilter", L"filmGrain", L"lensEffects", L"heatHaze"};
    CHECK(Count == 5);
    for (int i = 0; i < Count; i++) CHECK(!wcscmp(key(static_cast<Id>(i)), keys[i]));

    vp::openLog(testDir(L"filters").c_str());
    CHECK(feature.init());
    for (int i = 0; i < Count; i++) CHECK(kept(static_cast<Id>(i)) == 100);   // by default the game's picture is untouched
    CHECK(!available());

    auto* image = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0xb000000, MEM_RESERVE, PAGE_NOACCESS));
    uintptr_t base = reinterpret_cast<uintptr_t>(image);
    auto commit = [&](uintptr_t at, size_t n) { CHECK(VirtualAlloc(image + at, n, MEM_COMMIT, PAGE_EXECUTE_READWRITE) != nullptr); };
    commit(kNames, 0x100);
    commit(kFrame, kMaxVars * sizeof(float));
    commit(kUpdate, 0x100);
    CHECK(!resolve(base));                                   // the table is not filled in yet
    CHECK(!resolve(0x10000));                                // not memory at all

    struct Entry { uint32_t hash, index; };
    static Entry table[kVarCount + 2];
    for (int v = 0; v < kVarCount; v++) table[v] = {joaat(kVars[v].name), static_cast<uint32_t>(100 + v)};
    table[kVarCount] = {0x12345678, 5};
    *reinterpret_cast<Entry**>(image + kNames) = table;
    *reinterpret_cast<uint16_t*>(image + kNameCount) = kVarCount + 1;
    table[3].index = kMaxVars;                               // out of the array: left alone
    CHECK(resolve(base));
    for (int v = 0; v < kVarCount; v++) CHECK(g_index[v] == (v == 3 ? -1 : 100 + v));

    float* frame = reinterpret_cast<float*>(image + kFrame);
    g_frame = frame;
    g_update = standInUpdate;
    auto fill = [&] { for (int v = 0; v < kVarCount; v++) frame[100 + v] = 3.0f; frame[5] = 3.0f; };

    fill();
    setKept(Vignette, 0);
    CHECK(updateDetour(nullptr) == 0x1234);                  // the game's result goes through
    CHECK(frame[100] == 3.0f);                               // not before the hook is ready
    g_ready = true;
    setKept(FilmGrain, 50);
    updateDetour(nullptr);
    for (int v = 0; v < kVarCount; v++) {
        float want = v == 3 ? 3.0f : kVars[v].filter == Vignette ? kVars[v].neutral : kVars[v].filter == FilmGrain ? 1.5f : 3.0f;
        CHECK(near_(frame[100 + v], want));
    }
    CHECK(frame[5] == 3.0f);                                 // a value that is not a filter's

    setKept(HeatHaze, -5);
    setKept(LensEffects, 250);
    CHECK(kept(HeatHaze) == 0 && kept(LensEffects) == 100 && kept(FilmGrain) == 50);
    CHECK(feature.init() && kept(FilmGrain) == 50 && kept(Vignette) == 0);   // saved, and read back at the next start

    CHECK(!install(base));                                   // other code where the update should be: nothing is written
    CHECK(image[kUpdate] == 0);
    memcpy(image + kUpdate, expected, sizeof expected);
    CHECK(install(base) && image[kUpdate] == 0xE9);
    return report("filters_test");
}
