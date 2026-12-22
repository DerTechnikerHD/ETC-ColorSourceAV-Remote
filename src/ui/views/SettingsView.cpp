#include "SettingsView.h"
#include "../Theme.h"
#include "../../config/Config.h"
#include "../../api/ColorSourceAPI.h"
#include "../../hardware/Encoders.h"
#include "WiFiSetupView.h"
#include "MainLayout.h"

// Dropdown-Optionen für Button-Belegung
static String _buildDropdownOptions() {
    String opts;
    for (int i = 0; i < BUTTON_OPTIONS_COUNT; i++) {
        if (i > 0) opts += "\n";
        opts += BUTTON_OPTIONS[i].label;
    }
    return opts;
}

static void _test_cb(lv_event_t* e) {
    lv_obj_t* lblTest = (lv_obj_t*)lv_event_get_user_data(e);
    lv_label_set_text(lblTest, "Teste...");
    lv_obj_set_style_text_color(lblTest, C_TEXT_DIM, 0);
    // Async: Status-Abfrage direkt – Ergebnis kommt beim nächsten Poll
    ColorSourceAPI::instance().sendCmd("/cs/get/status");
    lv_label_set_text(lblTest, LV_SYMBOL_OK " Gesendet");
    lv_obj_set_style_text_color(lblTest, C_GREEN, 0);
}

static void _save_cb(lv_event_t*) {
    SettingsView& self = SettingsView::instance();
    Config::instance().consoleIp   = lv_textarea_get_text(self.taIp());
    Config::instance().consolePort = atoi(lv_textarea_get_text(self.taPort()));
    Config::instance().save();
    ColorSourceAPI::instance().setBaseUrl(Config::instance().getBaseUrl());
    ColorSourceAPI::instance().requestPatchRefresh();
}

static void _wifi_cb(lv_event_t*) {
    MainLayout::instance().switchTab(TAB_WIFI);
}

static void _ta_event_cb(lv_event_t* e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t* ta = lv_event_get_target_obj(e);
    lv_obj_t* kb = (lv_obj_t*)lv_event_get_user_data(e);

    if (code == LV_EVENT_FOCUSED || code == LV_EVENT_CLICKED) {
        lv_keyboard_set_textarea(kb, ta);
        lv_obj_remove_flag(kb, LV_OBJ_FLAG_HIDDEN);
        
        // Wenn Port ausgewählt, Zahlenblock zeigen
        if (ta == SettingsView::instance().taPort()) {
            lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_NUMBER);
        } else {
            lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_TEXT_LOWER);
        }
    } else if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL || code == LV_EVENT_DEFOCUSED) {
        lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
        lv_indev_reset(nullptr, ta); // Fokus verlieren
    }
}

void SettingsView::init(lv_obj_t* parent) {
    _root = lv_obj_create(parent);
    lv_obj_set_size(_root, CONTENT_W, CONTENT_H);
    lv_obj_set_pos(_root, 0, 0);
    lv_obj_set_style_bg_color(_root, C_BG, 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 8, 0);

    // Tastatur auf lv_layer_top() – volle Bildschirmbreite, kein Clipping durch _root
    _kb = lv_keyboard_create(lv_layer_top());
    lv_obj_set_size(_kb, 800, 210);
    lv_obj_align(_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(_kb, C_SURFACE2, 0);
    lv_obj_set_style_text_color(_kb, C_TEXT, 0);

    _buildConsoleSection(_root, 0);
    _buildButtonSection(_root, 100);
    _buildEncoderSection(_root, 230);

    // Speichern-Button
    lv_obj_t* btnSave = lv_button_create(_root);
    lv_obj_set_size(btnSave, 160, 36);
    lv_obj_set_pos(btnSave, 8, CONTENT_H - 50);
    lv_obj_set_style_bg_color(btnSave, C_GREEN, 0);
    lv_obj_add_event_cb(btnSave, _save_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t* saveLbl = lv_label_create(btnSave);
    lv_label_set_text(saveLbl, LV_SYMBOL_SAVE "  Speichern");
    lv_obj_set_style_text_color(saveLbl, C_TEXT, 0);
    lv_obj_center(saveLbl);

    // WiFi-Button
    lv_obj_t* btnWifi = lv_button_create(_root);
    lv_obj_set_size(btnWifi, 200, 36);
    lv_obj_set_pos(btnWifi, 180, CONTENT_H - 50);
    lv_obj_add_style(btnWifi, style_btn(), 0);
    lv_obj_add_event_cb(btnWifi, _wifi_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t* wifiLbl = lv_label_create(btnWifi);
    lv_label_set_text(wifiLbl, LV_SYMBOL_WIFI "  WiFi neu einrichten");
    lv_obj_center(wifiLbl);
}

void SettingsView::_buildConsoleSection(lv_obj_t* parent, int y) {
    lv_obj_t* box = lv_obj_create(parent);
    lv_obj_set_size(box, CONTENT_W - 16, 88);
    lv_obj_set_pos(box, 0, y);
    lv_obj_add_style(box, style_surface(), 0);

    lv_obj_t* hdr = lv_label_create(box);
    lv_label_set_text(hdr, "Konsole");
    lv_obj_add_style(hdr, style_label_heading(), 0);
    lv_obj_align(hdr, LV_ALIGN_TOP_LEFT, 0, 0);

    // IP-Eingabe
    lv_obj_t* lblIp = lv_label_create(box);
    lv_label_set_text(lblIp, "IP:");
    lv_obj_set_pos(lblIp, 0, 22);

    _taIp = lv_textarea_create(box);
    lv_obj_set_size(_taIp, 200, 32);
    lv_obj_set_pos(_taIp, 30, 18);
    lv_textarea_set_text(_taIp, Config::instance().consoleIp.c_str());
    lv_textarea_set_one_line(_taIp, true);
    lv_obj_add_event_cb(_taIp, _ta_event_cb, LV_EVENT_ALL, _kb);

    // Port-Eingabe
    lv_obj_t* lblPort = lv_label_create(box);
    lv_label_set_text(lblPort, "Port:");
    lv_obj_set_pos(lblPort, 244, 22);

    _taPort = lv_textarea_create(box);
    lv_obj_set_size(_taPort, 80, 32);
    lv_obj_set_pos(_taPort, 288, 18);
    char portBuf[8];
    snprintf(portBuf, sizeof(portBuf), "%d", Config::instance().consolePort);
    lv_textarea_set_text(_taPort, portBuf);
    lv_textarea_set_one_line(_taPort, true);
    lv_obj_add_event_cb(_taPort, _ta_event_cb, LV_EVENT_ALL, _kb);

    // Test-Button
    lv_obj_t* btnTest = lv_button_create(box);
    lv_obj_set_size(btnTest, 120, 32);
    lv_obj_set_pos(btnTest, 380, 18);
    lv_obj_add_style(btnTest, style_btn(), 0);
    _lblTest = lv_label_create(box);
    lv_label_set_text(_lblTest, "");
    lv_obj_set_pos(_lblTest, 510, 26);
    lv_obj_add_event_cb(btnTest, _test_cb, LV_EVENT_CLICKED, _lblTest);
    lv_obj_t* testLbl = lv_label_create(btnTest);
    lv_label_set_text(testLbl, LV_SYMBOL_REFRESH "  Test");
    lv_obj_center(testLbl);
}

void SettingsView::_buildButtonSection(lv_obj_t* parent, int y) {
    lv_obj_t* box = lv_obj_create(parent);
    lv_obj_set_size(box, CONTENT_W - 16, 120);
    lv_obj_set_pos(box, 0, y);
    lv_obj_add_style(box, style_surface(), 0);

    lv_obj_t* hdr = lv_label_create(box);
    lv_label_set_text(hdr, "Button-Belegung");
    lv_obj_add_style(hdr, style_label_heading(), 0);
    lv_obj_align(hdr, LV_ALIGN_TOP_LEFT, 0, 0);

    String opts = _buildDropdownOptions();
    const char* labels[] = { "BTN 1", "BTN 2", "BTN 3", "BTN 4" };

    for (int i = 0; i < 4; i++) {
        int x = i * 190;
        lv_obj_t* lbl = lv_label_create(box);
        lv_label_set_text(lbl, labels[i]);
        lv_obj_set_pos(lbl, x, 28);
        lv_obj_set_style_text_color(lbl, C_TEXT_DIM, 0);

        _ddBtn[i] = lv_dropdown_create(box);
        lv_obj_set_size(_ddBtn[i], 180, 34);
        lv_obj_set_pos(_ddBtn[i], x, 46);
        lv_dropdown_set_options(_ddBtn[i], opts.c_str());

        // Aktuelle Belegung vorwählen
        for (int j = 0; j < BUTTON_OPTIONS_COUNT; j++) {
            if (Config::instance().btnCmd[i] == BUTTON_OPTIONS[j].cmd) {
                lv_dropdown_set_selected(_ddBtn[i], j);
                break;
            }
        }

        // Callback: Änderung in Config übernehmen
        lv_obj_add_event_cb(_ddBtn[i], [](lv_event_t* ev) {
            int i2 = (int)(intptr_t)lv_event_get_user_data(ev);
            uint32_t sel = lv_dropdown_get_selected(
                lv_event_get_target_obj(ev));
            if (sel < (uint32_t)BUTTON_OPTIONS_COUNT) {
                Config::instance().btnCmd[i2] = BUTTON_OPTIONS[sel].cmd;
            }
        }, LV_EVENT_VALUE_CHANGED, (void*)(intptr_t)i);
    }
}

void SettingsView::_buildEncoderSection(lv_obj_t* parent, int y) {
    lv_obj_t* box = lv_obj_create(parent);
    lv_obj_set_size(box, CONTENT_W - 16, 80);
    lv_obj_set_pos(box, 0, y);
    lv_obj_add_style(box, style_surface(), 0);

    lv_obj_t* hdr = lv_label_create(box);
    lv_label_set_text(hdr, "Encoder-Sensitivitaet");
    lv_obj_add_style(hdr, style_label_heading(), 0);
    lv_obj_align(hdr, LV_ALIGN_TOP_LEFT, 0, 0);

    const char* encLabels[] = { "Pan", "Tilt" };
    uint8_t* divPtrs[] = { &Config::instance().encPanDiv, &Config::instance().encTiltDiv };
    lv_obj_t** sliders[] = { &_slPan, &_slTilt };

    for (int i = 0; i < 2; i++) {
        lv_obj_t* lbl = lv_label_create(box);
        lv_label_set_text(lbl, encLabels[i]);
        lv_obj_set_pos(lbl, i * 400, 28);
        lv_obj_set_style_text_color(lbl, C_TEXT_DIM, 0);

        *sliders[i] = lv_slider_create(box);
        lv_slider_set_range(*sliders[i], 1, 8);
        lv_slider_set_value(*sliders[i], *divPtrs[i], LV_ANIM_OFF);
        lv_obj_set_size(*sliders[i], 200, 16);
        lv_obj_set_pos(*sliders[i], i * 400 + 50, 32);
        lv_obj_add_event_cb(*sliders[i], [](lv_event_t* ev) {
            int i2 = (int)(intptr_t)lv_event_get_user_data(ev);
            int val = lv_slider_get_value(lv_event_get_target_obj(ev));
            if (i2 == 0) {
                Config::instance().encPanDiv = val;
                Encoders::instance().setPanDiv(val);
            } else {
                Config::instance().encTiltDiv = val;
                Encoders::instance().setTiltDiv(val);
            }
        }, LV_EVENT_VALUE_CHANGED, (void*)(intptr_t)i);
    }
}
