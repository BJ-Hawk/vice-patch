// The game's language found in its memory (src/shared/gamelang.cpp), for when the menu's own text did not answer. text_test covers the
// words themselves; here the search walks objects laid out like the pause component's.
#include "../src/shared/gamelang.cpp"
#include "check.h"
#include <cstdlib>

static uint8_t* g_fakeImage;
static uintptr_t g_component;
namespace game {
uintptr_t base() { return reinterpret_cast<uintptr_t>(g_fakeImage); }
uintptr_t hudComponent(uint32_t) { return g_component; }
bool copy(void* dst, uintptr_t src, size_t n) {
    __try { memcpy(dst, reinterpret_cast<const void*>(src), n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}

int main() {
    using namespace vp::gamelang;
    g_fakeImage = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x2000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    reinterpret_cast<IMAGE_DOS_HEADER*>(g_fakeImage)->e_lfanew = 0x80;
    reinterpret_cast<IMAGE_NT_HEADERS*>(g_fakeImage + 0x80)->OptionalHeader.SizeOfImage = 0x2000;

    search(nullptr);
    CHECK(failed() && !detected());                          // the component is not there yet

    auto* component = static_cast<uint8_t*>(calloc(1, 0x400));
    auto* texts = static_cast<uint8_t*>(calloc(1, 0x400));
    memcpy(component + 0x10, &texts, sizeof texts);
    g_component = reinterpret_cast<uintptr_t>(component);
    search(nullptr);
    CHECK(failed() && !detected());                          // no words in it

    auto put = [&](size_t at, const wchar_t* word) { memcpy(texts + at, word, (wcslen(word) + 1) * 2); };
    put(0x20, L"Estudio de fotos");
    put(0x80, L"Ajustes");
    search(nullptr);
    CHECK(!failed() && detected() && !wcscmp(detected(), L"es-ES"));

    memset(texts, 0, 0x400);                                 // the game reloads its texts in another language
    memcpy(texts + 0x41, "Est\xC3\xBA" "dio de fotos", 18);  // UTF-8, at any address
    search(nullptr);
    CHECK(!wcscmp(detected(), L"pt-BR"));

    memset(texts, 0, 0x400);
    put(0x20, L"Settings and more");                         // a word inside a longer one does not count
    search(nullptr);
    CHECK(failed() && !wcscmp(detected(), L"pt-BR"));        // the last answer stays

    fromText("Einstellungen");
    CHECK(!wcscmp(detected(), L"de-DE"));
    memset(texts, 0, 0x400);
    put(0x20, L"Photo Studio");
    search(nullptr);
    CHECK(!wcscmp(detected(), L"de-DE"));                    // the menu's own text is the better source
    // The words fit two languages: none is taken (the menu says only what Japanese and Traditional Chinese share).
    g_viaText = false;
    g_result = nullptr;
    memset(texts, 0, 0x400);
    put(0x20, L"\u8A2D\u5B9A");
    search(nullptr);
    CHECK(failed() && !detected());

    // The game's own setting. Its default is the hash of "en".
    // The numbers the game held when set to each of its languages.
    const struct { uint32_t id; const wchar_t* locale; } seen[] = {
        {0x08659ED8, L"en-US"}, {0x64CB58DA, L"de-DE"}, {0xC15B10C4, L"es-ES"}, {0xA39448F0, L"es-MX"}, {0xAA176149, L"fr-FR"},
        {0x16E0B732, L"it-IT"}, {0x0FFE1DB5, L"pl-PL"}, {0xBCC4F740, L"pt-BR"}, {0xCF079985, L"ru-RU"}, {0x1A5A82DA, L"zh-TW"},
        {0xB45136C5, L"zh-CN"}, {0x05EB1317, L"ko-KR"},
    };
    for (const auto& s : seen) CHECK(localeOf(s.id, L"en-US") && !wcscmp(localeOf(s.id, L"en-US"), s.locale));
    CHECK(!wcscmp(localeOf(0xBCC4F740, L"pt-PT"), L"pt-PT"));   // the game's one Portuguese, with a launcher in Portugal's
    CHECK(!localeOf(0x12345678u, L"en-US"));

    VirtualFree(g_fakeImage, 0, MEM_RELEASE);
    g_fakeImage = static_cast<uint8_t*>(VirtualAlloc(nullptr, kSystem + 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    memcpy(g_fakeImage + kReadChosen, kReadChosenBytes, sizeof kReadChosenBytes);
    auto set = [](uintptr_t at, const char* code) { const uint32_t id = code ? hashOf(code) : 0; memcpy(g_fakeImage + at, &id, 4); };
    readGame(L"en-US");
    CHECK(!detected());                                      // neither number is filled yet
    set(kSystem, "pt");
    readGame(L"en-US");
    CHECK(detected() && !wcscmp(detected(), L"pt-BR"));      // the system's, while nothing is chosen
    set(kChosen, "zh-hant");
    readGame(L"en-US");
    CHECK(!wcscmp(detected(), L"zh-TW"));                    // the chosen one wins, and a change is followed
    fromText("Einstellungen");
    CHECK(!wcscmp(detected(), L"zh-TW"));                    // the words no longer count
    set(kChosen, "xx");
    readGame(L"en-US");
    fromText("Einstellungen");
    CHECK(!wcscmp(detected(), L"de-DE"));                    // a code the mod does not know: the words again
    return report("gamelang_test");
}
