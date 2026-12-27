#pragma once
#include <Arduino.h>

// ═══════════════════════════════════════════════════════════════
//  Fader.h  –  Schiebepoti am ADS1115 (Eingang A0)
//
//  Gibt Level 0–100 zurück. Callback nur bei Änderung > Deadband.
//  Fehlt das Modul, bleibt alles andere in Betrieb. Es wird alle
//  I2C_RETRY_MS neu gesucht, ein Wackelkontakt heilt also von selbst.
// ═══════════════════════════════════════════════════════════════

class Fader {
public:
    static Fader& instance() {
        static Fader inst;
        return inst;
    }

    void begin();   // erst nach UIManager::begin(), das richtet den I²C-Bus ein

    typedef void (*FaderCallback)(int level);   // level: 0–100
    void onChange(FaderCallback cb) { _cb = cb; }

    // Regelmäßig aufrufen (alle 10ms)
    void update();

    int getLevel() const { return _lastLevel; }
    bool connected() const { return _connected; }   // Modul gefunden?

    // Motorfader: an die Stellung aus der Konsole fahren. Noch keiner verbaut,
    // deshalb auf dem Gerät ohne Wirkung. Die Browser-Demo zeigt das Verhalten.
    bool hasMotor() const;
    void follow(int level);

private:
    Fader() {}

    static const int SMOOTH_SAMPLES = 8;        // gleitender Mittelwert

    bool _connect();
    bool _readRaw(int& raw);

    volatile bool _connected = false;
    uint8_t       _errors    = 0;
    uint32_t      _lastTry   = 0;

    FaderCallback _cb        = nullptr;
    int           _lastLevel = -1;   // -1 = noch nicht initialisiert
    int           _lastRaw   = -1;
    int           _samples[SMOOTH_SAMPLES] = {};
    int           _sampleIdx = 0;
};
