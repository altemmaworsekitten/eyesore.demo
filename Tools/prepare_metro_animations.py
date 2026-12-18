from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1]
folder = root / "Content/Art/Matoko"
reference = Image.open(folder / "Idle2.png").convert("RGBA")
palette = sorted({px[:3] for px in reference.getdata() if px[3] > 128})
cyan_palette = [(0, 27, 38), (0, 95, 106), (0, 152, 165), (0, 220, 232), (87, 255, 255), (216, 255, 255)]

def prepare(source, target, attack):
    source = Image.open(folder / source).convert("RGBA")
    frames = []
    for i in range(6):
        x0 = round(i * source.width / 6)
        x1 = round((i + 1) * source.width / 6)
        cell = source.crop((x0, 0, x1, source.height))
        box = cell.getchannel("A").point(lambda a: 255 if a > 100 else 0).getbbox()
        if box is None:
            raise RuntimeError(f"Empty frame {i}")
        frames.append((cell.crop(box), box))

    # The first upright pose determines a common scale for all frames.
    scale = 34 / frames[0][0].height
    baseline = max(box[3] for _, box in frames)
    out = Image.new("RGBA", (6 * 48, 48))
    for i, (frame, box) in enumerate(frames):
        frame = frame.resize((round(frame.width * scale), round(frame.height * scale)), Image.Resampling.NEAREST)
        colors = palette + (cyan_palette if attack else [])
        for y in range(frame.height):
            for x in range(frame.width):
                r, g, b, a = frame.getpixel((x, y))
                if a < 100:
                    frame.putpixel((x, y), (0, 0, 0, 0))
                else:
                    rgb = min(colors, key=lambda c: (c[0] - r)**2 + (c[1] - g)**2 + (c[2] - b)**2)
                    frame.putpixel((x, y), rgb + (255,))
        if attack:
            foot_pixels = [x for x in range(frame.width) for y in range(max(0, frame.height - 7), frame.height)
                           if frame.getpixel((x, y))[3] > 0]
            pivot = (min(foot_pixels) + max(foot_pixels)) / 2 if foot_pixels else frame.width / 2
            x = max(0, min(48 - frame.width, round(15 - pivot)))
        else:
            x = max(0, 15 - frame.width // 2)
        y = 48 - frame.height - round((baseline - box[3]) * scale)
        out.paste(frame, (i * 48 + x, y))
    out.save(folder / target)

prepare("MetroDeathSource.png", "MetroDeath.png", False)
prepare("MetroStrikeSource.png", "MetroStrike.png", True)
