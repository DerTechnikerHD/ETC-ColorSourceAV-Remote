#include "BounceBuffer.h"
#include "../config/HardwareConfig.h"
#include <Arduino.h>
#include <esp_async_memcpy.h>
#include <esp_heap_caps.h>
#include <esp_intr_alloc.h>
#include <hal/dma_types.h>
#include <soc/gdma_struct.h>
#include <soc/periph_defs.h>

static const int LINES      = 16;                       // Zeilen je Puffer (≈ 0,8 ms Vorrat)
static const int CHUNKS     = LCD_V_RES / LINES;        // muss gerade sein
static const int CHUNK_SIZE = LCD_H_RES * LINES * 2;
static const int PARTS      = 8;                        // ein DMA-Glied fasst max. 4095 Byte
static const int PART_SIZE  = CHUNK_SIZE / PARTS;
static const int LCD_CAM_PERIPH = 5;                    // GDMA-Kennung des Display-Ausgangs
static const uint32_t EOF_BIT = BIT(1);
static_assert(CHUNKS % 2 == 0 && PART_SIZE <= 4092 && PART_SIZE % 4 == 0, "Puffergröße passt nicht");

static int               s_ch   = -1;
static uint8_t*          s_fb   = nullptr;    // Bildspeicher des Treibers (PSRAM)
static const uint8_t* volatile s_shown = nullptr;   // wird gerade gezeigt
static const uint8_t* volatile s_next  = nullptr;   // ab dem nächsten Bild
static uint8_t*          s_buf[2] = {};
static dma_descriptor_t* s_desc = nullptr;    // eigene Kette
static dma_descriptor_t* s_head = nullptr;    // erstes Glied des Treibers, dort startet jedes Bild

#ifdef UI_DEBUG
static volatile BounceStats s_st;
#endif

// Kopieren per DMA: Die CPU bräuchte dafür bis zu 1,5 ms, erlaubt sind 0,5 ms
static async_memcpy_t s_mcp = nullptr;

static bool _copied(async_memcpy_t, async_memcpy_event_t*, void* t0) {
#ifdef UI_DEBUG
    uint32_t us = (uint32_t)esp_timer_get_time() - (uint32_t)(uintptr_t)t0;
    if (us > s_st.maxFillUs) s_st.maxFillUs = us;
    // Nach zwei Puffern (je 16 Zeilen à 51 µs) wäre die letzte Zeile schon gezeigt
    if (us > 2 * LINES * 51) s_st.tooSlow++;
    s_st.sumFillUs += us;
    s_st.fills++;
#endif
    return false;
}

static inline void _fill(int chunk) {
    if (chunk == 0) s_shown = s_next;         // nur zwischen zwei Bildern wechseln
    void* arg = nullptr;
#ifdef UI_DEBUG
    arg = (void*)(uintptr_t)(uint32_t)esp_timer_get_time();
#endif
    if (esp_async_memcpy(s_mcp, s_buf[chunk & 1], (void*)(s_shown + chunk * CHUNK_SIZE), CHUNK_SIZE, _copied, arg) != ESP_OK) {
#ifdef UI_DEBUG
        s_st.failed++;
#endif
    }
}

// Puffer von Abschnitt i ist gesendet → Abschnitt i+2 hineinlegen. Die Nummer kommt
// aus der DMA-Kette selbst: Ein verspäteter Interrupt kostet höchstens ein paar
// Zeilen in einem Bild und kann das Bild nie dauerhaft verschieben.
static void _isr(void*) {
    static int last = CHUNKS - 1;
    auto& out = GDMA.channel[s_ch].out;
    out.int_clr.val = EOF_BIT;
    int part = (dma_descriptor_t*)out.eof_des_addr - s_desc;
    if (part < 0 || part >= CHUNKS * PARTS) return;     // noch die Kette des Treibers
    int i = part / PARTS;
    if (i != last && i != (last + 1) % CHUNKS) {        // ein Interrupt ging verloren
        _fill((i + 1) % CHUNKS);
#ifdef UI_DEBUG
        s_st.late++;
#endif
    }
    _fill((i + 2) % CHUNKS);
    last = i;
}

bool bounce_begin() {
    for (int i = 0; i < 5; i++)
        if (GDMA.channel[i].out.peri_sel.sel == LCD_CAM_PERIPH) s_ch = i;
    if (s_ch < 0) return false;

    s_head = (dma_descriptor_t*)(0x3FC00000 | GDMA.channel[s_ch].out.link.addr);
    s_fb = (uint8_t*)s_head->buffer;
    s_shown = s_next = s_fb;

    s_buf[0] = (uint8_t*)heap_caps_malloc(CHUNK_SIZE, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    s_buf[1] = (uint8_t*)heap_caps_malloc(CHUNK_SIZE, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    s_desc   = (dma_descriptor_t*)heap_caps_calloc(CHUNKS * PARTS, sizeof(dma_descriptor_t),
                                                   MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    if (!s_buf[0] || !s_buf[1] || !s_desc) return false;

    const int n = CHUNKS * PARTS;
    for (int i = 0; i < n; i++) {
        s_desc[i].dw0.size    = PART_SIZE;
        s_desc[i].dw0.length  = PART_SIZE;
        s_desc[i].dw0.suc_eof = (i % PARTS == PARTS - 1);
        s_desc[i].dw0.owner   = DMA_DESCRIPTOR_BUFFER_OWNER_DMA;
        s_desc[i].buffer      = s_buf[(i / PARTS) & 1] + (i % PARTS) * PART_SIZE;
        s_desc[i].next        = (i < n - 1) ? &s_desc[i + 1] : nullptr;
    }

    async_memcpy_config_t mc = ASYNC_MEMCPY_DEFAULT_CONFIG();
    mc.backlog = 32;                          // 7 Glieder je Abschnitt, bis zu 4 Aufträge
    mc.psram_trans_align = 64;
    if (esp_async_memcpy_install(&mc, &s_mcp) != ESP_OK) return false;
    _fill(0);
    _fill(1);

    // Interrupt auf Core 0, damit LVGL auf Core 1 seine Rechenzeit behält
    static volatile int result;
    result = -1;
    xTaskCreatePinnedToCore([](void*) {
        auto& out = GDMA.channel[s_ch].out;
        out.conf1.out_check_owner = 0;       // Glieder werden jedes Bild wiederverwendet
        out.conf0.out_auto_wrback = 0;
        out.int_clr.val = EOF_BIT;
        result = esp_intr_alloc(ETS_DMA_OUT_CH0_INTR_SOURCE + s_ch, ESP_INTR_FLAG_LEVEL3, _isr, nullptr, nullptr);
        if (result == ESP_OK) {
            out.int_ena.val |= EOF_BIT;
            *s_head = s_desc[0];             // ab dem nächsten Bild aus den Puffern
        }
        vTaskDelete(nullptr);
    }, "bounce", 3072, nullptr, 10, nullptr, 0);
    while (result == -1) vTaskDelay(1);
    return result == ESP_OK;
}

uint16_t* bounce_framebuffer() { return (uint16_t*)s_fb; }
void bounce_show(const uint16_t* fb) { s_next = (const uint8_t*)fb; }
const uint16_t* bounce_shown() { return (const uint16_t*)s_shown; }

#ifdef UI_DEBUG
BounceStats bounce_stats() {
    BounceStats r;
    memcpy(&r, (const void*)&s_st, sizeof(r));
    memset((void*)&s_st, 0, sizeof(r));
    return r;
}

// Hat das Display alle Punkte ausgegeben, müssen auch alle Daten abgeholt sein.
// Ein Rest im FIFO heißt: Unterwegs fehlten Daten, das Bild ist verrutscht.
void bounce_frame_end() {
    if (s_ch < 0) return;
    auto& out = GDMA.channel[s_ch].out;
    s_st.frames++;
    uint32_t rest = out.outfifo_status.outfifo_cnt_l1 + out.outfifo_status.outfifo_cnt_l2 + out.outfifo_status.outfifo_cnt_l3;
    if (rest) s_st.starved++;
    if (rest > s_st.worst) s_st.worst = rest;
}
#endif
