#pragma once
#include <Arduino.h>

// ═══════════════════════════════════════════════════════════════
//  Fader.h  –  Dual-Wiper Linear-Poti
//
//  Liest zwei ADC-Kanäle desselben Potis → Mittelwert für
//  Rauschunterdrückung. Bei Abweichung > Schwelle wird der
//  stabilere Wert bevorzugt.
//
//  Gibt Level 0–100 zurück. Callback nur bei Änderung > Deadband.
// ═══════════════════════════════════════════════════════════════

class Fader {
public:
    static Fader& instance() {
        static Fader inst;
        return inst;
    }

    void begin();

    typedef void (*FaderCallback)(int level);   // level: 0–100
    void onChange(FaderCallback cb) { _cb = cb; }

    // Regelmäßig aufrufen (alle 20ms)
    void update();

    int getLevel() const { return _lastLevel; }

private:
    Fader() {}

    int _readRaw();

    FaderCallback _cb        = nullptr;
    int           _lastLevel = -1;   // -1 = noch nicht initialisiert
    int           _lastRaw   = -1;
};
