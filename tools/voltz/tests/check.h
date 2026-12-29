// What every test uses. Each tests\*_test.cpp is its own program; test.bat builds and runs them all, from the tool's folder.
#pragma once
#include <windows.h>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

static int failed;
#define CHECK(x) do { if (!(x)) { std::printf("%s(%d): %s\n", __FILE__, __LINE__, #x); failed++; } } while (0)

inline int done(const char* name) {
    if (failed) { std::printf("%s: %d checks failed\n", name, failed); return 1; }
    std::printf("%s: ok\n", name);
    return 0;
}

// An empty folder of the test's own, under build\test.
inline std::wstring scratch(const wchar_t* name) {
    wchar_t root[MAX_PATH];
    GetFullPathNameW(L"build\\test\\tmp", MAX_PATH, root, nullptr);
    CreateDirectoryW(root, nullptr);
    const std::wstring dir = std::wstring(root) + L"\\" + name;
    CreateDirectoryW(dir.c_str(), nullptr);
    WIN32_FIND_DATAW found;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &found);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring path = dir + L"\\" + found.cFileName;
            SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
            DeleteFileW(path.c_str());   // says no to the folders
        } while (FindNextFileW(h, &found));
        FindClose(h);
    }
    return dir;
}

inline void put(const std::wstring& path, const std::string& data) { std::ofstream(path, std::ios::binary) << data; }
inline std::string get(const std::wstring& path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}
inline bool there(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }
