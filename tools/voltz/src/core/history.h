// What is being edited, and the way back and forth through its changes.
#pragma once
#include <string>
#include <vector>
#include "shared/effect.h"

namespace vp::voltz {
struct Slot { rumble::Effect effect; int origin = 1; std::wstring file; };   // origin: which mod effect it came from, -1 for none
struct Doc { Slot slot[2]; int ab = 0, part = 0; };                          // A and B, and what is chosen
bool sameContent(const Doc& a, const Doc& b);                                // the choice apart

class History {
public:
    void record(const Doc& now);   // call before a change
    bool undo(Doc& doc);
    bool redo(Doc& doc);
    bool canUndo(const Doc& doc) const { return !past_.empty() && (past_.size() > 1 || !sameContent(past_.back(), doc)); }
    // A redo holds only while the document is as the undo left it: a new change makes it stale.
    bool canRedo(const Doc& doc) const { return !undone_.empty() && sameContent(undone_.back().from, doc); }
private:
    struct Undone { Doc back, from; };
    std::vector<Doc> past_;
    std::vector<Undone> undone_;
};
}
