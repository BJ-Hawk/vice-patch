// What the tests share: CHECK, the last line of a test, and an empty folder under build\test (test.bat runs from the repository root).
#pragma once
#include <windows.h>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

static int g_failed;
#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); fflush(stdout); g_failed++; } } while (0)

inline int report(const char* name) {
    if (g_failed) { printf("%s: %d check(s) failed\n", name, g_failed); return 1; }
    printf("%s: ok\n", name);
    return 0;
}

// build\test\<name>\, with a trailing backslash, without the files an earlier run left in it.
inline std::wstring testDir(const wchar_t* name) {
    wchar_t cwd[MAX_PATH];
    GetCurrentDirectoryW(MAX_PATH, cwd);
    std::wstring dir = std::wstring(cwd) + L"\\build";
    CreateDirectoryW(dir.c_str(), nullptr);
    dir += L"\\test";
    CreateDirectoryW(dir.c_str(), nullptr);
    dir += std::wstring(L"\\") + name + L"\\";
    CreateDirectoryW(dir.c_str(), nullptr);
    WIN32_FIND_DATAW found;
    HANDLE h = FindFirstFileW((dir + L"*").c_str(), &found);
    if (h != INVALID_HANDLE_VALUE) {
        do { if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) DeleteFileW((dir + found.cFileName).c_str()); } while (FindNextFileW(h, &found));
        FindClose(h);
    }
    return dir;
}

inline std::string readFile(const std::wstring& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
inline void writeFile(const std::wstring& path, const std::string& text) { std::ofstream(path, std::ios::binary | std::ios::trunc) << text; }
inline bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
