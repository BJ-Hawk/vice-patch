// Every text of the program, in the languages of the mod.
#pragma once

namespace vp::voltz {
enum class Text {
    ModEffects, MyEffects, Empty,
    Move, Confirm, Back, L1, R1, UpdateShows, UpdateDone, UpdateFailed,
    Play, Stop, CopyTo, Undo, AddPart, RemovePart, Left, Right,
    Strength, Timing, Texture, Shape, Whole, Calibration,
    LeftStart, LeftEnd, RightStart, RightEnd, Length, Wait, Tremolo, TremoloOn, Repeats, Pause, Gain, Minimum,
    Even, Late, Early, Flat, FadeOut, FadeIn, Swell, SweepRight, SweepLeft, Urgent,
    Line, Copy, Paste, Save, Open, Delete, Apply,
    ApplyTitle, ReplaceTitle, Before, After, Write, Cancel, DeleteTitle, Recycle,
    Applied, ApplyFailed, NoSource, BadLine, BadFile, Copied, Saved, SaveFailed, NoPad, PadRefused,
    HintKeys, HintGraph, HintCurve, HintTremolo, HintUrgent, HintCalibration, HintApply,
    MenuFile, MenuEdit, MenuPlayback, MenuHelp, SaveAs, Exit, Redo, CopyLine, PasteLine, SwitchAB, LanguageItem, Shortcuts, About, Properties, Parts, Curve, AboutText, Untitled, Delay, HintDelay, GetReady, Loop, HintLoop,
    Count
};

struct Language {
    const char* code;           // "pt-BR"
    const wchar_t* name;        // as its speakers write it
    const wchar_t* font;        // for text
    const wchar_t* text[static_cast<int>(Text::Count)];
};
extern const Language kLanguages[];
extern const int kLanguageCount;

int languageFor(const wchar_t* locale);   // the one for a Windows locale name such as "pt-BR"; English if none
}
