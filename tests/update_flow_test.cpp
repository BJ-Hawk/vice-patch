// What the updater accepts and installs (src/shared/update/update.cpp): a manifest has to be signed with the mod's key and be well formed,
// a file has to match it, and a mod told not to look makes no request. The release is served from memory and signed with a key made here.
#include "../src/shared/update/update.cpp"
#include "check.h"
#include "fake_release.h"
#include <bcrypt.h>

using namespace vp::update;
namespace {
BCRYPT_KEY_HANDLE g_key;
uint8_t g_public[64];

void makeKey() {
    BCRYPT_ALG_HANDLE alg;
    BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0);
    BCryptGenerateKeyPair(alg, &g_key, 256, 0);
    BCryptFinalizeKeyPair(g_key, 0);
    uint8_t blob[sizeof(BCRYPT_ECCKEY_BLOB) + 64];
    ULONG n = 0;
    BCryptExportKey(g_key, nullptr, BCRYPT_ECCPUBLIC_BLOB, blob, sizeof blob, &n, 0);
    memcpy(g_public, blob + sizeof(BCRYPT_ECCKEY_BLOB), 64);
}
std::string sign(const std::string& data) {
    uint8_t digest[32], sig[64];
    ULONG n = 0;
    BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, (PUCHAR)data.data(), (ULONG)data.size(), digest, 32);
    BCryptSignHash(g_key, nullptr, digest, 32, sig, 64, &n, 0);
    return std::string(reinterpret_cast<char*>(sig), 64);
}
std::string hashOf(const std::string& data) {
    std::string hex;
    sha256Hex(reinterpret_cast<const uint8_t*>(data.data()), data.size(), hex);
    return hex;
}
std::string entry(const std::string& name, const std::string& data) {
    return "{\"name\":\"" + name + "\",\"asset\":\"" + name + ".upd\",\"sha256\":\"" + hashOf(data) + "\",\"size\":" + std::to_string(data.size()) + "}";
}
std::string manifest(const std::string& files, const std::string& name = "Test Mod", const std::string& version = "2.0.0", const std::string& tag = "v2.0.0") {
    return "{\"name\":\"" + name + "\",\"version\":\"" + version + "\",\"tag\":\"" + tag + "\",\"notes\":\"Fixed.\",\"files\":[" + files + "]}";
}
const std::wstring kLatest = L"https://github.com/o/r/releases/latest/download/";
const std::wstring kTag = L"https://github.com/o/r/releases/download/v2.0.0/";
void serve(const std::string& doc) {
    g_web[kLatest + L"update.json"] = doc;
    g_web[kLatest + L"update.json.sig"] = sign(doc);
}
Entry mod(const std::wstring& dir, const char* name = "Test Mod") {
    Entry e{};
    strcpy_s(e.name, name); strcpy_s(e.repo, "o/r"); strcpy_s(e.version, "1.0.0");
    wcsncpy_s(e.dir, dir.c_str(), _TRUNCATE);
    memcpy(e.key, g_public, 64);
    return e;
}
bool accepts(const std::string& doc, const Entry& e) {
    serve(doc);
    Pending p;
    return fetch(e, p);
}
bool waitFor(bool (*done)()) {
    for (int i = 0; i < 500 && !done(); i++) Sleep(10);
    return done();
}
}  // namespace

int main() {
    makeKey();
    std::wstring dir = testDir(L"update_flow");
    vp::openLog(dir.c_str());
    Entry e = mod(dir);
    const std::string dll = "new dll", good = manifest(entry("Mod.dll", dll));

    Pending p;
    bool answered = false;
    CHECK(!fetch(e, p, &answered) && !answered);              // no network, or no release
    serve(good);
    CHECK(fetch(e, p, &answered) && answered);
    CHECK(p.version == "2.0.0" && p.tag == "v2.0.0" && p.files.size() == 1 && p.files[0].name == "Mod.dll" && p.notes.size() == 1);

    // The signature.
    g_web[kLatest + L"update.json"] = good + " ";
    CHECK(!fetch(e, p));                                      // changed after it was signed
    serve(good);
    g_web[kLatest + L"update.json.sig"][5] ^= 1;
    CHECK(!fetch(e, p));
    g_web[kLatest + L"update.json.sig"] = "short";
    CHECK(!fetch(e, p));
    serve(good);
    Entry other = e;
    other.key[0] ^= 1;
    CHECK(!fetch(other, p));                                  // signed with another key

    // A signed manifest is still checked.
    CHECK(!accepts(manifest(entry("Mod.dll", dll), "Another Mod"), e));
    CHECK(!accepts(manifest(entry("Mod.dll", dll), "Test Mod", "2.0.0", "v3.0.0"), e));
    CHECK(!accepts(manifest(entry("Mod.dll", dll), "Test Mod", "1.0.0", "v1.0.0"), e));   // the same version
    CHECK(!accepts(manifest(entry("Mod.dll", dll), "Test Mod", "0.9.0", "v0.9.0"), e));   // never a downgrade
    CHECK(!accepts(manifest(""), e));
    std::string many = entry("a0.dll", dll);
    for (int i = 1; i < 9; i++) many += "," + entry("a" + std::to_string(i) + ".dll", dll);
    CHECK(!accepts(manifest(many), e));
    for (const char* bad : {"..\\\\evil.dll", "../evil.dll", "C:evil.dll", ".hidden", "x.old", "x.new", ""})
        CHECK(!accepts(manifest(entry(bad, dll)), e));        // a name that leaves the folder, or hides in it
    CHECK(!accepts(manifest("{\"name\":\"Mod.dll\",\"asset\":\"Mod.dll.upd\",\"sha256\":\"ABC\",\"size\":1}"), e));
    CHECK(!accepts(manifest("{\"name\":\"Mod.dll\",\"asset\":\"Mod.dll.upd\",\"sha256\":\"" + hashOf(dll) + "\",\"size\":0}"), e));
    CHECK(!accepts(manifest("{\"name\":\"Mod.dll\",\"asset\":\"Mod.dll.upd\",\"sha256\":\"" + hashOf(dll) + "\",\"size\":99999999999}"), e));
    CHECK(!accepts(manifest("{\"name\":\"Mod.dll\"}"), e));
    CHECK(!accepts("{\"name\":\"Test Mod\"}", e) && !accepts("not json", e) && !accepts("", e));
    Entry badRepo = e;
    for (const char* repo : {"", "o", "o/", "/r", "o/r/x", "o r/x", "o/r?x"}) {
        strcpy_s(badRepo.repo, repo);
        CHECK(!safeRepo(badRepo.repo));
    }
    CHECK(safeRepo("HexAbyss/vice-patch"));

    // Notes.
    Json j;
    CHECK(parseJson("{\"en\":\"a\",\"pt-BR\":\"b\",\"bad name\":\"c\",\"fr\":3}", j));
    CHECK(readNotes(j).size() == 2);
    std::string lots = "{";
    for (int i = 0; i < 30; i++) lots += std::string(i ? "," : "") + "\"l" + std::to_string(i) + "\":\"x\"";
    CHECK(parseJson(lots + "}", j) && readNotes(j).size() == 16);

    // Installing: only files that are exactly what the manifest says, and all of them or none.
    writeFile(dir + L"Mod.dll", "old dll");
    writeFile(dir + L"Data.bin", "old data");
    serve(manifest(entry("Mod.dll", dll) + "," + entry("Data.bin", "new data")));
    CHECK(fetch(e, p));
    g_web[kTag + L"Mod.dll.upd"] = dll;
    CHECK(!install(p));                                       // one file is missing
    g_web[kTag + L"Data.bin.upd"] = "NEW data";
    CHECK(!install(p));                                       // same size, other bytes
    g_web[kTag + L"Data.bin.upd"] = "new data and more";
    CHECK(!install(p));
    CHECK(readFile(dir + L"Mod.dll") == "old dll" && readFile(dir + L"Data.bin") == "old data");
    g_web[kTag + L"Data.bin.upd"] = "new data";
    CHECK(install(p));
    CHECK(readFile(dir + L"Mod.dll") == dll && readFile(dir + L"Data.bin") == "new data" && readFile(dir + L"Mod.dll.old") == "old dll");

    // With the checks off there is no request at all.
    serve(good);
    g_web[kTag + L"Mod.dll.upd"] = dll;
    Mod m{"Test Mod", "o/r", "1.0.0", dir, nullptr, {}};
    memcpy(m.key, g_public, 64);
    writeFile(dir + L"hexabyss-update.ini", "[Test Mod]\r\nupdates=0\r\n");
    g_requests = 0;
    prefetch(m);
    Sleep(50);
    CHECK(g_requests == 0 && !g_ahead);

    // The whole path: register, check, offer, "Later", install.
    writeFile(dir + L"hexabyss-update.ini", "");
    start(m);
    CHECK(isLeader());
    CHECK(waitFor([] { return checked(); }) && state() == State::Ready);
    auto offered = offers();
    CHECK(offered.size() == 1 && offered[0].from == "1.0.0" && offered[0].to == "2.0.0" && offered[0].bytes == dll.size());
    later();
    CHECK(state() == State::Idle && laterOf(e) > static_cast<long long>(time(nullptr)) + 23 * 60 * 60);
    g_requests = 0;
    g_checked = false;
    checkThread(nullptr);
    CHECK(g_requests == 0 && state() == State::Idle);         // not asked again for a day
    setLater(e, 0);
    checkThread(nullptr);
    CHECK(state() == State::Ready);
    writeFile(dir + L"Mod.dll", "old dll");
    accept();
    CHECK(waitFor([] { return state() == State::Finished; }));
    CHECK(outcomes().size() == 1 && outcomes()[0].ok && progress() == 1.0 && readFile(dir + L"Mod.dll") == dll);
    accept();
    CHECK(state() == State::Finished);                        // nothing to accept twice
    return report("update_flow_test");
}
