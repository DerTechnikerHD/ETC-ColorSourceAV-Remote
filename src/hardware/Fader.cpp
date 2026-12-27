#include "Fader.h"
#include "../config/HardwareConfig.h"

// Gleitender Mittelwert über N Samples
#define SMOOTH_SAMPLES 8
static int _samples[SMOOTH_SAMPLES] = {0};
static int _sampleIdx = 0;

void Fader::begin() {
    // Kein physischer Fader verfügbar (PIN_FADER_A/B = -1)
    if (PIN_FADER_A < 0) return;

    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);

    int raw = _readRaw();
    for (int i = 0; i < SMOOTH_SAMPLES; i++) _samples[i] = raw;
    _lastRaw   = raw;
    _lastLevel = map(raw, 0, 4095, 0, 100);
}

void Fader::update() {
    if (PIN_FADER_A < 0) return;   // kein Fader verbaut

    int raw = _readRaw();

    _samples[_sampleIdx++ % SMOOTH_SAMPLES] = raw;
    int sum = 0;
    for (int i = 0; i < SMOOTH_SAMPLES; i++) sum += _samples[i];
    int smoothed = sum / SMOOTH_SAMPLES;

    if (abs(smoothed - _lastRaw) < FADER_DEADBAND) return;
    _lastRaw = smoothed;

    int level = constrain(map(smoothed, 0, 4095, 0, 100), 0, 100);
    if (level != _lastLevel) {
        _lastLevel = level;
        if (_cb) _cb(level);
    }
}

bool Fader::hasMotor() const { return false; }
void Fader::follow(int) {}

int Fader::_readRaw() {
    int a = analogRead(PIN_FADER_A);
    if (PIN_FADER_B < 0) return a;   // Single-Wiper-Fallback
    int b = analogRead(PIN_FADER_B);
    if (abs(a - b) > 200 && _lastRaw >= 0)
        return (abs(a - _lastRaw) < abs(b - _lastRaw)) ? a : b;
    return (a + b) / 2;
}
