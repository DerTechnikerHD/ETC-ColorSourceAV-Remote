#include "MainLayout.h"
#include "../Theme.h"
#include "../../api/ColorSourceAPI.h"
#include "ChannelsView.h"
#include "StageView.h"
#include "PlaybacksView.h"
#include "CuesView.h"
#include "PatchView.h"
#include "SettingsView.h"
#include "WiFiSetupView.h"

static const char* TAB_LABELS[] = {
    "GRID", "STAGE", "PLAYBACKS", "CUES", "PATCH"
};

static void _tab_cb(lv_event_t* e) {
    static uint32_t lastSwitch = 0;
    if (millis() - lastSwitch < 250) return;  // Multi-Click-Schutz
    lastSwitch = millis();
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    MainLayout::instance().switchTab((ActiveTab)idx);
}

static void _blackout_cb(lv_event_t*) { ColorSourceAPI::instance().sendCmd("cs/key/blackout");   }
static void _audio_cb(lv_event_t*)    { ColorSourceAPI::instance().sendCmd("cs/key/audiomute");   }
static void _video_cb(lv_event_t*)    { ColorSourceAPI::instance().sendCmd("cs/key/videooff");    }
static void _media_cb(lv_event_t*)    { ColorSourceAPI::instance().sendCmd("cs/key/mediapause");  }
static void _settings_cb(lv_event_t*) { MainLayout::instance().switchTab(TAB_SETTINGS);           }

void MainLayout::build() {
    lv_obj_t* screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, C_BG, 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    // ── Top-Bar (48px, Cyan-Unterlinie) ──────────────────────
    lv_obj_t* topbar = lv_obj_create(screen);
    lv_obj_set_size(topbar, CONTENT_W, TOPBAR_H);
    lv_obj_set_pos(topbar, 0, 0);
    lv_obj_add_style(topbar, style_topbar(), 0);
    lv_obj_set_layout(topbar, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(topbar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(topbar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_gap(topbar, 6, 0);
    _buildTopBar(topbar);

    // ── Tab-Bar (44px) ────────────────────────────────────────
    lv_obj_t* tabbar = lv_obj_create(screen);
    lv_obj_set_size(tabbar, CONTENT_W, TABBAR_H);
    lv_obj_set_pos(tabbar, 0, TOPBAR_H);
    lv_obj_add_style(tabbar, style_tabbar(), 0);
    lv_obj_set_layout(tabbar, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(tabbar, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_gap(tabbar, 0, 0);
    lv_obj_set_style_pad_all(tabbar, 0, 0);
    _buildTabBar(tabbar);

    // ── Content (388px) ──────────────────────────────────────
    _content = lv_obj_create(screen);
    lv_obj_set_size(_content, CONTENT_W, CONTENT_H);
    lv_obj_set_pos(_content, 0, TOPBAR_H + TABBAR_H);
    lv_obj_set_style_bg_color(_content, C_BG, 0);
    lv_obj_set_style_border_width(_content, 0, 0);
    lv_obj_set_style_pad_all(_content, 0, 0);
    lv_obj_set_style_radius(_content, 0, 0);

    ChannelsView::instance().init(_content);
    StageView::instance().init(_content);
    PlaybacksView::instance().init(_content);
    CuesView::instance().init(_content);
    PatchView::instance().init(_content);
    SettingsView::instance().init(_content);
    WiFiSetupView::instance().init(_content);

    switchTab(TAB_CHANNELS);
}

void MainLayout::_buildTopBar(lv_obj_t* parent) {
    // Show-Name (Cyan, Uppercase)
    _lblShow = lv_label_create(parent);
    lv_label_set_text(_lblShow, "SHOW: --");
    lv_obj_set_style_text_color(_lblShow, C_ACCENT, 0);
    lv_obj_set_style_text_font(_lblShow, &lv_font_montserrat_16, 0);
    lv_obj_set_flex_grow(_lblShow, 1);

    // ── Toggle-Buttons (eckig, 36px, 14px Font) ──────────────
    auto makeToggleBtn = [&](const char* txt, lv_event_cb_t cb) -> lv_obj_t* {
        lv_obj_t* btn = lv_button_create(parent);
        lv_obj_set_size(btn, LV_SIZE_CONTENT, 34);
        lv_obj_set_style_bg_color(btn, C_SURFACE2, 0);
        lv_obj_set_style_border_color(btn, C_BORDER_HL, 0);
        lv_obj_set_style_border_width(btn, 1, 0);
        lv_obj_set_style_radius(btn, 2, 0);
        lv_obj_set_style_pad_hor(btn, 10, 0);
        lv_obj_set_style_pad_ver(btn, 0, 0);
        lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);
        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, txt);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(lbl, C_TEXT_DIM, 0);
        lv_obj_center(lbl);
        return btn;
    };

    // BLACKOUT – immer rot-gedimmt als Warnung
    _btnBlackout = lv_button_create(parent);
    lv_obj_set_size(_btnBlackout, LV_SIZE_CONTENT, 34);
    lv_obj_set_style_bg_color(_btnBlackout, C_RED_DIM, 0);
    lv_obj_set_style_border_color(_btnBlackout, C_RED, 0);
    lv_obj_set_style_border_width(_btnBlackout, 1, 0);
    lv_obj_set_style_radius(_btnBlackout, 2, 0);
    lv_obj_set_style_pad_hor(_btnBlackout, 10, 0);
    lv_obj_set_style_pad_ver(_btnBlackout, 0, 0);
    lv_obj_add_event_cb(_btnBlackout, _blackout_cb, LV_EVENT_CLICKED, nullptr);
    {
        lv_obj_t* lbl = lv_label_create(_btnBlackout);
        lv_label_set_text(lbl, "BLACKOUT");
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(lbl, C_RED, 0);
        lv_obj_center(lbl);
    }

    _btnAudio = makeToggleBtn("AUDIO",  _audio_cb);
    _btnVideo = makeToggleBtn("VIDEO",  _video_cb);
    _btnMedia = makeToggleBtn("PAUSE",  _media_cb);

    // Verbindungs-Indikator
    _lblConn = lv_label_create(parent);
    lv_label_set_text(_lblConn, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_color(_lblConn, C_RED, 0);
    lv_obj_set_style_text_font(_lblConn, &lv_font_montserrat_18, 0);

    // Settings-Gear
    _btnSettings = lv_button_create(parent);
    lv_obj_set_size(_btnSettings, 34, 34);
    lv_obj_set_style_bg_color(_btnSettings, C_SURFACE, 0);
    lv_obj_set_style_border_color(_btnSettings, C_BORDER_HL, 0);
    lv_obj_set_style_border_width(_btnSettings, 1, 0);
    lv_obj_set_style_radius(_btnSettings, 2, 0);
    lv_obj_add_event_cb(_btnSettings, _settings_cb, LV_EVENT_CLICKED, nullptr);
    {
        lv_obj_t* ico = lv_label_create(_btnSettings);
        lv_label_set_text(ico, LV_SYMBOL_SETTINGS);
        lv_obj_set_style_text_font(ico, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(ico, C_TEXT_DIM, 0);
        lv_obj_center(ico);
    }
}

void MainLayout::_buildTabBar(lv_obj_t* parent) {
    int tabW = CONTENT_W / 5;   // 160px pro Tab

    for (int i = 0; i < 5; i++) {
        _tabBtns[i] = lv_button_create(parent);
        lv_obj_set_size(_tabBtns[i], tabW, TABBAR_H);
        // Eckig, kein Radius
        lv_obj_set_style_bg_color(_tabBtns[i], C_BG, 0);
        lv_obj_set_style_border_width(_tabBtns[i], 0, 0);
        lv_obj_set_style_radius(_tabBtns[i], 0, 0);
        lv_obj_set_style_pad_all(_tabBtns[i], 0, 0);
        lv_obj_add_event_cb(_tabBtns[i], _tab_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);

        lv_obj_t* lbl = lv_label_create(_tabBtns[i]);
        lv_label_set_text(lbl, TAB_LABELS[i]);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(lbl, C_TEXT_DIM, 0);
        lv_obj_center(lbl);
    }
}
void MainLayout::switchTab(ActiveTab tab) {
    _activeTab = tab;
    ColorSourceAPI::instance().setActiveTab(tab);

    for (int i = 0; i < 5; i++) {
        bool active = (i == (int)tab);

        if (active) {
            lv_obj_set_style_bg_color(_tabBtns[i], C_HIGHLIGHT, 0);
            lv_obj_set_style_border_color(_tabBtns[i], C_ACCENT, 0);
            lv_obj_set_style_border_width(_tabBtns[i], 2, 0);
            lv_obj_set_style_border_side(_tabBtns[i], LV_BORDER_SIDE_BOTTOM, 0);
            lv_obj_set_style_text_color(lv_obj_get_child(_tabBtns[i], 0), C_ACCENT, 0);
        } else {
            lv_obj_set_style_bg_color(_tabBtns[i], C_BG, 0);
            lv_obj_set_style_border_width(_tabBtns[i], 0, 0);
            lv_obj_set_style_text_color(lv_obj_get_child(_tabBtns[i], 0), C_TEXT_DIM, 0);
        }
    }

    auto setVisible = [](lv_obj_t* obj, bool visible) {
        if (!obj) return;
        if (visible) lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
        else         lv_obj_add_flag(obj,    LV_OBJ_FLAG_HIDDEN);
    };
    setVisible(ChannelsView::instance().root(),  tab == TAB_CHANNELS);
    setVisible(StageView::instance().root(),     tab == TAB_STAGE);
    setVisible(PlaybacksView::instance().root(), tab == TAB_PLAYBACKS);
    setVisible(CuesView::instance().root(),      tab == TAB_CUES);
    setVisible(PatchView::instance().root(),     tab == TAB_PATCH);
    setVisible(SettingsView::instance().root(),  tab == TAB_SETTINGS);
    setVisible(WiFiSetupView::instance().root(), tab == TAB_WIFI);
}

void MainLayout::updateStatus(const StatusData& s) {
    char buf[80];
    snprintf(buf, sizeof(buf), "SHOW: %s", s.fileName);
    lv_label_set_text(_lblShow, buf);

    _updateToggleBtn(_btnBlackout, s.blackout,    C_RED,    C_RED_DIM);
    _updateToggleBtn(_btnAudio,    s.audioMuted,  C_ORANGE, C_SURFACE2);
    _updateToggleBtn(_btnVideo,    s.videoOff,    C_PURPLE, C_SURFACE2);
    _updateToggleBtn(_btnMedia,    s.mediaPaused, C_CYAN,   C_SURFACE2);
}

void MainLayout::setConnectionState(bool connected) {
    if (connected) {
        lv_label_set_text(_lblConn, LV_SYMBOL_WIFI);
        lv_obj_set_style_text_color(_lblConn, C_GREEN, 0);
    } else {
        lv_label_set_text(_lblConn, LV_SYMBOL_CLOSE);
        lv_obj_set_style_text_color(_lblConn, C_RED, 0);
    }
}

void MainLayout::_updateToggleBtn(lv_obj_t* btn, bool active,
                                   lv_color_t activeColor, lv_color_t inactiveColor) {
    lv_obj_set_style_bg_color(btn, active ? activeColor : inactiveColor, 0);
    lv_obj_set_style_border_color(btn, active ? activeColor : C_BORDER_HL, 0);
    lv_obj_set_style_text_color(
        lv_obj_get_child(btn, 0),
        active ? C_TEXT : C_TEXT_DIM, 0);
}
