#include "Fader.h"
#include "I2CBus.h"
#include "../config/HardwareConfig.h"

// ADS1115
static const uint8_t REG_CONVERSION = 0x00;
static const uint8_t REG_CONFIG     = 0x01;
// A0 gegen GND, ±4,096 V, fortlaufend, 250 Messungen/s, ohne Komparator
static const uint16_t CONFIG = 0x42A3;

static int _toLevel(int raw) {
    return constrain(map(raw, FADER_RAW_MIN, FADER_RAW_MAX, 0, 100), 0, 100);
}

void Fader::begin() {
    _lastTry = millis();
    if (!_connect()) Serial.println("[Fader] ADS1115 nicht gefunden, weiter ohne Fader");
}

bool Fader::_connect() {
    const uint8_t config[] = { REG_CONFIG, CONFIG >> 8, CONFIG & 0xFF };
    if (!I2CBus::write(ADS1115_ADDR, config, sizeof(config))) return false;
    delay(10);                       // erste Messung abwarten
    int raw;
    if (!_readRaw(raw)) return false;

    // Stellung nur übernehmen, nicht senden: Das Licht ändert sich erst, wenn jemand schiebt
    for (int& s : _samples) s = raw;
    _lastRaw   = raw;
    _lastLevel = _toLevel(raw);
    _errors    = 0;
    _connected = true;
    Serial.printf("[Fader] ADS1115 bereit, Stellung %d %%\n", _lastLevel);
    return true;
}

void Fader::update() {
    uint32_t now = millis();

    if (!_connected) {
        if (now - _lastTry < I2C_RETRY_MS) return;
        _lastTry = now;
        _connect();
        return;
    }

    int raw;
    if (!_readRaw(raw)) {
        if (++_errors >= I2C_MAX_ERRORS) {
            _connected = false;
            _lastTry = now;
            Serial.println("[Fader] ADS1115 antwortet nicht mehr");
        }
        return;
    }
    _errors = 0;

    _samples[_sampleIdx++ % SMOOTH_SAMPLES] = raw;
    int sum = 0;
    for (int s : _samples) sum += s;
    int smoothed = sum / SMOOTH_SAMPLES;

    if (abs(smoothed - _lastRaw) < FADER_DEADBAND) return;
    _lastRaw = smoothed;

    int level = _toLevel(smoothed);
    if (level != _lastLevel) {
        _lastLevel = level;
        if (_cb) _cb(level);
    }
}

bool Fader::hasMotor() const { return false; }
void Fader::follow(int) {}

bool Fader::_readRaw(int& raw) {
    uint8_t v[2], c[2];
    if (!I2CBus::read(ADS1115_ADDR, REG_CONVERSION, v, 2)) return false;
    // Nach einem Spannungseinbruch misst der Chip nicht mehr und liefert 0. Ohne diese
    // Prüfung ginge das Licht aus. Bit 15 meldet nur, ob gerade eine Messung läuft.
    if (!I2CBus::read(ADS1115_ADDR, REG_CONFIG, c, 2)) return false;
    if (((c[0] << 8 | c[1]) & 0x7FFF) != (CONFIG & 0x7FFF)) return false;
    raw = (int16_t)(v[0] << 8 | v[1]);
    return true;
}
