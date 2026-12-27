#include "Buttons.h"
#include "I2CBus.h"
#include "../config/HardwareConfig.h"

// MCP23017, Registeradressen nach dem Einschalten (IOCON.BANK = 0)
static const uint8_t REG_IODIRA = 0x00;
static const uint8_t REG_GPPUA  = 0x0C;
static const uint8_t REG_GPIOA  = 0x12;

static const uint8_t BTN_MASK = (1 << NUM_BUTTONS) - 1;   // GPA0–GPA3

void Buttons::begin() {
    _lastTry = millis();
    if (!_connect()) Serial.println("[Tasten] MCP23017 nicht gefunden, weiter ohne Tasten");
}

bool Buttons::_connect() {
    const uint8_t dir[]    = { REG_IODIRA, 0xFF };        // alles Eingänge
    const uint8_t pullup[] = { REG_GPPUA, BTN_MASK };
    uint8_t pressed;
    if (!I2CBus::write(MCP23017_ADDR, dir, sizeof(dir)) ||
        !I2CBus::write(MCP23017_ADDR, pullup, sizeof(pullup)) ||
        !_read(pressed)) return false;

    // Eine Taste, die jetzt schon gedrückt ist, löst nichts aus
    for (int i = 0; i < NUM_BUTTONS; i++) {
        bool down = pressed >> i & 1;
        _state[i] = {};
        _state[i].raw = _state[i].debounced = _state[i].longFired = down;
    }
    _errors = 0;
    _connected = true;
    Serial.println("[Tasten] MCP23017 bereit");
    return true;
}

bool Buttons::_read(uint8_t& pressed) {
    // In einem Zug von GPPUA bis GPIOA: Nach einem Spannungseinbruch sind die
    // Pull-ups aus, und die offenen Eingänge sähen wie gedrückte Tasten aus
    uint8_t regs[REG_GPIOA - REG_GPPUA + 1];
    if (!I2CBus::read(MCP23017_ADDR, REG_GPPUA, regs, sizeof(regs)) || regs[0] != BTN_MASK) return false;
    pressed = ~regs[REG_GPIOA - REG_GPPUA] & BTN_MASK;   // LOW = gedrückt
    return true;
}

void Buttons::update() {
    uint32_t now = millis();

    if (!_connected) {
        if (now - _lastTry < I2C_RETRY_MS) return;
        _lastTry = now;
        _connect();
        return;
    }

    uint8_t pressed;
    if (!_read(pressed)) {
        if (++_errors >= I2C_MAX_ERRORS) {
            _connected = false;
            _lastTry = now;
            Serial.println("[Tasten] MCP23017 antwortet nicht mehr");
        }
        return;
    }
    _errors = 0;

    for (int i = 0; i < NUM_BUTTONS; i++) {
        bool raw = pressed >> i & 1;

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
