#!/usr/bin/env python3
"""Generate placeholder pixel-art sheets for the matoko dream proto.

Palette is ENA-ish: teal hero, magenta phantasm, cold navy city.
Sheets land in Content/Sprites/Source and are imported by
Content/Python/gen_assets.py inside the editor.

Run:  python3 Tools/gen_sprites.py
"""

from pathlib import Path

from PIL import Image

OUT = Path(__file__).resolve().parent.parent / "Content" / "Sprites" / "Source"
OUT.mkdir(parents=True, exist_ok=True)

# palette
TEAL = (42, 165, 160, 255)
TEAL_DARK = (26, 110, 108, 255)
NAVY = (27, 42, 74, 255)
NAVY_DEEP = (14, 21, 38, 255)
PALE = (240, 230, 210, 255)
MAGENTA = (184, 58, 160, 255)
MAGENTA_DARK = (120, 30, 105, 255)
CYAN = (88, 176, 200, 255)
GHOST = (191, 232, 255, 255)
GHOST_CORE = (255, 255, 255, 255)
HOLLOW = (10, 14, 26, 255)
BONE = (210, 205, 200, 255)

W, H = 32, 48

# Bump on every art revision: this value is stamped as an invisible
# corner pixel on every sheet, busting the engine's content-hash DDC
# cache so derived texture data is rebuilt with current settings.
ART_VERSION = 3


def stamp_version(img):
    img.putpixel((img.width - 1, 0), (0, 0, 0, ART_VERSION % 255 or 1))


def sheet(frames, path):
    img = Image.new("RGBA", (W * len(frames), H), (0, 0, 0, 0))
    for i, frame in enumerate(frames):
        img.paste(frame, (i * W, 0))
    stamp_version(img)
    img.save(path)
    print(f"wrote {path} ({len(frames)} frames)")


def blank():
    return Image.new("RGBA", (W, H), (0, 0, 0, 0))


def px(img, x, y, c, w=1, h=1):
    ImageDraw_rect(img, x, y, w, h, c)


def ImageDraw_rect(img, x, y, w, h, c):
    for row in range(y, y + h):
        for col in range(x, x + w):
            if 0 <= col < W and 0 <= row < H:
                img.putpixel((col, row), c)


def hero_frame(leg_phase=0, bob=0, arms="down", eyes="normal", legs="stand"):
    """Assemble one Matoko frame. leg_phase -1..1 for run cycle."""
    img = blank()
    body_y = 22 + bob

    # hair + head
    ImageDraw_rect(img, 8, 4, 16, 7, NAVY)
    ImageDraw_rect(img, 10, 9, 12, 9, PALE)
    # ENA asymmetry: one big eye, one small eye
    if eyes == "x":
        ImageDraw_rect(img, 12, 13, 3, 3, HOLLOW)
        ImageDraw_rect(img, 19, 13, 4, 3, HOLLOW)
        ImageDraw_rect(img, 13, 14, 1, 1, PALE)
        ImageDraw_rect(img, 20, 14, 2, 1, PALE)
    else:
        ImageDraw_rect(img, 12, 13, 3, 4, NAVY_DEEP)
        ImageDraw_rect(img, 19, 13, 4, 3, NAVY_DEEP)
        ImageDraw_rect(img, 13, 13, 1, 1, (255, 255, 255, 255))
        ImageDraw_rect(img, 20, 13, 1, 1, (255, 255, 255, 255))
    # mouth: a too-happy little step-smile
    ImageDraw_rect(img, 16, 20, 2, 1, NAVY_DEEP)
    ImageDraw_rect(img, 18, 19, 1, 1, NAVY_DEEP)

    # torso: teal shell with a magenta seam
    ImageDraw_rect(img, 10, body_y, 12, 12, TEAL)
    ImageDraw_rect(img, 10, body_y, 12, 3, MAGENTA)
    ImageDraw_rect(img, 10, body_y + 11, 12, 1, TEAL_DARK)

    # arms
    if arms == "up":
        ImageDraw_rect(img, 7, body_y - 2, 3, 8, TEAL_DARK)
        ImageDraw_rect(img, 22, body_y - 2, 3, 8, TEAL_DARK)
    else:
        ImageDraw_rect(img, 7, body_y + 1, 3, 9, TEAL_DARK)
        ImageDraw_rect(img, 22, body_y + 1, 3, 9, TEAL_DARK)

    # legs
    leg_top = body_y + 12
    if legs == "tuck":
        ImageDraw_rect(img, 11, leg_top, 4, 6, NAVY)
        ImageDraw_rect(img, 17, leg_top, 4, 6, NAVY)
    elif legs == "split":
        ImageDraw_rect(img, 9, leg_top, 4, 9, NAVY)
        ImageDraw_rect(img, 19, leg_top, 4, 9, NAVY)
    elif legs == "gone":
        pass  # death frame: nothing below the seam
    elif leg_phase == 0:
        ImageDraw_rect(img, 11, leg_top, 4, 10, NAVY)
        ImageDraw_rect(img, 17, leg_top, 4, 10, NAVY)
    elif leg_phase > 0:
        ImageDraw_rect(img, 13, leg_top, 4, 10, NAVY)
        ImageDraw_rect(img, 17, leg_top, 4, 7, NAVY)
    else:
        ImageDraw_rect(img, 11, leg_top, 4, 7, NAVY)
        ImageDraw_rect(img, 15, leg_top, 4, 10, NAVY)

    return img


def make_hero_sheets():
    # idle: two frames of breathing
    idle = [hero_frame(bob=0), hero_frame(bob=1)]
    sheet(idle, OUT / "T_Matoko_Idle.png")

    # run: six frames, legs alternating, slight bob
    run = [
        hero_frame(leg_phase=0, bob=0),
        hero_frame(leg_phase=1, bob=0),
        hero_frame(leg_phase=0, bob=1),
        hero_frame(leg_phase=-1, bob=0),
        hero_frame(leg_phase=0, bob=1),
        hero_frame(leg_phase=1, bob=0),
    ]
    sheet(run, OUT / "T_Matoko_Run.png")

    sheet([hero_frame(legs="tuck", arms="up")], OUT / "T_Matoko_Jump.png")
    sheet([hero_frame(legs="split", arms="up")], OUT / "T_Matoko_Fall.png")

    # death: the shell stops, eyes go hollow, legs dissolve
    sheet([hero_frame(eyes="x", legs="gone", bob=2)], OUT / "T_Matoko_Death.png")


def guard_frame(phase):
    """City phantasm: magenta, one hollow eye, a wavy ghost tail."""
    img = blank()
    body_y = 20

    ImageDraw_rect(img, 10, 4, 12, 7, MAGENTA_DARK)
    ImageDraw_rect(img, 11, 9, 10, 9, PALE)
    # one big hollow eye
    ImageDraw_rect(img, 14, 12, 5, 4, HOLLOW)
    # no mouth. it does not need one.

    ImageDraw_rect(img, 10, body_y, 12, 14, MAGENTA)
    ImageDraw_rect(img, 10, body_y, 12, 2, MAGENTA_DARK)

    # ghost tail: 3 teeth offset by phase
    tail_y = body_y + 14
    for i in range(4):
        off = ((phase + i) % 4) - 1
        drop = 1 if off else 0
        ImageDraw_rect(img, 11 + i * 3, tail_y + drop, 3, 5 - 2 * drop, MAGENTA)

    return img


def make_guard_sheet():
    sheet([guard_frame(p) for p in range(4)], OUT / "T_Guard_Walk.png")


def make_ghost():
    img = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
    # a humming shard: blob + core + two dot eyes
    ImageDraw_rect(img, 3, 3, 10, 9, GHOST)
    ImageDraw_rect(img, 5, 2, 6, 1, GHOST)
    ImageDraw_rect(img, 2, 5, 1, 5, GHOST)
    ImageDraw_rect(img, 13, 5, 1, 5, GHOST)
    ImageDraw_rect(img, 6, 5, 4, 4, GHOST_CORE)
    ImageDraw_rect(img, 6, 5, 1, 1, HOLLOW)
    ImageDraw_rect(img, 9, 5, 1, 1, HOLLOW)
    # little tail flicker
    ImageDraw_rect(img, 5, 12, 2, 2, GHOST)
    ImageDraw_rect(img, 9, 13, 2, 1, GHOST)
    stamp_version(img)
    img.save(OUT / "T_Ghost.png")
    print(f"wrote {OUT / 'T_Ghost.png'} (1 frame)")


def make_tile():
    img = Image.new("RGBA", (64, 64))
    ImageDraw_rect(img, 0, 0, 64, 64, NAVY_DEEP)
    ImageDraw_rect(img, 0, 0, 64, 6, (43, 74, 107, 255))
    ImageDraw_rect(img, 0, 0, 64, 2, CYAN)      # cold top light
    ImageDraw_rect(img, 31, 2, 1, 62, (10, 15, 26, 255))  # seam between slabs
    # the floor watches back
    ImageDraw_rect(img, 46, 30, 6, 4, HOLLOW)
    ImageDraw_rect(img, 47, 31, 1, 1, CYAN)
    ImageDraw_rect(img, 50, 31, 1, 1, CYAN)
    stamp_version(img)
    img.save(OUT / "T_Tile.png")
    print(f"wrote {OUT / 'T_Tile.png'} (1 frame)")


def make_background():
    """Night city panorama: gradient sky, lit skyscrapers, a huge moon,
    and a couple of things that should not be floating there."""
    BW, BH = 3200, 432
    img = Image.new("RGBA", (BW, BH))

    # sky gradient: near-black zenith to violet horizon
    for y in range(BH):
        t = y / BH
        c = (
            int(8 + 32 * t),
            int(5 + 15 * t),
            int(18 + 42 * t),
            255,
        )
        for x in range(0, BW):
            img.putpixel((x, y), c)

    # the moon, too big, watching
    mx, my, r = 1800, 120, 58
    for y in range(my - r, my + r):
        for x in range(mx - r, mx + r):
            if (x - mx) ** 2 + (y - my) ** 2 <= r * r:
                img.putpixel((x, y), (232, 226, 214, 255))
    for cx, cy, cr in ((1782, 98, 7), (1822, 138, 5), (1770, 152, 4)):
        for y in range(cy - cr, cy + cr):
            for x in range(cx - cr, cx + cr):
                if (x - cx) ** 2 + (y - cy) ** 2 <= cr * cr:
                    img.putpixel((x, y), (206, 198, 186, 255))

    # skyscrapers: silhouettes with sparse teal windows
    import random
    rng = random.Random(1337)
    x = 0
    while x < BW:
        w = min(rng.randint(40, 130), BW - x - 2)
        h = rng.randint(120, 320)
        top = BH - h
        for y in range(top, BH):
            for xx in range(x, x + w):
                img.putpixel((xx, y), (12, 10, 26, 255))
        # windows
        for wy in range(top + 8, BH - 6, 14):
            for wx in range(x + 6, x + w - 6, 10):
                if rng.random() < 0.3:
                    img.putpixel((wx, wy), (42, 165, 160, 255))
                    if rng.random() < 0.5:
                        img.putpixel((wx + 1, wy), (42, 165, 160, 255))
        x += w + rng.randint(4, 18)

    # surreal floaters: a hollow ring and a lone eye
    ex, ey, er = 560, 150, 26
    for y in range(ey - er, ey + er):
        for x in range(ex - er, ex + er):
            d2 = (x - ex) ** 2 + (y - ey) ** 2
            if er * er * 0.55 <= d2 <= er * er:
                img.putpixel((x, y), (184, 58, 160, 255))
    for y in range(ey - 8, ey + 8):
        for x in range(ex - 8, ex + 8):
            if (x - ex) ** 2 + (y - ey) ** 2 <= 64:
                img.putpixel((x, y), (10, 14, 26, 255))
    img.putpixel((ex, ey), (191, 232, 255, 255))

    # floating shards high up
    for sx, sy in ((300, 90), (340, 70), (1180, 60), (2050, 250), (620, 300)):
        for y in range(sy, sy + 5):
            for x in range(sx, sx + 5):
                img.putpixel((x, y), (191, 232, 255, 160))

    stamp_version(img)
    img.save(OUT / "T_Background.png")
    print(f"wrote {OUT / 'T_Background.png'} (1 frame)")


if __name__ == "__main__":
    make_hero_sheets()
    make_guard_sheet()
    make_ghost()
    make_tile()
    make_background()
    print("done ->", OUT)
