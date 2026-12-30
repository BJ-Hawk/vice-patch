// Tells where the game's pause list is the moment the game builds it, so it never has to be searched for (see pausehook.cpp).
#pragma once
#include <cstdint>

namespace vp::pausehook {
// A row of ours in the pause list: the label is a text hash (see texthook.h); `icon` is 0 for the Settings icon the copy brings, 1 for the
// game's Game icon, 2 for its Quit icon.
struct Row { uint32_t label; int icon; };

bool install();       // hooks the two game functions; false when the game build differs or a hook fails (nothing is changed then)
bool installed();     // install() worked: the pause list is noted as the game builds it, so it never has to be searched for
bool addRows(const Row* rows, int count);   // 1 to 4 rows after the game's sixth in every pause list it builds from now on; false (nothing changed) when the game build differs
void refreshLabels();                       // our rows of the list built last ask for their texts again (call only while the list still stands)
bool nativeRows();                          // addRows worked
int ownRow(int place);                      // which of the added rows (0 for the first given to addRows) is the row at that place in the list, told by its label; -1 when none is
int focusedRow();                           // the place in the list of the row that has the game's focus, -1 when none has it (call only while the list still stands)
// Where an Accept goes: on to whoever hooked the game's router before this mod and then to the game; nowhere else; or to the game
// alone, past those hooks.
enum class Press { Others, Mine, Game };
void onAccept(Press (*fn)());               // fn runs on the game's thread for each press of Accept sent to the game's widgets
uintptr_t list();     // the pause list built last, 0 before the first one; it may be gone by now, the caller checks it still stands
}
