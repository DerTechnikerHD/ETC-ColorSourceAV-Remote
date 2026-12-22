#include "Theme.h"

static lv_style_t s_btn;
static lv_style_t s_btn_accent;
static lv_style_t s_btn_active;
static lv_style_t s_surface;
static lv_style_t s_surface_accent;
static lv_style_t s_topbar;
static lv_style_t s_tabbar;
static lv_style_t s_label_heading;
static lv_style_t s_label_muted;
static bool       s_initialized = false;

void theme_init() {
    if (s_initialized) return;
    s_initialized = true;

    // ── Standard-Button: dunkel, eckig, Stahl-Rand ──────────────
    lv_style_init(&s_btn);
    lv_style_set_bg_color(&s_btn, C_SURFACE2);
    lv_style_set_bg_opa(&s_btn, LV_OPA_COVER);
    lv_style_set_border_color(&s_btn, C_BORDER_HL);
    lv_style_set_border_width(&s_btn, 1);
    lv_style_set_radius(&s_btn, 2);   // Fast eckig
    lv_style_set_text_color(&s_btn, C_TEXT_DIM);
    lv_style_set_text_font(&s_btn, &lv_font_montserrat_14);
    lv_style_set_pad_hor(&s_btn, 10);
    lv_style_set_pad_ver(&s_btn, 6);

    // ── Akzent-Button: Cyan-Rand, heller Text ─────────────────
    lv_style_init(&s_btn_accent);
    lv_style_set_bg_color(&s_btn_accent, C_ACCENT_DIM);
    lv_style_set_bg_opa(&s_btn_accent, LV_OPA_COVER);
    lv_style_set_border_color(&s_btn_accent, C_ACCENT);
    lv_style_set_border_width(&s_btn_accent, 1);
    lv_style_set_radius(&s_btn_accent, 2);
    lv_style_set_text_color(&s_btn_accent, C_ACCENT);
    lv_style_set_text_font(&s_btn_accent, &lv_font_montserrat_14);
    lv_style_set_pad_hor(&s_btn_accent, 10);
    lv_style_set_pad_ver(&s_btn_accent, 6);

    // ── Toggle aktiv: Rot-Rand für Warnzustand ─────────────────
    lv_style_init(&s_btn_active);
    lv_style_set_bg_color(&s_btn_active, C_RED_DIM);
    lv_style_set_border_color(&s_btn_active, C_RED);
    lv_style_set_border_width(&s_btn_active, 2);
    lv_style_set_text_color(&s_btn_active, C_TEXT);

    // ── Panel / Surface: dunkel + Stahl-Rahmen ─────────────────
    lv_style_init(&s_surface);
    lv_style_set_bg_color(&s_surface, C_SURFACE);
    lv_style_set_bg_opa(&s_surface, LV_OPA_COVER);
    lv_style_set_border_color(&s_surface, C_BORDER);
    lv_style_set_border_width(&s_surface, 1);
    lv_style_set_radius(&s_surface, 2);
    lv_style_set_pad_all(&s_surface, 6);

    // ── Akzent-Surface: Cyan-Rand (für wichtige Panels) ────────
    lv_style_init(&s_surface_accent);
    lv_style_set_bg_color(&s_surface_accent, C_SURFACE);
    lv_style_set_bg_opa(&s_surface_accent, LV_OPA_COVER);
    lv_style_set_border_color(&s_surface_accent, C_ACCENT);
    lv_style_set_border_width(&s_surface_accent, 1);
    lv_style_set_radius(&s_surface_accent, 2);
    lv_style_set_pad_all(&s_surface_accent, 6);

    // ── Top-Bar: Fast-Schwarz + Cyan-Trennlinie unten ──────────
    lv_style_init(&s_topbar);
    lv_style_set_bg_color(&s_topbar, lv_color_hex(0x030609));
    lv_style_set_bg_opa(&s_topbar, LV_OPA_COVER);
    lv_style_set_border_color(&s_topbar, C_ACCENT);
    lv_style_set_border_width(&s_topbar, 1);
    lv_style_set_border_side(&s_topbar, LV_BORDER_SIDE_BOTTOM);
    lv_style_set_radius(&s_topbar, 0);
    lv_style_set_pad_hor(&s_topbar, 8);
    lv_style_set_pad_ver(&s_topbar, 5);

    // ── Tab-Bar: Sehr dunkel ────────────────────────────────────
    lv_style_init(&s_tabbar);
    lv_style_set_bg_color(&s_tabbar, lv_color_hex(0x060C14));
    lv_style_set_bg_opa(&s_tabbar, LV_OPA_COVER);
    lv_style_set_border_color(&s_tabbar, C_BORDER);
    lv_style_set_border_width(&s_tabbar, 1);
    lv_style_set_border_side(&s_tabbar, LV_BORDER_SIDE_BOTTOM);
    lv_style_set_radius(&s_tabbar, 0);
    lv_style_set_pad_all(&s_tabbar, 2);

    // ── Überschrift: Cyan ───────────────────────────────────────
    lv_style_init(&s_label_heading);
    lv_style_set_text_color(&s_label_heading, C_ACCENT);
    lv_style_set_text_font(&s_label_heading, &lv_font_montserrat_16);

    // ── Gedimmter Text ──────────────────────────────────────────
    lv_style_init(&s_label_muted);
    lv_style_set_text_color(&s_label_muted, C_TEXT_DIM);
    lv_style_set_text_font(&s_label_muted, &lv_font_montserrat_14);
}

lv_style_t* style_btn()            { return &s_btn; }
lv_style_t* style_btn_accent()     { return &s_btn_accent; }
lv_style_t* style_btn_active()     { return &s_btn_active; }
lv_style_t* style_surface()        { return &s_surface; }
lv_style_t* style_surface_accent() { return &s_surface_accent; }
lv_style_t* style_topbar()         { return &s_topbar; }
lv_style_t* style_tabbar()         { return &s_tabbar; }
lv_style_t* style_label_heading()  { return &s_label_heading; }
lv_style_t* style_label_muted()    { return &s_label_muted; }
