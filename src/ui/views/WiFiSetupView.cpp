#include "WiFiSetupView.h"
#include "../Theme.h"
#include "../Lang.h"
#include "../UIManager.h"
#include "../../config/Config.h"
#include "../../network/WiFiSetup.h"
#include "MainLayout.h"
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// Scan-Ergebnisse: vom Scan-Task geschrieben, per ui_post vom UITask gelesen
static struct { char ssid[64]; int rssi; } s_nets[32];
static int s_netCount = 0;
static volatile bool s_scanning = false;

void WiFiSetupView::_freeSsidCopies() {
    for (int i = 0; i < 32; i++) {
        if (_ssidCopies[i]) { free(_ssidCopies[i]); _ssidCopies[i] = nullptr; }
    }
}

void WiFiSetupView::_scan_cb(lv_event_t*) {
    WiFiSetupView::instance().startScan();
}

void WiFiSetupView::_network_cb(lv_event_t* e) {
    const char* ssid = (const char*)lv_event_get_user_data(e);
    WiFiSetupView::instance()._showPasswordScreen(ssid);
}

void WiFiSetupView::_connect_cb(lv_event_t*) {
    auto& self = WiFiSetupView::instance();
    const char* pwd = lv_textarea_get_text(self._taPwd);

    lv_label_set_text(self._statusLbl, T("Verbinde …"));
    lv_label_set_text(self._pwdStatus, T("Verbinde …"));
    Config::instance().ssid     = self._selSsid;
    Config::instance().wifiPass = pwd;
    Config::instance().save();

    // Puffer für den Task (statisch – nur ein Connect läuft gleichzeitig)
    static char ssidBuf[64];
    static char pwdBuf[64];
    strncpy(ssidBuf, self._selSsid, sizeof(ssidBuf) - 1);
    ssidBuf[sizeof(ssidBuf) - 1] = '\0';
    strncpy(pwdBuf, pwd, sizeof(pwdBuf) - 1);
    pwdBuf[sizeof(pwdBuf) - 1] = '\0';

    // Verbindungsversuch in eigenem Task – UITask bleibt reaktionsfähig
    xTaskCreate([](void*) {
        WiFi.disconnect(false);
        WiFi.begin(ssidBuf, pwdBuf);
        unsigned long start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
            vTaskDelay(pdMS_TO_TICKS(200));
        }
        bool ok = (WiFi.status() == WL_CONNECTED);
        ui_post([](void* p) {
            bool connected = (bool)(intptr_t)p;
            auto& self = WiFiSetupView::instance();
            if (connected) {
                lv_label_set_text(self._statusLbl, T(LV_SYMBOL_OK " Verbunden!"));
                lv_obj_add_flag(self._pwdScreen, LV_OBJ_FLAG_HIDDEN);
                lv_timer_t* t = lv_timer_create([](lv_timer_t* t) {
                    MainLayout::instance().switchTab(TAB_CHANNELS);
                    lv_timer_delete(t);
                }, 2000, nullptr);
                (void)t;
            } else {
                lv_label_set_text(self._statusLbl, T("Keine Verbindung. Passwort prüfen."));
                lv_label_set_text(self._pwdStatus, T("Keine Verbindung. Passwort prüfen."));
            }
        }, (void*)(intptr_t)ok);
        vTaskDelete(nullptr);
    }, "wifi_conn", 4096, nullptr, 2, nullptr);
}

void WiFiSetupView::init(lv_obj_t* parent) {
    _root = lv_obj_create(parent);
    lv_obj_set_size(_root, CONTENT_W, CONTENT_H);
    lv_obj_set_pos(_root, 0, 0);
    lv_obj_set_style_bg_color(_root, C_BG, 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 8, 0);
    lv_obj_set_style_radius(_root, 0, 0);

    lv_obj_align(ui_button(_root, LV_SYMBOL_LEFT "  Zurück", 130, TOUCH_H, [](lv_event_t*) {
        MainLayout::instance().switchTab(TAB_SETTINGS);
    }), LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_align(ui_label(_root, "WLAN wählen", &font_l, C_TEXT), LV_ALIGN_TOP_LEFT, 150, 0);
    _statusLbl = ui_label(_root, "Bereit", &font_m, C_TEXT_DIM);
    lv_obj_align(_statusLbl, LV_ALIGN_TOP_LEFT, 150, 28);
    lv_obj_align(ui_button(_root, LV_SYMBOL_REFRESH "  Neu suchen", 170, TOUCH_H, _scan_cb), LV_ALIGN_TOP_RIGHT, 0, 0);

    _list = lv_list_create(_root);
    lv_obj_set_size(_list, CONTENT_W - 16, CONTENT_H - 74);
    lv_obj_align(_list, LV_ALIGN_TOP_LEFT, 0, 58);
    lv_obj_set_style_bg_color(_list, C_SURFACE, 0);
    lv_obj_set_style_border_color(_list, C_BORDER, 0);
    lv_obj_set_style_border_width(_list, 1, 0);

}

void WiFiSetupView::startScan() {
    if (!_statusLbl || !_list || s_scanning) return;
    s_scanning = true;
    lv_label_set_text(_statusLbl, T("Suche Netzwerke …"));
    _freeSsidCopies();
    lv_obj_clean(_list);

    // Scan im eigenen Task – UITask bleibt reaktionsfähig, und wir können
    // WiFi.disconnect() + vTaskDelay() vor dem Scan nutzen (Radio-Warmup)
    xTaskCreate([](void*) {
        WiFi.mode(WIFI_STA);
        // Bestehende Verbindung behalten; nur ein laufender Verbindungsversuch
        // blockiert den Scan und wird abgebrochen.
        if (WiFi.status() != WL_CONNECTED) {
            WiFi.disconnect(false);
            vTaskDelay(pdMS_TO_TICKS(150));
        }

        int n = WiFi.scanNetworks(false, false);  // synchron, im Hintergrund
        // Nach Signalstärke sortiert: vom selben Netz (Mesh/Repeater) bleibt der stärkste
        int count = 0;
        for (int i = 0; i < n && count < 32; i++) {
            String ssid = WiFi.SSID(i);
            bool known = ssid.isEmpty();
            for (int k = 0; k < count && !known; k++) known = ssid == s_nets[k].ssid;
            if (known) continue;
            strlcpy(s_nets[count].ssid, ssid.c_str(), sizeof(s_nets[count].ssid));
            s_nets[count].rssi = WiFi.RSSI(i);
            count++;
        }
        s_netCount = count;
        WiFi.scanDelete();

        ui_post([](void*) {
            auto& self = WiFiSetupView::instance();
            s_scanning = false;
            if (s_netCount <= 0) {
                lv_label_set_text(self._statusLbl, T("Keine Netzwerke gefunden"));
                return;
            }
            lv_label_set_text_fmt(self._statusLbl, T("%d Netzwerke gefunden"), s_netCount);
            for (int i = 0; i < s_netCount; i++) {
                char buf[80];
                snprintf(buf, sizeof(buf), "%s   (%s)", s_nets[i].ssid,
                    T(s_nets[i].rssi > -60 ? "stark" : s_nets[i].rssi > -75 ? "mittel" : "schwach"));
                char* copy = (char*)malloc(strlen(s_nets[i].ssid) + 1);
                strcpy(copy, s_nets[i].ssid);
                self._ssidCopies[i] = copy;
                lv_obj_t* btn = lv_list_add_button(self._list, LV_SYMBOL_WIFI, buf);
                lv_obj_set_height(btn, TOUCH_H + 4);
                lv_obj_set_style_bg_color(btn, C_SURFACE, 0);
                lv_obj_set_style_text_color(btn, C_TEXT, 0);
                lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
                lv_obj_add_event_cb(btn, _network_cb, LV_EVENT_CLICKED, copy);
            }
        }, nullptr);

        vTaskDelete(nullptr);
    }, "wifi_scan", 4096, nullptr, 2, nullptr);
}

void WiFiSetupView::_showPasswordScreen(const char* ssid) {
    strncpy(_selSsid, ssid, sizeof(_selSsid) - 1);
    _selSsid[sizeof(_selSsid) - 1] = '\0';

    if (!_pwdScreen) {
        // Modal-Overlay auf lv_layer_top() – deckt die gesamte UI ab
        _pwdScreen = lv_obj_create(lv_layer_top());
        lv_obj_set_size(_pwdScreen, 780, 460);
        lv_obj_align(_pwdScreen, LV_ALIGN_CENTER, 0, 0);
        lv_obj_add_style(_pwdScreen, style_surface(), 0);
        lv_obj_set_style_pad_all(_pwdScreen, 12, 0);
        lv_obj_remove_flag(_pwdScreen, LV_OBJ_FLAG_SCROLLABLE);

        _pwdTitle = lv_label_create(_pwdScreen);
        lv_obj_add_style(_pwdTitle, style_label_heading(), 0);
        lv_obj_align(_pwdTitle, LV_ALIGN_TOP_LEFT, 0, 0);

        _taPwd = lv_textarea_create(_pwdScreen);
        lv_obj_set_size(_taPwd, 580, 44);
        lv_obj_align(_taPwd, LV_ALIGN_TOP_LEFT, 0, 36);
        lv_textarea_set_password_mode(_taPwd, true);
        lv_textarea_set_one_line(_taPwd, true);

        lv_obj_align(ui_button(_pwdScreen, "Verbinden", 150, TOUCH_H, _connect_cb, nullptr, BTN_PRIMARY), LV_ALIGN_TOP_RIGHT, 0, 36);
        lv_obj_align(ui_button(_pwdScreen, LV_SYMBOL_LEFT "  Zurück", 130, TOUCH_H, [](lv_event_t*) {
            lv_obj_add_flag(WiFiSetupView::instance()._pwdScreen, LV_OBJ_FLAG_HIDDEN);
        }), LV_ALIGN_TOP_LEFT, 0, 94);
        _pwdStatus = ui_label(_pwdScreen, "", &font_m, C_TEXT_DIM);
        lv_obj_align(_pwdStatus, LV_ALIGN_TOP_LEFT, 150, 108);

        _kbd = lv_keyboard_create(_pwdScreen);
        lv_obj_set_size(_kbd, 754, 270);
        lv_obj_align(_kbd, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_keyboard_set_textarea(_kbd, _taPwd);
    }

    // Titel und Passwort-Feld bei jedem Öffnen aktualisieren
    char title[80];
    snprintf(title, sizeof(title), T("Passwort für: %s"), ssid);
    lv_label_set_text(_pwdTitle, title);
    lv_textarea_set_placeholder_text(_taPwd, T("Passwort"));
    lv_textarea_set_text(_taPwd, "");
    lv_label_set_text(_pwdStatus, "");

    lv_obj_remove_flag(_pwdScreen, LV_OBJ_FLAG_HIDDEN);
}
