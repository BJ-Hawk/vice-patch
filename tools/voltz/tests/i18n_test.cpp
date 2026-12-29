// The texts in every language, and which language a Windows locale gets.
#include <cstring>
#include <set>
#include <string>
#include "check.h"
#include "i18n/strings.h"

using namespace vp::voltz;

static void texts() {
    CHECK(kLanguageCount == 13);   // the mod's languages
    std::set<std::string> codes;
    std::set<std::wstring> own;
    for (int i = 0; i < kLanguageCount; i++) {
        const Language& l = kLanguages[i];
        CHECK(codes.insert(l.code).second && own.insert(l.name).second);
        CHECK(std::strlen(l.code) == 5 && l.code[2] == '-');
        CHECK(l.font && l.font[0]);
        for (int t = 0; t < static_cast<int>(Text::Count); t++) {
            const wchar_t* s = l.text[t];
            if (!s || !s[0]) { std::printf("%s lacks text %d\n", l.code, t); failed++; continue; }
            const std::wstring text = s;
            const bool sound = text.front() != L' ' && text.back() != L' ' && text.find(L'\uFFFD') == std::wstring::npos;
            const bool mark = text.find(L"{0}") != std::wstring::npos;
            if (!sound || mark != (t == static_cast<int>(Text::CopyTo))) { std::printf("%s: text %d is wrong\n", l.code, t); failed++; }
        }
    }
}

static const char* is(const wchar_t* locale) { return kLanguages[languageFor(locale)].code; }

static void locales() {
    for (int i = 0; i < kLanguageCount; i++) {
        std::wstring code(kLanguages[i].code, kLanguages[i].code + 5);
        CHECK(languageFor(code.c_str()) == i);
        for (wchar_t& c : code) c = static_cast<wchar_t>(towlower(c));
        CHECK(languageFor(code.c_str()) == i);   // --lang is typed by hand
        for (wchar_t& c : code) c = static_cast<wchar_t>(towupper(c));
        CHECK(languageFor(code.c_str()) == i);
    }
    const struct { const wchar_t* locale; const char* code; } each[] = {
        {L"en-GB", "en-US"}, {L"pt-AO", "pt-BR"}, {L"pt", "pt-BR"},      {L"es-AR", "es-MX"},      {L"es-US", "es-MX"},      {L"es-ar", "es-MX"},
        {L"es", "es-ES"},    {L"fr-CA", "fr-FR"}, {L"de-AT", "de-DE"},   {L"it-CH", "it-IT"},      {L"ru-BY", "ru-RU"},      {L"ko-KP", "ko-KR"},
        {L"zh-HK", "zh-TW"}, {L"zh-MO", "zh-TW"}, {L"zh-Hant-TW", "zh-TW"}, {L"zh-hant", "zh-TW"}, {L"zh-Hans-CN", "zh-CN"}, {L"zh-SG", "zh-CN"},
        {L"ja-JP", "en-US"}, {L"", "en-US"},      {L"x", "en-US"},       {L"a-very-long-locale-name-that-goes-on", "en-US"}};
    for (const auto& one : each)
        if (std::strcmp(is(one.locale), one.code)) { std::printf("%ls gave %s, not %s\n", one.locale, is(one.locale), one.code); failed++; }
    CHECK(!std::strcmp(is(nullptr), "en-US"));
}

int main() {
    texts();
    locales();
    return done("i18n_test");
}
