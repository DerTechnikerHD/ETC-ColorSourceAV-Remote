#include "PatchView.h"
#include "../Theme.h"

void PatchView::init(lv_obj_t* parent) {
    _root = lv_obj_create(parent);
    lv_obj_set_size(_root, CONTENT_W, CONTENT_H);
    lv_obj_set_pos(_root, 0, 0);
    lv_obj_set_style_bg_color(_root, C_BG, 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 0, 0);
    lv_obj_set_style_radius(_root, 0, 0);
    lv_obj_remove_flag(_root, LV_OBJ_FLAG_SCROLLABLE);

    _table = lv_table_create(_root);
    lv_obj_set_size(_table, CONTENT_W, CONTENT_H);
    lv_obj_set_pos(_table, 0, 0);
    lv_obj_set_style_border_width(_table, 0, 0);
    lv_obj_set_style_bg_color(_table, C_BG, 0);
    lv_obj_set_style_pad_all(_table, 0, 0);
    lv_obj_set_style_radius(_table, 0, 0);

    lv_table_set_column_count(_table, 6);
    lv_table_set_col_width(_table, 0,  70);   // Kanal
    lv_table_set_col_width(_table, 1, 160);   // Hersteller
    lv_table_set_col_width(_table, 2, 280);   // Modell
    lv_table_set_col_width(_table, 3,  80);   // DMX
    lv_table_set_col_width(_table, 4,  80);   // Univ.
    lv_table_set_col_width(_table, 5, 130);   // Footprint

    // Standard-Zellen-Style
    lv_obj_set_style_bg_color(_table, C_SURFACE, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(_table, C_TEXT, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(_table, &font_m, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(_table, C_BORDER, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(_table, 1, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_ver(_table, 11, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_hor(_table, 8, LV_PART_ITEMS | LV_STATE_DEFAULT);

    // Erst jetzt füllen: Die Zeilenhöhe wird beim Setzen mit den aktuellen Abständen berechnet
    lv_table_set_cell_value(_table, 0, 0, "Kanal");
    lv_table_set_cell_value(_table, 0, 1, "Hersteller");
    lv_table_set_cell_value(_table, 0, 2, "Modell");
    lv_table_set_cell_value(_table, 0, 3, "DMX");
    lv_table_set_cell_value(_table, 0, 4, "Univ.");
    lv_table_set_cell_value(_table, 0, 5, "Adressen");

    // Draw-Callback für Header und selektive Styles
    lv_obj_add_event_cb(_table, [](lv_event_t* e) {
        lv_draw_task_t* dt = lv_event_get_draw_task(e);
        lv_draw_dsc_base_t* base = (lv_draw_dsc_base_t*)lv_draw_task_get_draw_dsc(dt);
        if (base->part != LV_PART_ITEMS) return;

        uint32_t row = base->id1;
        lv_draw_task_type_t type = lv_draw_task_get_type(dt);

        if (row == 0) {
            if (type == LV_DRAW_TASK_TYPE_FILL) {
                lv_draw_fill_dsc_t* fill = lv_draw_task_get_fill_dsc(dt);
                fill->color = C_SURFACE2;
                fill->opa   = LV_OPA_COVER;
            }
            if (type == LV_DRAW_TASK_TYPE_LABEL) {
                lv_draw_label_dsc_t* label = lv_draw_task_get_label_dsc(dt);
                label->color = C_TEXT_DIM;
            }
        }
    }, LV_EVENT_DRAW_TASK_ADDED, nullptr);
    lv_obj_add_flag(_table, LV_OBJ_FLAG_SEND_DRAW_TASK_EVENTS);
}

void PatchView::update(const PatchData& data) {
    lv_table_set_row_count(_table, data.count + 1);   // auch kürzen, wenn der Patch kleiner wird
    for (int i = 0; i < data.count; i++) {
        int row = i + 1;
        char ch[8];
        snprintf(ch, sizeof(ch), "%d", data.devices[i].channel + 1);
        lv_table_set_cell_value(_table, row, 0, ch);
        lv_table_set_cell_value(_table, row, 1, data.devices[i].manufacturer);
        lv_table_set_cell_value(_table, row, 2, data.devices[i].model);
        char dmx[8]; snprintf(dmx, sizeof(dmx), "%d", data.devices[i].dmx);
        lv_table_set_cell_value(_table, row, 3, dmx);
        char sp[4]; snprintf(sp, sizeof(sp), "%d", data.devices[i].space);
        lv_table_set_cell_value(_table, row, 4, sp);
        char fp[8]; snprintf(fp, sizeof(fp), "%d", data.devices[i].footprint);
        lv_table_set_cell_value(_table, row, 5, fp);
    }
}
