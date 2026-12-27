#pragma once
// Nachgestellte Arduino- und FreeRTOS-Umgebung für die Browser-Demo, nur was die Firmware braucht.
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <freertos/FreeRTOS.h>

using std::max;
using std::min;

uint32_t millis();
inline void delay(uint32_t ms) { vTaskDelay(ms); }

class String {
public:
    String(const char* s = "") : _s(s ? s : "") {}
    String(char c) : _s(1, c) {}
    String(int v) : _s(std::to_string(v)) {}
    String(unsigned v) : _s(std::to_string(v)) {}
    const char* c_str() const { return _s.c_str(); }
    size_t length() const { return _s.size(); }
    bool isEmpty() const { return _s.empty(); }
    bool concat(const char* s) { _s += s ? s : ""; return true; }
    bool concat(char c) { _s += c; return true; }
    String& operator+=(const char* s) { concat(s); return *this; }
    String& operator+=(const String& s) { _s += s._s; return *this; }
    String& operator+=(char c) { _s += c; return *this; }
    char operator[](size_t i) const { return i < _s.size() ? _s[i] : 0; }
    bool operator==(const char* s) const { return _s == (s ? s : ""); }
    bool operator!=(const char* s) const { return !(*this == s); }
    bool operator==(const String& s) const { return _s == s._s; }
    bool operator!=(const String& s) const { return _s != s._s; }
    bool startsWith(const char* s) const { return _s.rfind(s, 0) == 0; }
    int indexOf(const char* s) const { size_t p = _s.find(s); return p == std::string::npos ? -1 : (int)p; }
    void toLowerCase() { for (char& c : _s) c = (char)tolower(c); }
private:
    std::string _s;
};
inline String operator+(String a, const String& b) { a += b; return a; }

struct SerialShim {
    void begin(int) {}
    void print(const char*) {}
    void println(const char* = "") {}
    void printf(const char*, ...) {}
};
inline SerialShim Serial;

inline void* ps_calloc(size_t n, size_t s) { return calloc(n, s); }
inline void heap_caps_malloc_extmem_enable(size_t) {}

enum { INPUT_PULLUP, LOW = 0, HIGH = 1 };
inline void pinMode(int, int) {}
inline int digitalRead(int) { return HIGH; }
