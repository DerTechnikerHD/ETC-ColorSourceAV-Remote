#pragma once
#include <lvgl.h>

// Deutsch ist die Ausgangssprache und zugleich der Schlüssel der Tabelle in Lang.cpp.
// Neuer Text: auf Deutsch schreiben, in Lang.cpp die englische Fassung ergänzen.

// Text in der eingestellten Sprache. Unbekanntes kommt unverändert zurück.
const char* T(const char* german);

// Fester Text, der beim Umschalten mitwechselt (ui_label und ui_button machen das selbst)
void lang_label(lv_obj_t* label, const char* german);

// Umschalten, speichern und alle Ansichten neu beschriften. Nur aus dem UITask.
void lang_set(bool english);
