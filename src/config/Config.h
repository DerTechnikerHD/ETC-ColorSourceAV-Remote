#pragma once
#include <Arduino.h>
#include <Preferences.h>

// ═══════════════════════════════════════════════════════════════
//  Config.h  –  NVS-Wrapper für persistente Einstellungen
//  Speichert: WiFi-Credentials, Konsolen-IP, Button-Mapping,
//             Encoder-Sensitivität
// ═══════════════════════════════════════════════════════════════

#define NVS_NAMESPACE "tifetc"

// Standard-Belegung der 4 Buttons
#define DEFAULT_BTN1 "cs/playback/go"
#define DEFAULT_BTN2 "cs/playback/goback"
#define DEFAULT_BTN3 "cs/key/blackout"
// Nicht clearchannels: das löscht die aktiven Kanäle, also das Licht
#define DEFAULT_BTN4 "cs/key/clearselection"

// Verfügbare Button-Befehle (für Dropdown in SettingsView)
struct ButtonOption {
    const char* label;
    const char* cmd;
};

static const ButtonOption BUTTON_OPTIONS[] = {
    { "GO",             "cs/playback/go"         },
    { "Zurück",           "cs/playback/goback"      },
    { "Pause",          "cs/playback/pause"       },
    { "Blackout",       "cs/key/blackout"         },
    { "Ton aus",        "cs/key/audiomute"        },
    { "Video aus",      "cs/key/videooff"         },
    { "Medien-Pause",   "cs/key/mediapause"       },
    { "Ind 1",          "cs/key/ind1"             },
    { "Ind 2",          "cs/key/ind2"             },
    { "Kanalauswahl löschen", "cs/key/clearselection"   },
    { "Alles löschen",     "cs/key/clearall"         },
    { "Snapshot speichern",      "cs/key/recordsnapshot"   },
    { "Cue speichern",    "cs/key/recordnextcue"    },
};
static const int BUTTON_OPTIONS_COUNT = sizeof(BUTTON_OPTIONS) / sizeof(BUTTON_OPTIONS[0]);


class Config {
public:
    // Singleton
    static Config& instance() {
        static Config inst;
        return inst;
    }

    void begin();
    void save();

    // WiFi
    String ssid;
    String wifiPass;

    // Konsole
    String consoleIp;
    uint16_t consolePort;
    // Leere IP → "http://:8080"; ColorSourceAPI fragt dann nichts an
    String getBaseUrl() const {
        return "http://" + consoleIp + ":" + String(consolePort);
    }

    // Button-Mapping (API-Pfade)
    String btnCmd[4];

    // Encoder-Sensitivität (Divisor: 1 = jeder Schritt, 2 = jeder 2. Schritt)
    uint8_t encPanDiv;
    uint8_t encTiltDiv;

    // Was der Fader steuert, siehe FaderMode in hardware/FaderTarget.h
    uint8_t faderMode;

    // Sprache der Oberfläche, umschalten nur mit lang_set() (ui/Lang.h)
    bool english;

    // Erster Start (kein WiFi konfiguriert)?
    bool needsWifiSetup() const { return ssid.isEmpty(); }

private:
    Config() {}
    Preferences _prefs;
};
