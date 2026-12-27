// The log players send with a report (src/shared/log.cpp and diagnostic.cpp): the last run is kept, the mods folder is listed, and
// nothing personal goes in (no folders, which hold the user's name).
#include <string>
#include "check.h"
#include "shared/diagnostic.h"
#include "shared/log.h"

static std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return s;
}

int main() {
    std::wstring dir = testDir(L"diagnostic");
    vp::openLog(dir.c_str());
    CHECK(vp::logDirectory() == dir);
    vp::log("first run %d", 1);
    vp::openLog((testDir(L"diagnostic_other")).c_str());   // closes nothing, but moves on
    std::wstring second = testDir(L"diagnostic_second");
    writeFile(second + L"VicePatch.log", "the run before\r\n");
    writeFile(second + L"VicePatch.dll", "12345");
    writeFile(second + L"Other.asi", "1234567");
    writeFile(second + L"notes.txt", "n");
    writeFile(second + L"other.log", "not listed");
    CreateDirectoryW((second + L"folder").c_str(), nullptr);
    vp::openLog(second.c_str());
    CHECK(readFile(second + L"VicePatch.previous.log") == "the run before\r\n");

    vp::log("hello %s", "there");
    vp::diagnostic::startup();
    vp::diagnostic::gameFound();
    vp::diagnostic::stillWaiting();
    std::string log = readFile(second + L"VicePatch.log");
    CHECK(log.size() > 10 && log[0] == '[' && contains(log, "] hello there"));
    CHECK(contains(log, "diagnostic: Windows "));
    CHECK(contains(log, "mods folder: VicePatch.dll (5 bytes)") && contains(log, "mods folder: Other.asi (7 bytes)") && contains(log, "mods folder: notes.txt (1 bytes)"));
    CHECK(contains(log, "holds 3 files, 2 of them DLLs or ASIs"));
    CHECK(!contains(log, "other.log") && contains(log, "not loaded"));

    char user[256] = "";
    GetEnvironmentVariableA("USERNAME", user, sizeof user);
    std::string all = lower(log);
    CHECK(!contains(all, ":\\") && !contains(all, "\\users\\"));
    CHECK(!user[0] || !contains(all, lower(user)));
    return report("diagnostic_test");
}
