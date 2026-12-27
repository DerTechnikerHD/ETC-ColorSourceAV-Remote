#pragma once
#include <lvgl.h>
#include "../../api/APIModels.h"

class PlaybacksView {
public:
    static PlaybacksView& instance() { static PlaybacksView i; return i; }
    void init(lv_obj_t* parent);
    void update(const PlaybacksData& data);
    void setFaderLevel(int slot, int level);   // slot = Anzeige-Index (0..activeCount-1)
    void relabel();   // Seitenzahl in der aktuellen Sprache
    lv_obj_t* root()          { return _root; }
    int        selectedFader() { return _selectedFader; }

private:
    PlaybacksView() {}
    void _rebuild(const PlaybacksData& data);

    lv_obj_t* _root       = nullptr;
    lv_obj_t* _lblPage    = nullptr;
    lv_obj_t* _faderGrid  = nullptr;
    lv_obj_t* _lblEmpty   = nullptr;

    lv_obj_t* _faderObjs   [MAX_PLAYBACKS] = {};
    lv_obj_t* _faderSliders[MAX_PLAYBACKS] = {};
    lv_obj_t* _faderLabels [MAX_PLAYBACKS] = {};
    lv_obj_t* _faderNames  [MAX_PLAYBACKS] = {};
    lv_obj_t* _faderGoBtns [MAX_PLAYBACKS] = {};

    int      _selectedFader   = 0;
    int      _activeCount     = 0;
    int      _page            = 1;
    int      _slotApiIdx[MAX_PLAYBACKS] = {};  // Anzeige-Slot → API-Index
    uint16_t _lastContentMask = 0xFFFF;        // Startwert ≠ 0 → erster Rebuild sicher

    static void _go_cb(lv_event_t* e);
    static void _fader_select_cb(lv_event_t* e);
};
