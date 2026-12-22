#pragma once
#include <stdint.h>

// ── Vorratspuffer für das Display ─────────────────────────────
// Das Bild liegt im PSRAM, das sich Display, CPU und WLAN teilen. Kommt der
// Speicher kurz nicht nach, verrutscht ein einzelnes Bild (Zittern). Deshalb
// liest das Display aus zwei kleinen Puffern im internen RAM, die ein
// Interrupt jeweils ein paar Zeilen im Voraus aus dem PSRAM nachfüllt.
//
// Der RGB-Treiber von IDF 4.4 kann das nicht selbst (erst IDF 5). Wir hängen
// deshalb nach esp_lcd_panel_init() seine DMA-Kette um.
bool bounce_begin();
uint16_t* bounce_framebuffer();               // Bildspeicher des Treibers

// Ab dem nächsten Bild diesen Bildspeicher zeigen. Der bisherige ist frei, sobald
// bounce_shown() ihn nicht mehr nennt und das Bildende vorbei ist.
void bounce_show(const uint16_t* fb);
const uint16_t* bounce_shown();

#ifdef UI_DEBUG
struct BounceStats { uint32_t frames, starved, worst, fills, late, failed, tooSlow, maxFillUs, sumFillUs; };
BounceStats bounce_stats();       // liest und setzt zurück
void bounce_frame_end();          // im Bildende-Interrupt aufrufen
#endif
