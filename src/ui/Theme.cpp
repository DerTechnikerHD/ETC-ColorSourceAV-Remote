#include "Theme.h"
#include "Lang.h"

extern "C" {
extern const lv_font_t font_umlaut_14, font_umlaut_16, font_umlaut_20, font_umlaut_24;
}

lv_font_t font_s, font_m, font_l, font_xl;

static lv_style_t s_surface;
static lv_style_t s_label_heading;

static void _font(lv_font_t& dst, const lv_font_t& base, const lv_font_t& umlauts) {
    dst = base;
    dst.fallback = &umlauts;
}

void theme_init(lv_display_t* disp) {
    _font(font_s,  lv_font_montserrat_14, font_umlaut_14);
    _font(font_m,  lv_font_montserrat_16, font_umlaut_16);
    _font(font_l,  lv_font_montserrat_20, font_umlaut_20);
    _font(font_xl, lv_font_montserrat_24, font_umlaut_24);

    // Dunkles Grundthema, damit auch Tastatur, Dropdown und Slider passen
    lv_display_set_theme(disp, lv_theme_default_init(disp, C_ACCENT, C_GREEN, true, &font_m));

    lv_style_init(&s_surface);
    lv_style_set_bg_color(&s_surface, C_SURFACE);
    lv_style_set_bg_opa(&s_surface, LV_OPA_COVER);
    lv_style_set_border_color(&s_surface, C_BORDER);
    lv_style_set_border_width(&s_surface, 1);
    lv_style_set_radius(&s_surface, 6);
    lv_style_set_pad_all(&s_surface, 6);

    lv_style_init(&s_label_heading);
    lv_style_set_text_color(&s_label_heading, C_TEXT);
    lv_style_set_text_font(&s_label_heading, &font_l);
}

lv_style_t* style_surface()        { return &s_surface; }
lv_style_t* style_label_heading()  { return &s_label_heading; }

lv_obj_t* ui_box(lv_obj_t* parent, int x, int y, int w, int h, lv_color_t bg) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, bg, 0);
    lv_obj_set_style_border_width(o, 0, 0);
    lv_obj_set_style_pad_all(o, 0, 0);
    lv_obj_set_style_radius(o, 0, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

lv_obj_t* ui_label(lv_obj_t* parent, const char* text, const lv_font_t* font, lv_color_t color) {
    lv_obj_t* l = lv_label_create(parent);
    lang_label(l, text);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, color, 0);
    return l;
}

lv_obj_t* ui_button(lv_obj_t* parent, const char* text, int w, int h,
                    lv_event_cb_t cb, void* user_data, UiButtonKind kind) {
    lv_obj_t* b = lv_button_create(parent);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_radius(b, 6, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_pad_all(b, 0, 0);
    if (w == LV_SIZE_CONTENT) lv_obj_set_style_pad_hor(b, 14, 0);
    lv_obj_set_style_bg_color(b, kind == BTN_PRIMARY ? C_ACCENT : kind == BTN_GO ? C_GREEN_DIM : C_SURFACE2, 0);
    if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user_data);
    lv_obj_center(ui_label(b, text, &font_m, kind == BTN_PRIMARY ? C_ON_ACCENT : C_TEXT));
    return b;
}

// ── Lesbarkeit auf Scheinwerferfarben ────────────────────────

lv_color_t ui_light_fill(lv_color_t light) {
    // 43 %, helle Farben 30 %: helle Schrift hat damit auf jeder Farbe mindestens 4,5:1
    return lv_color_mix(light, C_SURFACE, lv_color_luminance(light) > 140 ? 77 : 110);
}

lv_color_t ui_text_on(lv_color_t bg) {
    // Quadrate nähern die wahrgenommene Helligkeit an. Ab 18 % ist dunkle Schrift besser lesbar.
    const uint32_t y = (21u * bg.red * bg.red + 72u * bg.green * bg.green + 7u * bg.blue * bg.blue) / 100;
    return y > 65025u * 18 / 100 ? C_ON_ACCENT : C_TEXT;
}
