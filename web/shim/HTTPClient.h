#pragma once
#include <Arduino.h>
// Die Demo öffnet keine Netzwerkverbindung, Antworten kommen aus demo_response()
struct HTTPClient {
    bool begin(const String&) { return false; }
    void setConnectTimeout(int) {}
    void setTimeout(int) {}
    void addHeader(const char*, const char*) {}
    int GET() { return -1; }
    String getString() { return ""; }
    void end() {}
};
