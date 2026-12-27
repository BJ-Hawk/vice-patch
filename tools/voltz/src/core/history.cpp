#include "core/history.h"

namespace vp::voltz {
bool sameContent(const Doc& a, const Doc& b) {
    for (int i = 0; i < 2; i++)
        if (rumble::code(a.slot[i].effect) != rumble::code(b.slot[i].effect) || a.slot[i].file != b.slot[i].file || a.slot[i].origin != b.slot[i].origin)
            return false;
    return true;
}

void History::record(const Doc& now) {
    if (!past_.empty() && sameContent(past_.back(), now)) past_.back() = now;   // a press that changed nothing
    else past_.push_back(now);
    if (past_.size() > 200) past_.erase(past_.begin());
}

bool History::undo(Doc& doc) {
    while (!past_.empty()) {
        Doc before = past_.back();
        past_.pop_back();
        if (sameContent(before, doc)) continue;
        if (!canRedo(doc)) undone_.clear();
        undone_.push_back({doc, before});
        doc = before;
        return true;
    }
    return false;
}

bool History::redo(Doc& doc) {
    if (!canRedo(doc)) { undone_.clear(); return false; }
    Doc back = undone_.back().back;
    undone_.pop_back();
    past_.push_back(doc);
    doc = back;
    return true;
}
}  // namespace vp::voltz
