#pragma once
#include <lvgl.h>

// ═══════════════════════════════════════════════════════════════
//  Theme.h  –  Cyber / Tech Design
//  Neon-Cyan auf Schwarz, eckige Kanten, HUD-Ästhetik
// ═══════════════════════════════════════════════════════════════

// ── Farb-Palette ─────────────────────────────────────────────
#define C_BG         lv_color_hex(0x050A0F)   // Fast-Schwarz (leicht blau)
#define C_SURFACE    lv_color_hex(0x0B1520)   // Panel-Hintergrund (dunkel-blau)
#define C_SURFACE2   lv_color_hex(0x101E2C)   // Etwas heller
#define C_BORDER     lv_color_hex(0x1A2E42)   // Stahl-Blau
#define C_BORDER_HL  lv_color_hex(0x2A4A64)   // Hervorgehobener Rand
#define C_ACCENT     lv_color_hex(0x00D4FF)   // Neon-Cyan  (Hauptakzent)
#define C_ACCENT_DIM lv_color_hex(0x005577)   // Gedimmter Cyan (für Füllflächen)
#define C_HIGHLIGHT  lv_color_hex(0x001C2E)   // Ausgewählt – dunkles Cyan-Blau
#define C_GREEN      lv_color_hex(0x00FF88)   // Neon-Grün  (GO / Verbunden)
#define C_GREEN_DIM  lv_color_hex(0x00593A)   // Gedimmtes Neon-Grün
#define C_RED        lv_color_hex(0xFF0044)   // Neon-Rot   (Blackout / Fehler)
#define C_RED_DIM    lv_color_hex(0x660022)   // Gedimmtes Neon-Rot
#define C_ORANGE     lv_color_hex(0xFF8C00)   // Neon-Orange (Audio)
#define C_PURPLE     lv_color_hex(0xAA00FF)   // Neon-Lila  (Video)
#define C_CYAN       lv_color_hex(0x00BBFF)   // Helles Cyan (Info)
#define C_TEXT       lv_color_hex(0xC8E0FF)   // Kühles Weiß (blaustichig)
#define C_TEXT_DIM   lv_color_hex(0x4A6E8A)   // Gedimmter Text
#define C_MUTED      lv_color_hex(0x1E3348)   // Sehr gedimmt
#define C_INACTIVE   lv_color_hex(0x070D14)   // Inaktiv-Hintergrund

// ── Layout-Konstanten ────────────────────────────────────────
#define TOPBAR_H     48
#define TABBAR_H     44
#define CONTENT_H    (480 - TOPBAR_H - TABBAR_H)   // 388px
#define CONTENT_W    800

// ── Channel-Grid (dynamisch in ChannelsView) ─────────────────
#define CH_GAP        3
#define CH_SIDE_W   148
#define CH_GRID_W   (CONTENT_W - CH_SIDE_W - CH_GAP)

// ── LVGL 9 Kompatibilitäts-Helfer ────────────────────────────
static inline void lv_obj_set_hidden(lv_obj_t* obj, bool hidden) {
    if (hidden) lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

// ── Funktionen ───────────────────────────────────────────────
void theme_init();
lv_style_t* style_btn();
lv_style_t* style_btn_accent();       // Primärer Akzent-Button
lv_style_t* style_btn_active();       // Toggle-Button aktiv (rot)
lv_style_t* style_surface();
lv_style_t* style_surface_accent();   // Panel mit Cyan-Rand
lv_style_t* style_topbar();
lv_style_t* style_tabbar();
lv_style_t* style_label_heading();
lv_style_t* style_label_muted();
