#pragma once

// ═══════════════════════════════════════════════════════════════
//  HardwareConfig.h  –  Pin-Belegung ESP32-8048S043 (Guition)
//
//  Verfügbare externe GPIO-Pins laut Schaltplan:
//    SPI-Klemmen:    IO11, IO12, IO13
//    UART-Klemmen:   IO17, IO18
//    SD-CS:          IO10
//  IO33–IO37 sind intern vom OPI-PSRAM belegt (nicht zugänglich).
//  IO14/IO21 sind Display-Datenpins (intern auf LCD-Connector).
//  IO19/IO20 sind Touch I2C, hier hängen auch die Module für
//  Taster und Fader. IO10 und IO18 sind frei.
// ═══════════════════════════════════════════════════════════════

// ── Display: Auflösung & Takt ─────────────────────────────────
#define LCD_H_RES       800
#define LCD_V_RES       480
#define LCD_CLK_HZ      (16 * 1000 * 1000)   // NICHT auf 12 MHz senken: Panel zeigte dann sein Farb-Testbild statt der UI

// ── Display: RGB-Parallel-Interface ──────────────────────────
#define PIN_LCD_DE      40
#define PIN_LCD_VSYNC   41
#define PIN_LCD_HSYNC   39
#define PIN_LCD_PCLK    42
#define PIN_LCD_BL       2   // Backlight (PWM)

// RGB565 Datenpins – Reihenfolge exakt aus Hersteller-Demo (Arduino_GFX)
// data_gpio_nums[0..4] = B0..B4, [5..10] = G0..G5, [11..15] = R0..R4
#define PIN_LCD_B0       8
#define PIN_LCD_B1       3
#define PIN_LCD_B2      46
#define PIN_LCD_B3       9
#define PIN_LCD_B4       1
#define PIN_LCD_G0       5
#define PIN_LCD_G1       6
#define PIN_LCD_G2       7
#define PIN_LCD_G3      15
#define PIN_LCD_G4      16
#define PIN_LCD_G5       4
#define PIN_LCD_R0      45
#define PIN_LCD_R1      48
#define PIN_LCD_R2      47
#define PIN_LCD_R3      21
#define PIN_LCD_R4      14

#define LCD_DATA_PINS   { PIN_LCD_B0, PIN_LCD_B1, PIN_LCD_B2, \
                          PIN_LCD_B3, PIN_LCD_B4, \
                          PIN_LCD_G0, PIN_LCD_G1, PIN_LCD_G2, \
                          PIN_LCD_G3, PIN_LCD_G4, PIN_LCD_G5, \
                          PIN_LCD_R0, PIN_LCD_R1, PIN_LCD_R2, \
                          PIN_LCD_R3, PIN_LCD_R4 }

// ── Touch: GT911 über I2C ────────────────────────────────────
#define PIN_TOUCH_SCL   20
#define PIN_TOUCH_SDA   19
#define PIN_TOUCH_RST   38   // laut Hersteller-Demo (TOUCH_GT911_RST)
#define PIN_TOUCH_INT   -1   // nicht angeschlossen (laut Demo: -1)
#define TOUCH_I2C_ADDR  0x5D // GT911 Adresse (alt: 0x14)

// ── Encoder Pan – SPI-Klemmen IO11/IO12 ─────────────────────
#define PIN_ENC_PAN_A   11
#define PIN_ENC_PAN_B   12
#define PIN_ENC_PAN_SW  -1   // kein Push-Button (kein freier Pin)

// ── Encoder Tilt – SPI-Klemme IO13 + UART-Klemme IO17 ───────
#define PIN_ENC_TILT_A  13
#define PIN_ENC_TILT_B  17
#define PIN_ENC_TILT_SW -1   // kein Push-Button

// ── Module am I²C-Bus des Touch (IO19/IO20) ──────────────────
//  Zugriff nur über hardware/I2CBus.h. Der Touch belegt 0x5D oder 0x14.
#define MCP23017_ADDR   0x20 // Taster 1–4 an GPA0–GPA3, jeweils gegen GND
#define ADS1115_ADDR    0x48 // Schleifer des Faders an A0
#define I2C_WAIT_MS     20   // so lange auf den Bus warten
#define I2C_MAX_ERRORS  10   // so viele Fehler nacheinander → Modul gilt als weg
#define I2C_RETRY_MS    5000 // fehlendes Modul so oft neu suchen

// ── Buttons ──────────────────────────────────────────────────
#define BTN_DEBOUNCE_MS  10
#define BTN_LONGPRESS_MS 800

// ── Fader ─────────────────────────────────────────────────────
//  3,3 V entsprechen rechnerisch 26400. Etwas Rand an beiden Enden,
//  damit 0 und 100 % auch mit Toleranzen sicher erreicht werden.
#define FADER_RAW_MIN    300
#define FADER_RAW_MAX    25300
#define FADER_DEADBAND   60  // ein Prozent sind 250
