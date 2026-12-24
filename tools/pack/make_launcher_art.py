"""Draw the launcher's clean-room art (M1.1): assets/launcher/**/*.png.

Every shape, letter and glyph below is written here by hand as coordinates or
bit rows. Nothing is read, traced or sampled from another image, a ROM, a
logo or a font file. Standard library only; the same source gives the same
pixels.

    python -m tools.pack.make_launcher_art [assets/launcher]

Pictures are drawn at 4x and averaged down. KEY marks a transparent pixel (the
icon sheet only); the PNG gives it alpha 0.
"""

from __future__ import annotations

import math
import random
import struct
import sys
import zlib
from collections.abc import Callable, Sequence
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
RGB = tuple[int, int, int]
Point = tuple[float, float]
Paint = RGB | Callable[[float], RGB]  # one colour, or a colour per line
Transform = Callable[[float, float], Point]
KEY: RGB = (255, 0, 255)
SS = 4

# --- Lettering: one glyph is polygons (even-odd) in a 10 x 14 box. ---

# "/" starts another polygon (a hole).
_LETTERS = """\
A 2.5,0 7.5,0 10,3 10,14 7,14 7,10 3,10 3,14 0,14 0,3 / 3.6,3 6.4,3 7,4 7,7.2 3,7.2 3,4
B 0,0 8,0 10,2 10,5.5 8.8,7 10,8.5 10,12 8,14 0,14 / 3,3 7,3 7,5.5 3,5.5 \
/ 3,8.5 7,8.5 7,11 3,11
C 2,0 10,0 10,3 3,3 3,11 10,11 10,14 2,14 0,12 0,2
E 0,0 10,0 10,3 3,3 3,5.5 8.5,5.5 8.5,8.5 3,8.5 3,11 10,11 10,14 0,14
F 0,0 10,0 10,3 3,3 3,5.5 8.5,5.5 8.5,8.5 3,8.5 3,14 0,14
G 2,0 10,0 10,3 3,3 3,11 7,11 7,9 5,9 5,6.5 10,6.5 10,12 8,14 2,14 0,12 0,2
I 0,0 3,0 3,14 0,14
K 0,0 3,0 3,5.2 6.4,0 10,0 5.9,6.6 10,14 6.5,14 3.9,9 3,10.4 3,14 0,14
L 0,0 3,0 3,11 10,11 10,14 0,14
N 0,0 3,0 7,7.5 7,0 10,0 10,14 7,14 3,6.5 3,14 0,14
O 2,0 8,0 10,2 10,12 8,14 2,14 0,12 0,2 / 3,3 7,3 7,11 3,11
R 0,0 8,0 10,2 10,6.5 8.5,8 10,14 6.8,14 5.2,8.5 3,8.5 3,14 0,14 / 3,3 7,3 7,5.5 3,5.5
S 2,0 10,0 10,3 3,3 3,5.5 8,5.5 10,7.5 10,12 8,14 0,14 0,11 7,11 7,8.5 2,8.5 0,6.5 0,2
T 0,0 10,0 10,3 6.5,3 6.5,14 3.5,14 3.5,3 0,3
U 0,0 3,0 3,11 7,11 7,0 10,0 10,12 8,14 2,14 0,12
X 0,0 3.4,0 5,4.2 6.6,0 10,0 6.8,7 10,14 6.6,14 5,9.8 3.4,14 0,14 3.2,7
Y 0,0 3.4,0 5,4.6 6.6,0 10,0 6.5,8.4 6.5,14 3.5,14 3.5,8.4
Z 0,0 10,0 10,3 4,11 10,11 10,14 0,14 0,11 6,3 0,3
1 1,2.5 4,0 6.5,0 6.5,14 3.5,14 3.5,4 1,5.5
2 0,0 8,0 10,2 10,6.5 8,8.5 3,8.5 3,11 10,11 10,14 0,14 0,7.5 2,5.5 7,5.5 7,3 0,3
3 0,0 8,0 10,2 10,5.5 8.8,7 10,8.5 10,12 8,14 0,14 0,11 7,11 \
7,8.5 2,8.5 2,5.5 7,5.5 7,3 0,3
"""


def _letters() -> dict[str, list[list[Point]]]:
    out = {}
    for line in _LETTERS.strip().splitlines():
        name, shapes = line.split(" ", 1)
        out[name] = [
            [(float(x), float(y)) for x, y in (p.split(",") for p in shape.split())]
            for shape in shapes.split("/")
        ]
    return out


LETTERS = _letters()
ADVANCE = {"I": 4.5, " ": 5.0}

# --- The 8x8 UI font, ASCII 32..127: seven rows of five bits, in hex. The
# writer thickens each stroke to two pixels, so it survives composite video. ---

_FONT = """
00000000000000 04040404040004 0A0A0A00000000 0A0A1F0A1F0A0A
040F140E051E04 18190204081303 0C12140815120D 04040800000000
02040808080402 08040202020408 00150E1F0E1500 0004041F040400
00000000040408 0000001F000000 00000000000C0C 01010204081010
0E11131519110E 040C040404040E 0E11010204081F 1E01010E01011E
02060A121F0202 1F101E0101110E 0608101E11110E 1F010204040808
0E11110E11110E 0E11110F01020C 000C0C000C0C00 000C0C000C0408
02040810080402 00001F001F0000 08040201020408 0E110102040004
0E11171517100E 0E11111F111111 1E11111E11111E 0E11101010110E
1C12111111121C 1F10101E10101F 1F10101E101010 0E11101713110F
1111111F111111 0E04040404040E 0702020202120C 11121418141211
1010101010101F 111B1511111111 11191513111111 0E11111111110E
1E11111E101010 0E11111115120D 1E11111E141211 0F10100E01011E
1F040404040404 1111111111110E 111111110A0A04 11111111151B11
11110A040A1111 11110A04040404 1F01020408101F 0E08080808080E
10100804020101 0E02020202020E 040A1100000000 0000000000001F
08040200000000 00000E010F110F 10101E1111111E 00000F1010100F
01010F1111110F 00000E111F100E 0608081E080808 00000F110F010E
10101E11111111 04000C0404040E 02000602020A04 10101214181412
0C04040404040E 00001A15151515 00001E11111111 00000E1111110E
00001E111E1010 00000F110F0101 00001618101010 00000F100E011E
08081E08080906 0000111111130D 00001111110A04 0000111515150A
0000110A040A11 000011110F010E 00001F0204081F 02040408040402
04040404040404 08040402040408 00000815020000 1F1F1F1F1F1F1F
"""

# Glyphs too dense for that: seven pixels wide, as they stand.
_WIDE = {
    '"': "6C6C2800000000",
    "#": "6CFE6C6C6CFE6C",
    "$": "107CD07C167C10",
    "%": "C4CC183060CC8C",
    "&": "70D870DACCCC76",
    "*": "005438FE385400",
    "0": "7CCECED6E6E67C",
    "@": "7CC6D6DEDCC07E",
    "M": "82C6EED6C6C6C6",
    "N": "C6E6E6D6CECEC6",
    "Q": "7CC6C6C6D6CE7E",
    "W": "C6C6C6D6D6EE44",
    "m": "0000FCD6D6D6D6",
    "w": "0000D6D6D6D67C",
    "~": "000072DE9C0000",
}


def font_rows() -> list[list[int]]:
    """96 glyphs of 8 row bytes, bit 7 the left pixel."""
    out = []
    for code, word in enumerate(_FONT.split(), 32):
        wide = _WIDE.get(chr(code))
        rows = list(bytes.fromhex(wide or word))
        out.append([*(rows if wide else [r << 2 | r << 3 for r in rows]), 0])
    return out


# --- Raster ---


class Canvas:
    """Coordinates are output pixels; storage is SS times finer."""

    def __init__(self, width: int, height: int, fill: RGB) -> None:
        self.w, self.h = width, height
        self.rows = [[fill] * (width * SS) for _ in range(height * SS)]

    def fill(self, polygons: Sequence[Sequence[Point]], paint: Paint) -> None:
        """Even-odd fill of all the polygons together."""
        edges = []
        for poly in polygons:
            for (x0, y0), (x1, y1) in zip(poly, [*poly[1:], poly[0]], strict=True):
                if y0 != y1:
                    edges.append((x0, y0, x1, y1) if y0 < y1 else (x1, y1, x0, y0))
        if not edges:
            return
        first = max(0, int(min(e[1] for e in edges) * SS))
        last = min(self.h * SS, int(max(e[3] for e in edges) * SS) + 1)
        for r in range(first, last):
            y = (r + 0.5) / SS
            xs = sorted(
                x0 + (x1 - x0) * (y - y0) / (y1 - y0)
                for x0, y0, x1, y1 in edges
                if y0 <= y < y1
            )
            colour = paint(y) if callable(paint) else paint
            for a, b in zip(xs[::2], xs[1::2], strict=True):
                i = min(self.w * SS, max(0, round(a * SS)))
                j = min(self.w * SS, max(0, round(b * SS)))
                self.rows[r][i:j] = [colour] * (j - i)

    def rect(self, x: float, y: float, w: float, h: float, paint: Paint) -> None:
        self.fill([[(x, y), (x + w, y), (x + w, y + h), (x, y + h)]], paint)

    def disc(self, x: float, y: float, r: float, paint: Paint) -> None:
        self.fill([ring(x, y, r)], paint)

    def pixels(self) -> list[list[RGB]]:
        out = []
        for y in range(self.h):
            block = self.rows[y * SS : (y + 1) * SS]
            line = []
            for x in range(self.w):
                cell = [p for row in block for p in row[x * SS : (x + 1) * SS]]
                solid = [p for p in cell if p != KEY]
                if len(solid) * 2 < len(cell):
                    line.append(KEY)
                else:
                    n = len(solid)
                    r, g, b = (sum(p[i] for p in solid) // n for i in range(3))
                    line.append((r, g, b))
            out.append(line)
        return out


def ring(x: float, y: float, r: float, n: int = 48) -> list[Point]:
    return [
        (x + r * math.cos(math.tau * i / n), y + r * math.sin(math.tau * i / n))
        for i in range(n)
    ]


def bands(top: RGB, bottom: RGB, y0: float, y1: float, steps: int) -> Paint:
    """A gradient in `steps` flat bands (it survives five bits a channel)."""

    def at(y: float) -> RGB:
        k = min(steps - 1, max(0, int((y - y0) / (y1 - y0) * steps))) / (steps - 1)
        r, g, b = (round(a + (z - a) * k) for a, z in zip(top, bottom, strict=True))
        return r, g, b

    return at


def text_width(text: str) -> float:
    return sum(ADVANCE.get(c, 11.5) for c in text) - 1.5


def lettering(
    c: Canvas, text: str, place: Transform, paint: Paint, grow: float = 0.0
) -> None:
    """`text` with its glyph box mapped by `place`; `grow` thickens it (in
    output pixels) for an outline."""
    steps = [(0.0, 0.0)] if not grow else ring(0, 0, grow, 12)
    pen = 0.0
    for ch in text:
        for dx, dy in steps:
            c.fill(
                [
                    [(px + dx, py + dy) for px, py in (place(pen + x, y) for x, y in g)]
                    for g in (LETTERS[ch] if ch != " " else [])
                ],
                paint,
            )
        pen += ADVANCE.get(ch, 11.5)


def title(
    c: Canvas,
    text: str,
    box: tuple[float, float, float, float],
    paint: Paint,
    edge: RGB,
    lean: float = 0.0,
    rise: float = 0.0,
) -> None:
    """`text` filling `box` (x, y, w, h): `lean` pixels of slant over its
    height, `rise` pixels climbed over its width; a dropped, outlined edge."""
    x, y, w, h = box
    sx, sy = w / text_width(text), h / 14

    def at(dx: float, dy: float) -> Transform:
        def place(u: float, v: float) -> Point:
            px = x + u * sx
            return (
                px + lean * (1 - v / 14) + dx,
                y + v * sy - rise * (px - x) / w + dy,
            )

        return place

    lettering(c, text, at(1.6, 2.2), edge, 1.8)
    lettering(c, text, at(0, 0), edge, 1.8)
    lettering(c, text, at(0, 0), paint)


def skyline(
    c: Canvas,
    seed: int,
    base: float,
    low: int,
    high: int,
    wall: RGB,
    windows: Sequence[RGB],
    width: tuple[int, int] = (9, 19),
) -> None:
    """Flat towers standing on `base`; the seed picks heights, roofs and lit
    windows."""
    rng = random.Random(seed)
    x = -rng.randrange(6)
    while x < c.w:
        w = rng.randrange(*width)
        top = base - rng.randrange(low, high)
        c.rect(x, top, w, base - top, wall)
        roof = rng.randrange(4)
        if roof == 0:
            c.rect(x + 2, top - 4, w - 4, 4, wall)
        elif roof == 1:
            c.rect(x + w / 2 - 0.5, top - 9, 1, 9, wall)
        elif roof == 2:
            c.fill([[(x, top), (x + w, top - 6), (x + w, top)]], wall)
        if windows:
            for wy in range(int(top) + 3, int(base) - 3, 4):
                for wx in range(x + 2, x + w - 2, 3):
                    if rng.random() < 0.34:
                        c.rect(wx, wy, 1, 2, rng.choice(windows))
        x += w + rng.randrange(2)


def fist(c: Canvas, x: float, y: float, s: float, skin: RGB, line: RGB) -> None:
    """A squared-off fist seen from the front, `s` pixels a unit, 24 x 22."""

    def block(bx: float, by: float, w: float, h: float, cut: float) -> None:
        for g, paint in ((0.9, line), (0.0, skin)):
            x0, y0 = x + (bx - g) * s, y + (by - g) * s
            x1, y1 = x + (bx + w + g) * s, y + (by + h + g) * s
            k = cut * s
            outline = [(x0 + k, y0), (x1 - k, y0), (x1, y0 + k), (x1, y1 - k)]
            outline += [(x1 - k, y1), (x0 + k, y1), (x0, y1 - k), (x0, y0 + k)]
            c.fill([outline], paint)

    block(3, 9, 18, 13, 2)  # the palm
    for i, drop in enumerate((1.2, 0.0, 0.4, 1.8)):
        block(0.6 + 5.8 * i, drop, 4.9, 11.6 - drop / 2, 1.6)
    block(2.2, 12.4, 14.5, 5, 2)  # the thumb, across the fingers


# --- The six covers ---


class Look:
    """One title's palette and scene."""

    def __init__(
        self,
        number: int,
        sky: tuple[RGB, RGB],
        far: RGB,
        near: RGB,
        accent: RGB,
        light: RGB,
    ) -> None:
        self.number, self.sky, self.far, self.near = number, sky, far, near
        self.accent, self.light = accent, light


LOOKS = {
    1: Look(1, ((56, 16, 80), (255, 136, 40)), (112, 32, 72), (24, 8, 32),
            (232, 48, 40), (255, 216, 72)),
    2: Look(2, ((8, 16, 72), (32, 168, 200)), (16, 56, 120), (8, 8, 32),
            (24, 120, 232), (120, 240, 255)),
    3: Look(3, ((24, 8, 32), (176, 24, 104)), (88, 16, 88), (16, 8, 24),
            (152, 40, 200), (184, 255, 72)),
}  # fmt: skip
WHITE: RGB = (248, 248, 248)
ROMAN = {1: "", 2: "II", 3: "III"}


def street(c: Canvas, look: Look, top: float) -> None:
    """A road running to the horizon at `top`."""
    c.rect(0, top, c.w, c.h - top, look.near)
    mid = c.w / 2
    for side in (-1, 1):
        c.fill(
            [[(mid + side * 6, top), (mid + side * 9, top),
              (mid + side * 86, c.h), (mid + side * 74, c.h)]],
            look.accent,
        )  # fmt: skip
    y, step = top + 3, 3.0
    while y < c.h:
        k, k2 = (y - top) / (c.h - top), (y + step - top) / (c.h - top)
        c.fill(
            [[(mid - 0.4 - 3 * k, y), (mid + 0.4 + 3 * k, y),
              (mid + 0.4 + 3 * k2, y + step), (mid - 0.4 - 3 * k2, y + step)]],
            look.light,
        )  # fmt: skip
        y, step = y + step * 2, step * 1.6


def frame(c: Canvas, look: Look) -> None:
    """The strip every front and back carries at its foot."""
    c.rect(0, c.h - 11, c.w, 11, look.near)
    c.rect(0, c.h - 12, c.w, 2, look.light)
    for i in range(3):
        x = c.w - 10 - 11 * i
        c.fill(
            [[(x + 3, c.h - 8), (x + 9, c.h - 8), (x + 6, c.h - 3), (x, c.h - 3)]],
            look.accent if i >= look.number else look.light,
        )


def front_west(look: Look) -> Canvas:
    """STREETS OF RAGE: a city street at night."""
    c = Canvas(128, 176, look.near)
    c.rect(0, 0, 128, 132, bands(*look.sky, 0, 126, 12))
    if look.number == 1:  # a low sun cut by bars
        c.disc(64, 92, 38, bands((255, 240, 128), (255, 96, 48), 54, 126, 8))
        for i in range(5):
            c.rect(20, 88 + 8 * i, 88, 1.2 + 0.7 * i, look.sky[1])
    elif look.number == 2:  # a moon and rain
        c.disc(36, 88, 19, (200, 248, 255))
        c.disc(43, 83, 16, bands(*look.sky, 0, 126, 12))
        rng = random.Random(2)
        for _ in range(60):
            x, y = rng.uniform(-10, 130), rng.uniform(0, 126)
            c.fill([[(x, y), (x + 0.7, y), (x - 2.3, y + 8), (x - 3, y + 8)]],
                   (72, 176, 216))  # fmt: skip
    else:  # beams from behind the towers
        for i in range(9):
            a, b = math.pi * (1 + i / 9), math.pi * (1 + (i + 0.5) / 9)
            c.fill(
                [[(64, 128), (64 + 190 * math.cos(a), 128 + 190 * math.sin(a)),
                  (64 + 190 * math.cos(b), 128 + 190 * math.sin(b))]],
                (112, 24, 120),
            )  # fmt: skip
    skyline(c, 10 + look.number, 128, 24, 58, look.far, ())
    skyline(c, 23 + look.number, 130, 10, 38, look.near, (look.light, look.accent))
    street(c, look, 128)
    ink = bands(WHITE, look.light, 10, 62, 6)
    title(c, "STREETS", (8, 16, 106, 24), ink, look.near, lean=5, rise=5)
    title(c, "OF", (12, 51, 20, 15), look.light, look.near, lean=3, rise=1)
    title(c, "RAGE", (40, 45, 74, 24), ink, look.near, lean=5, rise=4)
    if look.number > 1:
        ink = bands(look.light, WHITE, 84, 132, 5)
        title(c, str(look.number), (80, 84, 34, 48), ink, look.accent, lean=6)
    frame(c, look)
    return c


def front_japan(look: Look) -> Canvas:
    """BARE KNUCKLE: a fist on a burst."""
    c = Canvas(128, 176, look.accent)
    for i in range(16):
        a = math.tau * i / 16
        c.fill(
            [[(64, 104), (64 + 220 * math.cos(a), 104 + 220 * math.sin(a)),
              (64 + 220 * math.cos(a + 0.2), 104 + 220 * math.sin(a + 0.2))]],
            look.light if i % 2 else look.far,
        )  # fmt: skip
    c.disc(64, 108, 47, look.near)
    c.disc(64, 108, 43, bands(*look.sky, 65, 151, 9))
    fist(c, 25, 73, 3.2, WHITE, look.near)
    c.fill([[(0, 9), (128, 1), (128, 58), (0, 66)]], look.near)
    ink = bands(WHITE, look.light, 8, 60, 6)
    title(c, "BARE", (7, 15, 66, 21), ink, look.near, rise=4)
    title(c, "KNUCKLE", (7, 40, 112, 21), ink, look.near, rise=7)
    if look.number > 1:
        text = ROMAN[look.number]
        title(c, text, (87, 9, text_width(text) * 2.2, 21), look.light, look.accent,
              rise=1)  # fmt: skip
    frame(c, look)
    return c


def spine(look: Look, japan: bool) -> Canvas:
    """The title read top to bottom, as on a shelf."""
    c = Canvas(24, 176, look.near)
    c.rect(0, 0, 24, 176, look.accent if japan else look.near)
    c.rect(0, 0, 2, 176, look.light)
    c.rect(22, 0, 2, 176, look.light)
    number = ROMAN[look.number] if japan else str(look.number)
    text = "BARE KNUCKLE" if japan else "STREETS OF RAGE"
    length = 124.0

    def turned(y: float, length: float, name: str, left: float, wide: float) -> None:
        def place(u: float, v: float) -> Point:
            return left + wide * (1 - v / 14), y + u * length / text_width(name)

        lettering(c, name, place, WHITE)

    turned(9, length, text, 6.5, 11)
    c.rect(2, 142, 20, 34, look.light)
    if japan:
        fist(c, 4, 145, 0.66, WHITE, look.near)
    if look.number > 1:
        wide = 12.0 if not japan else text_width(number) * 1.2
        lettering(
            c,
            number,
            lambda u, v: (12 - wide / 2 + u * wide / text_width(number),
                          (161 if japan else 148) + v * (0.75 if japan else 1.45)),
            look.near,
        )  # fmt: skip
    elif not japan:
        skyline(c, 5, 170, 6, 18, look.near, (), (3, 6))
        c.rect(2, 170, 20, 6, look.near)
    c.rect(0, 174, 24, 2, look.near)
    return c


def small_text(c: Canvas, text: str, x: int, y: int, colour: RGB) -> None:
    glyphs = font_rows()
    for i, ch in enumerate(text):
        for row, bits in enumerate(glyphs[ord(ch) - 32]):
            for bit in range(8):
                if bits & 0x80 >> bit:
                    c.rect(x + 8 * i + bit, y + row, 1, 1, colour)


def back(look: Look, year: int) -> Canvas:
    """No title: the USA, Europe and Japan boxes share it."""
    c = Canvas(128, 176, look.near)
    c.rect(0, 0, 128, 62, bands(*look.sky, 0, 62, 8))
    skyline(c, 40 + look.number, 62, 14, 40, look.far, ())
    skyline(c, 50 + look.number, 62, 6, 26, look.near, (look.light,))
    c.fill([[(0, 60), (128, 52), (128, 60), (0, 68)]], look.accent)
    c.fill([[(0, 69), (128, 61), (128, 63), (0, 71)]], look.light)
    small_text(c, "HIT THE STREETS", 4, 78, WHITE)
    small_text(c, "TAKE THEM BACK", 8, 89, look.light)
    for i, line in enumerate((str(year), "1-2 PLAYERS", "BEAT 'EM UP")):
        y = 106 + 17 * i
        c.fill([[(6, y), (120, y), (114, y + 13), (0, y + 13)]], look.far)
        c.fill([[(6, y), (14, y), (8, y + 13), (0, y + 13)]], look.accent)
        small_text(c, line, 20, y + 3, WHITE)
    frame(c, look)
    return c


# --- UI ---

ICONS = ("A", "B", "C", "X", "Y", "Z", "L", "R", "START", "LEFT", "RIGHT",
         "CURSOR", "SOUND", "GALLERY", "LOCK", "SCORES")  # fmt: skip


def icons() -> Canvas:
    """16 icons of 16 x 16, one under the other, so each is one VDP1 texture."""
    c = Canvas(16, 16 * len(ICONS), KEY)
    ink: RGB = (24, 24, 40)
    gold: RGB = (255, 216, 72)
    face = {"A": (232, 64, 56), "B": (56, 176, 88), "C": (64, 120, 232)}
    for i, name in enumerate(ICONS):
        y = 16 * i
        if name in "ABCXYZ":
            c.disc(8, y + 8, 8, ink)
            c.disc(8, y + 8, 7, face.get(name, (152, 152, 168)))
        elif name in ("L", "R", "START"):
            c.rect(0, y + 3, 16, 10, ink)
            c.rect(1, y + 4, 14, 8, (152, 152, 168))
        if len(name) == 1:

            def place(u: float, v: float, top: float = y) -> Point:
                return 5.2 + u * 0.56, top + 4.4 + v * 0.52

            lettering(c, name, place, WHITE)
        elif name == "START":
            c.fill([[(5.5, y + 5), (11.5, y + 8), (5.5, y + 11)]], WHITE)
        elif name in ("LEFT", "RIGHT"):
            for g, paint in ((0.0, ink), (1.5, gold)):
                tip, end = (1 + 1.5 * g, 13 - g) if name == "LEFT" else (
                    15 - 1.5 * g, 3 + g)  # fmt: skip
                c.fill([[(tip, y + 8), (end, y + 1 + 1.6 * g),
                         (end, y + 15 - 1.6 * g)]], paint)  # fmt: skip
        elif name == "CURSOR":
            c.fill([[(1, y + 2), (15, y + 8), (1, y + 14), (5, y + 8)]], ink)
            c.fill([[(3.4, y + 4.4), (12, y + 8), (3.4, y + 11.6), (6.2, y + 8)]], gold)
        elif name == "SOUND":
            for g, paint in ((1.0, ink), (0.0, gold)):
                c.fill([[(5 - g, y + 3 - g), (14 + g, y + 1 - g), (14 + g, y + 11 + g),
                         (11 - g, y + 11 + g), (11 - g, y + 5 + g),
                         (8 + g, y + 6 + g), (8 + g, y + 13 + g), (5 - g, y + 13)]],
                       paint)  # fmt: skip
                c.disc(5, y + 12, 2.6 + g, paint)
                c.disc(11, y + 11, 2.6 + g, paint)
        elif name == "GALLERY":
            c.rect(0, y + 1, 16, 14, ink)
            c.rect(1, y + 2, 14, 12, gold)
            c.rect(3, y + 4, 10, 8, (64, 144, 216))
            c.disc(10, y + 6.4, 1.5, WHITE)
            c.fill([[(3, y + 12), (6.5, y + 7), (9, y + 10), (10.5, y + 8.6),
                     (13, y + 12)]], ink)  # fmt: skip
        elif name == "LOCK":
            c.disc(8, y + 6, 5.4, ink)
            c.disc(8, y + 6, 4.4, (200, 200, 216))
            c.disc(8, y + 6, 2.4, ink)
            c.rect(1.5, y + 6, 13, 10, ink)
            c.rect(2.5, y + 7, 11, 8, gold)
            c.disc(8, y + 10, 1.4, ink)
            c.rect(7.4, y + 10, 1.2, 3.4, ink)
        else:  # SCORES: a star
            for g, paint in ((0.0, ink), (1.5, gold)):
                star = []
                for k in range(10):
                    r = (7.9 - g) if k % 2 == 0 else (3.9 - g * 0.6)
                    a = math.tau * k / 10 - math.pi / 2
                    star.append((8 + r * math.cos(a), y + 8.5 + r * math.sin(a)))
                c.fill([star], paint)
    return c


def font_sheet() -> list[list[RGB]]:
    """16 x 6 glyphs, white on black."""
    glyphs = font_rows()
    return [
        [
            (255, 255, 255)
            if glyphs[y // 8 * 16 + x // 8][y % 8] & 0x80 >> x % 8
            else (0, 0, 0)
            for x in range(128)
        ]
        for y in range(48)
    ]


def png(pixels: Sequence[Sequence[RGB]]) -> bytes:
    def chunk(kind: bytes, body: bytes) -> bytes:
        crc = zlib.crc32(kind + body)
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", crc)

    clear = any(KEY in row for row in pixels)
    kind = 6 if clear else 2  # RGBA or RGB
    head = struct.pack(">IIBBBBB", len(pixels[0]), len(pixels), 8, kind, 0, 0, 0)
    raw = bytearray()
    for row in pixels:
        raw.append(0)
        for p in row:
            raw += bytes(4) if p == KEY else bytes((*p, 255) if clear else p)
    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", head)
        + chunk(b"IDAT", zlib.compress(raw, 9))
        + chunk(b"IEND", b"")
    )


def pictures() -> dict[str, list[list[RGB]]]:
    out = {"font8x8": font_sheet(), "icons": icons().pixels()}
    for n, year in ((1, 1991), (2, 1992), (3, 1994)):
        look = LOOKS[n]
        out[f"covers/SOR{n}"] = front_west(look).pixels()
        out[f"covers/SOR{n}_JP"] = front_japan(look).pixels()
        out[f"covers/SOR{n}_spine"] = spine(look, japan=False).pixels()
        out[f"covers/SOR{n}_JP_spine"] = spine(look, japan=True).pixels()
        out[f"covers/SOR{n}_back"] = back(look, year).pixels()
    return out


def main(argv: Sequence[str] | None = None) -> int:
    args = list(sys.argv[1:] if argv is None else argv)
    root = Path(args[0]) if args else REPO / "assets" / "launcher"
    for name, pixels in pictures().items():
        path = root / f"{name}.png"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(png(pixels))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
