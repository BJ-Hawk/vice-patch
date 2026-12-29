// The language the DLL starts with (src/main.cpp): the launcher's, else the system's.
#include "../src/main.cpp"
#include "check.h"
#include <fstream>
#include <iterator>

int main() {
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
