#!/usr/bin/env python3
"""Generate PS Vita LiveArea assets and 960x544 arcade bezel for Scoundrel."""

import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "src", "assets")
SCE_SYS = os.path.join(ROOT, "src", "sce_sys")
LIVEAREA = os.path.join(SCE_SYS, "livearea", "contents")
os.makedirs(LIVEAREA, exist_ok=True)

FONT_CABAL = os.path.join(ASSETS, "cabal.ttf")
FONT_MONO = os.path.join(ASSETS, "monofonto.ttf")


def load_cabal(size):
    return ImageFont.truetype(FONT_CABAL, size)


def load_mono(size):
    return ImageFont.truetype(FONT_MONO, size)


def crop_card(sheet, idx, cw=32, ch=48):
    cols = sheet.width // cw
    col = idx % cols
    row = idx // cols
    return sheet.crop((col * cw, row * ch, (col + 1) * cw, (row + 1) * ch))


def save_indexed(img, path):
    if img.mode == "RGBA":
        q = img.quantize(colors=256, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE)
    else:
        q = img.convert("RGB").quantize(colors=256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    q.save(path, optimize=True)


def paste_rotated(canvas, img, cx, cy, angle):
    rot = img.rotate(angle, resample=Image.Resampling.NEAREST, expand=True)
    canvas.alpha_composite(rot, (cx - rot.width // 2, cy - rot.height // 2))


def draw_title(canvas, cx, cy, size):
    draw = ImageDraw.Draw(canvas)
    font = load_cabal(size)
    text = "Scoundrel"
    bb = draw.textbbox((0, 0), text, font=font)
    tw, th = bb[2] - bb[0], bb[3] - bb[1]
    x = cx - tw // 2 - bb[0]
    y = cy - th // 2 - bb[1]
    draw.text((x - 3, y - 3), text, font=font, fill=(190, 100, 100, 255))
    draw.text((x, y), text, font=font, fill=(255, 255, 255, 255))


def main():
    back = Image.open(os.path.join(ASSETS, "back.png")).convert("RGBA")
    hearts = Image.open(os.path.join(ASSETS, "hearts.png")).convert("RGBA")
    diamonds = Image.open(os.path.join(ASSETS, "diamonds.png")).convert("RGBA")
    spades = Image.open(os.path.join(ASSETS, "spades.png")).convert("RGBA")

    ace_heart = crop_card(hearts, 0)
    ace_diamond = crop_card(diamonds, 0)
    ace_spade = crop_card(spades, 0)
    heart_10 = crop_card(hearts, 4)
    spade_k = crop_card(spades, 1)

    # 1. LiveArea background (840x500)
    bg = Image.new("RGBA", (840, 500), (14, 15, 18, 255))
    back2x = back.resize((64, 96), Image.Resampling.NEAREST)
    for x in range(4, 840, 68):
        bg.alpha_composite(back2x, (x, -26))
    # Subtle dark crimson divider line below top card border
    d_bg = ImageDraw.Draw(bg)
    d_bg.line((0, 76, 840, 76), fill=(120, 44, 48, 255), width=2)
    # Fanned cards on left & right
    c3 = lambda c: c.resize((96, 144), Image.Resampling.NEAREST)
    paste_rotated(bg, c3(ace_diamond), 125, 235, 12)
    paste_rotated(bg, c3(ace_heart), 175, 245, -6)
    paste_rotated(bg, c3(spade_k), 715, 235, -12)
    paste_rotated(bg, c3(ace_spade), 665, 245, 6)
    # Title at bottom of LiveArea
    draw_title(bg, 420, 428, 74)
    d_bg.text((16, 84), "revirtualis.net", font=load_mono(18), fill=(195, 195, 205, 220))
    save_indexed(bg.convert("RGB"), os.path.join(LIVEAREA, "bg.png"))

    # 2. Boot splash pic0.png (960x544)
    pic0 = Image.new("RGBA", (960, 544), (14, 15, 18, 255))
    for x in range(8, 960, 68):
        pic0.alpha_composite(back2x, (x, -20))
        pic0.alpha_composite(back2x, (x, 544 - 76))
    draw_title(pic0, 480, 195, 86)
    paste_rotated(pic0, c3(ace_heart), 360, 345, 10)
    paste_rotated(pic0, c3(ace_diamond), 480, 338, 0)
    paste_rotated(pic0, c3(ace_spade), 600, 345, -10)
    save_indexed(pic0.convert("RGB"), os.path.join(SCE_SYS, "pic0.png"))

    # 3. Bubble icon icon0.png (128x128): dark felt + fanned back/spade/heart cards
    icon = Image.new("RGBA", (128, 128), (18, 20, 24, 255))
    d_ic = ImageDraw.Draw(icon)
    d_ic.rectangle((4, 4, 123, 123), outline=(145, 50, 54, 255), width=2)
    c2 = lambda c: c.resize((52, 78), Image.Resampling.NEAREST)
    paste_rotated(icon, c2(ace_heart), 44, 68, 14)
    paste_rotated(icon, c2(ace_spade), 84, 68, -14)
    paste_rotated(icon, c2(back), 64, 62, 0)
    save_indexed(icon.convert("RGB"), os.path.join(SCE_SYS, "icon0.png"))

    # 4. Launch button startup.png (280x158) - full area saying "Scoundrel"
    startup = Image.new("RGBA", (280, 158), (0, 0, 0, 0))
    ds = ImageDraw.Draw(startup)
    ds.rectangle((0, 0, 279, 157), fill=(142, 42, 46, 255), outline=(235, 160, 160, 255), width=4)
    ds.rectangle((8, 8, 271, 149), outline=(80, 22, 25, 255), width=3)
    f_btn = load_cabal(46)
    bb = ds.textbbox((0, 0), "Scoundrel", font=f_btn)
    bw, bh = bb[2] - bb[0], bb[3] - bb[1]
    ds.text((140 - bw // 2 + 2 - bb[0], 79 - bh // 2 + 2 - bb[1]), "Scoundrel", font=f_btn, fill=(30, 10, 10, 230))
    ds.text((140 - bw // 2 - bb[0], 79 - bh // 2 - bb[1]), "Scoundrel", font=f_btn, fill=(255, 255, 255, 255))
    save_indexed(startup.convert("RGB"), os.path.join(LIVEAREA, "startup.png"))

    # 5. LiveArea template.xml
    template_xml = """<?xml version="1.0" encoding="utf-8"?>
<livearea style="a1" format-ver="01.00" content-rev="1">
  <livearea-background>
    <image>bg.png</image>
  </livearea-background>
  <gate>
    <startup-image>startup.png</startup-image>
  </gate>
</livearea>
"""
    with open(os.path.join(LIVEAREA, "template.xml"), "w", encoding="utf-8", newline="\n") as fp:
        fp.write(template_xml)

    # 6. 960x544 Arcade Bezel (src/assets/vita_bezel.png)
    bezel = Image.new("RGBA", (960, 544), (0, 0, 0, 0))
    db = ImageDraw.Draw(bezel)
    panel_bg = (24, 24, 27, 255)
    rail_accent = (158, 52, 56, 255)
    rail_dark = (58, 22, 24, 255)
    box_fill = (35, 35, 39, 255)
    box_border = (84, 84, 92, 255)
    txt_main = (232, 232, 236, 255)
    txt_sub = (176, 176, 184, 255)
    txt_accent = (224, 130, 130, 255)

    db.rectangle((0, 0, 116, 543), fill=panel_bg)
    db.rectangle((843, 0, 959, 543), fill=panel_bg)
    for x in range(12, 112, 20):
        db.line((x, 0, x, 543), fill=(30, 30, 34, 255), width=1)
    for x in range(855, 955, 20):
        db.line((x, 0, x, 543), fill=(30, 30, 34, 255), width=1)
    db.rectangle((112, 0, 116, 543), fill=rail_accent)
    db.rectangle((109, 0, 111, 543), fill=rail_dark)
    db.rectangle((843, 0, 847, 543), fill=rail_accent)
    db.rectangle((848, 0, 850, 543), fill=rail_dark)

    f_lbl = load_mono(14)
    f_sm = load_mono(12)

    def draw_centered(draw, cx, y, text, font, fill):
        bb = draw.textbbox((0, 0), text, font=font)
        draw.text((cx - (bb[2] - bb[0]) // 2 - bb[0], y - bb[1]), text, font=font, fill=fill)

    # Left panel: title + navigation controls + Ace of Hearts
    draw_centered(db, 56, 22, "SCOUNDREL", load_cabal(18), txt_main)
    draw_centered(db, 56, 46, "DUNGEON", f_sm, txt_accent)
    draw_centered(db, 56, 62, "SOLITAIRE", f_sm, txt_accent)

    db.rounded_rectangle((10, 155, 102, 345), radius=8, fill=box_fill, outline=box_border, width=1)
    draw_centered(db, 56, 168, "NAVIGATE", f_sm, txt_accent)
    db.line((18, 188, 94, 188), fill=(62, 62, 68, 255), width=1)
    db.rectangle((48, 204, 64, 240), fill=(72, 72, 78, 255), outline=(140, 140, 150, 255))
    db.rectangle((38, 214, 74, 230), fill=(72, 72, 78, 255), outline=(140, 140, 150, 255))
    db.rectangle((49, 215, 63, 229), fill=(72, 72, 78, 255))
    draw_centered(db, 56, 252, "D-PAD", f_sm, txt_sub)
    draw_centered(db, 56, 268, "L-STICK", f_sm, txt_sub)
    draw_centered(db, 56, 294, "OR TOUCH", f_sm, txt_main)
    draw_centered(db, 56, 312, "CARDS", f_sm, txt_sub)

    bezel.alpha_composite(heart_10.resize((64, 96), Image.Resampling.NEAREST), (24, 426))

    # Right panel: PS Vita badge + Cross/Circle actions + Ace of Spades
    draw_centered(db, 903, 26, "PS VITA", f_sm, txt_sub)
    draw_centered(db, 903, 44, "EDITION", f_sm, txt_accent)

    db.rounded_rectangle((857, 155, 949, 345), radius=8, fill=box_fill, outline=box_border, width=1)
    draw_centered(db, 903, 168, "ACTIONS", f_sm, txt_accent)
    db.line((865, 188, 941, 188), fill=(62, 62, 68, 255), width=1)
    # Cross glyph
    db.ellipse((887, 200, 919, 232), fill=(52, 52, 58, 255), outline=(170, 170, 182, 255), width=2)
    db.line((895, 208, 911, 224), fill=(120, 178, 235, 255), width=2)
    db.line((911, 208, 895, 224), fill=(120, 178, 235, 255), width=2)
    draw_centered(db, 903, 240, "SELECT", f_lbl, txt_main)
    # Circle glyph
    db.ellipse((887, 272, 919, 304), fill=(52, 52, 58, 255), outline=(170, 170, 182, 255), width=2)
    db.ellipse((894, 279, 912, 297), outline=(235, 110, 110, 255), width=2)
    draw_centered(db, 903, 312, "BACK", f_lbl, txt_main)

    bezel.alpha_composite(ace_spade.resize((64, 96), Image.Resampling.NEAREST), (871, 426))

    bezel.save(os.path.join(ASSETS, "vita_bezel.png"), optimize=True)
    print("Generated all Scoundrel Vita assets successfully.")


if __name__ == "__main__":
    main()
