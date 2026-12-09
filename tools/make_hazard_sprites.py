#!/usr/bin/env python3
"""危険なマスの印を Pillow でドットに描く（48x48・2 コマ）。輪郭 #0B1732・明/中/影の 3 段（光は左上）・SF_WORLD_DESIGN_V0_4 §10.1 の色。マゼンタ・桃色は使わない。
1 マスに 1 つ。種類は localBiome ごと（game.hpp の hazard() が群ごとに値 1〜3 を返す）。値は三角の数（左下から 1〜3 個・UI 警告色 #FF685C）で焼き込む。
使い方: python tools/make_hazard_sprites.py [出力フォルダ]   （既定 assets/v2/props/ に hz_<名前>_<コマ>.png）"""
import pathlib, sys
from PIL import Image, ImageChops, ImageDraw, ImageFilter

T = 48
OUT = (11, 23, 50, 255)
WARN = (255, 104, 92, 255)
WHITE = (234, 248, 244, 255)


def mk():
    return Image.new('L', (T, T), 0)


def poly(pts):
    m = mk(); ImageDraw.Draw(m).polygon(pts, fill=255); return m


def ell(box):
    m = mk(); ImageDraw.Draw(m).ellipse(box, fill=255); return m


def rect(x0, y0, x1, y1):
    m = mk(); ImageDraw.Draw(m).rectangle([x0, y0, x1, y1], fill=255); return m


def line(pts, w=3):
    m = mk(); ImageDraw.Draw(m).line(pts, fill=255, width=w); return m


def union(*ms):
    r = mk()
    for m in ms:
        r = ImageChops.lighter(r, m)
    return r


def sub(a, b):
    return ImageChops.subtract(a, b)


def shift(m, dx, dy):
    return ImageChops.offset(m, dx, dy)


def dilate(m):
    return m.filter(ImageFilter.MaxFilter(3))


class Canvas:
    def __init__(self):
        self.im = Image.new('RGBA', (T, T), (0, 0, 0, 0))

    def paint(self, mask, color):
        self.im.paste(Image.new('RGBA', (T, T), color), (0, 0), mask.point(lambda v: 255 if v > 127 else 0))

    def part(self, mask, base, light, shade, outline=True):
        """輪郭＋3 段（左上が明るく右下が暗い）。"""
        if outline:
            self.paint(dilate(mask), OUT)
        self.paint(mask, base)
        hi = sub(mask, shift(mask, 2, 2))      # 左上の縁
        lo = sub(mask, shift(mask, -2, -2))    # 右下の縁
        self.paint(sub(hi, lo), light)
        self.paint(lo, shade)


def pips(c, n):
    for i in range(n):   # 左下から三角を n 個（UI 警告色・暗い藍の縁取り）
        x, y = 2 + i * 9, T - 9
        tri = poly([(x + 3, y), (x + 7, y + 7), (x - 1, y + 7)])
        c.paint(dilate(tri), OUT)
        c.paint(tri, WARN)


def kelp(t):
    c = Canvas()
    for i, (x, h) in enumerate(((13, 34), (22, 38), (31, 32))):
        sw = 2 if (t + i) % 2 else -2
        pts = [(x, 42), (x + sw, 42 - h // 3), (x - sw, 42 - 2 * h // 3), (x + sw, 42 - h)]
        c.part(line(pts, 4), (70, 150, 78, 255), (150, 215, 120, 255), (30, 88, 56, 255))
    c.part(ell((8, 38, 38, 46)), (60, 54, 70, 255), (110, 104, 120, 255), (34, 30, 44, 255))
    pips(c, 1); return c.im


def debris(t):
    c = Canvas(); j = 1 if t else 0
    c.part(poly([(8, 34), (20, 14 + j), (28, 26), (20, 40)]), (140, 86, 58, 255), (196, 136, 98, 255), (88, 52, 40, 255))
    c.part(poly([(24, 22), (40, 18 - j), (42, 34), (28, 40)]), (112, 114, 128, 255), (172, 174, 184, 255), (64, 66, 82, 255))
    c.part(line([(14, 30), (26, 20)], 2), (74, 46, 36, 255), (74, 46, 36, 255), (74, 46, 36, 255), False)
    pips(c, 1); return c.im


def crystal(t):
    c = Canvas()
    for x, y0, w in ((12, 18, 8), (22, 8, 10), (33, 20, 8)):
        c.part(poly([(x, 40), (x + w // 2, y0), (x + w, 40)]), (75, 66, 128, 255), (139, 112, 190, 255), (40, 34, 80, 255))
    g = (129, 245, 219, 255)
    gx, gy = (24, 14) if t == 0 else (14, 24)
    c.paint(rect(gx, gy, gx + 1, gy + 1), g); c.paint(rect(gx - 1, gy + 1, gx + 2, gy + 1), g); c.paint(rect(gx, gy - 1, gx + 1, gy + 2), g)
    pips(c, 2); return c.im


def ice(t):
    c = Canvas()
    for x, y0, w in ((10, 20, 9), (20, 6, 11), (31, 16, 9)):
        c.part(poly([(x, 40), (x + w // 2, y0), (x + w, 40)]), (186, 226, 244, 255), WHITE, (96, 160, 204, 255))
    sx, sy = (36, 10) if t == 0 else (12, 12)
    c.paint(rect(sx, sy, sx, sy + 3), WHITE); c.paint(rect(sx - 1, sy + 1, sx + 1, sy + 2), WHITE)
    pips(c, 1); return c.im


def vent(t):
    c = Canvas()
    c.part(poly([(8, 42), (14, 28), (34, 28), (40, 42)]), (66, 56, 66, 255), (118, 104, 112, 255), (36, 30, 40, 255))
    c.part(rect(18, 26, 30, 30), (255, 140, 60, 255), (255, 200, 110, 255), (200, 70, 50, 255))
    for i, x in enumerate((17, 24, 31)):   # 熱の揺らぎ（白の細い波）
        o = 2 if (t + i) % 2 else 0
        c.paint(line([(x, 24), (x + 2, 20 - o), (x, 16), (x + 2, 12 + o)], 2), WHITE)
    pips(c, 3); return c.im


def crack(t):
    c = Canvas()
    c.part(poly([(6, 12), (22, 8), (20, 24), (10, 40), (6, 40)]), (80, 76, 88, 255), (126, 118, 122, 255), (44, 42, 58, 255))
    c.part(poly([(26, 8), (42, 12), (42, 40), (30, 40), (28, 26)]), (80, 76, 88, 255), (126, 118, 122, 255), (44, 42, 58, 255))
    c.paint(poly([(22, 8), (26, 8), (28, 26), (30, 40), (20, 40), (20, 24)]), OUT)
    d = 0 if t == 0 else 2
    c.paint(rect(23, 16 + d, 24, 18 + d), (234, 213, 170, 255))   # 砂のこぼれ
    pips(c, 1); return c.im


def urchin(t):
    c = Canvas(); r = 0 if t == 0 else 1
    cx, cy = 24, 26
    import math
    for k in range(12):
        a = k * math.pi / 6
        ln = 17 + (r if k % 2 else 0)
        c.paint(dilate(line([(cx + 6 * math.cos(a), cy + 6 * math.sin(a)), (cx + ln * math.cos(a), cy + ln * math.sin(a))], 2)), OUT)
    for k in range(12):
        a = k * math.pi / 6
        ln = 17 + (r if k % 2 else 0)
        c.paint(line([(cx + 6 * math.cos(a), cy + 6 * math.sin(a)), (cx + ln * math.cos(a), cy + ln * math.sin(a))], 2), (60, 56, 118, 255))
        c.paint(rect(int(cx + ln * math.cos(a)), int(cy + ln * math.sin(a)), int(cx + ln * math.cos(a)), int(cy + ln * math.sin(a))), (233, 213, 170, 255))
    c.part(ell((15, 17, 33, 35)), (46, 42, 92, 255), (96, 90, 170, 255), (24, 22, 56, 255))
    pips(c, 1); return c.im


def magnet(t):
    c = Canvas()
    c.part(poly([(10, 12), (18, 12), (18, 30), (30, 30), (30, 12), (38, 12), (38, 38), (10, 38)]), (170, 180, 192, 255), WHITE, (96, 106, 122, 255))
    c.part(rect(10, 10, 18, 16), WARN, (255, 170, 160, 255), (190, 60, 56, 255))
    c.part(rect(30, 10, 38, 16), WHITE, WHITE, (170, 190, 200, 255))
    col = (129, 245, 219, 255)
    for i, y in enumerate((5, 2)):   # 磁力の弧 2 コマで入れ替わる
        if (t + i) % 2 == 0:
            c.paint(line([(14, y + 4), (24, y), (34, y + 4)], 1), col)
    pips(c, 2); return c.im


def duct(t):
    c = Canvas()
    c.part(rect(8, 22, 40, 42), (96, 108, 120, 255), (168, 180, 190, 255), (52, 60, 76, 255))
    for y in (27, 32, 37):
        c.paint(rect(12, y, 36, y + 1), OUT)
    for i, x in enumerate((14, 24, 33)):
        o = 3 if (t + i) % 2 else 0
        c.paint(dilate(ell((x - 3, 12 - o, x + 3, 20 - o))), OUT)
        c.paint(ell((x - 3, 12 - o, x + 3, 20 - o)), WHITE)
    pips(c, 1); return c.im


def depth(t):
    c = Canvas(); o = 3 if t else 0
    for i, y in enumerate((6, 16, 26)):
        yy = y + o - (6 if o else 0) + (6 if not o else 0)
        yy = y + o
        c.part(poly([(10, yy), (24, yy + 10), (38, yy), (38, yy + 5), (24, yy + 15), (10, yy + 5)]), (36, 52, 96, 255), (139, 112, 190, 255), (20, 30, 60, 255))
    pips(c, 2); return c.im


def core(t):
    c = Canvas()
    c.part(ell((6, 6, 42, 42)), (24, 39, 71, 255), (65, 58, 114, 255), (11, 23, 50, 255))
    c.part(ell((15, 15, 33, 33)), (11, 23, 50, 255), (24, 39, 71, 255), (11, 23, 50, 255))
    glow = (129, 245, 219, 255) if t == 0 else WHITE
    c.paint(poly([(24, 17), (31, 24), (24, 31), (17, 24)]), glow)
    for ang in ((24, 4, 24, 9), (24, 39, 24, 44), (4, 24, 9, 24), (39, 24, 44, 24)):
        c.paint(line([(ang[0], ang[1]), (ang[2], ang[3])], 2), (203, 166, 111, 255))
    pips(c, 3); return c.im


def current(n):
    def f(t):
        c = Canvas()
        for k in (0, 1):   # 先に輪郭、次に白（3 本の流れの線・2 コマで流れる）
            for i, y in enumerate((13, 23, 33)):
                o = (t * 6 + i * 4) % 12
                pts = [(4 + o, y), (14 + o, y - 3), (24 + o, y), (34 + o, y - 3)]
                c.paint(dilate(line(pts, 3)) if k == 0 else line(pts, 3), OUT if k == 0 else WHITE)
        pips(c, n); return c.im
    return f


ICONS = {'hz_kelp': kelp, 'hz_debris': debris, 'hz_crystal': crystal, 'hz_ice': ice, 'hz_vent': vent, 'hz_crack': crack,
         'hz_urchin': urchin, 'hz_magnet': magnet, 'hz_duct': duct, 'hz_depth': depth, 'hz_core': core,
         'hz_current1': current(0), 'hz_current2': current(0)}


def main(out):
    out = pathlib.Path(out); out.mkdir(parents=True, exist_ok=True)
    for name, f in ICONS.items():
        for t in (0, 1):
            f(t).save(out / ('%s_%d.png' % (name, t)))
    print('wrote', len(ICONS) * 2, 'files to', out)


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else str(pathlib.Path(__file__).resolve().parents[1] / 'assets/v2/props'))
