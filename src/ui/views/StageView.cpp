#include "StageView.h"
#include "../Theme.h"
#include "../../api/ColorSourceAPI.h"
#include <string.h>

#define ICON_SIZE 56

void StageView::_cell_cb(lv_event_t* e) {
    int ch = (int)(intptr_t)lv_event_get_user_data(e);
    ColorSourceAPI::instance().sendCmdFmt("cs/chan/select/%d", ch + 1);
}

void StageView::init(lv_obj_t* parent) {
    _root = lv_obj_create(parent);
    lv_obj_set_size(_root, CONTENT_W, CONTENT_H);
    lv_obj_set_pos(_root, 0, 0);
    lv_obj_set_style_bg_color(_root, C_BG, 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 0, 0);
    lv_obj_set_style_radius(_root, 0, 0);
    lv_obj_remove_flag(_root, LV_OBJ_FLAG_SCROLLABLE);

    _stageCont = lv_obj_create(_root);
    lv_obj_set_size(_stageCont, CONTENT_W, CONTENT_H);
    lv_obj_set_pos(_stageCont, 0, 0);
    lv_obj_set_style_bg_color(_stageCont, C_BG, 0);
    lv_obj_set_style_border_width(_stageCont, 0, 0);
    lv_obj_set_style_pad_all(_stageCont, 0, 0);
    lv_obj_remove_flag(_stageCont, LV_OBJ_FLAG_SCROLLABLE);

    _lblEmpty = ui_label(_root, "Der Bühnenplan erscheint, sobald die Konsole verbunden ist.", &font_m, C_TEXT_DIM);
    lv_obj_center(_lblEmpty);
}

void StageView::updatePatch(const PatchData& data) {
    lv_obj_clean(_stageCont);
    memset(_cells, 0, sizeof(_cells));
    memset(_cellLabels, 0, sizeof(_cellLabels));

    memset((void*)_drawn, 0xFF, sizeof(_drawn));

    _patchCount = data.count < MAX_CHANNELS ? data.count : MAX_CHANNELS;
    lv_obj_set_hidden(_lblEmpty, _patchCount > 0);
    // Im Raster des Pults müssen bis zu 16 × 8 Symbole nebeneinander passen
    int size = ICON_SIZE;
    if (data.cols) size = LV_MIN(size, LV_MIN(CONTENT_W / data.cols, CONTENT_H / data.rows) - 2);
    for (int i = 0; i < _patchCount; i++) {
        const auto& dev = data.devices[i];
        _channelMap[i] = dev.channel;
        if (dev.x < 0) continue;

        lv_obj_t* obj = lv_obj_create(_stageCont);
        lv_obj_set_size(obj, size, size);
        
        // Positionierung (X/Y sind 0.0 - 1.0)
        // Wir lassen etwas Rand (22px) damit die Icons nicht halb aus dem Bild hängen
        int x = (int)(dev.x * (CONTENT_W - size));
        int y = (int)(dev.y * (CONTENT_H - size));
        lv_obj_set_pos(obj, x, y);

        lv_obj_set_style_bg_color(obj, C_SURFACE, 0);
        lv_obj_set_style_border_color(obj, C_BORDER_HL, 0);
        lv_obj_set_style_border_width(obj, 2, 0);
        lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);   // von oben gesehen: ein Lichtkegel
        lv_obj_set_style_pad_all(obj, 0, 0);
        lv_obj_add_event_cb(obj, _cell_cb, LV_EVENT_CLICKED, (void*)(intptr_t)dev.channel);
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
        _cells[i] = obj;

        char buf[8];
        snprintf(buf, sizeof(buf), "%d", dev.channel + 1);
        _cellLabels[i] = ui_label(obj, buf, &font_l, C_TEXT);
        lv_obj_center(_cellLabels[i]);
    }
}

void StageView::update(const ChannelsData& data) {
    for (int i = 0; i < _patchCount; i++) {
        int chIdx = _channelMap[i];
        if (chIdx < 0 || chIdx >= data.count || !_cells[i]) continue;
        const auto& ch = data.channels[chIdx];
        if (memcmp(&_drawn[i], &ch, sizeof(ch)) == 0) continue;
        _drawn[i] = ch;

        // Helligkeit des Kreises = Level, Farbe = Scheinwerferfarbe
        lv_color_t col = (ch.r > 10 || ch.g > 10 || ch.b > 10) ? lv_color_make(ch.r, ch.g, ch.b) : C_TUNGSTEN;
        lv_color_t bg  = lv_color_mix(col, C_SURFACE, ch.level * 255 / 100);
        lv_obj_set_style_bg_color(_cells[i], bg, 0);
        lv_obj_set_style_text_color(_cellLabels[i], ui_text_on(bg), 0);
        lv_obj_set_style_border_color(_cells[i], ch.selected ? C_ACCENT : C_BORDER_HL, 0);
        lv_obj_set_style_border_width(_cells[i], ch.selected ? 4 : 2, 0);
    }
}
