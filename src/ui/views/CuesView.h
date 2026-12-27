#pragma once
#include <lvgl.h>
#include "../../api/APIModels.h"

class CuesView {
public:
    static CuesView& instance() { static CuesView i; return i; }
    void init(lv_obj_t* parent);
    void update(const CueListData& data, const StatusData& status);
    void updateStatus(const StatusData& status);   // nur Info-Leiste + aktive Zeile
    void relabel();   // Tabellenkopf und Infozeile in der aktuellen Sprache
    lv_obj_t* root() { return _root; }
private:
    CuesView() {}
    lv_obj_t* _root      = nullptr;
    lv_obj_t* _table     = nullptr;
    lv_obj_t* _lblActive = nullptr;
    lv_obj_t* _lblNext   = nullptr;
    lv_obj_t* _btnGo     = nullptr;
    lv_obj_t* _btnBack   = nullptr;
    lv_obj_t* _btnPause  = nullptr;
    char _active[16] = "";
    char _next[16]   = "";
};
