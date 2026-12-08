"""ChaosDiving コンセプトアート用の小さなドット絵ライブラリ。

決まり:
- すべて論理解像度の整数ピクセルへ直接描く。アンチエイリアス・ぼかし・補間は使わない。
- 明るさの段は「色の並び（ramp）＋ Bayer の配列ディザ」で作る。
- 拡大は最近傍の整数倍だけ。
"""
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.normpath(os.path.join(HERE, "..", "..", "docs", "concept"))

BAYER4 = (np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) + 0.5) / 16.0


def hexc(s):
    s = s.lstrip("#")
    return (int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16))


# ---- 全体のパレット（企画書 §9 の基本色 9 色に * を付ける） ----
PAL = {
    "K0": "#050A1A",  # 深淵
    "K1": "#0B1732",  # * 深い影
    "B1": "#12264F",
    "B2": "#17407A",
    "B3": "#236CA0",  # * 海の青
    "B4": "#2C97BC",
    "C1": "#38C9CB",  # * 浅瀬
    "C2": "#81F5DB",  # * 星の光
    "WH": "#F2FFF4",  # 白金の芯
    "P0": "#241A4A",  # 古代光の影
    "P1": "#4A349A",  # 古代光の紫
    "P2": "#8A6BE8",
    "P3": "#C4B0FF",
    "G0": "#7D5F42",
    "G1": "#CBA66F",  # * 落星の金
    "AD": "#2F6B58",
    "AL": "#70B96A",  # * 藻
    "WK": "#5E3229",
    "WD": "#A86142",  # * 港の木
    "WL": "#D48C5A",
    "LT": "#FFD181",  # * 店の灯り
    "CR": "#FFF1C9",
    "WA": "#FF685C",  # * 警告
    "RD": "#B8344A",
    "OR": "#F08A3C",
    "OD": "#A8482E",
    "PK": "#F7A4A0",
    "H0": "#141A36",  # 船体の影
    "H1": "#232C55",
    "H2": "#3A477C",
    "H3": "#5C6CA6",
    "GY": "#8FA3B8",
    "GD": "#56657E",
    "S0": "#3A2A66",  # 夕空
    "S1": "#7A4A8C",
    "S2": "#D9668A",
    "S3": "#FF9A6B",
    "S4": "#FFC77A",
    "D0": "#8FD8F0",  # 昼の空
    "D1": "#C9F0F4",
    "NV": "#27306B",  # のれんの藍
    "TL": "#3B4A6B",  # 瓦
    "BK": "#000000",
}
C = {k: hexc(v) for k, v in PAL.items()}


def _key(a):
    a = a.astype(np.uint32)
    return (a[..., 0] << 16) | (a[..., 1] << 8) | a[..., 2]


class Cv:
    def __init__(self, w, h, bg=(0, 0, 0)):
        self.w, self.h = w, h
        self.a = np.empty((h, w, 3), np.uint8)
        self.a[:] = bg

    # --- 点・線・面 ---
    def p(self, x, y, c):
        x = int(x); y = int(y)
        if 0 <= x < self.w and 0 <= y < self.h:
            self.a[y, x] = c

    def get(self, x, y):
        if 0 <= x < self.w and 0 <= y < self.h:
            return tuple(int(v) for v in self.a[y, x])
        return None

    def rect(self, x, y, w, h, c):
        x0, y0 = max(0, int(x)), max(0, int(y))
        x1, y1 = min(self.w, int(x + w)), min(self.h, int(y + h))
        if x1 > x0 and y1 > y0:
            self.a[y0:y1, x0:x1] = c

    def box(self, x, y, w, h, c):
        self.rect(x, y, w, 1, c); self.rect(x, y + h - 1, w, 1, c)
        self.rect(x, y, 1, h, c); self.rect(x + w - 1, y, 1, h, c)

    def hl(self, x0, x1, y, c):
        if x1 < x0: x0, x1 = x1, x0
        self.rect(x0, y, x1 - x0 + 1, 1, c)

    def vl(self, x, y0, y1, c):
        if y1 < y0: y0, y1 = y1, y0
        self.rect(x, y0, 1, y1 - y0 + 1, c)

    def line(self, x0, y0, x1, y1, c):
        x0, y0, x1, y1 = int(x0), int(y0), int(x1), int(y1)
        dx, dy = abs(x1 - x0), -abs(y1 - y0)
        sx = 1 if x0 < x1 else -1
        sy = 1 if y0 < y1 else -1
        err = dx + dy
        while True:
            self.p(x0, y0, c)
            if x0 == x1 and y0 == y1:
                break
            e2 = 2 * err
            if e2 >= dy:
                err += dy; x0 += sx
            if e2 <= dx:
                err += dx; y0 += sy

    def path(self, pts, c):
        for (a, b) in zip(pts[:-1], pts[1:]):
            self.line(a[0], a[1], b[0], b[1], c)

    def grid(self):
        return np.mgrid[0:self.h, 0:self.w]

    def disc_mask(self, cx, cy, r):
        yy, xx = self.grid()
        return (xx - cx) ** 2 + (yy - cy) ** 2 <= r * r + r * 0.6

    def ell_mask(self, cx, cy, rx, ry):
        yy, xx = self.grid()
        return ((xx - cx) / (rx + 0.3)) ** 2 + ((yy - cy) / (ry + 0.3)) ** 2 <= 1.0

    def disc(self, cx, cy, r, c):
        self.a[self.disc_mask(cx, cy, r)] = c

    def ell(self, cx, cy, rx, ry, c):
        self.a[self.ell_mask(cx, cy, rx, ry)] = c

    def ring_mask(self, cx, cy, r):
        m = self.disc_mask(cx, cy, r)
        inner = np.zeros_like(m)
        inner[1:-1, 1:-1] = m[1:-1, 1:-1] & m[:-2, 1:-1] & m[2:, 1:-1] & m[1:-1, :-2] & m[1:-1, 2:]
        return m & ~inner

    def ring(self, cx, cy, r, c):
        self.a[self.ring_mask(cx, cy, r)] = c

    def poly_mask(self, pts):
        from PIL import ImageDraw
        im = Image.new("1", (self.w, self.h), 0)
        ImageDraw.Draw(im).polygon([(int(x), int(y)) for x, y in pts], fill=1, outline=1)
        return np.array(im, dtype=bool)

    def poly(self, pts, c):
        self.a[self.poly_mask(pts)] = c

    def fill(self, mask, c):
        self.a[mask] = c

    # --- スプライト ---
    def blit(self, s, x, y, flip=False, vflip=False):
        if flip: s = s[:, ::-1]
        if vflip: s = s[::-1]
        h, w = s.shape[:2]
        x = int(x); y = int(y)
        x0, y0 = max(0, x), max(0, y)
        x1, y1 = min(self.w, x + w), min(self.h, y + h)
        if x1 <= x0 or y1 <= y0:
            return
        sub = s[y0 - y:y1 - y, x0 - x:x1 - x]
        m = sub[..., 3] > 0
        self.a[y0:y1, x0:x1][m] = sub[..., :3][m]

    # --- ディザ ---
    def bayer(self, ox=0, oy=0):
        yy, xx = self.grid()
        return BAYER4[(yy + oy) % 4, (xx + ox) % 4]

    def ramp(self, v, ramp, mask=None, hard=2.0):
        """v(0..1) を色の並びへ。段の境だけ Bayer で混ぜる（hard が大きいほど帯がくっきり）。"""
        n = len(ramp)
        t = np.clip(v, 0, 1) * (n - 1)
        base = np.floor(t)
        fr = np.clip((t - base - 0.5) * hard + 0.5, 0, 1)
        idx = np.clip(base + (fr > self.bayer()), 0, n - 1).astype(int)
        img = np.array(ramp, np.uint8)[idx]
        if mask is None:
            self.a[:] = img
        else:
            self.a[mask] = img[mask]

    def lift(self, v, ramp, mask=None, hard=1.6):
        """光の当たり: ramp に載っている色の画素だけ、v(段数) ぶん明るい色へずらす。
        （パレットの差し替えによる光。半透明の重ね合わせは使わない）"""
        n = len(ramp)
        keys = _key(np.array(ramp, np.uint8))
        cur = _key(self.a)
        idx = np.full(cur.shape, -1, int)
        for i, k in enumerate(keys):
            idx[cur == k] = i
        base = np.floor(v)
        fr = np.clip((v - base - 0.5) * hard + 0.5, 0, 1)
        add = (base + (fr > self.bayer())).astype(int)
        ok = (idx >= 0) & (add != 0)
        if mask is not None:
            ok &= mask
        ni = np.clip(idx + add, 0, n - 1)
        self.a[ok] = np.array(ramp, np.uint8)[ni][ok]

    def stipple(self, mask, c, level, ox=0, oy=0):
        """mask の中を level(0..1) の濃さで c の点描にする。"""
        m = mask & (self.bayer(ox, oy) < level)
        self.a[m] = c

    # --- 文字 ---
    def text(self, x, y, s, c, shadow=None, sp=1):
        for ch in s.upper():
            g = FONT.get(ch)
            if g is None:
                x += 4; continue
            w = len(g[0])
            for j, row in enumerate(g):
                for i, v in enumerate(row):
                    if v == "#":
                        if shadow is not None:
                            self.p(x + i + 1, y + j + 1, shadow)
            for j, row in enumerate(g):
                for i, v in enumerate(row):
                    if v == "#":
                        self.p(x + i, y + j, c)
            x += w + sp
        return x

    def remap(self, mapping):
        """場面の色数を絞る: 近い色を 1 つへまとめる（名前→名前）。"""
        k = _key(self.a)
        for a, b in mapping.items():
            self.a[k == _key(np.array(C[a], np.uint8))] = C[b]

    # --- 出力 ---
    def ncolors(self):
        return len(np.unique(_key(self.a)))

    def colors(self):
        ks = np.unique(_key(self.a))
        return ["#%06X" % k for k in ks]

    def image(self, scale=1):
        im = Image.fromarray(self.a, "RGB")
        if scale != 1:
            im = im.resize((self.w * scale, self.h * scale), Image.NEAREST)
        return im

    def save(self, name, scale=4, native=True):
        os.makedirs(OUT, exist_ok=True)
        if native:
            self.image(1).save(os.path.join(OUT, name + ".png"))
        self.image(scale).save(os.path.join(OUT, "%s@%dx.png" % (name, scale)))
        print("%-28s %dx%d  colors=%d" % (name, self.w, self.h, self.ncolors()))


def text_w(s, sp=1):
    return sum(len(FONT[ch][0]) + sp if ch in FONT else 4 for ch in s.upper()) - sp


def spr(text, pal):
    """文字の絵からスプライト（RGBA）を作る。'.' は透明。"""
    rows = [r for r in text.strip("\n").split("\n")]
    w = max(len(r) for r in rows)
    a = np.zeros((len(rows), w, 4), np.uint8)
    for j, r in enumerate(rows):
        for i, ch in enumerate(r):
            if ch in ". ":
                continue
            col = pal[ch]
            if isinstance(col, str):
                col = C[col] if col in C else hexc(col)
            a[j, i, :3] = col
            a[j, i, 3] = 255
    return a


def silhouette(s, c):
    o = s.copy()
    o[..., :3][s[..., 3] > 0] = c
    return o


def recolor(s, mapping):
    o = s.copy()
    k = _key(s[..., :3])
    for a, b in mapping.items():
        m = (k == _key(np.array(C[a], np.uint8))) & (s[..., 3] > 0)
        o[..., :3][m] = C[b]
    return o


def _font():
    raw = {
        "A": ".#. #.# ### #.# #.#", "B": "##. #.# ##. #.# ##.", "C": ".## #.. #.. #.. .##",
        "D": "##. #.# #.# #.# ##.", "E": "### #.. ##. #.. ###", "F": "### #.. ##. #.. #..",
        "G": ".## #.. #.# #.# .##", "H": "#.# #.# ### #.# #.#", "I": "### .#. .#. .#. ###",
        "J": "..# ..# ..# #.# .#.", "K": "#.# #.# ##. #.# #.#", "L": "#.. #.. #.. #.. ###",
        "M": "#...# ##.## #.#.# #...# #...#", "N": "#..# ##.# #.## #..# #..#", "O": ".#. #.# #.# #.# .#.",
        "P": "##. #.# ##. #.. #..", "Q": ".#. #.# #.# ### .##", "R": "##. #.# ##. #.# #.#",
        "S": ".## #.. .#. ..# ##.", "T": "### .#. .#. .#. .#.", "U": "#.# #.# #.# #.# ###",
        "V": "#.# #.# #.# #.# .#.", "W": "#...# #...# #.#.# ##.## #...#", "X": "#.# #.# .#. #.# #.#",
        "Y": "#.# #.# .#. .#. .#.", "Z": "### ..# .#. #.. ###",
        "0": "### #.# #.# #.# ###", "1": ".#. ##. .#. .#. ###", "2": "##. ..# .#. #.. ###",
        "3": "##. ..# .#. ..# ##.", "4": "#.# #.# ### ..# ..#", "5": "### #.. ##. ..# ##.",
        "6": ".## #.. ### #.# ###", "7": "### ..# .#. .#. .#.", "8": "### #.# ### #.# ###",
        "9": "### #.# ### ..# ##.", "/": "..# ..# .#. #.. #..", "-": "... ... ### ... ...",
        ".": ". . . . #", ":": ". # . # .", "+": "... .#. ### .#. ...", "?": "##. ..# .#. ... .#.",
        "!": "# # # . #", "x": "... #.# .#. #.# ...", "%": "#.# ..# .#. #.. #.#", "(": ".# #. #. #. .#",
        ")": "#. .# .# .# #.", "'": "# # . . .", ",": ". . . # #", "=": "... ### ... ### ...",
        "^": ".#. #.# ... ... ...", ">": "#.. .#. ..# .#. #..", "<": "..# .#. #.. .#. ..#",
        "*": "... #.# .#. #.# ...",
    }
    return {k: v.split(" ") for k, v in raw.items()}


FONT = _font()
