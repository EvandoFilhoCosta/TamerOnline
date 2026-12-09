"""Line icons of the HUD (2026-10-21): bag, map, menu, lock, trainer; and the Start menu's tiles (2026-10-12).

The canvas (docs/UI/telas/Main.dc.html) draws these as stroked outlines on a 24 x 24 grid; the art pack has no file for
them. This script draws the same shapes with plain geometry and writes white, anti-aliased PNGs (the UI tints them) to
Art/UI/Icons/Line/. No library: the PNG is written by hand. Our own drawings: they may be committed.

Run with any Python 3:  python Tools/ui/make_line_icons.py
Then import with Tools/unreal/ui_line_icons.py.
"""
import math
import os
import struct
import zlib

SIZE = 96           # pixels; the grid is 24 units
STROKE = 2.0        # units, as the canvas
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Art", "UI", "Icons", "Line")


def arc(cx, cy, r, a0, a1, steps=24):
    """Points of an arc; angles in degrees, 0 = right, 90 = down (screen y grows downwards)."""
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / steps)), cy + r * math.sin(math.radians(a0 + (a1 - a0) * i / steps))) for i in range(steps + 1)]


# Each icon: polylines on the 24-unit grid.
ICONS = {
    # A bag: the body widening downwards, and the handle over it.
    "bag": [[(6, 8), (18, 8), (17, 20), (7, 20), (6, 8)], [(9, 8), (9, 6)] + arc(12, 6, 3, 180, 360) + [(15, 8)]],
    # A folded map: three panels.
    "map": [[(3, 6), (9, 4), (15, 6), (21, 4), (21, 18), (15, 20), (9, 18), (3, 20), (3, 6)], [(9, 4), (9, 18)], [(15, 6), (15, 20)]],
    "menu": [[(4, 7), (20, 7)], [(4, 12), (20, 12)], [(4, 17), (20, 17)]],
    # The shared close X of every panel (the owner, 18/10: the old letter X was big and coarse).
    "close": [[(7, 7), (17, 17)], [(17, 7), (7, 17)]],
    # A padlock: the body and the shackle.
    "lock": [[(5, 11), (19, 11), (19, 21), (5, 21), (5, 11)], [(7, 11), (7, 8)] + arc(12, 8, 5, 180, 360) + [(17, 11)]],
    # A trainer: the head and the shoulders.
    "trainer": [arc(12, 8, 4, 0, 360, 32), [(4, 21)] + arc(12, 21, 8, 180, 360, 32) + [(20, 21)]],
    # The tiles of the Start menu (docs/UI/telas/Start.dc.html), the same drawings as its SVG paths.
    # The team: a ball (the ring, its button and the line across).
    "team": [arc(12, 12, 9, 0, 360, 48), arc(12, 12, 3, 0, 360, 24), [(3, 12), (9, 12)], [(15, 12), (21, 12)]],
    # The index: a book with two lines.
    "dex": [[(4, 21), (4, 5)] + arc(6, 5, 2, 180, 270, 8) + [(18, 3), (18, 19), (6, 19)] + arc(6, 21, 2, 270, 180, 8), [(8, 7), (14, 7)], [(8, 11), (14, 11)]],
    # Quests: a bookmark with two lines.
    "quests": [[(7, 3), (17, 3), (17, 21), (12, 18), (7, 21), (7, 3)], [(10, 8), (14, 8)], [(10, 12), (14, 12)]],
    # Events: a gift (the box, the lid, the ribbon and its bow).
    "events": [[(4, 11), (20, 11), (20, 21), (4, 21), (4, 11)], [(3, 7), (21, 7), (21, 11), (3, 11), (3, 7)], [(12, 7), (12, 21)],
               [(12, 7), (9, 3.5), (6.5, 4), (6.5, 6), (12, 7)], [(12, 7), (15, 3.5), (17.5, 4), (17.5, 6), (12, 7)]],
    # Social: two people.
    "social": [arc(9, 7.5, 3.5, 0, 360, 28), [(3, 20)] + arc(9, 20, 6, 180, 360, 28) + [(15, 20)], arc(16, 8.5, 2.5, -90, 90, 14), [(18, 14), (20, 15.5), (21, 19)]],
    # The pass: a ticket with its notches and the tear line.
    "pass": [[(4, 7), (20, 7), (20, 11)] + arc(20, 13, 2, 270, 90, 10) + [(20, 15), (20, 19), (4, 19), (4, 15)] + arc(4, 13, 2, 90, -90, 10) + [(4, 11), (4, 7)], [(14, 7), (14, 19)]],
    # The shop: a basket and its handle.
    "shop": [[(5, 8), (19, 8), (18, 20), (6, 20), (5, 8)], [(9, 8)] + arc(12, 8, 3, 180, 360) + [(15, 8)]],
    # Achievements: a trophy (the cup, its two handles, the stem and the foot).
    "trophy": [[(8, 4), (16, 4), (16, 9)] + arc(12, 9, 4, 0, 180, 16) + [(8, 9), (8, 4)], [(8, 6), (5, 6)] + arc(8, 7, 3, 180, 90, 8),
               [(16, 6), (19, 6)] + arc(16, 7, 3, 0, 90, 8), [(12, 13), (12, 17)], [(9, 20), (15, 20)]],
    # Settings: a wheel with its eight teeth.
    "settings": [arc(12, 12, 3, 0, 360, 24), [(12, 2), (12, 5)], [(12, 19), (12, 22)], [(2, 12), (5, 12)], [(19, 12), (22, 12)],
                 [(4.9, 4.9), (7, 7)], [(17, 17), (19.1, 19.1)], [(4.9, 19.1), (7, 17)], [(17, 7), (19.1, 4.9)]],
}


def distance(px, py, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay
    length = dx * dx + dy * dy
    t = 0.0 if length == 0 else max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / length))
    return math.hypot(px - (ax + t * dx), py - (ay + t * dy))


def render(lines):
    scale = SIZE / 24.0
    half = STROKE / 2.0
    rows = []
    for y in range(SIZE):
        row = bytearray()
        for x in range(SIZE):
            ux, uy = (x + 0.5) / scale, (y + 0.5) / scale
            nearest = min(distance(ux, uy, a[0], a[1], b[0], b[1]) for line in lines for a, b in zip(line, line[1:]))
            alpha = max(0.0, min(1.0, (half - nearest) * scale + 0.5))   # one pixel of soft edge
            row += bytes((255, 255, 255, int(round(alpha * 255))))
        rows.append(bytes(row))
    return rows


def write_png(path, rows):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    raw = b"".join(b"\x00" + row for row in rows)
    with open(path, "wb") as out:
        out.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main():
    os.makedirs(OUT, exist_ok=True)
    for name, lines in sorted(ICONS.items()):
        write_png(os.path.join(OUT, f"T_PT_Line_{name}.png"), render(lines))
        print(f"[PT] {name}: {SIZE} x {SIZE}")
    print("[PT] RESULT: OK")


main()
