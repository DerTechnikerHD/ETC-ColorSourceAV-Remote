#pragma once
#include <lvgl.h>
#include "../../api/APIModels.h"

class StageView {
public:
    static StageView& instance() { static StageView i; return i; }
    void init(lv_obj_t* parent);
    void update(const ChannelsData& data);
    void updatePatch(const PatchData& data);
    lv_obj_t* root() { return _root; }
private:
    StageView() {}
    static void _cell_cb(lv_event_t* e);
    void _onCellTouch(int chIdx);

    lv_obj_t* _root = nullptr;
    lv_obj_t* _stageCont = nullptr;
    lv_obj_t* _cells[MAX_CHANNELS] = {nullptr};
    lv_obj_t* _cellLabels[MAX_CHANNELS] = {nullptr};
    lv_obj_t* _lblEmpty = nullptr;
    
    int  _channelMap[MAX_CHANNELS]; // index -> API channel
    ChannelData _drawn[MAX_CHANNELS];   // zuletzt gezeichnet: nur Geändertes neu zeichnen
    int  _patchCount = 0;
};
