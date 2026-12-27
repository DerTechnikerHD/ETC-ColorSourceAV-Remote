#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include "APIModels.h"

// ═══════════════════════════════════════════════════════════════
//  ColorSourceAPI.h  –  HTTP-Kommunikation mit ColorSource AV
//
//  Läuft auf Core 0. Pollt Status alle 300ms, View-Daten 150ms.
//  Steuerbefehle werden über eine Thread-sichere Queue gesendet.
//
//  UI-Thread liest Daten über Mutex-geschützte Getter.
// ═══════════════════════════════════════════════════════════════

#define CMD_QUEUE_DEPTH  16
#define CMD_MAX_LEN     128

// Callback-Typen für UI-Updates (werden auf Core 1 aufgerufen)
typedef void (*StatusCallback)(const StatusData&);
typedef void (*ChannelsCallback)(const ChannelsData&);
typedef void (*PlaybacksCallback)(const PlaybacksData&);
typedef void (*CueListCallback)(const CueListData&);
typedef void (*PatchCallback)(const PatchData&);
typedef void (*ConnectionCallback)(bool connected);

class ColorSourceAPI {
public:
    static ColorSourceAPI& instance() {
        static ColorSourceAPI inst;
        return inst;
    }

    void begin(const String& baseUrl);
    void setBaseUrl(const String& url);

    // Steuerbefehle (thread-sicher, von beliebigem Task aufrufbar),
    // auch CMD_CHANNEL_PREV und CMD_CHANNEL_NEXT
    void sendCmd(const char* path);
    void sendCmdFmt(const char* fmt, ...);  // printf-style
    // Für Regler: nur der neueste Wert zählt, ältere werden überschrieben.
    // Die Warteschlange würde beim Schieben volllaufen und den Endwert verlieren.
    void sendLatestFmt(const char* fmt, ...);

    // Aktiven Tab setzen → bestimmt welche Daten gepollt werden
    void setActiveTab(ActiveTab tab);

    // Callbacks registrieren (werden aus API-Task aufgerufen → kein UI-Block)
    void onStatus(StatusCallback cb)       { _cbStatus = cb; }
    void onChannels(ChannelsCallback cb)   { _cbChannels = cb; }
    void onPlaybacks(PlaybacksCallback cb) { _cbPlaybacks = cb; }
    void onCueList(CueListCallback cb)     { _cbCueList = cb; }
    void onPatch(PatchCallback cb)         { _cbPatch = cb; }
    void onConnection(ConnectionCallback cb) { _cbConn = cb; }

    // Sofortiger Patch-Refresh (nach Reconnect)
    void requestPatchRefresh() { _patchDirty = true; }

    bool isConnected() const { return _connected; }

    // API-Task (läuft dauerhaft auf Core 0)
    static void apiTaskEntry(void* param);

private:
    ColorSourceAPI() {}

    void _runTask();
    bool _httpGet(const char* path, String& response);
    void _parseStatus(const String& json);
    bool _parseChannels(const String& json);
    void _parsePlaybacks(const String& json);
    void _parseCueList(const String& json);
    bool _parsePatch(const String& json);
    void _drainCmdQueue();
    void _stepChannel(int dir);
    void _pollForFader();

    String      _baseUrl;
    ActiveTab   _activeTab = TAB_CHANNELS;
    volatile bool _connected = false;
    volatile bool _probe     = false;   // neue Adresse: Ergebnis in jedem Fall melden
    bool        _patchDirty = true;

    ChannelsData _channels{};                 // letzte Antwort
    bool        _level255 = false;            // Pegel kommen als 0–255 statt 0–100
    bool        _patched[MAX_CHANNELS] = {};  // belegte Kanäle, alle false = unbekannt

    char        _latest[CMD_MAX_LEN] = "";   // leer = nichts zu senden

    QueueHandle_t   _cmdQueue  = nullptr;
    SemaphoreHandle_t _mutex   = nullptr;

    StatusCallback    _cbStatus    = nullptr;
    ChannelsCallback  _cbChannels  = nullptr;
    PlaybacksCallback _cbPlaybacks = nullptr;
    CueListCallback   _cbCueList   = nullptr;
    PatchCallback     _cbPatch     = nullptr;
    ConnectionCallback _cbConn     = nullptr;
};
