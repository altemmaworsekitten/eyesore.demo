#!/usr/bin/env python3
"""Draw the pixel-art sheets for the eyesore dream.

Style: thermoptic-suit hero (pale shell, cyan visor), magenta phantasm,
cold indigo city. Frames are 64x96 at PPU 1, so the hero reads at 96 cm
tall in a 432 cm view.

Sheets land in Content/Art/Textures and are imported by Tools/gen_assets.py
inside the editor.

Run:  python3 Tools/gen_sprites.py
"""

from pathlib import Path
import random

from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent.parent / "Content" / "Art" / "Textures"
OUT.mkdir(parents=True, exist_ok=True)

# Bump on every art revision: stamped as an invisible corner pixel on every
# sheet so the engine's content-hash DDC cache rebuilds the derived data.
ART_VERSION = 4

# ---- palette -------------------------------------------------------------
SHELL = (226, 236, 248, 255)      # hero suit, pale thermoptic white
SHELL_SHADE = (148, 168, 198, 255)
VISOR = (96, 214, 228, 255)       # cyan glow
VISOR_HI = (190, 246, 255, 255)
INK = (16, 20, 38, 255)           # outline / near-black navy
SUIT_DARK = (38, 46, 74, 255)
ACCENT = (255, 110, 188, 255)     # ENA magenta accent

PHANTOM = (196, 74, 178, 255)     # guard body
PHANTOM_DARK = (110, 32, 96, 255)
PHANTOM_EYE = (255, 226, 120, 255)

GHOST = (168, 232, 255, 255)
GHOST_CORE = (255, 255, 255, 255)

STONE = (26, 32, 58, 255)
STONE_HI = (48, 58, 96, 255)
STONE_LO = (12, 16, 32, 255)
MOSS = (72, 190, 178, 255)

NIGHT_TOP = (10, 12, 30, 255)
NIGHT_MID = (24, 28, 58, 255)
NIGHT_LO = (44, 40, 84, 255)
WINDOW = (126, 224, 232, 255)
WINDOW_WARM = (255, 196, 120, 255)
MOON = (238, 240, 255, 255)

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


def limb(d, p0, p1, width, color):
    d.line([p0, p1], fill=INK, width=width + 3)
    d.line([p0, p1], fill=color, width=width)


def block(d, box, fill, outline=INK, width=2):
    d.rectangle(box, fill=fill, outline=outline, width=width)


# ---- hero ----------------------------------------------------------------
def hero(pose, phase=0.0):
    """pose: idle | run | jump | fall | death. phase drives the gait."""
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    if pose == "death":
        # the shell stops: folded forward, visor dark
        block(d, (16, 66, 52, 84), SUIT_DARK)
        block(d, (20, 58, 44, 70), SHELL)
        d.ellipse([24, 44, 44, 62], fill=SHELL, outline=INK, width=2)
        d.rectangle([34, 50, 42, 56], fill=INK)
        d.line([(28, 48), (32, 52), (28, 56)], fill=INK, width=2)
        limb(d, (20, 84), (8, 92), 6, SHELL_SHADE)
        limb(d, (46, 84), (58, 92), 6, SHELL_SHADE)
        stamp_version(img)
        return img

    bob = 0
    hip = (32, 54)
    shoulder = (32, 28)

    if pose == "run":
        swing = int(10 * (1 if phase >= 0.5 else -1))
        leg_a = [(hip[0] - 2, hip[1]), (hip[0] - 2 - swing, 92)]
        leg_b = [(hip[0] + 2, hip[1]), (hip[0] + 2 + swing, 92)]
        arm_a = [(shoulder[0] - 2, shoulder[1] + 2), (shoulder[0] - 2 + swing, 48)]
        arm_b = [(shoulder[0] + 2, shoulder[1] + 2), (shoulder[0] + 2 - swing, 48)]
        bob = 2 if phase >= 0.5 else 0
    elif pose == "jump":
        leg_a = [(hip[0] - 2, hip[1]), (hip[0] - 8, 74)]
        leg_b = [(hip[0] + 2, hip[1]), (hip[0] + 10, 70)]
        arm_a = [(shoulder[0] - 2, shoulder[1] + 2), (shoulder[0] - 12, 16)]
        arm_b = [(shoulder[0] + 2, shoulder[1] + 2), (shoulder[0] + 12, 14)]
    elif pose == "fall":
        leg_a = [(hip[0] - 2, hip[1]), (hip[0] - 10, 88)]
        leg_b = [(hip[0] + 2, hip[1]), (hip[0] + 8, 90)]
        arm_a = [(shoulder[0] - 2, shoulder[1] + 2), (shoulder[0] - 14, 12)]
        arm_b = [(shoulder[0] + 2, shoulder[1] + 2), (shoulder[0] + 14, 12)]
    else:  # idle
        leg_a = [(hip[0] - 2, hip[1]), (hip[0] - 4, 92)]
        leg_b = [(hip[0] + 2, hip[1]), (hip[0] + 6, 92)]
        arm_a = [(shoulder[0] - 2, shoulder[1] + 2), (shoulder[0] - 8, 50)]
        arm_b = [(shoulder[0] + 2, shoulder[1] + 2), (shoulder[0] + 10, 50)]
        bob = 1 if phase >= 0.5 else 0

    hip = (hip[0], hip[1] - bob)
    shoulder = (shoulder[0], shoulder[1] - bob)

    # far limbs first so the near ones overlap
    limb(d, (hip[0] - 2, hip[1]), (leg_a[1][0], leg_a[1][1] - bob), 6, SHELL_SHADE)
    limb(d, (shoulder[0] - 2, shoulder[1] + 2), (arm_a[1][0], arm_a[1][1] - bob), 5, SHELL_SHADE)

    # torso
    block(d, (22, shoulder[1] - 2, 42, hip[1] + 4), SHELL)
    d.rectangle((22, shoulder[1] - 2, 42, shoulder[1] + 6), fill=SHELL_SHADE)
    d.rectangle((30, hip[1] - 4, 36, hip[1] + 2), fill=ACCENT)   # belt light

    # head + visor
    d.ellipse([22, shoulder[1] - 24, 44, shoulder[1] - 2], fill=SHELL, outline=INK, width=2)
    visor_box = (30, shoulder[1] - 19, 44, shoulder[1] - 12)
    d.rectangle(visor_box, fill=VISOR)
    d.rectangle((32, shoulder[1] - 18, 36, shoulder[1] - 14), fill=VISOR_HI)

    # near limbs
    limb(d, (hip[0] + 2, hip[1]), (leg_b[1][0], leg_b[1][1] - bob), 6, SHELL)
    limb(d, (shoulder[0] + 2, shoulder[1] + 2), (arm_b[1][0], arm_b[1][1] - bob), 5, SHELL)

    stamp_version(img)
    return img


# ---- guard ---------------------------------------------------------------
def guard(phase=0):
    """A phantasm on patrol: no legs, a torn cloak, one eye."""
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    bob = 2 if phase % 2 else 0
    top = 10 + bob

    # cloak: wide shoulders tapering into tatters
    d.polygon([(14, top + 18), (50, top + 18), (54, top + 62),
               (44, top + 58), (38, top + 66), (30, top + 60), (22, top + 68), (12, top + 60)],
              fill=PHANTOM, outline=INK)
    d.polygon([(20, top + 24), (44, top + 24), (46, top + 52), (32, top + 46), (18, top + 54)],
              fill=PHANTOM_DARK)

    # head
    d.ellipse([22, top, 44, top + 20], fill=PHANTOM, outline=INK, width=2)
    d.ellipse([28, top + 6, 38, top + 14], fill=PHANTOM_EYE)
    d.ellipse([31, top + 8, 34, top + 11], fill=INK)

    # arms: thin, too long
    limb(d, (16, top + 24), (8, top + 44 + bob), 4, PHANTOM_DARK)
    limb(d, (48, top + 24), (58, top + 42 - bob), 4, PHANTOM_DARK)

    stamp_version(img)
    return img


# ---- ghost fragment ------------------------------------------------------
def ghost():
    img = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.polygon([(16, 3), (26, 16), (16, 29), (6, 16)], fill=GHOST, outline=INK)
    d.polygon([(16, 9), (22, 16), (16, 23), (10, 16)], fill=GHOST_CORE)
    stamp_version(img)
    return img


# ---- tile ----------------------------------------------------------------
def tile():
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    block(d, (0, 0, 63, 63), STONE)
    d.rectangle((0, 0, 63, 6), fill=STONE_HI)
    d.rectangle((0, 58, 63, 63), fill=STONE_LO)
    d.rectangle((0, 0, 6, 63), fill=STONE_HI)
    d.rectangle((58, 0, 63, 63), fill=STONE_LO)
    rng = random.Random(7)
    for _ in range(26):
        x, y = rng.randrange(8, 56), rng.randrange(10, 54)
        d.point((x, y), fill=STONE_HI if rng.random() < 0.5 else STONE_LO)
    for x in range(8, 56, 8):        # moss creeping along the top edge
        d.point((x, 6), fill=MOSS)
        d.point((x + 3, 7), fill=MOSS)
    stamp_version(img)
    return img


# ---- background ----------------------------------------------------------
def background():
    w, h = 3200, 432
    img = Image.new("RGBA", (w, h), NIGHT_TOP)
    d = ImageDraw.Draw(img)

    # vertical gradient
    for y in range(h):
        t = y / (h - 1)
        if t < 0.55:
            k = t / 0.55
            c = tuple(int(NIGHT_TOP[i] + (NIGHT_MID[i] - NIGHT_TOP[i]) * k) for i in range(3))
        else:
            k = (t - 0.55) / 0.45
            c = tuple(int(NIGHT_MID[i] + (NIGHT_LO[i] - NIGHT_MID[i]) * k) for i in range(3))
        d.line([(0, y), (w, y)], fill=c + (255,))

    rng = random.Random(11)
    for _ in range(420):             # stars
        x, y = rng.randrange(w), rng.randrange(int(h * 0.6))
        d.point((x, y), fill=(220, 230, 255, 255) if rng.random() < 0.6 else WINDOW)

    # too-big moon
    d.ellipse([2380, 40, 2680, 340], fill=MOON)
    d.ellipse([2430, 80, 2470, 120], fill=(208, 214, 240, 255))
    d.ellipse([2560, 220, 2600, 260], fill=(208, 214, 240, 255))

    # skyline: two depth layers
    x = 0
    while x < w:
        bw = rng.randrange(60, 150)
        bh = rng.randrange(120, 300)
        d.rectangle([x, h - bh, x + bw, h], fill=(14, 18, 38, 255))
        for wy in range(h - bh + 12, h - 10, 16):
            for wx in range(x + 8, x + bw - 8, 14):
                if rng.random() < 0.28:
                    d.rectangle([wx, wy, wx + 5, wy + 7],
                                fill=(WINDOW if rng.random() < 0.7 else WINDOW_WARM))
        x += bw + rng.randrange(8, 30)

    x = 0
    while x < w:                     # near layer, taller and darker
        bw = rng.randrange(90, 190)
        bh = rng.randrange(200, 400)
        d.rectangle([x, h - bh, x + bw, h], fill=(8, 10, 24, 255))
        d.rectangle([x, h - bh, x + bw, h - bh + 4], fill=(20, 26, 52, 255))
        for wy in range(h - bh + 18, h - 12, 20):
            for wx in range(x + 10, x + bw - 10, 18):
                if rng.random() < 0.2:
                    d.rectangle([wx, wy, wx + 6, wy + 9], fill=WINDOW)
        x += bw + rng.randrange(4, 20)

    # fog band so the towers do not end abruptly
    for y in range(h - 90, h):
        a = int(120 * (y - (h - 90)) / 90)
        d.line([(0, y), (w, y)], fill=(NIGHT_MID[0], NIGHT_MID[1], NIGHT_MID[2], a))

    stamp_version(img)
    return img


def make_all():
    sheet([hero("idle", 0.0), hero("idle", 0.5)], OUT / "T_Eyesore_Idle.png")
    sheet([hero("run", i / 6) for i in range(6)], OUT / "T_Eyesore_Run.png")
    sheet([hero("jump")], OUT / "T_Eyesore_Jump.png")
    sheet([hero("fall")], OUT / "T_Eyesore_Fall.png")
    sheet([hero("death")], OUT / "T_Eyesore_Death.png")
    sheet([guard(i) for i in range(4)], OUT / "T_Guard_Walk.png")
    sheet([ghost()], OUT / "T_Ghost.png", w=32, h=32)
    sheet([tile()], OUT / "T_Tile.png", w=64, h=64)
    bg = background()
    stamp_version(bg)
    bg.save(OUT / "T_Background.png")
    print(f"wrote {OUT / 'T_Background.png'} ({bg.width}x{bg.height})")


if __name__ == "__main__":
    make_all()
