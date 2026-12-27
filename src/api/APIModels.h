#pragma once
#include <Arduino.h>

// ═══════════════════════════════════════════════════════════════
//  APIModels.h  –  Datenstrukturen für ColorSource REST-API
//  Entspricht den JSON-Antworten der Konsole (1:1 gemappt)
// ═══════════════════════════════════════════════════════════════

#define MAX_CHANNELS    80
#define MAX_PLAYBACKS   10
#define MAX_CUE_STEPS   200
#define MAX_DEVICES     80

// ── Globaler Status (/cs/get/status) ─────────────────────────
struct StatusData {
    char     fileName[64];
    bool     blackout;
    bool     audioMuted;
    bool     videoOff;
    bool     mediaPaused;
    bool     ind1;
    bool     ind2;
    bool     sleeping;
    int      nextCue;       // Nummer, die der nächste gespeicherte Cue bekäme, ×10
    char     activeCue[16];
    char     pendingCue[16];
    int      page;
};

// ── Einzelner Kanal (/cs/get/channels) ───────────────────────
struct ChannelData {
    int     channel;        // 0-basiert
    int     level;          // 0–100 (Prozent)
    uint8_t r, g, b;        // RGB-Farbe (0–255)
    bool    selected;
};

// ── Alle Kanäle zusammen ─────────────────────────────────────
struct ChannelsData {
    ChannelData channels[MAX_CHANNELS];
    int         count;
};

// ── Einzelner Playback-Fader (/cs/get/playbacks) ─────────────
struct PlaybackData {
    int  level;             // 0–255 (Fader-Position)
    char text[24];
    bool used;              // belegt
};

// ── Alle Playbacks zusammen ──────────────────────────────────
struct PlaybacksData {
    PlaybackData playbacks[MAX_PLAYBACKS];
    int          playbackPage;
    int          count;
};

// ── Einzelner Cue-Schritt (/cs/get/cueList) ──────────────────
struct CueStep {
    char cue[12];
    char text[48];
    char inTime[10];
    char outTime[10];
    char followTime[10];
};

// ── Komplette Cue-Liste ──────────────────────────────────────
struct CueListData {
    CueStep steps[MAX_CUE_STEPS];
    int     count;
};

// ── Gepatchtes Gerät (/cs/get/patch) ─────────────────────────
struct PatchDevice {
    int  channel;           // 0-basiert
    char manufacturer[32];
    char model[48];
    int  dmx;               // DMX-Startadresse
    int  space;             // DMX-Universum (1–5)
    int  footprint;         // Anzahl DMX-Kanäle
    int  zone;
    float x, y;             // Position (0.0 - 1.0), x < 0: steht nicht im Bühnenplan
    bool hasPanTilt;        // true wenn Moving Light (footprint > 4 + model enthält "moving"/"pan")
};

// ── Patch-Übersicht ──────────────────────────────────────────
struct PatchData {
    PatchDevice devices[MAX_DEVICES];
    int         count;
    int         cols, rows; // Raster des Bühnenplans, 0 = freie Positionen
};

// ── Aktiver Tab (für kontextsensitives Polling) ──────────────
enum ActiveTab {
    TAB_CHANNELS  = 0,
    TAB_STAGE     = 1,
    TAB_PLAYBACKS = 2,
    TAB_CUES      = 3,
    TAB_PATCH     = 4,
    TAB_SETTINGS  = 5,
    TAB_WIFI      = 6,
};
