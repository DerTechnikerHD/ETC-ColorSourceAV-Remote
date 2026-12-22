/**
 * lv_conf.h  –  LVGL Konfiguration für ESP32-8048S043
 */

#ifndef LV_CONF_H
#define LV_CONF_H

#if 1  /* Aktiviert diese Konfiguration */

#define LV_COLOR_DEPTH 16          // RGB565 für den RGB-Panel

#define LV_USE_STDLIB_MALLOC  LV_STDLIB_CLIB   // system malloc → nutzt PSRAM-Heap
#define LV_USE_STDLIB_STRING  LV_STDLIB_CLIB

// Tick-Quelle: millis() → LVGL-Timer feuern korrekt
// Ohne diese Einstellung bleibt lv_tick_get() immer 0 → kein Re-Render nach dem ersten Frame
#define LV_TICK_CUSTOM 1
#define LV_TICK_CUSTOM_INCLUDE "Arduino.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())

#define LV_USE_LOG   1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN

// Schriften (Montserrat – für 4.3" 190 DPI brauchen wir mind. 14px)
// 10/12/18 px entfallen: auf Armlänge nicht lesbar
#define LV_FONT_MONTSERRAT_14  1
#define LV_FONT_MONTSERRAT_16  1
#define LV_FONT_MONTSERRAT_20  1
#define LV_FONT_MONTSERRAT_24  1
#define LV_FONT_DEFAULT        &lv_font_montserrat_14

// Widgets aktivieren
#define LV_USE_BUTTON   1
#define LV_USE_LABEL    1
#define LV_USE_SLIDER   1
#define LV_USE_TABLE    1
#define LV_USE_TEXTAREA 1
#define LV_USE_KEYBOARD 1
#define LV_USE_LIST     1
#define LV_USE_DROPDOWN 1
#define LV_USE_FLEX     1
#define LV_USE_GRID     1

// Keine Größen-/Farbanimation beim Tippen: jede Animation zeichnet mehrfach neu
#define LV_THEME_DEFAULT_GROW            0
#define LV_THEME_DEFAULT_TRANSITION_TIME 0

// Animationen
#define LV_USE_ANIM  1

#endif /* Konfiguration aktiviert */

#endif /* LV_CONF_H */
