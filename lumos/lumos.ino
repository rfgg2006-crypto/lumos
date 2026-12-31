// Lumos: a wand whose tip lights up, and that tells Home JARVIS to switch
// the room light or start the music.
//
// Board: Arduino Nano 33 IoT (built-in LSM6DS3 motion sensor and Wi-Fi).
// Program it from a Chromebook with Arduino Cloud Editor.
// Libraries: Arduino_LSM6DS3 and WiFiNINA (both from the library manager).
//
// The tip light is one LED with a 220 ohm resistor on pin TIP_PIN. The room
// light is switched by Home JARVIS, never by wiring this board to 220 V.
#include <Arduino_LSM6DS3.h>
#include <WiFiNINA.h>

#include "gesture.h"
#include "arduino_secrets.h"   // your Wi-Fi name and password, kept out of the code

const int TIP_PIN = 2;
const unsigned long SAMPLE_MS = 10;         // read the sensor 100 times a second
const char JARVIS_HOST[] = SECRET_JARVIS_HOST;  // the computer running Home JARVIS, e.g. "192.168.0.20"
const int JARVIS_PORT = 8765;

GestureDetector detector;
bool tipOn = false;
unsigned long lastSample = 0;

void blink(int times) {
    for (int i = 0; i < times; ++i) {
        digitalWrite(LED_BUILTIN, HIGH);
        delay(80);
        digitalWrite(LED_BUILTIN, LOW);
        delay(80);
    }
}

void setTip(bool on) {
    tipOn = on;
    digitalWrite(TIP_PIN, on ? HIGH : LOW);
}

// Sends GET /trigger/<scene> to Home JARVIS. Returns true if it answered 200.
bool askJarvis(const char* scene) {
    if (WiFi.status() != WL_CONNECTED) WiFi.begin(SECRET_SSID, SECRET_PASS);
    if (WiFi.status() != WL_CONNECTED) return false;
    WiFiClient client;
    if (!client.connect(JARVIS_HOST, JARVIS_PORT)) return false;
    client.print("GET /trigger/");
    client.print(scene);
    client.print(" HTTP/1.1\r\nHost: jarvis\r\nConnection: close\r\n\r\n");
    unsigned long start = millis();
    while (!client.available() && millis() - start < 1500) delay(5);
    bool ok = client.available() && client.readStringUntil('\n').indexOf("200") > 0;
    client.stop();
    return ok;
}

void setup() {
    Serial.begin(115200);
    pinMode(TIP_PIN, OUTPUT);
    pinMode(LED_BUILTIN, OUTPUT);
    setTip(false);
    if (!IMU.begin()) {
        Serial.println("Motion sensor not found");
        while (true) blink(1);   // fast blinking forever means the sensor failed
    }
    WiFi.begin(SECRET_SSID, SECRET_PASS);
    blink(2);   // two blinks: ready
}

void loop() {
    unsigned long now = millis();
    if (now - lastSample < SAMPLE_MS || !IMU.gyroscopeAvailable()) return;
    lastSample = now;

    float x, y, z;   // degrees per second around each axis of the board
    IMU.readGyroscope(x, y, z);
    // With the board along the wand: x is the twist, y is up/down, z is left/right.
    Gesture g = detector.update(now, x, y, z);
    if (g == Gesture::None) return;

    Serial.println(gestureName(g));
    if (g == Gesture::Lumos) setTip(true);
    if (g == Gesture::Nox) setTip(false);
    const char* scene = g == Gesture::Lumos ? "lumos" : g == Gesture::Nox ? "nox" : "music";
    blink(askJarvis(scene) ? 1 : 3);   // one blink: done; three blinks: JARVIS didn't answer
}
