#pragma once
#include <Arduino.h>
#include <WiFi.h>

typedef void (*ConnectCallback)(bool success);

class WiFiSetup {
public:
    static WiFiSetup& instance() { static WiFiSetup i; return i; }

    void begin();
    void connect(const char* ssid, const char* pass, ConnectCallback cb = nullptr);
    void reconnectIfNeeded();

    bool isConnected() const { return WiFi.status() == WL_CONNECTED; }
    String ipAddress() const { return WiFi.localIP().toString(); }

private:
    WiFiSetup() {}
    ConnectCallback _cb = nullptr;
    unsigned long   _lastReconnect = 0;
};
