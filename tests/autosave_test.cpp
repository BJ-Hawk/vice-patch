// What "Save and quit" takes as a save on disk (src/features/exit-game/standalone_autosave.cpp): only a complete container, with
// the manifest written last. A wrong yes here closes the game over an unsaved story.
#include "../src/features/exit-game/standalone_autosave.cpp"
#include "check.h"

static std::string le32s(uint32_t v) { return std::string(reinterpret_cast<const char*>(&v), 4); }

int main() {
    using namespace vp::exit_game::autosave;
    const std::wstring dir = testDir(L"autosave");
    vp::openLog(dir.c_str());
    std::string manifest;
    for (const char* s : {"one", "two", "three"}) manifest += le32s(static_cast<uint32_t>(strlen(s))) + s;

    auto write = [&](const wchar_t* name, const std::string& text) { writeFile(dir + name, text); Sleep(30); };
    auto verify = [&] { std::string why, summary; return verifyContainer(fs::path(dir + L"manifest"), why, summary); };

    CHECK(!verify());                              // nothing there
    write(L"blobs", le32s(2));
    write(L"0", "data");
    write(L"manifest", manifest);
    CHECK(!verify());                              // a data file is missing
    write(L"1", "");
    write(L"manifest", manifest);
    CHECK(!verify());                              // or empty
    write(L"1", "header");
    CHECK(!verify());                              // written after the manifest: the save is not committed
    write(L"manifest", manifest);
    CHECK(verify());
    write(L"manifest", manifest.substr(0, manifest.size() - 1));
    CHECK(!verify());                              // cut short
    return report("autosave_test");
}
