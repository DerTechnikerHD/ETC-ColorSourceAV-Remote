#pragma once
#include <Arduino.h>

// Sucht ColorSource-Konsolen im eigenen /24-Netz.
// Ein offener Port reicht nicht: gezählt wird nur, wer auf
// /cs/get/status mit den Statusfeldern einer Konsole antwortet.
class ConsoleDiscovery {
public:
    static const int MAX_FOUND = 6;
    typedef void (*DoneCallback)();      // läuft im UI-Task

    static ConsoleDiscovery& instance() { static ConsoleDiscovery i; return i; }

    // false: Suche läuft schon oder kein WLAN
    bool start(uint16_t port, DoneCallback done);
    bool running() const { return _running; }
    int  count() const { return _count; }
    const char* ip(int i) const { return _found[i]; }

private:
    ConsoleDiscovery() {}
    static void _task(void*);
    static bool _isConsole(const char* ip, uint16_t port);

    volatile bool _running = false;
    int           _count = 0;
    char          _found[MAX_FOUND][16] = {};
    uint16_t      _port = 8080;
    DoneCallback  _done = nullptr;
};
