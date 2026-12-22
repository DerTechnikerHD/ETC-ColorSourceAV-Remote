#include <Arduino.h>
#include "config/Config.h"
#include "config/HardwareConfig.h"
#include "api/ColorSourceAPI.h"
#include "hardware/Encoders.h"
#include "hardware/Fader.h"
#include "hardware/Buttons.h"
#include "ui/UIManager.h"
#include "ui/views/MainLayout.h"
#include "ui/views/ChannelsView.h"
#include "ui/views/StageView.h"
#include "ui/views/PlaybacksView.h"
#include "ui/views/CuesView.h"
#include "ui/views/PatchView.h"
#include "network/WiFiSetup.h"

// ── Statische Puffer für letzten Status (thread-sicher über Kopie) ──
static StatusData   g_lastStatus{};
static CueListData  g_lastCueList{};

// ── API-Callbacks (werden aus Core-0-Task aufgerufen) ─────────
// ACHTUNG: LVGL-Objekte dürfen hier NICHT direkt angefasst werden
// → Daten kopieren, UI-Update via lv_async_call

static void onStatus(const StatusData& s) {
    g_lastStatus = s;
    lv_async_call([](void*) {
        MainLayout::instance().updateStatus(g_lastStatus);
        CuesView::instance().update({}, g_lastStatus);  // Status-Teil updaten
    }, nullptr);
}

static void onChannels(const ChannelsData& d) {
    static ChannelsData buf;
    buf = d;
    lv_async_call([](void*) {
        ChannelsView::instance().update(buf);
        StageView::instance().update(buf);
    }, nullptr);
}

static void onPlaybacks(const PlaybacksData& d) {
    static PlaybacksData buf;
    buf = d;
    lv_async_call([](void*) {
        PlaybacksView::instance().update(buf);
    }, nullptr);
}

static void onCueList(const CueListData& d) {
    g_lastCueList = d;
    lv_async_call([](void*) {
        CuesView::instance().update(g_lastCueList, g_lastStatus);
    }, nullptr);
}

static void onPatch(const PatchData& d) {
    static PatchData buf;
    buf = d;
    lv_async_call([](void*) {
        ChannelsView::instance().updatePatch(buf);
        PatchView::instance().update(buf);
        StageView::instance().updatePatch(buf);
    }, nullptr);
}

static void onConnection(bool connected) {
    lv_async_call([](void* p) {
        MainLayout::instance().setConnectionState((bool)(intptr_t)p);
        if ((bool)(intptr_t)p) {
            ColorSourceAPI::instance().requestPatchRefresh();
        }
    }, (void*)(intptr_t)connected);
}

// ── Hardware-Input-Task ───────────────────────────────────────

static void hwInputTask(void*) {
    for (;;) {
        Encoders::instance().update();
        Fader::instance().update();
        Buttons::instance().update();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// ── Encoder-Callbacks ────────────────────────────────────────
//  Kontextsensitiv: Pan/Tilt nur wenn Moving Lights ausgewählt sind
//  (In dieser Version immer aktiv – Erweiterung in Phase 5)

static void onPanDelta(int delta) {
    ColorSourceAPI::instance().sendCmdFmt("cs/param/pan/wheel/%+d", delta);
}

static void onTiltDelta(int delta) {
    ColorSourceAPI::instance().sendCmdFmt("cs/param/tilt/wheel/%+d", delta);
}

// ── Fader-Callback ────────────────────────────────────────────
//  Kontext: aktiver Tab und ausgewählter Playback-Fader

static void onFaderLevel(int level) {
    ActiveTab tab = MainLayout::instance().activeTab();
    if (tab == TAB_PLAYBACKS) {
        // Physischer Fader → ausgewählter Playback-Fader
        int selIdx = PlaybacksView::instance().selectedFader();
        PlaybacksView::instance().setFaderLevel(selIdx, level);
        // Konsole hat keinen direkten Fader-Set-Befehl per HTTP
        // → Level kann nicht direkt zur Konsole gesendet werden (API-Einschränkung)
    } else if (tab == TAB_CHANNELS) {
        // In Kanal-Ansicht: Level der ausgewählten Kanäle setzen
        ColorSourceAPI::instance().sendCmdFmt("cs/chan/at/%d", level);
    }
}

// ── Button-Callback ───────────────────────────────────────────

static void onButtonPress(int idx) {
    if (idx < 0 || idx >= 4) return;
    const String& cmd = Config::instance().btnCmd[idx];
    if (cmd.length() > 0) {
        ColorSourceAPI::instance().sendCmd(cmd.c_str());
    }
}

static void onButtonLongPress(int idx) {
    // Long-Press auf Button 4 (idx=3) → Einstellungen öffnen
    if (idx == 3) {
        lv_async_call([](void*) {
            MainLayout::instance().switchTab(TAB_SETTINGS);
        }, nullptr);
    }
}

// ═══════════════════════════════════════════════════════════════
//  SETUP
// ═══════════════════════════════════════════════════════════════

void setup() {
    Serial.begin(115200);
    Serial.println("\n=== TIF ETC Controller ===");

    // Konfiguration aus NVS laden
    Config::instance().begin();
    Serial.printf("Konsole: %s\n", Config::instance().getBaseUrl().c_str());

    // WiFi verbinden (blockiert max. 10s)
    WiFiSetup::instance().begin();
    if (WiFiSetup::instance().isConnected()) {
        Serial.printf("WiFi verbunden: %s\n",
            WiFiSetup::instance().ipAddress().c_str());
    } else {
        Serial.println("WiFi nicht verbunden – bitte in Einstellungen konfigurieren");
    }

    // Hardware initialisieren
    Encoders::instance().begin();
    Encoders::instance().setPanDiv(Config::instance().encPanDiv);
    Encoders::instance().setTiltDiv(Config::instance().encTiltDiv);
    Encoders::instance().onPan(onPanDelta);
    Encoders::instance().onTilt(onTiltDelta);

    Fader::instance().begin();
    Fader::instance().onChange(onFaderLevel);

    Buttons::instance().begin();
    Buttons::instance().onPress(onButtonPress);
    Buttons::instance().onLongPress(onButtonLongPress);

    // API-Callbacks registrieren
    ColorSourceAPI::instance().onStatus(onStatus);
    ColorSourceAPI::instance().onChannels(onChannels);
    ColorSourceAPI::instance().onPlaybacks(onPlaybacks);
    ColorSourceAPI::instance().onCueList(onCueList);
    ColorSourceAPI::instance().onPatch(onPatch);
    ColorSourceAPI::instance().onConnection(onConnection);

    // UI initialisieren (startet UI-Task auf Core 1)
    UIManager::instance().begin();

    // API starten (startet API-Task auf Core 0) – nach UI!
    ColorSourceAPI::instance().begin(Config::instance().getBaseUrl());

    // Hardware-Input-Task (Core 0)
    xTaskCreatePinnedToCore(
        hwInputTask, "HWInput",
        4096, nullptr,
        4, nullptr, 0
    );

    // WiFi-Setup anzeigen wenn nötig
    if (Config::instance().needsWifiSetup()) {
        lv_async_call([](void*) {
            MainLayout::instance().switchTab(TAB_WIFI);
        }, nullptr);
    }

    Serial.println("Setup abgeschlossen.");
}

// ═══════════════════════════════════════════════════════════════
//  LOOP  –  Reconnect-Watchdog
// ═══════════════════════════════════════════════════════════════

void loop() {
    WiFiSetup::instance().reconnectIfNeeded();
    delay(5000);
}
