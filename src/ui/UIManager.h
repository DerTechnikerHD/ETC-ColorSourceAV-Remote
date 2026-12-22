#pragma once
#include <lvgl.h>

// ═══════════════════════════════════════════════════════════════
//  UIManager.h  –  LVGL Init: RGB-Panel + GT911 Touch
//
//  Initialisiert Display und Touch, startet UI-Task auf Core 1.
//  Alle lv_obj_* Operationen müssen im UI-Task oder unter Lock
//  lv_lock() / lv_unlock() ausgeführt werden.
// ═══════════════════════════════════════════════════════════════

class UIManager {
public:
    static UIManager& instance() {
        static UIManager inst;
        return inst;
    }

    void begin();                    // Aufruf in setup()

    // UI-Task (Core 1) – läuft endlos
    static void uiTaskEntry(void* param);

private:
    UIManager() {}
    void _initDisplay();
    void _initTouch();
    void _runTask();

    static void _lvgl_flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map);
    static void _lvgl_touch_cb(lv_indev_t* indev, lv_indev_data_t* data);

    lv_indev_t*   _indev = nullptr;
    lv_display_t* _disp  = nullptr;
};
