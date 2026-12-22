#pragma once
#include <lvgl.h>

class SettingsView {
public:
    static SettingsView& instance() { static SettingsView i; return i; }
    void init(lv_obj_t* parent);
    lv_obj_t* root() { return _root; }
    lv_obj_t* taIp() { return _taIp; }
    lv_obj_t* taPort() { return _taPort; }
private:
    SettingsView() {}
    void _buildConsoleSection(lv_obj_t* parent, int y);
    void _buildButtonSection(lv_obj_t* parent, int y);
    void _buildEncoderSection(lv_obj_t* parent, int y);

    lv_obj_t* _root    = nullptr;
    lv_obj_t* _kb      = nullptr;
    lv_obj_t* _taIp    = nullptr;
    lv_obj_t* _taPort  = nullptr;
    lv_obj_t* _lblTest = nullptr;
    lv_obj_t* _ddBtn[4] = {};
    lv_obj_t* _slPan   = nullptr;
    lv_obj_t* _slTilt  = nullptr;
};
