#!/usr/bin/env python3
"""Draw the pixel-art sheets for EYESORE.

Матоко: pink hair, cyan eyes, dark thermoptic suit, katana. Enemies are
hunter androids. Style target is Blade Runner neon over a cold indigo city.

Sheets land in Content/Art/Textures and are imported by Tools/gen_assets.py
inside the editor. Frames are 64x96 at PPU 1 (96 cm tall in a 432 cm view).

Run:  python3 Tools/gen_sprites.py
"""

from pathlib import Path
import random

from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent.parent / "Content" / "Art" / "Textures"
OUT.mkdir(parents=True, exist_ok=True)

ART_VERSION = 1

# ---- palette -------------------------------------------------------------
HAIR = (255, 95, 168, 255)        # matoko pink
HAIR_DARK = (176, 40, 112, 255)
HAIR_HI = (255, 176, 214, 255)
SKIN = (240, 219, 228, 255)
EYE = (63, 224, 232, 255)
EYE_HI = (210, 255, 255, 255)
INK = (12, 14, 28, 255)
SUIT = (30, 38, 64, 255)
SUIT_HI = (58, 70, 112, 255)
SUIT_LO = (12, 16, 32, 255)
SEAM = (63, 224, 232, 255)        # cyan suit seams
BLADE = (216, 244, 255, 255)
BLADE_GLOW = (63, 224, 232, 255)
GRIP = (20, 24, 40, 255)

HUNTER = (40, 30, 58, 255)        # enemy android
HUNTER_HI = (78, 58, 100, 255)
HUNTER_EYE = (255, 74, 96, 255)
HUNTER_EYE_HI = (255, 190, 200, 255)

SHARD = (120, 226, 255, 255)
SHARD_CORE = (255, 255, 255, 255)

STONE = (22, 26, 46, 255)
STONE_HI = (44, 54, 90, 255)
STONE_LO = (10, 12, 26, 255)
NEON_TRIM = (255, 95, 168, 255)

NIGHT_TOP = (8, 10, 26, 255)
NIGHT_MID = (22, 22, 52, 255)
NIGHT_LO = (48, 34, 78, 255)
TOWER = (12, 14, 32, 255)
TOWER_HI = (22, 28, 54, 255)
WINDOW_CYAN = (86, 220, 235, 255)
WINDOW_AMBER = (255, 176, 96, 255)
NEON_PINK = (255, 95, 168, 255)
NEON_CYAN = (63, 224, 232, 255)
MOON = (232, 238, 255, 255)

W, H = 64, 96


def stamp_version(img):
    img.putpixel((0, 0), (ART_VERSION, 0, 0, 255))


def sheet(frames, path, w=W, h=H):
    img = Image.new("RGBA", (w * len(frames), h), (0, 0, 0, 0))
    for i, frame in enumerate(frames):
        img.paste(frame, (i * w, 0))
    stamp_version(img)
    img.save(path)
    print(f"wrote {path} ({img.width}x{img.height}, {len(frames)} frames)")


def limb(d, p0, p1, width, color, outline=INK):
    d.line([p0, p1], fill=outline, width=width + 3)
    d.line([p0, p1], fill=color, width=width)


def block(d, box, fill, outline=INK, width=2):
    d.rectangle(box, fill=fill, outline=outline, width=width)


# ---- matoko --------------------------------------------------------------
def matoko(pose, phase=0.0):
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    if pose == "death":
        # the runaway stops: collapsed, hair spilled, blade dropped
        block(d, (8, 78, 52, 90), SUIT_LO)
        block(d, (12, 68, 44, 80), SUIT)
        d.ellipse([14, 66, 34, 84], fill=SKIN, outline=INK, width=2)
        d.rectangle([20, 72, 28, 76], fill=EYE)
        for i in range(10):                               # spilled hair
            d.line([(24, 76), (4 + i * 5, 90 - (i % 3) * 2)], fill=HAIR_DARK, width=3)
        limb(d, (42, 84), (60, 92), 3, BLADE)
        stamp_version(img)
        return img

    # ---- gait ----
    bob = 0
    if pose == "run":
        s = 1 if phase < 0.5 else -1
        legs = [((30, 60), (24 - 8 * s, 92)), ((34, 60), (40 + 8 * s, 92))]
        bob = 2 if phase < 0.5 else 0
        sway = 6 * s
    elif pose == "jump":
        legs = [((30, 60), (22, 78)), ((34, 60), (42, 72))]
        sway = -8
    elif pose == "fall":
        legs = [((30, 60), (20, 90)), ((34, 60), (40, 91))]
        sway = -10
    elif pose == "slash":
        if phase < 0.34:                                  # windup
            legs = [((30, 60), (20, 92)), ((34, 60), (40, 92))]
            blade = ((36, 36), (58, 16))
            sway = -5
        elif phase < 0.67:                                # strike
            legs = [((30, 60), (24, 92)), ((34, 60), (42, 92))]
            blade = ((36, 36), (62, 44))
            sway = 8
        else:                                             # recover
            legs = [((30, 60), (28, 92)), ((34, 60), (38, 92))]
            blade = ((36, 36), (54, 50))
            sway = 3
    else:                                                 # idle
        legs = [((30, 60), (28, 92)), ((34, 60), (38, 92))]
        blade = ((36, 36), (56, 56))
        sway = 1 if phase >= 0.5 else -1
        bob = 1 if phase >= 0.5 else 0
    if pose in ("run", "jump", "fall"):
        blade = ((36, 36), (58, 58))

    hip = (32, 60 - bob)
    shoulder = (32, 34 - bob)

    # far leg, then far arm holding the hilt
    limb(d, legs[0][0], (legs[0][1][0], legs[0][1][1] - bob), 7, SUIT_LO)
    limb(d, (30, shoulder[1] + 2), (blade[0][0] - 2, blade[0][1]), 5, SUIT)

    # torso
    block(d, (23, shoulder[1], 41, hip[1] + 2), SUIT)
    d.rectangle((23, shoulder[1], 41, shoulder[1] + 6), fill=SUIT_HI)
    d.line([(32, shoulder[1] + 8), (32, hip[1])], fill=SEAM, width=1)
    d.rectangle((27, hip[1] - 2, 37, hip[1] + 2), fill=HAIR_DARK)

    # head
    hy = shoulder[1] - 22
    d.ellipse((23, hy, 41, hy + 20), fill=SKIN, outline=INK, width=2)
    d.rectangle((29, hy + 10, 35, hy + 15), fill=EYE)     # near eye
    d.rectangle((30, hy + 11, 32, hy + 13), fill=EYE_HI)
    d.line([(26, hy + 17), (31, hy + 17)], fill=INK, width=1)

    # hair: ragged crown, long strands behind
    d.polygon([(20, hy - 4), (44, hy - 4), (44, hy + 5), (41, hy + 9), (38, hy + 4),
               (35, hy + 10), (32, hy + 5), (29, hy + 10), (26, hy + 4), (23, hy + 9),
               (20, hy + 5)], fill=HAIR)
    for x0, x1, y1 in ((21, 24, 46), (24, 27, 52), (40, 43, 50), (43, 46, 44)):
        d.line([(x0, hy + 6), (x1 + sway, y1)], fill=HAIR, width=3)
    d.rectangle((22, hy - 3, 28, hy), fill=HAIR_HI)

    # near leg
    limb(d, legs[1][0], (legs[1][1][0], legs[1][1][1] - bob), 7, SUIT)

    # katana
    d.line([blade[0], blade[1]], fill=BLADE_GLOW, width=5)
    d.line([blade[0], blade[1]], fill=BLADE, width=2)
    d.line([(blade[0][0] - 2, blade[0][1] + 2), (blade[0][0] + 2, blade[0][1] - 2)],
           fill=GRIP, width=3)

    stamp_version(img)
    return img


# ---- hunter android ------------------------------------------------------
def hunter(phase=0):
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    bob = 2 if phase % 2 else 0
    top = 8 + bob
    swing = 1 if phase < 2 else -1

    # reverse-jointed legs
    limb(d, (28, 62), (22 + 8 * swing, 92), 7, HUNTER)
    limb(d, (36, 62), (42 - 8 * swing, 92), 7, HUNTER)

    # chassis
    block(d, (20, top + 14, 44, 64), HUNTER)
    d.rectangle((20, top + 14, 44, top + 22), fill=HUNTER_HI)
    d.line([(32, top + 24), (32, 62)], fill=HUNTER_HI, width=1)
    d.rectangle((26, 56, 38, 62), fill=HUNTER_HI)

    # head: slab with a single visor eye
    block(d, (24, top, 40, top + 16), HUNTER)
    d.rectangle((27, top + 6, 37, top + 10), fill=HUNTER_EYE)
    d.rectangle((29, top + 7, 32, top + 9), fill=HUNTER_EYE_HI)

    # antenna + shoulder pads
    d.line([(40, top + 2), (48, top - 6)], fill=HUNTER, width=2)
    d.rectangle((16, top + 12, 22, top + 20), fill=HUNTER_HI)
    d.rectangle((42, top + 12, 48, top + 20), fill=HUNTER_HI)

    # arms
    limb(d, (20, top + 22), (14, top + 44), 5, HUNTER_HI)
    limb(d, (44, top + 22), (52, top + 42), 5, HUNTER_HI)

    stamp_version(img)
    return img


# ---- shard (memory fragment) --------------------------------------------
def shard():
    img = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.polygon([(16, 2), (27, 16), (16, 30), (5, 16)], fill=SHARD, outline=INK)
    d.polygon([(16, 8), (22, 16), (16, 24), (10, 16)], fill=SHARD_CORE)
    stamp_version(img)
    return img


# ---- tile ----------------------------------------------------------------
def tile():
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    block(d, (0, 0, 63, 63), STONE)
    d.rectangle((0, 0, 63, 5), fill=STONE_HI)
    d.rectangle((0, 59, 63, 63), fill=STONE_LO)
    d.rectangle((0, 0, 5, 63), fill=STONE_HI)
    d.rectangle((59, 0, 63, 63), fill=STONE_LO)
    d.rectangle((2, 6, 61, 8), fill=NEON_TRIM)      # neon strip under the top edge
    rng = random.Random(7)
    for _ in range(24):
        x, y = rng.randrange(8, 56), rng.randrange(12, 56)
        d.point((x, y), fill=STONE_HI if rng.random() < 0.5 else STONE_LO)
    stamp_version(img)
    return img


# ---- backdrop ------------------------------------------------------------
def backdrop():
    w, h = 3200, 432
    img = Image.new("RGBA", (w, h), NIGHT_TOP)
    d = ImageDraw.Draw(img)

    for y in range(h):
        t = y / (h - 1)
        if t < 0.6:
            k = t / 0.6
            c = tuple(int(NIGHT_TOP[i] + (NIGHT_MID[i] - NIGHT_TOP[i]) * k) for i in range(3))
        else:
            k = (t - 0.6) / 0.4
            c = tuple(int(NIGHT_MID[i] + (NIGHT_LO[i] - NIGHT_MID[i]) * k) for i in range(3))
        d.line([(0, y), (w, y)], fill=c + (255,))

    rng = random.Random(11)
    for _ in range(500):
        x, y = rng.randrange(w), rng.randrange(int(h * 0.55))
        d.point((x, y), fill=(210, 224, 255, 255) if rng.random() < 0.6 else WINDOW_CYAN)

    # moon
    d.ellipse([2380, 30, 2700, 350], fill=MOON)
    d.ellipse([2440, 80, 2480, 120], fill=(204, 212, 240, 255))
    d.ellipse([2580, 230, 2620, 270], fill=(204, 212, 240, 255))

    # far towers
    x = 0
    while x < w:
        bw = rng.randrange(60, 150)
        bh = rng.randrange(140, 320)
        d.rectangle([x, h - bh, x + bw, h], fill=TOWER_HI)
        for wy in range(h - bh + 12, h - 10, 16):
            for wx in range(x + 8, x + bw - 8, 14):
                if rng.random() < 0.3:
                    d.rectangle([wx, wy, wx + 5, wy + 7],
                                fill=WINDOW_CYAN if rng.random() < 0.6 else WINDOW_AMBER)
        x += bw + rng.randrange(8, 30)

    # near towers with neon signs
    x = 0
    while x < w:
        bw = rng.randrange(90, 190)
        bh = rng.randrange(220, 410)
        d.rectangle([x, h - bh, x + bw, h], fill=TOWER)
        d.rectangle([x, h - bh, x + bw, h - bh + 4], fill=TOWER_HI)
        for wy in range(h - bh + 20, h - 14, 20):
            for wx in range(x + 10, x + bw - 10, 18):
                if rng.random() < 0.22:
                    d.rectangle([wx, wy, wx + 6, wy + 9], fill=WINDOW_AMBER)
        if rng.random() < 0.5:                       # vertical neon sign
            sx = x + rng.randrange(8, bw - 14)
            col = NEON_PINK if rng.random() < 0.5 else NEON_CYAN
            d.rectangle([sx, h - bh + 10, sx + 4, h - bh + 90], fill=col)
            for i in range(5):
                d.rectangle([sx - 3, h - bh + 16 + i * 16, sx + 7, h - bh + 24 + i * 16],
                            fill=col)
        x += bw + rng.randrange(4, 20)

    # rain
    for _ in range(700):
        x, y = rng.randrange(w), rng.randrange(h)
        d.line([(x, y), (x - 3, y + 12)], fill=(150, 190, 235, 110), width=1)

    # street fog
    for y in range(h - 70, h):
        a = int(130 * (y - (h - 70)) / 70)
        d.line([(0, y), (w, y)], fill=(NIGHT_MID[0], NIGHT_MID[1], NIGHT_MID[2], a))

    stamp_version(img)
    return img


def make_all():
    sheet([matoko("idle", 0.0), matoko("idle", 0.5)], OUT / "T_Eyesore_Idle.png")
    sheet([matoko("run", i / 6) for i in range(6)], OUT / "T_Eyesore_Run.png")
    sheet([matoko("jump")], OUT / "T_Eyesore_Jump.png")
    sheet([matoko("fall")], OUT / "T_Eyesore_Fall.png")
    sheet([matoko("slash", i / 3) for i in range(3)], OUT / "T_Eyesore_Slash.png")
    sheet([matoko("death")], OUT / "T_Eyesore_Death.png")
    sheet([hunter(i) for i in range(4)], OUT / "T_Phantom_Walk.png")
    sheet([shard()], OUT / "T_Shard.png", w=32, h=32)
    sheet([tile()], OUT / "T_Tile.png", w=64, h=64)
    bg = backdrop()
    stamp_version(bg)
    bg.save(OUT / "T_Backdrop.png")
    print(f"wrote {OUT / 'T_Backdrop.png'} ({bg.width}x{bg.height})")


if __name__ == "__main__":
    make_all()
