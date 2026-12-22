#pragma once
#include <lvgl.h>

// ═══════════════════════════════════════════════════════════════
//  UIManager.h  –  LVGL Init: RGB-Panel + GT911 Touch
//
//  Initialisiert Display und Touch, startet UI-Task auf Core 1.
//  Alle lv_* Aufrufe müssen im UI-Task laufen. Andere Tasks
//  übergeben ihre UI-Arbeit mit ui_post().
// ═══════════════════════════════════════════════════════════════

// Führt cb(user_data) im UI-Task aus. Aus jedem Task aufrufbar.
// Ersetzt lv_async_call(), das ohne LVGL-Lock nicht threadsicher ist.
bool ui_post(void (*cb)(void*), void* user_data = nullptr);

// Aktuelles Bild (800×480 RGB565) und Dauer der letzten Übertragung, für UiDebug
const uint16_t* ui_framebuffer();
void ui_flush_stats(uint32_t& us, int& rows);
#ifdef UI_DEBUG
void ui_debug_storm(int x, int y, uint32_t ms, bool alternate);   // Schnelltippen nachstellen
void ui_debug_report();
#endif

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
