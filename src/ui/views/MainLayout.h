#pragma once
#include <lvgl.h>
#include "../../api/APIModels.h"

// ═══════════════════════════════════════════════════════════════
//  MainLayout.h  –  Persistentes Grundlayout:
//    Top-Bar (Show-Name, Toggle-Buttons)
//    Tab-Bar  (Kanäle / Playbacks / Cues / Patch / Einstellungen)
//    Content-Area (wird von den Views befüllt)
// ═══════════════════════════════════════════════════════════════

class MainLayout {
public:
    static MainLayout& instance() {
        static MainLayout inst;
        return inst;
    }

    void build();
    void updateStatus(const StatusData& s);
    void setConnectionState(bool connected);

    // Content-Container für Views
    lv_obj_t* contentArea() { return _content; }

    // Tab-Wechsel
    void switchTab(ActiveTab tab);
    ActiveTab activeTab() const { return _activeTab; }

private:
    MainLayout() {}
    void _buildTopBar(lv_obj_t* parent);
    void _buildTabBar(lv_obj_t* parent);
    void _updateToggleBtn(lv_obj_t* btn, bool active,
                          lv_color_t activeColor, lv_color_t inactiveColor);

    lv_obj_t* _content      = nullptr;
    lv_obj_t* _lblShow      = nullptr;
    lv_obj_t* _lblConn      = nullptr;
    lv_obj_t* _btnBlackout  = nullptr;
    lv_obj_t* _btnAudio     = nullptr;
    lv_obj_t* _btnVideo     = nullptr;
    lv_obj_t* _btnMedia     = nullptr;
    lv_obj_t* _btnSettings  = nullptr;
    lv_obj_t* _tabBtns[7]   = {};

    ActiveTab _activeTab = TAB_CHANNELS;
};
