#pragma once
#include "../api/APIModels.h"

// ═══════════════════════════════════════════════════════════════
//  FaderTarget.h  –  Was der Fader steuert (Einstellungen → Regler)
//
//  Beide Richtungen: Bewegung von Hand → Befehl an die Konsole,
//  Wert in der Konsole → Stellung, die ein Motorfader anfährt.
//  Läuft auf Core 0 (HWInputTask und APITask).
// ═══════════════════════════════════════════════════════════════

enum FaderMode : uint8_t {          // so im NVS gespeichert, Werte nicht ändern
    FADER_AUTO       = 0,           // Kanäle, Bühne: Auswahl. Playbacks: das umrandete
    FADER_CHANNELS   = 1,
    FADER_HUE        = 2,
    FADER_OFF        = 3,
    FADER_PLAYBACK_1 = 11,          // bis 10 + MAX_PLAYBACKS
};

namespace FaderTarget {
    // Was gerade gilt: FADER_CHANNELS, FADER_HUE, FADER_PLAYBACK_1… oder FADER_OFF
    uint8_t current();
    void onMoved(int level);                     // 0–100, von Hand bewegt
    void onChannels(const ChannelsData& d);
    void onPlaybacks(const PlaybacksData& d);
}
