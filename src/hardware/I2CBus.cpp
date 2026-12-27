#include "I2CBus.h"
#include "../config/HardwareConfig.h"
#include <Wire.h>
#include <freertos/semphr.h>

// Mutex statt Semaphor: Wartet der Touch, erbt der Besitzer dessen Priorität
static SemaphoreHandle_t _mutex() {
    static SemaphoreHandle_t m = xSemaphoreCreateMutex();
    return m;
}

I2CBus::Lock::Lock(uint32_t waitMs) : _held(xSemaphoreTake(_mutex(), pdMS_TO_TICKS(waitMs)) == pdTRUE) {}
I2CBus::Lock::~Lock() { if (_held) xSemaphoreGive(_mutex()); }

bool I2CBus::write(uint8_t addr, const uint8_t* data, size_t len) {
    Lock lock(I2C_WAIT_MS);
    if (!lock) return false;
    Wire.beginTransmission(addr);
    Wire.write(data, len);
    return Wire.endTransmission() == 0;
}

bool I2CBus::read(uint8_t addr, uint8_t reg, uint8_t* data, size_t len) {
    Lock lock(I2C_WAIT_MS);
    if (!lock) return false;
    Wire.beginTransmission(addr);
    Wire.write(reg);
    if (Wire.endTransmission() != 0) return false;
    if (Wire.requestFrom(addr, (uint8_t)len) != len) return false;
    for (size_t i = 0; i < len; i++) data[i] = Wire.read();
    return true;
}
