#!/usr/bin/env python3
"""Steuert den Debug-Build über USB und speichert Screenshots.
Aufruf: ui_shot.py <ausgabeordner> <befehl>...   z. B.  ui_shot.py /tmp/shots t0 t3 t5:p1
Jeder Eintrag ergibt ein PNG. ':' verkettet Befehle. Benötigt pyserial und Pillow."""
import os, sys, time
import serial
from PIL import Image

out, steps = sys.argv[1], sys.argv[2:]
os.makedirs(out, exist_ok=True)
s = serial.Serial()
s.port, s.baudrate, s.timeout, s.dtr, s.rts = os.environ.get("PORT", "/dev/ttyUSB0"), 115200, 0.2, False, False
s.open()

def collect(sec):
    end, b = time.time() + sec, b""
    while time.time() < end: b += s.read(4096)
    return b

def show(b): sys.stdout.write(b.decode("utf8", "replace"))

show(collect(8))                       # Öffnen startet das Board neu
for step in steps:
    for c in step.split(":"):
        if c[0] == "w": show(collect(float(c[1:]))); continue   # w3 = 3 s warten
        s.write(c.encode()); show(collect(1.2))
    s.reset_input_buffer(); s.write(b"s")
    b, end = b"", time.time() + 40
    px, pos = [], None
    while time.time() < end:
        b += s.read(8192)
        if pos is None:
            i = b.find(b"SHOT")
            if i < 0: continue
            pos = i + 4
        while pos + 3 <= len(b) and b[pos]:
            px += [b[pos + 1] | b[pos + 2] << 8] * b[pos]; pos += 3
        if pos + 3 <= len(b): break
    if len(px) != 384000: print(f"{step}: unvollständig ({len(px)} Pixel)"); continue
    im = Image.new("RGB", (800, 480))
    im.putdata([((p >> 11) * 255 // 31, (p >> 5 & 63) * 255 // 63, (p & 31) * 255 // 31) for p in px])
    name = os.path.join(out, step.replace(":", "_") + ".png"); im.save(name); print("->", name)
