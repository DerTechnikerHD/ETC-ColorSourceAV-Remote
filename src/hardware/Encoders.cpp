#include "Encoders.h"
#include "../config/HardwareConfig.h"

void Encoders::begin() {
    ESP32Encoder::useInternalWeakPullResistors = puType::UP;

    _encPan.attachHalfQuad(PIN_ENC_PAN_A, PIN_ENC_PAN_B);
    _encPan.setCount(0);

    _encTilt.attachHalfQuad(PIN_ENC_TILT_A, PIN_ENC_TILT_B);
    _encTilt.setCount(0);

    // Push-Buttons der Encoder
    if (PIN_ENC_PAN_SW >= 0) {
        pinMode(PIN_ENC_PAN_SW, INPUT_PULLUP);
    }
    if (PIN_ENC_TILT_SW >= 0) {
        pinMode(PIN_ENC_TILT_SW, INPUT_PULLUP);
    }

    _lastPan  = 0;
    _lastTilt = 0;
}

void Encoders::update() {
    // ── Pan ──────────────────────────────────────────────────
    int64_t panNow  = _encPan.getCount();
    int64_t panDiff = panNow - _lastPan;
    if (panDiff != 0) {
        _lastPan = panNow;
        _panAcc += (int)panDiff;
        // Genug akkumuliert um einen API-Schritt zu senden?
        while (abs(_panAcc) >= _panDiv) {
            int delta = (_panAcc > 0) ? 1 : -1;
            _panAcc -= delta * _panDiv;
            if (_cbPan) _cbPan(delta);
        }
    }

    // ── Tilt ─────────────────────────────────────────────────
    int64_t tiltNow  = _encTilt.getCount();
    int64_t tiltDiff = tiltNow - _lastTilt;
    if (tiltDiff != 0) {
        _lastTilt = tiltNow;
        _tiltAcc += (int)tiltDiff;
        while (abs(_tiltAcc) >= _tiltDiv) {
            int delta = (_tiltAcc > 0) ? 1 : -1;
            _tiltAcc -= delta * _tiltDiv;
            if (_cbTilt) _cbTilt(delta);
        }
    }

    // ── Push-Buttons ─────────────────────────────────────────
    if (PIN_ENC_PAN_SW >= 0)
        _panPressed  = (digitalRead(PIN_ENC_PAN_SW)  == LOW);
    if (PIN_ENC_TILT_SW >= 0)
        _tiltPressed = (digitalRead(PIN_ENC_TILT_SW) == LOW);
}
