#pragma once
#include <cstdint>
#include "config/HardwareConfig.h"
enum class puType { UP, DOWN, NONE };
extern int64_t web_encoder[2];   // 0 = Pan, 1 = Tilt, von der Seite gezählt
class ESP32Encoder {
public:
    static inline puType useInternalWeakPullResistors = puType::NONE;
    void attachHalfQuad(int a, int) { _i = a == PIN_ENC_PAN_A ? 0 : 1; }
    void setCount(int64_t v) { web_encoder[_i] = v; }
    int64_t getCount() const { return web_encoder[_i]; }
private:
    int _i = 0;
};
