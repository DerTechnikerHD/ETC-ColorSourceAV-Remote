#include "Config.h"

void Config::begin() {
    _prefs.begin(NVS_NAMESPACE, false);

    ssid        = _prefs.getString("ssid",         "");
    wifiPass    = _prefs.getString("wifi_pass",    "");
    consoleIp   = _prefs.getString("console_ip",   "");
    consolePort = _prefs.getUShort("console_port", 8080);

    btnCmd[0] = _prefs.getString("btn1", DEFAULT_BTN1);
    btnCmd[1] = _prefs.getString("btn2", DEFAULT_BTN2);
    btnCmd[2] = _prefs.getString("btn3", DEFAULT_BTN3);
    btnCmd[3] = _prefs.getString("btn4", DEFAULT_BTN4);

    // Frühere Versionen speicherten für „Kanalauswahl löschen“ den falschen Befehl
    for (String& cmd : btnCmd)
        if (cmd == "cs/key/clearchannels") cmd = "cs/key/clearselection";

    encPanDiv  = _prefs.getUChar("enc_pan_div",  2);
    encTiltDiv = _prefs.getUChar("enc_tilt_div", 2);

    faderMode  = _prefs.getUChar("fader", 0);

    english = _prefs.getUChar("lang", 0) == 1;

    _prefs.end();
}

void Config::save() {
    _prefs.begin(NVS_NAMESPACE, false);

    _prefs.putString("ssid",         ssid);
    _prefs.putString("wifi_pass",    wifiPass);
    _prefs.putString("console_ip",   consoleIp);
    _prefs.putUShort("console_port", consolePort);

    _prefs.putString("btn1", btnCmd[0]);
    _prefs.putString("btn2", btnCmd[1]);
    _prefs.putString("btn3", btnCmd[2]);
    _prefs.putString("btn4", btnCmd[3]);

    _prefs.putUChar("enc_pan_div",  encPanDiv);
    _prefs.putUChar("enc_tilt_div", encTiltDiv);
    _prefs.putUChar("fader", faderMode);
    _prefs.putUChar("lang", english ? 1 : 0);

    _prefs.end();
}
