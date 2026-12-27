# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Projekt

ESP32-S3 Firmware für eine Hardware-Fernbedienung der ETC ColorSource AV Beleuchtungskonsole.
Display: 800×480 TFT (ESP32-8048S043 / Guition), LVGL 9.x UI.

## Build & Flash

```bash
~/.local/bin/pio run                          # kompilieren
~/.local/bin/pio run --target upload          # flashen (Monitor vorher schließen!)
~/.local/bin/pio device monitor --baud 115200 # Serial Monitor
```

**UI testen ohne Konsole:** Die Umgebung `debug` liefert Demo-Daten und Screenshots über USB:

```bash
~/.local/bin/pio run -e debug --target upload
PYTHONPATH=$(ls -d ~/.platformio/penv/lib/python3*/site-packages) python3 tools/ui_shot.py /tmp/shots t0 t2:w1 t5:p1
```

Serielle Befehle (`src/debug/UiDebug.h`): `t0–6` Tab, `p0–4` Einstellungsseite, `cXXXYYY` Tippen, `hXXXYYY` 6 s Schnelltippen, `o` Konsole weg/da, `u` Displaymesswerte, `s` Screenshot. Danach wieder die normale Firmware flashen.

**Wichtig:** Monitor und Upload teilen sich `/dev/ttyUSB0`. Immer erst Monitor mit Ctrl+C schließen, dann flashen.

**Browser-Demo:** `web/build.sh` übersetzt `src/` unverändert mit Emscripten (`~/emsdk`) nach `docs/demo/ui.js` und `ui.wasm`. Nach Änderungen an der Oberfläche neu bauen. `web/shim/` stellt Arduino, FreeRTOS und WLAN nach, `web/runtime.cpp` ersetzt Display, Touch und Bedienteile, `docs/demo/console.js` ist die nachgestellte Konsole. Ansehen: `python3 -m http.server 8765 --bind 127.0.0.1 --directory docs`. Exportierte Funktionen, die Tasks wechseln (`ui_tick`), können keinen Wert zurückgeben.

## Architektur

### FreeRTOS-Tasks

| Task | Core | Prio | Aufgabe |
|------|------|------|---------|
| `UITask` | 1 | 5 | LVGL `lv_timer_handler()` + `lv_indev_read()` alle 5ms |
| `APITask` | 0 | 3 | HTTP-Polling (150ms aktive View, 300ms Status), Command-Queue |
| `HWInputTask` | 0 | 4 | Encoder, Fader (ADS1115), Taster (MCP23017) mit Debounce |

**LVGL-Regel:** Alle LVGL-Objekte dürfen **nur aus UITask (Core 1)** angefasst werden. API-Callbacks und HWInput-Callbacks laufen auf Core 0 und müssen `ui_post()` (`UIManager.h`) verwenden. `lv_async_call()` ist ohne LVGL-Lock **nicht threadsicher**.

### Daten-Flow (Core 0 → Core 1)

```
ColorSourceAPI (Core 0)
  → ruft Callback in main.cpp auf (z.B. onChannels)
  → Daten in statischen Puffer kopieren
  → ui_post([](void*){ View::instance().update(buf); }, nullptr)
      → UITask führt Lambda beim nächsten lv_timer_handler() aus
          → View aktualisiert LVGL-Objekte
```

Alle Callbacks in `main.cpp` folgen diesem Muster. Kein direktes LVGL-Schreiben außerhalb von `ui_post`.

### Display-Ausgabe (kein Flackern, kein Zittern)

- **Umschalten statt Übermalen:** `_lvgl_flush_cb()` sammelt die LVGL-Streifen in einem unsichtbaren zweiten Bildspeicher (PSRAM). Erst das fertige Bild wird zwischen zwei Bildern umgeschaltet, danach werden die geänderten Zeilen in den anderen Speicher kopiert.
- **Vorratspuffer (`src/ui/BounceBuffer.cpp`):** Das Display liest aus zwei Puffern im internen RAM (je 16 Zeilen), die per DMA aus dem PSRAM nachgefüllt werden. Direkt aus dem PSRAM gelesen fehlten zeitweise Daten, und das Bild sprang. Prüfen mit `u` im Debug-Build: „mit Datenluecke“ und „zu langsam“ müssen 0 sein.
- **Nach dem Kopieren zurückschreiben:** Das Display liest am CPU-Cache vorbei. Jede Änderung an einem Bildspeicher braucht `_write_back_dirty()`, auch die zurückkopierten Zeilen, sonst erscheint unten kurz alter Inhalt. Prüfen: `r600450`, 6 s warten, `v`.
- `lv_table`: Zellen erst nach den Styles füllen, sonst stimmt die Zeilenhöhe erst nach der ersten Berührung.
- Views zeichnen nur, was sich geändert hat (`_drawn`, `_setText`). Alles neu zu setzen macht den Seitenwechsel sekundenlang zäh.
- Große Puffer gehören ins PSRAM, aber **nicht** in globalen Initialisierern anlegen: `ps_calloc` liefert dort noch `nullptr`.

### Fader

`FaderTarget` legt fest, was der Fader steuert (`Config::faderMode`, Einstellungen → Regler), und rechnet beide Richtungen: Handbewegung → Befehl, Konsolenwert → `Fader::follow()` für einen Motorfader. Auf dem Gerät ist `hasMotor()` noch `false` und `follow()` leer, die Browser-Demo setzt beides in `web/runtime.cpp` um. Reglerwerte mit `sendLatestFmt()` senden, nicht mit `sendCmd()`: Sonst läuft die Warteschlange voll und der Endwert geht verloren.

### Gemeinsamer I²C-Bus

Touch (Core 1), MCP23017 und ADS1115 (Core 0) teilen sich `Wire` samt Empfangspuffer. Jeder Zugriff braucht `I2CBus::Lock` (`src/hardware/I2CBus.h`), bis die Antwort abgeholt ist, die Module nutzen `I2CBus::read()` und `write()`. `Buttons::begin()` und `Fader::begin()` erst nach `UIManager::begin()`: Der Touch richtet den Bus ein. Beide Module prüfen bei jedem Lesen ihre Konfiguration mit, sonst sähe ein Spannungseinbruch wie gedrückte Tasten oder Fader auf 0 aus.

### Kanal vor und zurück

Die Konsole hat dafür keinen Befehl. `CMD_CHANNEL_PREV` und `CMD_CHANNEL_NEXT` (`Config.h`) sind eigene Namen, `ColorSourceAPI::_stepChannel()` holt die Auswahl und sendet `cs/chan/select`.

### GO am Playback

Schickt `activate` und danach `execute`. Laut ETC-Hilfe zum [Playback Toy](https://www.etcconnect.com/webdocs/Controls/ColorSourceAV_onlinehelp/en/Content/ButtonPlaybackToy.html) startet das eine nur die Helligkeit, das andere nur Farbe, Position usw. An einer echten Konsole noch nicht erprobt.

### Antworten des Pults

Abgeglichen mit einem Mitschnitt von einem echten Pult (Dezember 2026). Bestätigt: `channel` ab 0, `playbackPage` ab 1, `contentType` „Mem“ oder leer, `activeCue` leer, wenn nichts läuft, `cs/get/patch` rund 315.000 Zeichen, die sichtbaren Geräte ohne `x` und `y`.

- Der Patch wird mit Filter gelesen, damit nur die nötigen Felder im Speicher landen. Bricht die Antwort ab, wird er nach 3 s neu geholt.
- Die Lage im Bühnenplan kommt aus dem Raster `topo` (16 Spalten, `channel` ab 0, -1 leer). **Nicht am Pult bestätigt**, ebenso Cue-Nummern und Zeiten ×10 (`upTime`, `downTime`, `waitTime`).
- Ob Kanalpegel 0–100 oder 0–255 sind, ist offen. Ab dem ersten Wert über 100 rechnet `_parseChannels()` um.

### Konsolensuche

`ConsoleDiscovery` durchsucht das eigene /24-Netz auf dem Konsolen-Port und prüft `/cs/get/status`. `SettingsView` startet sie auf Knopfdruck und selbstständig, wenn die Konsole 10 s fehlt (höchstens jede Minute). Automatisch verbunden wird nur bei genau einem Treffer.

### Gestaltung

Farben, Schriften (`font_s/m/l/xl`, mit Umlauten aus `fonts_umlaut.c`) und Hilfsfunktionen (`ui_box`, `ui_label`, `ui_button`) stehen in `Theme.h`. Bernstein = ausgewählt/aktiv, Grün = GO, Rot = Blackout/Fehler. Schaltflächen mindestens `TOUCH_H` (48 px) hoch. Neue Sonderzeichen: `tools/gen_umlaut_fonts.py`.

### Sprache

Deutsch ist Ausgangssprache und Schlüssel, die englischen Texte stehen in `src/ui/Lang.cpp`. `ui_label()`/`ui_button()` übersetzen selbst und wechseln beim Umschalten mit; sonst `T("…")` benutzen. Tabellenköpfe und zusammengesetzte Texte setzt `relabel()` der jeweiligen View neu. Neue Texte immer auch in die Tabelle eintragen, die englischen müssen eindeutig sein. Texte aus der Konsole nie übersetzen.

### API-Polling

`ColorSourceAPI::setActiveTab(tab)` schaltet das Polling um — nur der aktive Tab wird mit 150ms gepollt, alles andere mit 300ms oder gar nicht. `MainLayout::switchTab()` ruft `setActiveTab()` automatisch auf.

### View-Switching

`MainLayout::switchTab(ActiveTab)` in `MainLayout.cpp`:
1. Tab-Button-Styling aktualisieren
2. Alle View-Roots per `lv_obj_add_flag(LV_OBJ_FLAG_HIDDEN)` / `lv_obj_remove_flag()` umschalten

Jede View ist ein Singleton mit `root()` → zeigt den `lv_obj_t*` Top-Level-Container (Kind von `_content`). Views werden alle in `MainLayout::build()` initialisiert und liegen immer im Speicher; nur Sichtbarkeit wechselt.

## Hardware-Eigenheiten (Guition ESP32-8048S043)

### Serial / USB
`-DARDUINO_USB_CDC_ON_BOOT=0` in `platformio.ini` — **nicht auf 1 ändern**. Sonst geht `Serial.println()` an `/dev/ttyACM0` statt `/dev/ttyUSB0`.

### GT911 Touch

Library: `lib/TAMC_GT911/` (lokale Kopie, nicht über `lib_deps`).

**Koordinaten-Bug:** Die Library schreibt beim `begin()` eine fehlerhafte Konfiguration (Bug in `calculateChecksum()`: uninitialisierte Variable). Der Chip behält den Werks-Range **0–480 × 0–272** statt 800×480. `_initTouch()` liest `X_max`/`Y_max` aus dem Chip aus und `_lvgl_touch_cb()` skaliert manuell:
```cpp
display_x = raw_x * LCD_H_RES / _gt_xmax;
display_y = raw_y * LCD_V_RES / _gt_ymax;
```

**Multi-Click:** GT911 meldet ~75 Hz, wir pollen alle 5ms. Die Original-Library meldete dazwischen „losgelassen“ (viele CLICKED-Events, Taste flackert beim Halten). In der lokalen Kopie behoben: `read()` behält den letzten Stand, bis der Chip neue Daten hat. Zusätzlich 250ms-Debounce im jeweiligen Event-Callback. Bereits in `_tab_cb` (MainLayout.cpp) implementiert.

**I2C-Recovery:** `_i2c_bus_recover()` (9× SCL-Toggle) muss **vor** `_ts.begin()` aufgerufen werden — I2C-Bus kann nach Power-On klemmen.

### LVGL v9 (Migrationspatzer gegenüber v8)

- **Tick-Quelle (KRITISCH):** `LV_TICK_CUSTOM` in `lv_conf.h` ist v8-Erbe und wird in v9 **ignoriert**. Pflicht: nach `lv_init()` aufrufen:
  ```cpp
  lv_tick_set_cb([]() -> uint32_t { return millis(); });
  ```
  Fehlt das → Display rendert genau einen Frame, dann Einfrieren (Touch läuft weiter).

- **`lv_obj_set_hidden()` existiert nicht in v9.** Kompatibilitäts-Wrapper in `Theme.h`; intern: `lv_obj_add_flag` / `lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN)`.

- `lv_indev_set_display(indev, disp)` ist in v9 Pflicht.

- LVGL-Render-Buffer: max. **2 × 16 KB** im internen SRAM (`MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA`). Größere Werte → `heap_caps_malloc` schlägt still fehl → schwarzer Bildschirm.

- `LCD_CLK_HZ` bleibt bei 16 MHz. Mit 12 MHz zeigte das Panel sein eingebautes Farb-Testbild.
- **Display stört WLAN:** Die LCD-Leitungen laufen auf `GPIO_DRIVE_CAP_0` (`_initDisplay()`). Mit der Standardstärke gab es bis zu 90 % Paketverlust trotz −49 dBm.

- Scroll-Limit auf **70px** setzen — höher als die ~50px X-Koordinaten-Quantisierung dieses Boards.

## Pins & Konfiguration

Alle GPIO-Pins in `src/config/HardwareConfig.h`. Bei anderem Board nur diese Datei anpassen.

- Fader und Taster hängen an Modulen am I²C-Bus, Adressen ebenfalls in `HardwareConfig.h`
- `platform` in `platformio.ini` ist auf 6.13.0 festgelegt (Arduino-Core 2). Die neueste Version 9 bringt Core 3 mit, damit bricht der Bau ab (`driver/pcnt.h` fehlt)
- Persistente Einstellungen (WiFi-SSID, IP, Button-Mapping) werden im NVS unter Namespace `tifetc` gespeichert (alter Projektname, nicht ändern: sonst gehen gespeicherte Einstellungen verloren) (`Config.h/.cpp` via `Preferences`)
- Erster Start ohne WiFi-Konfiguration → `Config::needsWifiSetup()` → automatisch `switchTab(TAB_WIFI)`

## Konsolen-API

HTTP GET, kein Auth, kein Body. Level-Skalen: Kanäle 0–100 (%, beim Lesen ungeklärt), Playbacks 0–255. Kanalnummern: 0-basiert intern, **1-basiert** in der API.

Offizielle Befehlsliste (OSC, die HTTP-Pfade sind gleich aufgebaut): https://www.etcconnect.com/webdocs/Controls/ColorSourceAV_onlinehelp/en/Content/CommandsOSC.html

Vollständige Referenz: Skill `colorsource-console` in Claude Code.
