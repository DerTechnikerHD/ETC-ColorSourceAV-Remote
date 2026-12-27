#include "FaderTarget.h"
#include "Fader.h"
#include "../api/ColorSourceAPI.h"
#include "../config/Config.h"
#include "../ui/views/MainLayout.h"
#include "../ui/views/PlaybacksView.h"

uint8_t FaderTarget::current() {
    uint8_t mode = Config::instance().faderMode;
    if (mode != FADER_AUTO) return mode;
    switch (MainLayout::instance().activeTab()) {
        case TAB_CHANNELS:
        case TAB_STAGE:     return FADER_CHANNELS;
        case TAB_PLAYBACKS: {
            int n = PlaybacksView::instance().selectedPlayback();
            return n ? FADER_PLAYBACK_1 + n - 1 : FADER_OFF;
        }
        default:            return FADER_OFF;
    }
}

void FaderTarget::onMoved(int level) {
    ColorSourceAPI& api = ColorSourceAPI::instance();
    uint8_t t = current();
    if      (t == FADER_CHANNELS)   api.sendLatestFmt("cs/chan/at/%d", level);
    else if (t == FADER_HUE)        api.sendLatestFmt("cs/color/hs/%d/100", level * 359 / 100);
    else if (t >= FADER_PLAYBACK_1) api.sendLatestFmt("cs/playback/%d/level/%d.%02d", t - FADER_PLAYBACK_1 + 1, level / 100, level % 100);
}

// Farbton 0–359, -1 bei Weiß und Grau
static int _hue(const ChannelData& c) {
    int hi = max(c.r, max(c.g, c.b)), lo = min(c.r, min(c.g, c.b)), d = hi - lo;
    if (d == 0) return -1;
    int h = hi == c.r ? 60 * (c.g - c.b) / d : hi == c.g ? 120 + 60 * (c.b - c.r) / d : 240 + 60 * (c.r - c.g) / d;
    return (h + 360) % 360;
}

void FaderTarget::onChannels(const ChannelsData& d) {
    uint8_t t = current();
    if (t != FADER_CHANNELS && t != FADER_HUE) return;
    for (int i = 0; i < d.count; i++) {
        const ChannelData& c = d.channels[i];
        if (!c.selected) continue;               // bei mehreren zählt der erste
        int hue = _hue(c);
        if (t == FADER_CHANNELS) Fader::instance().follow(c.level);
        else if (hue >= 0)       Fader::instance().follow((hue * 100 + 180) / 359);
        return;
    }
}

void FaderTarget::onPlaybacks(const PlaybacksData& d) {
    int i = current() - FADER_PLAYBACK_1;
    if (i >= 0 && i < d.count) Fader::instance().follow((d.playbacks[i].level * 100 + 127) / 255);
}
