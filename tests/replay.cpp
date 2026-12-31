// replay: reads "ms roll pitch yaw" lines from standard input and prints each
// gesture as "ms NAME". Used to check that the portfolio's JavaScript port
// recognises exactly the same gestures as this C++ code.
#include <iostream>
#include "../lumos/gesture.h"

int main() {
    GestureDetector d;
    unsigned long ms;
    float roll, pitch, yaw;
    while (std::cin >> ms >> roll >> pitch >> yaw) {
        Gesture g = d.update(ms, roll, pitch, yaw);
        if (g != Gesture::None) std::cout << ms << " " << gestureName(g) << "\n";
    }
    return 0;
}
