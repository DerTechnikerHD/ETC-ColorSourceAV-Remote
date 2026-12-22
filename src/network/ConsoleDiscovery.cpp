#include "ConsoleDiscovery.h"
#include "../ui/UIManager.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <lwip/sockets.h>

static const int BATCH      = 8;     // lwIP erlaubt 16 Sockets, die API braucht auch welche
static const int TIMEOUT_MS = 300;

bool ConsoleDiscovery::start(uint16_t port, DoneCallback done) {
    if (_running || WiFi.status() != WL_CONNECTED) return false;
    _running = true;
    _port = port;
    _done = done;
    if (xTaskCreatePinnedToCore(_task, "discovery", 8192, this, 1, nullptr, 0) != pdPASS) {
        _running = false;
        return false;
    }
    return true;
}

bool ConsoleDiscovery::_isConsole(const char* ip, uint16_t port) {
    HTTPClient http;
    http.setConnectTimeout(800);
    http.setTimeout(1500);
    if (!http.begin(String("http://") + ip + ":" + port + "/cs/get/status")) return false;
    bool ok = false;
    // Größe begrenzen: fremde Geräte dürfen beliebig große Seiten liefern
    if (http.GET() == 200 && http.getSize() < 4096) {
        JsonDocument doc;
        ok = deserializeJson(doc, http.getString()) == DeserializationError::Ok &&
             !doc["activeCue"].isNull() && !doc["blackout"].isNull();
    }
    http.end();
    return ok;
}

void ConsoleDiscovery::_task(void* arg) {
    ConsoleDiscovery& d = *static_cast<ConsoleDiscovery*>(arg);
    d._count = 0;
    IPAddress me = WiFi.localIP();

    for (int first = 1; first < 255 && d._count < MAX_FOUND; first += BATCH) {
        int  fds[BATCH];
        bool open[BATCH] = {};
        for (int i = 0; i < BATCH; i++) {
            fds[i] = -1;
            int host = first + i;
            if (host > 254 || host == me[3]) continue;
            int fd = socket(AF_INET, SOCK_STREAM, 0);
            if (fd < 0) continue;
            fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
            sockaddr_in sa = {};
            sa.sin_family = AF_INET;
            sa.sin_port = htons(d._port);
            sa.sin_addr.s_addr = (uint32_t)IPAddress(me[0], me[1], me[2], host);
            if (connect(fd, (sockaddr*)&sa, sizeof(sa)) < 0 && errno != EINPROGRESS) { close(fd); continue; }
            fds[i] = fd;
        }

        uint32_t t0 = millis();
        for (;;) {
            int32_t left = TIMEOUT_MS - (int32_t)(millis() - t0);
            fd_set wr; FD_ZERO(&wr);
            int maxFd = -1;
            for (int i = 0; i < BATCH; i++)
                if (fds[i] >= 0) { FD_SET(fds[i], &wr); maxFd = max(maxFd, fds[i]); }
            if (maxFd < 0 || left <= 0) break;
            timeval tv = { 0, left * 1000 };
            if (select(maxFd + 1, nullptr, &wr, nullptr, &tv) <= 0) break;
            for (int i = 0; i < BATCH; i++) {
                if (fds[i] < 0 || !FD_ISSET(fds[i], &wr)) continue;
                int err = 0; socklen_t len = sizeof(err);
                getsockopt(fds[i], SOL_SOCKET, SO_ERROR, &err, &len);
                open[i] = (err == 0);
                close(fds[i]);
                fds[i] = -1;
            }
        }
        for (int i = 0; i < BATCH; i++) if (fds[i] >= 0) close(fds[i]);

        for (int i = 0; i < BATCH && d._count < MAX_FOUND; i++) {
            if (!open[i]) continue;
            String ip = IPAddress(me[0], me[1], me[2], first + i).toString();
            bool console = _isConsole(ip.c_str(), d._port);
            Serial.printf("[Suche] %s:%u %s\n", ip.c_str(), d._port, console ? "ist eine Konsole" : "ist keine Konsole");
            if (console) strlcpy(d._found[d._count++], ip.c_str(), sizeof(d._found[0]));
        }
    }

    Serial.printf("[Suche] fertig, %d Konsole(n)\n", d._count);
    d._running = false;
    if (d._done) ui_post([](void* cb) { ((DoneCallback)cb)(); }, (void*)d._done);
    vTaskDelete(nullptr);
}
