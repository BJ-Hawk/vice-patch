"""Draws assets/voltz.ico: a V folded like a ribbon, with a stroke shaking beside each arm. The small sizes hold the V alone, wider.

Every slanted edge of a drawing has the same slope, and each size is drawn on its own with the level edges on whole pixels.

Needs Pillow.

    python tools/voltz/scripts/make_icon.py
"""
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFilter

PINK, ORANGE, VIOLET = (255, 92, 170), (255, 158, 92), (128, 84, 255)
GRID = 1024          # the units the shapes are given in
OVER = 8             # drawn this many times larger, then brought down


def parallelogram(top, bottom, left, width, lean):
    """A slanted bar: `left` and `width` at the top edge, moved `lean` across for each unit down."""
    across = lean * (bottom - top)
    return [(left, top), (left + width, top), (left + width + across, bottom), (left + across, bottom)]


def mirrored(points):
    return [(GRID - x, y) for x, y in points]


def shapes(small):
    """The front arm, the arm behind it and the strokes of each side."""
    if small:
        front = parallelogram(96, 928, 77, 270, 0.36)
        return front, mirrored(front), []
    front = parallelogram(150, 874, 195, 200, 0.30)
    stroke = parallelogram(270, 754, 61, 90, 0.30)
    return front, mirrored(front), [(stroke, False), (mirrored(stroke), True)]


def icon(size, small):
    side = size * OVER

    def place(points):
        # Level edges go on whole pixels, so that they stay sharp.
        return [(x * side / GRID, round(y * size / GRID) * OVER) for x, y in points]

    def mask(points):
        m = Image.new("L", (side, side), 0)
        ImageDraw.Draw(m).polygon(place(points), fill=255)
        return m

    def shade(top_colour, bottom_colour, points):
        """The shape's own gradient, from its top edge to its bottom edge."""
        ys = [y for _, y in place(points)]
        first, last = min(ys), max(ys)
        column = Image.new("RGBA", (1, side))
        for y in range(side):
            t = max(0.0, min(1.0, (y - first) / (last - first)))
            column.putpixel((0, y), tuple(round(a + (b - a) * t) for a, b in zip(top_colour, bottom_colour)) + (255,))
        face = column.resize((side, side))
        face.putalpha(mask(points))
        return face

    front, back, strokes = shapes(small)
    out = Image.new("RGBA", (side, side))
    out.alpha_composite(shade(PINK, VIOLET, back))
    # The front arm's shadow on the one behind: what gives the fold its depth.
    cast = mask([(x + 34, y) for x, y in front]).filter(ImageFilter.GaussianBlur(side * 26 / GRID))
    dark = Image.new("RGBA", (side, side), (40, 10, 90, 0))
    dark.putalpha(ImageChops.multiply(cast, mask(back)).point(lambda a: a * 45 // 100))
    out.alpha_composite(dark)
    out.alpha_composite(shade(ORANGE, PINK, front))
    for points, right in strokes:
        out.alpha_composite(shade(PINK, VIOLET, points) if right else shade(ORANGE, PINK, points))
    return out.resize((size, size), Image.BOX)


if __name__ == "__main__":
    sizes = (16, 20, 24, 32, 48, 64, 128, 256)
    images = [icon(n, n < 32) for n in sizes]
    out = Path(__file__).resolve().parents[1] / "assets" / "voltz.ico"
    images[-1].save(out, sizes=[(n, n) for n in sizes], append_images=images[:-1])
    print("wrote", out.name)
