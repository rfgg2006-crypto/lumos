# Lumos: a wand for my room

Inspired by the interactive wands at theme parks. Flick the wand up and its tip lights up while the room light comes on; flick it down for Nox; twist your wrist and the music starts. The wand talks to [Home JARVIS](https://github.com/rfgg2006-crypto/home-jarvis) over Wi-Fi.

**Status: On the bench.** The code is written and tested with simulated sensor data. The hardware build is next.

| Gesture | Wand | Home JARVIS scene |
|---|---|---|
| Flick the tip up | tip LED on | `lumos`: room light on |
| Flick the tip down | tip LED off | `nox`: room light off |
| Twist the wrist | | `music`: play the playlist |

## Parts

| Part | Why |
|---|---|
| Arduino Nano 33 IoT | motion sensor (LSM6DS3) and Wi-Fi on one small board, and Arduino Cloud Editor supports it on a Chromebook |
| One bright LED and a 220 Ω resistor | the light at the tip |
| A small USB power bank and a short micro-USB cable | powers the wand without loose batteries |
| A tube about 2.5 cm wide (cardboard, PVC or a 3D print) | the wand body |
| Breadboard and jumper wires | to prototype before closing the wand |

Safety: the wand never touches mains power. The room light is switched by Home JARVIS through a smart plug or smart bulb, never by wiring this board to 220 V.

## Build steps

1. Prototype on the breadboard first: LED's long leg to pin D2 through the resistor, short leg to GND.
2. In Arduino Cloud Editor, create a sketch, add the files in `lumos/` and install the **Arduino_LSM6DS3** and **WiFiNINA** libraries.
3. Fill in `arduino_secrets.h` (Cloud Editor shows it as the Secret tab): your Wi-Fi name and password, and the address of the computer that runs Home JARVIS. Never commit the real values.
4. Upload. Two quick blinks of the board's LED mean it's ready.
5. Hold the board along the wand, USB end towards your hand, chip facing up. Open the serial monitor and practise: it prints LUMOS, NOX or MUSIC for each gesture.
6. Too sensitive or not enough? Change `triggerDps` and `minPeakDps` in `gesture.h`.
7. Close it in the tube with the LED at the tip and the USB cable at the handle.

## How it works

`gesture.cpp` is plain C++ with no Arduino code. It reads the gyroscope 100 times a second, starts a stroke when the wand turns faster than 250°/s, and ends it when the wand is still for 80 ms. The axis that moved most decides the gesture, and the direction comes from the **first** time it crossed the threshold. That's why flicking up and bringing the wand back down still counts as Lumos. Strokes shorter than 30 ms (bumps) or longer than 700 ms (ordinary moving around) are ignored, and a 600 ms cooldown stops one flick from counting twice.

## Tests

```bash
make test
```

- 18 checks on the recogniser with synthetic gyroscope signals and random noise: each gesture in both directions, a flick followed by a fast return, waves, gentle and slow movements, bumps, 10 seconds of shaky hands, the cooldown, and 400 random gestures in a row that must all be recognised.
- 17 checks that compile the real `lumos.ino` against stand-ins for the board, the motion sensor and Wi-Fi, play gestures into it, and check the tip LED, the exact HTTP request sent to Home JARVIS, and what happens when JARVIS doesn't answer.
- Built with warnings as errors and run under AddressSanitizer and UndefinedBehaviorSanitizer.

What only the real build can test: the thresholds with a real wand in a real hand, and the Wi-Fi.
