// A release as scripts\sign-update.ps1 writes it is one the updater accepts and installs. The script signs with a key it makes here,
// in build\test: the real signing key is never touched (-KeyFile, and UPDATE_KEY_FILE pointed at the same test key).
#include "../src/shared/update/update.cpp"
#include "check.h"
#include "fake_release.h"

using namespace vp::update;

static int script(const std::wstring& args) {
    std::wstring command = L"powershell -NoProfile -ExecutionPolicy Bypass -File scripts\\sign-update.ps1 " + args + L" >build\\test\\release\\script.log 2>&1";
    return _wsystem(command.c_str());
}

int main() {
    std::wstring dir = testDir(L"release"), in = testDir(L"release\\in"), out = testDir(L"release\\out"), mods = testDir(L"release\\mods");
    vp::openLog(dir.c_str());
    const std::wstring key = L"build\\test\\release\\key.json";
    SetEnvironmentVariableW(L"UPDATE_KEY_FILE", key.c_str());

    CHECK(script(L"-NewKey -KeyFile " + key) == 0);
    std::string text = readFile(dir + L"key.json");
    Entry e{};
    strcpy_s(e.name, "Vice Patch"); strcpy_s(e.repo, "o/r"); strcpy_s(e.version, "1.0.0");
    wcsncpy_s(e.dir, mods.c_str(), _TRUNCATE);
    Json j;
    size_t open = text.find('{');   // the file may start with a byte order mark
    CHECK(open != std::string::npos && parseJson(text.substr(open), j) && j.get("x") && j.get("y"));
    if (g_failed) return report("release_test");
    std::string hex = j.get("x")->str + j.get("y")->str;
    CHECK(hex.size() == 128);
    for (int i = 0; i < 64 && hex.size() == 128; i++) e.key[i] = static_cast<uint8_t>(std::stoi(hex.substr(i * 2, 2), nullptr, 16));
    CHECK(script(L"-NewKey -KeyFile " + key) != 0);          // an existing key is never written over

    std::string dll(100000, 'x');
    dll += "the new build";
    writeFile(in + L"VicePatch.dll", dll);
    writeFile(mods + L"VicePatch.dll", "the old build");
    CHECK(script(L"-Name \"Vice Patch\" -Version 9.9.9 -Files build\\test\\release\\in\\VicePatch.dll -Out build\\test\\release\\out -Notes \"[fix] A fix.\" -KeyFile " + key) == 0);
    g_web[L"https://github.com/o/r/releases/latest/download/update.json"] = readFile(out + L"update.json");
    g_web[L"https://github.com/o/r/releases/latest/download/update.json.sig"] = readFile(out + L"update.json.sig");
    g_web[L"https://github.com/o/r/releases/download/v9.9.9/VicePatch.dll.upd"] = readFile(out + L"VicePatch.dll.upd");

    Pending p;
    CHECK(fetch(e, p));
    CHECK(p.version == "9.9.9" && p.files.size() == 1 && p.files[0].name == "VicePatch.dll" && p.notes.size() == 1 && p.notes[0].second == "[fix] A fix.");
    CHECK(install(p) && readFile(mods + L"VicePatch.dll") == dll);
    if (g_failed) printf("%s\n", readFile(dir + L"script.log").c_str());
    return report("release_test");
}
