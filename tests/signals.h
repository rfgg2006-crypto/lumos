// Synthetic gyroscope signals for the tests: gestures are half-sine pulses
// sampled every 10 ms, with seeded random noise on every axis.
#pragma once
#include <cmath>
#include <random>
#include <vector>

struct Sample { unsigned long ms; float roll, pitch, yaw; };

class Signal {
public:
    explicit Signal(unsigned seed = 1, float noiseDps = 20.0f) : rng_(seed), noise_(-noiseDps, noiseDps) {}

    // Quiet time: only noise.
    Signal& still(unsigned ms) { return pulse(0, 0, ms); }

    // One stroke on an axis (0 roll, 1 pitch, 2 yaw) with a signed peak.
    Signal& pulse(int axis, float peakDps, unsigned ms) {
        for (unsigned t = 0; t < ms; t += step) {
            float v = peakDps * std::sin(M_PI * (t + step / 2.0) / ms);
            float r[3] = {noise_(rng_), noise_(rng_), noise_(rng_)};
            r[axis] += v;
            samples.push_back({clock_, r[0], r[1], r[2]});
            clock_ += step;
        }
        return *this;
    }

    std::vector<Sample> samples;
    static constexpr unsigned step = 10;

private:
    std::mt19937 rng_;
    std::uniform_real_distribution<float> noise_;
    unsigned long clock_ = 1000;
};
