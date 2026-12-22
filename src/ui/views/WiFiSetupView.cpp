#include "WiFiSetupView.h"
#include "../Theme.h"
#include "../../config/Config.h"
#include "../../network/WiFiSetup.h"
#include "MainLayout.h"
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// Scan-Ergebnisse: vom Scan-Task geschrieben, von lv_async_call (UITask) gelesen
static struct { char ssid[64]; int rssi; } s_nets[32];
static int s_netCount = 0;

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

    lv_label_set_text(self._statusLbl, "Verbinde...");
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
        lv_async_call([](void* p) {
            bool connected = (bool)(intptr_t)p;
            auto& self = WiFiSetupView::instance();
            if (connected) {
                lv_label_set_text(self._statusLbl, LV_SYMBOL_OK " Verbunden!");
                lv_obj_add_flag(self._pwdScreen, LV_OBJ_FLAG_HIDDEN);
                lv_timer_t* t = lv_timer_create([](lv_timer_t* t) {
                    MainLayout::instance().switchTab(TAB_CHANNELS);
                    lv_timer_delete(t);
                }, 2000, nullptr);
                (void)t;
            } else {
                lv_label_set_text(self._statusLbl, LV_SYMBOL_CLOSE " Verbindung fehlgeschlagen");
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

    lv_obj_t* hdr = lv_label_create(_root);
    lv_label_set_text(hdr, "WLAN-Einrichtung");
    lv_obj_add_style(hdr, style_label_heading(), 0);
    lv_obj_align(hdr, LV_ALIGN_TOP_LEFT, 0, 0);

    _statusLbl = lv_label_create(_root);
    lv_label_set_text(_statusLbl, "Bereit");
    lv_obj_set_style_text_color(_statusLbl, C_TEXT_DIM, 0);
    lv_obj_align(_statusLbl, LV_ALIGN_TOP_LEFT, 0, 28);

    lv_obj_t* btnScan = lv_button_create(_root);
    lv_obj_set_size(btnScan, 120, 34);
    lv_obj_align(btnScan, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_add_style(btnScan, style_btn(), 0);
    lv_obj_add_event_cb(btnScan, _scan_cb, LV_EVENT_CLICKED, nullptr);
    lv_label_set_text(lv_label_create(btnScan), LV_SYMBOL_REFRESH "  Scan");

    _list = lv_list_create(_root);
    lv_obj_set_size(_list, CONTENT_W - 16, CONTENT_H - 70);
    lv_obj_align(_list, LV_ALIGN_TOP_LEFT, 0, 62);
    lv_obj_set_style_bg_color(_list, C_SURFACE, 0);
    lv_obj_set_style_border_color(_list, C_BORDER, 0);
    lv_obj_set_style_border_width(_list, 1, 0);

    startScan();
}

void WiFiSetupView::startScan() {
    if (!_statusLbl || !_list) return;
    lv_label_set_text(_statusLbl, "Scanne...");
    _freeSsidCopies();
    lv_obj_clean(_list);

    // Scan im eigenen Task – UITask bleibt reaktionsfähig, und wir können
    // WiFi.disconnect() + vTaskDelay() vor dem Scan nutzen (Radio-Warmup)
    xTaskCreate([](void*) {
        WiFi.mode(WIFI_STA);
        WiFi.disconnect(false);
        vTaskDelay(pdMS_TO_TICKS(150));

        int n = WiFi.scanNetworks(false, false);  // synchron, im Hintergrund
        s_netCount = (n > 0) ? min(n, 32) : 0;
        for (int i = 0; i < s_netCount; i++) {
            strncpy(s_nets[i].ssid, WiFi.SSID(i).c_str(), sizeof(s_nets[i].ssid) - 1);
            s_nets[i].ssid[sizeof(s_nets[i].ssid) - 1] = '\0';
            s_nets[i].rssi = WiFi.RSSI(i);
        }
        WiFi.scanDelete();

        lv_async_call([](void*) {
            auto& self = WiFiSetupView::instance();
            if (s_netCount <= 0) {
                lv_label_set_text(self._statusLbl, "Keine Netzwerke gefunden");
                return;
            }
            lv_label_set_text_fmt(self._statusLbl, "%d Netzwerke gefunden", s_netCount);
            for (int i = 0; i < s_netCount; i++) {
                char buf[80];
                snprintf(buf, sizeof(buf), "%s  (%d dBm)", s_nets[i].ssid, s_nets[i].rssi);
                char* copy = (char*)malloc(strlen(s_nets[i].ssid) + 1);
                strcpy(copy, s_nets[i].ssid);
                self._ssidCopies[i] = copy;
                lv_obj_t* btn = lv_list_add_button(self._list, LV_SYMBOL_WIFI, buf);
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

        _pwdTitle = lv_label_create(_pwdScreen);
        lv_obj_add_style(_pwdTitle, style_label_heading(), 0);
        lv_obj_align(_pwdTitle, LV_ALIGN_TOP_LEFT, 0, 0);

        _taPwd = lv_textarea_create(_pwdScreen);
        lv_obj_set_size(_taPwd, 580, 44);
        lv_obj_align(_taPwd, LV_ALIGN_TOP_LEFT, 0, 36);
        lv_textarea_set_password_mode(_taPwd, true);
        lv_textarea_set_one_line(_taPwd, true);
        lv_textarea_set_placeholder_text(_taPwd, "Passwort eingeben...");

        // Verbinden-Button
        lv_obj_t* btnConn = lv_button_create(_pwdScreen);
        lv_obj_set_size(btnConn, 150, 44);
        lv_obj_align(btnConn, LV_ALIGN_TOP_RIGHT, 0, 36);
        lv_obj_set_style_bg_color(btnConn, C_GREEN_DIM, 0);
        lv_obj_set_style_border_color(btnConn, C_GREEN, 0);
        lv_obj_set_style_border_width(btnConn, 1, 0);
        lv_obj_set_style_radius(btnConn, 2, 0);
        lv_obj_add_event_cb(btnConn, _connect_cb, LV_EVENT_CLICKED, nullptr);
        lv_obj_t* connLbl = lv_label_create(btnConn);
        lv_label_set_text(connLbl, LV_SYMBOL_OK "  Verbinden");
        lv_obj_set_style_text_color(connLbl, C_GREEN, 0);
        lv_obj_center(connLbl);

        // Abbrechen-Button
        lv_obj_t* btnBack = lv_button_create(_pwdScreen);
        lv_obj_set_size(btnBack, 110, 44);
        lv_obj_align(btnBack, LV_ALIGN_TOP_LEFT, 0, 90);
        lv_obj_add_style(btnBack, style_btn(), 0);
        lv_obj_add_event_cb(btnBack, [](lv_event_t*) {
            lv_obj_add_flag(WiFiSetupView::instance()._pwdScreen, LV_OBJ_FLAG_HIDDEN);
        }, LV_EVENT_CLICKED, nullptr);
        lv_label_set_text(lv_label_create(btnBack), LV_SYMBOL_LEFT "  Zurück");

        _kbd = lv_keyboard_create(_pwdScreen);
        lv_obj_set_size(_kbd, 756, 210);
        lv_obj_align(_kbd, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_keyboard_set_textarea(_kbd, _taPwd);
    }

    // Titel und Passwort-Feld bei jedem Öffnen aktualisieren
    char title[80];
    snprintf(title, sizeof(title), "Passwort für: %s", ssid);
    lv_label_set_text(_pwdTitle, title);
    lv_textarea_set_text(_taPwd, "");

    lv_obj_remove_flag(_pwdScreen, LV_OBJ_FLAG_HIDDEN);
}
