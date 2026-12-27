// The update page's behaviour (src/features/update): when it shows, what the buttons do, the star prompt, and how long the startup waits.
// The updater, the page's drawing, the keys and the browser are stand-ins; nothing is downloaded or opened.
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <string>
static std::wstring g_opened;
static HINSTANCE WINAPI fakeOpen(HWND, LPCWSTR, LPCWSTR file, LPCWSTR, LPCWSTR, INT) { g_opened = file; return nullptr; }
#define ShellExecuteW fakeOpen
#include "../src/features/update/update_feature.cpp"
#include "check.h"

namespace upd = vp::update;
namespace screen = vp::update_feature::screen;
static bool g_leader = true, g_checked, g_visible;
static upd::State g_state = upd::State::Idle;
static std::vector<upd::Offer> g_offers;
static std::vector<upd::Outcome> g_outcomes;
static int g_accepted, g_later, g_holds, g_closed, g_clickCode;
static double g_notesMax;
static screen::View g_view;
static vp::ui::Keys g_keys;
using vp::rumble::Pulse;
static std::vector<Pulse> g_pulses;

namespace vp {
namespace update {
void prefetch(const Mod&) {}
void start(const Mod&) {}
bool isLeader() { return g_leader; }
bool checked() { return g_checked; }
State state() { return g_state; }
std::vector<Offer> offers() { return g_offers; }
std::vector<Outcome> outcomes() { return g_outcomes; }
double progress() { return 0.5; }
void accept() { g_accepted++; g_state = State::Installing; }
void later() { g_later++; g_state = State::Idle; }
}
namespace update_feature::screen {
bool init() { return true; }
bool visible() { return g_visible; }
void show(HWND, const View& v, Device) { g_view = v; g_visible = true; }
void hide() { g_visible = false; }
int click() { int c = g_clickCode; g_clickCode = 0; return c; }
double notesMax() { return g_notesMax; }
int wheel() { return 0; }
}
namespace ui { Keys readKeys() { return g_keys; } }
namespace inputblock { void install(bool) {} void hold(bool on) { g_holds += on ? 1 : -1; } }
namespace gamelang { const wchar_t* detected() { return nullptr; } }
namespace rumble { void play(Pulse p) { g_pulses.push_back(p); } }
void closeGame(HWND, ULONGLONG) { g_closed++; }
}

using namespace vp;
namespace uf = vp::update_feature;
static const std::wstring kLocale = L"en-US";
static Context c{{}, false, reinterpret_cast<HWND>(1), true, Device::KeyboardMouse, kLocale, 100000};
static void tick(ULONGLONG later = 16) { c.now += later; uf::feature.tick(c); }
static void press(void (*set)(ui::Keys&)) { g_keys = {}; set(g_keys); tick(); g_keys = {}; tick(); }
static void click(int code) { g_clickCode = code; tick(); }
static bool felt(std::vector<Pulse> expected) { bool same = g_pulses == expected; g_pulses.clear(); return same; }
static void reset(int offers = 1) {
    uf::g_step = uf::Step::Idle;
    uf::g_gaveUp = false;
    uf::g_starOffered = false;
    uf::g_sel = 0;
    uf::g_scroll = 0;
    g_state = upd::State::Ready;
    g_checked = true;
    g_outcomes.clear();
    g_offers.clear();
    for (int i = 0; i < offers; i++) g_offers.push_back({i ? "Other Mod" : "Vice Patch", "1.0.0", "1.1.0", {{"en", "[new] One.\n[fix] Two."}}, 1, 100});
    g_opened.clear();
    c.focused = true;
    c.pauseMenuOpen = false;
}

int main() {
    std::wstring dir = testDir(L"update_feature");
    openLog(dir.c_str());

    // A DLL under another name could not be replaced, so updates stay off. This test is not called VicePatch.dll.
    CHECK(!uf::feature.init());

    // The startup waits for the check, but not forever.
    g_checked = false;
    uf::feature.start();
    CHECK(uf::feature.busy());
    uf::g_startedAt = GetTickCount64() - uf::kGiveUpMs - 1000;
    CHECK(!uf::feature.busy() && uf::g_gaveUp);
    g_state = upd::State::Ready;
    tick();
    CHECK(uf::g_step == uf::Step::Idle && !g_visible);    // no page this session
    g_leader = false;
    reset();
    CHECK(!uf::feature.busy());
    tick();
    CHECK(!g_visible);                                    // another mod is the one that asks
    g_leader = true;
    g_checked = true;
    g_state = upd::State::Idle;
    uf::g_step = uf::Step::Idle;
    CHECK(!uf::feature.busy());                           // nothing to offer

    // The offer. Keys pressed as the page appears do not answer it.
    reset();
    CHECK(uf::feature.busy());
    tick();
    CHECK(g_visible && g_holds == 1 && g_view.rows.size() == 1 && g_view.rows[0].name == L"Vice Patch");
    CHECK(g_view.yes && g_view.no && !g_view.extra && g_view.notes.size() == 2 && g_view.facts.size() == 2);
    CHECK(g_view.languages.size() == 13);
    CHECK(felt({Pulse::Notice}));                         // the page says it is there, once
    press([](ui::Keys& k) { k.enter = true; });
    CHECK(g_accepted == 0 && felt({}));
    tick(uf::kAskGuardMs);

    // Away from the game the page goes, and comes back.
    c.focused = false;
    tick();
    CHECK(!g_visible && g_holds == 0);
    c.focused = true;
    tick();
    CHECK(g_visible && g_holds == 1);

    press([](ui::Keys& k) { k.south = true; });
    CHECK(g_accepted == 1 && uf::g_step == uf::Step::Installing && felt({Pulse::Confirm}));
    CHECK(!g_view.yes && !g_view.no && g_view.selected == -1 && g_view.rows[0].tone == screen::Tone::Working && g_view.rows[0].progress == 0.5);

    // The result, with the one offer to star the repository.
    g_outcomes = {{"Vice Patch", true}};
    g_state = upd::State::Finished;
    tick();
    tick();
    CHECK(uf::g_step == uf::Step::Result && g_view.rows[0].tone == screen::Tone::Done && g_view.yes && g_view.extra);
    CHECK(settings::starAsked("Vice Patch") && felt({Pulse::Done}));
    tick(uf::kResultGuardMs);
    click(5);
    CHECK(g_opened == L"https://github.com/HexAbyss/vice-patch" && uf::g_step == uf::Step::Result && !g_closed && felt({Pulse::Confirm}));
    click(1);
    CHECK(g_closed == 1 && uf::g_step == uf::Step::Done && felt({Pulse::Confirm}));
    tick();
    CHECK(!g_visible && g_holds == 0 && !uf::feature.busy());

    // Another update later: the repository is not asked about again. "Keep playing" leaves the game open.
    reset();
    tick();
    tick(uf::kAskGuardMs);
    click(1);
    g_outcomes = {{"Vice Patch", true}};
    g_state = upd::State::Finished;
    tick();
    tick();
    CHECK(!g_view.extra);
    tick(uf::kResultGuardMs);
    click(2);
    CHECK(g_closed == 1 && uf::g_step == uf::Step::Done);

    // A failed update offers no restart.
    reset();
    tick();
    tick(uf::kAskGuardMs);
    click(1);
    g_outcomes = {{"Vice Patch", false}};
    g_state = upd::State::Finished;
    tick();
    tick();
    CHECK(g_view.rows[0].tone == screen::Tone::Failed && !g_view.yes && g_view.no && g_pulses.back() == Pulse::Failed);
    tick(uf::kResultGuardMs);
    press([](ui::Keys& k) { k.enter = true; });
    CHECK(g_closed == 1 && uf::g_step == uf::Step::Done);

    // Later.
    reset();
    tick();
    tick(uf::kAskGuardMs);
    int accepted = g_accepted;
    g_pulses.clear();
    press([](ui::Keys& k) { k.back = true; });
    CHECK(felt({Pulse::Back}));
    CHECK(g_later == 1 && g_accepted == accepted && uf::g_step == uf::Step::Done);

    // The language, at once and kept; the right stick scrolls the notes, up and down pick the mod, and neither does the other's job.
    reset(2);
    tick();
    tick(uf::kAskGuardMs);                                  // the choice of mod is guarded like the answers
    int before = g_view.languageSelected;
    g_pulses.clear();
    press([](ui::Keys& k) { k.side = 1; });
    CHECK(felt({Pulse::Right}));
    press([](ui::Keys& k) { k.side = -1; });
    CHECK(felt({Pulse::Left}));
    press([](ui::Keys& k) { k.side = 1; });
    CHECK(g_view.languageSelected == (before + 1) % 13 && !settings::language().empty());
    click(100);
    tick();
    CHECK(g_view.languageSelected == 0 && settings::language() == "en-US");
    g_notesMax = 100;
    g_pulses.clear();
    g_keys.scroll = 1;
    tick();
    tick();
    CHECK(uf::g_scroll > 0 && uf::g_scroll < 100);
    for (int i = 0; i < 40; i++) tick();
    CHECK(uf::g_scroll == 100 && g_view.scroll == 100 && uf::g_sel == 0);   // held, it stops at the end
    g_keys = {};
    tick();
    press([](ui::Keys& k) { k.scroll = 1; });               // pressed again there, the mod stays
    CHECK(uf::g_sel == 0 && felt({}));                      // and scrolling is not felt
    press([](ui::Keys& k) { k.scroll = -1; });
    CHECK(uf::g_scroll < 100 && uf::g_sel == 0);
    press([](ui::Keys& k) { k.dir = 1; });                  // the other column's control picks, wherever the notes are
    CHECK(uf::g_sel == 1 && uf::g_scroll == 0 && felt({Pulse::Move}));
    g_keys.dir = 1;
    for (int i = 0; i < 20; i++) tick();                    // held, it moves once, past the end to the first, and scrolls nothing
    CHECK(uf::g_sel == 0 && uf::g_scroll == 0 && felt({Pulse::Move}));
    g_keys = {};
    tick();
    click(11);
    CHECK(uf::g_sel == 1);
    return report("update_feature_test");
}
