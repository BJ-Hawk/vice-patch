// The Exit and Mods rows with the game's own pause list (src/features/exit-game): what Accept does on each row and the question before
// the game is closed. Everything that touches the game or the screen is a stand-in, the close request included.
#include "../src/features/exit-game/exit_game.cpp"
#include "check.h"
#include <string>
#include <vector>

static uintptr_t g_gameBase;
static int g_row = -1, g_focusedRow = -1, g_closed, g_modsOpened, g_questions, g_released, g_refreshed, g_addedRows;
static bool g_dialogUp, g_menuAlive = true, g_listUp = true;
static bool g_extender, g_native, g_screen, g_screenUp;   // the game's screen: whether it can be shown, and whether it is up
static vp::question::Answer g_answer = vp::question::Answer::None;
static vp::pausehook::Press (*g_accept)();
static std::wstring g_words[2], g_title, g_yes;
static const wchar_t* g_detected;

namespace game { uintptr_t base() { return g_gameBase; } }
namespace vp {
namespace exit_game::overlay { bool init() { return true; } void listShow(HWND, const strings::Text&, int) {} void listHide() {} int rowAt(HWND, POINT) { return -1; } }
namespace exit_game::quit_screen {
void install() {}
void setText(const strings::Text&) {}
bool open() { return g_screenUp = g_screen; }
bool isOpen() { return g_screenUp; }
void tick(const Context&) {}
}
namespace exit_game::selection { int selectedRow(HWND) { return -1; } }
namespace question {
bool init() { return true; }
bool isOpen() { return g_dialogUp; }
void open(const Text& t) { g_dialogUp = true; g_questions++; g_title = t.title; g_yes = t.yes; g_answer = Answer::None; }
Answer poll(HWND, Device) { return g_answer; }
void close() { g_dialogUp = false; }
}
namespace pausehook {
bool install() { return true; }
bool installed() { return true; }
bool addRows(const Row* rows, int count) { g_addedRows = count; return rows[0].label == 700 && rows[0].icon == 1 && rows[1].label == 701 && rows[1].icon == 2; }
void refreshLabels() { g_refreshed++; }
int ownRow(int place) { return place >= 6 ? place - 6 : -1; }
int focusedRow() { return g_focusedRow; }
void onAccept(Press (*fn)()) { g_accept = fn; }
uintptr_t list() { return 0; }
}
namespace extenderrows { bool taken() { return g_extender; } }
namespace texthook {
bool install() { return true; }
void set(int slot, const wchar_t* text) { if (slot < 2) g_words[slot] = text; }
uint32_t hash(int slot) { return 700 + slot; }
const char* settingsText() { return nullptr; }
}
namespace pausemenu {
int selectedRow() { return g_row; }
bool alive() { return g_menuAlive; }
bool listVisible() { return g_listUp; }
bool deselect(int) { return true; }
void restore() {}
void explain() {}
void search() {}
}
namespace inputblock { void install(bool) {} void release() { g_released++; } void set(bool) {} void maskMove(bool, bool) {} void report() {} }
namespace gamelang { void start() {} void fromText(const char*) {} const wchar_t* detected() { return g_detected; } bool failed() { return false; } }
namespace mods_menu { bool isOpen() { return false; } void open() { g_modsOpened++; } bool openNative() { return g_native; } }
namespace pad { int direction() { return 0; } bool down(Button) { return false; } bool playStation() { return false; } std::string describe() { return ""; } }
void closeGame(HWND, ULONGLONG) { g_closed++; }
}

int main() {
    using namespace vp;
    openLog(testDir(L"exit_game").c_str());
    const std::wstring locale = L"en-US";
    Context c{{}, false, reinterpret_cast<HWND>(1), true, Device::KeyboardMouse, locale, 1000};
    auto tick = [&] { exit_game::feature.tick(c); c.now += 16; };
    auto accept = [&](int row) { g_row = row; auto press = g_accept(); tick(); return press == pausehook::Press::Mine; };

    CHECK(exit_game::feature.init());
    tick();
    CHECK(!g_accept);                        // the game is not known yet
    g_gameBase = 1;
    tick();
    CHECK(g_accept && g_addedRows == 2);
    CHECK(g_words[0] == L"Mods" && g_words[1] == L"Exit game");

    c.pauseMenuOpen = true;
    CHECK(!accept(0) && !accept(5));         // the game's own rows are the game's
    CHECK(!g_questions && !g_modsOpened);
    CHECK(accept(6));
    CHECK(g_modsOpened == 1 && !g_questions);

    // The game greyed out a row of its own, so two rows look different and the highlight tells none: the focus does.
    g_focusedRow = 6;
    CHECK(accept(-1) && g_modsOpened == 2);
    g_focusedRow = 0;
    CHECK(!accept(-1) && !accept(0));        // the focus is on a row of the game's
    g_focusedRow = 6;
    CHECK(!accept(3));                       // the highlight is clearly on a row of the game's: an old focus does not override it
    g_listUp = false;
    CHECK(!accept(-1));                      // the list is not on screen: what is known of its focus is old
    g_listUp = true;
    g_focusedRow = -1;
    CHECK(!accept(-1) && g_modsOpened == 2 && !g_questions);

    CHECK(accept(7));
    CHECK(g_questions == 1 && g_title == L"Exit game?" && g_yes == L"Yes" && !g_closed);
    tick();
    CHECK(g_dialogUp && !g_closed);          // nothing answered: nothing happens
    g_answer = question::Answer::No;
    tick();
    CHECK(!g_dialogUp && !g_closed);

    accept(7);
    g_answer = question::Answer::Yes;
    tick();
    CHECK(g_closed == 1);
    tick();
    tick();
    CHECK(g_closed == 1);                    // the game is asked to close once

    // Leaving the pause menu drops the question and gives the input back.
    int released = g_released;
    c.pauseMenuOpen = false;
    tick();
    CHECK(!g_dialogUp && g_released == released + 1);
    tick();
    CHECK(g_released == released + 1);

    // The game's language changes while the menu exists: the rows ask for their words again.
    g_detected = L"pt-BR";
    tick();
    CHECK(g_words[1] == L"Sair do jogo" && g_refreshed == 1);
    g_menuAlive = false;
    g_detected = L"fr-FR";
    tick();
    CHECK(g_words[1] == L"Quitter le jeu" && g_refreshed == 1);

    // With the game's screen available, the Exit row opens it and the mod draws no question.
    g_menuAlive = true;
    c.pauseMenuOpen = true;
    tick();
    g_screen = true;
    const int asked = g_questions;
    CHECK(accept(7));
    CHECK(g_screenUp && g_questions == asked && !g_dialogUp);
    CHECK(!accept(7));                        // while it is up the press is the screen's
    g_screen = g_screenUp = false;
    c.pauseMenuOpen = false;
    tick();

    // With the game's Settings screen ready for our page, the press on Mods is left to the game and the mod's page stays shut.
    g_native = true;
    c.pauseMenuOpen = true;
    tick();
    const int opened = g_modsOpened;
    CHECK(!accept(6) && g_modsOpened == opened);
    g_focusedRow = 6;                        // and so is one made while the game greys out a row of its own, by the focus
    g_row = -1;
    CHECK(g_accept() == pausehook::Press::Others && g_modsOpened == opened);
    g_focusedRow = -1;
    // A script extender's row: its hook would keep the press, so it is sent to the game past it.
    g_extender = true;
    g_row = 6;
    CHECK(g_accept() == pausehook::Press::Game && g_modsOpened == opened);
    g_extender = false;
    CHECK(g_accept() == pausehook::Press::Others);
    g_native = false;
    CHECK(accept(6) && g_modsOpened == opened + 1);
    c.pauseMenuOpen = false;
    tick();

    // Out of focus nothing is pressed for the player.
    c.pauseMenuOpen = true;
    c.focused = false;
    g_row = 7;
    g_accept();
    tick();
    CHECK(g_closed == 1);
    return report("exit_game_test");
}
