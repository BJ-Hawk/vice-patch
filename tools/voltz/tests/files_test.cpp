// What the program is shipped with: its icon, version information, manifest and pages.
#include <set>
#include <vector>
#include "check.h"

static void icon() {
    const std::string file = get(L"assets\\voltz.ico");
    CHECK(file.size() > 6 && file[2] == 1);
    std::set<int> sizes;
    for (size_t i = 0, count = file.size() > 6 ? static_cast<unsigned char>(file[4]) : 0; i < count && 6 + 16 * (i + 1) <= file.size(); i++) {
        const int side = static_cast<unsigned char>(file[6 + 16 * i]);
        sizes.insert(side ? side : 256);
    }
    CHECK((sizes == std::set<int>{16, 20, 24, 32, 48, 64, 128, 256}));
    for (int side : sizes) {
        HANDLE icon = LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON, side, side, 0);   // this test has the resources too
        CHECK(icon != nullptr);
        if (icon) DestroyIcon(static_cast<HICON>(icon));
    }
}

static void version() {
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    DWORD unused = 0, size = GetFileVersionInfoSizeW(exe, &unused);
    std::vector<char> data(size);
    CHECK(size && GetFileVersionInfoW(exe, 0, size, data.data()));
    auto value = [&](const wchar_t* name) -> std::wstring {
        wchar_t* text = nullptr;
        UINT chars = 0;
        const std::wstring key = std::wstring(L"\\StringFileInfo\\040904b0\\") + name;
        return size && VerQueryValueW(data.data(), key.c_str(), reinterpret_cast<void**>(&text), &chars) && chars ? text : L"";
    };
    CHECK(value(L"ProductName") == L"Voltz" && value(L"FileDescription") == L"Voltz" && value(L"CompanyName") == L"HexAbyss");
    const std::wstring number = value(L"ProductVersion");   // the about box shows the same one
    CHECK(!number.empty() && get(L"src\\ui\\overlay.cpp").find("L\"" + std::string(number.begin(), number.end())) != std::string::npos);
    CHECK(get(L"assets\\app.manifest").find("PerMonitorV2") != std::string::npos);
}

// Every link of a page to a file of the repository leads somewhere.
static void links(const std::wstring& page, const std::string& text) {
    const std::wstring folder = page.find(L'\\') == std::wstring::npos ? L"" : page.substr(0, page.find_last_of(L'\\') + 1);
    for (size_t at = text.find("]("); at != std::string::npos; at = text.find("](", at + 1)) {
        std::string target = text.substr(at + 2, text.find(')', at + 2) - at - 2);
        target = target.substr(0, target.find('#'));
        if (target.empty() || target.find("://") != std::string::npos) continue;
        if (!there(folder + std::wstring(target.begin(), target.end()))) { std::printf("%ls: no %s\n", page.c_str(), target.c_str()); failed++; }
    }
}

static void pages() {
    std::vector<std::wstring> all = {L"README.md"};
    for (const wchar_t* code : {L"pt-BR", L"pt-PT", L"es-ES", L"es-MX", L"fr-FR", L"de-DE", L"it-IT", L"pl-PL", L"ru-RU", L"ko-KR", L"zh-CN", L"zh-TW"})
        all.push_back(std::wstring(L"docs\\README.") + code + L".md");
    for (const std::wstring& page : all) {
        const std::string text = get(page);
        const bool ok = !text.compare(0, 7, "# Voltz") && text.find("tools\\voltz\\build.bat") != std::string::npos &&
                        text.find("screenshot.png") != std::string::npos && text.find("\nvoltz/") != std::string::npos &&
                        text.find("tests/") != std::string::npos && text.find("\\Voltz`") != std::string::npos;   // Documents, by the name each Windows shows
        if (!ok) { std::printf("%ls: not the page it should be\n", page.c_str()); failed++; }
        for (size_t at = text.find("Volt"); at != std::string::npos; at = text.find("Volt", at + 1))
            if (at + 4 >= text.size() || !islower(static_cast<unsigned char>(text[at + 4]))) { std::printf("%ls: the old name\n", page.c_str()); failed++; break; }
        links(page, text);
    }
    CHECK(!get(L"docs\\screenshot.png").compare(0, 4, "\x89PNG"));
}

int main() {
    icon();
    version();
    pages();
    return done("files_test");
}
