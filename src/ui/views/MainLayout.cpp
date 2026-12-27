#include "MainLayout.h"
#include "../Theme.h"
#include "../Lang.h"
#include "../../api/ColorSourceAPI.h"
#include "ChannelsView.h"
#include "StageView.h"
#include "PlaybacksView.h"
#include "CuesView.h"
#include "PatchView.h"
#include "SettingsView.h"
#include "WiFiSetupView.h"

// Reihenfolge = ActiveTab (TAB_CHANNELS … TAB_SETTINGS)
static const int NAV_COUNT = 6;
static const struct { const char* icon; const char* label; } NAV[NAV_COUNT] = {
    { LV_SYMBOL_KEYBOARD, "Kanäle"        },
    { LV_SYMBOL_IMAGE,    "Bühne"         },
    { LV_SYMBOL_PLAY,     "Playbacks"     },
    { LV_SYMBOL_LIST,     "Cues"          },
    { LV_SYMBOL_SHUFFLE,  "Patch"         },
    { LV_SYMBOL_SETTINGS, "Einstellungen" },
};

static void _tab_cb(lv_event_t* e) {
    static uint32_t lastSwitch = 0;
    if (millis() - lastSwitch < 250) return;  // Multi-Click-Schutz
    lastSwitch = millis();
    MainLayout::instance().switchTab((ActiveTab)(intptr_t)lv_event_get_user_data(e));
}

// Umschalter: ein doppelt gemeldeter Tap würde sich selbst aufheben
static void _key_cb(lv_event_t* e) {
    static uint32_t last = 0;
    if (millis() - last < 250) return;
    last = millis();
    ColorSourceAPI::instance().sendCmd((const char*)lv_event_get_user_data(e));
}

void MainLayout::build() {
    lv_obj_t* screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, C_BG, 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    _buildTopBar(ui_box(screen, 0, 0, CONTENT_W, TOPBAR_H, C_SURFACE));
    _content = ui_box(screen, 0, TOPBAR_H, CONTENT_W, CONTENT_H, C_BG);
    _buildTabBar(ui_box(screen, 0, TOPBAR_H + CONTENT_H, CONTENT_W, TABBAR_H, C_SURFACE));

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
    lv_obj_set_layout(parent, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_left(parent, 14, 0);
    lv_obj_set_style_pad_right(parent, 4, 0);
    lv_obj_set_style_pad_gap(parent, 6, 0);

    _lblConn = ui_label(parent, LV_SYMBOL_WARNING, &font_l, C_RED);
    _lblShow = ui_label(parent, "Keine Konsole", &font_l, C_TEXT);
    lv_obj_set_flex_grow(_lblShow, 1);
    lv_label_set_long_mode(_lblShow, LV_LABEL_LONG_DOT);
    lv_obj_set_height(_lblShow, 24);

    _btnAudio    = ui_button(parent, "Ton aus",   LV_SIZE_CONTENT, TOUCH_H, _key_cb, (void*)"cs/key/audiomute");
    _btnVideo    = ui_button(parent, "Video aus", LV_SIZE_CONTENT, TOUCH_H, _key_cb, (void*)"cs/key/videooff");
    _btnMedia    = ui_button(parent, "Pause",     LV_SIZE_CONTENT, TOUCH_H, _key_cb, (void*)"cs/key/mediapause");
    ui_box(parent, 0, 0, 10, 1, C_SURFACE);   // Abstand: Blackout soll niemand aus Versehen treffen
    _btnBlackout = ui_button(parent, "Blackout",  LV_SIZE_CONTENT, TOUCH_H, _key_cb, (void*)"cs/key/blackout");
    lv_obj_set_style_bg_color(_btnBlackout, C_RED_DIM, 0);
}

void MainLayout::_buildTabBar(lv_obj_t* parent) {
    for (int i = 0; i < NAV_COUNT; i++) {
        int x = i * CONTENT_W / NAV_COUNT, w = (i + 1) * CONTENT_W / NAV_COUNT - x;
        lv_obj_t* b = lv_button_create(parent);
        lv_obj_set_pos(b, x, 0);
        lv_obj_set_size(b, w, TABBAR_H);
        lv_obj_set_style_radius(b, 0, 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        lv_obj_set_style_pad_all(b, 0, 0);
        lv_obj_set_style_border_side(b, LV_BORDER_SIDE_TOP, 0);
        lv_obj_set_style_border_width(b, 3, 0);
        lv_obj_add_event_cb(b, _tab_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        lv_obj_align(ui_label(b, NAV[i].icon,  &font_xl, C_TEXT), LV_ALIGN_TOP_MID, 0, 6);
        lv_obj_align(ui_label(b, NAV[i].label, &font_s,  C_TEXT), LV_ALIGN_BOTTOM_MID, 0, -6);
        _tabBtns[i] = b;
    }
}

void MainLayout::switchTab(ActiveTab tab) {
    _activeTab = tab;
    ColorSourceAPI::instance().setActiveTab(tab);

    SettingsView::instance().hideKeyboard();

    int nav = (tab == TAB_WIFI) ? TAB_SETTINGS : tab;
    for (int i = 0; i < NAV_COUNT; i++) {
        bool active = (i == nav);
        lv_obj_set_style_bg_color(_tabBtns[i], active ? C_SURFACE2 : C_SURFACE, 0);
        lv_obj_set_style_border_color(_tabBtns[i], active ? C_ACCENT : C_SURFACE, 0);
        lv_obj_set_style_text_color(lv_obj_get_child(_tabBtns[i], 0), active ? C_ACCENT : C_TEXT_DIM, 0);
        lv_obj_set_style_text_color(lv_obj_get_child(_tabBtns[i], 1), active ? C_TEXT : C_TEXT_DIM, 0);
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
    if (tab == TAB_WIFI) WiFiSetupView::instance().startScan();
}

void MainLayout::updateStatus(const StatusData& s) {
    lv_label_set_text(_lblShow, s.fileName[0] ? s.fileName : T("Unbenannte Show"));

    _updateToggleBtn(_btnAudio,    s.audioMuted,  C_ACCENT, C_SURFACE2);
    _updateToggleBtn(_btnVideo,    s.videoOff,    C_ACCENT, C_SURFACE2);
    _updateToggleBtn(_btnMedia,    s.mediaPaused, C_ACCENT, C_SURFACE2);
    _updateToggleBtn(_btnBlackout, s.blackout,    C_RED,    C_RED_DIM);
}

void MainLayout::setConnectionState(bool connected) {
    lv_label_set_text(_lblConn, connected ? LV_SYMBOL_OK : LV_SYMBOL_WARNING);
    lv_obj_set_style_text_color(_lblConn, connected ? C_GREEN : C_RED, 0);
    if (!connected) lv_label_set_text(_lblShow, T("Keine Konsole"));
}

void MainLayout::_updateToggleBtn(lv_obj_t* btn, bool active,
                                   lv_color_t activeColor, lv_color_t inactiveColor) {
    lv_obj_set_style_bg_color(btn, active ? activeColor : inactiveColor, 0);
    lv_obj_set_style_text_color(lv_obj_get_child(btn, 0), active ? C_ON_ACCENT : C_TEXT, 0);
}
