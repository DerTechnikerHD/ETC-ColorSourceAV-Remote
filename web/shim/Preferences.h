#pragma once
#include <Arduino.h>
#include <map>
// Einstellungen gelten nur, bis die Seite neu geladen wird
class Preferences {
public:
    void begin(const char*, bool) {}
    void end() {}
    String   getString(const char* k, const char* d) { auto i = _t().find(k); return i == _t().end() ? String(d) : i->second; }
    void     putString(const char* k, const String& v) { _t()[k] = v; }
    uint16_t getUShort(const char* k, uint16_t d) { auto i = _n().find(k); return i == _n().end() ? d : (uint16_t)i->second; }
    void     putUShort(const char* k, uint16_t v) { _n()[k] = v; }
    uint8_t  getUChar(const char* k, uint8_t d) { return (uint8_t)getUShort(k, d); }
    void     putUChar(const char* k, uint8_t v) { _n()[k] = v; }
private:
    static std::map<std::string, String>& _t() { static std::map<std::string, String> m; return m; }
    static std::map<std::string, int>&    _n() { static std::map<std::string, int> m; return m; }
};
