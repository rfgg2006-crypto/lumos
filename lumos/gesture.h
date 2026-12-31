// gesture.h - recognises wand gestures from gyroscope readings.
//
// Plain C++ with no Arduino code, so the same file runs on the board and in
// the tests on a computer.
//
// Hold the board along the wand, USB end towards your hand, chip facing up:
//   flick the tip up    -> LUMOS (light on)
//   flick the tip down  -> NOX   (light off)
//   twist the wrist     -> MUSIC (ask Home JARVIS to play music)
#ifndef GESTURE_H
#define GESTURE_H

enum class Gesture { None, Lumos, Nox, Music };

const char* gestureName(Gesture g);

struct GestureConfig {
    float triggerDps = 250.0f;   // a stroke starts when a rate passes this (degrees per second)
    float releaseDps = 60.0f;    // ...and ends when every rate stays under this
    float minPeakDps = 320.0f;   // the stroke's strongest rate must reach this
    unsigned quietMs = 80;       // how long the wand must be still to end a stroke
    unsigned minStrokeMs = 30;   // shorter strokes are bumps, not gestures
    unsigned maxStrokeMs = 700;  // longer strokes are ordinary movement, not gestures
    unsigned cooldownMs = 600;   // ignore everything for this long after a gesture
};

class GestureDetector {
public:
    explicit GestureDetector(GestureConfig cfg = GestureConfig()) : cfg_(cfg) {}

    // Feed one reading: roll rate (twist), pitch rate (up/down), yaw rate
    // (left/right), in degrees per second, taken at time `ms`. Returns the
    // gesture when one finishes, otherwise Gesture::None.
    Gesture update(unsigned long ms, float rollDps, float pitchDps, float yawDps);

    void reset();
    bool inStroke() const { return inStroke_; }

private:
    enum Axis { Roll = 0, Pitch = 1, Yaw = 2 };
    GestureConfig cfg_;
    bool inStroke_ = false;
    unsigned long strokeStart_ = 0, lastActive_ = 0, cooldownUntil_ = 0;
    float peak_[3] = {0, 0, 0};       // largest absolute rate per axis in this stroke
    int firstSign_[3] = {0, 0, 0};    // direction of the first crossing per axis
    Gesture decide() const;
};

#endif
