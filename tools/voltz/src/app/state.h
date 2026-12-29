// What the program holds and what it does, apart from how it looks.
#pragma once
#include <windows.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include "core/history.h"
#include "i18n/strings.h"
#include "shared/rumble.h"

using std::max;
using std::min;

namespace vp::voltz {
using rumble::Curve;
using rumble::Effect;
using rumble::Part;
using rumble::Pulse;

struct Modded { const char* tag; Pulse pulse; };   // tag: the name in the comment of its line in rumble.cpp
constexpr int kMods = 8;
extern const Modded kMod[kMods];                   // the mod's effects, in the order of Text::Move and on
enum class Over { None, Languages, Pick, Replace, Delete, Keys, About };   // the dialog up over the window

extern HWND g_window;
extern Doc g_doc;                                       // A and B
extern History g_history;
extern int g_lang, g_focus, g_fileScroll, g_propScroll, g_target;
extern int g_menu;                                      // the open menu, -1 for none
extern bool g_active;                                   // the window has the focus
extern int g_caption;                                   // the window button under the mouse, as its HT code
extern unsigned g_closed;                               // the folded sections of the properties, a bit each
extern Effect g_table[kMods];                           // the mod's effects, as rumble.cpp has them
extern std::vector<std::wstring> g_files;               // the library's
extern std::wstring g_repo, g_library, g_settings;
extern Over g_over;
extern Text g_message;
extern bool g_warn;
extern ULONGLONG g_messageUntil, g_playStart, g_playEnd;
constexpr int kMostWait = 60;                           // seconds
extern bool g_waits;                                    // Play waits, for the pad to be picked up
extern int g_wait;                                      // and for how long, seconds
extern ULONGLONG g_countUntil;                          // when the play waited for starts, 0 for none
constexpr int kMostGap = 60;                            // seconds
extern bool g_loop, g_looping;                          // Play goes on until Stop; and it is going on now
extern int g_loopGap;                                   // the pause between one play of the loop and the next, seconds

const wchar_t* tr(Text t);
Slot& slot();
Effect& current();
Part& part();                                           // the chosen one of the current effect
std::wstring line(const Effect& e);
std::wstring modName(int i);
std::wstring slotName(const Slot& s);                   // the file's, or the mod effect it came from
bool modified(const Slot& s);                           // changed since it was taken or saved
std::wstring title();
void repaint();
void say(Text t, bool warn = false);

void findFolders();
void loadSettings();
void saveSettings();
void loadTable();
void listFiles();
void snapshot();
void undo();
void redo();
template <class F> void edit(F change) {
    snapshot();
    change();
    repaint();
}
void play();                                            // as the mouse and the keyboard ask for it: after the wait, if it is on
void playNow();                                         // at once, as the pad's own button does
bool inPlay(ULONGLONG now);                             // from Play until the effect, the wait before it or its loop is over
void tick(ULONGLONG now);                               // starts the play waited for, or the loop's next, when its time comes
int secondsLeft(ULONGLONG now);                         // of the wait, rounded up; 0 when there is none
int secondsToNext(ULONGLONG now);                       // of the loop's pause, the same way
void stop();
extern bool g_compared;   // A or B was asked for: from then on each keeps its own
void switchAB();
void copyAB();
void addPart();
void removePart();
void selectMod(int i);
void shape(int which);
void openPath(const std::wstring& path);
void open();
void save(bool askAlways = false);
void forget(const std::wstring& path);
void recycle();
void copyLine();
void paste();
void askApply();
void applyToMod();
}
