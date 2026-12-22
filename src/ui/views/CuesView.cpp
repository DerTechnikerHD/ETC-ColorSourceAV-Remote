#include "CuesView.h"
#include "../Theme.h"
#include "../../api/ColorSourceAPI.h"
#include <string.h>

static void _go_cb(lv_event_t*)    { ColorSourceAPI::instance().sendCmd("cs/playback/go");     }
static void _back_cb(lv_event_t*)  { ColorSourceAPI::instance().sendCmd("cs/playback/goback"); }
static void _pause_cb(lv_event_t*) { ColorSourceAPI::instance().sendCmd("cs/playback/pause");  }

// Höhen-Aufteilung (kein pad am Root → volle CONTENT_W / CONTENT_H nutzbar)
static const int TRANSPORT_H = 72;
static const int INFO_H      = 28;
static const int TABLE_Y     = TRANSPORT_H + INFO_H;              // 100
static const int TABLE_H     = CONTENT_H - TABLE_Y;               // 288

void CuesView::init(lv_obj_t* parent) {
    _root = lv_obj_create(parent);
    lv_obj_set_size(_root, CONTENT_W, CONTENT_H);
    lv_obj_set_pos(_root, 0, 0);
    lv_obj_set_style_bg_color(_root, C_BG, 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 0, 0);
    lv_obj_set_style_radius(_root, 0, 0);
    lv_obj_remove_flag(_root, LV_OBJ_FLAG_SCROLLABLE);

    // ── Transport-Leiste (volle Breite) ──────────────────────────
    lv_obj_t* transport = lv_obj_create(_root);
    lv_obj_set_size(transport, CONTENT_W, TRANSPORT_H);
    lv_obj_set_pos(transport, 0, 0);
    lv_obj_set_style_bg_color(transport, C_SURFACE, 0);
    lv_obj_set_style_border_width(transport, 0, 0);
    lv_obj_set_style_pad_all(transport, 0, 0);   // Erst alles auf 0
    lv_obj_set_style_pad_hor(transport, 6, 0);   // Dann gezielt setzen
    lv_obj_set_style_pad_ver(transport, 4, 0);
    lv_obj_set_style_radius(transport, 0, 0);
    lv_obj_remove_flag(transport, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_layout(transport, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(transport, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(transport, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // BACK
    _btnBack = lv_button_create(transport);
    lv_obj_set_flex_grow(_btnBack, 1);
    lv_obj_set_height(_btnBack, 58);
    lv_obj_set_style_bg_color(_btnBack, C_SURFACE2, 0);
    lv_obj_set_style_border_color(_btnBack, C_BORDER_HL, 0);
    lv_obj_set_style_border_width(_btnBack, 1, 0);
    lv_obj_set_style_radius(_btnBack, 2, 0);
    lv_obj_add_event_cb(_btnBack, _back_cb, LV_EVENT_CLICKED, nullptr);
    {
        lv_obj_t* lbl = lv_label_create(_btnBack);
        lv_label_set_text(lbl, LV_SYMBOL_PREV "  BACK");
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(lbl, C_TEXT_DIM, 0);
        lv_obj_center(lbl);
    }

    // GO
    _btnGo = lv_button_create(transport);
    lv_obj_set_flex_grow(_btnGo, 2);
    lv_obj_set_height(_btnGo, 64);
    lv_obj_set_style_bg_color(_btnGo, C_GREEN_DIM, 0);
    lv_obj_set_style_border_color(_btnGo, C_GREEN, 0);
    lv_obj_set_style_border_width(_btnGo, 2, 0);
    lv_obj_set_style_radius(_btnGo, 2, 0);
    lv_obj_add_event_cb(_btnGo, _go_cb, LV_EVENT_CLICKED, nullptr);
    {
        lv_obj_t* lbl = lv_label_create(_btnGo);
        lv_label_set_text(lbl, LV_SYMBOL_PLAY "  GO");
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_20, 0);
        lv_obj_set_style_text_color(lbl, C_GREEN, 0);
        lv_obj_center(lbl);
    }

    // PAUSE
    _btnPause = lv_button_create(transport);
    lv_obj_set_flex_grow(_btnPause, 1);
    lv_obj_set_height(_btnPause, 58);
    lv_obj_set_style_bg_color(_btnPause, C_SURFACE2, 0);
    lv_obj_set_style_border_color(_btnPause, C_BORDER_HL, 0);
    lv_obj_set_style_border_width(_btnPause, 1, 0);
    lv_obj_set_style_radius(_btnPause, 2, 0);
    lv_obj_add_event_cb(_btnPause, _pause_cb, LV_EVENT_CLICKED, nullptr);
    {
        lv_obj_t* lbl = lv_label_create(_btnPause);
        lv_label_set_text(lbl, LV_SYMBOL_PAUSE "  PAUSE");
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(lbl, C_TEXT_DIM, 0);
        lv_obj_center(lbl);
    }

    // ── Info-Leiste (volle Breite) ────────────────────────────────
    lv_obj_t* info = lv_obj_create(_root);
    lv_obj_set_size(info, CONTENT_W, INFO_H);
    lv_obj_set_pos(info, 0, TRANSPORT_H);
    lv_obj_set_style_bg_color(info, C_SURFACE2, 0);
    lv_obj_set_style_border_color(info, C_BORDER, 0);
    lv_obj_set_style_border_width(info, 1, 0);
    lv_obj_set_style_border_side(info, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_radius(info, 0, 0);
    lv_obj_set_style_pad_all(info, 0, 0);
    lv_obj_set_style_pad_hor(info, 10, 0);
    lv_obj_remove_flag(info, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_layout(info, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(info, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(info, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    _lblActive = lv_label_create(info);
    lv_label_set_text(_lblActive, "Aktiv: --");
    lv_obj_set_style_text_color(_lblActive, C_ACCENT, 0);
    lv_obj_set_style_text_font(_lblActive, &lv_font_montserrat_14, 0);

    _lblNext = lv_label_create(info);
    lv_label_set_text(_lblNext, "Weiter: --");
    lv_obj_set_style_text_color(_lblNext, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(_lblNext, &lv_font_montserrat_14, 0);

    // ── Cue-Tabelle (volle Breite, Spalten = CONTENT_W) ──────────
    // Spaltenbreiten: 75 + 425 + 90 + 90 + 120 = 800
    _table = lv_table_create(_root);
    lv_obj_set_size(_table, CONTENT_W, TABLE_H);
    lv_obj_set_pos(_table, 0, TABLE_Y);
    lv_obj_set_style_border_width(_table, 0, 0);
    lv_obj_set_style_bg_color(_table, C_BG, 0);    // Dunkler Hintergrund
    lv_obj_set_style_pad_all(_table, 0, 0);
    lv_obj_set_style_radius(_table, 0, 0);

    // Spalten
    lv_table_set_column_count(_table, 5);
    lv_table_set_col_width(_table, 0,  75);   // Cue-Nr.
    lv_table_set_col_width(_table, 1, 425);   // Name
    lv_table_set_col_width(_table, 2,  90);   // Einblendzeit
    lv_table_set_col_width(_table, 3,  90);   // Ausblendzeit
    lv_table_set_col_width(_table, 4, 120);   // Folgezeit

    // Header
    lv_table_set_cell_value(_table, 0, 0, "Cue");
    lv_table_set_cell_value(_table, 0, 1, "Name");
    lv_table_set_cell_value(_table, 0, 2, "Ein");
    lv_table_set_cell_value(_table, 0, 3, "Aus");
    lv_table_set_cell_value(_table, 0, 4, "Folgezeit");

    // Standard-Zellen-Style (LV_PART_ITEMS)
    lv_obj_set_style_bg_color(_table, C_SURFACE, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(_table, C_TEXT, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(_table, &lv_font_montserrat_14, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(_table, C_BORDER, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(_table, 1, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_ver(_table, 6, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_hor(_table, 8, LV_PART_ITEMS | LV_STATE_DEFAULT);

    // Draw-Callback: aktive Zeile hervorheben
    lv_obj_add_event_cb(_table, [](lv_event_t* e) {
        lv_obj_t* tbl = lv_event_get_target_obj(e);
        lv_draw_task_t* dt = lv_event_get_draw_task(e);
        lv_draw_dsc_base_t* base = (lv_draw_dsc_base_t*)lv_draw_task_get_draw_dsc(dt);
        if (base->part != LV_PART_ITEMS) return;

        uint32_t row = base->id1;
        uint32_t col = base->id2;
        lv_draw_task_type_t type = lv_draw_task_get_type(dt);
        
        if (row == 0) {
            // Header
            if (type == LV_DRAW_TASK_TYPE_FILL) {
                lv_draw_fill_dsc_t* fill = lv_draw_task_get_fill_dsc(dt);
                fill->color = C_SURFACE2;
                fill->opa   = LV_OPA_COVER;
            }
            if (type == LV_DRAW_TASK_TYPE_LABEL) {
                lv_draw_label_dsc_t* label = lv_draw_task_get_label_dsc(dt);
                label->color = C_ACCENT;
                label->font  = &lv_font_montserrat_12;
            }
        } else {
            // Datenzeilen
            void* ud = lv_table_get_cell_user_data(tbl, row, col);
            if ((intptr_t)ud) {
                // Aktive Zeile
                if (type == LV_DRAW_TASK_TYPE_FILL) {
                    lv_draw_fill_dsc_t* fill = lv_draw_task_get_fill_dsc(dt);
                    fill->color = C_HIGHLIGHT;
                    fill->opa   = LV_OPA_COVER;
                }
                if (type == LV_DRAW_TASK_TYPE_LABEL) {
                    lv_draw_label_dsc_t* label = lv_draw_task_get_label_dsc(dt);
                    label->color = C_ACCENT;
                }
            }
        }
    }, LV_EVENT_DRAW_TASK_ADDED, nullptr);
    lv_obj_add_flag(_table, LV_OBJ_FLAG_SEND_DRAW_TASK_EVENTS);
}

void CuesView::update(const CueListData& data, const StatusData& status) {
    // Info-Leiste
    lv_label_set_text_fmt(_lblActive, "Aktiv: %s",  status.activeCue[0] ? status.activeCue : "--");
    lv_label_set_text_fmt(_lblNext,   "Weiter: %s", status.pendingCue[0] ? status.pendingCue : "--");

    // Cue-Tabelle (Zeile 0 = Header, Daten ab Zeile 1)
    lv_table_set_row_count(_table, data.count + 1);
    for (int i = 0; i < data.count; i++) {
        int row = i + 1;
        lv_table_set_cell_value(_table, row, 0, data.steps[i].cue);
        lv_table_set_cell_value(_table, row, 1, data.steps[i].text);
        lv_table_set_cell_value(_table, row, 2, data.steps[i].inTime);
        lv_table_set_cell_value(_table, row, 3, data.steps[i].outTime);
        lv_table_set_cell_value(_table, row, 4, data.steps[i].followTime);

        bool isActive = status.activeCue[0] && (strcmp(data.steps[i].cue, status.activeCue) == 0);
        for (int c = 0; c < 5; c++) {
            lv_table_set_cell_user_data(_table, row, c, (void*)(intptr_t)isActive);
        }
    }
}
