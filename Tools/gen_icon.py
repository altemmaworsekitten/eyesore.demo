#!/usr/bin/env python3
"""Draw the EYESORE project icon: Blade Runner neon over a wet city.

Outputs Content/Branding/Eyesore_icon_256.png, _128.png and Eyesore.ico.

Run:  python3 Tools/gen_icon.py
"""

from pathlib import Path
import random

from PIL import Image, ImageDraw, ImageFont, ImageFilter

OUT = Path(__file__).resolve().parent.parent / "Content" / "Branding"
OUT.mkdir(parents=True, exist_ok=True)

SIZE = 256
FONT = "/usr/share/fonts/noto/NotoSans-Black.ttf"

BG_TOP = (6, 8, 22)
BG_LO = (30, 22, 48)
CYAN = (63, 224, 232)
PINK = (255, 95, 168)
AMBER = (255, 176, 96)
MOON = (232, 238, 255)
INK = (8, 10, 20)


def sky(w, h):
    img = Image.new("RGBA", (w, h), BG_TOP)
    d = ImageDraw.Draw(img)
    for y in range(h):
        t = y / (h - 1)
        c = tuple(int(BG_TOP[i] + (BG_LO[i] - BG_TOP[i]) * t) for i in range(3))
        d.line([(0, y), (w, y)], fill=c + (255,))
    return img


def draw_towers(d, rng, w, h):
    x = 0
    while x < w:
        bw = rng.randrange(20, 44)
        bh = rng.randrange(60, 150)
        d.rectangle([x, h - bh, x + bw, h], fill=(14, 16, 34))
        d.rectangle([x, h - bh, x + bw, h - bh + 2], fill=(26, 32, 60))
        for wy in range(h - bh + 6, h - 8, 9):
            for wx in range(x + 3, x + bw - 4, 7):
                if rng.random() < 0.3:
                    d.rectangle([wx, wy, wx + 2, wy + 3],
                                fill=AMBER if rng.random() < 0.5 else CYAN)
        if rng.random() < 0.45:
            sx = x + rng.randrange(2, max(3, bw - 6))
            col = PINK if rng.random() < 0.5 else CYAN
            d.rectangle([sx, h - bh + 6, sx + 2, h - bh + 40], fill=col)
        x += bw + rng.randrange(2, 8)


def make(size):
    w = h = size
    img = sky(w, h)
    d = ImageDraw.Draw(img)
    rng = random.Random(7)

    # moon
    d.ellipse([w * 0.58, h * 0.10, w * 0.92, h * 0.44], fill=MOON)
    d.ellipse([w * 0.64, h * 0.16, w * 0.69, h * 0.21], fill=(200, 210, 238))
    d.ellipse([w * 0.78, h * 0.30, w * 0.83, h * 0.35], fill=(200, 210, 238))

    draw_towers(d, rng, w, h)

    # rain
    for _ in range(int(size * 2.2)):
        x, y = rng.randrange(w), rng.randrange(h)
        d.line([(x, y), (x - 1, y + size // 14)], fill=(150, 190, 235, 90))

    # wordmark
    font = ImageFont.truetype(FONT, size // 5)
    text = "EYESORE"
    box = d.textbbox((0, 0), text, font=font)
    tw, th = box[2] - box[0], box[3] - box[1]
    x = (w - tw) // 2
    y = int(h * 0.47)
    # neon glow
    glow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.text((x, y), text, font=font, fill=PINK + (255,))
    glow = glow.filter(ImageFilter.GaussianBlur(size // 22))
    img.alpha_composite(glow)
    d = ImageDraw.Draw(img)
    d.text((x + 2, y + 2), text, font=font, fill=(20, 10, 24))
    d.text((x, y), text, font=font, fill=CYAN)

    # scanline
    d.rectangle([0, int(h * 0.68), w, int(h * 0.69)], fill=PINK)
    d.rectangle([0, int(h * 0.69), w, int(h * 0.70)], fill=CYAN)

    # frame
    d.rectangle([0, 0, w - 1, h - 1], outline=(40, 50, 90))
    return img


def main():
    big = make(SIZE)
    big.save(OUT / "Eyesore_icon_256.png")
    big.resize((128, 128), Image.LANCZOS).save(OUT / "Eyesore_icon_128.png")
    big.save(OUT / "Eyesore.ico", sizes=[(16, 16), (32, 32), (48, 48), (64, 64),
                                        (128, 128), (256, 256)])
    print(f"wrote icon to {OUT}")


if __name__ == "__main__":
    main()
