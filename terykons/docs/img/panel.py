#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The manual's picture of the FM-1's panel (panel.png, panel.uk.png): the panel as the browser emulator draws it
(the geometry of base/web/fm1panel.js, Charles Vestal's, MPL-2.0), the playing screen in its bezel, and what each
control does in Terykons, in the theme's amber: under each knob and button, the steps' numbers on the white keys, the
tracks on the first eight black keys, a line under the keys. Needs Pillow; the font is base/assets/fonts' Barlow Semi
Condensed, and for the Ukrainian words (Barlow has no Cyrillic) macOS's Avenir Next Condensed.

    python3 terykons/docs/img/panel.py            (both languages)"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
FONTS = HERE.parents[2] / "base" / "assets" / "fonts"
S = 2                                    # drawn at twice the panel's 1000 x 640, then halved: smooth edges
BODY, TRAY, KNOB, BTN, EDGE = (58, 61, 66), (38, 40, 44), (31, 33, 36), (46, 49, 53), (74, 77, 82)
KEY_W, KEY_B, LABEL, AMBER, INK = (217, 218, 220), (201, 202, 205), (232, 232, 234), (242, 166, 58), (40, 42, 46)
FOOT = 96                                # the band under the panel: what the keys do

WORDS = {
    "en": {
        "MASTER": "VOLUME", "SELECT": "TRACK", "PRESETS": "SOUNDS", "ALGORITHM": "ENGINE",
        "KNOBS": "THE PAGE'S FOUR KNOBS · HOME + K4: PATTERN",
        "FX": "EFFECT", "SEL": "MIXER", "ENV": "ENVELOPE", "LFO": "MODULATION", "EDIT": "SOUND", "GLO": "SETTINGS",
        "HOME": "MAIN", "SAVE": "PRESETS", "ARP": "ARPEGGIO", "SEQ": "STEPS", "PLAY": "START/STOP", "REC": "RECORD",
        "OCT": "OCTAVE · STEP PAGES",
        "foot1": "WHITE KEYS: NOTES · IN STEP MODE (SEQ) THE 16 STEPS: TAP ON / OFF, HOLD + KNOB: ITS OWN VALUE",
        "foot2": "BLACK KEYS 1–8 IN STEP MODE: THE TRACKS S1–S4, D1–D4 · FX HELD: LIVE · HOME, SEQ, EDIT, SAVE HELD: ITS KEYS",
    },
    "uk": {
        "MASTER": "ГУЧНІСТЬ", "SELECT": "ДОРІЖКА", "PRESETS": "ЗВУКИ", "ALGORITHM": "РУШІЙ",
        "KNOBS": "ЧОТИРИ РУЧКИ СТОРІНКИ · HOME + K4: ПАТЕРН",
        "FX": "ЕФЕКТ", "SEL": "МІКШЕР", "ENV": "ОБВІДНА", "LFO": "МОДУЛЯЦІЯ", "EDIT": "ЗВУК", "GLO": "НАЛАШТУВ.",
        "HOME": "ГОЛОВНА", "SAVE": "ПРЕСЕТИ", "ARP": "АРПЕДЖІО", "SEQ": "КРОКИ", "PLAY": "СТАРТ/СТОП", "REC": "ЗАПИС",
        "OCT": "ОКТАВА · СТОРІНКИ КРОКІВ",
        "foot1": "БІЛІ КЛАВІШІ: НОТИ · У ПОКРОКОВОМУ РЕЖИМІ (SEQ) 16 КРОКІВ: НАТИСНИ — Є ЧИ НЕМА, ТРИМАЙ + РУЧКА — СВОЄ ЗНАЧЕННЯ",
        "foot2": "ЧОРНІ 1–8 У ПОКРОКОВОМУ РЕЖИМІ: ДОРІЖКИ S1–S4, D1–D4 · FX ЗАТИСНУТО: LIVE · HOME, SEQ, EDIT, SAVE: ПІДКАЗКА",
    },
}
ROW1, ROW2 = ["FX", "SEL", "ENV", "LFO", "EDIT", "GLO"], ["HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"]
BLACK_AFTER = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14]
TRACKS = ["S1", "S2", "S3", "S4", "D1", "D2", "D3", "D4"]


CYRILLIC = "/System/Library/Fonts/Avenir Next Condensed.ttc"   # (Barlow has no Cyrillic: the Ukrainian words in
                                                                # macOS's Avenir Next Condensed Demi Bold)


def font(weight, size, lang="en"):
    if lang != "en":
        return ImageFont.truetype(CYRILLIC, size * S, index=2)
    name = {"bold": "BarlowSemiCondensed-Bold.ttf", "semi": "BarlowSemiCondensed-SemiBold.ttf",
            "medium": "BarlowSemiCondensed-Medium.ttf"}[weight]
    return ImageFont.truetype(str(FONTS / name), size * S)


def draw(lang):
    w = WORDS[lang]
    im = Image.new("RGB", (1000 * S, (640 + FOOT) * S), (24, 24, 24))
    d = ImageDraw.Draw(im)

    def rr(x, y, wd, h, r, fill, outline=None, width=0):
        d.rounded_rectangle([x * S, y * S, (x + wd) * S, (y + h) * S], r * S, fill=fill, outline=outline,
                            width=width * S)

    def circle(x, y, r, fill, outline=None, width=0):
        d.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], fill=fill, outline=outline, width=width * S)

    def text(x, y, s, f, fill, anchor="mm"):
        d.text((x * S, y * S), s, font=f, fill=fill, anchor=anchor)

    name_f, btn_f = font("semi", 17), font("semi", 14)
    role_f, small_f = font("bold", 14, lang), font("semi", 11, lang)
    foot_f = font("bold", 17, lang)
    key_f = font("bold", 13)
    rr(4, 4, 992, 632, 44, BODY)

    def knob(x, y, r, label, shown):
        circle(x, y, r + 5, TRAY)
        circle(x, y, r, KNOB, EDGE, 1)
        d.line([x * S, (y - r + 5) * S, x * S, (y - r + 15) * S], fill=LABEL, width=3 * S)
        text(x, y - r - 13, shown, name_f, LABEL)
        if label in w:
            text(x, y + r + 17, w[label], role_f, AMBER)

    knob(105, 100, 24, "MASTER", "MASTER")
    knob(215, 100, 24, "SELECT", "SELECT")
    knob(105, 205, 24, "PRESETS", "PRESET")
    knob(215, 205, 24, "ALGORITHM", "ALGO")
    for i in range(4):
        knob(610 + i * 104, 100, 22, f"KNOB{i + 1}", f"K{i + 1}")
    text(766, 139, w["KNOBS"], role_f, AMBER)

    rr(58, 258, 210, 58, 14, TRAY)
    for x, lab in ((72, "OCT-"), (170, "OCT+")):
        rr(x, 268, 82, 38, 9, BTN, EDGE, 1)
        text(x + 41, 287, lab, btn_f, LABEL)
    text(163, 328, w["OCT"], role_f, AMBER)

    rr(300, 44, 236, 236, 26, (17, 18, 20))   # the screen: the playing page in its bezel
    shot = Image.open(HERE / "screen-playing.png").convert("RGB").resize((212 * S, 212 * S), Image.NEAREST)
    im.paste(shot, (312 * S, 56 * S))

    rr(568, 160, 400, 140, 18, TRAY)
    for row, y in ((ROW1, 174), (ROW2, 236)):
        for i, lab in enumerate(row):
            x = 582 + i * 63
            rr(x, y, 54, 48, 9, BTN, EDGE, 1)
            text(x + 27, y + 17, "PLAY" if lab == "PLAY" else lab, btn_f, LABEL)
            role = w[lab]
            f = role_f if d.textlength(role, font=role_f) <= 50 * S else small_f
            text(x + 27, y + 35, role, f, AMBER)

    x0, y0, kw_all, kh = 36, 340, 928, 270
    rr(x0, y0, kw_all, kh, 18, TRAY)
    pitch = (kw_all - 24) / 16
    kw = pitch * 0.78
    for k, a in enumerate(BLACK_AFTER):
        x = x0 + 12 + (a + 1) * pitch - kw / 2
        rr(x, y0 + kh * 0.06, kw, kh * 0.33, kw / 2, KEY_B)
        if k < 8:
            text(x + kw / 2, y0 + kh * 0.06 + kh * 0.33 - 18, TRACKS[k], key_f, INK)
    for i in range(16):
        x = x0 + 12 + i * pitch + (pitch - kw) / 2
        rr(x, y0 + kh * 0.43, kw, kh * 0.52, kw / 2, KEY_W)
        text(x + kw / 2, y0 + kh * 0.43 + kh * 0.52 - 20, str(i + 1), key_f, INK)

    for n, line in enumerate((w["foot1"], w["foot2"])):
        assert d.textlength(line, font=foot_f) <= 980 * S, line      # (fits the width)
        text(500, 640 + 28 + 34 * n, line, foot_f, AMBER)
    out = im.resize((im.width * 7 // 10, im.height * 7 // 10), Image.LANCZOS)   # 1400 wide
    out.save(HERE / ("panel.png" if lang == "en" else f"panel.{lang}.png"), optimize=True)


for lang in WORDS:
    draw(lang)
