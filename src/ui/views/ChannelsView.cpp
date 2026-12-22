#include "ChannelsView.h"
#include "../Theme.h"
#include "../../api/ColorSourceAPI.h"
#include <string.h>
#include <stdio.h>

#define GAP       3    // Abstand zwischen Zellen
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
    lv_label_set_text(_lblNoPatch,
        "PATCH WIRD GELADEN...\n\n"
        "Bitte WLAN und Konsolen-IP\n"
        "in den Einstellungen konfigurieren.");
    lv_obj_center(_lblNoPatch);
    lv_obj_set_style_text_color(_lblNoPatch, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(_lblNoPatch, &lv_font_montserrat_14, 0);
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
    cellH = _clamp(cellH, 44, 180);
}

// ── Grid neu aufbauen ────────────────────────────────────────────

void ChannelsView::_rebuildGrid() {
    if (_gridContainer) {
        lv_obj_delete(_gridContainer);
        _gridContainer = nullptr;
    }
    memset(_cells,        0, sizeof(_cells));
    memset(_cellBars,     0, sizeof(_cellBars));
    memset(_cellColors,   0, sizeof(_cellColors));
    memset(_cellLevelLbl, 0, sizeof(_cellLevelLbl));
    memset(_cellChanLbl,  0, sizeof(_cellChanLbl));
    memset(_cellNameLbl,  0, sizeof(_cellNameLbl));

    if (_patchCount == 0) {
        lv_label_set_text(_lblNoPatch,
            "KEIN PATCH EMPFANGEN\n\nKonsolen-Verbindung pruefen.");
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
        lv_obj_set_style_border_width(cell, 1, 0);
        lv_obj_set_style_radius(cell, 2, 0);
        lv_obj_set_style_pad_all(cell, 2, 0);
        lv_obj_add_event_cb(cell, _cell_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        lv_obj_clear_flag(cell, LV_OBJ_FLAG_SCROLLABLE);

        _cells[i] = cell;
        _buildCell(cell, i, cellW, cellH);
    }
}

// ── Zellen-Inhalt aufbauen ───────────────────────────────────────

void ChannelsView::_buildCell(lv_obj_t* cell, int idx, int cellW, int cellH) {
    bool large  = (cellH >= 80);
    bool medium = (cellH >= 55);

    // RGB-Farbstreifen (oben, immer)
    lv_obj_t* colBar = lv_obj_create(cell);
    lv_obj_set_size(colBar, cellW - 4, 4);
    lv_obj_set_pos(colBar, 0, 0);
    lv_obj_set_style_bg_color(colBar, C_BORDER, 0);
    lv_obj_set_style_border_width(colBar, 0, 0);
    lv_obj_set_style_radius(colBar, 1, 0);
    lv_obj_clear_flag(colBar, LV_OBJ_FLAG_CLICKABLE);
    _cellColors[idx] = colBar;

    // Kanal-Nummer
    lv_obj_t* chanLbl = lv_label_create(cell);
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", _channelMap[idx] + 1);
    lv_label_set_text(chanLbl, buf);
    lv_obj_set_style_text_color(chanLbl, C_TEXT, 0);
    lv_obj_set_style_text_font(chanLbl,
        large ? &lv_font_montserrat_16 : &lv_font_montserrat_12, 0);
    lv_obj_align(chanLbl, large ? LV_ALIGN_TOP_LEFT : LV_ALIGN_TOP_MID,
                 large ? 2 : 0, 7);
    lv_obj_clear_flag(chanLbl, LV_OBJ_FLAG_CLICKABLE);
    _cellChanLbl[idx] = chanLbl;

    // Modell-Name (nur bei mittleren/großen Zellen)
    if (medium && _modelNames[idx][0] != '\0') {
        lv_obj_t* nameLbl = lv_label_create(cell);
        lv_label_set_text(nameLbl, _modelNames[idx]);
        lv_obj_set_style_text_color(nameLbl, C_TEXT_DIM, 0);
        lv_obj_set_style_text_font(nameLbl, &lv_font_montserrat_10, 0);
        lv_obj_set_width(nameLbl, cellW - 6);
        lv_label_set_long_mode(nameLbl, LV_LABEL_LONG_DOT);
        lv_obj_align(nameLbl, large ? LV_ALIGN_TOP_LEFT : LV_ALIGN_TOP_MID,
                     large ? 2 : 0, large ? 26 : 20);
        lv_obj_clear_flag(nameLbl, LV_OBJ_FLAG_CLICKABLE);
        _cellNameLbl[idx] = nameLbl;
    }

    // Level-Balken (unten, wächst nach oben)
    lv_obj_t* bar = lv_obj_create(cell);
    lv_obj_set_size(bar, cellW - 4, 1);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(bar, C_ACCENT, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_radius(bar, 1, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_CLICKABLE);
    _cellBars[idx] = bar;

    // Level-% (über dem Balken, ab mittlerer Zellgröße)
    if (medium) {
        lv_obj_t* lvlLbl = lv_label_create(cell);
        lv_label_set_text(lvlLbl, "0%");
        lv_obj_align(lvlLbl, LV_ALIGN_BOTTOM_MID, 0, -14);
        lv_obj_set_style_text_color(lvlLbl, C_ACCENT, 0);
        lv_obj_set_style_text_font(lvlLbl, &lv_font_montserrat_10, 0);
        lv_obj_clear_flag(lvlLbl, LV_OBJ_FLAG_CLICKABLE);
        _cellLevelLbl[idx] = lvlLbl;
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
        if (ch >= 0 && ch < data.count)
            _updateCell(i, data.channels[ch]);
    }
}

void ChannelsView::_updateCell(int idx, const ChannelData& ch) {
    if (!_cells[idx]) return;

    // Level-Balken
    int maxH = lv_obj_get_height(_cells[idx]) - 18;
    int barH = _clamp((ch.level * maxH) / 100, 1, maxH);
    lv_obj_set_size(_cellBars[idx], lv_obj_get_width(_cells[idx]) - 4, barH);

    // Farbe: Cyan (0%) → Neon-Grün (100%)
    uint8_t r = (uint8_t)(ch.level > 60 ? (ch.level - 60) * 3 : 0);
    uint8_t g = (uint8_t)(100 + ch.level * 155 / 100);
    uint8_t b = (uint8_t)(255 - ch.level * 200 / 100);
    lv_obj_set_style_bg_color(_cellBars[idx], lv_color_make(r, g, b), 0);

    // RGB-Streifen
    if (_cellColors[idx]) {
        lv_obj_set_style_bg_color(_cellColors[idx],
            (ch.r > 10 || ch.g > 10 || ch.b > 10)
                ? lv_color_make(ch.r, ch.g, ch.b) : C_BORDER, 0);
    }

    // Level-Text
    if (_cellLevelLbl[idx]) {
        char buf[8];
        snprintf(buf, sizeof(buf), "%d%%", ch.level);
        lv_label_set_text(_cellLevelLbl[idx], buf);
        lv_obj_set_style_text_color(_cellLevelLbl[idx],
            ch.level > 0 ? C_ACCENT : C_MUTED, 0);
    }

    // Zell-Hintergrund: ausgewählt / aktiv / inaktiv
    if (ch.selected) {
        lv_obj_set_style_bg_color(_cells[idx], C_HIGHLIGHT, 0);
        lv_obj_set_style_border_color(_cells[idx], C_ACCENT, 0);
        lv_obj_set_style_border_width(_cells[idx], 2, 0);
    } else if (ch.level > 0) {
        lv_obj_set_style_bg_color(_cells[idx], C_SURFACE2, 0);
        lv_obj_set_style_border_color(_cells[idx], C_ACCENT_DIM, 0);
        lv_obj_set_style_border_width(_cells[idx], 1, 0);
    } else {
        lv_obj_set_style_bg_color(_cells[idx], C_SURFACE, 0);
        lv_obj_set_style_border_color(_cells[idx], C_BORDER, 0);
        lv_obj_set_style_border_width(_cells[idx], 1, 0);
    }

    if (_cellChanLbl[idx]) {
        lv_obj_set_style_text_color(_cellChanLbl[idx],
            ch.selected ? C_ACCENT : C_TEXT, 0);
    }
}

// ── Fader-Feedback ───────────────────────────────────────────────

void ChannelsView::setFaderLevel(int level) {
    if (!_faderBar || !_faderBarCont) return;
    int contH = lv_obj_get_height(_faderBarCont);
    int barH  = _clamp((level * contH) / 100, 1, contH);
    lv_obj_set_size(_faderBar, FADER_W - 2, barH);
    // Farbe: Cyan (0%) → Neon-Grün (100%)
    uint8_t r = (uint8_t)(level > 60 ? (level - 60) * 3 : 0);
    uint8_t g = (uint8_t)(100 + level * 155 / 100);
    uint8_t b = (uint8_t)(255 - level * 200 / 100);
    lv_obj_set_style_bg_color(_faderBar, lv_color_make(r, g, b), 0);
}

// ── Touch ────────────────────────────────────────────────────────

void ChannelsView::_onCellTouch(int gridIdx) {
    int ch = _channelMap[gridIdx] + 1;   // API: 1-basiert
    ColorSourceAPI::instance().sendCmdFmt("cs/chan/select/%d", ch);
}
