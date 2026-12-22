#pragma once
#include <Arduino.h>

// ═══════════════════════════════════════════════════════════════
//  Buttons.h  –  4 physische Taster mit Debounce + Long-Press
// ═══════════════════════════════════════════════════════════════

#define NUM_BUTTONS 2   // Nur IO10 + IO18 verfügbar (Board-Constraint)

class Buttons {
public:
    static Buttons& instance() {
        static Buttons inst;
        return inst;
    }

    void begin();

    // Callbacks: idx = 0–3 (Button 1–4)
    typedef void (*PressCallback)(int idx);
    typedef void (*LongPressCallback)(int idx);

    void onPress(PressCallback cb)         { _cbPress     = cb; }
    void onLongPress(LongPressCallback cb) { _cbLongPress = cb; }

    // Regelmäßig aufrufen (alle 10ms)
    void update();

private:
    Buttons() {}

    static const int8_t PINS[NUM_BUTTONS];

    struct BtnState {
        bool     raw      = false;
        bool     debounced = false;
        bool     lastDebounced = false;
        uint32_t lastChange = 0;
        uint32_t pressStart = 0;
        bool     longFired  = false;
    } _state[NUM_BUTTONS];

    PressCallback     _cbPress     = nullptr;
    LongPressCallback _cbLongPress = nullptr;
};
