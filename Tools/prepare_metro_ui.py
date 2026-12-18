"""Generate the HUD glyph atlas using the CraftPix font supplied with the project."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[1]
folder = root / "Content/Art/ui/Font"
font = ImageFont.truetype(str(folder / "CyberpunkCraftpixPixel.otf"), 24)
atlas = Image.new("RGBA", (16 * 32, 6 * 32))
draw = ImageDraw.Draw(atlas)
for i in range(96):
    glyph = chr(i + 32)
    draw.text(((i % 16) * 32 + 3, (i // 16) * 32), glyph, font=font, fill=(255, 255, 255, 255))
atlas.save(folder / "MetroGlyphAtlas.png")
