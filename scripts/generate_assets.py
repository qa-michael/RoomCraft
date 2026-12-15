#!/usr/bin/env python3
"""Rebuild RoomCraft's original OBJ/MTL models and seamless PNG floor textures."""

from math import cos, sin, pi, sqrt, floor, exp
from pathlib import Path
import random
import struct
import zlib

ROOT = Path(__file__).resolve().parents[1] / "assets"
MODELS = ROOT / "models"
TEXTURES = ROOT / "textures"
PALETTE = {
    "oak": ((.66, .44, .28), .21, 28),
    "walnut": ((.39, .25, .17), .20, 32),
    "end_grain": ((.49, .33, .22), .16, 24),
    "cream": ((.89, .85, .77), .16, 22),
    "linen": ((.69, .73, .60), .12, 14),
    "terracotta": ((.71, .41, .30), .25, 31),
    "forest": ((.37, .52, .43), .13, 18),
    "sage": ((.49, .62, .51), .12, 14),
    "ink": ((.21, .25, .25), .32, 52),
    "brass": ((.72, .54, .30), .45, 66),
    "shade": ((.93, .82, .64), .12, 14),
    "soil": ((.30, .23, .18), .05, 7),
    "leaf_dark": ((.28, .46, .28), .23, 32),
    "leaf_light": ((.44, .63, .34), .23, 36),
    "paper": ((.84, .79, .67), .12, 12),
    "rust": ((.62, .32, .24), .14, 20),
}


def normalize(v):
    length = sqrt(sum(x * x for x in v))
    return tuple(x / length for x in v)


class Model:
    def __init__(self, key):
        self.key = key
        self.vertices = []
        self.faces = []
        self.material = ""
        self.used = set()

    def vertex(self, point, normal, uv):
        self.vertices.append((point, normal, uv))
        return len(self.vertices)

    def face(self, *indices):
        self.faces.append((self.material, indices))

    def box(self, center, size, radius, material):
        """Build six rounded faces using a projected grid and continuous bevel normals."""
        self.material = material
        half = [s / 2 for s in size]
        radius = min(radius, min(half) * .95)
        inner = [h - radius for h in half]

        def steps(axis):
            h, inset = half[axis], inner[axis]
            return (-h, -h + radius / 3, -inset, inset, h - radius / 3, h)

        for axis in range(3):
            u, v = (axis + 1) % 3, (axis + 2) % 3
            for sign in (-1, 1):
                start = len(self.vertices) + 1
                us, vs = steps(u), steps(v)
                for j, y in enumerate(vs):
                    for i, x in enumerate(us):
                        p = [0, 0, 0]
                        p[axis], p[u], p[v] = sign * half[axis], x, y
                        clamped = [max(-h, min(h, a)) for a, h in zip(p, inner)]
                        n = normalize([a - b for a, b in zip(p, clamped)])
                        self.vertex(tuple(c + a + radius * t for c, a, t in zip(center, clamped, n)),
                                    n, (i / 5, j / 5))
                for j in range(5):
                    for i in range(5):
                        a = start + j * 6 + i
                        corners = (a, a + 1, a + 7, a + 6)
                        self.face(*(corners if sign > 0 else reversed(corners)))

    def lathe(self, x, z, profile, material, segments=32):
        """Revolve a lower-to-upper (height, radius) profile around Y."""
        self.material = material
        for (y0, r0), (y1, r1) in zip(profile, profile[1:]):
            if y0 == y1 and r0 == r1:
                continue
            dy, dr = y1 - y0, r1 - r0
            start = len(self.vertices) + 1
            for i in range(segments + 1):
                angle = 2 * pi * i / segments
                c, s = cos(angle), sin(angle)
                n = normalize((dy * c, -dr, dy * s))
                self.vertex((x + r0 * c, y0, z + r0 * s), n, (i / segments, 0))
                self.vertex((x + r1 * c, y1, z + r1 * s), n, (i / segments, 1))
            for i in range(segments):
                a = start + 2 * i
                if r0 == 0:
                    self.face(a, a + 1, a + 3)
                elif r1 == 0:
                    self.face(a, a + 1, a + 2)
                else:
                    self.face(a, a + 1, a + 3, a + 2)

    def leaf(self, angle, y, length, spread, material):
        self.material = material
        x, z = cos(angle), sin(angle)
        rows = 7
        for side in (1, -1):
            start = len(self.vertices) + 1
            for i in range(rows + 1):
                t = i / rows
                reach = length * (0.10 + t)
                height = y + length * (1.55 * t - 1.05 * t * t)
                width = spread * max(.015, sin(pi * t) ** .85)
                for across in (-1, 0, 1):
                    p = (x * reach - z * width * across,
                         height - width * abs(across) * .50,
                         z * reach + x * width * across)
                    n = normalize(tuple(side * v for v in
                                        (-x * (1.55 - 2.1 * t) - z * .36 * across, 1,
                                         -z * (1.55 - 2.1 * t) + x * .36 * across)))
                    self.vertex(p, n, ((across + 1) / 2, t))
            for row in range(rows):
                for col in range(2):
                    a = start + row * 3 + col
                    corners = (a, a + 1, a + 4, a + 3)
                    self.face(*(corners if side > 0 else reversed(corners)))

    def save(self):
        with (MODELS / f"{self.key}.obj").open("w", encoding="ascii") as out:
            out.write(f"# RoomCraft original model; units: meters\nmtllib {self.key}.mtl\no {self.key}\n")
            for point, _, _ in self.vertices:
                out.write("v {:.5f} {:.5f} {:.5f}\n".format(*point))
            for _, _, uv in self.vertices:
                out.write("vt {:.5f} {:.5f}\n".format(*uv))
            for _, normal, _ in self.vertices:
                out.write("vn {:.5f} {:.5f} {:.5f}\n".format(*normal))
            previous = None
            for material, corners in self.faces:
                if material != previous:
                    out.write(f"usemtl {material}\n")
                    self.used.add(material)
                    previous = material
                out.write("f " + " ".join(f"{i}/{i}/{i}" for i in corners) + "\n")
        with (MODELS / f"{self.key}.mtl").open("w", encoding="ascii") as out:
            for material in sorted(self.used):
                color, spec, gloss = PALETTE[material]
                out.write(f"newmtl {material}\nKa 0.94 0.94 0.94\n")
                out.write("Kd {:.3f} {:.3f} {:.3f}\n".format(*color))
                out.write(f"Ks {spec} {spec} {spec}\nNs {gloss}\nillum 2\n\n")


def legs(model, xs, zs, height, material, radius=.04):
    for x in xs:
        for z in zs:
            model.lathe(x, z, [(0, 0), (0, radius * .70), (.012, radius * .75),
                              (height, radius), (height, 0)], material, 12)


def generate_models():
    bed = Model("bed")
    legs(bed, (-.64, .64), (-.89, .91), .25, "walnut", .058)
    bed.box((0, .24, 0), (1.53, .18, 2.13), .06, "oak")
    bed.box((0, .67, -.99), (1.56, .76, .13), .055, "oak")
    for x in (-.48, -.24, 0, .24, .48):
        bed.box((x, .78, -.912), (.19, .41, .048), .024, "linen")
    bed.box((0, .42, .01), (1.46, .22, 2.04), .084, "cream")
    bed.box((0, .526, .33), (1.45, .10, 1.22), .047, "linen")
    bed.box((0, .563, .81), (1.46, .064, .26), .03, "forest")
    for x in (-.36, .36):
        bed.box((x, .60, -.67), (.54, .20, .38), .083, "cream")
    bed.save()

    desk = Model("desk")
    legs(desk, (-.63, .63), (-.28, .28), .73, "ink")
    desk.box((0, .745, 0), (1.49, .084, .72), .034, "oak")
    desk.box((0, .63, -.255), (1.24, .15, .075), .019, "walnut")
    desk.box((.36, .62, .085), (.49, .15, .50), .026, "oak")
    desk.box((.36, .619, .343), (.15, .026, .028), .012, "brass")
    desk.box((-.40, .805, -.13), (.32, .036, .22), .012, "cream")
    desk.box((-.40, .798, -.13), (.33, .016, .23), .007, "rust")
    desk.save()

    chair = Model("chair")
    legs(chair, (-.208, .208), (-.195, .195), .45, "walnut", .027)
    for x in (-.215, .215):
        chair.box((x, .64, -.22), (.055, .49, .055), .018, "walnut")
    chair.box((0, .459, 0), (.51, .11, .51), .049, "terracotta")
    chair.box((0, .78, -.236), (.52, .238, .09), .041, "terracotta")
    chair.save()

    sofa = Model("sofa")
    legs(sofa, (-.91, .91), (-.34, .34), .22, "walnut", .05)
    sofa.box((0, .29, 0), (2.12, .28, .96), .09, "forest")
    sofa.box((0, .61, -.40), (2.12, .62, .21), .085, "forest")
    for x in (-.98, .98):
        sofa.box((x, .51, .02), (.25, .44, .95), .105, "forest")
    for x in (-.57, 0, .57):
        sofa.box((x, .455, .065), (.55, .22, .73), .10, "sage")
        sofa.box((x, .716, -.28), (.55, .40, .225), .10, "sage")
    sofa.box((.66, .665, -.09), (.29, .25, .215), .095, "cream")
    sofa.save()

    table = Model("table")
    table.lathe(0, 0, [(0, 0), (0, .30), (.018, .32), (.065, .25),
                     (.116, .16), (.35, .117), (.49, .12), (.50, 0)], "walnut")
    table.lathe(0, 0, [(.465, 0), (.465, .48), (.473, .52), (.49, .54),
                     (.535, .54), (.554, .515), (.56, 0)], "oak", 48)
    table.lathe(.16, -.12, [(.56, 0), (.56, .106), (.577, .13), (.617, .151),
                           (.633, .145), (.62, .117), (.599, .076), (.595, 0)], "terracotta")
    table.save()

    shelf = Model("shelf")
    legs(shelf, (-.40, .40), (-.137, .137), .142, "ink", .027)
    for x in (-.426, .426):
        shelf.box((x, .96, 0), (.09, 1.72, .39), .026, "oak")
    shelf.box((0, .95, -.166), (.85, 1.68, .064), .023, "walnut")
    for y in (.16, .55, .96, 1.38, 1.80):
        shelf.box((0, y, 0), (.88, .067, .39), .023, "oak")
    for y, x, height, material in [
        (.193, -.28, .24, "paper"), (.194, -.20, .29, "sage"), (.194, -.12, .22, "cream"),
        (.585, .14, .21, "forest"), (.585, .22, .25, "cream"), (.585, .30, .29, "rust"),
        (1.414, -.22, .24, "rust"), (1.414, -.12, .27, "paper"),
    ]:
        shelf.box((x, y + height / 2, .036), (.072, height, .22), .012, material)
    shelf.lathe(.21, .01, [(.994, 0), (.994, .083), (1.04, .10), (1.17, .079),
                          (1.21, .039), (1.21, .029), (1.08, .052), (1.06, 0)], "terracotta")
    shelf.save()

    lamp = Model("lamp")
    lamp.lathe(0, 0, [(0, 0), (0, .235), (.018, .24), (.052, .23), (.09, .19),
                     (.092, .04), (.135, .025), (1.48, .023), (1.49, 0)], "brass")
    lamp.lathe(0, 0, [(1.35, .042), (1.32, .189), (1.325, .212), (1.34, .22),
                     (1.67, .118), (1.68, .107), (1.67, .100), (1.37, .193)], "shade")
    lamp.lathe(0, 0, [(1.36, 0), (1.37, .055), (1.41, .067), (1.46, .053),
                     (1.51, .03), (1.51, 0)], "cream")
    lamp.save()

    plant = Model("plant")
    plant.lathe(0, 0, [(0, 0), (0, .166), (.027, .178), (.33, .222),
                      (.35, .236), (.38, .236), (.392, .223), (.39, .202),
                      (.344, .195), (.29, .176), (.26, 0)], "terracotta")
    plant.lathe(0, 0, [(.315, 0), (.315, .19), (.345, .196), (.346, 0)], "soil")
    plant.lathe(0, 0, [(.34, .027), (.72, .018), (.82, .011), (.96, 0)], "leaf_dark", 14)
    for i in range(13):
        tier = i / 12
        plant.leaf(i * 2.399963, .37 + tier * .51, .44 - tier * .20,
                   .101 - tier * .025, "leaf_light" if i % 3 == 0 else "leaf_dark")
    plant.save()


def periodic_noise(x, y, lattice):
    count = len(lattice)
    def smooth(t):
        return t * t * (3 - 2 * t)
    a, b = x * count, y * count
    i, j = floor(a), floor(b)
    u, v = smooth(a - i), smooth(b - j)
    def value(di, dj):
        return lattice[(j + dj) % count][(i + di) % count]
    return ((1 - u) * value(0, 0) + u * value(1, 0)) * (1 - v) + (
        (1 - u) * value(0, 1) + u * value(1, 1)) * v


def png(path, size, rgb):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    data = b"".join(b"\0" + bytes(rgb[y * size * 3:(y + 1) * size * 3]) for y in range(size))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" +
                     chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0)) +
                     chunk(b"IDAT", zlib.compress(data, 9)) + chunk(b"IEND", b""))


def generate_textures():
    rng = random.Random(4984)
    lattices = [[[rng.uniform(-1, 1) for _ in range(n)] for _ in range(n)] for n in (5, 17, 43)]
    styles = {
        "light_wood": (173, 127, 85), "dark_wood": (97, 66, 48),
        "ceramic": (200, 195, 177), "marble": (213, 210, 201), "concrete": (143, 144, 137),
    }
    size = 384
    for style, base in styles.items():
        pixels = bytearray()
        for py in range(size):
            for px in range(size):
                x, y = px / size, py / size
                coarse, medium, fine = (periodic_noise(x, y, lattice) for lattice in lattices)
                base_pixel = base
                if "wood" in style:
                    row = int(y * 8)
                    joint = (x * 2 + (row % 4) * .25) % 1
                    seam = min(y * 8 % 1, 1 - y * 8 % 1)
                    grain = sin(2 * pi * (y * 93 + coarse * .72 + medium * .39))
                    streak = sin(2 * pi * (y * 257 + .3 * coarse + .16 * cos(2 * pi * x)))
                    value = (row * 31 % 17) - 8 + grain * 8 + streak * 4 + coarse * 8
                    if seam < .028 or min(joint, 1 - joint) < .011:
                        value -= 39
                    elif seam < .065:
                        value += 12
                elif style == "ceramic":
                    tile_x, tile_y = x * 3, y * 3
                    grout = min(tile_x % 1, 1 - tile_x % 1, tile_y % 1, 1 - tile_y % 1)
                    if grout < .028:
                        base_pixel = (145, 137, 124)
                    value = 9 * ((int(tile_x) + int(tile_y) * 2) % 3 - 1) + medium * 6 + fine * 4
                    if .028 <= grout < .043:
                        value += 13
                elif style == "marble":
                    wave = sin(2 * pi * (x + y + .20 * coarse + .049 * medium))
                    fine_vein = sin(2 * pi * (x + 2 * y + .18 * coarse + .033 * fine))
                    value = 11 * coarse + 8 * medium - 54 * exp(-abs(wave) * 20) - 23 * exp(-abs(fine_vein) * 32)
                else:
                    value = 16 * coarse + 12 * medium + 8 * fine + rng.uniform(-6, 6)
                    if rng.random() < .011:
                        value -= 24
                pixels.extend(int(max(0, min(255, component + value))) for component in base_pixel)
        png(TEXTURES / f"{style}.png", size, pixels)


if __name__ == "__main__":
    MODELS.mkdir(parents=True, exist_ok=True)
    TEXTURES.mkdir(parents=True, exist_ok=True)
    generate_models()
    generate_textures()
