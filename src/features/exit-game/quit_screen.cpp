// The screen's three answers. "Save and quit" closes the pause menu (the game only saves while it is not paused), asks the game for
// a save, and closes the game only once the save is confirmed; anything else leaves the game open and says so.
#include "quit_screen.h"
#include <windows.h>
#include <atomic>
#include "shared/log.h"
#include "shared/nativealert.h"
#include "shared/rumble.h"
#include "shared/window.h"
#include "standalone_autosave.h"

namespace vp::exit_game::quit_screen {
namespace {
constexpr ULONGLONG kTapMs = 70;       // how long Escape stays down
constexpr ULONGLONG kRetryMs = 1200;   // between two presses, while the menu is still up
constexpr ULONGLONG kReadMs = 1500;    // the saving screen stays at least this long, so it can be read
constexpr ULONGLONG kLeaveMs = 15000;  // the pause menu must be closed by then, or the screen says the game was not saved
constexpr unsigned char kHoldThird = 4;

enum class Stage { Idle, Asking, Leaving, Saving, Failed, Quitting };
std::atomic<Stage> g_stage{Stage::Idle};
std::atomic<const strings::Text*> g_text{nullptr};
bool g_buzzed, g_saved;
int g_tries;
ULONGLONG g_nextTry, g_releaseAt, g_savingAt, g_leaveBy;

nativealert::Page ask(const strings::Text& t) { return {t.title, t.askBody, {t.save, t.cancel, t.quit}, kHoldThird}; }
nativealert::Page saving(const strings::Text& t) { return {t.savingTitle, t.savingBody}; }
nativealert::Page failed(const strings::Text& t) { return {t.failedTitle, t.failedBody, {t.save, t.cancel, t.quit}, kHoldThird}; }

// A real key press by scan code: the game reads Escape from its window's keyboard events.
void escape(bool down) {
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wScan = 0x01;
    in.ki.dwFlags = KEYEVENTF_SCANCODE | (down ? 0 : KEYEVENTF_KEYUP);
    SendInput(1, &in, sizeof in);
}

void letGo() {
    if (!g_releaseAt) return;
    escape(false);
    g_releaseAt = 0;
}

void fail() {
    letGo();
    const strings::Text& t = *g_text.load();
    log("exit-game: the save was not confirmed, the game stays open");
    nativealert::put(failed(t), saving(t));
    rumble::play(rumble::Pulse::Failed);
    g_stage = Stage::Failed;
}

// The pause menu is closed for the player. With the saving screen over it the menu may not take the key, so after two tries the
// screen comes down and the menu gets two more.
void leave(const Context& c) {
    if (!c.pauseMenuOpen) {
        letGo();
        if (g_tries > 2) nativealert::put(saving(*g_text.load()));
        log("exit-game: the pause menu is closed, asking the game to save");
        g_savingAt = c.now;
        g_saved = false;
        g_stage = Stage::Saving;
        if (!autosave::request()) fail();
        return;
    }
    if (c.now >= g_leaveBy) { log("exit-game: the pause menu was not closed in time (game in front: %d)", c.focused); fail(); return; }
    if (g_releaseAt) {
        if (c.now >= g_releaseAt) letGo();
        return;
    }
    if (!c.focused || c.now < g_nextTry) return;
    if (g_tries == 4) { log("exit-game: the pause menu did not close"); fail(); return; }
    if (g_tries == 2) nativealert::close();
    log("exit-game: closing the pause menu (try %d)", ++g_tries);
    escape(true);
    g_releaseAt = c.now + kTapMs;
    g_nextTry = c.now + kRetryMs;
}
}  // namespace

void install() { nativealert::install(); }

void setText(const strings::Text& text) { g_text = &text; }

bool open() {
    const strings::Text* t = g_text.load();
    if (!t || !nativealert::open(ask(*t), saving(*t))) return false;
    g_buzzed = false;
    g_stage = Stage::Asking;
    return true;
}

bool isOpen() { return nativealert::isOpen(); }

void tick(const Context& c) {
    if (g_stage == Stage::Asking && !g_buzzed) {
        g_buzzed = true;
        rumble::play(rumble::Pulse::Confirm);
    }
    const int choice = nativealert::take();
    if (choice == 2) {
        log("exit-game: quit without saving, closing the game window");
        rumble::play(rumble::Pulse::Confirm);
        closeGame(c.window, c.now);
        g_stage = Stage::Quitting;
        return;
    }
    if (choice == 1) {
        rumble::play(rumble::Pulse::Back);
        g_stage = Stage::Idle;
    } else if (choice == 0) {
        log("exit-game: save and quit");
        rumble::play(rumble::Pulse::Confirm);
        g_tries = 0;
        g_nextTry = c.now + 250;
        g_leaveBy = c.now + kLeaveMs;
        g_stage = Stage::Leaving;
    }
    switch (g_stage.load()) {
    case Stage::Asking:
        // The pause menu went away under the question (the Start button): the question goes with it.
        if (!c.pauseMenuOpen) { nativealert::close(); g_stage = Stage::Idle; }
        break;
    case Stage::Leaving: leave(c); break;
    case Stage::Saving: {
        if (!g_saved) {
            const autosave::Outcome result = autosave::poll();
            if (result == autosave::Outcome::Failed) { fail(); break; }
            g_saved = result == autosave::Outcome::Observed;
        }
        if (g_saved && c.now - g_savingAt >= kReadMs) {
            log("exit-game: saved, closing the game window");
            closeGame(c.window, c.now);
            g_stage = Stage::Quitting;
        }
        break;
    }
    default: break;
    }
}
}  // namespace vp::exit_game::quit_screen
