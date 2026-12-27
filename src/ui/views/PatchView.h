#pragma once
#include <lvgl.h>
#include "../../api/APIModels.h"

class PatchView {
public:
    static PatchView& instance() { static PatchView i; return i; }
    void init(lv_obj_t* parent);
    void update(const PatchData& data);
    void relabel();   // Tabellenkopf in der aktuellen Sprache
    lv_obj_t* root() { return _root; }
private:
    PatchView() {}
    lv_obj_t* _root  = nullptr;
    lv_obj_t* _table = nullptr;
};
