#pragma once
#include <Arduino.h>

class IPAddress {
public:
    IPAddress(uint8_t a = 0, uint8_t b = 0, uint8_t c = 0, uint8_t d = 0) : _b{a, b, c, d} {}
    bool fromString(const char* s) {
        unsigned v[4]; char rest;
        if (sscanf(s, "%3u.%3u.%3u.%3u%c", &v[0], &v[1], &v[2], &v[3], &rest) != 4) return false;
        for (int i = 0; i < 4; i++) { if (v[i] > 255) return false; _b[i] = (uint8_t)v[i]; }
        return true;
    }
    String toString() const { char b[16]; snprintf(b, sizeof(b), "%u.%u.%u.%u", _b[0], _b[1], _b[2], _b[3]); return b; }
    uint8_t operator[](int i) const { return _b[i]; }
private:
    uint8_t _b[4];
};

enum { WIFI_STA, WIFI_ALL_CHANNEL_SCAN, WIFI_CONNECT_AP_BY_SIGNAL, WL_DISCONNECTED, WL_CONNECTED };

// Erfundene Netze, jedes Passwort gilt
class WiFiShim {
public:
    void mode(int) {}
    void setSleep(bool) {}
    void setScanMethod(int) {}
    void setSortMethod(int) {}
    void setAutoReconnect(bool) {}
    void disconnect(bool) { _since = 0; }
    void reconnect() {}
    void begin(const char* ssid, const char*) { _wait = _ssid.isEmpty() ? 0 : 1200; _ssid = ssid; _since = millis() + 1; }
    int  status() const { return _since && millis() + 1 - _since >= _wait ? WL_CONNECTED : WL_DISCONNECTED; }
    IPAddress localIP() const { return IPAddress(192, 168, 4, 37); }
    String SSID() const { return _ssid; }
    int  scanNetworks(bool, bool) { vTaskDelay(1500); return 3; }
    void scanDelete() {}
    String SSID(int i) const { static const char* N[] = { "Demo-Buehne", "Demo-Regie", "Demo-Foyer" }; return N[i]; }
    int  RSSI(int i) const { return -48 - i * 15; }
private:
    String _ssid;
    uint32_t _since = 0, _wait = 0;
};
inline WiFiShim WiFi;
