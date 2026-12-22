# TIF ETC Hardware-Fernbedienung

Firmware für eine Touch-Fernbedienung der Lichtkonsole ETC ColorSource AV,
auf dem Display-Board Guition ESP32-8048S043 (ESP32-S3, 800×480).

> **Ungetestete Vorabversion.** Die Firmware lief noch nie an einer echten Konsole,
> nur mit Demo-Daten. Bitte nicht in einer Vorstellung einsetzen.

| Bereich | Stand |
|---|---|
| Display, Touch, Menüs, WLAN | auf dem Gerät getestet |
| Befehle und Anzeigen der Konsole | nur mit Demo-Daten getestet |
| Automatische Konsolensuche | läuft im WLAN, Fund einer echten Konsole ungetestet |
| Taster, Encoder, Fader | noch nicht angeschlossen, ungetestet |

Inoffizielles Projekt, nicht von ETC.

## Bauen und aufspielen

Mit [PlatformIO](https://platformio.org):

```bash
pio run --target upload
```

Die Umgebung `debug` zeigt Demo-Daten ohne Konsole: `pio run -e debug --target upload`.
Technische Einzelheiten stehen in `CLAUDE.md`.

## Lizenz

MIT, siehe `LICENSE`. Ausnahmen: `lib/TAMC_GT911` steht unter Apache 2.0,
die Zeichen in `src/ui/fonts_umlaut.c` stammen aus Montserrat (SIL Open Font License 1.1).
