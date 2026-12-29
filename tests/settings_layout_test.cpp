// The Vice Patch section of the INI as it is laid out at the start (src/settings_layout.cpp): every setting there, with its default, and
// what the player had kept.
#include <string>
#include "check.h"
#include "features/filters/filters.h"
#include "settings_layout.h"
#include "shared/log.h"
#include "shared/settings.h"

int main() {
    using namespace vp;
    std::wstring dir = testDir(L"settings_layout"), ini = dir + settings::kFile;
    openLog(dir.c_str());

    organizeSettings(dir);
    std::string text = readFile(ini);
    for (const char* line : {"[Vice Patch]", "updates=1\t; ", "vignette=100\t; ", "colourFilter=100\t; ", "filmGrain=100\t; ", "lensEffects=100\t; ", "heatHaze=100\t; "})
        CHECK(contains(text, line));
    organizeSettings(dir);
    CHECK(readFile(ini) == text);   // nothing to do the second time

    // What a player wrote is kept, and saving from the game keeps the explanations.
    writeFile(ini, "[HexAbyss]\r\nlanguage=pt-BR\r\n\r\n[Vice Patch]\r\nupdates=0\r\nvignette=40\r\nstar=1\r\n");
    organizeSettings(dir);
    text = readFile(ini);
    CHECK(contains(text, "language=pt-BR") && contains(text, "updates=0\t; ") && contains(text, "vignette=40\t; ") && contains(text, "star=1"));
    filters::setKept(filters::Vignette, 70);
    text = readFile(ini);
    CHECK(contains(text, "vignette=70\t; ") && settings::language() == "pt-BR" && settings::getInt(L"Vice Patch", L"vignette", -1, 0, 100) == 70);
    return report("settings_layout_test");
}
