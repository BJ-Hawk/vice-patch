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
    return report("gamelang_test");
}
