#pragma once
#include <lvgl.h>
#include "../../api/APIModels.h"

// ═══════════════════════════════════════════════════════════════
//  ChannelsView.h  –  Patch-adaptives Kanal-Raster (Vollbreite)
//
//  Kein Seitenpanel – Steuerung erfolgt über physische Buttons
//  und den Analog-Fader. Das Grid nutzt die volle Bildschirmbreite.
//
//  Zellgröße passt sich der Patch-Anzahl an:
//    ≤ 8  → 4 Spalten  |  ≤ 16 → 5  |  ≤ 24 → 6
//    ≤ 40 → 8 Spalten  |  ≤ 80 → 10
// ═══════════════════════════════════════════════════════════════

class ChannelsView {
public:
    static ChannelsView& instance() {
        static ChannelsView inst;
        return inst;
    }

    void init(lv_obj_t* parent);
    void update(const ChannelsData& data);
    void updatePatch(const PatchData& patch);
    void setFaderLevel(int level);   // 0–100, vom physischen Fader

    lv_obj_t* root() { return _root; }

private:
    ChannelsView() {}

    void _rebuildGrid();
    void _calcGridDims(int count, int& cols, int& cellW, int& cellH);
    void _buildCell(lv_obj_t* parent, int gridIdx, int cellW, int cellH);
    void _updateCell(int gridIdx, const ChannelData& ch);
    void _onCellTouch(int gridIdx);

    static void _cell_cb(lv_event_t* e);

    lv_obj_t* _root          = nullptr;
    lv_obj_t* _gridContainer = nullptr;
    lv_obj_t* _lblNoPatch    = nullptr;
    lv_obj_t* _faderBarCont  = nullptr;   // schmaler Fader-Feedback-Streifen
    lv_obj_t* _faderBar      = nullptr;

    lv_obj_t* _cells[MAX_CHANNELS]        = {};
    lv_obj_t* _cellBars[MAX_CHANNELS]     = {};
    lv_obj_t* _cellLevelLbl[MAX_CHANNELS] = {};
    lv_obj_t* _cellChanLbl[MAX_CHANNELS]  = {};
    lv_obj_t* _cellNameLbl[MAX_CHANNELS]  = {};

    int  _channelMap[MAX_CHANNELS]      = {};
    char _modelNames[MAX_CHANNELS][16]  = {};
    ChannelData _drawn[MAX_CHANNELS];   // zuletzt gezeichnet: nur Geändertes neu zeichnen
    int  _patchCount = 0;
    int  _gridCols   = 10;
    int  _cellW = 0, _cellH = 0;
};
