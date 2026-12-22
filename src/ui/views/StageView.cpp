#include "StageView.h"
#include "../Theme.h"
#include "../../api/ColorSourceAPI.h"
#include <string.h>

#define ICON_SIZE 44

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

    lv_obj_t* lbl = lv_label_create(_root);
    lv_label_set_text(lbl, "STAGE MAP - Warte auf Patch...");
    lv_obj_center(lbl);
    lv_obj_set_style_text_color(lbl, C_TEXT_DIM, 0);
}

void StageView::updatePatch(const PatchData& data) {
    lv_obj_clean(_stageCont);
    memset(_cells, 0, sizeof(_cells));
    memset(_cellLabels, 0, sizeof(_cellLabels));
    memset(_cellLevelBars, 0, sizeof(_cellLevelBars));

    _patchCount = data.count;
    for (int i = 0; i < data.count && i < MAX_CHANNELS; i++) {
        const auto& dev = data.devices[i];
        _channelMap[i] = dev.channel;

        lv_obj_t* obj = lv_obj_create(_stageCont);
        lv_obj_set_size(obj, ICON_SIZE, ICON_SIZE);
        
        // Positionierung (X/Y sind 0.0 - 1.0)
        // Wir lassen etwas Rand (22px) damit die Icons nicht halb aus dem Bild hängen
        int x = (int)(dev.x * (CONTENT_W - ICON_SIZE));
        int y = (int)(dev.y * (CONTENT_H - ICON_SIZE));
        lv_obj_set_pos(obj, x, y);

        lv_obj_set_style_bg_color(obj, C_SURFACE, 0);
        lv_obj_set_style_border_color(obj, C_BORDER, 0);
        lv_obj_set_style_border_width(obj, 1, 0);
        lv_obj_set_style_radius(obj, 4, 0);
        lv_obj_set_style_pad_all(obj, 0, 0);
        lv_obj_add_event_cb(obj, _cell_cb, LV_EVENT_CLICKED, (void*)(intptr_t)dev.channel);
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);

        _cells[i] = obj;

        // Kanalnummer
        lv_obj_t* lbl = lv_label_create(obj);
        lv_label_set_text_fmt(lbl, "%d", dev.channel + 1);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(lbl, C_TEXT, 0);
        lv_obj_center(lbl);
        _cellLabels[i] = lbl;

        // Level-Balken (kleiner Streifen unten)
        lv_obj_t* bar = lv_obj_create(obj);
        lv_obj_set_size(bar, ICON_SIZE - 4, 4);
        lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, -2);
        lv_obj_set_style_bg_color(bar, C_ACCENT, 0);
        lv_obj_set_style_border_width(bar, 0, 0);
        lv_obj_set_style_radius(bar, 1, 0);
        _cellLevelBars[i] = bar;
    }
}

void StageView::update(const ChannelsData& data) {
    for (int i = 0; i < _patchCount; i++) {
        int chIdx = _channelMap[i];
        if (chIdx < 0 || chIdx >= data.count || !_cells[i]) continue;

        const auto& ch = data.channels[chIdx];
        
        // Level-Balken Breite
        int w = (ch.level * (ICON_SIZE - 4)) / 100;
        lv_obj_set_width(_cellLevelBars[i], w > 0 ? w : 1);
        lv_obj_set_hidden(_cellLevelBars[i], ch.level == 0);

        // Farben & Status
        if (ch.selected) {
            lv_obj_set_style_bg_color(_cells[i], C_HIGHLIGHT, 0);
            lv_obj_set_style_border_color(_cells[i], C_ACCENT, 0);
            lv_obj_set_style_border_width(_cells[i], 2, 0);
            lv_obj_set_style_text_color(_cellLabels[i], C_ACCENT, 0);
        } else if (ch.level > 0) {
            lv_obj_set_style_bg_color(_cells[i], C_SURFACE2, 0);
            lv_obj_set_style_border_color(_cells[i], C_ACCENT_DIM, 0);
            lv_obj_set_style_border_width(_cells[i], 1, 0);
            lv_obj_set_style_text_color(_cellLabels[i], C_TEXT, 0);
        } else {
            lv_obj_set_style_bg_color(_cells[i], C_SURFACE, 0);
            lv_obj_set_style_border_color(_cells[i], C_BORDER, 0);
            lv_obj_set_style_border_width(_cells[i], 1, 0);
            lv_obj_set_style_text_color(_cellLabels[i], C_TEXT_DIM, 0);
        }

        // RGB-Farbe wenn vorhanden
        if (ch.r > 20 || ch.g > 20 || ch.b > 20) {
            lv_obj_set_style_bg_color(_cellLevelBars[i], lv_color_make(ch.r, ch.g, ch.b), 0);
        } else {
            lv_obj_set_style_bg_color(_cellLevelBars[i], C_ACCENT, 0);
        }
    }
}
