// Stand-in for the Arduino_LSM6DS3 library: the test decides what the gyroscope reads.
#pragma once
#include "Arduino.h"
#include <functional>

struct FakeIMU {
    bool present = true;
    std::function<void(unsigned long, float&, float&, float&)> source = [](unsigned long, float& x, float& y, float& z) { x = y = z = 0; };
    int begin() { return present ? 1 : 0; }
    int gyroscopeAvailable() { return 1; }
    int readGyroscope(float& x, float& y, float& z) { source(sim::now, x, y, z); return 1; }
};
inline FakeIMU IMU;
