"""Cube icons (2026-10-14, ADR-034: one picture per tier on a background in the element's colour).

A growth cube is the item PTGrowth::CubeItemId(element, tier): 15 elements x 4 tiers (Basic, Medium, Ultra, Mega).
This script draws one cube per tier (silver, bronze, crystal, gold; the tier's pips or star under it) over a rounded
square in the element's type colour (UPTCombatSettings::TypeColors, read from Config/DefaultGame.ini) and writes
Art/UI/Icons/Cubes/T_PT_Cube_<Element>_<Tier>.png (128 x 128, anti-aliased). No library: the PNG is written by hand.
Our own drawings: they may be committed.

Run with any Python 3:  python Tools/ui/make_cube_icons.py
Then import with Tools/unreal/ui_cube_icons.py.
"""
import math
import os
import re
import struct
import zlib

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
OUT = os.path.join(ROOT, "Art", "UI", "Icons", "Cubes")
SIZE = 128
SAMPLES = 4  # per axis, per pixel
TIERS = ("Basic", "Medium", "Ultra", "Mega")
# Faces of the cube per tier: top, left, right (linear-ish 0..1 sRGB), and the outline.
TIER_FACES = {
    "Basic": ((0.93, 0.94, 0.96), (0.72, 0.74, 0.78), (0.55, 0.57, 0.62)),
    "Medium": ((0.95, 0.72, 0.45), (0.78, 0.50, 0.26), (0.60, 0.36, 0.17)),
    "Ultra": ((0.72, 0.86, 1.00), (0.38, 0.55, 0.98), (0.27, 0.33, 0.80)),
    "Mega": ((1.00, 0.92, 0.45), (0.95, 0.70, 0.12), (0.78, 0.50, 0.05)),
}
OUTLINE = (0.08, 0.08, 0.12)


def element_colours():
    """Type leaf name -> (r, g, b) 0..1 from TypeColors in DefaultGame.ini."""
    text = open(os.path.join(ROOT, "Config", "DefaultGame.ini"), encoding="utf-8").read()
    found = re.findall(r'TagName="Type\.(\w+)"\),\s*\(R=(\d+),G=(\d+),B=(\d+)', text)
    return {name: (int(r) / 255.0, int(g) / 255.0, int(b) / 255.0) for name, r, g, b in found}


def element_order():
    text = open(os.path.join(ROOT, "Config", "DefaultGame.ini"), encoding="utf-8").read()
    return re.findall(r"^\+ElementOrder=(\w+)", text, flags=re.M)


def inside_polygon(x, y, points):
    inside = False
    j = len(points) - 1
    for i in range(len(points)):
        xi, yi = points[i]
        xj, yj = points[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            inside = not inside
        j = i
    return inside


def rounded_square(x, y, margin, radius):
    lo, hi = margin, SIZE - margin
    cx = min(max(x, lo + radius), hi - radius)
    cy = min(max(y, lo + radius), hi - radius)
    return (x - cx) ** 2 + (y - cy) ** 2 <= radius ** 2 and lo <= x <= hi and lo <= y <= hi


def star(cx, cy, outer, inner, points=4, turn=-90.0):
    result = []
    for i in range(points * 2):
        r = outer if i % 2 == 0 else inner
        a = math.radians(turn + 180.0 * i / points)
        result.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return result


def cube_faces(cx, cy, s):
    """An isometric cube of edge s centred at (cx, cy): top, left and right faces."""
    h = s * 0.5
    top = [(cx, cy - s), (cx + s * 0.87, cy - h), (cx, cy), (cx - s * 0.87, cy - h)]
    left = [(cx - s * 0.87, cy - h), (cx, cy), (cx, cy + s), (cx - s * 0.87, cy + h)]
    right = [(cx, cy), (cx + s * 0.87, cy - h), (cx + s * 0.87, cy + h), (cx, cy + s)]
    return top, left, right


def grow(points, cx, cy, by):
    return [(cx + (x - cx) * by, cy + (y - cy) * by) for x, y in points]


def shade(colour, amount):
    return tuple(min(1.0, max(0.0, c * amount)) for c in colour)


def draw(element_rgb, tier):
    """Rows of RGBA bytes."""
    cx, cy, s = SIZE * 0.5, SIZE * 0.47, SIZE * 0.27
    top, left, right = cube_faces(cx, cy, s)
    outline = [grow(face, cx, cy + s * 0.0, 1.0) for face in (top, left, right)]
    silhouette = [(cx, cy - s), (cx + s * 0.87, cy - s * 0.5), (cx + s * 0.87, cy + s * 0.5), (cx, cy + s), (cx - s * 0.87, cy + s * 0.5), (cx - s * 0.87, cy - s * 0.5)]
    border = grow(silhouette, cx, cy, 1.0 + 4.0 / s)
    faces = TIER_FACES[tier]
    # The tier mark under the cube: 1, 2 or 3 pips, or a star for Mega.
    marks = []
    if tier == "Mega":
        marks.append(("star", star(cx, SIZE * 0.86, 9.0, 3.6)))
    else:
        count = TIERS.index(tier) + 1
        for i in range(count):
            px = cx + (i - (count - 1) / 2.0) * 12.0
            marks.append(("pip", (px, SIZE * 0.86, 4.0)))
    sparkle = star(cx + s * 0.62, cy - s * 0.95, 8.0, 2.2) if tier in ("Ultra", "Mega") else None
    back_top = shade(element_rgb, 1.25)
    back_bottom = shade(element_rgb, 0.75)
    rows = []
    for py in range(SIZE):
        row = bytearray()
        for px in range(SIZE):
            acc = [0.0, 0.0, 0.0, 0.0]
            for sy in range(SAMPLES):
                for sx in range(SAMPLES):
                    x = px + (sx + 0.5) / SAMPLES
                    y = py + (sy + 0.5) / SAMPLES
                    colour, alpha = None, 0.0
                    if rounded_square(x, y, 4.0, 18.0):
                        t = y / SIZE
                        colour = tuple(back_top[i] * (1.0 - t) + back_bottom[i] * t for i in range(3))
                        # A soft light in the middle so the cube stands out.
                        glow = max(0.0, 1.0 - math.hypot(x - cx, y - cy) / (SIZE * 0.45))
                        colour = tuple(min(1.0, c + 0.18 * glow) for c in colour)
                        alpha = 1.0
                        if not rounded_square(x, y, 7.0, 15.0):
                            colour = shade(element_rgb, 0.55)
                    if inside_polygon(x, y, border):
                        colour, alpha = OUTLINE, 1.0
                    for face, tone in ((top, faces[0]), (left, faces[1]), (right, faces[2])):
                        if inside_polygon(x, y, face):
                            colour, alpha = tone, 1.0
                            if tier == "Ultra":  # a crystal: lighter towards the top edge
                                colour = tuple(min(1.0, c + 0.25 * max(0.0, (cy - y) / s)) for c in colour)
                    for kind, shape in marks:
                        if kind == "star" and inside_polygon(x, y, shape):
                            colour, alpha = (1.0, 0.95, 0.6), 1.0
                        if kind == "pip" and math.hypot(x - shape[0], y - shape[1]) <= shape[2]:
                            colour, alpha = (1.0, 1.0, 1.0), 1.0
                        if kind == "pip" and shape[2] < math.hypot(x - shape[0], y - shape[1]) <= shape[2] + 1.6:
                            colour, alpha = OUTLINE, 1.0
                    if sparkle and inside_polygon(x, y, sparkle):
                        colour, alpha = (1.0, 1.0, 1.0), 1.0
                    if colour is not None:
                        for i in range(3):
                            acc[i] += colour[i] * alpha
                        acc[3] += alpha
            n = SAMPLES * SAMPLES
            a = acc[3] / n
            if a > 0.0:
                rgb = [acc[i] / acc[3] for i in range(3)]
            else:
                rgb = [0.0, 0.0, 0.0]
            row += bytes(int(round(255 * min(1.0, max(0.0, v)))) for v in rgb) + bytes([int(round(255 * a))])
        rows.append(bytes(row))
    return rows


def write_png(path, rows):
    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)
    raw = b"".join(b"\x00" + row for row in rows)
    data = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0))
    data += chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    with open(path, "wb") as out:
        out.write(data)


def main():
    os.makedirs(OUT, exist_ok=True)
    colours = element_colours()
    written = 0
    for element in element_order():
        if element not in colours:
            raise SystemExit(f"no TypeColors entry for Type.{element}")
        for tier in TIERS:
            write_png(os.path.join(OUT, f"T_PT_Cube_{element}_{tier}.png"), draw(colours[element], tier))
            written += 1
    print(f"{written} cube icons in {os.path.normpath(OUT)}")


if __name__ == "__main__":
    main()
