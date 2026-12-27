// What installed copies, other mods and players' files depend on. A check that fails here means the change would break one of them:
// change the expected value only when that break is intended.
#include <algorithm>
#include <cstring>
#include <string>
#include "check.h"
#include "features.h"
#include "features/update/config.h"
#include "features/update/strings.h"
#include "shared/settings.h"
#include "shared/update/crypto.h"
#include "shared/update/registry.h"
#include "shared/update/version.h"

int main() {
    using namespace vp;
    // Installed copies ask this repository, look for this name and trust only this key.
    CHECK(!strcmp(update_feature::kName, "Vice Patch"));
    CHECK(!strcmp(update_feature::kRepo, "HexAbyss/vice-patch"));
    CHECK(!wcscmp(update_feature::kDllName, L"VicePatch.dll"));
    std::string key;
    CHECK(update::sha256Hex(update_feature::kKey, sizeof update_feature::kKey, key) &&
          key == "d867056b0e97325c1a89df5aea2c9569d0d1dc1bf8f6f978f7aa57b780b70a81");
    CHECK(update::validVersion(update_feature::kVersion) && !update::isNewer("1.2.0", update_feature::kVersion));

    // Mods built at different times read each other's entry in the shared block.
    CHECK(sizeof(update::Entry) == 712 && update::kMaxEntries == 16);
    CHECK(offsetof(update::Entry, name) == 0 && offsetof(update::Entry, repo) == 32 && offsetof(update::Entry, version) == 96 &&
          offsetof(update::Entry, dir) == 128 && offsetof(update::Entry, key) == 648);

    // Players' choices are under these names.
    CHECK(!wcscmp(settings::kFile, L"hexabyss-update.ini") && !wcscmp(settings::kUpdatesKey, L"updates"));

    // The features, in the order they start; two of them belong to the first block of the startup.
    const struct { const char* name; bool first; } features[] = {{"exit-game", false}, {"filters", false},    {"mods-menu", false},
                                                                 {"pad-cursor", true},  {"skip-start", false}, {"update", true}};
    CHECK(kFeatureCount == 6 && kFeatureCount <= 16);
    for (int i = 0; i < 6 && i < kFeatureCount; i++) {
        CHECK(!strcmp(kFeatures[i].name, features[i].name) && kFeatures[i].first == features[i].first);
        CHECK(kFeatures[i].init && kFeatures[i].tick);
    }

    // Every feature is documented in every language the mod speaks.
    WIN32_FIND_DATAW found;
    HANDLE h = FindFirstFileW(L"src\\features\\*", &found);
    int folders = 0;
    CHECK(h != INVALID_HANDLE_VALUE);
    do {
        std::wstring folder = found.cFileName;
        if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || folder[0] == L'.') continue;
        folders++;
        std::wstring at = L"src\\features\\" + folder + L"\\";
        CHECK(GetFileAttributesW((at + L"README.md").c_str()) != INVALID_FILE_ATTRIBUTES);
        for (int i = 0; i < update_feature::strings::count(); i++) {
            std::wstring code = update_feature::strings::lang(i).code;
            if (code == L"en-US") continue;
            std::wstring doc = at + L"docs\\README." + code + L".md";
            if (GetFileAttributesW(doc.c_str()) == INVALID_FILE_ATTRIBUTES) printf("missing: %ls\n", doc.c_str());
            CHECK(GetFileAttributesW(doc.c_str()) != INVALID_FILE_ATTRIBUTES);
        }
    } while (FindNextFileW(h, &found));
    FindClose(h);
    CHECK(folders == kFeatureCount);
    return report("contract_test");
}
