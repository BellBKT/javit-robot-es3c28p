"""
Generate an LVGL v9.2-compatible Thai + ASCII C font file using Pillow + Windows LeelawUI.ttf.
Covers ASCII 0x0020..0x007E and Thai 0x0E01..0x0E5B (4-bit antialiased).
"""
import os
from PIL import Image, ImageDraw, ImageFont

FONT_PATH = r"C:\Windows\Fonts\LeelawUI.ttf"
if not os.path.exists(FONT_PATH):
    FONT_PATH = r"C:\Windows\Fonts\tahoma.ttf"

FONT_SIZE = 20
BPP = 4
OUT_C = r"c:\Users\BELL_BKT\Documents\javit-robot-esp32s31\components\ui\src\font_thai_20.c"
OUT_H = r"c:\Users\BELL_BKT\Documents\javit-robot-esp32s31\components\ui\include\font_thai_20.h"

RANGES = [
    (0x0020, 0x007E),  # Printable ASCII
    (0x0E01, 0x0E5B),  # Thai block
]


def pack_4bpp(gray_bytes, w, h):
    out = bytearray()
    n = w * h
    for i in range(0, n, 2):
        hi = (gray_bytes[i] >> 4) & 0x0F
        lo = (gray_bytes[i + 1] >> 4) & 0x0F if (i + 1) < n else 0
        out.append((hi << 4) | lo)
    return bytes(out)


def main():
    font = ImageFont.truetype(FONT_PATH, FONT_SIZE)
    ascent, descent = font.getmetrics()
    line_height = ascent + descent + 4
    base_line = descent + 2

    bitmaps = bytearray()
    glyph_dscs = [
        # Glyph ID 0 is reserved by LVGL
        (0, 0, 0, 0, 0, 0)
    ]
    cmaps = []

    for start_cp, end_cp in RANGES:
        glyph_id_start = len(glyph_dscs)
        for cp in range(start_cp, end_cp + 1):
            ch = chr(cp)
            adv_w = font.getlength(ch)
            # Render onto a generous canvas so Thai combining marks/vowels never clip
            cw, ch_h = 48, 48
            ox, oy = 12, 10
            img = Image.new("L", (cw, ch_h), 0)
            draw = ImageDraw.Draw(img)
            draw.text((ox, oy), ch, fill=255, font=font)
            bbox = img.getbbox()
            if bbox is None:
                glyph_dscs.append((len(bitmaps), int(round(adv_w * 16)), 0, 0, 0, 0))
                continue

            x0, y0, x1, y1 = bbox
            cropped = img.crop(bbox)
            bw, bh = cropped.size
            # LVGL ofs_x = distance from cursor X to left edge of bbox
            # LVGL ofs_y = distance from baseline UP to bottom edge of bbox
            ofs_x = x0 - ox
            baseline_y = oy + ascent
            ofs_y = baseline_y - y1

            bm_idx = len(bitmaps)
            bitmaps.extend(pack_4bpp(cropped.tobytes(), bw, bh))
            glyph_dscs.append((bm_idx, int(round(adv_w * 16)), bw, bh, ofs_x, ofs_y))

        cmaps.append((start_cp, end_cp - start_cp + 1, glyph_id_start))

    os.makedirs(os.path.dirname(OUT_H), exist_ok=True)
    with open(OUT_H, "w", encoding="utf-8") as fh:
        fh.write("/**\n * @file font_thai_20.h\n * @brief LVGL v9 Thai + ASCII 20px font (Leelawadee UI)\n */\n")
        fh.write("#pragma once\n\n")
        fh.write("#include \"lvgl.h\"\n\n")
        fh.write("#ifdef __cplusplus\nextern \"C\" {\n#endif\n\n")
        fh.write("LV_FONT_DECLARE(javit_font_thai_20);\n\n")
        fh.write("#ifdef __cplusplus\n}\n#endif\n")

    with open(OUT_C, "w", encoding="utf-8") as fc:
        fc.write("/* Auto-generated LVGL v9 Thai + ASCII 20px font (4bpp) */\n")
        fc.write("#include \"font_thai_20.h\"\n\n")

        fc.write("static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {\n")
        for i in range(0, len(bitmaps), 16):
            chunk = ", ".join(f"0x{b:02x}" for b in bitmaps[i:i + 16])
            fc.write(f"    {chunk},\n")
        fc.write("};\n\n")

        fc.write("static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {\n")
        for idx, adv, bw, bh, ox, oy in glyph_dscs:
            fc.write(
                f"    {{.bitmap_index = {idx}, .adv_w = {adv}, .box_w = {bw}, "
                f".box_h = {bh}, .ofs_x = {ox}, .ofs_y = {oy}}},\n"
            )
        fc.write("};\n\n")

        fc.write("static const lv_font_fmt_txt_cmap_t cmaps[] = {\n")
        for start_cp, length, gid_start in cmaps:
            fc.write(
                f"    {{.range_start = 0x{start_cp:04x}, .range_length = {length}, "
                f".glyph_id_start = {gid_start}, .unicode_list = NULL, "
                f".glyph_id_ofs_list = NULL, .list_length = 0, "
                f".type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY}},\n"
            )
        fc.write("};\n\n")

        fc.write("static const lv_font_fmt_txt_dsc_t font_dsc = {\n")
        fc.write("    .glyph_bitmap = glyph_bitmap,\n")
        fc.write("    .glyph_dsc = glyph_dsc,\n")
        fc.write("    .cmaps = cmaps,\n")
        fc.write("    .kern_dsc = NULL,\n")
        fc.write("    .kern_scale = 0,\n")
        fc.write(f"    .cmap_num = {len(cmaps)},\n")
        fc.write(f"    .bpp = {BPP},\n")
        fc.write("    .kern_classes = 0,\n")
        fc.write("    .bitmap_format = 0,\n")
        fc.write("};\n\n")

        fc.write("const lv_font_t javit_font_thai_20 = {\n")
        fc.write("    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,\n")
        fc.write("    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,\n")
        fc.write("    .release_glyph = NULL,\n")
        fc.write(f"    .line_height = {line_height},\n")
        fc.write(f"    .base_line = {base_line},\n")
        fc.write("    .subpx = LV_FONT_SUBPX_NONE,\n")
        fc.write("    .underline_position = -2,\n")
        fc.write("    .underline_thickness = 1,\n")
        fc.write("    .dsc = &font_dsc,\n")
        fc.write("    .fallback = NULL,\n")
        fc.write("    .user_data = NULL,\n")
        fc.write("};\n")

    print(f"Generated {OUT_C} ({len(bitmaps)} bitmap bytes, {len(glyph_dscs)} glyphs)")


if __name__ == "__main__":
    main()
