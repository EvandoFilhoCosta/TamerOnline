"""Draw device prompts using only the standard library (no fonts or imaging packages).

Run with the installed Blender Python executable and -I. Outputs are relative to
this file, independent of the working directory. Keys follow controles.md, plus
Shift/Ctrl/Tab requested for the prompt library. Space and Shift use key symbols.
The preview includes native 64 px icons and area-filtered 24 px copies.
"""
import math
from pathlib import Path
import struct
import zlib

OUT = Path(__file__).resolve().parents[2] / "docs/UI/buttons"
SIZE = 64
SS = 4
FACE = (201, 211, 234, 255)  # #c9d3ea, Interact.dc.html
INK = (8, 16, 31, 255)      # #08101f
EDGE = (113, 131, 164, 255)
MUTED = (54, 70, 96, 255)
BG = (11, 18, 32, 255)
GREEN = (107, 224, 143, 255)

# Original 5 x 7 bold monospace bitmap alphabet, drawn as geometry.
FONT = {
    "A": "01110/11011/11011/11111/11011/11011/11011",
    "B": "11110/11011/11011/11110/11011/11011/11110",
    "C": "01111/11000/11000/11000/11000/11000/01111",
    "D": "11110/11011/11011/11011/11011/11011/11110",
    "E": "11111/11000/11000/11110/11000/11000/11111",
    "F": "11111/11000/11000/11110/11000/11000/11000",
    "G": "01111/11000/11000/11011/11011/11011/01110",
    "H": "11011/11011/11011/11111/11011/11011/11011",
    "I": "11111/00100/00100/00100/00100/00100/11111",
    "J": "00111/00011/00011/00011/00011/11011/01110",
    "K": "11011/11011/11110/11100/11110/11011/11011",
    "L": "11000/11000/11000/11000/11000/11000/11111",
    "M": "11011/11111/11111/11011/11011/11011/11011",
    "N": "11011/11011/11111/11111/11111/11011/11011",
    "O": "01110/11011/11011/11011/11011/11011/01110",
    "P": "11110/11011/11011/11110/11000/11000/11000",
    "Q": "01110/11011/11011/11011/11111/01110/00011",
    "R": "11110/11011/11011/11110/11100/11010/11011",
    "S": "01111/11000/11000/01110/00011/00011/11110",
    "T": "11111/00100/00100/00100/00100/00100/00100",
    "U": "11011/11011/11011/11011/11011/11011/01110",
    "V": "11011/11011/11011/11011/11011/01010/00100",
    "W": "11011/11011/11011/11011/11111/11111/01010",
    "X": "11011/11011/01010/00100/01010/11011/11011",
    "Y": "11011/11011/01010/00100/00100/00100/00100",
    "Z": "11111/00011/00110/01100/11000/11000/11111",
    "0": "01110/11011/11011/11011/11011/11011/01110",
    "1": "00100/01100/00100/00100/00100/00100/11111",
    "2": "01110/11011/00011/00110/01100/11000/11111",
    "3": "11110/00011/00011/01110/00011/00011/11110",
    "4": "11011/11011/11011/11111/00011/00011/00011",
    "5": "11111/11000/11000/11110/00011/00011/11110",
    "6": "01110/11000/11000/11110/11011/11011/01110",
    "7": "11111/00011/00110/00100/01100/01100/01100",
    "8": "01110/11011/11011/01110/11011/11011/01110",
    "9": "01110/11011/11011/01111/00011/00011/01110",
    " ": "00000/00000/00000/00000/00000/00000/00000",
    "-": "00000/00000/00000/11111/00000/00000/00000",
}


class Canvas:
    def __init__(self, width=64, height=64, scale=SS, background=(0, 0, 0, 0)):
        self.width, self.height, self.scale = width, height, scale
        self.w, self.h = width * scale, height * scale
        self.pixels = bytearray(background) * (self.w * self.h)

    def shape(self, bounds, inside, color):
        x0, y0, x1, y1 = bounds
        for y in range(max(0, int(y0 * self.scale)), min(self.h, math.ceil(y1 * self.scale))):
            for x in range(max(0, int(x0 * self.scale)), min(self.w, math.ceil(x1 * self.scale))):
                if inside((x + .5) / self.scale, (y + .5) / self.scale):
                    i = (y * self.w + x) * 4
                    self.pixels[i:i + 4] = bytes(color)

    def rect(self, x0, y0, x1, y1, color, radius=0):
        def inside(x, y):
            cx = max(x0 + radius, min(x, x1 - radius))
            cy = max(y0 + radius, min(y, y1 - radius))
            return (x - cx) ** 2 + (y - cy) ** 2 <= radius ** 2
        self.shape((x0, y0, x1, y1), inside, color)

    def circle(self, x, y, radius, color):
        self.shape((x-radius, y-radius, x+radius, y+radius),
                   lambda a, b: (a-x)**2 + (b-y)**2 <= radius**2, color)

    def line(self, points, color=INK, width=3):
        r = width / 2
        for (ax, ay), (bx, by) in zip(points, points[1:]):
            dx, dy = bx-ax, by-ay
            length = dx*dx + dy*dy
            def inside(x, y):
                t = max(0, min(1, ((x-ax)*dx + (y-ay)*dy) / length)) if length else 0
                return (x-ax-t*dx)**2 + (y-ay-t*dy)**2 <= r*r
            self.shape((min(ax,bx)-r, min(ay,by)-r, max(ax,bx)+r, max(ay,by)+r), inside, color)

    def text(self, text, cx, cy, size, color=INK):
        x0 = cx - (len(text)*6-1)*size/2
        for index, letter in enumerate(text.upper()):
            for y, row in enumerate(FONT[letter].split("/")):
                for x, bit in enumerate(row):
                    if bit == "1":
                        px, py = x0 + (index*6+x)*size, cy - 3.5*size + y*size
                        self.rect(px, py, px+size, py+size, color)

    def downsample(self, width=None, height=None):
        """Area filter with premultiplied alpha; no dark fringe on transparent edges."""
        width, height = width or self.width, height or self.height
        sx, sy = self.w / width, self.h / height
        output = bytearray()
        for y in range(height):
            for x in range(width):
                sums = [0., 0., 0., 0.]
                for yy in range(int(y*sy), math.ceil((y+1)*sy)):
                    wy = min(yy+1, (y+1)*sy) - max(yy, y*sy)
                    for xx in range(int(x*sx), math.ceil((x+1)*sx)):
                        weight = wy * (min(xx+1, (x+1)*sx) - max(xx, x*sx))
                        i = (yy*self.w+xx)*4
                        alpha = self.pixels[i+3] * weight
                        for c in range(3):
                            sums[c] += self.pixels[i+c]*alpha
                        sums[3] += alpha
                output.extend([round(v/sums[3]) if sums[3] else 0 for v in sums[:3]]
                              + [round(sums[3]/(sx*sy))])
        return output


def write_png(path, width, height, pixels):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind+data) & 0xffffffff)
    raw = b"".join(b"\0"+pixels[y*width*4:(y+1)*width*4] for y in range(height))
    path.write_bytes(b"\x89PNG\r\n\x1a\n"
                     + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
                     + chunk(b"sRGB", b"\0") + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def keyboard(key):
    c = Canvas()
    c.rect(4, 7, 60, 59, EDGE, 12)
    c.rect(4, 5, 60, 55, FACE, 12)
    if key == "space":
        c.line([(17, 28), (17, 36), (47, 36), (47, 28)], width=5)
    elif key == "shift":
        c.line([(32, 16), (46, 30), (38, 30), (38, 43), (26, 43),
                (26, 30), (18, 30), (32, 16)], width=3.5)
    else:
        c.text(key, 32, 30, min(4, 46/(len(key)*6-1)))
    return c


def mouse(button):
    c = Canvas()
    c.rect(14, 3, 50, 61, EDGE, 17)
    c.rect(17, 6, 47, 58, FACE, 14)
    # Clip the selected half to the rounded mouse's top silhouette.
    if button in ("left", "right"):
        left = button == "left"
        c.shape((17, 6, 47, 31),
                lambda x, y: (x < 31 if left else x > 33)
                and ((x-32)**2+(y-21)**2 <= 15**2 or y >= 21), GREEN)
    c.line([(32, 7), (32, 31)], INK, 2)
    c.line([(18, 32), (46, 32)], INK, 2)
    c.rect(27, 14, 37, 29, INK, 4)
    c.rect(29, 16, 35, 27, GREEN if button == "wheel" else FACE, 2)
    if button == "wheel":
        c.line([(28, 42), (32, 38), (36, 42)], width=2.5)
        c.line([(28, 48), (32, 52), (36, 48)], width=2.5)
    return c


def gamepad(button):
    c = Canvas()
    colors = {"a": GREEN, "b": (255, 107, 107, 255),
              "x": (100, 178, 255, 255), "y": (255, 207, 74, 255)}
    if button in colors:
        c.circle(32, 34, 27, EDGE)
        c.circle(32, 31, 27, colors[button])
        c.text(button, 32, 31, 4)
    elif button in ("lb", "rb", "lt", "rt"):
        trigger = button.endswith("t")
        c.rect(9 if trigger else 3, 5 if trigger else 15,
               55 if trigger else 61, 59 if trigger else 51, EDGE, 13)
        c.rect(9 if trigger else 3, 5 if trigger else 13,
               55 if trigger else 61, 55 if trigger else 47, FACE, 13)
        c.text(button, 32, 30, 3)
    elif button in ("menu", "view"):
        c.circle(32, 32, 26, FACE)
        if button == "menu":
            for y in (22, 32, 42):
                c.line([(20, y), (44, y)], width=4)
        else:
            c.rect(18, 20, 36, 36, INK, 2)
            c.rect(21, 23, 33, 33, FACE)
            c.rect(27, 28, 47, 45, INK, 2)
            c.rect(30, 31, 44, 42, FACE)
    elif button in ("l3", "r3", "left_stick", "right_stick"):
        c.circle(32, 32, 27, EDGE)
        c.circle(32, 32, 23, INK)
        c.circle(32, 32, 19, FACE)
        click = button.endswith("3")
        c.text(button if click else button[0], 32, 32, 2.4 if click else 3.5)
        if not click:
            for angle in range(0, 360, 90):
                a = math.radians(angle)
                c.line([(32+24*math.cos(a), 32+24*math.sin(a)),
                        (32+29*math.cos(a), 32+29*math.sin(a))], FACE, 3)
    else:
        direction = button.removeprefix("dpad_")
        c.rect(22, 4, 42, 60, EDGE, 4)
        c.rect(4, 22, 60, 42, EDGE, 4)
        c.rect(25, 7, 39, 57, MUTED, 2)
        c.rect(7, 25, 57, 39, MUTED, 2)
        arms = {"up": (25, 7, 39, 27), "down": (25, 37, 39, 57),
                "left": (7, 25, 27, 39), "right": (37, 25, 57, 39)}
        c.rect(*arms[direction], FACE, 2)
        arrows = {"up": [(28, 18), (32, 14), (36, 18)],
                  "down": [(28, 46), (32, 50), (36, 46)],
                  "left": [(18, 28), (14, 32), (18, 36)],
                  "right": [(46, 28), (50, 32), (46, 36)]}
        c.line(arrows[direction], INK, 2.5)
    return c


def make_icons():
    keys = list("wasd") + list("12345678") + list("qerzg tpkbmc".replace(" ", ""))
    keys += ["space", "shift", "ctrl", "esc", "tab"] + [f"f{i}" for i in range(1, 7)]
    icons = {f"kb_{key}": keyboard(key) for key in keys}
    icons.update({f"mouse_{key}": mouse(key) for key in ("left", "right", "wheel")})
    pads = ["a", "b", "x", "y", "lb", "rb", "lt", "rt", "view", "menu", "l3", "r3",
            "left_stick", "right_stick", "dpad_up", "dpad_down", "dpad_left", "dpad_right"]
    icons.update({f"pad_{key}": gamepad(key) for key in pads})
    return icons


def preview(icons):
    columns, cell_w, cell_h = 8, 136, 112
    rows = math.ceil(len(icons)/columns)
    sheet = Canvas(columns*cell_w+32, rows*cell_h+80, scale=1, background=BG)
    sheet.text("BUTTON ICONS - 64 PX AND 24 PX", sheet.width/2, 28, 2, FACE)
    for index, (name, canvas) in enumerate(icons.items()):
        x, y = 16 + (index % columns)*cell_w, 64 + (index//columns)*cell_h
        for size, ox, oy in ((64, 8, 0), (24, 88, 22)):
            pixels = canvas.downsample() if size == 64 else icon_copy(canvas).downsample(24, 24)
            for py in range(size):
                for px in range(size):
                    src = (py*size+px)*4
                    dst = ((y+oy+py)*sheet.w+x+ox+px)*4
                    alpha = pixels[src+3]/255
                    for ch in range(3):
                        sheet.pixels[dst+ch] = round(pixels[src+ch]*alpha + BG[ch]*(1-alpha))
        prefix, label = name.split("_", 1)
        sheet.text(prefix, x+64, y+76, 1, EDGE)
        sheet.text(label.replace("_", " "), x+64, y+90, 1, FACE)
    write_png(OUT/"preview.png", sheet.width, sheet.height, sheet.pixels)


def icon_copy(canvas):
    """Preview the actual 64 px deliverable when reducing to 24 px."""
    result = Canvas(scale=1)
    result.pixels = canvas.downsample()
    return result


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    icons = make_icons()
    for name, canvas in icons.items():
        write_png(OUT/f"{name}.png", SIZE, SIZE, canvas.downsample())
    preview(icons)
    print(f"[PT] {len(icons)} icons (64 x 64 RGBA) and preview written to {OUT}")
    print("[PT] RESULT: OK")


if __name__ == "__main__":
    main()
