#pragma once
#include <lvgl.h>

class WiFiSetupView {
public:
    static WiFiSetupView& instance() { static WiFiSetupView i; return i; }
    void init(lv_obj_t* parent);
    void startScan();
    lv_obj_t* root() { return _root; }
private:
    WiFiSetupView() {}
    void _showPasswordScreen(const char* ssid);
    void _freeSsidCopies();
    static void _network_cb(lv_event_t* e);
    static void _connect_cb(lv_event_t* e);
    static void _scan_cb(lv_event_t* e);

    lv_obj_t* _root        = nullptr;
    lv_obj_t* _list        = nullptr;
    lv_obj_t* _statusLbl   = nullptr;
    lv_obj_t* _pwdScreen   = nullptr;
    lv_obj_t* _pwdTitle    = nullptr;
    lv_obj_t* _pwdStatus   = nullptr;
    lv_obj_t* _taPwd       = nullptr;
    lv_obj_t* _kbd         = nullptr;
    char      _selSsid[64] = {};
    char*     _ssidCopies[32] = {};
};
