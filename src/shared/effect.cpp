#include "shared/effect.h"
#include <algorithm>

namespace vp::rumble {
namespace {
int percent(int v) { return (std::max)(0, (std::min)(100, v)); }

// One side of a part, `at` ms into it, as a motor byte.
uint8_t level(const Part& p, const int (&strength)[2], int at) {
    double share = static_cast<double>(at) / p.ms;
    if (p.curve == Curve::Accelerate) share *= share;
    if (p.curve == Curve::Decelerate) share = 1 - (1 - share) * (1 - share);
    double v = strength[0] + (strength[1] - strength[0]) * share;
    return static_cast<uint8_t>(v * 255 / 100 + 0.5);
}

int cycle(const Effect& e) {
    int total = 0;
    for (const Part& p : e.parts) total += p.delay + p.ms;
    return total;
}

// "left(16)", "right(9)", "both(40)" or "sides(6, 18)".
std::string strength(int left, int right) {
    if (!right) return ".left(" + std::to_string(left) + ")";
    if (!left) return ".right(" + std::to_string(right) + ")";
    if (left == right) return ".both(" + std::to_string(left) + ")";
    return ".sides(" + std::to_string(left) + ", " + std::to_string(right) + ")";
}
}  // namespace

Effect Effect::ms(int length) const { Effect e = *this; e.parts.back().ms = (std::max)(1, length); return e; }
Effect Effect::after(int delay) const { Effect e = *this; e.parts.back().delay = (std::max)(0, delay); return e; }
Effect Effect::sides(int l, int r) const {
    Effect e = *this;
    Part& p = e.parts.back();
    p.left[0] = p.left[1] = percent(l);
    p.right[0] = p.right[1] = percent(r);
    return e;
}
Effect Effect::endingAt(int l, int r) const { Effect e = *this; e.parts.back().left[1] = percent(l); e.parts.back().right[1] = percent(r); return e; }
Effect Effect::fadeIn() const { Effect e = *this; e.parts.back().left[0] = e.parts.back().right[0] = 0; return e; }
Effect Effect::swell() const {
    Effect e = *this;
    Part down = e.parts.back();
    Part& up = e.parts.back();
    up.ms = (std::max)(1, up.ms / 2);
    up.left[0] = up.right[0] = 0;
    down.delay = 0;
    down.ms = up.ms;
    down.left[0] = up.left[1];
    down.right[0] = up.right[1];
    down.left[1] = down.right[1] = 0;
    e.parts.push_back(down);
    return e;
}
Effect Effect::sweepRight() const {
    const Part& p = parts.back();
    int s = (std::max)(p.left[0], p.right[0]);
    return sides(s, 0).endingAt(0, s);
}
Effect Effect::sweepLeft() const {
    const Part& p = parts.back();
    int s = (std::max)(p.left[0], p.right[0]);
    return sides(0, s).endingAt(s, 0);
}
Effect Effect::along(Curve curve) const { Effect e = *this; e.parts.back().curve = curve; return e; }
Effect Effect::tremolo(int hz, int duty) const {
    Effect e = *this;
    e.parts.back().tremolo = (std::max)(0, (std::min)(100, hz));
    e.parts.back().duty = percent(duty);
    return e;
}
Effect Effect::repeat(int count, int pause) const { Effect e = *this; e.times = (std::max)(1, count); e.gap = (std::max)(0, pause); return e; }
Effect Effect::then(const Effect& next) const {
    Effect e = *this;
    e.parts.insert(e.parts.end(), next.parts.begin(), next.parts.end());
    e.priority = (std::max)(priority, next.priority);
    return e;
}
Effect Effect::urgent() const { Effect e = *this; e.priority = 1; return e; }

int length(const Effect& e) { return e.times * cycle(e) + (e.times - 1) * e.gap; }

Level sample(const Effect& e, int t) {
    if (t < 0 || t >= length(e)) return {};
    t %= cycle(e) + e.gap;   // the same every time round
    for (const Part& p : e.parts) {
        t -= p.delay;
        if (t < 0) return {};
        if (t < p.ms) {
            if (p.tremolo > 0) {
                int turn = (std::max)(1, 1000 / p.tremolo);
                if (t % turn >= turn * p.duty / 100) return {};
            }
            return {level(p, p.left, t), level(p, p.right, t)};
        }
        t -= p.ms;
    }
    return {};   // in the pause between two repeats
}

Level calibrate(Level in, Calibration c) {
    auto one = [&](uint8_t v) -> uint8_t {
        if (!v) return 0;
        int floor = percent(c.minimum) * 255 / 100;
        int out = (floor + v * (255 - floor) / 255) * (std::max)(0, c.gain) / 100;
        return static_cast<uint8_t>((std::min)(255, out));
    };
    return {one(in.left), one(in.right)};
}

std::string code(const Effect& e) {
    std::string out;
    for (size_t i = 0; i < e.parts.size(); i++) {
        const Part& p = e.parts[i];
        std::string part = "Effect()";
        if (p.delay) part += ".after(" + std::to_string(p.delay) + ")";
        part += ".ms(" + std::to_string(p.ms) + ")" + strength(p.left[0], p.right[0]);
        if (p.left[1] != p.left[0] || p.right[1] != p.right[0])
            part += !p.left[1] && !p.right[1] ? std::string(".fadeOut()") : ".endingAt(" + std::to_string(p.left[1]) + ", " + std::to_string(p.right[1]) + ")";
        if (p.curve != Curve::Linear) part += p.curve == Curve::Accelerate ? ".along(Curve::Accelerate)" : ".along(Curve::Decelerate)";
        if (p.tremolo) part += ".tremolo(" + std::to_string(p.tremolo) + ", " + std::to_string(p.duty) + ")";
        out += i ? ".then(" + part + ")" : part;
    }
    if (e.times > 1) out += ".repeat(" + std::to_string(e.times) + ", " + std::to_string(e.gap) + ")";
    if (e.priority) out += ".urgent()";
    return out;
}
}  // namespace vp::rumble
