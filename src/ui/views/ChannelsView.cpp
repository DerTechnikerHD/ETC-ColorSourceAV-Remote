#include "ChannelsView.h"
#include "../Theme.h"
#include "../Lang.h"
#include "../../api/ColorSourceAPI.h"
#include <string.h>
#include <stdio.h>

#define GAP       4    // Abstand zwischen Zellen
#define FADER_W   14   // Breite des Fader-Feedback-Streifens
#define GRID_W    (CONTENT_W - FADER_W - GAP)   // Grid-Breite

static inline int _clamp(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// ── Callback ────────────────────────────────────────────────────

void ChannelsView::_cell_cb(lv_event_t* e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    ChannelsView::instance()._onCellTouch(idx);
}

// ── Initialisierung ──────────────────────────────────────────────

void ChannelsView::init(lv_obj_t* parent) {
    _root = lv_obj_create(parent);
    lv_obj_set_size(_root, CONTENT_W, CONTENT_H);
    lv_obj_set_pos(_root, 0, 0);
    lv_obj_set_style_bg_color(_root, C_BG, 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 0, 0);
    lv_obj_set_style_radius(_root, 0, 0);

    // ── Fader-Feedback-Streifen (rechts, 14px, rein visuell) ──
    _faderBarCont = lv_obj_create(_root);
    lv_obj_set_size(_faderBarCont, FADER_W, CONTENT_H - GAP * 2);
    lv_obj_set_pos(_faderBarCont, CONTENT_W - FADER_W - GAP, GAP);
    lv_obj_set_style_bg_color(_faderBarCont, C_SURFACE, 0);
    lv_obj_set_style_border_color(_faderBarCont, C_BORDER, 0);
    lv_obj_set_style_border_width(_faderBarCont, 1, 0);
    lv_obj_set_style_radius(_faderBarCont, 2, 0);
    lv_obj_set_style_pad_all(_faderBarCont, 0, 0);
    lv_obj_clear_flag(_faderBarCont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(_faderBarCont, LV_OBJ_FLAG_CLICKABLE);

    _faderBar = lv_obj_create(_faderBarCont);
    lv_obj_set_size(_faderBar, FADER_W - 2, 1);
    lv_obj_align(_faderBar, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(_faderBar, C_ACCENT, 0);
    lv_obj_set_style_border_width(_faderBar, 0, 0);
    lv_obj_set_style_radius(_faderBar, 1, 0);
    lv_obj_clear_flag(_faderBar, LV_OBJ_FLAG_CLICKABLE);

    // Platzhalter-Text bis Patch geladen
    _lblNoPatch = lv_label_create(_root);
    lang_label(_lblNoPatch,
        "Noch keine Konsole verbunden.\n\n"
        "Unter Einstellungen das WLAN wählen\n"
        "und die Konsole suchen.");
    lv_obj_center(_lblNoPatch);
    lv_obj_set_style_text_color(_lblNoPatch, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(_lblNoPatch, &font_l, 0);
    lv_obj_set_style_text_align(_lblNoPatch, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(_lblNoPatch, CONTENT_W - 60);
}

// ── Grid berechnen ───────────────────────────────────────────────

void ChannelsView::_calcGridDims(int count, int& cols, int& cellW, int& cellH) {
    if      (count <= 8)  cols = 4;
    else if (count <= 16) cols = 5;
    else if (count <= 24) cols = 6;
    else if (count <= 40) cols = 8;
    else                  cols = 10;

    int rows = (count + cols - 1) / cols;
    cellW = (GRID_W - (cols + 1) * GAP) / cols;
    cellH = (CONTENT_H - (rows + 1) * GAP) / rows;
    cellH = _clamp(cellH, TOUCH_H, 180);
    _cellW = cellW;
    _cellH = cellH;
}

// ── Grid neu aufbauen ────────────────────────────────────────────

void ChannelsView::_rebuildGrid() {
    memset((void*)_drawn, 0xFF, sizeof(_drawn));
    if (_gridContainer) {
        lv_obj_delete(_gridContainer);
        _gridContainer = nullptr;
    }
    memset(_cells,        0, sizeof(_cells));
    memset(_cellBars,     0, sizeof(_cellBars));
    memset(_cellLevelLbl, 0, sizeof(_cellLevelLbl));
    memset(_cellChanLbl,  0, sizeof(_cellChanLbl));
    memset(_cellNameLbl,  0, sizeof(_cellNameLbl));

    if (_patchCount == 0) {
        lv_label_set_text(_lblNoPatch, T("Der Patch der Konsole ist leer."));
        lv_obj_remove_flag(_lblNoPatch, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    lv_obj_add_flag(_lblNoPatch, LV_OBJ_FLAG_HIDDEN);

    int cols, cellW, cellH;
    _calcGridDims(_patchCount, cols, cellW, cellH);
    _gridCols = cols;

    _gridContainer = lv_obj_create(_root);
    lv_obj_set_size(_gridContainer, GRID_W, CONTENT_H);
    lv_obj_set_pos(_gridContainer, 0, 0);
    lv_obj_set_style_bg_color(_gridContainer, C_BG, 0);
    lv_obj_set_style_border_width(_gridContainer, 0, 0);
    lv_obj_set_style_pad_all(_gridContainer, 0, 0);
    lv_obj_set_style_radius(_gridContainer, 0, 0);
    lv_obj_set_scroll_dir(_gridContainer, LV_DIR_VER);

    for (int i = 0; i < _patchCount; i++) {
        int col = i % cols;
        int row = i / cols;

        lv_obj_t* cell = lv_obj_create(_gridContainer);
        lv_obj_set_size(cell, cellW, cellH);
        lv_obj_set_pos(cell,
            GAP + col * (cellW + GAP),
            GAP + row * (cellH + GAP));
        lv_obj_set_style_bg_color(cell, C_SURFACE, 0);
        lv_obj_set_style_border_color(cell, C_BORDER, 0);
        lv_obj_set_style_border_width(cell, 2, 0);
        lv_obj_set_style_radius(cell, 5, 0);
        lv_obj_set_style_pad_all(cell, 0, 0);
        lv_obj_add_event_cb(cell, _cell_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        lv_obj_clear_flag(cell, LV_OBJ_FLAG_SCROLLABLE);

        _cells[i] = cell;
        _buildCell(cell, i, cellW, cellH);
    }
}

// ── Zellen-Inhalt aufbauen ───────────────────────────────────────

// Die Kachel ist der Scheinwerfer: Füllhöhe = Level, Füllfarbe = echte Farbe.

void ChannelsView::_buildCell(lv_obj_t* cell, int idx, int cellW, int cellH) {
    const bool large = cellH >= 80;

    lv_obj_t* bar = lv_obj_create(cell);          // zuerst → liegt hinter dem Text
    lv_obj_set_size(bar, cellW - 4, 1);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_width(bar, 3, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(bar, LV_OBJ_FLAG_HIDDEN);
    _cellBars[idx] = bar;

    char buf[8];
    snprintf(buf, sizeof(buf), "%d", _channelMap[idx] + 1);
    _cellChanLbl[idx] = ui_label(cell, buf, large ? &font_xl : &font_m, C_TEXT);
    lv_obj_align(_cellChanLbl[idx], LV_ALIGN_TOP_LEFT, 6, large ? 4 : 2);

    _cellLevelLbl[idx] = ui_label(cell, "0", large ? &font_l : &font_s, C_MUTED);
    lv_obj_align(_cellLevelLbl[idx], LV_ALIGN_BOTTOM_RIGHT, -6, large ? -4 : -1);

    if (large && _modelNames[idx][0]) {
        lv_obj_t* name = ui_label(cell, _modelNames[idx], &font_s, C_TEXT_DIM);
        lv_obj_set_width(name, cellW - 14);
        lv_obj_set_height(name, 17);
        lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
        lv_obj_align(name, LV_ALIGN_TOP_LEFT, 6, 32);
        _cellNameLbl[idx] = name;
    }
}

// ── Patch-Update ─────────────────────────────────────────────────

void ChannelsView::updatePatch(const PatchData& patch) {
    _patchCount = 0;
    bool seen[MAX_CHANNELS] = {};

    for (int i = 0; i < patch.count && _patchCount < MAX_CHANNELS; i++) {
        int ch = patch.devices[i].channel;
        if (ch < 0 || ch >= MAX_CHANNELS || seen[ch]) continue;
        seen[ch] = true;
        _channelMap[_patchCount] = ch;

        const char* model = patch.devices[i].model;
        int len = strlen(model);
        if (len > 15) len = 15;
        memcpy(_modelNames[_patchCount], model, len);
        _modelNames[_patchCount][len] = '\0';
        _patchCount++;
    }

    // Nach Kanalnummer sortieren
    for (int i = 0; i < _patchCount - 1; i++) {
        for (int j = 0; j < _patchCount - i - 1; j++) {
            if (_channelMap[j] > _channelMap[j + 1]) {
                int ti = _channelMap[j]; _channelMap[j] = _channelMap[j+1]; _channelMap[j+1] = ti;
                char tm[16];
                memcpy(tm, _modelNames[j], 16);
                memcpy(_modelNames[j], _modelNames[j+1], 16);
                memcpy(_modelNames[j+1], tm, 16);
            }
        }
    }

    _rebuildGrid();
}

// ── Daten-Update ─────────────────────────────────────────────────

void ChannelsView::update(const ChannelsData& data) {
    if (_patchCount == 0) return;
    for (int i = 0; i < _patchCount; i++) {
        int ch = _channelMap[i];
        if (ch < 0 || ch >= data.count) continue;
        if (memcmp(&_drawn[i], &data.channels[ch], sizeof(ChannelData)) == 0) continue;
        _drawn[i] = data.channels[ch];
        _updateCell(i, data.channels[ch]);
    }
}

void ChannelsView::_updateCell(int idx, const ChannelData& ch) {
    if (!_cells[idx]) return;

    // Nicht lv_obj_get_height(): vor dem ersten Layout wäre das 0
    const int inner = _cellH - 4;
    lv_obj_set_hidden(_cellBars[idx], ch.level <= 0);
    if (ch.level > 0) {
        lv_color_t col = (ch.r > 10 || ch.g > 10 || ch.b > 10) ? lv_color_make(ch.r, ch.g, ch.b) : C_TUNGSTEN;
        lv_obj_set_height(_cellBars[idx], _clamp(ch.level * inner / 100, 3, inner));
        lv_obj_set_style_border_color(_cellBars[idx], col, 0);
        lv_obj_set_style_bg_color(_cellBars[idx], ui_light_fill(col), 0);
    }

    lv_label_set_text_fmt(_cellLevelLbl[idx], "%d", ch.level);
    lv_obj_set_style_text_color(_cellLevelLbl[idx], ch.level > 0 ? C_TEXT : C_MUTED, 0);
    if (_cellNameLbl[idx]) lv_obj_set_style_text_color(_cellNameLbl[idx], ch.level > 0 ? C_TEXT : C_TEXT_DIM, 0);

    lv_obj_set_style_border_color(_cells[idx], ch.selected ? C_ACCENT : C_BORDER, 0);
    lv_obj_set_style_bg_color(_cells[idx], ch.selected ? C_HIGHLIGHT : C_SURFACE, 0);
    // Reicht die Füllung bis zur Nummer, wäre Bernstein schlecht lesbar. Der Rahmen zeigt die Auswahl weiter an.
    lv_obj_set_style_text_color(_cellChanLbl[idx], ch.selected && ch.level < 55 ? C_ACCENT : C_TEXT, 0);
}

// ── Fader-Feedback ───────────────────────────────────────────────

void ChannelsView::setFaderLevel(int level) {
    if (!_faderBar || !_faderBarCont) return;
    int contH = lv_obj_get_height(_faderBarCont);
    int barH  = _clamp((level * contH) / 100, 1, contH);
    lv_obj_set_size(_faderBar, FADER_W - 2, barH);
}

// ── Touch ────────────────────────────────────────────────────────

void ChannelsView::_onCellTouch(int gridIdx) {
    int ch = _channelMap[gridIdx] + 1;   // API: 1-basiert
    ColorSourceAPI::instance().sendCmdFmt("cs/chan/select/%d", ch);
}
