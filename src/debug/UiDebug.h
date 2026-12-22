#pragma once
#include <Arduino.h>

// Nur im Build "debug" (-DUI_DEBUG) aktiv.
// Serielle Befehle:  t<0-6> Tab wechseln | p<0-3> Einstellungsseite | s Screenshot
//                    u Displaymesswerte
//                    hXXXYYY 6 s lang schnell auf x,y tippen (rXXXYYY: im Wechsel mit "Ton aus")
//                    v Bildspeicher und Touch prüfen | o Konsole weg/da
//                    cXXXYYY Tippen bei x,y (je 3 Ziffern)
void ui_debug_poll();
bool demo_response(const char* path, String& out);
