#include "SettingsView.h"
#include "../Theme.h"
#include "../Lang.h"
#include "../../config/Config.h"
#include "../../api/ColorSourceAPI.h"
#include "../../hardware/Buttons.h"
#include "../../hardware/Encoders.h"
#include "../../hardware/Fader.h"
#include "../../hardware/FaderTarget.h"
#include "../../network/ConsoleDiscovery.h"
#include "MainLayout.h"
#include <WiFi.h>

static const int MENU_W = 170;
static const int PAGE_W = CONTENT_W - MENU_W;
static const int PAD    = 20;

static const uint32_t AUTO_SEARCH_AFTER_MS = 10000;   // so lange ohne Konsole → selbst suchen
static const uint32_t AUTO_SEARCH_EVERY_MS = 60000;

// ── Aufbau ───────────────────────────────────────────────────────

void SettingsView::init(lv_obj_t* parent) {
    _root = ui_box(parent, 0, 0, CONTENT_W, CONTENT_H, C_BG);

    static const char* NAMES[PAGES] = { "Konsole", "WLAN", "Tasten", "Regler", "Sprache\nLanguage" };
    for (int i = 0; i < PAGES; i++) {
        _menu[i] = ui_button(_root, NAMES[i], MENU_W - 16, 60, [](lv_event_t* e) {
            SettingsView::instance().showPage((int)(intptr_t)lv_event_get_user_data(e));
        }, (void*)(intptr_t)i);
        lv_obj_set_style_text_align(_menu[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_pos(_menu[i], 8, 12 + i * 68);
        _pages[i] = ui_box(_root, MENU_W, 0, PAGE_W, CONTENT_H, C_BG);
    }

    // Tastatur auf dem Top-Layer: volle Breite, wird nicht beschnitten
    _kb = lv_keyboard_create(lv_layer_top());
    lv_obj_set_size(_kb, CONTENT_W, 250);
    lv_obj_align(_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_keyboard_set_mode(_kb, LV_KEYBOARD_MODE_NUMBER);
    lv_obj_add_flag(_kb, LV_OBJ_FLAG_HIDDEN);

    _buildConsole(_pages[0]);
    _buildWifi(_pages[1]);
    _buildButtons(_pages[2]);
    _buildEncoders(_pages[3]);
    _buildLanguage(_pages[4]);
    showPage(0);

    lv_timer_create(_tick, 1000, nullptr);
}

void SettingsView::showPage(int page) {
    if (page < 0 || page >= PAGES) return;
    hideKeyboard();
    for (int i = 0; i < PAGES; i++) {
        lv_obj_set_hidden(_pages[i], i != page);
        lv_obj_set_style_bg_color(_menu[i], i == page ? C_HIGHLIGHT : C_SURFACE, 0);
        lv_obj_set_style_text_color(lv_obj_get_child(_menu[i], 0), i == page ? C_ACCENT : C_TEXT, 0);
    }
}

// ── Konsole ──────────────────────────────────────────────────────

static void _ta_cb(lv_event_t* e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t* kb = (lv_obj_t*)lv_event_get_user_data(e);
    if (code == LV_EVENT_FOCUSED || code == LV_EVENT_CLICKED) {
        lv_keyboard_set_textarea(kb, lv_event_get_target_obj(e));
        lv_obj_remove_flag(kb, LV_OBJ_FLAG_HIDDEN);
    } else if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        SettingsView::instance().hideKeyboard();
    }
}

void SettingsView::hideKeyboard() {
    if (!_kb) return;
    lv_obj_add_flag(_kb, LV_OBJ_FLAG_HIDDEN);
    lv_keyboard_set_textarea(_kb, nullptr);
}

void SettingsView::_buildConsole(lv_obj_t* p) {
    _lblConn = ui_label(p, "Noch keine Konsole verbunden", &font_l, C_TEXT);
    lv_obj_set_pos(_lblConn, PAD, 18);

    auto field = [&](const char* name, const char* value, int x, int w, int maxLen) {
        lv_obj_set_pos(ui_label(p, name, &font_s, C_TEXT_DIM), x, 56);
        lv_obj_t* ta = lv_textarea_create(p);
        lv_textarea_set_one_line(ta, true);
        lv_textarea_set_max_length(ta, maxLen);
        lv_textarea_set_accepted_chars(ta, "0123456789.");
        lv_textarea_set_text(ta, value);
        lv_obj_set_size(ta, w, TOUCH_H);
        lv_obj_set_pos(ta, x, 76);
        lv_obj_add_event_cb(ta, _ta_cb, LV_EVENT_ALL, _kb);
        return ta;
    };
    char port[8];
    snprintf(port, sizeof(port), "%u", Config::instance().consolePort);
    _taIp   = field("IP-Adresse", Config::instance().consoleIp.c_str(), PAD, 250, 15);
    _taPort = field("Port", port, PAD + 262, 110, 5);

    lv_obj_set_pos(ui_button(p, "Verbinden", 180, TOUCH_H, [](lv_event_t*) {
        SettingsView& v = SettingsView::instance();
        String ip = lv_textarea_get_text(v._taIp);
        v._connect(ip.c_str());
    }, nullptr, BTN_PRIMARY), PAD + 384, 76);

    lv_obj_set_pos(ui_button(p, LV_SYMBOL_REFRESH "  Konsole suchen", 250, 52, [](lv_event_t*) {
        SettingsView::instance()._startSearch(false);
    }), PAD, 146);
    _lblSearch = ui_label(p, "Sucht im selben WLAN", &font_m, C_TEXT_DIM);
    lv_obj_set_pos(_lblSearch, PAD + 266, 163);

    _results = ui_box(p, PAD, 208, PAGE_W - 2 * PAD, CONTENT_H - 212, C_BG);
    lv_obj_add_flag(_results, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(_results, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_gap(_results, 8, 0);
}

void SettingsView::_connect(const char* ip) {
    hideKeyboard();
    IPAddress parsed;
    int port = atoi(lv_textarea_get_text(_taPort));
    if (!parsed.fromString(ip) || port < 1 || port > 65535) {
        lv_label_set_text(_lblConn, T("IP-Adresse oder Port ist ungültig"));
        lv_obj_set_style_text_color(_lblConn, C_RED, 0);
        return;
    }
    if (strcmp(lv_textarea_get_text(_taIp), ip) != 0) lv_textarea_set_text(_taIp, ip);

    lv_label_set_text_fmt(_lblConn, T("Verbinde mit %s …"), ip);
    lv_obj_set_style_text_color(_lblConn, C_TEXT, 0);

    Config& c = Config::instance();
    if (c.consoleIp != ip || c.consolePort != port) {
        c.consoleIp = ip;
        c.consolePort = port;
        c.save();
    }
    ColorSourceAPI::instance().setBaseUrl(c.getBaseUrl());   // Ergebnis → setConnectionState()
}

void SettingsView::setConnectionState(bool connected) {
    const char* ip = Config::instance().consoleIp.c_str();
    if (connected)  lv_label_set_text_fmt(_lblConn, T("Verbunden mit %s"), ip);
    else if (ip[0]) lv_label_set_text_fmt(_lblConn, T("Keine Antwort von %s"), ip);
    else            lv_label_set_text(_lblConn, T("Noch keine Konsole verbunden"));
    lv_obj_set_style_text_color(_lblConn, connected ? C_GREEN : C_RED, 0);
}

// ── Konsolensuche ────────────────────────────────────────────────

void SettingsView::_startSearch(bool automatic) {
    if (ConsoleDiscovery::instance().running()) return;
    if (!ConsoleDiscovery::instance().start(Config::instance().consolePort, _search_done)) {
        if (!automatic) lv_label_set_text(_lblSearch, T("Erst mit einem WLAN verbinden"));
        return;
    }
    _autoSearch = automatic;
    lv_obj_clean(_results);
    lv_label_set_text(_lblSearch, T("Suche läuft, etwa 10 Sekunden …"));
}

void SettingsView::_search_done() {
    SettingsView& v = instance();
    ConsoleDiscovery& d = ConsoleDiscovery::instance();

    if (d.count() == 0) {
        lv_label_set_text(v._lblSearch, T("Nichts gefunden. Ist die Konsole an?"));
        return;
    }
    lv_label_set_text(v._lblSearch, T(d.count() == 1 ? "1 Konsole gefunden" : "Gefunden, bitte antippen:"));
    lv_obj_clean(v._results);
    for (int i = 0; i < d.count(); i++) {
        ui_button(v._results, d.ip(i), 190, 52, [](lv_event_t* e) {
            SettingsView::instance()._connect(
                ConsoleDiscovery::instance().ip((int)(intptr_t)lv_event_get_user_data(e)));
        }, (void*)(intptr_t)i);
    }

    // Selbst verbinden nur, wenn es eindeutig ist und niemand gerade tippt
    bool typing = !lv_obj_has_flag(v._kb, LV_OBJ_FLAG_HIDDEN);
    if (d.count() == 1 && !typing && !ColorSourceAPI::instance().isConnected()) v._connect(d.ip(0));
}

void SettingsView::_tick(lv_timer_t*) {
    SettingsView& v = instance();

    static uint32_t offlineSince = 0, lastSearch = 0;
    uint32_t now = millis();
    if (ColorSourceAPI::instance().isConnected() || WiFi.status() != WL_CONNECTED) {
        offlineSince = now;
    } else if (now - offlineSince > AUTO_SEARCH_AFTER_MS &&
               (lastSearch == 0 || now - lastSearch > AUTO_SEARCH_EVERY_MS)) {
        lastSearch = now;
        v._startSearch(true);
    }

    static String shown;
    char wifi[120];
    if (WiFi.status() == WL_CONNECTED)
        snprintf(wifi, sizeof(wifi), T("Verbunden mit %s\nEigene Adresse: %s"), WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
    else strlcpy(wifi, T("Nicht verbunden"), sizeof(wifi));
    if (shown != wifi) {
        shown = wifi;
        lv_label_set_text(v._lblWifi, wifi);
    }

    lv_obj_set_hidden(v._lblNoButtons, Buttons::instance().connected());
    lv_obj_set_hidden(v._lblNoFader, Fader::instance().connected());
}

// ── WLAN ─────────────────────────────────────────────────────────

void SettingsView::_buildWifi(lv_obj_t* p) {
    _lblWifi = ui_label(p, "Nicht verbunden", &font_l, C_TEXT);
    lv_obj_set_pos(_lblWifi, PAD, 18);
    lv_obj_set_pos(ui_button(p, LV_SYMBOL_WIFI "  Netzwerk wählen", 250, 52, [](lv_event_t*) {
        MainLayout::instance().switchTab(TAB_WIFI);
    }), PAD, 92);
}

// ── Tasten ───────────────────────────────────────────────────────

void SettingsView::_buildButtons(lv_obj_t* p) {
    lv_obj_set_pos(ui_label(p, "Was die Tasten am Gehäuse auslösen", &font_l, C_TEXT), PAD, 18);

    for (int i = 0; i < 4; i++) {
        int x = PAD + (i % 2) * 300, y = 64 + (i / 2) * 92;
        _lblBtn[i] = ui_label(p, "", &font_s, C_TEXT_DIM);
        lv_obj_set_pos(_lblBtn[i], x, y);

        lv_obj_t* dd = lv_dropdown_create(p);
        _ddBtn[i] = dd;
        lv_obj_set_size(dd, 280, TOUCH_H);
        lv_obj_set_pos(dd, x, y + 20);
        lv_obj_set_style_text_line_space(lv_dropdown_get_list(dd), 18, 0);   // Einträge fingerbreit

        lv_obj_add_event_cb(dd, [](lv_event_t* e) {
            uint32_t sel = lv_dropdown_get_selected(lv_event_get_target_obj(e));
            if (sel >= (uint32_t)BUTTON_OPTIONS_COUNT) return;
            Config::instance().btnCmd[(int)(intptr_t)lv_event_get_user_data(e)] = BUTTON_OPTIONS[sel].cmd;
            Config::instance().save();
        }, LV_EVENT_VALUE_CHANGED, (void*)(intptr_t)i);
    }
    _fillButtons();

    _lblNoButtons = ui_label(p, "Tastenmodul nicht gefunden", &font_m, C_TEXT_DIM);
    lv_obj_set_pos(_lblNoButtons, PAD, 256);
    lv_obj_add_flag(_lblNoButtons, LV_OBJ_FLAG_HIDDEN);   // _tick() zeigt ihn bei Bedarf
}

void SettingsView::_fillButtons() {
    String opts;
    for (int i = 0; i < BUTTON_OPTIONS_COUNT; i++) {
        if (i) opts += "\n";
        opts += T(BUTTON_OPTIONS[i].label);
    }
    for (int i = 0; i < 4; i++) {
        lv_label_set_text_fmt(_lblBtn[i], T("Taste %d"), i + 1);
        lv_dropdown_set_options(_ddBtn[i], opts.c_str());   // setzt die Auswahl zurück
        for (int j = 0; j < BUTTON_OPTIONS_COUNT; j++)
            if (Config::instance().btnCmd[i] == BUTTON_OPTIONS[j].cmd) lv_dropdown_set_selected(_ddBtn[i], j);
    }
}

// ── Regler ───────────────────────────────────────────────────────

void SettingsView::_updateEncoderLabel(int i) {
    int div = i == 0 ? Config::instance().encPanDiv : Config::instance().encTiltDiv;
    lv_label_set_text_fmt(_lblEnc[i], T(div == 1 ? "%s: jeder Impuls zählt" : "%s: jeder %d. Impuls zählt"),
                          i == 0 ? "Pan" : "Tilt", div);
}

void SettingsView::_buildEncoders(lv_obj_t* p) {
    lv_obj_set_pos(ui_label(p, "Empfindlichkeit der Drehregler", &font_l, C_TEXT), PAD, 18);

    for (int i = 0; i < 2; i++) {
        int y = 54 + i * 78;
        _lblEnc[i] = ui_label(p, "", &font_m, C_TEXT);
        lv_obj_set_pos(_lblEnc[i], PAD, y);
        _updateEncoderLabel(i);

        lv_obj_t* sl = lv_slider_create(p);
        lv_slider_set_range(sl, 1, 8);
        lv_slider_set_value(sl, i == 0 ? Config::instance().encPanDiv : Config::instance().encTiltDiv, LV_ANIM_OFF);
        lv_obj_set_size(sl, 420, 18);
        lv_obj_set_pos(sl, PAD + 70, y + 34);
        lv_obj_set_ext_click_area(sl, 18);
        lv_obj_set_pos(ui_label(p, "schnell", &font_s, C_TEXT_DIM), PAD, y + 34);
        lv_obj_set_pos(ui_label(p, "fein", &font_s, C_TEXT_DIM), PAD + 512, y + 34);

        lv_obj_add_event_cb(sl, [](lv_event_t* e) {
            int i = (int)(intptr_t)lv_event_get_user_data(e);
            int val = lv_slider_get_value(lv_event_get_target_obj(e));
            if (i == 0) { Config::instance().encPanDiv  = val; Encoders::instance().setPanDiv(val); }
            else        { Config::instance().encTiltDiv = val; Encoders::instance().setTiltDiv(val); }
            SettingsView::instance()._updateEncoderLabel(i);
        }, LV_EVENT_VALUE_CHANGED, (void*)(intptr_t)i);
        lv_obj_add_event_cb(sl, [](lv_event_t*) { Config::instance().save(); }, LV_EVENT_RELEASED, nullptr);
    }

    lv_obj_set_pos(ui_label(p, "Was der Fader steuert", &font_l, C_TEXT), PAD, 224);
    _ddFader = lv_dropdown_create(p);
    lv_obj_set_size(_ddFader, 420, TOUCH_H);
    lv_obj_set_pos(_ddFader, PAD, 260);
    lv_dropdown_set_dir(_ddFader, LV_DIR_TOP);      // unten ist kein Platz für die Liste
    lv_dropdown_set_symbol(_ddFader, LV_SYMBOL_UP);
    lv_obj_set_style_text_line_space(lv_dropdown_get_list(_ddFader), 18, 0);
    lv_obj_add_event_cb(_ddFader, [](lv_event_t* e) {
        uint32_t sel = lv_dropdown_get_selected(lv_event_get_target_obj(e));
        Config::instance().faderMode = sel <= FADER_OFF ? sel : FADER_PLAYBACK_1 + sel - FADER_OFF - 1;
        Config::instance().save();
    }, LV_EVENT_VALUE_CHANGED, nullptr);
    _fillFader();

    _lblNoFader = ui_label(p, "Fadermodul nicht gefunden", &font_m, C_TEXT_DIM);
    lv_obj_set_pos(_lblNoFader, PAD, 322);
    lv_obj_add_flag(_lblNoFader, LV_OBJ_FLAG_HIDDEN);     // _tick() zeigt ihn bei Bedarf
}

// Reihenfolge wie FaderMode, danach die Playbacks
void SettingsView::_fillFader() {
    String opts = T("Passend zur Seite: Kanäle oder Playback");
    for (const char* o : { "Helligkeit der gewählten Kanäle", "Farbton der gewählten Kanäle", "Nichts" }) {
        opts += "\n";
        opts += T(o);
    }
    for (int i = 1; i <= MAX_PLAYBACKS; i++) { opts += "\nPlayback "; opts += String(i); }
    int mode = Config::instance().faderMode;
    lv_dropdown_set_options(_ddFader, opts.c_str());
    lv_dropdown_set_selected(_ddFader, mode <= FADER_OFF ? mode : mode - FADER_PLAYBACK_1 + FADER_OFF + 1);
}

// ── Sprache ──────────────────────────────────────────────────────

// Beide Sprachen stehen immer in ihrer eigenen Schreibweise da, damit jeder zurückfindet
void SettingsView::_buildLanguage(lv_obj_t* p) {
    lv_obj_set_pos(ui_label(p, "Sprache / Language", &font_l, C_TEXT), PAD, 18);
    static const char* const NAMES[2] = { "Deutsch", "English" };
    for (int i = 0; i < 2; i++) {
        _btnLang[i] = ui_button(p, NAMES[i], 280, 60, [](lv_event_t* e) {
            lang_set((bool)(intptr_t)lv_event_get_user_data(e));
        }, (void*)(intptr_t)i);
        lv_obj_set_pos(_btnLang[i], PAD + i * 300, 64);
    }
    _markLanguage();
}

void SettingsView::_markLanguage() {
    for (int i = 0; i < 2; i++) {
        bool on = Config::instance().english == (i == 1);
        lv_obj_set_style_bg_color(_btnLang[i], on ? C_ACCENT : C_SURFACE2, 0);
        lv_obj_set_style_text_color(lv_obj_get_child(_btnLang[i], 0), on ? C_ON_ACCENT : C_TEXT, 0);
    }
}

void SettingsView::relabel() {
    _markLanguage();
    _fillButtons();
    _fillFader();
    for (int i = 0; i < 2; i++) _updateEncoderLabel(i);
    if (!Config::instance().consoleIp.isEmpty()) setConnectionState(ColorSourceAPI::instance().isConnected());
    _tick(nullptr);
}
