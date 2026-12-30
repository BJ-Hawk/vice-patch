// The game's text lookup with the mod's hook on it (src/shared/texthook.cpp). The game's lookup and its entries are stand-ins.
#include "../src/shared/texthook.cpp"
#include "check.h"
#include <string>

namespace {
struct Words { const void* const* vtable; const char* text; };
bool readWords(void* self, int, void* record) {
    memcpy(static_cast<uint8_t*>(record) + 0x18, &static_cast<Words*>(self)->text, sizeof(char*));
    return true;
}
const void* const kWordsVt[2] = {nullptr, reinterpret_cast<const void*>(&readWords)};
Words g_settingsWords = {kWordsVt, "Settings"}, g_other = {kWordsVt, "Map"};
int g_lookups;
void* standInLookup(void*, uint32_t hash, uint8_t, void*) {
    g_lookups++;
    return hash == 0x2226fb22 ? &g_settingsWords : hash == 0x1111 ? &g_other : nullptr;
}
std::string says(void* entry) { const char* t = entry ? vp::texthook::wordsOf(entry) : nullptr; return t ? t : ""; }
}  // namespace

int main() {
    using namespace vp::texthook;
    // What the build has and the releases hook. A change here is a change of game build.
    const uint8_t expected[16] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x78};
    CHECK(kLookup == 0x37580D0 && sizeof kLookupBytes == sizeof expected && !memcmp(kLookupBytes, expected, sizeof expected));

    g_original = standInLookup;
    uint64_t table = 0, found = 0;
    CHECK(!settingsText() && text(0) == nullptr && text(-1) == nullptr && text(kSlots) == nullptr);
    CHECK(says(detour(&table, 0x1111, 0, &found)) == "Map" && g_lookups == 1 && !table);   // not ours: the game's answer, untouched

    CHECK(detour(&table, hash(0), 0, &found) == nullptr && g_lookups == 2);                 // a slot with no text is the game's
    set(0, L"Mods");
    set(1, L"Sair do jogo — Não");
    CHECK(says(detour(&table, hash(0), 0, &found)) == "Mods" && g_lookups == 2);
    CHECK(table == kAnyTable && found == kAnyTable);
    CHECK(says(detour(nullptr, hash(1), 0, nullptr)) == "Sair do jogo \xE2\x80\x94 N\xC3\xA3o");   // UTF-8, with no places to report to
    set(0, L"Modos");
    CHECK(std::string(text(0)) == "Modos");
    set(0, L"");
    set(0, nullptr);
    set(-1, L"x");
    set(kSlots, L"x");
    set(0, std::wstring(2000, L'x').c_str());
    CHECK(std::string(text(0)) == "Modos");                                                 // nothing bad gets in

    CHECK(says(detour(&table, 0x2226fb22, 0, &found)) == "Settings");                       // the game's word for Settings is noted
    CHECK(settingsText() && std::string(settingsText()) == "Settings");
    g_settingsWords.text = "Ajustes";
    detour(&table, 0x2226fb22, 0, &found);
    CHECK(std::string(settingsText()) == "Ajustes");

    CHECK(extenderHash(0) == 0 && extenderHash(-1) == 0 && extenderHash(2) == 0);
    return report("texthook_test");
}
