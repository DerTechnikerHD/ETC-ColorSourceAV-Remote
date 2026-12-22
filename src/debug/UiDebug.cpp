#ifdef UI_DEBUG
#include "UiDebug.h"
#include "../ui/UIManager.h"
#include "../ui/BounceBuffer.h"
#include "../ui/views/MainLayout.h"
#include "../ui/views/SettingsView.h"

// Lauflängen-kodiertes Bild: "SHOT" + Folge aus (Anzahl u8, Farbe u16) + (0, 0)
static void _screenshot(void*) {
    static uint8_t out[768];
    const uint16_t* fb = ui_framebuffer();
    size_t n = 0;
    Serial.print("\nSHOT");
    for (int i = 0; i < 800 * 480; ) {
        uint16_t c = fb[i];
        int run = 1;
        while (run < 255 && i + run < 800 * 480 && fb[i + run] == c) run++;
        out[n++] = run; out[n++] = c & 0xFF; out[n++] = c >> 8;
        i += run;
        if (n == sizeof(out)) { Serial.write(out, n); n = 0; }
    }
    if (n) Serial.write(out, n);
    const uint8_t end[3] = {0, 0, 0};
    Serial.write(end, 3);
}

static void _switch_and_measure(void* p) {
    uint32_t t0 = millis();
    MainLayout::instance().switchTab((ActiveTab)(intptr_t)p);
    lv_refr_now(nullptr);
    uint32_t us; int rows;
    ui_flush_stats(us, rows);
    Serial.printf("[UiDebug] Tab %d: gesamt %u ms, Umschalten %u us fuer %d Zeilen, heap %u, stack %u\n",
        (int)(intptr_t)p, (unsigned)(millis() - t0), (unsigned)us, rows,
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)uxTaskGetStackHighWaterMark(nullptr));
}

// Tippen simulieren: oberstes klickbares Objekt an dieser Stelle
static void _tap(void* p) {
    lv_point_t pt = { (int32_t)((intptr_t)p / 1000), (int32_t)((intptr_t)p % 1000) };
    lv_obj_t* o = lv_indev_search_obj(lv_layer_top(), &pt);
    if (!o || o == lv_layer_top()) o = lv_indev_search_obj(lv_screen_active(), &pt);
    Serial.printf("[UiDebug] Tap %d,%d %s\n", (int)pt.x, (int)pt.y, o ? "trifft" : "ins Leere");
    if (o && lv_obj_check_type(o, &lv_dropdown_class)) lv_dropdown_open(o);
    else if (o) lv_obj_send_event(o, LV_EVENT_CLICKED, nullptr);
}

static volatile bool s_offline = false;

void ui_debug_poll() {
    static char cmd = 0;
    static int digits = 0, value = 0;
    while (Serial.available()) {
        char c = Serial.read();
        if (c == 'c' || c == 'h' || c == 'r') { cmd = c; digits = value = 0; continue; }
        if ((cmd == 'c' || cmd == 'h' || cmd == 'r') && c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
            if (++digits == 6) {
                if (cmd == 'c') ui_post(_tap, (void*)(intptr_t)value);
                else ui_debug_storm(value / 1000, value % 1000, 6000, cmd == 'r');
                cmd = 0;
            }
            continue;
        }
        if (c == 'u') {
            BounceStats st = bounce_stats();
            Serial.printf("[UiDebug] %u Bilder, %u mit Datenluecke (Rest max %u), %u Fuellungen, %u verspaetet, %u abgelehnt, %u zu langsam, Mittel %u us, max %u us, heap %u\n",
                (unsigned)st.frames, (unsigned)st.starved, (unsigned)st.worst, (unsigned)st.fills, (unsigned)st.late,
                (unsigned)st.failed, (unsigned)st.tooSlow, (unsigned)(st.fills ? st.sumFillUs / st.fills : 0), (unsigned)st.maxFillUs, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
        }
        else if (c == 'v') ui_post([](void*) { ui_debug_report(); });
        else if (c == 'o') { s_offline = !s_offline; Serial.printf("[UiDebug] Konsole %s\n", s_offline ? "weg" : "da"); }
        else if (c == 's') ui_post(_screenshot);
        else if (c == 't' || c == 'p') cmd = c;
        else if (c >= '0' && c <= '6' && cmd) {
            intptr_t v = c - '0';
            if (cmd == 't') ui_post(_switch_and_measure, (void*)v);
            else ui_post([](void* p) { SettingsView::instance().showPage((int)(intptr_t)p); }, (void*)v);
            cmd = 0;
        }
    }
}

bool demo_response(const char* path, String& out) {
    static const char* MODELS[] = { "ColorSource Spot", "ColorSource PAR", "ColorSource Linear", "Beam 230" };
    out = "";
    if (s_offline) return false;
    char b[256];
    if (strstr(path, "get/status")) {
        out = "{\"fileName\":\"Frühlingskonzert Weißensee\",\"activeCue\":\"3\",\"pendingCue\":\"4\","
              "\"blackout\":false,\"audioMuted\":true,\"videoOff\":false,\"mediaPaused\":false}";
    } else if (strstr(path, "get/channels")) {
        out = "{\"channels\":[";
        for (int i = 0; i < 24; i++) {
            int lvl = i == 0 ? (millis() / 100) % 101 : (i * 37) % 101;
            if (i % 6 == 5) lvl = 0;
            snprintf(b, sizeof(b), "%s{\"channel\":%d,\"level\":%d,\"r\":%d,\"g\":%d,\"b\":%d,\"selected\":%s}",
                i ? "," : "", i, lvl, (i * 90) % 256, (i * 50) % 256, (i * 140) % 256, (i == 2 || i == 3) ? "true" : "false");
            out += b;
        }
        out += "]}";
    } else if (strstr(path, "get/patch")) {
        out = "{\"devices\":[";
        for (int i = 0; i < 24; i++) {
            snprintf(b, sizeof(b), "%s{\"channel\":%d,\"dmx\":%d,\"space\":1,\"footprint\":%d,\"x\":%.2f,\"y\":%.2f,"
                "\"manufacturer\":\"ETC\",\"model\":\"%s\"}",
                i ? "," : "", i, 1 + i * 10, 5 + i % 4, 0.05f + (i % 8) * 0.128f, 0.1f + (i / 8) * 0.38f, MODELS[i % 4]);
            out += b;
        }
        out += "]}";
    } else if (strstr(path, "get/playbacks")) {
        out = "{\"playbackPage\":1,\"playbacks\":[";
        for (int i = 0; i < 10; i++) {
            snprintf(b, sizeof(b), "%s{\"level\":%d,\"contentFlags\":%d,\"text\":\"%s\"}",
                i ? "," : "", (i * 60) % 256, i < 8 ? 1 : 0, i % 2 ? "Bühne warm" : "Publikum");
            out += b;
        }
        out += "]}";
    } else if (strstr(path, "get/cueList")) {
        out = "{\"steps\":[";
        for (int i = 0; i < 120; i++) {
            snprintf(b, sizeof(b), "%s{\"cue\":\"%d\",\"text\":\"Szene %d – Übergang\",\"inTime\":\"3.0\",\"outTime\":\"2.5\",\"followTime\":\"\"}",
                i ? "," : "", i + 1, i + 1);
            out += b;
        }
        out += "]}";
    } else {
        Serial.printf("[UiDebug] Befehl: %s\n", path);
    }
    return true;
}
#endif
