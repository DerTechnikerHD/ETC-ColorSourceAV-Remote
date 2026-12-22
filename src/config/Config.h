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
#define DEFAULT_BTN4 "cs/key/clearchannels"

// Verfügbare Button-Befehle (für Dropdown in SettingsView)
struct ButtonOption {
    const char* label;
    const char* cmd;
};

static const ButtonOption BUTTON_OPTIONS[] = {
    { "GO",             "cs/playback/go"         },
    { "Back",           "cs/playback/goback"      },
    { "Pause",          "cs/playback/pause"       },
    { "Blackout",       "cs/key/blackout"         },
    { "Audio Mute",     "cs/key/audiomute"        },
    { "Video Off",      "cs/key/videooff"         },
    { "Media Pause",    "cs/key/mediapause"       },
    { "Ind 1",          "cs/key/ind1"             },
    { "Ind 2",          "cs/key/ind2"             },
    { "Clear Channels", "cs/key/clearchannels"    },
    { "Clear All",      "cs/key/clearall"         },
    { "Snapshot",       "cs/key/recordsnapshot"   },
    { "Record Cue",     "cs/key/recordnextcue"    },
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
    String getBaseUrl() const {
        return "http://" + consoleIp + ":" + String(consolePort);
    }

    // Button-Mapping (API-Pfade)
    String btnCmd[4];

    // Encoder-Sensitivität (Divisor: 1 = jeder Schritt, 2 = jeder 2. Schritt)
    uint8_t encPanDiv;
    uint8_t encTiltDiv;

    // Erster Start (kein WiFi konfiguriert)?
    bool needsWifiSetup() const { return ssid.isEmpty(); }

private:
    Config() {}
    Preferences _prefs;
};
