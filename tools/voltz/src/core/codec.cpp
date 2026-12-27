#include "core/codec.h"
#include <cctype>
#include <cstring>

namespace vp::voltz {
namespace {
using rumble::Curve;
using rumble::Effect;
constexpr int kMost = 10000, kParts = 32, kDepth = 4;   // the text may come from anywhere: nothing in it is taken without a limit

struct Reader {
    const char* at;
    void space() { while (std::isspace(static_cast<unsigned char>(*at))) at++; }
    bool eat(const char* word) {
        space();
        size_t n = std::strlen(word);
        if (std::strncmp(at, word, n) != 0) return false;
        at += n;
        return true;
    }
    bool number(int& v) {
        space();
        if (!std::isdigit(static_cast<unsigned char>(*at))) return false;
        v = 0;
        while (std::isdigit(static_cast<unsigned char>(*at))) {
            v = v * 10 + (*at++ - '0');
            if (v > kMost) return false;
        }
        return true;
    }
    bool two(int& a, int& b) { return number(a) && eat(",") && number(b); }

    bool effect(Effect& e, int depth) {
        if (depth > kDepth || !eat("Effect()")) return false;
        e = Effect();
        while (eat(".")) {
            int a = 0, b = 0;
            if (eat("ms(")) { if (!number(a)) return false; e = e.ms(a); }
            else if (eat("after(")) { if (!number(a)) return false; e = e.after(a); }
            else if (eat("sides(")) { if (!two(a, b)) return false; e = e.sides(a, b); }
            else if (eat("left(")) { if (!number(a)) return false; e = e.left(a); }
            else if (eat("right(")) { if (!number(a)) return false; e = e.right(a); }
            else if (eat("both(")) { if (!number(a)) return false; e = e.both(a); }
            else if (eat("endingAt(")) { if (!two(a, b)) return false; e = e.endingAt(a, b); }
            else if (eat("fadeOut(")) e = e.fadeOut();
            else if (eat("fadeIn(")) e = e.fadeIn();
            else if (eat("swell(")) e = e.swell();
            else if (eat("sweepRight(")) e = e.sweepRight();
            else if (eat("sweepLeft(")) e = e.sweepLeft();
            else if (eat("along(")) {
                if (eat("Curve::Linear")) e = e.along(Curve::Linear);
                else if (eat("Curve::Accelerate")) e = e.along(Curve::Accelerate);
                else if (eat("Curve::Decelerate")) e = e.along(Curve::Decelerate);
                else return false;
            } else if (eat("tremolo(")) {
                if (!number(a)) return false;
                b = 50;
                if (eat(",") && !number(b)) return false;
                e = e.tremolo(a, b);
            } else if (eat("repeat(")) {
                if (!two(a, b) || a > 50) return false;
                e = e.repeat(a, b);
            } else if (eat("then(")) {
                Effect next;
                if (!effect(next, depth + 1)) return false;
                e = e.then(next);
            } else if (eat("urgent(")) e = e.urgent();
            else return false;
            if (!eat(")") || e.parts.size() > kParts) return false;
        }
        return true;
    }
};

// The one line of the table whose comment is `name`: where its expression starts, where it ends (at the comma), and where the
// comment is. False if there is none or more than one.
struct Entry { size_t start, comma, comment; };
bool find(const std::string& source, const std::string& name, Entry& out) {
    int found = 0;
    for (size_t line = 0; line < source.size();) {
        size_t end = source.find('\n', line);
        if (end == std::string::npos) end = source.size();
        std::string text = source.substr(line, end - line);
        size_t start = text.find_first_not_of(" \t"), comment = text.find("// " + name);
        if (start != std::string::npos && comment != std::string::npos && text.compare(start, 8, "Effect()") == 0) {
            size_t after = comment + 3 + name.size();
            size_t comma = text.rfind(',', comment);
            if ((after >= text.size() || text[after] == ':' || text[after] == '\r') && comma != std::string::npos && comma > start) {
                out = {line + start, line + comma, line + comment};
                found++;
            }
        }
        line = end + 1;
    }
    return found == 1;
}
}  // namespace

bool parse(const std::string& line, Effect& out) {
    Reader r{line.c_str()};
    Effect e;
    if (!r.effect(e, 0)) return false;
    r.eat(",") || r.eat(";");
    r.space();
    if (*r.at) return false;
    out = e;
    return true;
}

bool readTable(const std::string& source, const std::string& name, Effect& out) {
    Entry at;
    return find(source, name, at) && parse(source.substr(at.start, at.comma - at.start), out);
}

bool writeTable(std::string& source, const std::string& name, const Effect& e) {
    Entry at;
    if (!find(source, name, at)) return false;
    std::string expression = rumble::code(e) + ",";
    size_t column = at.comment - at.start;   // the comment stays where it was, if the new line leaves room
    expression.append(expression.size() + 1 < column ? column - expression.size() : 4, ' ');
    source.replace(at.start, at.comment - at.start, expression);
    return true;
}
}  // namespace vp::voltz
