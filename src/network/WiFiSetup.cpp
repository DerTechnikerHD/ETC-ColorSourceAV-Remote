#include "WiFiSetup.h"
#include "../config/Config.h"

void WiFiSetup::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    if (!Config::instance().needsWifiSetup()) {
        connect(
            Config::instance().ssid.c_str(),
            Config::instance().wifiPass.c_str()
        );
    }
}

void WiFiSetup::connect(const char* ssid, const char* pass, ConnectCallback cb) {
    _cb = cb;
    WiFi.disconnect(false);
    WiFi.begin(ssid, pass);

    // Warte max. 10s auf Verbindung (blockierend nur beim ersten Start)
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
        delay(100);
    }

    bool ok = (WiFi.status() == WL_CONNECTED);
    if (_cb) {
        _cb(ok);
        _cb = nullptr;
    }
}

void WiFiSetup::reconnectIfNeeded() {
    if (WiFi.status() == WL_CONNECTED) return;
    unsigned long now = millis();
    if (now - _lastReconnect < 30000) return;
    _lastReconnect = now;
    WiFi.reconnect();
}
