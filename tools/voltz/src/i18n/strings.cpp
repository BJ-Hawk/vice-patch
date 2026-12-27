// The list of languages, each in its own file under lang/, and which one suits a Windows locale. A new language is a new file
// there and its line here; tests/i18n_test.cpp checks that no list is short.
#include "i18n/strings.h"
#include <cwchar>
#include <cwctype>

namespace vp::voltz {
#define UI L"Segoe UI"

const Language kLanguages[] = {
#include "i18n/lang/en-US.inc"
#include "i18n/lang/pt-BR.inc"
#include "i18n/lang/pt-PT.inc"
#include "i18n/lang/es-ES.inc"
#include "i18n/lang/es-MX.inc"
#include "i18n/lang/fr-FR.inc"
#include "i18n/lang/de-DE.inc"
#include "i18n/lang/it-IT.inc"
#include "i18n/lang/pl-PL.inc"
#include "i18n/lang/ru-RU.inc"
#include "i18n/lang/ko-KR.inc"
#include "i18n/lang/zh-CN.inc"
#include "i18n/lang/zh-TW.inc"
};
const int kLanguageCount = static_cast<int>(sizeof kLanguages / sizeof kLanguages[0]);

int languageFor(const wchar_t* locale) {
    wchar_t name[16] = {};
    wcsncpy(name, locale ? locale : L"", 15);
    // The variants Windows names that the mod's list does not.
    if (!_wcsnicmp(name, L"zh-Hant", 7) || !_wcsnicmp(name, L"zh-HK", 5) || !_wcsnicmp(name, L"zh-MO", 5)) wcscpy(name, L"zh-TW");
    auto find = [&](size_t n) {
        for (int i = 0; i < kLanguageCount; i++) {
            size_t k = 0;
            while (k < n && kLanguages[i].code[k] && towlower(kLanguages[i].code[k]) == towlower(name[k])) k++;
            if (k == n) return i;
        }
        return -1;
    };
    int exact = find(5);
    if (exact >= 0) return exact;
    if (!_wcsnicmp(name, L"es-", 3) && _wcsicmp(name, L"es-ES")) return 4;   // the Spanish of the Americas
    int near = find(2);
    return near >= 0 ? near : 0;
}
}  // namespace vp::voltz
