// The language the DLL starts with (src/main.cpp): the launcher's, else the system's.
#include "../src/main.cpp"
#include "check.h"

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
    return report("main_test");
}
