// A tiny stand-in for the Arduino core, so the sketch compiles and runs on a computer.
#pragma once
#include <cstdio>
#include <string>
#include <map>

const int HIGH = 1, LOW = 0, OUTPUT = 1, INPUT = 0, LED_BUILTIN = 13;

namespace sim {
inline unsigned long now = 0;
inline std::map<int, int> pins;     // pin -> last value written
inline std::map<int, int> modes;
inline int builtinBlinks = 0;       // rising edges on LED_BUILTIN
inline std::string serialOut;
}

inline unsigned long millis() { return sim::now; }
inline void delay(unsigned long ms) { sim::now += ms; }
inline void pinMode(int pin, int mode) { sim::modes[pin] = mode; }
inline void digitalWrite(int pin, int v) {
    if (pin == LED_BUILTIN && v == HIGH && sim::pins[pin] != HIGH) ++sim::builtinBlinks;
    sim::pins[pin] = v;
}

class String {
public:
    String(const std::string& s = "") : s_(s) {}
    int indexOf(const char* needle) const { auto p = s_.find(needle); return p == std::string::npos ? -1 : (int)p; }
private:
    std::string s_;
};

struct SerialPort {
    void begin(long) {}
    void println(const char* s) { sim::serialOut += s; sim::serialOut += "\n"; }
    void print(const char* s) { sim::serialOut += s; }
};
inline SerialPort Serial;
