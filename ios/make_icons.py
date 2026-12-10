"""OpenBF2's app icon: an original drawing, no EA artwork.

"BF2" in sand over a hazy desert dusk, with a low sun, the outline of a far
city skyline and a dark dune in front. Writes the iPhone/iPad icon PNGs into
ios/icons. [CHOSEN, not recovered] iOS port asset.
Usage: python ios/make_icons.py <font.ttf> [<icons folder>]   (needs Pillow)
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

S = 4  # drawn at 4x and reduced, for smooth edges
N = 1024 * S


def p(x, y):
    return (x * S, y * S)


def icon(font_path):
    image = Image.new('RGB', (N, N))
    draw = ImageDraw.Draw(image)
    top, low = (40, 34, 38), (168, 112, 62)
    for y in range(N):
        t = min(1, y / (720 * S)) ** 1.6
        draw.line([(0, y), (N, y)], fill=tuple(round(a + (b - a) * t) for a, b in zip(top, low)))
    # A low sun in the haze.
    glow = Image.new('L', (N, N), 0)
    ImageDraw.Draw(glow).ellipse([p(560, 520), p(860, 820)], fill=200)
    image.paste((246, 186, 104), (0, 0), glow.filter(ImageFilter.GaussianBlur(70 * S)))
    draw.ellipse([p(650, 610), p(770, 730)], fill=(252, 214, 150))
    # A far skyline: blocks, a dome and a minaret.
    city = (88, 60, 44)
    for x0, x1, h in [(60, 130, 690), (130, 190, 650), (190, 260, 700), (300, 360, 640), (360, 420, 680),
                      (470, 540, 660), (820, 880, 670), (880, 960, 700)]:
        draw.rectangle([p(x0, h), p(x1, 760)], fill=city)
    draw.ellipse([p(560, 640), p(660, 740)], fill=city)
    draw.rectangle([p(560, 690), p(660, 760)], fill=city)
    draw.rectangle([p(436, 560), p(452, 760)], fill=city)
    draw.polygon([p(430, 565), p(444, 530), p(458, 565)], fill=city)
    # The dune in front.
    dune = [p(0, 780), p(180, 745), p(380, 770), p(600, 735), p(800, 760), p(1024, 730), p(1024, 1024), p(0, 1024)]
    draw.polygon(dune, fill=(30, 22, 18))
    font = ImageFont.truetype(font_path, 330 * S)
    text = 'BF2'
    box = draw.textbbox((0, 0), text, font=font)
    x = (N - (box[2] - box[0])) / 2 - box[0]
    y = 300 * S - (box[3] - box[1]) / 2 - box[1]
    draw.text((x, y + 10 * S), text, font=font, fill=(14, 10, 8))
    draw.text((x, y), text, font=font, fill=(240, 226, 196))
    return image.resize((1024, 1024), Image.LANCZOS)


def main():
    font = sys.argv[1]
    out = Path(sys.argv[2] if len(sys.argv) > 2 else Path(__file__).parent / 'icons')
    out.mkdir(parents=True, exist_ok=True)
    big = icon(font)
    for name, size in [('AppIcon60x60@2x.png', 120), ('AppIcon60x60@3x.png', 180), ('AppIcon76x76@2x~ipad.png', 152),
                       ('AppIcon83.5x83.5@2x~ipad.png', 167), ('AppIcon1024.png', 1024)]:
        big.resize((size, size), Image.LANCZOS).save(out / name)


if __name__ == '__main__':
    main()
