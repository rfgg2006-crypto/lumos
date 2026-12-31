// Stand-in for WiFiNINA: records the HTTP request instead of sending it.
#pragma once
#include "Arduino.h"
#include <string>
#include <vector>

const int WL_CONNECTED = 3, WL_IDLE_STATUS = 0;

namespace sim {
inline bool wifiUp = true;
inline bool jarvisUp = true;
inline std::vector<std::string> requests;   // every request the sketch sent
inline std::string lastHost;
inline int lastPort = 0;
}

struct FakeWiFi {
    int begin(const char*, const char*) { return status(); }
    int status() { return sim::wifiUp ? WL_CONNECTED : WL_IDLE_STATUS; }
};
inline FakeWiFi WiFi;

class WiFiClient {
public:
    int connect(const char* host, int port) { sim::lastHost = host; sim::lastPort = port; open_ = sim::jarvisUp; fresh_ = true; return open_; }
    void print(const char* s) {   // the sketch prints a request in pieces; a new one starts with "GET "
        if (!open_) return;
        if (std::string(s).rfind("GET ", 0) == 0 || sim::requests.empty() || fresh_) sim::requests.push_back(s);
        else sim::requests.back() += s;
        fresh_ = false;
    }
    int available() { return open_ ? 1 : 0; }
    String readStringUntil(char) { return String("HTTP/1.1 200 OK"); }
    void stop() { open_ = false; }
private:
    bool open_ = false, fresh_ = false;
};
