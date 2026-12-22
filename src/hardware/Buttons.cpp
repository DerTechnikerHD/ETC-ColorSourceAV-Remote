#include "Buttons.h"
#include "../config/HardwareConfig.h"

const int8_t Buttons::PINS[NUM_BUTTONS] = {
    PIN_BTN1, PIN_BTN2
};

void Buttons::begin() {
    for (int i = 0; i < NUM_BUTTONS; i++) {
        if (PINS[i] < 0) continue;
        pinMode(PINS[i], BTN_ACTIVE_LOW ? INPUT_PULLUP : INPUT_PULLDOWN);
    }
}

void Buttons::update() {
    uint32_t now = millis();

    for (int i = 0; i < NUM_BUTTONS; i++) {
        if (PINS[i] < 0) continue;
        bool raw = (digitalRead(PINS[i]) == LOW);   // LOW = gedrückt (Pull-Up)

        // ── Debounce ──────────────────────────────────────
        if (raw != _state[i].raw) {
            _state[i].raw        = raw;
            _state[i].lastChange = now;
        }

        if ((now - _state[i].lastChange) >= BTN_DEBOUNCE_MS) {
            bool prev = _state[i].debounced;
            _state[i].debounced = _state[i].raw;

            // ── Flanke: gedrückt ──────────────────────────
            if (_state[i].debounced && !prev) {
                _state[i].pressStart = now;
                _state[i].longFired  = false;
            }

            // ── Flanke: losgelassen ───────────────────────
            if (!_state[i].debounced && prev) {
                if (!_state[i].longFired) {
                    // Normaler Kurzdrück
                    if (_cbPress) _cbPress(i);
                }
            }
        }

        // ── Long-Press erkennen ───────────────────────────
        if (_state[i].debounced && !_state[i].longFired) {
            if ((now - _state[i].pressStart) >= BTN_LONGPRESS_MS) {
                _state[i].longFired = true;
                if (_cbLongPress) _cbLongPress(i);
            }
        }
    }
}
