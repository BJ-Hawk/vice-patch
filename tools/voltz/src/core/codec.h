// An effect as text: the builder line of effect.h. Voltz saves it, takes it from the clipboard, and reads and writes it in the
// table of the mod's effects in src/shared/rumble.cpp.
#pragma once
#include <string>
#include "shared/effect.h"

namespace vp::voltz {
// Reads a line such as "Effect().ms(35).sides(6, 18)". A comma or a semicolon after it is let by. False if it is not one, or if a
// number is beyond what a vibration can mean; `out` is then left as it was.
bool parse(const std::string& line, rumble::Effect& out);

// The table of rumble.cpp marks each effect with a comment holding its name ("// Move"). Both answer false unless exactly one line
// has that name.
bool readTable(const std::string& source, const std::string& name, rumble::Effect& out);
bool writeTable(std::string& source, const std::string& name, const rumble::Effect& e);
}
