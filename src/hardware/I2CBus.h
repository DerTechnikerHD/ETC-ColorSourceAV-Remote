#pragma once
#include <Arduino.h>

// ═══════════════════════════════════════════════════════════════
//  I2CBus.h  –  Gemeinsamer I²C-Bus: Touch, MCP23017, ADS1115
//
//  Der Touch wird auf Core 1 gelesen, die Module auf Core 0. Beide
//  nutzen denselben Empfangspuffer in Wire. Jeder Zugriff braucht
//  deshalb die Sperre, bis die Antwort abgeholt ist.
//  Eingerichtet wird der Bus vom Touch (UIManager::begin()).
// ═══════════════════════════════════════════════════════════════

namespace I2CBus {
    // Sperre für einen zusammengehörigen Zugriff. Immer prüfen, ob sie da ist.
    class Lock {
    public:
        explicit Lock(uint32_t waitMs);
        ~Lock();
        explicit operator bool() const { return _held; }
        Lock(const Lock&) = delete;
        Lock& operator=(const Lock&) = delete;
    private:
        bool _held;
    };

    // Ein Zugriff samt Sperre. false: Modul antwortet nicht oder Bus belegt.
    bool write(uint8_t addr, const uint8_t* data, size_t len);
    bool read(uint8_t addr, uint8_t reg, uint8_t* data, size_t len);
}
