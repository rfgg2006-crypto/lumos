// Runs the real lumos.ino on a computer, with stand-ins for the board, the
// motion sensor and Wi-Fi, and checks what it does to the lamp and the network.
#include <cstdlib>
#include <iostream>

#include "Arduino.h"
#include "Arduino_LSM6DS3.h"
#include "WiFiNINA.h"
#include "../lumos/lumos.ino"
#include "signals.h"

static int failures = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (!(cond)) { ++failures; \
    std::cerr << __FILE__ << ":" << __LINE__ << ": failed: " #cond "\n"; } } while (0)

// Play a signal into the sketch, calling loop() every millisecond like the board does.
static void play(const Signal& s) {
    size_t i = 0;
    unsigned long start = sim::now, end = start + (s.samples.back().ms - s.samples.front().ms) + 20;
    IMU.source = [&](unsigned long t, float& x, float& y, float& z) {
        unsigned long rel = t - start + s.samples.front().ms;
        while (i + 1 < s.samples.size() && s.samples[i + 1].ms <= rel) ++i;
        x = s.samples[i].roll; y = s.samples[i].pitch; z = s.samples[i].yaw;
    };
    while (sim::now < end) { loop(); ++sim::now; }
}

static bool sent(size_t i, const char* scene) {
    return sim::requests.size() > i &&
           sim::requests[i] == std::string("GET /trigger/") + scene + " HTTP/1.1\r\nHost: jarvis\r\nConnection: close\r\n\r\n";
}

int main() {
    setup();
    CHECK(sim::modes[TIP_PIN] == OUTPUT);
    CHECK(sim::pins[TIP_PIN] == LOW);
    CHECK(sim::builtinBlinks == 2);   // ready signal

    int before = sim::builtinBlinks;
    play(Signal(1).still(300).pulse(1, 450, 150).still(800));
    CHECK(sim::pins[TIP_PIN] == HIGH);               // the tip lights up
    CHECK(sent(0, "lumos"));                          // and JARVIS hears about it
    CHECK(sim::lastPort == 8765);
    CHECK(sim::builtinBlinks == before + 1);          // one blink: JARVIS answered
    CHECK(sim::serialOut.find("LUMOS") != std::string::npos);

    play(Signal(2).still(300).pulse(1, -450, 150).still(800));
    CHECK(sim::pins[TIP_PIN] == LOW);
    CHECK(sent(1, "nox"));

    play(Signal(3).still(300).pulse(0, 450, 180).still(800));
    CHECK(sent(2, "music"));
    CHECK(sim::pins[TIP_PIN] == LOW);                 // music doesn't touch the tip light

    sim::jarvisUp = false;
    before = sim::builtinBlinks;
    play(Signal(4).still(300).pulse(1, 450, 150).still(800));
    CHECK(sim::pins[TIP_PIN] == HIGH);                // the wand still works on its own
    CHECK(sim::builtinBlinks == before + 3);          // three blinks: no answer
    CHECK(sim::requests.size() == 3);

    sim::jarvisUp = true;
    size_t n = sim::requests.size();
    play(Signal(5, 50).still(5000));                  // shaky hands: nothing happens
    CHECK(sim::pins[TIP_PIN] == HIGH);
    CHECK(sim::requests.size() == n);

    std::cout << (failures ? "FAILED " : "OK ") << (checks - failures) << "/" << checks << " sketch checks passed\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
