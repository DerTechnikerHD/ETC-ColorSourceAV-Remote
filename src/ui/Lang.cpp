#include "Lang.h"
#include "../config/Config.h"
#include "views/CuesView.h"
#include "views/PatchView.h"
#include "views/PlaybacksView.h"
#include "views/SettingsView.h"
#include <string.h>

// Die englischen Texte müssen eindeutig sein, sonst findet das Zurückschalten den falschen.
static const struct { const char* de; const char* en; } TEXTS[] = {
    // Rahmen
    { "Kanäle",        "Channels" },
    { "Bühne",         "Stage" },
    { "Einstellungen", "Settings" },
    { "Keine Konsole", "No console" },
    { "Unbenannte Show", "Untitled show" },
    { "Ton aus",       "Audio off" },
    { "Video aus",     "Video off" },
    // Kanäle und Bühne
    { "Noch keine Konsole verbunden.\n\nUnter Einstellungen das WLAN wählen\nund die Konsole suchen.",
      "No console connected yet.\n\nGo to Settings, choose your Wi-Fi\nand search for the console." },
    { "Der Patch der Konsole ist leer.", "The console's patch is empty." },
    { "Der Bühnenplan erscheint, sobald die Konsole verbunden ist.", "The stage plan appears once the console is connected." },
    // Playbacks
    { LV_SYMBOL_LEFT "  Seite zurück", LV_SYMBOL_LEFT "  Previous page" },
    { "Seite vor  " LV_SYMBOL_RIGHT,   "Next page  " LV_SYMBOL_RIGHT },
    { "Seite %d", "Page %d" },
    { "Playbacks erscheinen, sobald die Konsole verbunden ist.", "Playbacks appear once the console is connected." },
    { "Keine Playbacks auf dieser Seite", "No playbacks on this page" },
    // Cues
    { LV_SYMBOL_PREV "  Zurück", LV_SYMBOL_PREV "  Back" },
    { "Aktiv: %s",    "Active: %s" },
    { "Nächster: %s", "Next: %s" },
    { "Ein",   "In" },
    { "Aus",   "Out" },
    { "Folge", "Follow" },
    // Patch
    { "Kanal",      "Chan." },
    { "Hersteller", "Manufacturer" },
    { "Modell",     "Model" },
    { "Adressen",   "Addresses" },
    // Einstellungen: Konsole
    { "Konsole", "Console" },
    { "WLAN",    "Wi-Fi" },
    { "Tasten",  "Buttons" },
    { "Regler",  "Controls" },
    { "Noch keine Konsole verbunden", "No console connected yet" },
    { "IP-Adresse", "IP address" },
    { "Verbinden",  "Connect" },
    { LV_SYMBOL_REFRESH "  Konsole suchen", LV_SYMBOL_REFRESH "  Find console" },
    { "Sucht im selben WLAN", "Searches the same Wi-Fi" },
    { "IP-Adresse oder Port ist ungültig", "IP address or port is invalid" },
    { "Verbinde mit %s …",    "Connecting to %s …" },
    { "Verbunden mit %s",     "Connected to %s" },
    { "Keine Antwort von %s", "No answer from %s" },
    { "Erst mit einem WLAN verbinden",        "Connect to a Wi-Fi first" },
    { "Suche läuft, etwa 10 Sekunden …",      "Searching, about 10 seconds …" },
    { "Nichts gefunden. Ist die Konsole an?", "Nothing found. Is the console on?" },
    { "1 Konsole gefunden",        "1 console found" },
    { "Gefunden, bitte antippen:", "Found, please tap one:" },
    // Einstellungen: WLAN
    { "Verbunden mit %s\nEigene Adresse: %s", "Connected to %s\nOwn address: %s" },
    { "Nicht verbunden", "Not connected" },
    { LV_SYMBOL_WIFI "  Netzwerk wählen", LV_SYMBOL_WIFI "  Choose network" },
    // Einstellungen: Tasten
    { "Was die Tasten am Gehäuse auslösen", "What the buttons on the case do" },
    { "Taste %d",             "Button %d" },
    { "Zurück",               "Back" },
    { "Kanal zurück",         "Previous channel" },
    { "Kanal vor",            "Next channel" },
    { "Medien-Pause",         "Pause media" },
    { "Kanalauswahl löschen", "Clear channel selection" },
    { "Alles löschen",        "Clear all" },
    { "Snapshot speichern",   "Record snapshot" },
    { "Cue speichern",        "Record cue" },
    { "Tastenmodul nicht gefunden", "Button module not found" },
    // Einstellungen: Regler
    { "Empfindlichkeit der Drehregler", "Sensitivity of the knobs" },
    { "%s: jeder Impuls zählt",     "%s: every pulse counts" },
    { "%s: jeder %d. Impuls zählt", "%s: one in %d pulses counts" },
    { "Was der Fader steuert", "What the fader controls" },
    { "Passend zur Seite: Kanäle oder Playback", "By page: channels or playback" },
    { "Helligkeit der gewählten Kanäle", "Level of the selected channels" },
    { "Farbton der gewählten Kanäle",    "Hue of the selected channels" },
    { "Fadermodul nicht gefunden", "Fader module not found" },
    { "Nichts",  "Nothing" },
    { "schnell", "fast" },
    { "fein",    "fine" },
    // WLAN wählen
    { LV_SYMBOL_LEFT "  Zurück", LV_SYMBOL_LEFT "  Back" },
    { "WLAN wählen", "Choose Wi-Fi" },
    { "Bereit",      "Ready" },
    { LV_SYMBOL_REFRESH "  Neu suchen", LV_SYMBOL_REFRESH "  Search again" },
    { "Suche Netzwerke …",        "Searching for networks …" },
    { "Keine Netzwerke gefunden", "No networks found" },
    { "%d Netzwerke gefunden",    "Networks found: %d" },
    { "stark",   "strong" },
    { "mittel",  "medium" },
    { "schwach", "weak" },
    { "Passwort", "Password" },
    { "Passwort für: %s", "Password for: %s" },
    { "Verbinde …", "Connecting …" },
    { LV_SYMBOL_OK " Verbunden!", LV_SYMBOL_OK " Connected!" },
    { "Keine Verbindung. Passwort prüfen.", "No connection. Check the password." },
};

const char* T(const char* german) {
    if (Config::instance().english)
        for (auto& t : TEXTS) if (strcmp(t.de, german) == 0) return t.en;
    return german;
}

void lang_label(lv_obj_t* label, const char* german) {
    // Nur Texte aus der Tabelle: Namen aus der Konsole bleiben, wie sie sind
    for (auto& t : TEXTS) if (strcmp(t.de, german) == 0) { lv_obj_add_flag(label, LV_OBJ_FLAG_USER_1); break; }
    lv_label_set_text(label, T(german));
}

static lv_obj_tree_walk_res_t _relabel(lv_obj_t* o, void*) {
    if (!lv_obj_has_flag(o, LV_OBJ_FLAG_USER_1) || !lv_obj_check_type(o, &lv_label_class)) return LV_OBJ_TREE_WALK_NEXT;
    bool english = Config::instance().english;
    const char* now = lv_label_get_text(o);
    for (auto& t : TEXTS) {
        if (strcmp(english ? t.de : t.en, now) != 0) continue;
        lv_label_set_text(o, english ? t.en : t.de);
        break;
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

void lang_set(bool english) {
    Config& c = Config::instance();
    if (c.english == english) return;
    c.english = english;
    c.save();

    lv_obj_tree_walk(lv_screen_active(), _relabel, nullptr);
    lv_obj_tree_walk(lv_layer_top(), _relabel, nullptr);
    // Tabellen, Auswahllisten und zusammengesetzte Texte
    PlaybacksView::instance().relabel();
    CuesView::instance().relabel();
    PatchView::instance().relabel();
    SettingsView::instance().relabel();
}
