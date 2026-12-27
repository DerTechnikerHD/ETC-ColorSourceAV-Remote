#include "ColorSourceAPI.h"
#include "../config/Config.h"
#include "../hardware/Fader.h"
#include "../hardware/FaderTarget.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <WiFi.h>

#ifdef UI_DEBUG
#include "../debug/UiDebug.h"
static const bool DEMO_MODE = true;    // Antworten aus demo_response() statt aus dem Netz
#else
static const bool DEMO_MODE = false;
#endif

// ── Polling-Intervalle (ms) ───────────────────────────────────
static const uint32_t POLL_STATUS_MS   = 300;
static const uint32_t POLL_VIEW_MS     = 150;
static const uint32_t POLL_OFFLINE_MS  = 3000;  // Konsole nicht erreichbar: nur noch selten anfragen

void ColorSourceAPI::begin(const String& baseUrl) {
    _baseUrl   = baseUrl;
    _cmdQueue  = xQueueCreate(CMD_QUEUE_DEPTH, CMD_MAX_LEN);
    _mutex     = xSemaphoreCreateMutex();
    _patchDirty = true;

    xTaskCreatePinnedToCore(
        apiTaskEntry, "APITask",
        8192, this,
        3, nullptr, 0   // Core 0, Priorität 3
    );
}

void ColorSourceAPI::setBaseUrl(const String& url) {
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(100))) {
        _baseUrl = url;
        _patchDirty = true;
        _probe = true;
        xSemaphoreGive(_mutex);
    }
}

void ColorSourceAPI::setActiveTab(ActiveTab tab) {
    _activeTab = tab;
}

void ColorSourceAPI::sendCmd(const char* path) {
    if (!_cmdQueue) return;
    char buf[CMD_MAX_LEN];
    strncpy(buf, path, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    xQueueSend(_cmdQueue, buf, 0);   // non-blocking: verwerfen wenn voll
}

void ColorSourceAPI::sendCmdFmt(const char* fmt, ...) {
    char buf[CMD_MAX_LEN];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    sendCmd(buf);
}

void ColorSourceAPI::sendLatestFmt(const char* fmt, ...) {
    if (!_mutex || !xSemaphoreTake(_mutex, pdMS_TO_TICKS(50))) return;
    va_list args;
    va_start(args, fmt);
    vsnprintf(_latest, sizeof(_latest), fmt, args);
    va_end(args);
    xSemaphoreGive(_mutex);
}

// ── API-Task (läuft endlos auf Core 0) ───────────────────────

void ColorSourceAPI::apiTaskEntry(void* param) {
    static_cast<ColorSourceAPI*>(param)->_runTask();
}

void ColorSourceAPI::_runTask() {
    uint32_t lastStatus  = 0;
    uint32_t lastView    = 0;
    uint32_t lastPatch   = 0 - POLL_OFFLINE_MS;   // erster Versuch sofort

    bool probing = false;
    for (;;) {
        uint32_t now = millis();
        if (_probe) {                 // Adresse geändert → sofort neu prüfen
            _probe = false;
            probing = true;
            _connected = false;
            lastStatus = now - POLL_OFFLINE_MS;
        }

        // WiFi-Check
        if (!DEMO_MODE && WiFi.status() != WL_CONNECTED) {
            if (_connected || probing) {
                _connected = false;
                probing = false;
                if (_cbConn) _cbConn(false);
            }
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        // ── Command-Queue leeren ──
        _drainCmdQueue();

        // ── Patch einmalig laden (beim Start oder nach Reconnect) ──
        if (_connected && _patchDirty && now - lastPatch >= POLL_OFFLINE_MS) {
            lastPatch = now;
            String resp;
            if (_httpGet("/cs/get/patch", resp)) {
                _parsePatch(resp);
                _patchDirty = false;
            }
        }

        // ── Status (300ms, offline seltener) ──
        if (now - lastStatus >= (_connected ? POLL_STATUS_MS : POLL_OFFLINE_MS)) {
            String resp;
            bool ok = _httpGet("/cs/get/status", resp);
            if (ok) {
                _parseStatus(resp);
                if (!_connected) {
                    _connected = true;
                    if (_cbConn) _cbConn(true);
                }
            } else if (_connected || probing) {
                _connected = false;
                if (_cbConn) _cbConn(false);
            }
            probing = false;
            if (_connected) _pollForFader();
            lastStatus = now;
        }

        // ── View-Daten je nach aktivem Tab (150ms) ──
        if (_connected && now - lastView >= POLL_VIEW_MS) {
            String resp;
            switch (_activeTab) {
                case TAB_CHANNELS:
                case TAB_STAGE:
                    if (_httpGet("/cs/get/channels", resp)) _parseChannels(resp);
                    break;
                case TAB_PLAYBACKS:
                    if (_httpGet("/cs/get/playbacks", resp)) _parsePlaybacks(resp);
                    break;
                case TAB_CUES:
                    if (_httpGet("/cs/get/cueList", resp)) _parseCueList(resp);
                    break;
                default:
                    break;   // Patch/Settings: kein View-Polling nötig
            }
            lastView = now;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void ColorSourceAPI::_drainCmdQueue() {
    char buf[CMD_MAX_LEN];
    while (xQueueReceive(_cmdQueue, buf, 0) == pdTRUE) {
        if (!_connected) continue;   // verwerfen, damit kein GO oder Blackout verspätet losgeht
        if (strcmp(buf, CMD_CHANNEL_PREV) == 0) { _stepChannel(-1); continue; }
        if (strcmp(buf, CMD_CHANNEL_NEXT) == 0) { _stepChannel(+1); continue; }
        String resp;
        _httpGet(buf, resp);   // Ergebnis ignorieren
    }

    buf[0] = '\0';
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(50))) {
        strlcpy(buf, _latest, sizeof(buf));
        _latest[0] = '\0';
        xSemaphoreGive(_mutex);
    }
    if (buf[0] && _connected) {
        String resp;
        _httpGet(buf, resp);
    }
}

// Kanal vor oder zurück. Die Konsole hat dafür keinen Befehl, deshalb erst die Auswahl
// holen: Sie kann an der Konsole selbst geändert worden sein. Sind mehrere gewählt, geht
// es vor dem ersten oder hinter dem letzten weiter, am Ende wieder von vorn.
void ColorSourceAPI::_stepChannel(int dir) {
    String resp;
    if (!_httpGet("/cs/get/channels", resp) || !_parseChannels(resp)) return;
    const int n = _channels.count;

    bool known = false;                          // ohne Patch zählen alle Kanäle
    for (int i = 0; i < n; i++) known |= _patched[i];

    int from = dir > 0 ? -1 : n;                 // nichts gewählt: erster oder letzter
    for (int i = 0; i < n; i++) {
        if (!_channels.channels[i].selected) continue;
        from = i;
        if (dir < 0) break;
    }

    for (int k = 1; k <= n; k++) {
        int i = ((from + dir * k) % n + n) % n;
        if (known && !_patched[i]) continue;
        char path[32];
        snprintf(path, sizeof(path), "cs/chan/select/%d", i + 1);   // API: 1-basiert
        _httpGet(path, resp);
        return;
    }
}

// Ein Motorfader braucht seinen Wert auch, wenn eine andere Seite offen ist
void ColorSourceAPI::_pollForFader() {
    if (!Fader::instance().hasMotor()) return;
    uint8_t t = FaderTarget::current();
    String resp;
    if (t == FADER_CHANNELS || t == FADER_HUE) {
        if (_activeTab != TAB_CHANNELS && _activeTab != TAB_STAGE && _httpGet("/cs/get/channels", resp)) _parseChannels(resp);
    } else if (t >= FADER_PLAYBACK_1) {
        if (_activeTab != TAB_PLAYBACKS && _httpGet("/cs/get/playbacks", resp)) _parsePlaybacks(resp);
    }
}

// ── HTTP GET ─────────────────────────────────────────────────

bool ColorSourceAPI::_httpGet(const char* path, String& response) {
#ifdef UI_DEBUG
    return demo_response(path, response);
#endif
    String url;
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(50))) {
        url = _baseUrl;
        xSemaphoreGive(_mutex);
    } else {
        return false;
    }

    if (url.startsWith("http://:")) return false;   // noch keine Konsole bekannt

    // Pfad sauber anhängen
    if (path[0] != '/') url += '/';
    url += path;

    HTTPClient http;
    http.begin(url);
    http.setConnectTimeout(1500);
    http.setTimeout(2000);
    http.addHeader("Accept", "application/json");

    int code = http.GET();
    if (code == 200) {
        response = http.getString();
        http.end();
        return true;
    }
    http.end();
    return false;
}

// ── JSON-Parser ───────────────────────────────────────────────

void ColorSourceAPI::_parseStatus(const String& json) {
    JsonDocument doc;
    if (deserializeJson(doc, json) != DeserializationError::Ok) return;

    StatusData s{};
    strlcpy(s.fileName,   doc["fileName"]   | "", sizeof(s.fileName));
    strlcpy(s.activeCue,  doc["activeCue"]  | "", sizeof(s.activeCue));
    strlcpy(s.pendingCue, doc["pendingCue"] | "", sizeof(s.pendingCue));
    s.blackout    = doc["blackout"]    | false;
    s.audioMuted  = doc["audioMuted"]  | false;
    s.videoOff    = doc["videoOff"]    | false;
    s.mediaPaused = doc["mediaPaused"] | false;
    s.ind1        = doc["ind1"]        | false;
    s.ind2        = doc["ind2"]        | false;
    s.sleeping    = doc["sleeping"]    | false;
    s.nextCue     = doc["nextCue"]     | 0;
    s.page        = doc["page"]        | 0;

    if (_cbStatus) _cbStatus(s);
}

bool ColorSourceAPI::_parseChannels(const String& json) {
    JsonDocument doc;
    if (deserializeJson(doc, json) != DeserializationError::Ok) return false;

    ChannelsData& cd = _channels;
    cd = {};
    JsonArray arr = doc["channels"].as<JsonArray>();
    for (JsonObject ch : arr) {
        int idx = ch["channel"] | -1;
        if (idx < 0 || idx >= MAX_CHANNELS) continue;
        cd.channels[idx].channel  = idx;
        cd.channels[idx].level    = ch["level"] | 0;
        cd.channels[idx].r        = ch["r"]     | 0;
        cd.channels[idx].g        = ch["g"]     | 0;
        cd.channels[idx].b        = ch["b"]     | 0;
        cd.channels[idx].selected = ch["selected"] | false;
        if (idx + 1 > cd.count) cd.count = idx + 1;
    }

    if (_cbChannels) _cbChannels(cd);
    return true;
}

void ColorSourceAPI::_parsePlaybacks(const String& json) {
    JsonDocument doc;
    if (deserializeJson(doc, json) != DeserializationError::Ok) return;

    PlaybacksData pd{};
    pd.playbackPage = doc["playbackPage"] | 1;
    JsonArray arr = doc["playbacks"].as<JsonArray>();
    int i = 0;
    for (JsonObject pb : arr) {
        if (i >= MAX_PLAYBACKS) break;
        pd.playbacks[i].level        = pb["level"]        | 0;
        pd.playbacks[i].contentFlags = pb["contentFlags"] | 0;
        strlcpy(pd.playbacks[i].text, pb["text"] | "", sizeof(pd.playbacks[i].text));
        i++;
    }
    pd.count = i;

    if (_cbPlaybacks) _cbPlaybacks(pd);
}

void ColorSourceAPI::_parseCueList(const String& json) {
    JsonDocument doc;
    if (deserializeJson(doc, json) != DeserializationError::Ok) return;

    // ~18 KB: zu groß für den Task-Stack (8 KB), deshalb PSRAM
    static CueListData& cl = *(CueListData*)ps_calloc(1, sizeof(CueListData));
    memset(&cl, 0, sizeof(cl));
    JsonArray arr = doc["steps"].as<JsonArray>();
    int i = 0;
    for (JsonObject step : arr) {
        if (i >= MAX_CUE_STEPS) break;
        strlcpy(cl.steps[i].cue,        step["cue"]        | "", sizeof(cl.steps[i].cue));
        strlcpy(cl.steps[i].text,       step["text"]       | "", sizeof(cl.steps[i].text));
        strlcpy(cl.steps[i].inTime,     step["inTime"]     | "", sizeof(cl.steps[i].inTime));
        strlcpy(cl.steps[i].outTime,    step["outTime"]    | "", sizeof(cl.steps[i].outTime));
        strlcpy(cl.steps[i].followTime, step["followTime"] | "", sizeof(cl.steps[i].followTime));
        i++;
    }
    cl.count = i;

    if (_cbCueList) _cbCueList(cl);
}

void ColorSourceAPI::_parsePatch(const String& json) {
    JsonDocument doc;
    if (deserializeJson(doc, json) != DeserializationError::Ok) return;

    // ~9 KB: zu groß für den Task-Stack (8 KB), deshalb PSRAM
    static PatchData& pd = *(PatchData*)ps_calloc(1, sizeof(PatchData));
    memset(&pd, 0, sizeof(pd));
    JsonArray arr = doc["devices"].as<JsonArray>();
    int i = 0;
    for (JsonObject dev : arr) {
        if (i >= MAX_DEVICES) break;
        pd.devices[i].channel   = dev["channel"]   | 0;
        pd.devices[i].dmx       = dev["dmx"]       | 0;
        pd.devices[i].space     = dev["space"]      | 1;
        pd.devices[i].footprint = dev["footprint"]  | 1;
        pd.devices[i].zone      = dev["zone"]       | 0;
        pd.devices[i].x         = dev["x"]          | 0.0f;
        pd.devices[i].y         = dev["y"]          | 0.0f;
        strlcpy(pd.devices[i].manufacturer, dev["manufacturer"] | "", sizeof(pd.devices[i].manufacturer));
        strlcpy(pd.devices[i].model,        dev["model"]        | "", sizeof(pd.devices[i].model));

        // Moving Light erkennen (für kontextsensitive Encoder-Steuerung)
        String model = String(pd.devices[i].model);
        model.toLowerCase();
        pd.devices[i].hasPanTilt = (pd.devices[i].footprint >= 8) &&
            (model.indexOf("moving") >= 0 || model.indexOf("beam") >= 0 ||
             model.indexOf("spot")   >= 0 || model.indexOf("wash") >= 0);
        i++;
    }
    pd.count = i;

    memset(_patched, 0, sizeof(_patched));
    for (int k = 0; k < pd.count; k++) {
        int ch = pd.devices[k].channel;
        if (ch >= 0 && ch < MAX_CHANNELS) _patched[ch] = true;
    }

    if (_cbPatch) _cbPatch(pd);
}
