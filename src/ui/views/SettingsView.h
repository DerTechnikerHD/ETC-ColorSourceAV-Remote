#pragma once
#include <lvgl.h>

// Links vier Bereiche, rechts der gewählte. Änderungen gelten sofort und
// werden gespeichert, es gibt keinen Speichern-Knopf.
class SettingsView {
public:
    static SettingsView& instance() { static SettingsView i; return i; }
    void init(lv_obj_t* parent);
    lv_obj_t* root() { return _root; }

    void showPage(int page);                 // 0 Konsole, 1 WLAN, 2 Tasten, 3 Regler
    void hideKeyboard();
    void setConnectionState(bool connected); // echtes Ergebnis der letzten Prüfung

private:
    SettingsView() {}
    static const int PAGES = 4;

    void _buildConsole(lv_obj_t* p);
    void _buildWifi(lv_obj_t* p);
    void _buildButtons(lv_obj_t* p);
    void _buildEncoders(lv_obj_t* p);
    void _updateEncoderLabel(int i);
    void _connect(const char* ip);
    void _startSearch(bool automatic);
    static void _search_done();
    static void _tick(lv_timer_t*);

    lv_obj_t* _root    = nullptr;
    lv_obj_t* _menu[PAGES]  = {};
    lv_obj_t* _pages[PAGES] = {};
    lv_obj_t* _kb      = nullptr;
    lv_obj_t* _taIp    = nullptr;
    lv_obj_t* _taPort  = nullptr;
    lv_obj_t* _lblConn = nullptr;
    lv_obj_t* _lblSearch = nullptr;
    lv_obj_t* _results = nullptr;
    lv_obj_t* _lblWifi = nullptr;
    lv_obj_t* _lblEnc[2] = {};
    bool      _autoSearch = false;
};
