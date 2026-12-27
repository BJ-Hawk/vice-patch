// An effect as a line of text, and the mod's table of them.
#include <cstring>
#include <random>
#include <sstream>
#include <vector>
#include "check.h"
#include "core/codec.h"
#include "shared/rumble.h"

using vp::rumble::Curve;
using vp::rumble::Effect;
using vp::rumble::Pulse;
using vp::voltz::parse;
using vp::voltz::readTable;
using vp::voltz::writeTable;
using vp::rumble::code;

static std::mt19937 dice(20261227);   // always the same throws
static int pick(int low, int high) { return std::uniform_int_distribution<int>(low, high)(dice); }

// The same line, and the same thing felt at every moment.
static bool same(const Effect& a, const Effect& b) {
    if (code(a) != code(b) || vp::rumble::length(a) != vp::rumble::length(b)) return false;
    for (int t = -1; t <= vp::rumble::length(a) + 1; t += 3) {
        const auto x = vp::rumble::sample(a, t), y = vp::rumble::sample(b, t);
        if (x.left != y.left || x.right != y.right) return false;
    }
    return true;
}

static void roundTrip(const Effect& e) {
    Effect back;
    CHECK(parse(code(e), back));
    CHECK(same(e, back));
}

static Effect any() {
    Effect e;
    for (int parts = pick(1, 6), i = 0; i < parts; i++) {
        Effect one = Effect().ms(pick(1, 200)).sides(pick(0, 100), pick(0, 100));
        if (pick(0, 1)) one = one.after(pick(0, 80));
        if (pick(0, 2) == 0) one = one.endingAt(pick(0, 100), pick(0, 100));
        if (pick(0, 3) == 0) one = one.along(static_cast<Curve>(pick(0, 2)));
        if (pick(0, 3) == 0) one = one.tremolo(pick(0, 30), pick(10, 90));
        if (pick(0, 5) == 0) one = one.swell();
        if (pick(0, 8) == 0) one = pick(0, 1) ? one.sweepLeft() : one.sweepRight();
        if (i) e = e.then(one);
        else e = one;
    }
    if (pick(0, 2) == 0) e = e.repeat(pick(1, 8), pick(0, 100));
    if (pick(0, 2) == 0) e = e.urgent();
    return e;
}

static void builders() {
    const struct { const char* line; Effect e; } each[] = {
        {"Effect()", Effect()},
        {"Effect().ms(120)", Effect().ms(120)},
        {"Effect().after(40)", Effect().after(40)},
        {"Effect().sides(6, 18)", Effect().sides(6, 18)},
        {"Effect().left(9)", Effect().left(9)},
        {"Effect().right(9)", Effect().right(9)},
        {"Effect().both(9)", Effect().both(9)},
        {"Effect().both(10).endingAt(20, 30)", Effect().both(10).endingAt(20, 30)},
        {"Effect().both(40).fadeOut()", Effect().both(40).fadeOut()},
        {"Effect().both(40).fadeIn()", Effect().both(40).fadeIn()},
        {"Effect().ms(100).both(40).swell()", Effect().ms(100).both(40).swell()},
        {"Effect().both(40).sweepRight()", Effect().both(40).sweepRight()},
        {"Effect().both(40).sweepLeft()", Effect().both(40).sweepLeft()},
        {"Effect().along(Curve::Linear)", Effect().along(Curve::Linear)},
        {"Effect().along(Curve::Accelerate)", Effect().along(Curve::Accelerate)},
        {"Effect().along(Curve::Decelerate)", Effect().along(Curve::Decelerate)},
        {"Effect().tremolo(12)", Effect().tremolo(12)},
        {"Effect().tremolo(12, 30)", Effect().tremolo(12, 30)},
        {"Effect().repeat(3, 40)", Effect().repeat(3, 40)},
        {"Effect().then(Effect().after(70).ms(35))", Effect().then(Effect().after(70).ms(35))},
        {"Effect().urgent()", Effect().urgent()},
    };
    for (const auto& one : each) {
        Effect read;
        CHECK(parse(one.line, read));
        CHECK(same(read, one.e));
        roundTrip(one.e);
    }
    for (int i = 0; i < 8; i++) roundTrip(vp::rumble::effect(static_cast<Pulse>(i)));
}

static void spelling() {
    Effect out;
    CHECK(parse("  Effect().ms(35).right(9), ", out) && out.parts[0].ms == 35);
    CHECK(parse("Effect().ms(36);", out) && out.parts[0].ms == 36);
    CHECK(parse("Effect()\r\n    .ms( 37 )\r\n    .sides( 1 , 2 )\r\n", out) && out.parts[0].ms == 37 && out.parts[0].right[0] == 2);

    const char* bad[] = {"", "   ", "Effect", "effect()", "Effect()x", "Effect() ms(1)", "Effect().", "Effect().ms(35", "Effect().ms()", "Effect().ms(-1)",
                         "Effect().ms(+1)", "Effect().ms(1.5)", "Effect().sides(1)", "Effect().explode(1)", "Effect().along(Curve::Bounce)",
                         "Effect().tremolo(1,)", "Effect().repeat(2)", "Effect().then(1)", "Effect().ms(35) rm", "Effect().ms(35),,",
                         "Effect().ms(35);x", "// Effect()"};
    out = Effect().ms(77);
    for (const char* line : bad) CHECK(!parse(line, out));
    CHECK(out.parts.size() == 1 && out.parts[0].ms == 77);   // a bad line leaves what was there
}

// The text may come from a file or the clipboard: every number and every size has its limit.
static void limits() {
    Effect out;
    CHECK(parse("Effect().ms(10000)", out) && out.parts[0].ms == 10000);
    CHECK(!parse("Effect().ms(10001)", out));
    CHECK(!parse("Effect().after(999999999999999999999999)", out));
    CHECK(parse("Effect().repeat(50, 0)", out) && out.times == 50);
    CHECK(!parse("Effect().repeat(51, 0)", out));
    CHECK(parse("Effect().ms(0)", out) && out.parts[0].ms == 1);
    CHECK(parse("Effect().both(10000)", out) && out.parts[0].left[0] == 100);

    std::string many = "Effect()";
    for (int i = 1; i < 32; i++) many += ".then(Effect())";
    CHECK(parse(many, out) && out.parts.size() == 32);
    CHECK(!parse(many + ".then(Effect())", out));
    std::string split = many + ".swell()";
    CHECK(!parse(split, out));

    auto nested = [](int depth) {
        std::string line = "Effect()";
        for (int i = 0; i < depth; i++) line = "Effect().then(" + line + ")";
        return line;
    };
    CHECK(parse(nested(4), out));
    CHECK(!parse(nested(5), out));
    CHECK(!parse(nested(5000), out));
}

static void random() {
    for (int i = 0; i < 2000; i++) roundTrip(any());

    // Damaged lines: none may break the reader, and what is still accepted must be a line it can write back.
    const char letters[] = "Effect().ms0123456789,; -\r\n\t";
    for (int i = 0; i < 20000; i++) {
        std::string line = code(any());
        for (int n = pick(1, 6); n > 0 && !line.empty(); n--) {
            const size_t at = static_cast<size_t>(pick(0, static_cast<int>(line.size()) - 1));
            const int what = pick(0, 3);
            if (what == 0) line.erase(at, 1);
            else if (what == 1) line.insert(at, 1, letters[pick(0, sizeof letters - 2)]);
            else if (what == 2) line[at] = static_cast<char>(pick(1, 255));
            else line.resize(at);
        }
        Effect out;
        if (parse(line, out)) roundTrip(out);
    }
}

static void engine() {
    for (int i = 0; i < 500; i++) {
        const Effect e = any();
        const int length = vp::rumble::length(e);
        CHECK(length > 0);
        CHECK(!vp::rumble::sample(e, -1).left && !vp::rumble::sample(e, -1).right);
        CHECK(!vp::rumble::sample(e, length).left && !vp::rumble::sample(e, length).right);
    }
    const auto still = vp::rumble::calibrate({0, 0}, {200, 40});
    CHECK(!still.left && !still.right);   // silence stays silence
    CHECK(vp::rumble::calibrate({255, 1}, {200, 40}).left == 255);
    CHECK(vp::rumble::calibrate({100, 100}, {0, 0}).left == 0);
}

static const char* const names[] = {"Move", "Confirm", "Back", "Notice", "Done", "Failed", "Left", "Right"};   // in the order of Pulse

// The lines that changed between two tables; -1 if a line was added or lost.
static int changedLines(const std::string& a, const std::string& b, const std::string& comment) {
    std::istringstream before(a), after(b);
    std::string x, y;
    int different = 0;
    while (std::getline(before, x)) {
        if (!std::getline(after, y)) return -1;
        if (x == y) continue;
        different++;
        if (x.find(comment) == std::string::npos || y.find(comment) == std::string::npos) return -1;
        if (x.substr(x.find("//")) != y.substr(y.find("//"))) return -1;   // the remark after the name stays
        if ((x.back() == '\r') != (y.back() == '\r')) return -1;
    }
    return std::getline(after, y) ? -1 : different;
}

static void table() {
    const std::string source = get(L"..\\..\\src\\shared\\rumble.cpp");
    CHECK(!source.empty());
    std::string unix;
    for (char c : source)
        if (c != '\r') unix += c;

    for (const std::string& text : {source, unix}) {
        for (int i = 0; i < 8; i++) {
            Effect read;
            CHECK(readTable(text, names[i], read));
            CHECK(same(read, vp::rumble::effect(static_cast<Pulse>(i))));   // the file is what the mod was built with

            for (const Effect& next : {Effect().ms(50).both(30), any(), Effect().ms(1).left(1)}) {
                std::string changed = text;
                CHECK(writeTable(changed, names[i], next));
                CHECK(readTable(changed, names[i], read) && same(read, next));
                CHECK(changedLines(text, changed, std::string("// ") + names[i]) == 1);
                CHECK(writeTable(changed, names[i], vp::rumble::effect(static_cast<Pulse>(i))));
                CHECK(readTable(changed, names[i], read) && same(read, vp::rumble::effect(static_cast<Pulse>(i))));
            }
        }
    }

    Effect read = Effect().ms(77);
    std::string none = source;
    CHECK(!writeTable(none, "Nothing", Effect()) && !readTable(source, "Nothing", read));
    CHECK(!readTable(source, "Mov", read));   // a part of a name is not the name
    CHECK(!readTable("", "Move", read) && read.parts[0].ms == 77);
    std::string twice = "    Effect().ms(1).left(1),   // Move\r\n    Effect().ms(2).left(2),   // Move\r\n";
    const std::string kept = twice;
    CHECK(!writeTable(twice, "Move", Effect()) && twice == kept);
    CHECK(!readTable("    play(Effect()),   // Move\n", "Move", read));   // only a line of the table
    CHECK(!readTable("    Effect().ms(1)   // Move\n", "Move", read));    // without its comma
    CHECK(!readTable("    Effect().boom(),   // Move\n", "Move", read));
    CHECK(readTable("Effect().ms(5),   // Move", "Move", read) && read.parts[0].ms == 5);   // the last line, unended
}

int main() {
    builders();
    spelling();
    limits();
    random();
    engine();
    table();
    return done("codec_test");
}
