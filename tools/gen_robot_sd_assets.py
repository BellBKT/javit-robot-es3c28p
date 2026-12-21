"""
Generate:
1. Ready-to-copy SD Card robot animation frames (360x420 RGB565 raw) in sdcard/javit_s31/
   with Stark HUD Arc Reactor glow & emotion tint variations from ironman_hd.png.
2. Compact embedded fallback robot portrait (180x220 RGB565 C array) in
   components/ui/src/robot_fallback_img.c so the 7" display shows Iron Man on first boot
   even before an SD card is inserted!
"""
import os
import struct
from PIL import Image, ImageDraw, ImageEnhance, ImageFilter

SRC_PNG = r"c:\Users\BELL_BKT\Documents\javit-robot-esp32s31\sdcard\javit\ironman_hd.png"
SD_OUT_DIR = r"c:\Users\BELL_BKT\Documents\javit-robot-esp32s31\sdcard\javit_s31"
FALLBACK_C = r"c:\Users\BELL_BKT\Documents\javit-robot-esp32s31\components\ui\src\robot_fallback_img.c"
FALLBACK_H = r"c:\Users\BELL_BKT\Documents\javit-robot-esp32s31\components\ui\include\robot_fallback_img.h"

BG_COLOR = (2, 6, 14)  # #02060E Stark HUD dark background


def rgb888_to_rgb565_bytes(img_rgb):
    pixels = img_rgb.tobytes()
    out = bytearray(img_rgb.width * img_rgb.height * 2)
    j = 0
    for i in range(0, len(pixels), 3):
        r, g, b = pixels[i], pixels[i + 1], pixels[i + 2]
        val = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
        out[j] = val & 0xFF
        out[j + 1] = (val >> 8) & 0xFF
        j += 2
    return bytes(out)


def render_pose(src_rgba, w, h, ring_color, y_shift=0, brightness=1.0, glow_radius=12):
    canvas = Image.new("RGBA", (w, h), (*BG_COLOR, 255))

    # Draw Stark HUD holographic ring behind Iron Man
    ring_layer = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(ring_layer)
    cx, cy = w // 2, int(h * 0.45)
    r1 = int(min(w, h) * 0.42)
    r2 = int(min(w, h) * 0.34)
    d.ellipse((cx - r1, cy - r1, cx + r1, cy + r1), outline=(*ring_color, 130), width=3)
    d.ellipse((cx - r2, cy - r2, cx + r2, cy + r2), outline=(*ring_color, 80), width=2)
    ring_glow = ring_layer.filter(ImageFilter.GaussianBlur(radius=glow_radius // 2))
    canvas = Image.alpha_composite(canvas, ring_glow)
    canvas = Image.alpha_composite(canvas, ring_layer)

    # Crop upper 62% of Iron Man (helmet + chest + Arc Reactor + arms) so he fills the HUD frame nicely
    crop_h = int(src_rgba.height * 0.62)
    upper = src_rgba.crop((0, 0, src_rgba.width, crop_h))
    scale = min((w * 0.94) / upper.width, (h * 0.94) / upper.height)
    nw, nh = max(1, int(upper.width * scale)), max(1, int(upper.height * scale))
    resized = upper.resize((nw, nh), Image.Resampling.LANCZOS)

    if brightness != 1.0:
        rgb = resized.convert("RGB")
        rgb = ImageEnhance.Brightness(rgb).enhance(brightness)
        resized = Image.merge("RGBA", (*rgb.split(), resized.split()[3]))

    px = (w - nw) // 2
    py = h - nh + y_shift
    canvas.paste(resized, (px, py), resized)
    return canvas.convert("RGB")


def main():
    src = Image.open(SRC_PNG).convert("RGBA")
    os.makedirs(SD_OUT_DIR, exist_ok=True)

    # 8 poses + breathing idle frames (360x420 RGB565 for SD Card)
    sd_specs = [
        ("idle_0.565", (0, 229, 255), 0, 1.00),
        ("idle_1.565", (0, 229, 255), -3, 1.05),
        ("idle_2.565", (0, 229, 255), 0, 1.00),
        ("idle_3.565", (0, 200, 235), 2, 0.96),
        ("listening.565", (0, 255, 196), -2, 1.08),
        ("thinking.565", (255, 183, 3), -1, 1.02),
        ("talking.565", (0, 229, 255), -4, 1.12),
        ("happy.565", (46, 204, 113), -4, 1.10),
        ("angry.565", (255, 59, 48), 2, 1.06),
        ("sleep.565", (80, 110, 140), 4, 0.72),
        ("alert.565", (255, 140, 0), -2, 1.12),
    ]
    for fname, color, ysh, br in sd_specs:
        frame = render_pose(src, 360, 420, color, y_shift=ysh, brightness=br)
        raw = rgb888_to_rgb565_bytes(frame)
        with open(os.path.join(SD_OUT_DIR, fname), "wb") as f:
            f.write(raw)
    print(f"Generated {len(sd_specs)} SD frames (360x420 RGB565) in {SD_OUT_DIR}")

    # Compact embedded fallback portrait (180x220 RGB565 = 79.2 KB in 16MB Flash)
    fw, fh = 180, 220
    fb_img = render_pose(src, fw, fh, (0, 229, 255), y_shift=0, brightness=1.04)
    fb_raw = rgb888_to_rgb565_bytes(fb_img)

    with open(FALLBACK_H, "w", encoding="utf-8") as fh_out:
        fh_out.write("#pragma once\n#include <stdint.h>\n#include \"lvgl.h\"\n")
        fh_out.write("#ifdef __cplusplus\nextern \"C\" {\n#endif\n")
        fh_out.write(f"#define JAVIT_FALLBACK_IMG_W {fw}\n")
        fh_out.write(f"#define JAVIT_FALLBACK_IMG_H {fh}\n")
        fh_out.write("extern const lv_image_dsc_t javit_robot_fallback_img;\n")
        fh_out.write("#ifdef __cplusplus\n}\n#endif\n")

    with open(FALLBACK_C, "w", encoding="utf-8") as fc_out:
        fc_out.write("#include \"robot_fallback_img.h\"\n\n")
        fc_out.write("static const LV_ATTRIBUTE_MEM_ALIGN uint8_t javit_robot_fallback_map[] = {\n")
        for i in range(0, len(fb_raw), 16):
            chunk = ", ".join(f"0x{b:02x}" for b in fb_raw[i:i + 16])
            fc_out.write(f"    {chunk},\n")
        fc_out.write("};\n\n")
        fc_out.write("const lv_image_dsc_t javit_robot_fallback_img = {\n")
        fc_out.write("    .header = {\n")
        fc_out.write("        .magic = LV_IMAGE_HEADER_MAGIC,\n")
        fc_out.write("        .cf = LV_COLOR_FORMAT_RGB565,\n")
        fc_out.write("        .flags = 0,\n")
        fc_out.write(f"        .w = {fw},\n")
        fc_out.write(f"        .h = {fh},\n")
        fc_out.write(f"        .stride = {fw * 2},\n")
        fc_out.write("        .reserved_2 = 0,\n")
        fc_out.write("    },\n")
        fc_out.write(f"    .data_size = sizeof(javit_robot_fallback_map),\n")
        fc_out.write("    .data = javit_robot_fallback_map,\n")
        fc_out.write("    .reserved = NULL,\n")
        fc_out.write("    .reserved_2 = NULL,\n")
        fc_out.write("};\n")
    print(f"Generated embedded fallback {FALLBACK_C} ({len(fb_raw)} bytes)")


if __name__ == "__main__":
    main()
