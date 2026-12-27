// What a vibration is, apart from any pad: stretches of strength over time, written as one line, such as
//   Effect().ms(150).both(60).fadeOut()
// rumble.cpp plays them, and the vibration lab (tools/vibration-lab/) shapes them by hand.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace vp::rumble {
enum class Curve { Linear, Accelerate, Decelerate };   // how a gradient goes from its start to its end

struct Part {
    int delay = 0;          // silence before it, ms
    int ms = 35;
    int left[2] = {0, 0};   // strength at its start and at its end, 0..100. Left is the heavy motor, right the light one
    int right[2] = {0, 0};
    Curve curve = Curve::Linear;
    int tremolo = 0;        // on and off this many times a second, 0 = steady
    int duty = 50;          // the share of each tremolo turn that is on, %
};

struct Effect {
    std::vector<Part> parts = {Part{}};
    int times = 1, gap = 0;   // how many times it plays, and the silence between
    int priority = 0;         // an effect going on is not cut off by one of a lower priority

    // Each returns a changed copy. They shape the last part; then() adds another.
    Effect ms(int length) const;
    Effect after(int delay) const;
    Effect sides(int leftStrength, int rightStrength) const;
    Effect left(int strength) const { return sides(strength, 0); }
    Effect right(int strength) const { return sides(0, strength); }
    Effect both(int strength) const { return sides(strength, strength); }
    Effect endingAt(int leftStrength, int rightStrength) const;   // a gradient: from what sides() said to this
    Effect fadeOut() const { return endingAt(0, 0); }
    Effect fadeIn() const;
    Effect swell() const;        // up in the first half, down in the second
    Effect sweepRight() const;   // passes from the left side to the right
    Effect sweepLeft() const;
    Effect along(Curve curve) const;
    Effect tremolo(int hz, int duty = 50) const;
    Effect repeat(int count, int pause) const;
    Effect then(const Effect& next) const;
    Effect urgent() const;       // priority 1: ordinary pulses do not cut it off
};

struct Level { uint8_t left = 0, right = 0; };   // what the motors do, 0..255
struct Calibration { int gain = 100, minimum = 0; };   // per kind of pad, both %: strength is scaled, and a motor never gets less than the minimum

int length(const Effect& e);                   // the whole of it, repeats and pauses included, ms
Level sample(const Effect& e, int t);          // what the motors do t ms after it starts; still from length(e) on
Level calibrate(Level level, Calibration c);   // silence stays silence
std::string code(const Effect& e);             // the line that builds this effect
}
