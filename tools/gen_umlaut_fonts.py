#!/usr/bin/env python3
"""Erzeugt src/ui/fonts_umlaut.c: Umlaute etc. als Ergänzung zu den LVGL-Montserrat-Schriften.

Die eingebauten LVGL-Schriften enthalten nur ASCII. Die hier erzeugten Schriften
hängen in Theme.cpp als Fallback dahinter. Quelle: Montserrat-Medium (SIL OFL 1.1),
liegt LVGL bei. Aufruf: python3 tools/gen_umlaut_fonts.py (benötigt Pillow)
"""
import glob, os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.join(os.path.dirname(__file__), "..")
TTF = glob.glob(os.path.join(ROOT, ".pio/libdeps/*/lvgl/scripts/built_in_font/Montserrat-Medium.ttf"))[0]
CHARS = sorted("ÄÖÜäöüßéèàç–…")
SIZES = [14, 16, 20, 24]

out = ["// Automatisch erzeugt von tools/gen_umlaut_fonts.py – nicht von Hand ändern.",
       "// Montserrat, SIL Open Font License 1.1", "#include <lvgl.h>", ""]
for size in SIZES:
    font = ImageFont.truetype(TTF, size)
    data, dsc, top, bottom = [], ["    {0}"], 0, 0
    for c in CHARS:
        x0, y0, x1, y1 = font.getbbox(c, anchor="ls")
        w, h = x1 - x0, y1 - y0
        im = Image.new("L", (w, h), 0)
        ImageDraw.Draw(im).text((-x0, -y0), c, font=font, fill=255, anchor="ls")
        px = [(p + 8) // 17 for p in im.tobytes()]
        if len(px) % 2: px.append(0)
        dsc.append("    {.bitmap_index = %d, .adv_w = %d, .box_w = %d, .box_h = %d, .ofs_x = %d, .ofs_y = %d}"
                   % (len(data), round(font.getlength(c) * 16), w, h, x0, -y1))
        data += [px[i] << 4 | px[i + 1] for i in range(0, len(px), 2)]
        top, bottom = max(top, -y0), max(bottom, y1)
    first = ord(CHARS[0])
    offs = ", ".join(str(ord(c) - first) for c in CHARS)
    n = f"umlaut_{size}"
    out.append(f"static const uint8_t {n}_bitmap[] = {{")
    out += ["    " + ", ".join(f"0x{b:02x}" for b in data[i:i + 16]) + "," for i in range(0, len(data), 16)]
    out += ["};", f"static const lv_font_fmt_txt_glyph_dsc_t {n}_glyphs[] = {{", ",\n".join(dsc), "};",
            f"static const uint16_t {n}_codes[] = {{ {offs} }};",
            f"static const lv_font_fmt_txt_cmap_t {n}_cmaps[] = {{{{",
            f"    .range_start = {first}, .range_length = {ord(CHARS[-1]) - first + 1}, .glyph_id_start = 1,",
            f"    .unicode_list = {n}_codes, .glyph_id_ofs_list = NULL, .list_length = {len(CHARS)},",
            "    .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY }};",
            f"static const lv_font_fmt_txt_dsc_t {n}_dsc = {{",
            f"    .glyph_bitmap = {n}_bitmap, .glyph_dsc = {n}_glyphs, .cmaps = {n}_cmaps,",
            "    .kern_dsc = NULL, .kern_scale = 0, .cmap_num = 1, .bpp = 4, .kern_classes = 0, .bitmap_format = 0 };",
            f"const lv_font_t font_{n} = {{",
            "    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt, .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,",
            f"    .line_height = {top + bottom}, .base_line = {bottom}, .subpx = LV_FONT_SUBPX_NONE,",
            f"    .underline_position = -1, .underline_thickness = 1, .dsc = &{n}_dsc }};", ""]
open(os.path.join(ROOT, "src/ui/fonts_umlaut.c"), "w").write("\n".join(out))
print("ok", len(CHARS), "Zeichen x", SIZES)
