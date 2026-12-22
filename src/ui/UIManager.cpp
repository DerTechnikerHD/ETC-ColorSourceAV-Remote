#include "UIManager.h"
#include "../config/HardwareConfig.h"
#include "Theme.h"
#include "views/MainLayout.h"
#include <esp_lcd_panel_rgb.h>
#include <esp_lcd_panel_ops.h>
#include <Wire.h>
#include <driver/ledc.h>
#include <TAMC_GT911.h>

#define LVGL_BUF_LINES  10
static lv_color_t* _buf1 = nullptr;
static lv_color_t* _buf2 = nullptr;

static esp_lcd_panel_handle_t _panel_handle = nullptr;
static SemaphoreHandle_t      _vsync_sem    = nullptr;

static bool IRAM_ATTR _on_frame_trans_done(esp_lcd_panel_handle_t,
                                            esp_lcd_rgb_panel_event_data_t*,
                                            void* user_ctx) {
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR((SemaphoreHandle_t)user_ctx, &woken);
    return woken == pdTRUE;
}

// ── GT911 Touch (TAMC_GT911 Library) ──────────────────────────
// Bug in der Library: calculateChecksum() benutzt uninitialisierte Variable
// → GT911 lehnt neue Config ab und behält Werks-Range (480×272).
// Workaround: Echte X_max/Y_max nach begin() auslesen und Koordinaten skalieren.
static TAMC_GT911 _ts(PIN_TOUCH_SDA, PIN_TOUCH_SCL, PIN_TOUCH_INT, PIN_TOUCH_RST,
                      LCD_H_RES, LCD_V_RES);
static int16_t _last_touch_x = 0, _last_touch_y = 0;
static uint16_t _gt_xmax = LCD_H_RES;  // wird in _initTouch() aus GT911-Config gelesen
static uint16_t _gt_ymax = LCD_V_RES;

// ── Display-Flush ─────────────────────────────────────────────
void UIManager::_lvgl_flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map) {
    esp_lcd_panel_draw_bitmap(
        _panel_handle,
        area->x1, area->y1, area->x2 + 1, area->y2 + 1,
        (uint16_t*)px_map);

    if (lv_display_flush_is_last(disp)) {
        xSemaphoreTake(_vsync_sem, pdMS_TO_TICKS(50));
    }
    lv_display_flush_ready(disp);
}

// ── Touch-Callback für LVGL ───────────────────────────────────
void UIManager::_lvgl_touch_cb(lv_indev_t* indev, lv_indev_data_t* data) {
    _ts.read();

    // Koordinaten immer setzen – auch bei RELEASED (letzter Punkt),
    // damit LVGL den Hit-Test am richtigen Objekt durchführt.
    data->point.x = _last_touch_x;
    data->point.y = _last_touch_y;

    if (_ts.isTouched) {
        // Rohkoordinaten vom GT911 auf Bildschirm-Pixel skalieren
        // (GT911 behält Werks-Range wegen Library-Checksum-Bug)
        int32_t rx = _ts.points[0].x;
        int32_t ry = _ts.points[0].y;
        _last_touch_x = (int16_t)((rx * LCD_H_RES) / _gt_xmax);
        _last_touch_y = (int16_t)((ry * LCD_V_RES) / _gt_ymax);
        if (_last_touch_x >= LCD_H_RES) _last_touch_x = LCD_H_RES - 1;
        if (_last_touch_y >= LCD_V_RES) _last_touch_y = LCD_V_RES - 1;
        data->point.x = _last_touch_x;
        data->point.y = _last_touch_y;
        data->state   = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

// ── Display initialisieren ────────────────────────────────────
void UIManager::_initDisplay() {
    ledcSetup(0, 5000, 8);
    ledcAttachPin(PIN_LCD_BL, 0);
    ledcWrite(0, 200);

    _vsync_sem = xSemaphoreCreateBinary();

    esp_lcd_rgb_panel_config_t cfg = {};
    cfg.clk_src                       = LCD_CLK_SRC_PLL160M;
    cfg.timings.pclk_hz               = LCD_CLK_HZ;
    cfg.timings.h_res                 = LCD_H_RES;
    cfg.timings.v_res                 = LCD_V_RES;
    cfg.timings.hsync_back_porch      = 8;
    cfg.timings.hsync_front_porch     = 8;
    cfg.timings.hsync_pulse_width     = 4;
    cfg.timings.vsync_back_porch      = 8;
    cfg.timings.vsync_front_porch     = 8;
    cfg.timings.vsync_pulse_width     = 4;
    cfg.timings.flags.pclk_active_neg = true;
    cfg.data_width                    = 16;
    cfg.psram_trans_align             = 64;
    cfg.sram_trans_align              = 4;
    cfg.hsync_gpio_num                = PIN_LCD_HSYNC;
    cfg.vsync_gpio_num                = PIN_LCD_VSYNC;
    cfg.de_gpio_num                   = PIN_LCD_DE;
    cfg.pclk_gpio_num                 = PIN_LCD_PCLK;
    int data_pins[] = LCD_DATA_PINS;
    for (int i = 0; i < 16; i++) cfg.data_gpio_nums[i] = data_pins[i];
    cfg.disp_gpio_num       = -1;
    cfg.on_frame_trans_done = _on_frame_trans_done;
    cfg.user_ctx            = _vsync_sem;
    cfg.flags.fb_in_psram   = true;

    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&cfg, &_panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(_panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(_panel_handle));

    // PSRAM-Framebuffer mit Schwarz initialisieren
    static uint16_t blackLine[LCD_H_RES] = {};
    for (int y = 0; y < LCD_V_RES; y++) {
        esp_lcd_panel_draw_bitmap(_panel_handle, 0, y, LCD_H_RES, y + 1, blackLine);
    }
}

// ── I2C-Bus-Recovery: SCL 9× toggeln um festgeklemmten Bus zu lösen ─────────
static void _i2c_bus_recover() {
    pinMode(PIN_TOUCH_SCL, OUTPUT);
    pinMode(PIN_TOUCH_SDA, INPUT_PULLUP);
    for (int i = 0; i < 9; i++) {
        digitalWrite(PIN_TOUCH_SCL, LOW);  delayMicroseconds(5);
        digitalWrite(PIN_TOUCH_SCL, HIGH); delayMicroseconds(5);
    }
    // STOP-Sequenz
    pinMode(PIN_TOUCH_SDA, OUTPUT);
    digitalWrite(PIN_TOUCH_SDA, LOW);  delayMicroseconds(5);
    digitalWrite(PIN_TOUCH_SCL, HIGH); delayMicroseconds(5);
    digitalWrite(PIN_TOUCH_SDA, HIGH); delayMicroseconds(5);
}

// ── Touch initialisieren ──────────────────────────────────────
void UIManager::_initTouch() {
    Serial.println("[Touch] Init GT911...");

    // Bus-Recovery: löst I2C-Klemmer nach Power-On/RST-Impuls
    _i2c_bus_recover();

    _ts.begin();
    _ts.setRotation(ROTATION_INVERTED);
    Wire.setClock(400000);

    // Echte X_max/Y_max aus Config-Register lesen (TAMC-Library schreibt Config oft fehlerhaft)
    Wire.beginTransmission(0x5D);
    Wire.write(0x80); Wire.write(0x48);
    if (Wire.endTransmission(false) == 0) {
        Wire.requestFrom((uint8_t)0x5D, (uint8_t)4);
        if (Wire.available() >= 4) {
            uint16_t xm = Wire.read() | (Wire.read() << 8);
            uint16_t ym = Wire.read() | (Wire.read() << 8);
            if (xm > 0 && ym > 0) {
                _gt_xmax = xm;
                _gt_ymax = ym;
            }
        }
    }
    Serial.printf("[Touch] GT911 bereit. X_max=%u Y_max=%u (Skalierung auf %d×%d)\n",
                  _gt_xmax, _gt_ymax, LCD_H_RES, LCD_V_RES);
}

// ── Hauptinitialisierung ──────────────────────────────────────
void UIManager::begin() {
    _initDisplay();
    _initTouch();

    const size_t bufBytes = LCD_H_RES * LVGL_BUF_LINES * sizeof(lv_color_t);
    _buf1 = (lv_color_t*)heap_caps_malloc(bufBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    _buf2 = (lv_color_t*)heap_caps_malloc(bufBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);

    if (!_buf1 || !_buf2) {
        Serial.printf("[UIManager] FEHLER: SRAM malloc! frei=%u\n",
                      (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
        for (;;) vTaskDelay(1000);
    }

    lv_init();

    // KRITISCH (LVGL v9): Tick-Quelle registrieren.
    // LV_TICK_CUSTOM aus lv_conf.h ist v8-Erbe und wird in v9 ignoriert.
    // Ohne diese Zeile bleibt lv_tick_get()=0 → Render-Timer feuert nie → kein Re-Render.
    lv_tick_set_cb([]() -> uint32_t { return millis(); });

    // Display erstellen
    lv_display_t* disp = lv_display_create(LCD_H_RES, LCD_V_RES);
    lv_display_set_flush_cb(disp, _lvgl_flush_cb);
    lv_display_set_buffers(disp, _buf1, _buf2, bufBytes, LV_DISPLAY_RENDER_MODE_PARTIAL);

    // Touch-Eingabegerät – explizit dem Display zuordnen
    lv_indev_t* indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, _lvgl_touch_cb);
    lv_indev_set_display(indev, disp);
    lv_indev_set_scroll_limit(indev, 70);  // >50px X-Quantisierungsschritt dieses Boards
    _indev = indev;
    _disp  = disp;

    lv_obj_set_style_bg_color(lv_screen_active(), C_BG, 0);
    lv_obj_set_style_bg_opa(lv_screen_active(), LV_OPA_COVER, 0);

    theme_init();
    MainLayout::instance().build();

    xTaskCreatePinnedToCore(uiTaskEntry, "UITask", 16384, this, 5, nullptr, 1);
}

void UIManager::uiTaskEntry(void* param) {
    static_cast<UIManager*>(param)->_runTask();
}

void UIManager::_runTask() {
    // Indev-Timer pausieren – wir rufen lv_indev_read() direkt auf
    lv_timer_t* rdTimer = lv_indev_get_read_timer(_indev);
    if (rdTimer) lv_timer_pause(rdTimer);

    for (;;) {
        lv_timer_handler();
        if (_indev) lv_indev_read(_indev);
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
