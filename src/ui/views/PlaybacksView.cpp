#include "PlaybacksView.h"
#include "../Theme.h"
#include "../../api/ColorSourceAPI.h"
#include <string.h>

static const int NAV_H  = 36;  // Höhe der Navigationsleiste
static const int GAP    = 3;   // Abstand zwischen Fadern

// ── Callbacks ────────────────────────────────────────────────────

void PlaybacksView::_go_cb(lv_event_t* e) {
    int apiIdx = (int)(intptr_t)lv_event_get_user_data(e);
    ColorSourceAPI::instance().sendCmdFmt("cs/playback/%d/execute", apiIdx + 1);
}

void PlaybacksView::_fader_select_cb(lv_event_t* e) {
    int slot = (int)(intptr_t)lv_event_get_user_data(e);
    PlaybacksView& v = PlaybacksView::instance();
    if (slot >= v._activeCount) return;
    v._selectedFader = slot;
    for (int i = 0; i < v._activeCount; i++) {
        if (!v._faderObjs[i]) continue;
        lv_obj_set_style_border_color(v._faderObjs[i], (i == slot) ? C_ACCENT : C_BORDER, 0);
        lv_obj_set_style_border_width(v._faderObjs[i], (i == slot) ? 2 : 1, 0);
    }
}

// ── Initialisierung ──────────────────────────────────────────────

void PlaybacksView::init(lv_obj_t* parent) {
    _root = lv_obj_create(parent);
    lv_obj_set_size(_root, CONTENT_W, CONTENT_H);
    lv_obj_set_pos(_root, 0, 0);
    lv_obj_set_style_bg_color(_root, C_BG, 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 0, 0);
    lv_obj_set_style_radius(_root, 0, 0);
    lv_obj_remove_flag(_root, LV_OBJ_FLAG_SCROLLABLE);

    // ── Navigationsleiste ─────────────────────────────────────────
    lv_obj_t* nav = lv_obj_create(_root);
    lv_obj_set_size(nav, CONTENT_W, NAV_H);
    lv_obj_set_pos(nav, 0, 0);
    lv_obj_set_style_bg_color(nav, C_SURFACE, 0);
    lv_obj_set_style_border_width(nav, 0, 0);
    lv_obj_set_style_pad_hor(nav, 6, 0);
    lv_obj_set_style_pad_ver(nav, 0, 0);
    lv_obj_set_style_radius(nav, 0, 0);
    lv_obj_remove_flag(nav, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_layout(nav, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(nav, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(nav, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // Seite – Button
    lv_obj_t* btnPrev = lv_button_create(nav);
    lv_obj_set_size(btnPrev, 110, 26);
    lv_obj_add_style(btnPrev, style_btn(), 0);
    lv_obj_add_event_cb(btnPrev, [](lv_event_t*) {
        ColorSourceAPI::instance().sendCmd("cs/playbacks/changePage/-1");
    }, LV_EVENT_CLICKED, nullptr);
    {
        lv_obj_t* lbl = lv_label_create(btnPrev);
        lv_label_set_text(lbl, LV_SYMBOL_LEFT " Seite -");
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
        lv_obj_center(lbl);
    }

    _lblPage = lv_label_create(nav);
    lv_label_set_text(_lblPage, "Seite 1");
    lv_obj_set_style_text_color(_lblPage, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(_lblPage, &lv_font_montserrat_14, 0);

    // Seite + Button
    lv_obj_t* btnNext = lv_button_create(nav);
    lv_obj_set_size(btnNext, 110, 26);
    lv_obj_add_style(btnNext, style_btn(), 0);
    lv_obj_add_event_cb(btnNext, [](lv_event_t*) {
        ColorSourceAPI::instance().sendCmd("cs/playbacks/changePage/1");
    }, LV_EVENT_CLICKED, nullptr);
    {
        lv_obj_t* lbl = lv_label_create(btnNext);
        lv_label_set_text(lbl, "Seite + " LV_SYMBOL_RIGHT);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
        lv_obj_center(lbl);
    }

    // ── Fader-Grid (füllt restliche Höhe) ─────────────────────────
    _faderGrid = lv_obj_create(_root);
    lv_obj_set_size(_faderGrid, CONTENT_W, CONTENT_H - NAV_H);
    lv_obj_set_pos(_faderGrid, 0, NAV_H);
    lv_obj_set_style_bg_color(_faderGrid, C_BG, 0);
    lv_obj_set_style_border_width(_faderGrid, 0, 0);
    lv_obj_set_style_pad_all(_faderGrid, 0, 0);
    lv_obj_set_style_radius(_faderGrid, 0, 0);
    lv_obj_remove_flag(_faderGrid, LV_OBJ_FLAG_SCROLLABLE);

    // Platzhalter "Keine Playbacks" (anfangs sichtbar bis erstes Update)
    _lblEmpty = lv_label_create(_faderGrid);
    lv_label_set_text(_lblEmpty, "Warte auf Konsole...");
    lv_obj_set_style_text_color(_lblEmpty, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(_lblEmpty, &lv_font_montserrat_14, 0);
    lv_obj_center(_lblEmpty);
}

// ── Rebuild: Fader neu aufbauen ──────────────────────────────────
// Wird nur aufgerufen wenn sich der Satz aktiver Playbacks ändert.

void PlaybacksView::_rebuild(const PlaybacksData& data) {
    // Alle Grid-Kinder löschen und Zeiger nullen
    lv_obj_clean(_faderGrid);
    memset(_faderObjs,    0, sizeof(_faderObjs));
    memset(_faderSliders, 0, sizeof(_faderSliders));
    memset(_faderLabels,  0, sizeof(_faderLabels));
    memset(_faderNames,   0, sizeof(_faderNames));
    memset(_faderGoBtns,  0, sizeof(_faderGoBtns));

    // Aktive Playbacks bestimmen (contentFlags > 0)
    int activeApiIdx[MAX_PLAYBACKS];
    _activeCount = 0;
    for (int i = 0; i < data.count && i < MAX_PLAYBACKS; i++) {
        if (data.playbacks[i].contentFlags > 0) {
            activeApiIdx[_activeCount] = i;
            _slotApiIdx[_activeCount]  = i;
            _activeCount++;
        }
    }

    // Platzhalter neu anlegen (lv_obj_clean hat ihn gelöscht)
    _lblEmpty = lv_label_create(_faderGrid);
    lv_label_set_text(_lblEmpty, "Keine Playbacks auf dieser Seite");
    lv_obj_set_style_text_color(_lblEmpty, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(_lblEmpty, &lv_font_montserrat_14, 0);
    lv_obj_center(_lblEmpty);

    if (_activeCount == 0) return;   // Platzhalter bleibt sichtbar

    lv_obj_add_flag(_lblEmpty, LV_OBJ_FLAG_HIDDEN);

    // selectedFader zurücksetzen falls außerhalb des neuen Bereichs
    if (_selectedFader >= _activeCount) _selectedFader = 0;

    // Dimensionen berechnen
    // GRID_H = CONTENT_H - NAV_H = 352px
    // FADER_H = GRID_H - 2*GAP  = 346px   (3px oben/unten)
    const int GRID_H  = CONTENT_H - NAV_H;
    const int FADER_H = GRID_H - GAP * 2;

    // Faderbreite: gleichmäßig verteilt, zentriert
    int faderW = (CONTENT_W - (_activeCount + 1) * GAP) / _activeCount;
    if (faderW < 60)  faderW = 60;
    if (faderW > 150) faderW = 150;   // Obergrenze: breite Fader wirken ungewohnt

    int totalW  = _activeCount * faderW + (_activeCount + 1) * GAP;
    int startX  = (CONTENT_W - totalW) / 2 + GAP;

    // Slider-Höhe: FADER_H - 6(pad) - 80(Labels oben) - 4(unten-Abstand)
    const int SLIDER_H = FADER_H - 90;

    for (int slot = 0; slot < _activeCount; slot++) {
        const int apiIdx = activeApiIdx[slot];
        const int xPos   = startX + slot * (faderW + GAP);
        const PlaybackData& pb = data.playbacks[apiIdx];

        // Container
        lv_obj_t* fader = lv_obj_create(_faderGrid);
        lv_obj_set_size(fader, faderW, FADER_H);
        lv_obj_set_pos(fader, xPos, GAP);
        lv_obj_add_style(fader, style_surface(), 0);
        lv_obj_set_style_pad_all(fader, 3, 0);
        lv_obj_remove_flag(fader, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_event_cb(fader, _fader_select_cb, LV_EVENT_CLICKED, (void*)(intptr_t)slot);
        if (slot == _selectedFader) {
            lv_obj_set_style_border_color(fader, C_ACCENT, 0);
            lv_obj_set_style_border_width(fader, 2, 0);
        }
        _faderObjs[slot] = fader;

        // Playback-Nummer (oben, sehr gedimmt)
        lv_obj_t* numLbl = lv_label_create(fader);
        lv_label_set_text_fmt(numLbl, "%d", apiIdx + 1);
        lv_obj_align(numLbl, LV_ALIGN_TOP_MID, 0, 0);
        lv_obj_set_style_text_color(numLbl, C_MUTED, 0);
        lv_obj_set_style_text_font(numLbl, &lv_font_montserrat_12, 0);

        // Name (unter Nummer)
        _faderNames[slot] = lv_label_create(fader);
        lv_label_set_text(_faderNames[slot], pb.text[0] ? pb.text : "--");
        lv_obj_align(_faderNames[slot], LV_ALIGN_TOP_MID, 0, 14);
        lv_obj_set_style_text_font(_faderNames[slot], &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(_faderNames[slot], C_TEXT, 0);
        lv_obj_set_width(_faderNames[slot], faderW - 8);
        lv_label_set_long_mode(_faderNames[slot], LV_LABEL_LONG_DOT);

        // GO-Button
        _faderGoBtns[slot] = lv_button_create(fader);
        lv_obj_set_size(_faderGoBtns[slot], faderW - 10, 28);
        lv_obj_align(_faderGoBtns[slot], LV_ALIGN_TOP_MID, 0, 30);
        lv_obj_set_style_bg_color(_faderGoBtns[slot], C_GREEN_DIM, 0);
        lv_obj_set_style_border_color(_faderGoBtns[slot], C_GREEN, 0);
        lv_obj_set_style_border_width(_faderGoBtns[slot], 1, 0);
        lv_obj_set_style_radius(_faderGoBtns[slot], 2, 0);
        lv_obj_add_event_cb(_faderGoBtns[slot], _go_cb, LV_EVENT_CLICKED, (void*)(intptr_t)apiIdx);
        {
            lv_obj_t* lbl = lv_label_create(_faderGoBtns[slot]);
            lv_label_set_text(lbl, LV_SYMBOL_PLAY);
            lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
            lv_obj_set_style_text_color(lbl, C_GREEN, 0);
            lv_obj_center(lbl);
        }

        // Level-Prozent (unter GO-Button)
        _faderLabels[slot] = lv_label_create(fader);
        int pct = pb.level * 100 / 255;
        lv_label_set_text_fmt(_faderLabels[slot], "%d%%", pct);
        lv_obj_align(_faderLabels[slot], LV_ALIGN_TOP_MID, 0, 62);
        lv_obj_set_style_text_color(_faderLabels[slot], C_ACCENT, 0);
        lv_obj_set_style_text_font(_faderLabels[slot], &lv_font_montserrat_12, 0);

        // Vertikaler Slider (füllt Rest bis unten, kein Überlap mehr mit Nummer)
        _faderSliders[slot] = lv_slider_create(fader);
        lv_slider_set_range(_faderSliders[slot], 0, 255);
        lv_obj_set_size(_faderSliders[slot], 14, SLIDER_H > 40 ? SLIDER_H : 40);
        lv_obj_align(_faderSliders[slot], LV_ALIGN_BOTTOM_MID, 0, -4);
        lv_slider_set_value(_faderSliders[slot], pb.level, LV_ANIM_OFF);
    }
}

// ── Update ───────────────────────────────────────────────────────

void PlaybacksView::update(const PlaybacksData& data) {
    lv_label_set_text_fmt(_lblPage, "Seite %d", data.playbackPage);

    // Bitmask der aktiven Playbacks → nur bei Änderung neu aufbauen
    uint16_t newMask = 0;
    for (int i = 0; i < data.count && i < MAX_PLAYBACKS; i++) {
        if (data.playbacks[i].contentFlags > 0) newMask |= (uint16_t)(1u << i);
    }
    if (newMask != _lastContentMask) {
        _lastContentMask = newMask;
        _rebuild(data);
        return;
    }

    // Nur Werte aktualisieren — kein Rebuild
    for (int slot = 0; slot < _activeCount; slot++) {
        const int apiIdx = _slotApiIdx[slot];
        const PlaybackData& pb = data.playbacks[apiIdx];
        if (!_faderSliders[slot]) continue;

        lv_slider_set_value(_faderSliders[slot], pb.level, LV_ANIM_OFF);
        lv_label_set_text_fmt(_faderLabels[slot], "%d%%", pb.level * 100 / 255);
        if (_faderNames[slot]) {
            lv_label_set_text(_faderNames[slot], pb.text[0] ? pb.text : "--");
        }
    }
}

// ── Physischer Fader ─────────────────────────────────────────────

void PlaybacksView::setFaderLevel(int slot, int level) {
    if (slot < 0 || slot >= _activeCount || !_faderSliders[slot]) return;
    lv_slider_set_value(_faderSliders[slot], level * 255 / 100, LV_ANIM_OFF);
    if (_faderLabels[slot]) lv_label_set_text_fmt(_faderLabels[slot], "%d%%", level);
}
