// Laufzeit der Browser-Demo: führt die Tasks der Firmware reihum aus und ersetzt
// Display, Touch, Tasten, Fader und Netzwerksuche. Alles andere ist die echte Firmware.
#include <Arduino.h>
#include <WiFi.h>
#include <emscripten.h>
#include <emscripten/fiber.h>
#include <deque>
#include <list>
#include <vector>
#include "config/Config.h"
#include "config/HardwareConfig.h"
#include "debug/UiDebug.h"
#include "hardware/Buttons.h"
#include "hardware/Encoders.h"
#include "hardware/Fader.h"
#include "hardware/FaderTarget.h"
#include "network/ConsoleDiscovery.h"
#include "ui/Lang.h"
#include "ui/Theme.h"
#include "ui/UIManager.h"
#include "ui/views/MainLayout.h"

void setup();
void loop();

static const char* DEMO_CONSOLE = "192.168.4.20";

uint32_t millis() { return (uint32_t)emscripten_get_now(); }

// ── Tasks ────────────────────────────────────────────────────
struct Task {
    emscripten_fiber_t fiber;
    std::vector<char> stack = std::vector<char>(128 * 1024), async = std::vector<char>(32 * 1024);
    void (*fn)(void*);
    void* arg;
    uint32_t wake = 0;
    bool done = false;
};
static std::list<Task> s_tasks;
static Task* s_current = nullptr;
static emscripten_fiber_t s_main;
static char s_mainAsync[32 * 1024];

static void _entry(void* p) {
    Task* t = (Task*)p;
    t->fn(t->arg);
    vTaskDelete(nullptr);
}

BaseType_t xTaskCreate(void (*fn)(void*), const char*, uint32_t, void* arg, int, TaskHandle_t*) {
    Task& t = s_tasks.emplace_back();
    t.fn = fn; t.arg = arg; t.wake = millis();
    emscripten_fiber_init(&t.fiber, _entry, &t, t.stack.data(), t.stack.size(), t.async.data(), t.async.size());
    return pdPASS;
}

void vTaskDelay(uint32_t ms) {
    if (!s_current) return;
    s_current->wake = millis() + ms;
    emscripten_fiber_swap(&s_current->fiber, &s_main);
}

void vTaskDelete(TaskHandle_t) {
    s_current->done = true;
    emscripten_fiber_swap(&s_current->fiber, &s_main);
}

static void _runTasks() {
    for (auto it = s_tasks.begin(); it != s_tasks.end(); ) {
        if ((int32_t)(millis() - it->wake) >= 0) {
            s_current = &*it;
            emscripten_fiber_swap(&s_main, &it->fiber);
            s_current = nullptr;
        }
        it = it->done ? s_tasks.erase(it) : std::next(it);
    }
}

struct QueueShim { size_t depth, size; std::deque<std::vector<char>> items; };
QueueHandle_t xQueueCreate(size_t depth, size_t size) { return new QueueShim{depth, size, {}}; }
BaseType_t xQueueSend(QueueHandle_t q, const void* item, uint32_t) {
    if (q->items.size() >= q->depth) return pdFALSE;
    q->items.emplace_back((const char*)item, (const char*)item + q->size);
    return pdTRUE;
}
BaseType_t xQueueReceive(QueueHandle_t q, void* item, uint32_t) {
    if (q->items.empty()) return pdFALSE;
    memcpy(item, q->items.front().data(), q->size);
    q->items.pop_front();
    return pdTRUE;
}

// ── Display und Touch ────────────────────────────────────────
static uint32_t s_rgba[LCD_H_RES * LCD_V_RES];
static bool s_changed = false;
struct TouchEvent { int16_t x, y; bool down; };
static std::deque<TouchEvent> s_touch;
static std::deque<std::pair<void (*)(void*), void*>> s_jobs;
static lv_indev_t* s_indev = nullptr;

bool ui_post(void (*cb)(void*), void* ud) { s_jobs.emplace_back(cb, ud); return true; }

static void _flush(lv_display_t* disp, const lv_area_t* a, uint8_t* px) {
    const uint16_t* src = (const uint16_t*)px;
    for (int y = a->y1; y <= a->y2; y++)
        for (int x = a->x1; x <= a->x2; x++) {
            uint32_t c = *src++, r = c >> 11, g = c >> 5 & 63, b = c & 31;
            s_rgba[y * LCD_H_RES + x] = 0xFF000000u | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2);
        }
    s_changed = true;
    lv_display_flush_ready(disp);
}

static void _readTouch(lv_indev_t*, lv_indev_data_t* d) {
    static TouchEvent now = {0, 0, false};
    // Bewegungen zusammenfassen, aber jedes Drücken und Loslassen einzeln melden
    while (!s_touch.empty()) {
        bool edge = s_touch.front().down != now.down;
        now = s_touch.front();
        s_touch.pop_front();
        if (edge) break;
    }
    d->point.x = now.x; d->point.y = now.y;
    d->state = now.down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void UIManager::begin() {
    static uint8_t buf[LCD_H_RES * 60 * 2] __attribute__((aligned(4)));
    lv_init();
    lv_tick_set_cb(millis);
    lv_display_t* disp = lv_display_create(LCD_H_RES, LCD_V_RES);
    lv_display_set_flush_cb(disp, _flush);
    lv_display_set_buffers(disp, buf, nullptr, sizeof(buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    s_indev = lv_indev_create();
    lv_indev_set_type(s_indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(s_indev, _readTouch);
    lv_indev_set_display(s_indev, disp);
    lv_timer_pause(lv_indev_get_read_timer(s_indev));
    lv_obj_set_style_bg_color(lv_screen_active(), C_BG, 0);
    lv_obj_set_style_bg_opa(lv_screen_active(), LV_OPA_COVER, 0);
    theme_init(disp);
    MainLayout::instance().build();
}

// ── Bedienteile am Gehäuse ───────────────────────────────────
int64_t web_encoder[2] = {0, 0};
static std::deque<int> s_presses;
static int s_fader = -1;
static uint32_t s_faderTouched = 0;

void Buttons::begin() { _connected = true; }
void Buttons::update() {
    while (!s_presses.empty()) {
        int i = s_presses.front();
        s_presses.pop_front();
        if (i >= 10) { if (_cbLongPress) _cbLongPress(i - 10); }
        else if (_cbPress) _cbPress(i);
    }
}
void Fader::begin() { _connected = true; }
void Fader::update() {
    if (s_fader == _lastLevel) return;
    _lastLevel = s_fader;
    if (_cb) _cb(s_fader);
}
EM_JS(void, _moveFader, (int level), { Module.motor(level); });
bool Fader::hasMotor() const { return true; }
void Fader::follow(int level) {
    // Wer den Fader gerade bewegt, hat Vorrang vor dem Motor
    if (level == _lastLevel || (s_faderTouched && millis() - s_faderTouched < 700)) return;
    s_fader = _lastLevel = level;
    _moveFader(level);
}

// ── Konsole ──────────────────────────────────────────────────
EM_JS(char*, _askConsole, (const char* path), {
    const answer = Module.console(UTF8ToString(path));
    return answer === null ? 0 : stringToNewUTF8(answer);
});

bool demo_response(const char* path, String& out) {
    if (WiFi.status() != WL_CONNECTED || Config::instance().consoleIp != DEMO_CONSOLE) return false;
    char* answer = _askConsole(path);
    if (!answer) return false;
    out = answer;
    free(answer);
    return true;
}
void ui_debug_poll() {}

bool ConsoleDiscovery::start(uint16_t port, DoneCallback done) {
    if (_running || WiFi.status() != WL_CONNECTED) return false;
    _running = true; _port = port; _done = done;
    xTaskCreate(_task, "discovery", 0, this, 1, nullptr);
    return true;
}
void ConsoleDiscovery::_task(void* arg) {
    ConsoleDiscovery& d = *(ConsoleDiscovery*)arg;
    d._count = 0;
    vTaskDelay(3000);
    if (d._port == 8080) strcpy(d._found[d._count++], DEMO_CONSOLE);
    d._running = false;
    ui_post([](void* cb) { ((DoneCallback)cb)(); }, (void*)d._done);
}

// ── Schnittstelle zur Seite ──────────────────────────────────
extern "C" {
EMSCRIPTEN_KEEPALIVE void ui_start(int english) {
    Preferences p;
    p.putString("ssid", "Demo-Buehne");
    p.putString("console_ip", DEMO_CONSOLE);
    p.putUChar("lang", english);
    emscripten_fiber_init_from_current_context(&s_main, s_mainAsync, sizeof(s_mainAsync));
    xTaskCreate([](void*) { setup(); for (;;) loop(); }, "main", 0, nullptr, 1, nullptr);
}
// Einmal je Bild aufrufen. Ein Rückgabewert ginge beim Task-Wechsel verloren, daher ui_changed().
EMSCRIPTEN_KEEPALIVE void ui_tick() {
    _runTasks();
    if (!s_indev) return;
    while (!s_jobs.empty()) {
        auto job = s_jobs.front();
        s_jobs.pop_front();
        job.first(job.second);
    }
    lv_indev_read(s_indev);
    lv_timer_handler();
}
EMSCRIPTEN_KEEPALIVE int ui_changed() { bool c = s_changed; s_changed = false; return c; }
EMSCRIPTEN_KEEPALIVE uint32_t* ui_pixels() { return s_rgba; }
EMSCRIPTEN_KEEPALIVE void ui_touch(int x, int y, int down) {
    s_touch.push_back({(int16_t)std::clamp(x, 0, LCD_H_RES - 1), (int16_t)std::clamp(y, 0, LCD_V_RES - 1), down != 0});
}
EMSCRIPTEN_KEEPALIVE void ui_button(int i, int longPress) { s_presses.push_back(longPress ? i + 10 : i); }
EMSCRIPTEN_KEEPALIVE void ui_fader(int level) { s_fader = level; s_faderTouched = millis(); }
// Was der Fader steuert: FaderMode
EMSCRIPTEN_KEEPALIVE int ui_fader_target() { return FaderTarget::current(); }
EMSCRIPTEN_KEEPALIVE void ui_encoder(int axis, int counts) { web_encoder[axis] += counts; }
EMSCRIPTEN_KEEPALIVE void ui_language(int english) { ui_post([](void* e) { lang_set(e != nullptr); }, (void*)(intptr_t)english); }
EMSCRIPTEN_KEEPALIVE int ui_is_english() { return Config::instance().english; }
EMSCRIPTEN_KEEPALIVE const char* ui_button_label(int i) {
    for (auto& o : BUTTON_OPTIONS) if (Config::instance().btnCmd[i] == o.cmd) return T(o.label);
    return "";
}
}
