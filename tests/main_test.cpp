// The language the DLL starts with (src/main.cpp): the launcher's, else the system's. And what loading it does at once: a launcher's own
// start screen skip and Exit row are switched off before anything of the mod's runs. The mod's thread is a stand-in that only looks.
#include <windows.h>
#include <string>

static std::wstring env(const wchar_t* name) {
    wchar_t v[8] = L"";
    GetEnvironmentVariableW(name, v, 8);
    return v;
}
static std::wstring g_fast, g_exit;
static HANDLE WINAPI fakeThread(LPSECURITY_ATTRIBUTES, SIZE_T, LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD) {
    g_fast = env(L"LARP_FAST_STARTUP");
    g_exit = env(L"LARP_EXIT_GAME");
    return nullptr;
}
#define CreateThread fakeThread
#include "../src/main.cpp"
#include "check.h"
#include <fstream>
#include <iterator>

int main() {
    SetEnvironmentVariableW(L"LARP_FAST_STARTUP", L"1");   // as a launcher set to start fast leaves it
    SetEnvironmentVariableW(L"LARP_EXIT_GAME", nullptr);   // unset means on
    DllMain(nullptr, DLL_PROCESS_ATTACH, nullptr);
    CHECK(g_fast == L"0" && g_exit == L"0");

    auto with = [](const wchar_t* value) {
        SetEnvironmentVariableW(L"LARP_GAME_LANGUAGE", value);
        return gameLocale();
    };
    std::wstring system = with(nullptr);
    CHECK(!system.empty() && system.find(L'_') == std::wstring::npos);
    CHECK(with(L"pt-BR") == L"pt-BR");
    CHECK(with(L"pt_BR") == L"pt-BR");
    CHECK(with(L"zh_Hant_TW") == L"zh-Hant-TW");
    for (const wchar_t* follow : {L"", L"auto", L"AUTO", L"default", L"system"}) CHECK(with(follow) == system);

    // Where the pad is only reached while asked for, it has to be asked for before a panel opens, or the button that opened the
    // panel counts again (inputblock::sync). The loop cannot be run here, so its source is checked: the call, after the features.
    std::ifstream file("src/main.cpp", std::ios::binary);
    const std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const size_t ticks = source.find("f.tick(c)"), asks = source.find("vp::inputblock::sync(c.pauseMenuOpen || !secondBlock);");
    CHECK(ticks != std::string::npos && asks != std::string::npos && asks > ticks);
    return report("main_test");
}
