// The save behind "Save and quit" (standalone_autosave.cpp).
#pragma once

namespace vp::exit_game::autosave {
enum class Outcome { None, Observed, Failed };
bool request();    // starts one; false when one is already running or cannot be started
Outcome poll();    // its result, once
}
