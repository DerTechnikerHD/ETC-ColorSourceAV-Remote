#pragma once
#include <Arduino.h>
#include <ESP32Encoder.h>

// ═══════════════════════════════════════════════════════════════
//  Encoders.h  –  Zwei Endless-Encoder für Pan und Tilt
//
//  Liest Encoder-Zähler interrupt-getrieben (ESP32Encoder).
//  Delta-Verarbeitung mit konfigurierbarem Divisor (Sensitivität).
// ═══════════════════════════════════════════════════════════════

class Encoders {
public:
    static Encoders& instance() {
        static Encoders inst;
        return inst;
    }

    void begin();

    // Callback-Typen: delta = +/-1 (nach Divisor)
    typedef void (*EncoderCallback)(int delta);
    void onPan(EncoderCallback cb)  { _cbPan  = cb; }
    void onTilt(EncoderCallback cb) { _cbTilt = cb; }

    // Divisor = Sensitivität (1 = maximale Empfindlichkeit)
    void setPanDiv(uint8_t div)  { _panDiv  = max((uint8_t)1, div); }
    void setTiltDiv(uint8_t div) { _tiltDiv = max((uint8_t)1, div); }

    // Regelmäßig aufrufen (aus HWInputTask, alle 10ms)
    void update();

    // Push-Button-Status (für Encoder-Knöpfe)
    bool panPressed()  const { return _panPressed; }
    bool tiltPressed() const { return _tiltPressed; }

private:
    Encoders() {}

    ESP32Encoder _encPan;
    ESP32Encoder _encTilt;

    int64_t _lastPan  = 0;
    int64_t _lastTilt = 0;
    int     _panAcc   = 0;   // Akkumulator für Divisor
    int     _tiltAcc  = 0;

    uint8_t _panDiv  = 2;
    uint8_t _tiltDiv = 2;

    EncoderCallback _cbPan  = nullptr;
    EncoderCallback _cbTilt = nullptr;

    bool _panPressed  = false;
    bool _tiltPressed = false;
};
