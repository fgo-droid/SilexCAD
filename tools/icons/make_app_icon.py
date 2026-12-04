#!/usr/bin/env python3
"""Draws the Silex application icon: a knapped flint flake (silex = flint) with flat facets, in the
blue accent of the interface. Writes resources/icons/silex.ico (16-256 px) and silex.png (512 px).

    python tools/icons/make_app_icon.py
"""
import os
from PIL import Image, ImageDraw

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "resources", "icons")
S = 2048  # supersampled canvas


def P(x, y):
    return (x * S, y * S)


# biface (hand axe) seen from the front: pointed tip at the top, wide rounded butt; a ridge runs from
# the tip to the butt and each removal scar is a facet between the outline and the ridge
OUTLINE_L = [(0.50, 0.04), (0.40, 0.17), (0.30, 0.33), (0.22, 0.52), (0.21, 0.70), (0.29, 0.86), (0.45, 0.96)]
OUTLINE_R = [(0.50, 0.04), (0.61, 0.15), (0.71, 0.31), (0.79, 0.50), (0.80, 0.69), (0.71, 0.86), (0.55, 0.96)]
RIDGE = [(0.50, 0.04), (0.49, 0.22), (0.53, 0.40), (0.48, 0.58), (0.52, 0.76), (0.50, 0.96)]
LEFT = [(150, 212, 255), (110, 190, 255), (86, 172, 255), (64, 150, 240), (50, 132, 226), (40, 116, 206)]
RIGHT = [(60, 140, 232), (40, 114, 204), (30, 96, 184), (24, 82, 164), (20, 70, 146), (18, 62, 132)]
EDGE = (226, 240, 255)
RIDGE_COL = (190, 224, 255)
TILT = -22  # degrees


def facets(outline, colors):
    out = []
    n = len(outline) - 1
    for i in range(n):
        a, b = outline[i], outline[i + 1]
        # ridge points matching this slice of the outline (by height)
        ra = min(RIDGE, key=lambda r: abs(r[1] - a[1]))
        rb = min(RIDGE, key=lambda r: abs(r[1] - b[1]))
        poly = [a, b, rb] + ([ra] if ra != rb else [])
        out.append((poly, colors[min(i, len(colors) - 1)]))
    return out


def draw():
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    outline = OUTLINE_R + OUTLINE_L[::-1][:-1]
    d.polygon([P(x + 0.02, y + 0.02) for x, y in outline], fill=(0, 0, 0, 80))
    for poly, col in facets(OUTLINE_L, LEFT) + facets(OUTLINE_R, RIGHT):
        d.polygon([P(*q) for q in poly], fill=col + (255,))
    w = int(S * 0.010)
    for poly, _ in facets(OUTLINE_L, LEFT) + facets(OUTLINE_R, RIGHT):  # scar borders
        d.line([P(*poly[0]), P(*poly[-1])], fill=RIDGE_COL + (255,), width=w)
    d.line([P(*q) for q in RIDGE], fill=EDGE + (255,), width=int(w * 1.3), joint="curve")
    d.line([P(*q) for q in outline + outline[:1]], fill=EDGE + (255,), width=int(w * 1.8), joint="curve")
    img = img.rotate(TILT, resample=Image.BICUBIC, center=(S / 2, S / 2))
    # fill the square (small sizes stay readable): crop to the drawing, centre it with a 3 % margin
    img = img.crop(img.getbbox())
    side = int(max(img.size) * 1.06)
    sq = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    sq.paste(img, ((side - img.width) // 2, (side - img.height) // 2), img)
    return sq.resize((S, S), Image.LANCZOS)


def main():
    os.makedirs(OUT, exist_ok=True)
    big = draw()
    big.resize((512, 512), Image.LANCZOS).save(os.path.join(OUT, "silex.png"))
    sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256]
    frames = [big.resize((s, s), Image.LANCZOS) for s in sizes]
    frames[-1].save(os.path.join(OUT, "silex.ico"), sizes=[(s, s) for s in sizes], append_images=frames[:-1])
    print("written", OUT)


if __name__ == "__main__":
    main()
