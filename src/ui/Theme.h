#pragma once
#include <lvgl.h>

// ═══════════════════════════════════════════════════════════════
//  Theme.h  –  Bedienoberfläche für den dunklen Saal
//
//  Neutrales Pultgrau, damit die Farben der Scheinwerfer wirken.
//  Bernstein heißt immer "ausgewählt / aktiv", Grün heißt GO,
//  Rot heißt Blackout oder Fehler. Sonst keine Farbe.
// ═══════════════════════════════════════════════════════════════

// ── Farb-Palette ─────────────────────────────────────────────
#define C_BG         lv_color_hex(0x15171B)   // Gehäuse
#define C_SURFACE    lv_color_hex(0x20242A)   // Fläche
#define C_SURFACE2   lv_color_hex(0x2F343C)   // Taste
#define C_BORDER     lv_color_hex(0x363C45)
#define C_BORDER_HL  lv_color_hex(0x4C5460)
#define C_ACCENT     lv_color_hex(0xFFB21A)   // Bernstein: ausgewählt / aktiv
#define C_HIGHLIGHT  lv_color_hex(0x43330F)   // Bernstein gedimmt (Flächen)
#define C_ON_ACCENT  lv_color_hex(0x1A1203)   // Text auf Bernstein
#define C_GREEN      lv_color_hex(0x46CF78)
#define C_GREEN_DIM  lv_color_hex(0x1B6B3A)   // GO-Taste
#define C_RED        lv_color_hex(0xF25546)
#define C_RED_DIM    lv_color_hex(0x5E211C)
#define C_TUNGSTEN   lv_color_hex(0xFFE2B0)   // Kanal ohne Farbinfo: Glühlampenweiß
#define C_TEXT       lv_color_hex(0xF1F2F4)
#define C_TEXT_DIM   lv_color_hex(0xAAB1BC)
#define C_MUTED      lv_color_hex(0x757D89)

// ── Schriften (Montserrat + Umlaute, gesetzt in theme_init) ──
extern lv_font_t font_s;    // 14 px  Nebeninfo
extern lv_font_t font_m;    // 16 px  Standard
extern lv_font_t font_l;    // 20 px  Überschrift, Icons
extern lv_font_t font_xl;   // 24 px  Navigation, GO

// ── Layout-Konstanten ────────────────────────────────────────
#define TOPBAR_H     56
#define TABBAR_H     64                            // unten, 6 Tasten mit Icon
#define CONTENT_H    (480 - TOPBAR_H - TABBAR_H)   // 360px
#define CONTENT_W    800
#define TOUCH_H      48                            // Mindesthöhe jeder Schaltfläche

// ── LVGL 9 Kompatibilitäts-Helfer ────────────────────────────
static inline void lv_obj_set_hidden(lv_obj_t* obj, bool hidden) {
    if (hidden) lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

// ── Funktionen ───────────────────────────────────────────────
void theme_init(lv_display_t* disp);
lv_style_t* style_surface();
lv_style_t* style_label_heading();

// Lesbarkeit auf Scheinwerferfarben: gedämpfte Kachelfüllung und passende Schriftfarbe
lv_color_t ui_light_fill(lv_color_t light);
lv_color_t ui_text_on(lv_color_t bg);

// Container ohne Rand, Innenabstand, Rundung und Scrollen
lv_obj_t* ui_box(lv_obj_t* parent, int x, int y, int w, int h, lv_color_t bg);
lv_obj_t* ui_label(lv_obj_t* parent, const char* text, const lv_font_t* font, lv_color_t color);

enum UiButtonKind { BTN_NORMAL, BTN_PRIMARY, BTN_GO };
// Taste mit zentriertem Text. Text-Label = lv_obj_get_child(btn, 0)
lv_obj_t* ui_button(lv_obj_t* parent, const char* text, int w, int h,
                    lv_event_cb_t cb, void* user_data = nullptr, UiButtonKind kind = BTN_NORMAL);
