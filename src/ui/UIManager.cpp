#include "UIManager.h"
#include "../config/HardwareConfig.h"
#include "BounceBuffer.h"
#include "Theme.h"
#include "views/MainLayout.h"
#include <esp_lcd_panel_rgb.h>
#include <esp_lcd_panel_ops.h>
#include <esp32s3/rom/cache.h>
#ifdef UI_DEBUG
#include <esp_async_memcpy.h>
#endif
#include <Wire.h>
#include "../hardware/I2CBus.h"
#include <driver/gpio.h>
#include <driver/ledc.h>
#include <TAMC_GT911.h>

#define LVGL_BUF_LINES  10
static lv_color_t* _buf1 = nullptr;
static lv_color_t* _buf2 = nullptr;

static esp_lcd_panel_handle_t _panel_handle = nullptr;
static SemaphoreHandle_t      _vsync_sem    = nullptr;

// Unsichtbarer zweiter Bildspeicher im PSRAM, siehe _lvgl_flush_cb()
static uint16_t* _back = nullptr;
static bool      _bounce = false;
static bool      _row_dirty[LCD_V_RES] = {};
static uint32_t  _last_copy_us = 0;
static int       _last_copy_rows = 0;

const uint16_t* ui_framebuffer() { return _back; }
void ui_flush_stats(uint32_t& us, int& rows) { us = _last_copy_us; rows = _last_copy_rows; }

// ── UI-Aufträge aus anderen Tasks ─────────────────────────────
struct UiJob { void (*cb)(void*); void* ud; };
static QueueHandle_t _ui_queue = nullptr;

bool ui_post(void (*cb)(void*), void* user_data) {
    if (!_ui_queue) return false;
    UiJob job{cb, user_data};
    return xQueueSend(_ui_queue, &job, pdMS_TO_TICKS(50)) == pdTRUE;
}

static bool IRAM_ATTR _on_frame_trans_done(esp_lcd_panel_handle_t,
                                            esp_lcd_rgb_panel_event_data_t*,
                                            void* user_ctx) {
    BaseType_t woken = pdFALSE;
#ifdef UI_DEBUG
    bounce_frame_end();
#endif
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

// Das Display liest per DMA am Cache vorbei: geänderte Zeilen vorher ins PSRAM schreiben
static void _write_back_dirty(uint16_t* fb) {
    for (int y = 0; y < LCD_V_RES; ) {
        if (!_row_dirty[y]) { y++; continue; }
        int y0 = y;
        while (y < LCD_V_RES && _row_dirty[y]) y++;
        Cache_WriteBack_Addr((uint32_t)(fb + y0 * LCD_H_RES), (y - y0) * LCD_H_RES * 2);
    }
}

#ifdef UI_DEBUG
static uint32_t _storm_until = 0, _stale_frames = 0, _checked = 0;
static int _stale_rows = 0, _stale_first = LCD_V_RES, _stale_last = -1;

// Liest den Bildspeicher per DMA, also so wie das Display, und vergleicht mit der Sicht der CPU
static void _check_stale(const uint16_t* fb) {
    static async_memcpy_t mcp = nullptr;
    static uint8_t* line = nullptr;
    static SemaphoreHandle_t done = xSemaphoreCreateBinary();
    if (!mcp) {
        async_memcpy_config_t mc = ASYNC_MEMCPY_DEFAULT_CONFIG();
        mc.psram_trans_align = 64;
        if (esp_async_memcpy_install(&mc, &mcp) != ESP_OK) { Serial.println("[UiDebug] kein DMA frei"); return; }
        line = (uint8_t*)heap_caps_malloc(LCD_H_RES * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    }
    int rows = 0;
    // Von unten nach oben: Zuletzt kopierte Zeilen zuerst, sonst verdrängt das Lesen sie aus dem Cache
    for (int y = LCD_V_RES - 1; y >= 0; y--) {
        esp_async_memcpy(mcp, line, (void*)(fb + y * LCD_H_RES), LCD_H_RES * 2,
            [](async_memcpy_t, async_memcpy_event_t*, void* s) { BaseType_t w = 0; xSemaphoreGiveFromISR((SemaphoreHandle_t)s, &w); return w == pdTRUE; }, done);
        if (!xSemaphoreTake(done, pdMS_TO_TICKS(50))) { Serial.println("[UiDebug] DMA haengt"); return; }
        if (memcmp(line, fb + y * LCD_H_RES, LCD_H_RES * 2) == 0) continue;
        rows++;
        if (y < _stale_first) _stale_first = y;
        if (y > _stale_last) _stale_last = y;
    }
    _checked++;
    if (rows) _stale_frames++;
    if (rows > _stale_rows) _stale_rows = rows;
}
#endif

// ── Display-Flush ─────────────────────────────────────────────
void UIManager::_lvgl_flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map) {
    // LVGL zeichnet in Streifen. Die kommen in den unsichtbaren Bildspeicher, erst
    // das fertige Bild wird zwischen zwei Bildern umgeschaltet (kein Flackern).
    const int w = area->x2 - area->x1 + 1;
    const uint16_t* src = (const uint16_t*)px_map;
    for (int y = area->y1; y <= area->y2; y++, src += w) {
        memcpy(_back + y * LCD_H_RES + area->x1, src, w * sizeof(uint16_t));
        _row_dirty[y] = true;
    }

    if (lv_display_flush_is_last(disp)) {
        uint32_t t0 = micros();
        int rows = 0;
        for (int y = 0; y < LCD_V_RES; y++) rows += _row_dirty[y];

        if (_bounce) {
            uint16_t* shown = (uint16_t*)bounce_shown();
            _write_back_dirty(_back);
            bounce_show(_back);
            do {
                xSemaphoreTake(_vsync_sem, 0);
                xSemaphoreTake(_vsync_sem, pdMS_TO_TICKS(50));
            } while (bounce_shown() != _back);
#ifdef UI_DEBUG
            if ((int32_t)(_storm_until - millis()) > 0) _check_stale(_back);
#endif
            // Der alte Speicher ist jetzt frei: auf denselben Stand bringen
            for (int y = 0; y < LCD_V_RES; y++) {
                if (!_row_dirty[y]) continue;
                memcpy(shown + y * LCD_H_RES, _back + y * LCD_H_RES, LCD_H_RES * 2);
                if (y % 4 == 3) delayMicroseconds(60);   // dem Display Luft am PSRAM lassen
            }
            // Sonst liegen die letzten Zeilen nur im Cache, und das Display zeigt dort beim
            // nächsten Umschalten noch den alten Inhalt
            _write_back_dirty(shown);
            _back = shown;
        } else {
            for (int y = 0; y < LCD_V_RES; y++)
                if (_row_dirty[y]) esp_lcd_panel_draw_bitmap(_panel_handle, 0, y, LCD_H_RES, y + 1, _back + y * LCD_H_RES);
        }
        memset(_row_dirty, 0, sizeof(_row_dirty));
        _last_copy_us = micros() - t0;
        _last_copy_rows = rows;
    }
    lv_display_flush_ready(disp);
}

#ifdef UI_DEBUG
// Nachgestelltes Schnelltippen: 90 ms drücken, 60 ms loslassen
static uint32_t _garbage = 0, _reads = 0;
static int _storm_x = 0, _storm_y = 0;
static bool _storm_alt = false;
void ui_debug_storm(int x, int y, uint32_t ms, bool alternate) {
    _storm_x = x; _storm_y = y; _storm_alt = alternate; _storm_until = millis() + ms;
}
void ui_debug_report() {
    // Gegenprobe: eine Zeile ändern, ohne sie ins PSRAM zu schreiben. Das muss auffallen.
    uint32_t c = _checked, f = _stale_frames; int r = _stale_rows, a = _stale_first, z = _stale_last;
    _stale_rows = 0;
    uint16_t* row = _back + 470 * LCD_H_RES;
    for (int i = 0; i < LCD_H_RES; i++) row[i] ^= 0xFFFF;
    _check_stale(_back);
    for (int i = 0; i < LCD_H_RES; i++) row[i] ^= 0xFFFF;
    Serial.printf("[UiDebug] Gegenprobe: %d Zeilen erkannt\n", _stale_rows);
    _checked = c; _stale_frames = f; _stale_rows = r; _stale_first = a; _stale_last = z;
    Serial.printf("[UiDebug] %u von %u Bildern mit veralteten Zeilen (max %d, Zeile %d-%d), Touch: %u von %u Antworten unsinnig\n",
        (unsigned)_stale_frames, (unsigned)_checked, _stale_rows, _stale_first, _stale_last, (unsigned)_garbage, (unsigned)_reads);
    _garbage = _reads = _stale_frames = _checked = 0;
    _stale_rows = 0; _stale_first = LCD_V_RES; _stale_last = -1;
}
#endif

// ── Touch-Callback für LVGL ───────────────────────────────────
void UIManager::_lvgl_touch_cb(lv_indev_t* indev, lv_indev_data_t* data) {
    {   // Bus gerade von einem Modul belegt: letzter Stand gilt weiter
        I2CBus::Lock lock(I2C_WAIT_MS);
        if (lock) _ts.read();
    }
#ifdef UI_DEBUG
    _reads++;
    if (_ts.touches > 5) _garbage++;
    if ((int32_t)(_storm_until - millis()) > 0) {
        bool down = millis() % 150 < 90;
        bool other = _storm_alt && millis() / 150 % 2;    // jeder zweite Tipp auf "Ton aus"
        data->point.x = other ? 430 : _storm_x; data->point.y = other ? 28 : _storm_y;
        data->state = down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
        return;
    }
#endif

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
#ifdef UI_DEBUG
    // Jede echte Berührung melden: So fallen falsche Berührungen auf
    static uint32_t since = 0;
    if (_ts.isTouched && !since) {
        since = millis();
        Serial.printf("[Touch] an  %d,%d (roh %d,%d, %d Finger)\n", _last_touch_x, _last_touch_y, _ts.points[0].x, _ts.points[0].y, _ts.touches);
    } else if (!_ts.isTouched && since) {
        Serial.printf("[Touch] aus %d,%d nach %u ms\n", _last_touch_x, _last_touch_y, (unsigned)(millis() - since));
        since = 0;
    }
#endif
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
    // Die Displayleitungen stören das WLAN (2,4 GHz). Schwächste Treiberstufe:
    // Antwortzeit im Test 24 statt 84 ms, in ungünstigen Fällen sonst Paketverlust.
    for (int pin : data_pins) gpio_set_drive_capability((gpio_num_t)pin, GPIO_DRIVE_CAP_0);
    for (int pin : {PIN_LCD_DE, PIN_LCD_HSYNC, PIN_LCD_VSYNC, PIN_LCD_PCLK})
        gpio_set_drive_capability((gpio_num_t)pin, GPIO_DRIVE_CAP_0);

    ESP_ERROR_CHECK(esp_lcd_panel_reset(_panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(_panel_handle));

    // PSRAM-Framebuffer mit Schwarz initialisieren
    static uint16_t blackLine[LCD_H_RES] = {};
    for (int y = 0; y < LCD_V_RES; y++) {
        esp_lcd_panel_draw_bitmap(_panel_handle, 0, y, LCD_H_RES, y + 1, blackLine);
    }

    _bounce = bounce_begin();
    if (!_bounce) Serial.println("[UIManager] Display-Vorratspuffer nicht aktiv, Bild kann zittern");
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
    _ui_queue = xQueueCreate(32, sizeof(UiJob));

    _initDisplay();
    _initTouch();

    const size_t bufBytes = LCD_H_RES * LVGL_BUF_LINES * sizeof(lv_color_t);
    _buf1 = (lv_color_t*)heap_caps_malloc(bufBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    _buf2 = (lv_color_t*)heap_caps_malloc(bufBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);

    _back = (uint16_t*)heap_caps_aligned_calloc(64, LCD_H_RES * LCD_V_RES, sizeof(uint16_t), MALLOC_CAP_SPIRAM);

    if (!_buf1 || !_buf2 || !_back) {
        Serial.printf("[UIManager] FEHLER: malloc! SRAM frei=%u\n",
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

    theme_init(disp);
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

    UiJob job;
    for (;;) {
        while (xQueueReceive(_ui_queue, &job, 0) == pdTRUE) job.cb(job.ud);
        lv_timer_handler();
        if (_indev) lv_indev_read(_indev);
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
