#include "gesture.h"

static float absf(float v) { return v < 0 ? -v : v; }

const char* gestureName(Gesture g) {
    switch (g) {
        case Gesture::Lumos: return "LUMOS";
        case Gesture::Nox: return "NOX";
        case Gesture::Music: return "MUSIC";
        default: return "NONE";
    }
}

void GestureDetector::reset() {
    inStroke_ = false;
    for (int i = 0; i < 3; ++i) { peak_[i] = 0; firstSign_[i] = 0; }
}

// The axis that moved most decides the gesture. Its direction comes from the
// FIRST time it crossed the trigger: a flick up is often followed by a softer
// movement back down, and that return must not turn LUMOS into NOX.
Gesture GestureDetector::decide() const {
    int best = Roll;
    for (int a = Pitch; a <= Yaw; ++a)
        if (peak_[a] > peak_[best]) best = a;
    if (peak_[best] < cfg_.minPeakDps) return Gesture::None;
    if (best == Roll) return Gesture::Music;            // a twist either way
    if (best == Pitch) return firstSign_[Pitch] > 0 ? Gesture::Lumos : Gesture::Nox;
    return Gesture::None;                               // side-to-side waves do nothing
}

Gesture GestureDetector::update(unsigned long ms, float roll, float pitch, float yaw) {
    if (ms < cooldownUntil_) return Gesture::None;
    const float rates[3] = {roll, pitch, yaw};

    bool active = false, triggered = false;
    for (float r : rates) {
        if (absf(r) >= cfg_.releaseDps) active = true;
        if (absf(r) >= cfg_.triggerDps) triggered = true;
    }

    if (!inStroke_) {
        if (!triggered) return Gesture::None;
        reset();
        inStroke_ = true;
        strokeStart_ = ms;
    }

    if (active) lastActive_ = ms;
    for (int a = 0; a < 3; ++a) {
        float m = absf(rates[a]);
        if (m > peak_[a]) peak_[a] = m;
        if (firstSign_[a] == 0 && m >= cfg_.triggerDps) firstSign_[a] = rates[a] > 0 ? 1 : -1;
    }

    if (ms - strokeStart_ > cfg_.maxStrokeMs) {   // too slow to be a gesture
        reset();
        return Gesture::None;
    }
    if (!active && ms - lastActive_ >= cfg_.quietMs) {
        unsigned long length = lastActive_ - strokeStart_;
        Gesture g = length >= cfg_.minStrokeMs ? decide() : Gesture::None;
        reset();
        if (g != Gesture::None) cooldownUntil_ = ms + cfg_.cooldownMs;
        return g;
    }
    return Gesture::None;
}
