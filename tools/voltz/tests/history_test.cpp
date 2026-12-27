// Undo and redo.
#include "check.h"
#include "core/history.h"
#include "shared/rumble.h"

using vp::rumble::Effect;
using vp::voltz::Doc;
using vp::voltz::History;
using vp::voltz::sameContent;

static Doc start() {
    Doc doc;
    doc.slot[0].effect = doc.slot[1].effect = Effect().ms(35).both(20);
    return doc;
}
static int msOf(const Doc& d) { return d.slot[0].effect.parts[0].ms; }

static void content() {
    const Doc a = start();
    Doc b = a;
    b.ab = 1;
    b.part = 3;
    CHECK(sameContent(a, b));   // what is chosen is not a change
    b = a;
    b.slot[1].effect = Effect().ms(36).both(20);
    CHECK(!sameContent(a, b));
    b = a;
    b.slot[0].file = L"x.vibe";
    CHECK(!sameContent(a, b));
    b = a;
    b.slot[0].origin = -1;
    CHECK(!sameContent(a, b));
}

static void backAndForth() {
    History h;
    Doc doc = start();
    CHECK(!h.canUndo(doc) && !h.canRedo(doc) && !h.undo(doc) && !h.redo(doc));
    h.record(doc);
    CHECK(!h.canUndo(doc));   // a press that changed nothing is not one to undo
    doc.slot[0].effect = Effect().ms(80).both(40);
    CHECK(h.canUndo(doc));
    CHECK(h.undo(doc) && msOf(doc) == 35 && h.canRedo(doc) && !h.canUndo(doc));
    doc.ab = 1;
    CHECK(h.redo(doc) && msOf(doc) == 80);
    CHECK(h.undo(doc) && msOf(doc) == 35);
    h.record(doc);
    doc.slot[0].effect = Effect().ms(50).both(10);
    CHECK(!h.canRedo(doc) && !h.redo(doc));   // a new change drops what was undone
    CHECK(h.undo(doc) && msOf(doc) == 35);
}

static void steps() {
    History h;
    Doc doc = start();
    for (int i = 1; i <= 5; i++) {
        h.record(doc);
        doc.slot[0].effect = Effect().ms(100 + i);
        h.record(doc);   // a second press on the same thing adds no step
    }
    for (int i = 4; i >= 0; i--) CHECK(h.undo(doc) && msOf(doc) == (i ? 100 + i : 35));
    CHECK(!h.undo(doc));
    for (int i = 1; i <= 5; i++) CHECK(h.redo(doc) && msOf(doc) == 100 + i);
    CHECK(!h.redo(doc));

    // The file and the origin come back with the effect.
    h.record(doc);
    doc.slot[1] = {Effect().ms(9), -1, L"saved.vibe"};
    CHECK(h.undo(doc) && doc.slot[1].file.empty() && doc.slot[1].origin == 1);
    CHECK(h.redo(doc) && doc.slot[1].file == L"saved.vibe" && doc.slot[1].origin == -1);
}

static void bounded() {
    History h;
    Doc doc = start();
    for (int i = 1; i <= 260; i++) {
        h.record(doc);
        doc.slot[0].effect = Effect().ms(100 + i);
    }
    int back = 0;
    while (h.undo(doc)) back++;
    CHECK(back == 200);
    CHECK(msOf(doc) == 160);   // the oldest ones were let go
    int forth = 0;
    while (h.redo(doc)) forth++;
    CHECK(forth == 200 && msOf(doc) == 360);
}

int main() {
    content();
    backAndForth();
    steps();
    bounded();
    return done("history_test");
}
