#pragma once
#include <Arduino.h>

// ═══════════════════════════════════════════════════════════════
//  Buttons.h  –  4 Taster am MCP23017 mit Debounce + Long-Press
//
//  Fehlt das Modul, bleibt alles andere in Betrieb. Es wird alle
//  I2C_RETRY_MS neu gesucht, ein Wackelkontakt heilt also von selbst.
// ═══════════════════════════════════════════════════════════════

#define NUM_BUTTONS 4

class Buttons {
public:
    static Buttons& instance() {
        static Buttons inst;
        return inst;
    }

    void begin();   // erst nach UIManager::begin(), das richtet den I²C-Bus ein

    // Callbacks: idx = 0–3 (Button 1–4)
    typedef void (*PressCallback)(int idx);
    typedef void (*LongPressCallback)(int idx);

    void onPress(PressCallback cb)         { _cbPress     = cb; }
    void onLongPress(LongPressCallback cb) { _cbLongPress = cb; }

    // Regelmäßig aufrufen (alle 10ms)
    void update();

    bool connected() const { return _connected; }   // Modul gefunden?

private:
    Buttons() {}

    bool _connect();
    bool _read(uint8_t& pressed);   // Bit i = Taste i gedrückt

    volatile bool _connected = false;
    uint8_t       _errors    = 0;
    uint32_t      _lastTry   = 0;

    struct BtnState {
        bool     raw      = false;
        bool     debounced = false;
        uint32_t lastChange = 0;
        uint32_t pressStart = 0;
        bool     longFired  = false;
    } _state[NUM_BUTTONS];

    PressCallback     _cbPress     = nullptr;
    LongPressCallback _cbLongPress = nullptr;
};
