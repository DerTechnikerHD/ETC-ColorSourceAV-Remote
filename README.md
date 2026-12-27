# ETC ColorSource AV Remote

Firmware für eine Touch-Fernbedienung der Lichtkonsole ETC ColorSource AV,
auf dem Display-Board Guition ESP32-8048S043 (ESP32-S3, 800×480).

![Konzeptzeichnung: Display, vier Tasten, Fader für die Helligkeit und zwei Drehregler für Pan und Tilt](docs/bilder/konzept.png)

**[Im Browser ausprobieren](https://dertechnikerhd.github.io/ETC-ColorSourceAV-Remote/)**: die echte Oberfläche mit nachgestellter Konsole, ohne Hardware.

*Konzeptzeichnung, nicht maßstäblich. Gebaut ist bisher das Display, die Lage der Drehregler ist ein Vorschlag.*

> **Ungetestete Vorabversion.** Die Firmware lief noch nie an einer echten Konsole,
> nur mit Demo-Daten. Bitte nicht in einer Vorstellung einsetzen.

| Bereich | Stand |
|---|---|
| Display, Touch, Menüs, WLAN | auf dem Gerät getestet |
| Befehle und Anzeigen der Konsole | nur mit Demo-Daten getestet |
| Automatische Konsolensuche | läuft im WLAN, Fund einer echten Konsole ungetestet |
| Taster und Fader über MCP23017 und ADS1115 | in der Firmware, ohne die echten Module ungetestet |
| Drehencoder | noch nicht angeschlossen, ungetestet |

## Oberfläche

| Kanäle | Bühnenplan |
|:---:|:---:|
| ![Kanäle in ihrer Lichtfarbe mit Helligkeit](docs/bilder/kanaele.png) | ![Scheinwerfer an ihrem Platz auf der Bühne](docs/bilder/buehne.png) |
| **Playbacks** | **Cues** |
| ![Playbacks mit Starttaste und Pegel](docs/bilder/playbacks.png) | ![Cue-Liste mit GO, Zurück und Pause](docs/bilder/cues.png) |

- Jeder Kanal leuchtet in der Farbe und Helligkeit seines Scheinwerfers
- Blackout, Ton aus, Video aus und Pause sind auf jeder Seite erreichbar
- Findet die Konsole selbst im WLAN
- Deutsch und Englisch, umschaltbar in den Einstellungen
- Was die Tasten am Gehäuse auslösen und was der Fader steuert, lässt sich in den Einstellungen wählen:
  Helligkeit oder Farbton der gewählten Kanäle, ein festes Playback oder passend zur offenen Seite

<img src="docs/bilder/tasten.png" width="50%" alt="Einstellungen: Belegung der Tasten">

Die Bilder zeigen Demo-Daten.

## Geplanter Anschluss der Bedienteile

![Anschlussplan: Drehregler direkt am Board, Tasten über MCP23017 und Fader über ADS1115 am I²C-Bus](docs/bilder/anschluss.png)

Die freien Pins reichen nicht für alle Teile. Tasten und Fader hängen deshalb an zwei kleinen
Modulen, die sich den I²C-Bus mit dem Touch teilen.

| Bauteil | Anzahl | Wofür |
|---|---|---|
| Guition ESP32-8048S043 (kapazitiver Touch) | 1 | Display und Steuerung |
| Drehencoder | 2 | Pan und Tilt |
| Taster | 4 | Kanal zurück und vor, Auswahl löschen, Blackout |
| Schiebepoti, linear, 10 kΩ | 1 | Helligkeit |
| MCP23017-Modul | 1 | liest die Taster |
| ADS1115-Modul | 1 | liest den Fader |

An den Modulen:

| Modul | Adresse | Anschluss |
|---|---|---|
| MCP23017 | 0x20 (A0, A1, A2 an GND) | Taster 1 bis 4 an GPA0 bis GPA3, jeweils gegen GND |
| ADS1115 | 0x48 (ADDR an GND) | Schleifer des Schiebepotis an A0, die Enden an 3,3 V und GND |

Beide Module mit 3,3 V versorgen, nicht mit 5 V. Die Firmware sucht sie beim Start. Fehlt eines, läuft
alles andere normal weiter, die Einstellungen zeigen einen Hinweis und die Suche wiederholt sich alle
5 Sekunden.

Ab Werk sind die Taster belegt wie in der Tabelle oben. Wer schon Einstellungen gespeichert hat, behält
seine Belegung und wählt „Kanal zurück“ und „Kanal vor“ unter Einstellungen → Tasten. Die Konsole kennt
dafür keinen eigenen Befehl, deshalb liest die Fernbedienung die Auswahl und wählt den Nachbarkanal.

**Noch nicht nachgebaut.** Der Plan beruht auf dem Schaltplan der 5-Zoll-Version des Boards, die
Pins vor dem Löten bitte nachmessen. Mit den echten Modulen ist die Firmware noch nicht getestet.

**Idee: Motorfader.** Er fährt beim Wechsel von Kanal, Playback oder Cue selbst auf den richtigen Wert.
Die Browser-Demo zeigt das schon. Auf dem Gerät fehlen noch der Fader und seine Motorsteuerung.

Inoffizielles Projekt, nicht von ETC. Passend dazu gibt es eine
[Android-App](https://github.com/DerTechnikerHD/ETC-ColorSourceAV-Android-APP).

## Bauen und aufspielen

Mit [PlatformIO](https://platformio.org):

```bash
pio run --target upload
```

Die Umgebung `debug` zeigt Demo-Daten ohne Konsole: `pio run -e debug --target upload`.
Technische Einzelheiten stehen in `CLAUDE.md`.

Die Zeichnungen liegen zum Bearbeiten als SVG in `docs/zeichnungen`.

Die Browser-Demo in `docs/` baut `web/build.sh` aus demselben Quellcode (braucht [Emscripten](https://emscripten.org)).

## Lizenz

MIT, siehe `LICENSE`. Ausnahmen: `lib/TAMC_GT911` steht unter Apache 2.0,
die Zeichen in `src/ui/fonts_umlaut.c` stammen aus Montserrat (SIL Open Font License 1.1).
Lizenzen der Browser-Demo: `docs/demo/Lizenzen.txt` und `docs/demo/Montserrat-Lizenz.txt`.
