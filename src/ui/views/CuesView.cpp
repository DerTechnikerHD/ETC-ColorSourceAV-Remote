#include "CuesView.h"
#include "../Theme.h"
#include "../Lang.h"
#include "../../api/ColorSourceAPI.h"
#include <string.h>

static void _go_cb(lv_event_t*)    { ColorSourceAPI::instance().sendCmd("cs/playback/go");     }
static void _back_cb(lv_event_t*)  { ColorSourceAPI::instance().sendCmd("cs/playback/goback"); }
static void _pause_cb(lv_event_t*) { ColorSourceAPI::instance().sendCmd("cs/playback/pause");  }

// Höhen-Aufteilung (kein pad am Root → volle CONTENT_W / CONTENT_H nutzbar)
static const int TRANSPORT_H = 72;
static const int INFO_H      = 36;
static const int TABLE_Y     = TRANSPORT_H + INFO_H;              // 108
static const int TABLE_H     = CONTENT_H - TABLE_Y;               // 252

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

    _btnBack  = ui_button(transport, LV_SYMBOL_PREV "  Zurück", 200, 60, _back_cb);
    _btnGo    = ui_button(transport, LV_SYMBOL_PLAY "  GO",     372, 60, _go_cb, nullptr, BTN_GO);
    _btnPause = ui_button(transport, LV_SYMBOL_PAUSE "  Pause", 200, 60, _pause_cb);
    lv_obj_set_style_text_font(lv_obj_get_child(_btnGo, 0), &font_xl, 0);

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
    lv_obj_set_style_text_color(_lblActive, C_ACCENT, 0);
    lv_obj_set_style_text_font(_lblActive, &font_m, 0);

    _lblNext = lv_label_create(info);
    lv_obj_set_style_text_color(_lblNext, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(_lblNext, &font_m, 0);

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

    // Standard-Zellen-Style (LV_PART_ITEMS)
    lv_obj_set_style_bg_color(_table, C_SURFACE, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(_table, C_TEXT, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(_table, &font_m, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(_table, C_BORDER, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(_table, 1, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_ver(_table, 11, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_hor(_table, 8, LV_PART_ITEMS | LV_STATE_DEFAULT);

    relabel();   // erst nach den Styles, sonst stimmt die Zeilenhöhe nicht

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
                label->color = C_TEXT_DIM;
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

void CuesView::relabel() {
    static const char* const HEAD[] = { "Cue", "Name", "Ein", "Aus", "Folge" };
    for (int i = 0; i < 5; i++) lv_table_set_cell_value(_table, 0, i, T(HEAD[i]));
    lv_label_set_text_fmt(_lblActive, T("Aktiv: %s"),    _active[0] ? _active : "--");
    lv_label_set_text_fmt(_lblNext,   T("Nächster: %s"), _next[0]   ? _next   : "--");
}

void CuesView::update(const CueListData& data, const StatusData& status) {
    // Cue-Tabelle (Zeile 0 = Header, Daten ab Zeile 1)
    lv_table_set_row_count(_table, data.count + 1);
    for (int i = 0; i < data.count; i++) {
        int row = i + 1;
        lv_table_set_cell_value(_table, row, 0, data.steps[i].cue);
        lv_table_set_cell_value(_table, row, 1, data.steps[i].text);
        lv_table_set_cell_value(_table, row, 2, data.steps[i].inTime);
        lv_table_set_cell_value(_table, row, 3, data.steps[i].outTime);
        lv_table_set_cell_value(_table, row, 4, data.steps[i].followTime);
    }
    updateStatus(status);
}

void CuesView::updateStatus(const StatusData& status) {
    strlcpy(_active, status.activeCue,  sizeof(_active));
    strlcpy(_next,   status.pendingCue, sizeof(_next));
    lv_label_set_text_fmt(_lblActive, T("Aktiv: %s"),    _active[0] ? _active : "--");
    lv_label_set_text_fmt(_lblNext,   T("Nächster: %s"), _next[0]   ? _next   : "--");

    // Aktive Zeile markieren, die Tabelle selbst bleibt unangetastet
    bool changed = false;
    uint32_t rows = lv_table_get_row_count(_table);
    for (uint32_t row = 1; row < rows; row++) {
        bool isActive = status.activeCue[0] &&
            strcmp(lv_table_get_cell_value(_table, row, 0), status.activeCue) == 0;
        if ((lv_table_get_cell_user_data(_table, row, 0) != nullptr) == isActive) continue;
        for (int c = 0; c < 5; c++)
            lv_table_set_cell_user_data(_table, row, c, (void*)(intptr_t)isActive);
        changed = true;
    }
    if (changed) lv_obj_invalidate(_table);
}
