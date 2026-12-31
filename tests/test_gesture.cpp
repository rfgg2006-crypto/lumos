// Gesture recogniser tests with synthetic gyroscope signals.
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <random>
#include <vector>

#include "../lumos/gesture.h"
#include "signals.h"

static int failures = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (!(cond)) { ++failures; \
    std::cerr << __FILE__ << ":" << __LINE__ << ": failed: " #cond "\n"; } } while (0)

static std::vector<Gesture> run(const Signal& s, GestureConfig cfg = GestureConfig()) {
    GestureDetector d(cfg);
    std::vector<Gesture> out;
    for (const Sample& x : s.samples) {
        Gesture g = d.update(x.ms, x.roll, x.pitch, x.yaw);
        if (g != Gesture::None) out.push_back(g);
    }
    return out;
}
static std::vector<Gesture> one(Gesture g) { return {g}; }
static const std::vector<Gesture> nothing;

static void basicGestures() {
    CHECK(run(Signal(1).still(200).pulse(1, 450, 150).still(300)) == one(Gesture::Lumos));
    CHECK(run(Signal(2).still(200).pulse(1, -450, 150).still(300)) == one(Gesture::Nox));
    CHECK(run(Signal(3).still(200).pulse(0, 450, 180).still(300)) == one(Gesture::Music));
    CHECK(run(Signal(4).still(200).pulse(0, -450, 180).still(300)) == one(Gesture::Music));
}

static void flickWithReturnKeepsItsDirection() {
    // flick up, then bring the wand back down at once: still LUMOS
    CHECK(run(Signal(5).still(100).pulse(1, 500, 120).pulse(1, -200, 200).still(300)) == one(Gesture::Lumos));
    // even when the way back is fast enough to cross the trigger
    CHECK(run(Signal(6).still(100).pulse(1, 500, 120).pulse(1, -320, 150).still(300)) == one(Gesture::Lumos));
    CHECK(run(Signal(7).still(100).pulse(1, -500, 120).pulse(1, 320, 150).still(300)) == one(Gesture::Nox));
}

static void thingsThatAreNotGestures() {
    CHECK(run(Signal(8).still(100).pulse(2, 500, 150).still(300)) == nothing);    // side-to-side wave
    CHECK(run(Signal(9).still(100).pulse(1, 290, 150).still(300)) == nothing);    // too gentle
    CHECK(run(Signal(10).still(100).pulse(1, 450, 1000).still(300)) == nothing);  // too slow
    CHECK(run(Signal(11).still(100).pulse(1, 600, 20).still(300)) == nothing);    // a bump
    CHECK(run(Signal(12, 50).still(10000)) == nothing);                           // ten seconds of shaky hands
}

static void cooldown() {
    // a second flick 300 ms later is ignored; one 1.2 s later counts
    CHECK(run(Signal(13).still(100).pulse(1, 450, 150).still(150).pulse(1, -450, 150).still(300)) == one(Gesture::Lumos));
    auto both = run(Signal(14).still(100).pulse(1, 450, 150).still(1200).pulse(1, -450, 150).still(300));
    CHECK((both == std::vector<Gesture>{Gesture::Lumos, Gesture::Nox}));
}

static void randomGesturesAreAllRecognised() {
    std::mt19937 rng(20261230);
    std::uniform_real_distribution<float> peak(380, 700);
    std::uniform_int_distribution<int> length(80, 300), kind(0, 2), pause(800, 2000);
    Signal s(15, 30);
    std::vector<Gesture> expected;
    s.still(500);
    for (int i = 0; i < 400; ++i) {
        int k = kind(rng);
        float p = peak(rng);
        if (k == 0) { s.pulse(1, p, length(rng)); expected.push_back(Gesture::Lumos); }
        if (k == 1) { s.pulse(1, -p, length(rng)); expected.push_back(Gesture::Nox); }
        if (k == 2) { s.pulse(0, (rng() % 2 ? p : -p), length(rng)); expected.push_back(Gesture::Music); }
        s.still(pause(rng));
    }
    CHECK(run(s) == expected);
}

static void namesAndConfig() {
    CHECK(std::strcmp(gestureName(Gesture::Lumos), "LUMOS") == 0);
    CHECK(std::strcmp(gestureName(Gesture::None), "NONE") == 0);
    GestureConfig sensitive;
    sensitive.minPeakDps = 270;
    CHECK(run(Signal(9).still(100).pulse(1, 290, 150).still(300), sensitive) == one(Gesture::Lumos));
}

int main() {
    basicGestures();
    flickWithReturnKeepsItsDirection();
    thingsThatAreNotGestures();
    cooldown();
    randomGesturesAreAllRecognised();
    namesAndConfig();
    std::cout << (failures ? "FAILED " : "OK ") << (checks - failures) << "/" << checks << " gesture checks passed\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
