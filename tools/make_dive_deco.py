#!/usr/bin/env python3
"""潜水の飾りの小さな絵（床・天井に置く珊瑚・海藻・貝・骨・残骸・結晶・光る苔・星船の破片と、遠景の影）。
1 ドットずつコードで描く（ART.md: 平らな色面・光は左上・植物は輪郭なし・機械と生き物は濃紺の輪郭）。
出力: assets/v2/deco/<名前>_<コマ>.png と deco.json（名前・原点・コマ数・1 コマの ms）。pack へは tools/gen_pack_json.py が spr_deco.cds として入れる。
置き場所と層ごとの組み合わせは src/dive3_view.h の kDeco（名前で引く）。使い方: python tools/make_dive_deco.py [見本の PNG]"""
import json, math, pathlib, sys
import numpy as np
from PIL import Image
ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = ROOT / 'assets/v2/deco'
def hexc(s): return (int(s[1:3], 16), int(s[3:5], 16), int(s[5:7], 16))
C = {k: hexc(v) for k, v in dict(
    K0='#050A1A', K1='#0B1732', B1='#12264F', B2='#17407A', B3='#236CA0', B4='#2C97BC', C1='#38C9CB', C2='#81F5DB', WH='#F2FFF4',
    P0='#241A4A', P1='#4A349A', P2='#8A6BE8', P3='#C4B0FF', H0='#141A36', H1='#232C55', H2='#3A477C', H3='#5C6CA6',
    TL='#3B4A6B', GD='#56657E', GY='#8FA3B8', WK='#5E3229', WD='#A86142', WL='#D48C5A', LT='#FFD181', CR='#FFF1C9',
    WA='#FF685C', RD='#B8344A', PK='#F7A4A0', OR='#F08A3C', AL='#70B96A', AD='#2F6B58', SD='#D2B780', SS='#9C8660', BN='#E9D5AA').items()}
class Cv:
    def __init__(self, w, h): self.w, self.h = w, h; self.a = np.zeros((h, w, 4), np.uint8)
    def p(self, x, y, c):
        x, y = int(x), int(y)
        if 0 <= x < self.w and 0 <= y < self.h: self.a[y, x] = (*c, 255)
    def get(self, x, y): return self.a[y, x, 3] > 0 if 0 <= x < self.w and 0 <= y < self.h else False
    def rect(self, x, y, w, h, c):
        for yy in range(y, y + h):
            for xx in range(x, x + w): self.p(xx, yy, c)
    def hl(self, x0, x1, y, c):
        for x in range(min(x0, x1), max(x0, x1) + 1): self.p(x, y, c)
    def vl(self, x, y0, y1, c):
        for y in range(min(y0, y1), max(y0, y1) + 1): self.p(x, y, c)
    def line(self, x0, y0, x1, y1, c):
        n = int(max(abs(x1 - x0), abs(y1 - y0), 1))
        for i in range(n + 1): self.p(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), c)
    def ell(self, cx, cy, rx, ry, c):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x - cx) / max(rx, .5)) ** 2 + ((y - cy) / max(ry, .5)) ** 2 <= 1.0: self.p(x, y, c)
    def outline(self, c):
        m = self.a[..., 3] > 0; o = np.zeros_like(m)
        o[1:] |= m[:-1]; o[:-1] |= m[1:]; o[:, 1:] |= m[:, :-1]; o[:, :-1] |= m[:, 1:]
        o &= ~m; self.a[o] = (*c, 255)
    def image(self): return Image.fromarray(self.a, 'RGBA')
SPR = {}   # 名前 -> {'frames':[Cv], 'origin':[x,y], 'ms':int}
def add(name, frames, origin, ms=1000): SPR[name] = {'frames': frames, 'origin': origin, 'ms': ms}
def rng(seed): return np.random.RandomState(seed)
# ================= 浅場 =================
def coral_branch(col_hi, col, col_lo, seed, w=22, h=22):
    """枝珊瑚: 太い幹から 2px の枝が左右へ段々に伸び、先は丸い明るい点"""
    cv = Cv(w, h); r = rng(seed)
    def br(x, y, L, dx, depth):
        for i in range(L):
            cv.p(x, y, col_hi if dx <= 0 else col); cv.p(x + 1, y, col if dx <= 0 else col_lo)
            y -= 1
            if dx and i % 2 == 1: x += dx
            if not (1 <= x < w - 2 and y > 1): break
        cv.rect(x - (0 if dx >= 0 else 0), y, 2, 1, col_hi); cv.p(x, y - 1, col_hi) if depth == 0 else None
        if depth > 0 and y > 4:
            L2 = max(3, L - r.randint(0, 2))
            br(x - 1, y, L2, -1, depth - 1); br(x + 1, y, L2 - r.randint(0, 2), 1, depth - 1)
            if depth > 1: br(x, y, L2, 0, 0)
    cx = w // 2 - 1
    cv.rect(cx - 1, h - 5, 4, 5, col); cv.vl(cx - 1, h - 5, h - 1, col_hi); cv.vl(cx + 2, h - 5, h - 1, col_lo)
    br(cx - 2, h - 5, 5, -1, 2); br(cx + 2, h - 5, 4, 1, 2); br(cx, h - 5, 6, 0, 1)
    return cv
def coral_fan(seed):
    cv = Cv(24, 20); cx, by = 12, 19
    for y in range(20):
        for x in range(24):
            dx, dy = x - cx, by - y; d = math.hypot(dx, dy * 1.15)
            if dy >= 2 and d <= 17 and abs(dx) <= dy * 1.1 + 2:
                ang = math.atan2(dx, dy); rib = int((ang + 1.2) * 9) % 2 == 0; ring = int(d) % 5 == 0
                if rib or ring: cv.p(x, y, C['P2'] if (ring and not rib) else C['P1'] if d < 11 else C['P2'])
                if d > 15.5: cv.p(x, y, C['P3'])
    cv.rect(cx - 1, by - 2, 2, 3, C['P0'])
    return cv
def coral_mound(col_hi, col, col_lo):
    cv = Cv(20, 12)
    for y in range(12):
        for x in range(20):
            if ((x - 9.5) / 9.5) ** 2 + ((y - 11) / 10.5) ** 2 <= 1:
                c = col
                if (x + y * 2) % 5 == 0 or (x * 2 - y) % 7 == 0: c = col_lo     # 脳珊瑚の溝
                if y < 4 and x < 12 and (x + y) % 3: c = col_hi
                if x > 14 or y > 9: c = col_lo if c == col else c
                cv.p(x, y, c)
    return cv
def anemone(frame):
    cv = Cv(16, 14); sway = [-1, 0, 1, 0][frame]
    cv.rect(5, 10, 6, 4, C['RD']); cv.rect(5, 10, 2, 4, C['WA']); cv.hl(5, 10, 13, C['K1'])
    for i, x in enumerate(range(3, 13, 2)):
        L = 6 + (i % 2) * 2; s = sway if i % 2 == 0 else -sway
        for k in range(L):
            xx = x + (s if k > L // 2 else 0) + (1 if k == L - 1 and i > 2 else 0)
            cv.p(xx, 10 - k, C['PK'] if k < L - 1 else C['CR'])
    return cv
def shell():
    cv = Cv(10, 7)
    for y in range(7):
        for x in range(10):
            if ((x - 4.5) / 4.6) ** 2 + ((y - 6) / 6) ** 2 <= 1: cv.p(x, y, C['BN'] if x % 2 == 0 else C['SD'])
    cv.hl(3, 6, 6, C['SS']); cv.p(4, 1, C['WH']); cv.outline(C['K1']); return cv
def starfish():
    cv = Cv(11, 9)
    for (dx, dy) in ((0, -4), (4, -1), (3, 4), (-3, 4), (-4, -1)):
        cv.line(5, 4, 5 + dx, 4 + dy, C['OR']); cv.line(5, 5, 5 + dx, 4 + dy, C['WA'])
    cv.rect(4, 3, 3, 3, C['OR']); cv.p(5, 4, C['LT']); cv.p(5, 1, C['LT']); return cv
def seagrass(frame, col=('AL', 'AD'), n=5, w=16, h=18, seed=3):
    cv = Cv(w, h); r = rng(seed)
    for i in range(n):
        x = 2 + i * (w - 4) // max(1, n - 1); L = r.randint(h // 2, h - 1); ph = r.randint(0, 4)
        for k in range(L):
            s = round(math.sin((frame + ph) * math.pi / 2 + k * .25) * (k / L) * 2.2)
            cv.p(x + s, h - 1 - k, C[col[0]] if (k + i) % 4 < 2 else C[col[1]])
            if k % 5 == 3: cv.p(x + s + (1 if i % 2 else -1), h - 1 - k, C[col[0]])
    return cv
def pebbles(ramp, seed):
    """小石: 丸い石 2〜3 個（上が明るく下が暗い）"""
    cv = Cv(20, 9); r = rng(seed); x = 0
    for k in range(3):
        w = r.randint(5, 8); h = r.randint(4, 7)
        if x + w > 20: break
        for yy in range(h):
            for xx in range(w):
                if ((xx - (w - 1) / 2) / (w / 2)) ** 2 + ((yy - (h - 1)) / h) ** 2 <= 1.05:
                    c = ramp[2] if yy == 0 or (yy == 1 and xx < w // 2) else ramp[0] if yy >= h - 1 or xx >= w - 1 else ramp[1]
                    cv.p(x + xx, 9 - h + yy, c)
        x += w + r.randint(-1, 2)
    return cv
# ================= 中層 =================
def kelp(frame, seed, h=46, w=18):
    cv = Cv(w, h); r = rng(seed)
    for st in range(2):
        x0 = 6 + st * 6; L = h - 2 - st * 9; ph = st * 1.7
        for k in range(L):
            s = round(math.sin(frame * math.pi / 2 + ph + k * .16) * (k / L) * 3.2)
            x = x0 + s; y = h - 1 - k
            cv.p(x, y, C['AD']); cv.p(x + 1, y, C['AL'] if k % 6 < 3 else C['AD'])
            if k % 7 == 3 and k > 4:   # 葉
                d = 1 if (k // 7 + st) % 2 else -1
                for q in range(1, 5): cv.p(x + d * q + (1 if d > 0 else 0), y - (q // 2), C['AL'] if q < 4 else C['C2'] if r.randint(0, 3) == 0 else C['AL'])
                cv.p(x + d * 2 + (1 if d > 0 else 0), y + 1, C['AD'])
    return cv
def sponge():
    cv = Cv(16, 18)
    for (x, hh, wd) in ((1, 10, 4), (6, 16, 5), (11, 8, 4)):
        cv.rect(x, 18 - hh, wd, hh, C['OR']); cv.vl(x, 18 - hh, 17, C['LT']); cv.vl(x + wd - 1, 18 - hh, 17, C['WD'])
        cv.hl(x, x + wd - 1, 18 - hh, C['LT']); cv.hl(x + 1, x + wd - 2, 18 - hh + 1, C['WK'])
        for k in range(18 - hh + 4, 17, 4): cv.p(x + 1 + (k % 2), k, C['WD'])
    return cv
def fishbone():
    cv = Cv(24, 9); c = C['BN']; s = C['SS']
    cv.hl(6, 20, 4, c)
    for x in range(8, 19, 2): L = 3 - abs(x - 12) // 4; cv.vl(x, 4 - L, 4 + L, c); cv.p(x, 4 + L, s)
    cv.rect(1, 2, 5, 5, c); cv.p(1, 2, (0, 0, 0)); cv.a[2, 1] = 0; cv.a[6, 1] = 0; cv.p(3, 3, C['K1']); cv.hl(1, 3, 5, C['K1'])
    cv.line(20, 4, 23, 1, c); cv.line(20, 4, 23, 7, c); cv.hl(2, 5, 6, s)
    return cv
def barrel():
    cv = Cv(18, 15)
    for y in range(3, 15):
        for x in range(2, 16):
            if ((x - 8.5) / 7) ** 2 + ((y - 8.5) / 7.5) ** 4 <= 1: cv.p(x, y, C['WD'] if x < 11 else C['WK'])
    for y in (5, 11): cv.hl(2, 15, y, C['TL']); cv.hl(3, 8, y, C['GY'])
    cv.vl(6, 3, 14, C['WL']); cv.vl(10, 3, 14, C['WK']); cv.rect(11, 7, 3, 3, C['K0']); cv.outline(C['K1'])
    for x in (3, 4, 12): cv.p(x, 2, C['AL'])   # 藻が付く
    return cv
def anchor():
    cv = Cv(18, 22); m, d, l = C['GD'], C['TL'], C['GY']
    cv.rect(8, 3, 2, 15, m); cv.vl(8, 3, 17, l); cv.rect(5, 6, 8, 2, m); cv.hl(5, 12, 6, l)
    for x in range(2, 16):
        y = 18 - abs(x - 8.5) ** 1.5 / 4.2
        cv.p(x, round(y) + 1, m); cv.p(x, round(y) + 2, d)
    cv.rect(1, 14, 2, 3, m); cv.rect(15, 14, 2, 3, d)
    for (x, y) in ((7, 1), (10, 1), (8, 0), (9, 0), (7, 2), (10, 2)): cv.p(x, y, m)
    cv.outline(C['K1']); cv.p(6, 9, C['AD']); cv.p(11, 12, C['AL']); cv.p(12, 13, C['AD'])
    return cv
def amphora():
    cv = Cv(14, 16)
    for y in range(3, 16):
        rx = [2, 2, 3, 5, 6, 6, 6, 6, 5, 5, 4, 3, 2][y - 3]
        for x in range(7 - rx, 7 + rx): cv.p(x, y, C['WL'] if x < 6 else C['WD'] if x < 10 else C['WK'])
    cv.hl(4, 9, 3, C['LT']); cv.hl(2, 11, 8, C['WK']); cv.rect(8, 10, 3, 2, C['K0']); cv.p(9, 12, C['K0'])   # 割れ目
    cv.outline(C['K1']); cv.p(3, 2, C['AL']); cv.p(4, 2, C['AD'])
    return cv
def mussels():
    cv = Cv(18, 8)
    for i, x in enumerate((1, 5, 8, 12, 14)):
        hh = 4 + (i * 3) % 3
        for k in range(hh): cv.hl(x + (k // 3), x + 3 - (k // 3), 7 - k, C['H1'] if k else C['K1'])
        cv.p(x + 1, 8 - hh, C['H3']); cv.p(x + 1, 9 - hh, C['H2'])
    return cv
# ================= 深場 =================
def crystal(cols, seed, w=20, h=28):
    cv = Cv(w, h); r = rng(seed)
    specs = [(w // 2 - 2, h - 1, 5, h - 3), (2, h - 1, 4, h // 2), (w - 7, h - 1, 4, h // 2 + 4), (w // 2 + 3, h - 1, 3, h // 3)]
    for i, (x, by, wd, hh) in enumerate(sorted(specs, key=lambda s: s[3])):
        hi, mid, lo = cols[i % len(cols)]
        for k in range(hh):
            y = by - k; inset = max(0, (k - (hh - wd)) + 1) // 1 if k > hh - wd - 1 else 0   # 先が尖る
            for xx in range(x + inset // 2, x + wd - (inset + 1) // 2):
                cv.p(xx, y, hi if xx == x + inset // 2 else lo if xx == x + wd - (inset + 1) // 2 - 1 and wd > 2 else mid)
        cv.p(x + 1, by - hh + 2, C['WH']);
        for k in range(3, hh - 4, 5): cv.p(x + 1, by - k, C['WH'] if (k // 5) % 2 else hi)
    return cv
def glowshroom(frame):
    cv = Cv(16, 12); pul = frame % 2
    for (x, hh, rr) in ((3, 6, 3), (9, 9, 4), (13, 4, 2)):
        cv.vl(x, 12 - hh, 11, C['B3']);
        for dx in range(-rr, rr + 1):
            top = 12 - hh - (2 if abs(dx) < rr - 1 else 1 if abs(dx) < rr else 0)
            for y in range(top, 12 - hh + 1): cv.p(x + dx, y, C['C2'] if (y == top and pul) else C['C1'] if y < 12 - hh else C['B4'])
        cv.p(x - 1, 12 - hh - 1, C['WH'] if pul else C['C2'])
    return cv
def glowmoss(frame, seed, w=20, h=6, cols=('C1', 'C2', 'B3')):
    cv = Cv(w, h); r = rng(seed)
    for x in range(w):
        t = r.randint(0, 100)
        if t < 62:
            hh = 1 + (t % 3);
            for k in range(hh): cv.p(x, h - 1 - k, C[cols[2]] if k == 0 else C[cols[0]])
            if (x + frame) % 3 == 0: cv.p(x, h - 1 - hh, C[cols[1]])
    return cv
def ribs():
    cv = Cv(30, 20); c, s = C['BN'], C['SS']
    cv.hl(2, 27, 18, c); cv.hl(2, 27, 19, s)
    for i, x in enumerate(range(4, 27, 4)):
        hh = 14 - abs(i - 2.5) * 2.2
        for k in range(int(hh)):
            xx = x + round(math.sin(k / hh * 2.6) * 3) - 1
            cv.p(xx, 17 - k, c);
            if k % 4 == 1: cv.p(xx + 1, 17 - k, s)
    return cv
def vent(frame):
    cv = Cv(16, 26);
    for y in range(12, 26):
        rx = 2 + (y - 12) // 3
        for x in range(8 - rx, 8 + rx): cv.p(x, y, C['H1'] if x < 8 else C['H0'])
        cv.p(8 - rx, y, C['H2'])
    cv.hl(6, 9, 12, C['OR']); cv.hl(7, 8, 13, C['WA'])
    for i in range(4):   # 立ちのぼる熱い水の粒
        y = 10 - ((i * 3 + frame * 2) % 11); x = 7 + round(math.sin(i * 2 + frame) * 2)
        cv.p(x, y, C['GY'] if y > 4 else C['TL']);
        if i % 2: cv.p(x + 1, y, C['TL'])
    return cv
def tubeworm(frame):
    cv = Cv(14, 16)
    for i, (x, hh) in enumerate(((2, 9), (5, 13), (8, 10), (11, 7))):
        cv.vl(x, 16 - hh, 15, C['BN']); cv.vl(x + 1, 16 - hh, 15, C['SS'])
        s = [0, 1, 0, -1][(frame + i) % 4]
        cv.p(x + s, 16 - hh - 1, C['WA']); cv.p(x + 1 + s, 16 - hh - 1, C['RD']); cv.p(x + s, 16 - hh - 2, C['WA']); cv.p(x + 1 + s, 16 - hh - 2, C['PK'])
    return cv
# ================= 星船の域 =================
def hull_shard(seed):
    cv = Cv(26, 18); r = rng(seed)
    pts = [(2, 17), (5, 6), (12, 2), (22, 7), (24, 17)]
    for y in range(18):
        for x in range(26):
            # 多角形の中（左の斜面・右の斜面の下）
            l = 17 - (x - 2) * 11 / 3 if x < 5 else 6 - (x - 5) * 4 / 7 if x < 12 else 2 + (x - 12) * 5 / 10 if x < 22 else 7 + (x - 22) * 5
            if y >= l and 2 <= x <= 24: cv.p(x, y, C['H2'] if x < 12 else C['H1'])
    for x in range(26):
        col = [y for y in range(18) if cv.get(x, y)]
        if col: cv.p(x, col[0], C['H3'])
    cv.line(8, 8, 8, 17, C['H0']); cv.line(16, 6, 16, 17, C['H0']); cv.hl(5, 22, 12, C['H0'])   # 目地
    cv.line(10, 15, 14, 15, C['C1']); cv.line(14, 15, 17, 12, C['C1']); cv.rect(17, 11, 2, 2, C['C2'])   # 回路
    cv.outline(C['K1']); return cv
def conduit(frame):
    cv = Cv(18, 14)
    cv.rect(1, 9, 10, 4, C['H2']); cv.hl(1, 10, 9, C['H3']); cv.hl(1, 10, 12, C['H0']); cv.vl(4, 9, 12, C['H0']); cv.vl(8, 9, 12, C['H0'])
    cv.rect(11, 10, 2, 2, C['H1']); cv.outline(C['K1'])
    for (dx, dy) in (((2, -2), (4, -1), (3, 1)), ((3, -3), (5, 0), (2, 2), (4, -4)), ((1, -1), (4, 1)))[frame % 3]: cv.p(12 + dx, 10 + dy, C['WH'] if (dx + dy) % 2 else C['C2'])   # 火花
    cv.p(12, 10, C['C2'] if frame % 3 != 2 else C['C1'])
    return cv
def hexnode(frame):
    cv = Cv(16, 10); lv = frame % 3
    for y in range(10):
        for x in range(16):
            dx, dy = abs(x - 7.5), abs(y - 5.5)
            d = max(dy, dx * 0.6 + dy * 0.5)
            if d <= 4.6: cv.p(x, y, C['P0'] if d > 3.4 else C['P1'] if d > 2.2 else C['C1'] if d > 1.0 or lv == 0 else C['WH'])
    cv.outline(C['H3'] if lv == 2 else C['H2']); cv.hl(3, 12, 9, C['K1'])
    return cv
def antenna(frame):
    cv = Cv(10, 30)
    cv.rect(4, 6, 2, 24, C['H2']); cv.vl(4, 6, 29, C['H3']); cv.rect(2, 26, 6, 4, C['H1']); cv.hl(2, 7, 26, C['H3'])
    cv.hl(1, 8, 14, C['H2']); cv.hl(2, 7, 20, C['H2']); cv.outline(C['K1'])
    on = frame % 2
    cv.rect(4, 3, 2, 3, C['C2'] if on else C['B3']);
    if on: cv.p(3, 4, C['C1']); cv.p(6, 4, C['C1']); cv.p(4, 2, C['WH']); cv.p(5, 1, C['C1'])
    return cv
# ================= 天井 =================
def stalactite(ramp, seed, w=12, h=20):
    cv = Cv(w, h); r = rng(seed); x0, x1 = 1, w - 2
    for y in range(h):
        if x1 < x0: break
        for x in range(x0, x1 + 1): cv.p(x, y, ramp[2] if x == x0 else ramp[0] if x == x1 and x1 > x0 else ramp[1])
        if y % 3 == 2: cv.p(x0 + 1, y, ramp[0])   # 横の筋
        step = r.randint(0, 3)
        if y > 1 and step == 0: x0 += 1
        elif y > 1 and step == 1: x1 -= 1
        elif y > h * .6: x0 += 1 if (y % 2) else 0; x1 -= 0 if (y % 2) else 1
    return cv
def hangvine(frame, seed, cols=('AL', 'AD', 'C2'), w=12, h=24):
    cv = Cv(w, h); r = rng(seed)
    for i, x in enumerate((2, 5, 9)):
        L = r.randint(h // 2, h - 1)
        for k in range(L):
            s = round(math.sin(frame * math.pi / 2 + i * 1.3 + k * .22) * (k / L) * 2)
            cv.p(x + s, k, C[cols[0]] if (k + i) % 5 < 3 else C[cols[1]])
            if k % 6 == 4: cv.p(x + s + (1 if i % 2 else -1), k, C[cols[0]])
        cv.p(x + round(math.sin(frame * math.pi / 2 + i * 1.3 + L * .22) * 2), L, C[cols[2]])
    return cv
def glowfringe(frame, seed, col=('C1', 'C2', 'B3'), w=24, h=16):
    """深場の天井から垂れる光る苔の房（鍵絵 03 の青緑と紫の垂れ幕）"""
    cv = Cv(w, h); r = rng(seed)
    cv.hl(0, w - 1, 0, C[col[1]]); cv.hl(0, w - 1, 1, C[col[0]])
    for x in range(w):
        L = r.randint(2, h - 1) if r.randint(0, 3) else 2
        for k in range(2, L): cv.p(x, k, C[col[0]] if k < L * .55 else C[col[2]])
        if (x + frame) % 4 == 0 and L > 4: cv.p(x, L, C[col[1]])
    return cv
def cable(frame):
    cv = Cv(12, 28)
    for k in range(24):
        x = 3 + round(math.sin(k * .21) * 2); cv.p(x, k, C['H2']); cv.p(x + 1, k, C['H0'])
        x2 = 8 - round(math.sin(k * .17 + 1) * 2)
        if k < 17: cv.p(x2, k, C['H1']);
    x = 3 + round(math.sin(24 * .21) * 2)
    cv.rect(x - 1, 24, 4, 3, C['H3']); cv.hl(x - 1, x + 2, 26, C['H0']); cv.p(x, 27, C['C2'] if frame % 2 else C['C1']); cv.p(x + 1, 27, C['C1'] if frame % 2 else C['B3'])
    return cv
# ================= 遠景の影（平らな 2 色。奥の水の色より 1〜2 段暗い） =================
def far_ship():
    cv = Cv(104, 50); a, b = hexc('#143462'), hexc('#102A54')   # 沈んだ船: 傾いた船体・折れた帆柱
    for x in range(8, 98):
        top = 30 + (x - 8) * 6 // 90 + (4 if x < 20 else 0) - (6 if x > 84 else 0); bot = 46 + (x - 8) * 3 // 90
        bot -= max(0, (16 - (x - 8))) // 2 + max(0, (x - 88)) // 1
        for y in range(top, min(50, bot)): cv.p(x, y, a if y < top + 3 else b)
    for (x, h) in ((34, 26), (62, 20)):
        cv.rect(x, 32 - h, 2, h + 2, b); cv.hl(x - 8, x + 9, 32 - h + 5, b); cv.hl(x - 5, x + 6, 32 - h + 12, b)
    cv.line(36, 8, 60, 16, b); cv.line(20, 34, 34, 10, b)
    for x in (30, 44, 58, 72): cv.rect(x, 38 + (x - 8) * 6 // 90 - 3, 3, 2, hexc('#0B1F44'))   # 舷窓
    for x in range(12, 96, 7): cv.p(x, 29 + (x - 8) * 6 // 90 + (4 if x < 20 else 0) - (6 if x > 84 else 0), a)
    return cv
def far_whale(frame):
    cv = Cv(72, 26); a, b = hexc('#16386A'), hexc('#112C58'); t = [0, 1, 2, 1][frame]
    for x in range(4, 56):
        u = (x - 4) / 52; top = 12 - math.sin(u * math.pi) * 7 - u * 2; bot = 14 + math.sin(u * math.pi) ** .7 * 6
        for y in range(round(top), round(bot)): cv.p(x, y, a if y < top + 2 else b)
    for x in range(54, 66): cv.rect(x, 11 - (x - 54) // 3 + t - 1, 1, 4 - (x - 54) // 5, b)
    for k in range(6): cv.hl(64, 66 + k // 2, 6 + t - k // 2, b); cv.hl(64, 66 + k // 2, 12 + t + k // 2 - 1, b)
    for k in range(7): cv.hl(22 + k, 30 + k // 2, 19 + k, b)   # 胸びれ
    cv.p(10, 12, hexc('#0B1F44'))
    return cv
def far_manta(frame):
    cv = Cv(46, 20); a = hexc('#143462'); t = [0, 2, 4, 2][frame]
    for x in range(46):
        d = abs(x - 22)
        if d <= 21:
            yc = 8 + (d * d) // 60 - (t * d) // 22 + t // 2
            th = max(1, 5 - d // 5)
            for y in range(yc, yc + th): cv.p(x, y, a)
    for k in range(10): cv.p(22, 13 + k // 1 if k < 7 else 19, a)
    return cv
def far_starship():
    cv = Cv(120, 64); a, b, c = hexc('#1A2150'), hexc('#141A40'), hexc('#0E1232')   # 星船の肋骨と塔: 弧＋柱＋窓の光
    for x in range(120):
        u = (x - 60) / 60
        top = 62 - math.sqrt(max(0, 1 - u * u)) * 44
        for y in range(round(top), 64):
            cv.p(x, y, a if y < top + 3 else b)
    for x in range(14, 110, 16):   # 肋骨の間を抜く
        u = (x - 60) / 60; top = 62 - math.sqrt(max(0, 1 - u * u)) * 44
        for y in range(round(top) + 8, 64):
            for xx in range(x, x + 9): cv.a[y, xx] = 0
    cv.rect(52, 6, 6, 20, b); cv.rect(54, 0, 2, 8, b); cv.rect(84, 22, 5, 14, b); cv.rect(26, 26, 5, 12, b)
    for x in range(120):
        for y in range(64):
            if cv.get(x, y) and ((x - 60) ** 2 + (y - 62) ** 2) ** .5 < 30: cv.a[y, x] = 0
    for (x, y) in ((54, 10), (54, 16), (86, 26), (27, 30), (40, 24), (70, 23), (100, 40), (12, 46)): cv.rect(x, y, 2, 1, C['C1'])
    for (x, y) in ((55, 2), (62, 20), (20, 38)): cv.p(x, y, C['P2'])
    return cv
def far_ruin(seed):
    cv = Cv(90, 60); a, b = hexc('#121C44'), hexc('#0C1434'); r = rng(seed); x = 2   # 深場: 遠い塔の群れ（鍵絵 03）
    while x < 84:
        w = r.randint(6, 13); h = r.randint(18, 58)
        cv.rect(x, 60 - h, w, h, b); cv.vl(x, 60 - h, 59, a); cv.hl(x, x + w - 1, 60 - h, a)
        if r.randint(0, 2) == 0: cv.rect(x + 2, 60 - h - 4, max(2, w - 5), 4, b)
        for yy in range(60 - h + 5, 58, 7):
            if r.randint(0, 3) == 0: cv.p(x + 2 + r.randint(0, max(1, w - 4)), yy, C['P1'])
        x += w + r.randint(-2, 4)
    return cv
# ================= バイオームの小さな飾り（20 種の見分け用。WORLD_PLAN 3 節） =================
def lamp(frame):
    """沈んだ港町の街灯: 曲がった柱と割れかけの灯り（2 コマでまたたく）"""
    cv = Cv(14, 30); cv.vl(6, 6, 29, C['H2']); cv.vl(7, 6, 29, C['H1']); cv.rect(4, 26, 6, 4, C['H1']); cv.hl(4, 9, 26, C['H2'])
    cv.hl(7, 11, 5, C['H2']); cv.hl(7, 11, 6, C['H1']); cv.rect(9, 7, 5, 4, C['LT'] if frame == 0 else C['CR']); cv.hl(9, 13, 7, C['CR'] if frame == 0 else C['WH']); cv.outline(C['K1']); return cv
def window_wall():
    """沈んだ港町の壁の欠片: 石の壁に窓の穴（枠は木）"""
    cv = Cv(22, 26); r = rng(4)
    for y in range(26):
        for x in range(22):
            top = 3 + (x * 7 % 5)
            if y >= top: cv.p(x, y, C['TL'] if (x + (y // 6) * 3) % 8 else C['GD'])
    for y in range(3, 26, 6): cv.hl(0, 21, y, C['H1'])
    cv.rect(6, 7, 10, 13, C['K0']); cv.hl(5, 16, 6, C['WL']); cv.hl(5, 16, 20, C['WD']); cv.vl(5, 6, 20, C['WL']); cv.vl(16, 6, 20, C['WD']); cv.vl(10, 7, 19, C['WD']); cv.hl(6, 15, 12, C['WD']); cv.p(8, 9, C['B4']); cv.p(13, 16, C['B3'])
    return cv
def hull_ribs():
    """沈没船の船体の肋材: 折れた木の板が斜めに立つ"""
    cv = Cv(28, 22)
    for i, (x, h) in enumerate(((3, 14), (9, 19), (15, 16), (21, 11))):
        for y in range(22 - h, 22):
            cv.p(x, y + (1 if i % 2 else 0), C['WL'] if i % 2 == 0 else C['WD']); cv.p(x + 1, y, C['WD']); cv.p(x + 2, y, C['WK'])
        cv.p(x - 1, 22 - h, C['WD']); cv.p(x + 3, 23 - h, C['WK'])
    cv.hl(2, 24, 17, C['WK']); cv.hl(2, 24, 18, C['WD']); cv.p(6, 17, C['SS']); cv.p(13, 18, C['SS']); cv.p(20, 17, C['SS'])   # 釘と横板
    return cv
def magnet():
    """磁石の岩場の磁石: 赤と鋼のU字（先に白い光）"""
    cv = Cv(16, 17)
    for y in range(17):
        for x in range(16):
            d = math.hypot((x - 7.5) / 6.6, (y - 10.5) / 6.4)
            if (0.52 <= d <= 1.0 and y >= 7) or ((1 <= x <= 4 or 11 <= x <= 14) and 1 <= y <= 7 and (x <= 4 or x >= 11)):
                col = C['WA'] if x < 8 else C['GY']
                if y < 4: col = C['WH'] if (x in (1, 14)) else C['PK'] if x < 8 else C['CR']
                elif x in (1, 11): col = C['RD'] if x < 8 else C['GD']
                cv.p(x, y, col)
    cv.p(2, 0, C['C2']); cv.p(13, 0, C['C2']); cv.p(0, 2, C['C1']); cv.outline(C['K1']); return cv
def pipe_stub():
    """配管の海の管: 立ち上がる太い管と、ハンドル付きの弁"""
    cv = Cv(20, 28)
    cv.rect(6, 6, 8, 22, C['H2']); cv.vl(6, 6, 27, C['H3']); cv.vl(13, 6, 27, C['H1']); cv.vl(7, 6, 27, C['GY']); cv.rect(4, 4, 12, 3, C['H3']); cv.hl(4, 15, 4, C['GY']); cv.hl(4, 15, 6, C['H1'])
    cv.rect(4, 15, 12, 2, C['H3']); cv.hl(4, 15, 16, C['H1']); cv.vl(10, 17, 20, C['H1'])
    cv.ell(10, 10, 4, 1, C['WA']); cv.vl(10, 7, 14, C['RD']); cv.rect(0, 20, 6, 3, C['H2']); cv.hl(0, 5, 20, C['H3'])   # 弁のハンドルと横の枝
    cv.outline(C['K1']); return cv
def pipe_hang():
    """配管の海の天井の管: 垂れ下がる管の先と、つなぎ目"""
    cv = Cv(12, 26)
    cv.rect(2, 0, 8, 20, C['H2']); cv.vl(2, 0, 19, C['H3']); cv.vl(9, 0, 19, C['H1']); cv.vl(3, 0, 19, C['GY']); cv.rect(1, 8, 10, 2, C['H3']); cv.hl(1, 10, 9, C['H1'])
    cv.rect(3, 20, 6, 4, C['H1']); cv.rect(4, 24, 4, 2, C['K0']); cv.p(6, 25, C['C1'])
    cv.outline(C['K1']); return cv
def gear():
    """配管の海・機械の歯車: 床に半分埋まる歯車"""
    cv = Cv(24, 14)
    for y in range(14):
        for x in range(24):
            d = math.hypot(x - 11.5, y - 12.5); ang = math.atan2(y - 12.5, x - 11.5)
            tooth = 11.5 if int((ang + 3.2) * 4 / math.pi * 1.5) % 2 == 0 else 9.5
            if d <= tooth and y <= 13: cv.p(x, y, C['H3'] if (x + y) % 2 == 0 and d > 6 else C['H2'] if x < 12 else C['H1'])
            if d <= 3.2: cv.p(x, y, C['K1'])
    cv.hl(4, 19, 3, C['GY']); cv.outline(C['K0']); return cv
def ice_cluster():
    """冷却材の氷原の氷の柱: 薄い水色の結晶が束になって立つ"""
    cv = Cv(20, 32)
    for (x, hh, wd) in ((2, 14, 3), (6, 24, 4), (11, 31, 4), (16, 17, 3), (9, 18, 3)):
        for y in range(32 - hh, 32):
            k = (32 - y) / hh
            for xx in range(wd):
                if xx > wd * (1 - k * .55): break
                cv.p(x + xx, y, C['WH'] if xx == 0 and y % 5 else C['C2'] if xx < wd - 1 else C['B4'])
        cv.p(x, 31 - hh, C['WH']); cv.p(x + 1, 32 - hh, C['C2'])
    cv.vl(12, 4, 20, C['WH']); cv.p(7, 12, C['WH']); cv.p(8, 13, C['C2'])
    cv.outline(C['B3']); return cv
def icicle():
    """冷却材の氷原の天井の氷柱"""
    cv = Cv(14, 24)
    for (x, hh, wd) in ((1, 14, 3), (5, 24, 4), (10, 12, 3)):
        for y in range(hh):
            k = y / hh
            for xx in range(wd):
                if xx > wd * (1 - k * .8): break
                cv.p(x + xx, y, C['WH'] if xx == 0 and y % 4 else C['C2'] if xx < wd - 1 else C['B4'])
    cv.outline(C['B3']); return cv
def slag(frame):
    """墜落痕の溶けたガラスと金属: 黒いガラス片に赤橙の割れ目が脈打つ"""
    cv = Cv(22, 18); glow = [C['OR'], C['LT'], C['WA']][frame % 3]
    for y in range(18):
        for x in range(22):
            l = 17 - (x - 1) * 12 / 6 if x < 7 else 5 - (x - 7) * 3 / 8 if x < 15 else 2 + (x - 15) * 7 / 6
            if y >= l and 1 <= x <= 20: cv.p(x, y, C['P1'] if x < 11 else C['P0'])
    for x in range(22):
        col = [y for y in range(18) if cv.get(x, y)]
        if col: cv.p(x, col[0], C['P3'])
    cv.line(6, 17, 10, 8, glow); cv.line(10, 8, 15, 12, glow); cv.line(15, 12, 17, 17, C['OR']); cv.p(9, 9, C['CR']); cv.p(14, 11, C['CR'])
    return cv
def chrono(frame):
    """時の淀みの時の輪: 金の輪と針が止まりかけて見える（3 コマで針が少しずつ進む）"""
    cv = Cv(22, 30); cx, cy = 11, 11
    cv.vl(10, 22, 29, C['H2']); cv.vl(11, 22, 29, C['H1']); cv.rect(7, 28, 8, 2, C['H1'])
    for y in range(22):
        for x in range(22):
            d = math.hypot(x - cx + .5, y - cy + .5)
            if 8.6 <= d <= 10.4: cv.p(x, y, C['LT'] if (x + y) % 3 else C['CR'])
            elif 7.0 <= d < 8.6: cv.p(x, y, C['P1'])
    for k in range(12):
        a = k * math.pi / 6; cv.p(round(cx - .5 + 6.2 * math.sin(a)), round(cy - .5 - 6.2 * math.cos(a)), C['P3'] if k % 3 == 0 else C['P2'])
    a = frame * 0.5; cv.line(cx, cy, round(cx + 5 * math.sin(a)), round(cy - 5 * math.cos(a)), C['WH']); cv.line(cx, cy, round(cx + 3 * math.sin(a + 2.2)), round(cy - 3 * math.cos(a + 2.2)), C['C2']); cv.p(cx, cy, C['WA'])
    return cv
def core_pillar(frame):
    """星船の核の光の柱: 白青の光が脈打ち、土台に回路"""
    cv = Cv(14, 44)
    for y in range(36):
        w = 3 + (1 if (y + frame * 3) % 9 < 3 else 0)
        for x in range(7 - w, 7 + w): cv.p(x, y, C['WH'] if abs(x - 6.5) < 1.2 else C['C2'] if abs(x - 6.5) < w - 1.2 else C['C1'])
    cv.rect(2, 36, 10, 8, C['H1']); cv.hl(2, 11, 36, C['H3']); cv.rect(4, 38, 6, 3, C['H0']); cv.p(5, 39, C['C2']); cv.p(8, 39, C['P3']); cv.hl(4, 9, 42, C['H2'])
    cv.outline(C['K1']); return cv

# ================= スペシャルダンジョン（include/chaos/dungeon.hpp）。入口・出口の扉・鍵・扉・電源の盤・宝箱・記録の端末・番人。表の決まりは src/dive3_dun.h =================
RUST = [hexc(c) for c in ('#120E16', '#2A2028', '#46363C', '#6B5048', '#8E6A55', '#B98C68')]
def d_ent(frame):
    """入口: 折れた船体の舷に付いた開いたハッチ。上の警告灯が点滅し、縁が青緑に光る（48x56。原点は下の中央）"""
    cv = Cv(48, 56)
    cv.rect(6, 12, 36, 42, C['K1']); cv.rect(8, 14, 32, 38, RUST[1]); cv.rect(10, 16, 28, 34, RUST[0])
    cv.hl(8, 39, 14, RUST[4]); cv.vl(8, 14, 51, RUST[4])   # 枠の左上は明るい
    cv.rect(12, 18, 24, 30, C['K0']); cv.ell(24, 33, 11, 15, C['H0'])   # 暗い口
    for k in range(5): cv.hl(14 + k, 33 - k, 20 + k * 2, C['H1'])
    for y in range(18, 48): cv.p(11, y, C['C1'] if (y + frame * 2) % 6 < 3 else C['B3']); cv.p(36, y, C['C1'] if (y + frame * 2 + 3) % 6 < 3 else C['B3'])   # 縁の光
    cv.rect(21, 4, 6, 8, RUST[2]); cv.hl(21, 26, 4, RUST[4]); on = frame % 2 == 0
    cv.rect(22, 5, 4, 4, C['WA'] if on else C['RD']); 
    if on: cv.p(23, 5, C['CR']); cv.hl(18, 29, 2, C['RD']); cv.hl(16, 31, 1, C['P0']) if False else None
    for x in (10, 36): cv.p(x, 20, C['CR']); cv.p(x, 46, C['CR'])
    cv.outline(C['K1']); return cv
def d_exit(frame):
    """出口の扉（部屋 0 の壁の丸いハッチ。縁が青緑に脈打つ）。44x44・原点は中心"""
    cv = Cv(44, 44); cv.ell(22, 22, 20, 20, C['K1']); cv.ell(22, 22, 18, 18, RUST[2]); cv.ell(22, 22, 14, 14, RUST[1]); cv.ell(22, 22, 11, 11, C['K0'])
    for k in range(12):
        a = k * math.pi / 6; x = 22 + 16 * math.cos(a); y = 22 + 16 * math.sin(a); cv.p(x, y, RUST[5]); cv.p(x + 1, y, RUST[3])
    col = C['C2'] if frame % 2 == 0 else C['C1']
    for k in range(48):
        a = k * math.pi / 24; cv.p(22 + 12.5 * math.cos(a), 22 + 12.5 * math.sin(a), col)
    cv.vl(22, 12, 32, C['H3']); cv.hl(12, 32, 22, C['H3']); cv.ell(22, 22, 3, 3, RUST[4]); cv.p(21, 21, RUST[5])
    cv.outline(C['K1']); return cv
def d_door(kind):
    """閉じた扉の 1 マス（48x48）。kind: k=鍵の扉（錠）・p=電源の扉（赤い灯）・m=ただの扉。縦に並べて使う"""
    cv = Cv(48, 48); cv.rect(0, 0, 48, 48, RUST[2])
    cv.rect(0, 0, 4, 48, RUST[1]); cv.rect(44, 0, 4, 48, RUST[0]); cv.vl(0, 0, 47, RUST[4]); cv.vl(1, 0, 47, RUST[3])
    for y in range(4, 48, 8): cv.hl(5, 42, y, RUST[1]); cv.hl(5, 42, y + 1, RUST[3])   # 横桟
    for y in (4, 12, 20, 28, 36, 44): cv.p(2, y, RUST[5]); cv.p(45, y, RUST[5])
    if kind == 'k':
        cv.rect(15, 14, 18, 20, C['K1']); cv.rect(16, 15, 16, 18, RUST[4]); cv.hl(16, 31, 15, RUST[5])
        cv.ell(24, 14, 6, 7, C['K1']); cv.ell(24, 14, 4, 5, RUST[2]); cv.rect(22, 20, 4, 6, C['K0']); cv.p(23, 19, C['LT'])
        cv.rect(17, 17, 14, 14, C['LT']); cv.hl(17, 30, 17, C['CR']); cv.vl(17, 17, 30, C['CR']); cv.rect(23, 21, 2, 5, C['K1']); cv.ell(24, 22, 2, 2, C['K1'])
    elif kind == 'p':
        cv.rect(14, 10, 20, 28, C['K1']); cv.rect(15, 11, 18, 26, RUST[0]); cv.ell(24, 24, 6, 6, C['RD']); cv.ell(24, 24, 4, 4, C['WA']); cv.p(23, 22, C['CR'])
        cv.hl(15, 32, 34, RUST[4]); cv.p(17, 36, C['C1']); cv.p(20, 36, C['H3'])
    cv.outline(C['K1']); return cv
def d_key(frame):
    cv = Cv(22, 14); cv.ell(5, 7, 4, 4, C['LT']); cv.ell(5, 7, 2, 2, C['K1']); cv.rect(9, 6, 11, 2, C['LT']); cv.rect(16, 8, 2, 4, C['LT']); cv.rect(19, 8, 2, 3, C['LT'])
    cv.hl(2, 8, 4, C['CR']); cv.p(9, 6, C['CR']); cv.hl(9, 20, 6, C['CR']); cv.outline(C['K1'])
    if frame: cv.p(1, 2, C['WH']); cv.p(0, 3, C['WH']); cv.p(2, 3, C['WH']); cv.p(1, 4, C['WH'])
    return cv
def d_switch(on, frame):
    """電源の盤（32x40・原点は下の中央）。on: 緑に点灯して火花"""
    cv = Cv(32, 40); cv.rect(2, 4, 28, 34, C['K1']); cv.rect(3, 5, 26, 32, RUST[2]); cv.hl(3, 28, 5, RUST[4]); cv.vl(3, 5, 36, RUST[4]); cv.rect(5, 8, 22, 12, C['K0'])
    col = (C['C2'], C['C1']) if on else (C['WA'], C['RD'])
    for k in range(4):
        h = 3 + (k * 2 + frame * (2 if on else 0)) % 8 if on else 3; cv.rect(7 + k * 5, 18 - h, 3, h, col[0]); cv.hl(7 + k * 5, 9 + k * 5, 18 - h, col[1])
    cv.rect(10, 24, 12, 10, C['K1']); cv.rect(11, 25, 10, 8, RUST[1]); cv.rect(14 if not on else 14, 26 if not on else 30, 4, 3, C['WH'] if on else C['LT']); cv.vl(16, 25, 32, C['K0'])
    cv.rect(5, 36, 22, 3, RUST[0])
    if on:
        for (x, y) in ((4, 2), (27, 3), (2, 12), (29, 11)): cv.p(x, y, C['C2'] if (x + frame) % 2 else C['WH'])
    cv.outline(C['K1']); return cv
def d_chest(frame):
    """宝箱（36x28・原点は下の中央。金の縁が時々光る）"""
    cv = Cv(36, 28); cv.rect(2, 10, 32, 16, C['WK']); cv.rect(3, 11, 30, 14, C['WD']); cv.hl(3, 32, 11, C['WL']); cv.rect(2, 16, 32, 2, RUST[1])
    cv.ell(18, 10, 16, 8, C['WK']); cv.ell(18, 10, 14, 6, C['WD']); cv.rect(2, 10, 32, 2, C['K1']); cv.hl(8, 28, 6, C['WL'])
    for x in (2, 31): cv.rect(x, 10, 3, 16, C['LT']); cv.vl(x, 10, 25, C['CR'])
    cv.rect(15, 13, 6, 7, C['LT']); cv.rect(17, 15, 2, 3, C['K1']); cv.hl(15, 20, 13, C['CR'])
    if frame: cv.p(6, 4, C['WH']); cv.p(5, 5, C['CR']); cv.p(7, 5, C['CR']); cv.p(6, 6, C['WH']); cv.p(29, 8, C['WH'])
    cv.outline(C['K1']); return cv
def d_note(frame):
    """記録の端末（28x36・原点は下の中央。画面が瞬く）"""
    cv = Cv(28, 36); cv.rect(3, 6, 22, 28, C['K1']); cv.rect(4, 7, 20, 26, RUST[2]); cv.hl(4, 23, 7, RUST[4]); cv.vl(4, 7, 32, RUST[4])
    cv.rect(6, 10, 16, 12, C['K0'])
    for k in range(4):
        L = 14 if (k + frame) % 3 else 9; cv.hl(7, 6 + L, 12 + k * 3, C['C2'] if k % 2 == 0 else C['C1'])
    if frame: cv.hl(7, 21, 21, C['WH'])
    cv.rect(8, 25, 4, 3, C['WA'] if frame else C['RD']); cv.rect(14, 25, 7, 3, RUST[1]); cv.rect(2, 33, 24, 2, RUST[0])
    cv.outline(C['K1']); return cv
def d_guard(frame):
    """番人: 錆びた作業ロボ（44x36・原点は中心。赤い目が点滅する）"""
    cv = Cv(44, 36); cv.ell(22, 18, 17, 11, C['K1']); cv.ell(22, 18, 15, 9, RUST[2]); cv.hl(12, 32, 11, RUST[4]); cv.hl(10, 34, 26, RUST[0])
    for x in (12, 20, 28): cv.p(x, 22, RUST[4]); cv.p(x, 23, RUST[0])
    cv.rect(16, 13, 12, 7, C['K0']); on = frame % 2 == 0
    cv.rect(18, 15, 3, 3, C['WA'] if on else C['RD']); cv.rect(23, 15, 3, 3, C['WA'] if on else C['RD'])
    if on: cv.p(19, 15, C['CR']); cv.p(24, 15, C['CR'])
    cv.vl(22, 5, 9, RUST[4]); cv.rect(20, 3, 5, 3, C['WA'] if not on else C['LT'])   # 上の灯り
    for k, x in enumerate((6, 38)):   # 腕（ブラシ）
        cv.rect(x - 3, 14 + (frame if k else 1 - frame), 6, 12, RUST[3]); cv.rect(x - 3, 26 + (frame if k else 1 - frame), 6, 4, RUST[4]); cv.hl(x - 3, x + 2, 26 + (frame if k else 1 - frame), C['WL'])
    for (x, y) in ((10, 28), (34, 30)): cv.rect(x, y, 4, 3, C['K0']); cv.p(x + 1, y + 1, RUST[4])   # 足の車輪
    cv.outline(C['K1']); return cv

# ================= D2 鳴き洞・D3 旧・海洋研究所（include/chaos/dungeon.hpp）。仕掛け・番人・入口の絵と、洞・研究所の床と天井の飾り =================
LS = [hexc(c) for c in ('#1E1A26', '#3A3340', '#5B5260', '#857B7C', '#B3A994', '#E0DAC4')]   # 洞の石灰岩の段（暗→明）
TB = [C['WK'], C['WD'], C['WL'], hexc('#E8A66A')]                                                # 坑木（影・地・明・縁）
GO = [hexc('#8C5C26'), hexc('#DEA43C'), hexc('#FFDC78')]                                          # 金の鉱脈
LB = [hexc(c) for c in ('#0A1520', '#16293A', '#25465A', '#41707F', '#74A2AC', '#BCD8DA')]        # 研究所の壁・金属の段（暗→明）
def lime_cone(w, h, seed, up=True, ramp=LS):
    """石筍（up）・鍾乳石（not up）: 段々に細る円錐。左が明るく右が暗い・先は 1px。"""
    r = rng(seed); cv = Cv(w, h)
    for y in range(h):
        t = y / max(1, h - 1)   # 0=先 1=根元
        ww = max(1, int(round((w - 1) * (t ** .8)))) if up else max(1, int(round((w - 1) * ((1 - t) ** .8))))
        yy = (y if up else h - 1 - y); ww = max(1, ww if up else ww)
        cx = (w - 1) / 2 + (r.randint(-1, 1) if y % 5 == 0 else 0) * .4
        for x in range(w):
            if abs(x - cx) <= ww / 2:
                k = ramp[4] if x < cx - ww / 4 else ramp[2] if x < cx + ww / 4 else ramp[1]
                cv.p(x, y, k)
    for i in range(1, h - 2, 4): cv.p(int((w - 1) / 2) - 1, i if up else i, ramp[5])
    return cv
def cv_cone(seed, w, h, up): cv = lime_cone(w, h, seed, up); cv.outline(LS[0]); return cv
def cv_boulder(seed):
    r = rng(seed); cv = Cv(22, 15); cv.ell(11, 9, 10, 6, LS[2]); cv.ell(10, 8, 8, 5, LS[3]); cv.ell(9, 7, 5, 3, LS[4])
    for x in range(4, 18): cv.p(x, 13, LS[1])
    for _ in range(5): cv.p(r.randint(4, 17), r.randint(5, 12), LS[1])
    cv.hl(6, 12, 4, LS[5]); cv.outline(LS[0]); return cv
def cv_ore():
    cv = Cv(24, 16); r = rng(5)
    for (cx, cy, rx, ry) in ((7, 11, 6, 4), (15, 10, 7, 5), (11, 7, 5, 4), (19, 13, 4, 3)):
        cv.ell(cx, cy, rx, ry, LS[2]); cv.ell(cx - 1, cy - 1, rx - 2, ry - 2, LS[3])
    for _ in range(14):
        x, y = r.randint(3, 20), r.randint(4, 13)
        if cv.get(x, y): cv.p(x, y, GO[1]); cv.p(x + 1, y, GO[0]) if r.randint(0, 1) else cv.p(x, y - 1, GO[2])
    cv.hl(6, 10, 6, LS[5]); cv.outline(LS[0]); return cv
def cv_cart(broken=True):
    """坑道のトロッコ（床に転がる）。鉄の箱と車輪・金の鉱石の山。"""
    cv = Cv(34, 22)
    cv.rect(3, 6, 28, 12, hexc('#4A3C42')); cv.rect(4, 7, 26, 3, hexc('#6E5C60')); cv.hl(3, 30, 6, LS[4]); cv.rect(3, 16, 28, 2, hexc('#2A2028'))
    for x in (6, 15, 24): cv.vl(x, 7, 15, hexc('#2A2028')); cv.p(x, 8, LS[5])
    for x in range(5, 28, 3): cv.p(x, 5 if x % 2 else 4, GO[1]); cv.p(x + 1, 5, LS[3])
    for x in (8, 24): cv.ell(x, 19, 3, 3, hexc('#2A2028')); cv.ell(x, 19, 2, 2, LS[3]); cv.p(x, 19, LS[1])
    if broken: cv.line(30, 8, 33, 13, hexc('#2A2028'))
    cv.outline(LS[0]); return cv
def cv_lantern(frame):
    cv = Cv(11, 14); cv.rect(2, 3, 7, 9, hexc('#5A3C28')); cv.vl(2, 3, 11, TB[2]); cv.rect(1, 12, 9, 2, hexc('#3A2820')); cv.hl(1, 9, 12, TB[2]); cv.rect(3, 1, 5, 2, TB[1]); cv.hl(4, 6, 0, TB[3])
    lo, hi = (C['OR'], C['LT']) if frame == 0 else (C['LT'], C['CR'])
    cv.rect(3, 5, 5, 6, lo); cv.rect(4, 6, 3, 3, hi); cv.vl(5, 5, 10, hexc('#5A3C28'))
    if frame: cv.p(4, 6, C['WH'])
    cv.outline(C['K1']); return cv
def cv_pick():
    cv = Cv(22, 20); cv.line(4, 18, 15, 3, TB[1]); cv.line(5, 18, 16, 3, TB[0]); cv.line(3, 18, 14, 3, TB[2])
    cv.line(9, 3, 20, 7, hexc('#8E96A8')); cv.line(9, 4, 20, 8, hexc('#585E70')); cv.line(9, 2, 19, 5, LS[5]); cv.line(11, 3, 7, 6, hexc('#8E96A8'))
    cv.line(1, 19, 8, 17, LS[1]); cv.outline(C['K1']); return cv
def cv_timber():
    cv = Cv(30, 12); cv.rect(1, 6, 28, 4, TB[1]); cv.hl(1, 28, 6, TB[3]); cv.hl(1, 28, 9, TB[0]); cv.line(3, 1, 24, 7, TB[1]); cv.line(3, 2, 24, 8, TB[0]); cv.line(3, 0, 24, 6, TB[2])
    for x in (4, 12, 22): cv.p(x, 7, hexc('#C4C4D0'))
    cv.outline(C['K1']); return cv
def cv_rail():
    cv = Cv(40, 8)
    for x in range(2, 38, 8): cv.rect(x, 3, 4, 5, TB[1]); cv.hl(x, x + 3, 3, TB[2]); cv.hl(x, x + 3, 7, TB[0])
    cv.hl(0, 39, 2, hexc('#9AA0B4')); cv.hl(0, 39, 3, hexc('#5A6078')); cv.hl(0, 39, 4, hexc('#2A2D40')); cv.hl(0, 39, 6, hexc('#7A8098')); cv.hl(0, 39, 7, hexc('#2A2D40'))
    for x in range(2, 38, 8): cv.p(x + 1, 2, hexc('#E8EAF4'))
    return cv
def cv_drip(frame):
    """天井の流れ石（細い滴りと、落ちる水滴）。原点は上の中央"""
    cv = Cv(10, 22); r = rng(9)
    for y in range(0, 14):
        w = max(1, 6 - y // 2)
        for x in range(5 - w // 2, 5 + (w + 1) // 2): cv.p(x, y, LS[4] if x == 5 - w // 2 else LS[3] if y < 10 else LS[2])
    cv.p(5, 14, LS[5]); cv.outline(LS[0])
    d = (frame * 5) % 8
    if frame: cv.p(5, 15 + d, hexc('#9AD2F0')); cv.p(5, 16 + d, hexc('#4C8CC0'))
    else: cv.p(5, 15, hexc('#9AD2F0'))
    return cv
def cv_lamp(frame):
    """吊られた坑道の灯り（鎖と鉄の籠。炎が揺れる）。原点は上の中央"""
    cv = Cv(14, 26)
    for y in range(0, 8): cv.p(7, y, hexc('#8E96A8') if y % 2 else hexc('#4A5068'))
    cv.rect(4, 8, 7, 12, hexc('#3A2820')); cv.hl(3, 11, 8, TB[2]); cv.hl(3, 11, 19, TB[0]); cv.vl(4, 8, 19, TB[2]); cv.vl(10, 8, 19, TB[0])
    lo, hi = (C['OR'], C['LT']) if frame == 0 else (C['LT'], C['CR'])
    cv.rect(5, 10, 5, 8, lo); cv.rect(6, 11, 3, 5, hi); cv.p(7, 12, C['WH'])
    if frame: cv.p(7, 9, C['LT'])
    cv.outline(C['K1']); return cv
def cv_rope():
    cv = Cv(10, 28)
    for y in range(0, 24): cv.p(5 + (1 if y % 7 < 3 else 0), y, TB[2] if y % 4 < 2 else TB[1]); cv.p(4 + (1 if y % 7 < 3 else 0), y, TB[1])
    cv.rect(3, 22, 5, 5, TB[1]); cv.hl(3, 7, 22, TB[3]); cv.hl(3, 7, 26, TB[0]); cv.outline(C['K1']); return cv
def cv_roots(frame):
    cv = Cv(18, 24); r = rng(11)
    for s in range(3):
        x0 = 3 + s * 6; L = r.randint(12, 22)
        for k in range(L):
            sx = round(math.sin(frame * math.pi / 2 + s + k * .2) * (k / L) * 1.5)
            cv.p(x0 + sx, k, TB[1] if k % 3 else TB[0]); cv.p(x0 + sx + 1, k, TB[0]) if k < L * .7 else None
    return cv
# ---- 研究所
def lb_tank():
    """割れた水槽（床に残る台座と、割れたガラスの円筒。緑の液がこぼれる）。20x34"""
    cv = Cv(22, 34); cv.rect(2, 28, 18, 5, LB[2]); cv.hl(2, 19, 28, LB[4]); cv.rect(2, 32, 18, 1, LB[0])
    cv.rect(4, 8, 14, 20, hexc('#173C40')); cv.rect(5, 9, 5, 18, hexc('#2E6B62')); cv.vl(6, 9, 26, hexc('#7DC5B0')); cv.vl(16, 9, 26, hexc('#112C30'))
    for (x0, x1) in ((4, 8), (14, 18)):
        for y in range(2, 9): cv.p(x0 + (y % 3), y, LB[4]) if y % 2 == 0 else None
    cv.line(4, 8, 10, 3, LB[5]); cv.line(18, 8, 14, 4, LB[5]); cv.line(8, 12, 13, 18, LB[0]); cv.line(13, 18, 10, 24, LB[0])
    cv.hl(3, 18, 28, hexc('#5CD0A0')); cv.p(8, 32, hexc('#5CD0A0')); cv.p(15, 33, hexc('#2E8A70'))
    cv.outline(C['K1']); return cv
def lb_flask():
    cv = Cv(18, 14); cv.line(5, 4, 2, 12, LB[4]); cv.line(8, 4, 11, 12, LB[3]); cv.hl(2, 11, 12, LB[3]); cv.rect(5, 1, 3, 4, LB[5]); cv.rect(3, 9, 8, 3, hexc('#58C890')); cv.hl(3, 10, 9, hexc('#A0F0C8'))
    cv.rect(13, 4, 3, 8, LB[4]); cv.rect(13, 8, 3, 4, hexc('#E85C4C')); cv.vl(13, 4, 11, LB[5]); cv.outline(C['K1']); return cv
def lb_chair():
    cv = Cv(18, 22); cv.rect(7, 8, 3, 8, LB[2]); cv.rect(2, 3, 12, 5, hexc('#2C4860')); cv.hl(2, 13, 3, hexc('#5C8AAA')); cv.rect(0, 9, 14, 3, hexc('#2C4860')); cv.hl(0, 13, 9, hexc('#5C8AAA'))
    cv.hl(2, 14, 16, LB[3]); cv.rect(7, 16, 3, 1, LB[2])
    for x in (2, 8, 14): cv.p(x, 18, LB[4]); cv.p(x, 19, C['K0'])
    cv.outline(C['K1']); return cv
def lb_desk():
    cv = Cv(30, 22); cv.rect(1, 8, 28, 3, LB[4]); cv.hl(1, 28, 8, LB[5]); cv.rect(2, 11, 26, 10, LB[2]); cv.hl(2, 27, 11, LB[3]); cv.rect(4, 13, 10, 8, LB[1]); cv.rect(16, 13, 10, 8, LB[1]); cv.rect(7, 16, 4, 1, LB[4]); cv.rect(19, 16, 4, 1, LB[4])
    cv.rect(18, 0, 9, 7, C['K0']); cv.rect(19, 1, 7, 5, hexc('#0E2A22')); cv.hl(20, 25, 3, hexc('#58E8A0')); cv.p(21, 2, hexc('#58E8A0')); cv.rect(21, 7, 5, 1, LB[2])
    cv.rect(4, 3, 8, 5, LB[5]); cv.hl(4, 11, 3, C['WH']); cv.hl(5, 10, 5, hexc('#80B0C8')); cv.outline(C['K1']); return cv
def lb_files():
    cv = Cv(18, 16)
    for (x, y, w, h, c) in ((1, 6, 8, 10, hexc('#3F7A8A')), (6, 2, 8, 14, hexc('#D4C070')), (11, 7, 6, 9, hexc('#9A4A4A'))):
        cv.rect(x, y, w, h, c); cv.hl(x, x + w - 1, y, LB[5]); cv.vl(x + w - 1, y, y + h - 1, LB[0]); cv.hl(x + 1, x + w - 3, y + 3, LB[5])
    cv.outline(C['K1']); return cv
def lb_scope():
    cv = Cv(16, 20); cv.rect(2, 16, 12, 3, LB[2]); cv.hl(2, 13, 16, LB[4]); cv.line(9, 15, 9, 5, LB[3]); cv.rect(8, 3, 4, 10, LB[4]); cv.vl(8, 3, 12, LB[5]); cv.rect(4, 9, 3, 6, LB[2]); cv.rect(5, 14, 6, 2, C['K1']); cv.p(10, 2, LB[5])
    cv.outline(C['K1']); return cv
def lb_glass():
    cv = Cv(18, 7)
    for (x, y, h) in ((2, 3, 3), (6, 1, 5), (10, 4, 2), (13, 2, 4)):
        for k in range(h): cv.p(x + k // 2, y + k, LB[5] if k % 2 == 0 else LB[3]); cv.p(x + k // 2 + 1, y + k, LB[4])
    cv.outline(C['K1']); return cv
def lb_crate():
    cv = Cv(22, 16); cv.rect(1, 3, 20, 12, LB[4]); cv.hl(1, 20, 3, LB[5]); cv.hl(1, 20, 14, LB[2]); cv.rect(1, 7, 20, 2, hexc('#2C8A9A')); cv.rect(9, 5, 4, 7, LB[2]); cv.rect(10, 6, 2, 3, C['K0']); cv.rect(2, 0, 4, 3, LB[3]); cv.hl(2, 5, 0, LB[5])
    cv.outline(C['K1']); return cv
def lb_alga():
    cv = Cv(18, 22); r = rng(4); cv.rect(4, 15, 10, 7, LB[2]); cv.hl(4, 13, 15, LB[4]); cv.rect(4, 20, 10, 2, LB[0])
    for s in range(4):
        x0 = 5 + s * 3
        for k in range(r.randint(9, 15)): cv.p(x0 + (1 if (k // 3 + s) % 2 else 0), 14 - k, C['AL'] if k % 3 else C['AD'])
    cv.outline(C['K1']); return cv
def lb_trolley():
    cv = Cv(28, 24); cv.rect(1, 4, 26, 2, LB[4]); cv.hl(1, 26, 4, LB[5]); cv.rect(1, 12, 26, 2, LB[3]); cv.vl(3, 4, 20, LB[3]); cv.vl(24, 4, 20, LB[2]); cv.rect(4, 0, 6, 4, hexc('#58C890')); cv.rect(14, 1, 5, 3, LB[5]); cv.rect(5, 7, 5, 5, LB[1])
    for x in (4, 23): cv.ell(x, 21, 2, 2, C['K0']); cv.p(x, 21, LB[3])
    cv.outline(C['K1']); return cv
def lb_sign():
    cv = Cv(16, 24); cv.vl(8, 12, 23, LB[3]); cv.hl(4, 12, 23, LB[3])
    for y in range(0, 13):
        w = y // 2 + 1
        cv.hl(8 - w, 8 + w, y, C['LT'] if y % 6 != 5 else C['OR'])
    cv.rect(7, 5, 2, 4, C['K0']); cv.p(7, 10, C['K0']); cv.outline(C['K1']); return cv
def lb_light(frame):
    """天井の蛍光灯（割れた管。0 消えている・1 ちらつく）。原点は上の中央"""
    cv = Cv(28, 8); cv.rect(1, 0, 26, 2, LB[3]); cv.hl(1, 26, 0, LB[5]); cv.rect(3, 2, 22, 4, LB[1]); cv.rect(4, 3, 20, 3, hexc('#9CE8E4') if frame else hexc('#2C4048'))
    if frame: cv.hl(5, 22, 3, C['WH'])
    for x in (9, 16): cv.vl(x, 2, 5, LB[0])
    cv.line(20, 5, 25, 7, LB[0]); cv.outline(C['K1']); return cv
def lb_duct():
    cv = Cv(30, 16); cv.rect(2, 2, 26, 11, LB[3]); cv.hl(2, 27, 2, LB[5]); cv.hl(2, 27, 12, LB[0]); cv.vl(2, 2, 12, LB[4])
    for x in (9, 18, 25): cv.vl(x, 2, 12, LB[1]); cv.p(x - 1, 5, LB[5]); cv.p(x - 1, 9, LB[5])
    cv.rect(0, 0, 3, 14, LB[2]); cv.rect(27, 0, 3, 14, LB[2]); cv.line(10, 12, 12, 15, LB[2]); cv.outline(C['K1']); return cv
def lb_drip(frame):
    cv = Cv(8, 22); cv.rect(2, 0, 4, 3, LB[3]); cv.hl(2, 5, 0, LB[5]); cv.rect(3, 3, 2, 2, LB[2])
    d = (frame * 6) % 14
    cv.p(3, 5 + d, hexc('#9AD2F0')); cv.p(3, 6 + d, hexc('#4C8CC0')); cv.outline(C['K1']); return cv
def lb_cabletray(frame):
    cv = Cv(30, 14); cv.hl(0, 29, 0, LB[4]); cv.hl(0, 29, 1, LB[2])
    for x in (4, 12, 21):
        L = 7 + (x * 3) % 5
        for k in range(L): cv.p(x + (k * frame) // 4 % 2, 2 + k, hexc('#202428') if k % 2 else hexc('#383C44'))
    if frame: cv.p(21, 12, C['WH']); cv.p(22, 11, C['C2'])
    return cv
# ---- D2・D3 の入口・出口・扉・鍵・盤・端末・宝箱・番人（表は src/dive3_dun.h。D1 の dn_* と同じ原点の決まり）
def d_ent_cave(frame):
    """洞の口の入口（48x56・原点は下の中央）: 古い採掘の坑木の枠・暗い坑口・吊られた角灯・床の線路"""
    cv = Cv(48, 56); cv.rect(10, 14, 28, 40, C['K0']); cv.rect(12, 16, 24, 38, hexc('#0C0A14'))
    for k in range(6): cv.hl(14 + k, 33 - k, 20 + k * 2, hexc('#171421'))
    for x, w in ((4, 8), (36, 8)):   # 左右の柱（左が明るい）
        cv.rect(x, 12, w, 43, TB[1]); cv.vl(x, 12, 54, TB[3]); cv.vl(x + 1, 12, 54, TB[2]); cv.vl(x + w - 1, 12, 54, TB[0]); cv.vl(x + w - 2, 12, 54, TB[0])
        for y in range(18, 52, 11): cv.hl(x + 2, x + w - 3, y, TB[0]); cv.p(x + 3, y + 2, hexc('#C4C4D0'))
    cv.rect(2, 7, 44, 7, TB[1]); cv.hl(2, 45, 7, TB[3]); cv.hl(2, 45, 8, TB[2]); cv.hl(2, 45, 13, TB[0]); cv.hl(3, 44, 12, TB[0])   # 梁
    cv.line(4, 24, 14, 14, TB[1]); cv.line(4, 25, 14, 15, TB[0]); cv.line(43, 24, 33, 14, TB[1]); cv.line(43, 25, 33, 15, TB[0])   # 斜め材
    cv.rect(12, 2, 24, 5, TB[2]); cv.hl(12, 35, 2, TB[3]); cv.hl(12, 35, 6, TB[0])
    for x in (6, 40): cv.p(x, 9, hexc('#C4C4D0'))
    lo, hi = (C['OR'], C['LT']) if frame == 0 else (C['LT'], C['CR'])
    for y in range(14, 19): cv.p(24, y, hexc('#8E96A8'))
    cv.rect(21, 19, 6, 9, hexc('#3A2820')); cv.hl(20, 27, 19, TB[2]); cv.rect(22, 21, 4, 6, lo); cv.rect(23, 22, 2, 3, hi)
    for y in (53, 54): cv.hl(11, 36, y, hexc('#7A8098'))
    for x in range(13, 36, 7): cv.rect(x, 52, 3, 3, TB[1])
    cv.outline(C['K1']); return cv
def d_ent_lab(frame):
    """沈んだビルの入口（48x56・原点は下の中央）: 割れた自動ドアと「LAB」の看板・赤い非常灯・縁の青緑の灯"""
    cv = Cv(48, 56); cv.rect(4, 12, 40, 43, LB[2]); cv.rect(6, 14, 36, 41, LB[1]); cv.hl(4, 43, 12, LB[4]); cv.vl(4, 12, 54, LB[4]); cv.hl(4, 43, 54, LB[0])
    cv.rect(10, 20, 28, 34, C['K0']); cv.rect(11, 21, 12, 33, hexc('#0A2230')); cv.rect(25, 21, 12, 33, hexc('#0A2230'))
    for y in range(22, 53, 6): cv.line(12, y + 5, 22, y - 1, hexc('#2C6A86')); cv.line(26, y + 5, 36, y - 1, hexc('#2C6A86'))
    cv.vl(24, 21, 53, LB[3]); cv.vl(23, 21, 53, LB[0])
    cv.line(14, 30, 20, 40, hexc('#9AD2E0')); cv.line(20, 40, 17, 48, hexc('#9AD2E0')); cv.line(30, 26, 35, 34, hexc('#9AD2E0'))
    cv.rect(8, 3, 32, 9, LB[0]); cv.hl(8, 39, 3, LB[4]); cv.hl(8, 39, 11, LB[1]); cv.vl(8, 3, 11, LB[4])
    for k, ch in enumerate('LAB'):
        g = {'L': '100100100100111', 'A': '010101111101101', 'B': '110101110101110'}[ch]
        for i, b in enumerate(g):
            if b == '1': cv.p(15 + k * 6 + (i % 3), 4 + (i // 3) + 1, C['C2'] if (frame or k != 1) else LB[3])
    on = frame % 2 == 0
    cv.rect(33, 1, 5, 3, C['WA'] if on else C['RD'])
    if on: cv.hl(31, 39, 0, C['RD'])
    for y in range(22, 52): cv.p(9, y, C['C1'] if (y + frame * 2) % 6 < 3 else C['B3']); cv.p(38, y, C['C1'] if (y + frame * 2 + 3) % 6 < 3 else C['B3'])
    cv.outline(C['K1']); return cv
def d_exit_cave(frame):
    """出口（洞の外の光が差す坑口。坑木の枠とはしご）。44x44・原点は中心"""
    cv = Cv(44, 44); cv.ell(22, 22, 20, 21, C['K1']); cv.ell(22, 22, 18, 19, TB[1]); cv.ell(22, 22, 15, 16, LS[0])
    col = [hexc('#BDE8F8'), hexc('#7CC0E4')] if frame % 2 == 0 else [hexc('#9ED4F0'), hexc('#5AA6D4')]
    cv.ell(22, 22, 12, 13, col[1]); cv.ell(22, 20, 9, 9, col[0]); cv.p(18, 16, C['WH']); cv.p(19, 15, C['WH'])
    for y in range(8, 38, 6): cv.hl(17, 27, y, TB[2]); cv.hl(17, 27, y + 1, TB[0])
    cv.vl(17, 6, 38, TB[3]); cv.vl(27, 6, 38, TB[0]); cv.vl(16, 6, 38, TB[1]); cv.vl(28, 6, 38, TB[1])
    for k in range(10):
        a = k * math.pi / 5; x = 22 + 17 * math.cos(a); y = 22 + 18 * math.sin(a); cv.p(x, y, TB[3])
    cv.outline(C['K1']); return cv
def d_exit_lab(frame):
    """出口（緑の非常口の標識と扉）。44x44・原点は中心"""
    cv = Cv(44, 44); cv.rect(4, 2, 36, 40, C['K1']); cv.rect(5, 3, 34, 38, LB[2]); cv.hl(5, 38, 3, LB[4]); cv.vl(5, 3, 40, LB[4])
    cv.rect(9, 12, 26, 28, C['K0']); cv.rect(10, 13, 24, 26, hexc('#0C2A3A')); cv.vl(22, 13, 38, LB[3])
    g = hexc('#58F0A0') if frame % 2 == 0 else hexc('#2CB878')
    cv.rect(8, 4, 28, 7, hexc('#0A3A28')); cv.hl(8, 35, 4, g); cv.hl(8, 35, 10, g)
    for k, ch in enumerate('EXIT'):
        gl = {'E': '111100110100111', 'X': '101101010101101', 'I': '111010010010111', 'T': '111010010010010'}[ch]
        for i, b in enumerate(gl):
            if b == '1': cv.p(11 + k * 6 + (i % 3), 5 + (i // 3), g)
    cv.line(12, 36, 20, 16, hexc('#1E5C74')); cv.line(25, 36, 31, 18, hexc('#1E5C74'))
    cv.outline(C['K1']); return cv
def d_door_cave_w():
    """崩れた坑木の扉の 1 マス（48x48）: 瓦礫と折れた坑木。縄の輪。"""
    cv = Cv(48, 48); cv.rect(0, 0, 48, 48, LS[2]); cv.rect(0, 0, 5, 48, LS[1]); cv.rect(43, 0, 5, 48, LS[0]); cv.vl(0, 0, 47, LS[4]); cv.vl(1, 0, 47, LS[3])
    r = rng(21)
    for _ in range(14):
        x, y, w, h = r.randint(5, 36), r.randint(0, 42), r.randint(5, 10), r.randint(4, 8)
        cv.rect(x, y, w, h, LS[3] if r.randint(0, 1) else LS[2]); cv.hl(x, x + w - 1, y, LS[4]); cv.hl(x, x + w - 1, y + h - 1, LS[1])
    for k, (y0, y1) in enumerate(((2, 14), (14, 28), (30, 44))):   # 交差した坑木
        cv.line(5, y0, 42, y1, TB[1]); cv.line(5, y0 + 1, 42, y1 + 1, TB[0]); cv.line(5, y0 - 1, 42, y1 - 1, TB[2]); cv.p(8, y0 + 1, hexc('#C4C4D0'))
    cv.ell(24, 24, 4, 4, hexc('#2A2028')); cv.ell(24, 24, 3, 3, hexc('#8E96A8')); cv.ell(24, 24, 1, 1, C['K0'])
    cv.outline(C['K1']); return cv
def d_door_echo(frame):
    """反響の壁の 1 マス（48x48）: ふつうの岩に見える壁。波紋の刻みが、ときどき青く脈打つ"""
    cv = Cv(48, 48); cv.rect(0, 0, 48, 48, LS[2]); cv.rect(0, 0, 5, 48, LS[1]); cv.rect(43, 0, 5, 48, LS[0]); cv.vl(0, 0, 47, LS[4]); cv.vl(1, 0, 47, LS[3])
    r = rng(33)
    for _ in range(10):
        x, y = r.randint(7, 38), r.randint(2, 42); cv.rect(x, y, r.randint(4, 8), 2, LS[3]); cv.hl(x, x + 3, y, LS[4])
    for k, rr in enumerate((4, 8, 12)):
        col = hexc('#7CD0F0') if (frame % 3) == k else hexc('#3C6C8C')
        for a in range(0, 180, 7):
            ang = math.radians(a + 90); cv.p(24 + rr * math.cos(ang) * 1.2, 24 + rr * math.sin(ang), col); cv.p(24 + rr * math.cos(ang + math.pi) * 1.2, 24 + rr * math.sin(ang + math.pi), col)
    cv.ell(24, 24, 1, 1, hexc('#BDE8F8')); cv.outline(C['K1']); return cv
def d_door_card():
    """カードキーの扉の 1 マス（48x48）: 鋼の扉・カードの差し込み口・赤い錠の灯"""
    cv = Cv(48, 48); cv.rect(0, 0, 48, 48, LB[2]); cv.rect(0, 0, 4, 48, LB[1]); cv.rect(44, 0, 4, 48, LB[0]); cv.vl(0, 0, 47, LB[5]); cv.vl(1, 0, 47, LB[4])
    for y in range(4, 48, 12): cv.hl(5, 42, y, LB[1]); cv.hl(5, 42, y + 1, LB[3])
    cv.rect(16, 12, 16, 22, C['K1']); cv.rect(17, 13, 14, 20, LB[0]); cv.rect(19, 16, 10, 4, hexc('#0A3A44')); cv.hl(20, 27, 17, C['C2'])
    cv.rect(21, 23, 6, 2, C['K0']); cv.hl(21, 26, 22, LB[5]); cv.rect(22, 28, 4, 3, C['WA']); cv.p(23, 28, C['CR'])
    for y in (4, 12, 20, 28, 36, 44): cv.p(2, y, LB[5]); cv.p(45, y, LB[5])
    cv.outline(C['K1']); return cv
def d_door_auto():
    """自動扉の 1 マス（48x48）: 中央の合わせ目・電源が切れた赤い灯・下の警戒の縞"""
    cv = Cv(48, 48); cv.rect(0, 0, 48, 48, LB[3]); cv.rect(0, 0, 4, 48, LB[2]); cv.rect(44, 0, 4, 48, LB[1]); cv.vl(0, 0, 47, LB[5]); cv.vl(1, 0, 47, LB[4])
    cv.vl(23, 0, 47, C['K1']); cv.vl(24, 0, 47, C['K1']); cv.vl(22, 0, 47, LB[4]); cv.vl(25, 0, 47, LB[1])
    for y in range(4, 48, 12): cv.hl(5, 21, y, LB[2]); cv.hl(26, 42, y, LB[2])
    cv.rect(18, 8, 4, 3, C['WA']); cv.p(18, 8, C['CR']); cv.rect(27, 8, 4, 3, C['RD'])
    for x in range(5, 42, 6): cv.rect(x, 38, 3, 8, C['LT']); cv.rect(x + 3, 38, 3, 8, C['K1'])
    cv.outline(C['K1']); return cv
def d_card(frame):
    cv = Cv(22, 14); cv.rect(1, 2, 19, 10, C['WH']); cv.hl(1, 19, 2, C['CR']); cv.hl(1, 19, 11, LB[4]); cv.rect(1, 4, 19, 2, hexc('#222836')); cv.rect(14, 7, 5, 4, C['LT']); cv.hl(14, 18, 7, C['CR']); cv.rect(3, 8, 7, 1, LB[3]); cv.rect(3, 10, 5, 1, LB[3])
    cv.ell(3, 0, 1, 1, LB[3]); cv.outline(C['K1'])
    if frame: cv.p(0, 0, C['WH']); cv.p(21, 3, C['WH']); cv.p(20, 12, C['WH'])
    return cv
def d_winch(on, frame):
    """巻き上げ機（32x40・原点は下の中央）: 木の枠・縄の巻き胴・ハンドル。on: 縄がぴんと張り、胴が回る"""
    cv = Cv(32, 40); cv.rect(2, 8, 4, 30, TB[1]); cv.vl(2, 8, 37, TB[3]); cv.rect(26, 8, 4, 30, TB[1]); cv.vl(26, 8, 37, TB[3]); cv.vl(29, 8, 37, TB[0])
    cv.rect(0, 6, 32, 4, TB[2]); cv.hl(0, 31, 6, TB[3]); cv.hl(0, 31, 9, TB[0]); cv.rect(1, 36, 30, 3, TB[0])
    cv.rect(6, 15, 20, 10, hexc('#8E96A8')); cv.hl(6, 25, 15, hexc('#E8EAF4')); cv.hl(6, 25, 24, hexc('#2A2D40'))
    for x in range(7, 25, 3):
        cv.vl(x + (frame if on else 0) % 3, 16, 23, hexc('#B8A070') if x % 2 else TB[1])
    hx = 28 + (2 if frame % 2 else 0) if on else 28
    cv.line(26, 20, hx + 2, 12 if frame % 2 == 0 else 28, TB[2]); cv.ell(hx + 2, 12 if frame % 2 == 0 else 28, 1, 1, TB[3])
    if on:
        cv.vl(16, 26, 35, TB[3]); cv.vl(17, 26, 35, TB[1])
        for (x, y) in ((8, 12), (24, 12)): cv.p(x, y - frame % 3, C['WH'])
    else:
        for k in range(10): cv.p(16 + int(2.5 * math.sin(k * .8)), 26 + k, TB[2]); cv.p(17 + int(2.5 * math.sin(k * .8)), 26 + k, TB[1])
    cv.outline(C['K1']); return cv
def d_generator(on, frame):
    """発電機（32x40・原点は下の中央）: 鋼の箱・タービンの窓・銘板・排気管。on: 緑に灯り、火花とタービンが回る"""
    cv = Cv(32, 40); cv.rect(2, 8, 28, 30, LB[2]); cv.hl(2, 29, 8, LB[5]); cv.vl(2, 8, 37, LB[4]); cv.rect(2, 34, 28, 4, LB[0])
    cv.rect(6, 12, 14, 14, C['K1']); cv.ell(13, 19, 5, 5, hexc('#0A1F28'))
    for k in range(4):
        a = (k * math.pi / 2) + (frame * .8 if on else 0.3); cv.line(13, 19, 13 + 5 * math.cos(a), 19 + 5 * math.sin(a), LB[4] if on else LB[2])
    cv.p(13, 19, C['C2'] if on else LB[1])
    cv.rect(22, 12, 6, 6, C['K0']); cv.rect(23, 13, 4, 4, C['C2'] if on else C['RD']); cv.p(23, 13, C['WH'] if on else C['WA'])
    cv.rect(22, 21, 6, 10, LB[1]); cv.hl(22, 27, 21, LB[4])
    for y in range(22, 31, 3): cv.hl(23, 26, y, LB[3])
    cv.rect(6, 29, 14, 3, LB[1]); cv.hl(7, 18, 30, C['LT'] if on else LB[3])
    cv.rect(4, 2, 4, 6, LB[3]); cv.hl(4, 7, 2, LB[5])
    if on:
        for (x, y) in ((3, 1), (7, 0), (29, 10), (1, 14)): cv.p(x, y, C['C2'] if (x + frame) % 2 else C['WH'])
    cv.outline(C['K1']); return cv
def d_chest_lab(frame):
    """試料の保管庫（36x28・原点は下の中央）: 鋼の箱・青緑の錠"""
    cv = Cv(36, 28); cv.rect(2, 8, 32, 18, LB[2]); cv.hl(2, 33, 8, LB[5]); cv.vl(2, 8, 25, LB[4]); cv.rect(2, 22, 32, 4, LB[0]); cv.rect(2, 8, 32, 3, LB[3])
    cv.rect(3, 4, 30, 5, LB[1]); cv.hl(3, 32, 4, LB[4]); cv.rect(14, 12, 8, 9, C['K1']); cv.rect(15, 13, 6, 7, hexc('#0A3A44')); cv.hl(15, 20, 14, C['C2']); cv.rect(17, 16, 2, 3, C['WH'] if frame else C['C1'])
    for x in (5, 29): cv.rect(x, 12, 3, 10, LB[3]); cv.vl(x, 12, 21, LB[5])
    if frame: cv.p(6, 2, C['WH']); cv.p(5, 3, C['CR']); cv.p(7, 3, C['CR']); cv.p(30, 6, C['WH'])
    cv.outline(C['K1']); return cv
def d_note_cave(frame):
    """採掘者の掲示板（28x36・原点は下の中央）: 坑木の柱・紙きれ・油灯"""
    cv = Cv(28, 36); cv.rect(11, 6, 5, 30, TB[1]); cv.vl(11, 6, 35, TB[3]); cv.vl(15, 6, 35, TB[0]); cv.rect(2, 8, 24, 20, TB[1]); cv.hl(2, 25, 8, TB[3]); cv.hl(2, 25, 27, TB[0]); cv.vl(2, 8, 27, TB[2]); cv.vl(25, 8, 27, TB[0])
    cv.rect(5, 11, 11, 14, hexc('#D8CCA0')); cv.hl(5, 15, 11, C['CR']); cv.hl(6, 14, 14, hexc('#7A6A48')); cv.hl(6, 14, 17, hexc('#7A6A48')); cv.hl(6, 11, 20, hexc('#7A6A48')); cv.rect(18, 12, 6, 8, hexc('#B8A878'))
    cv.hl(19, 22, 14, hexc('#6A5A3C')); cv.hl(19, 22, 17, hexc('#6A5A3C')); cv.p(10, 10, hexc('#C4C4D0')); cv.p(21, 11, hexc('#C4C4D0'))
    cv.rect(21, 2, 5, 5, hexc('#3A2820')); cv.rect(22, 3, 3, 3, C['LT'] if frame else C['OR']); cv.rect(8, 33, 12, 3, TB[0])
    cv.outline(C['K1']); return cv
def d_note_lab(frame):
    """研究記録の端末（28x36・原点は下の中央）: 青緑のコンソール・画面の波形"""
    cv = Cv(28, 36); cv.rect(3, 6, 22, 28, C['K1']); cv.rect(4, 7, 20, 26, LB[2]); cv.hl(4, 23, 7, LB[5]); cv.vl(4, 7, 32, LB[4]); cv.rect(6, 10, 16, 12, C['K0'])
    for k in range(4):
        L = 14 if (k + frame) % 3 else 9; cv.hl(7, 6 + L, 12 + k * 3, C['C2'] if k % 2 == 0 else C['C1'])
    if frame: cv.hl(7, 21, 21, C['WH'])
    cv.rect(8, 25, 4, 3, C['WA'] if frame else C['RD']); cv.rect(14, 25, 7, 3, LB[1]); cv.rect(2, 33, 24, 2, LB[0]); cv.outline(C['K1']); return cv
def d_guard_cart(frame):
    """暴走するトロッコ（46x26・原点は中心）: 錆びた箱・鉱石・回る車輪・先に赤い目のような灯"""
    cv = Cv(46, 26); cv.rect(4, 4, 38, 14, hexc('#4A3C42')); cv.rect(5, 5, 36, 3, hexc('#7A6A70')); cv.hl(4, 41, 4, LS[5]); cv.rect(4, 15, 38, 3, hexc('#2A2028'))
    for x in range(6, 40, 3): cv.p(x, 3 if (x + frame) % 2 else 2, GO[1]); cv.p(x + 1, 3, LS[4])
    for x in (8, 22, 36): cv.vl(x, 6, 14, hexc('#2A2028'))
    for x in (11, 34):
        cv.ell(x, 20, 4, 4, hexc('#2A2028')); cv.ell(x, 20, 3, 3, LS[3])
        a = frame * 1.2; cv.line(x, 20, x + 3 * math.cos(a), 20 + 3 * math.sin(a), LS[0]); cv.p(x, 20, LS[5])
    cv.rect(43, 8, 3, 4, C['WA'] if frame % 2 == 0 else C['RD'])
    cv.outline(C['K1']); return cv
def d_guard_rock(frame):
    """鎖で吊られた揺れる岩（40x48・原点は岩の中心）"""
    cv = Cv(40, 48)
    for y in range(0, 16): cv.p(20 + (1 if y % 2 else 0), y, hexc('#8E96A8') if y % 4 < 2 else hexc('#4A5068')); cv.p(21 + (1 if y % 2 else 0), y, hexc('#4A5068'))
    cv.ell(20, 30, 14, 14, LS[1]); cv.ell(19, 29, 12, 12, LS[2]); cv.ell(17, 27, 8, 8, LS[3]); cv.ell(15, 24, 4, 3, LS[4])
    r = rng(8)
    for _ in range(8): cv.p(r.randint(9, 30), r.randint(20, 42), LS[0])
    cv.line(12, 34, 20, 40, LS[0]); cv.line(20, 40, 26, 34, LS[0]); cv.p(15, 22, LS[5])
    cv.rect(18, 14, 5, 4, hexc('#8E96A8')); cv.hl(18, 22, 14, hexc('#E8EAF4'))
    cv.outline(C['K1']); return cv
def d_guard_catfish(frame):
    """洞の主（目の無い大ナマズ。72x40・原点は中心）: 白っぽい体・大きな口と長いひげ・背の光る斑点"""
    cv = Cv(72, 40); w = frame % 2
    cv.ell(34, 20, 26, 11, hexc('#8C8A9A')); cv.ell(32, 18, 22, 8, hexc('#B0AEC0')); cv.ell(30, 16, 14, 4, hexc('#D2D0E0'))
    cv.ell(10, 21, 10, 8, hexc('#9C9AAC')); cv.rect(1, 22, 8, 3, C['K0']); cv.hl(1, 8, 22, hexc('#4A4858'))
    for k in range(4):
        y0 = 14 + k * 3
        for i in range(24): cv.p(8 - i * .8, y0 + math.sin(i * .5 + frame * 1.3 + k) * 2.5 + i * (0.25 if k < 2 else .45), hexc('#C8C6D8') if i % 3 else hexc('#7A7890'))
    pts = [(46, 10), (38, 8), (54, 12), (30, 9), (62, 16)]
    for (x, y) in pts: cv.p(x, y, C['C2']); cv.p(x + 1, y, C['C1'])
    for i in range(14): cv.p(58 + i, 20 + int(math.sin(i * .5 + w * 2) * (i / 3.5)), hexc('#7A7890')); cv.p(58 + i, 21 + int(math.sin(i * .5 + w * 2) * (i / 3.5)), hexc('#8C8A9A'))
    cv.rect(62, 14 + (3 if w else 0), 8, 5, hexc('#7A7890')); cv.rect(62, 22 - (3 if w else 0), 8, 5, hexc('#7A7890'))
    cv.p(20, 14, hexc('#6A6880')); cv.p(21, 15, hexc('#6A6880'))   # 目の跡（くぼみだけ）
    cv.outline(C['K1']); return cv
def d_guard_specimen(frame, big=True):
    """逃げた実験体（異星の魚。透ける傘と光る芯・触手）。big: 52x44／小: 28x24・原点は中心"""
    W, H = (52, 44) if big else (28, 24); cv = Cv(W, H); s = 1.0 if big else .55; cx = W // 2
    top = int(3 * s)
    for y in range(top, int(24 * s)):
        t = (y - top) / (24 * s - top); ww = int((22 * s) * math.sin(math.pi * (.15 + .85 * t * .95)) + 2)
        for x in range(cx - ww, cx + ww + 1):
            k = hexc('#9B6BE8') if abs(x - cx) < ww * .5 and y > top + 2 else hexc('#6B3BC0') if x > cx else hexc('#B88CFF')
            cv.p(x, y, k)
    cv.ell(cx, int(13 * s), max(2, int(5 * s)), max(2, int(5 * s)), hexc('#58F0A0') if frame % 2 == 0 else hexc('#2CB878')); cv.p(cx - 1, int(12 * s), C['WH'])
    for k in range(5):
        x0 = cx - int(12 * s) + int(k * 6 * s); L = int((14 + (k * 3) % 8) * s)
        for q in range(L): cv.p(x0 + round(math.sin(q * .5 + frame * 1.4 + k) * 2 * s), int(23 * s) + q, hexc('#B88CFF') if q % 3 else hexc('#58F0A0'))
    cv.outline(C['K1']); return cv

# ---- ダンジョンの日本語の札（縁取り付き。潜水の中で使うので deco の外の素材に入れる）。文字は design の B.label（make_screen_assets と同じ）
# ================= 遺棄船「白鳥丸」の船内（src/dive3_ship.h）。手前の飾り sp_*（床）・sc_*（天井）と、奥の壁の影 sb_*（視差で動く・暗い青の 4〜5 段） =================
SB = [hexc(c) for c in ('#090D1A', '#10172C', '#1A2540', '#273556', '#384A70', '#506690')]   # 奥の壁の影の段（暗→明）。手前の船体（錆の茶）より暗く冷たく、壁の地（#111729 前後）より 1 段明るい
SBR = [hexc(c) for c in ('#281C22', '#3E2828', '#58382E')]                                    # 奥の錆
def s_crate(seed):
    """木箱（帯金つき）。seed で刷り込みと傷が変わる"""
    r = rng(seed); cv = Cv(20, 17); cv.rect(1, 2, 18, 14, C['WD']); cv.hl(1, 18, 2, C['WL']); cv.hl(1, 18, 15, C['WK'])
    for y in (6, 11): cv.hl(1, 18, y, C['WK']); cv.hl(2, 10, y + 1, C['WL'])
    for x in (1, 16): cv.rect(x, 2, 3, 14, C['WL']); cv.vl(x + 2, 3, 15, C['WK'])
    cv.line(4, 14, 15, 3, C['WK']); cv.rect(8, 7, 5, 3, RUST[1]); cv.hl(8, 12, 7, RUST[3])
    for _ in range(3): cv.p(r.randint(4, 16), r.randint(4, 14), C['WK'])
    cv.outline(C['K1']); cv.p(3 + seed % 5, 1, C['AL']); cv.p(4 + seed % 5, 1, C['AD']); return cv
def s_crate_open():
    """倒れて口の開いた木箱と、こぼれた缶"""
    cv = Cv(28, 16)
    for y in range(4, 15):
        x0 = 2 + (14 - y) // 4; cv.hl(x0, x0 + 14, y, C['WD'] if y % 4 else C['WK'])
    cv.hl(4, 18, 4, C['WL']); cv.rect(13, 6, 5, 8, C['K0']); cv.vl(12, 5, 14, C['WL']); cv.vl(18, 5, 14, C['WK'])
    cv.line(5, 1, 16, 3, C['WD']); cv.line(5, 2, 16, 4, C['WK'])                     # 外れた蓋
    for (x, y) in ((21, 12), (25, 13)): cv.rect(x, y, 3, 3, C['GY']); cv.hl(x, x + 2, y, C['WH']); cv.p(x + 1, y + 1, C['WA'])   # 缶
    cv.outline(C['K1']); return cv
def s_net():
    """漁網の山と浮き玉"""
    cv = Cv(30, 13)
    for x in range(1, 29):
        top = 12 - int(7 * math.sin((x - 1) / 27 * math.pi) ** .7) - (1 if x % 7 == 3 else 0)
        for y in range(top, 13): cv.p(x, y, C['AD'] if (x + y) % 3 else C['TL'])
        cv.p(x, top, C['AL'] if x % 2 else C['AD'])
    for k in range(0, 28, 4): cv.line(k + 1, 12, k + 6, 6, C['K1'])
    for (x, y, c) in ((7, 6, 'WA'), (15, 4, 'LT'), (22, 7, 'WA')): cv.ell(x, y, 2, 2, C[c]); cv.p(x - 1, y - 1, C['CR'])
    return cv
def s_rope():
    cv = Cv(18, 9); cv.ell(8, 5, 7, 3, C['SS']); cv.ell(8, 4, 7, 3, C['SD']); cv.ell(8, 4, 4, 1.4, C['WK'])
    for x in range(2, 15, 3): cv.p(x, 4 + (1 if x in (2, 14) else 3), C['SS']); cv.p(x, 2, C['BN'])
    cv.hl(14, 17, 7, C['SD']); cv.p(17, 8, C['SS']); cv.outline(C['K1']); return cv
def s_buoy():
    """救命浮き輪（赤と白・壁に立てかけ）"""
    cv = Cv(16, 17); cv.ell(8, 8, 7, 7.5, C['CR']); 
    for y in range(17):
        for x in range(16):
            if cv.get(x, y) and ((x < 5) or (x > 10)) and 5 <= y <= 11: cv.p(x, y, C['WA'])
            if cv.get(x, y) and ((y < 3) or (y > 13)): cv.p(x, y, C['WA'])
    cv.ell(8, 8, 3.2, 3.6, (0, 0, 0)); m = np.zeros((17, 16), bool)
    for y in range(17):
        for x in range(16):
            if ((x - 8) / 3.2) ** 2 + ((y - 8) / 3.6) ** 2 <= 1: m[y, x] = True
    cv.a[m] = 0
    for y in range(9, 16): 
        for x in range(9, 15):
            if cv.get(x, y) and (cv.a[y, x, :3] == np.array(C['CR'])).all(): cv.p(x, y, C['BN'])
            elif cv.get(x, y) and x + y > 22: cv.p(x, y, C['RD'])
    cv.outline(C['K1']); return cv
def s_paper(frame):
    """散らばった書類（2 コマで端がめくれる）"""
    cv = Cv(22, 8)
    for (x, y, w, f) in ((1, 5, 7, 0), (9, 6, 6, 1), (14, 4, 7, 0)):
        up = 1 if (frame + f) % 2 else 0
        cv.rect(x, y - up, w, 2, C['CR']); cv.hl(x, x + w - 1, y + 1 - up, C['BN']); cv.hl(x + 1, x + w - 3, y - up, C['GY'] if f else C['CR']); cv.p(x + w - 1, y - up - (1 if up else 0), C['WH'])
    cv.p(8, 3 - frame, C['CR']); cv.p(9, 3 - frame, C['BN']); return cv
def s_bulb():
    cv = Cv(12, 6); cv.rect(1, 3, 3, 3, C['GD']); cv.hl(1, 3, 3, C['GY']); cv.p(4, 4, C['WH']); cv.p(5, 3, C['C2']); cv.p(6, 5, C['WH']); cv.p(8, 5, C['C2']); cv.p(9, 4, C['GY']); cv.p(11, 5, C['WH']); cv.p(4, 5, C['B4']); return cv
def s_drum(seed):
    """ドラム缶（へこみ・錆。seed 1 は青・2 は赤茶）"""
    a, b, c_ = (C['B3'], C['B2'], C['B4']) if seed == 1 else (RUST[3], RUST[2], RUST[4]); cv = Cv(14, 19)
    cv.rect(1, 1, 12, 17, a); cv.rect(9, 1, 4, 17, b); cv.vl(2, 1, 17, c_); cv.hl(1, 12, 1, c_)
    for y in (6, 12): cv.hl(1, 12, y, b); cv.hl(1, 8, y - 1, c_)
    cv.rect(5, 8, 3, 3, RUST[2] if seed == 1 else C['K1']); cv.p(4, 14, RUST[4]); cv.vl(4, 15, 17, RUST[3]); cv.p(10, 3, C['K0'])
    cv.outline(C['K1']); return cv
def s_tool():
    cv = Cv(18, 7); cv.line(1, 5, 9, 2, C['GY']); cv.line(1, 6, 9, 3, C['GD']); cv.rect(9, 1, 3, 3, C['GY']); cv.p(10, 2, C['K1']); cv.p(0, 6, C['GD'])
    for (x, y) in ((13, 5), (16, 6)): cv.rect(x, y - 1, 2, 2, RUST[4]); cv.p(x, y - 1, RUST[5])
    cv.outline(C['K1']); return cv
def s_chair():
    """倒れた椅子"""
    cv = Cv(22, 14); cv.rect(2, 9, 12, 3, C['WD']); cv.hl(2, 13, 9, C['WL']); cv.rect(2, 3, 3, 8, C['WD']); cv.vl(2, 3, 10, C['WL'])
    cv.line(14, 9, 20, 5, C['GD']); cv.line(14, 11, 20, 12, C['GD']); cv.line(5, 4, 9, 1, C['GD']); cv.rect(6, 10, 6, 1, C['RD'])
    cv.outline(C['K1']); return cv
def s_bottle():
    cv = Cv(12, 9)
    cv.rect(1, 5, 7, 3, C['AD']); cv.hl(1, 7, 5, C['AL']); cv.rect(8, 6, 3, 1, C['AD']); cv.p(11, 6, C['SD'])
    cv.rect(4, 1, 3, 4, C['B3']); cv.vl(4, 1, 4, C['C1']); cv.p(5, 0, C['B3'])
    cv.outline(C['K1']); return cv
def s_chain(frame):
    """天井から下がる鎖と鉤（2 コマでゆれる）"""
    cv = Cv(12, 36)
    for k in range(13):
        x = 5 + round(math.sin(k * .3 + frame * 1.2) * (k / 13) * 1.5); y = k * 2
        if k % 2: cv.rect(x, y, 2, 3, C['GD']); cv.p(x, y, C['GY'])
        else: cv.rect(x - 1, y, 4, 2, C['TL']); cv.hl(x - 1, x + 2, y, C['GD'])
    x = 5 + round(math.sin(13 * .3 + frame * 1.2) * 1.5)
    cv.vl(x, 26, 31, C['GY']); cv.vl(x + 1, 26, 31, C['GD']); cv.hl(x - 3, x, 32, C['GD']); cv.hl(x - 3, x, 33, C['TL']); cv.vl(x - 4, 29, 32, C['GD']); cv.p(x - 4, 28, C['GY'])
    cv.outline(C['K1']); return cv
def s_rusticle(seed):
    """天井の錆のつらら"""
    r = rng(seed); cv = Cv(18, 12)
    for x in range(1, 17):
        L = int(r.randint(1, 4) + (r.randint(3, 8) if x % 4 == seed % 4 else 0))
        for y in range(L): cv.p(x, y, RUST[4] if y == 0 else (176, 104, 62) if y < L - 2 else RUST[3])
        if L > 4: cv.p(x, L, (120, 70, 50))
    return cv
def s_lamp_broken(frame):
    """割れた吊り灯（傘と割れた球・2 コマでゆれる）"""
    cv = Cv(14, 20); sw = frame * 1
    cv.line(6, 0, 6 + sw, 9, C['H2']); x = 6 + sw
    cv.hl(x - 3, x + 3, 10, C['GD']); cv.hl(x - 4, x + 4, 11, C['TL']); cv.hl(x - 5, x + 5, 12, C['TL']); cv.hl(x - 5, x + 5, 13, C['H1']); cv.hl(x - 3, x - 1, 10, C['GY'])
    cv.rect(x - 1, 14, 3, 2, C['GD']); cv.p(x - 1, 16, C['GY']); cv.p(x + 1, 17, C['WH']); cv.p(x, 16, C['B4'])
    cv.outline(C['K1']); return cv
def s_elamp(frame):
    """非常灯（かご付きの赤い灯。0 暗い・1 明るい）。天井付け。原点は上の中央"""
    cv = Cv(14, 12); cv.rect(2, 0, 10, 3, C['TL']); cv.hl(2, 11, 0, C['GD']); cv.hl(2, 11, 2, C['H1'])
    lo, hi = (C['RD'], C['WA']) if frame == 0 else (C['WA'], C['CR'])
    cv.ell(6.5, 6, 3.6, 3.6, lo); cv.ell(6, 5.5, 2, 2, hi)
    if frame: cv.p(5, 4, C['WH']); cv.p(6, 5, C['PK'])
    for x in (3, 7, 10): cv.vl(x, 3, 9, C['H1'] if x != 7 else C['TL'])
    cv.hl(3, 10, 10, C['TL']); cv.hl(4, 9, 11, C['H1']); cv.outline(C['K1']); return cv
def s_lantern(frame):
    """床に転がった非常用の角灯（0 暗い・1 明るい）。原点は下の中央"""
    cv = Cv(11, 14); cv.rect(2, 3, 7, 9, C['TL']); cv.vl(2, 3, 11, C['GD']); cv.rect(1, 12, 9, 2, C['H1']); cv.hl(1, 9, 12, C['GD']); cv.rect(3, 1, 5, 2, C['GD']); cv.hl(4, 6, 0, C['GY'])
    lo, hi = (C['WD'], C['LT']) if frame == 0 else (C['LT'], C['CR'])
    cv.rect(3, 5, 5, 6, lo); cv.rect(4, 6, 3, 3, hi); cv.vl(5, 5, 10, C['TL'])
    if frame: cv.p(4, 6, C['WH'])
    cv.outline(C['K1']); return cv
def s_wires(frame):
    """垂れた配線の束（先で火花が散る）"""
    cv = Cv(20, 26)
    for (x0, L, c) in ((3, 20, 'H2'), (8, 24, 'TL'), (12, 14, 'H2'), (16, 18, 'H1')):
        for k in range(L):
            x = x0 + round(math.sin(k * .25 + x0 + frame * .5) * 1.6); cv.p(x, k, C[c])
            if k == L - 1: cv.p(x, k + 1, C['LT'] if (frame + x0) % 2 else C['WD'])
    if frame % 2: cv.p(8, 25, C['CR']); cv.p(10, 24, C['LT']); cv.p(6, 25, C['LT'])
    return cv
# ---- 奥の壁の影（輪郭なし・暗い青。光は左上）
def b_port():
    """奥の壁の丸窓: 外の暗い海が見える"""
    cv = Cv(24, 24); cv.ell(11.5, 11.5, 11, 11, SB[0]); cv.ell(11.5, 11.5, 10, 10, SB[4]); cv.ell(11, 11, 9, 9, SB[5]); cv.ell(11.5, 11.5, 8, 8, SB[2]); cv.ell(11.5, 11.5, 7, 7, C['B1'])
    for y in range(24):
        for x in range(24):
            if ((x - 11.5) / 7) ** 2 + ((y - 11.5) / 7) ** 2 <= 1:
                cv.p(x, y, C['B2'] if y < 9 and (x + y) % 2 == 0 else C['B1'] if y < 13 else C['K1'])
    cv.p(8, 7, C['B4']); cv.p(9, 7, C['B3']); cv.p(8, 8, C['B3'])
    for k in range(6):
        a = k * math.pi / 3 + .5; cv.p(round(11.5 + 9.4 * math.cos(a)), round(11.5 + 9.4 * math.sin(a)), SB[5] if math.sin(a) < 0 else SB[1])
    return cv
def b_net():
    """吊られた荷の網（菱の目・中に箱と樽の影）"""
    cv = Cv(60, 70)
    for y in range(18):
        cv.p(30 - y * 22 // 18, 0 + y, SB[4]); cv.p(30 + y * 22 // 18, y, SB[3]); cv.p(30, y, SB[4])
    for y in range(18, 68):
        hw = int(26 * math.sin(min(1, (y - 14) / 30) * math.pi / 2) * (1 if y < 56 else (68 - y) / 12 + .0))
        for x in range(30 - hw, 30 + hw + 1):
            cv.p(x, y, SB[2] if x < 30 + hw - 5 else SB[1])
    for (x, y, w, h) in ((14, 36, 15, 13), (31, 30, 14, 12), (26, 46, 17, 12), (10, 50, 13, 10)):   # 中の箱
        cv.rect(x, y, w, h, SB[3]); cv.hl(x, x + w - 1, y, SB[4]); cv.vl(x, y, y + h - 1, SB[4]); cv.hl(x, x + w - 1, y + h - 1, SB[1]); cv.hl(x + 2, x + w - 3, y + h // 2, SB[2])
    cv.ell(40, 52, 6, 7, SB[3]); cv.hl(35, 45, 49, SB[1]); cv.hl(35, 45, 55, SB[1]); cv.vl(37, 46, 58, SB[4])
    for y in range(18, 68):
        for x in range(4, 57):
            if cv.get(x, y) and ((x + y) % 8 == 0 or (x - y) % 8 == 0): cv.p(x, y, SB[4] if (x + y) % 8 == 0 else SB[0])
    return cv
def b_stack():
    """積まれた樽と木箱の影"""
    cv = Cv(84, 50)
    def box(x, y, w, h):
        cv.rect(x, y, w, h, SB[2]); cv.hl(x, x + w - 1, y, SB[4]); cv.vl(x, y, y + h - 1, SB[3]); cv.vl(x + w - 1, y, y + h - 1, SB[1]); cv.hl(x, x + w - 1, y + h - 1, SB[0])
        for yy in range(y + 5, y + h - 2, 6): cv.hl(x + 1, x + w - 2, yy, SB[1])
        cv.line(x + 2, y + h - 3, x + w - 3, y + 2, SB[1])
    def bar(x, y):
        cv.ell(x + 7, y + 10, 7.5, 10, SB[3]); cv.rect(x + 9, y + 2, 5, 17, SB[2]); cv.vl(x + 3, y + 3, y + 17, SB[4])
        for yy in (y + 5, y + 14): cv.hl(x + 1, x + 13, yy, SB[1])
    box(2, 28, 22, 22); box(26, 24, 20, 26); box(8, 10, 20, 18); bar(48, 29); bar(64, 29); bar(56, 9); box(30, 8, 14, 16)
    cv.line(0, 49, 6, 22, SBR[1]); return cv
def b_hook():
    cv = Cv(16, 64)
    for y in range(0, 44, 4): cv.rect(7, y, 2, 3, SB[4]); cv.rect(6, y + 3, 4, 1, SB[3])
    cv.rect(5, 44, 6, 5, SB[4]); cv.hl(5, 10, 44, SB[5]); cv.vl(8, 49, 56, SB[4]); cv.vl(9, 49, 56, SB[2])
    for (x, y) in ((8, 57), (7, 58), (6, 59), (4, 59), (5, 59), (3, 58), (2, 57), (2, 56), (2, 55)): cv.p(x, y, SB[4]); cv.p(x, y + 1, SB[2])
    return cv
def b_engine():
    """機関: 台・6 気筒・弁の蓋・排気の管と煙突・はずみ車・歯車箱。核の鼓動に同調した窓（光はコードで足す）。168x96・原点は下の中央"""
    cv = Cv(168, 96)
    cv.rect(6, 86, 156, 10, SB[1]); cv.hl(6, 161, 86, SB[3]); cv.hl(6, 161, 87, SB[2])                       # 台
    for x in range(12, 160, 12): cv.rect(x, 90, 3, 3, SB[3]); cv.p(x, 90, SB[4])
    cv.rect(34, 50, 110, 36, SB[2]); cv.hl(34, 143, 50, SB[4]); cv.vl(34, 50, 85, SB[3]); cv.rect(138, 51, 6, 35, SB[1])   # 機関の胴
    for i in range(6):   # 気筒
        x = 38 + i * 17
        cv.rect(x, 30, 14, 20, SB[3]); cv.hl(x, x + 13, 30, SB[5]); cv.vl(x, 30, 49, SB[4]); cv.rect(x + 10, 31, 4, 19, SB[2])
        cv.rect(x + 2, 24, 10, 6, SB[4]); cv.hl(x + 2, x + 11, 24, SB[5]); cv.hl(x + 2, x + 11, 29, SB[1])   # 弁の蓋
        cv.rect(x + 5, 20, 4, 4, SB[3]); cv.p(x + 5, 20, SB[5])
        for yy in (36, 42): cv.hl(x + 1, x + 12, yy, SB[1])
        cv.p(x + 3, 46, SB[5]); cv.p(x + 10, 46, SB[1])
        cv.rect(x + 4, 56, 7, 9, SB[1]); cv.hl(x + 4, x + 10, 56, SB[0]); cv.p(x + 5, 64, SB[3])              # 点検の窓
    cv.rect(36, 12, 108, 6, SB[3]); cv.hl(36, 143, 12, SB[5]); cv.hl(36, 143, 17, SB[1])                       # 排気の管
    for i in range(6): cv.rect(42 + i * 17, 18, 5, 3, SB[2]); cv.vl(42 + i * 17, 18, 20, SB[4])
    cv.rect(140, 0, 9, 18, SB[3]); cv.vl(140, 0, 17, SB[5]); cv.vl(147, 0, 17, SB[1]); cv.hl(138, 150, 6, SB[4])   # 煙突へ
    for (cx, cy, r_) in ((20, 66, 19),):   # はずみ車
        cv.ell(cx, cy, r_, r_, SB[1]); cv.ell(cx, cy, r_ - 1, r_ - 1, SB[3]); cv.ell(cx, cy, r_ - 4, r_ - 4, SB[1]); cv.ell(cx, cy, r_ - 5, r_ - 5, SB[2])
        for k in range(6):
            a = k * math.pi / 3 + .3; cv.line(cx, cy, round(cx + (r_ - 5) * math.cos(a)), round(cy + (r_ - 5) * math.sin(a)), SB[4])
        cv.ell(cx, cy, 4, 4, SB[4]); cv.ell(cx - 1, cy - 1, 2, 2, SB[5])
        for k in range(12):
            a = k * math.pi / 6; cv.p(round(cx + (r_ - 2) * math.cos(a)), round(cy + (r_ - 2) * math.sin(a)), SB[5] if math.sin(a) < 0 else SB[2])
    cv.rect(144, 58, 20, 28, SB[3]); cv.hl(144, 163, 58, SB[5]); cv.vl(144, 58, 85, SB[4]); cv.rect(159, 59, 5, 27, SB[2])   # 歯車箱
    cv.ell(153, 72, 6, 6, SB[1]); cv.ell(153, 72, 3, 3, SB[4])
    for y in range(70, 86, 4): cv.hl(40, 136, y, SB[1])                                                          # 胴の放熱の筋
    cv.rect(84, 66, 16, 14, SB[0]); cv.hl(83, 100, 65, SB[4]); cv.vl(83, 65, 80, SB[4]); cv.hl(83, 100, 80, SB[1]); cv.vl(100, 65, 80, SB[1])   # 核に同調した窓（中の光はコード）
    for x in range(86, 99, 4): cv.vl(x, 67, 79, SB[1])
    for (x, y) in ((50, 60), (120, 60), (50, 82), (120, 82)): cv.p(x, y, SB[5])
    for x in range(40, 136, 9): cv.p(x, 52, SB[5]); cv.p(x, 53, SB[1])                                           # 鋲
    cv.line(60, 50, 60, 44, SBR[1]); 
    for (x, y, L) in ((44, 51, 9), (96, 51, 12), (128, 51, 7), (70, 31, 6)):   # 錆の垂れ
        for q in range(L): cv.p(x, y + q, SBR[2] if q < L // 2 else SBR[1])
    return cv
def b_tank():
    """燃料の槽（円筒・帯・梯子・目盛り管）"""
    cv = Cv(48, 80)
    for y in range(4, 76):
        for x in range(4, 44):
            e = 0 if 8 <= y < 72 else (8 - y if y < 8 else y - 71)
            if x < 4 + e or x > 43 - e: continue
            cv.p(x, y, SB[4] if x < 9 else SB[3] if x < 30 else SB[2] if x < 39 else SB[1])
    for y in (16, 40, 62): cv.hl(4, 43, y, SB[1]); cv.hl(4, 30, y + 1, SB[4])
    cv.rect(8, 76, 6, 4, SB[1]); cv.rect(34, 76, 6, 4, SB[1])
    for y in range(8, 74, 5): cv.hl(33, 38, y, SB[0])
    cv.vl(33, 8, 74, SB[0]); cv.vl(38, 8, 74, SB[0])
    cv.vl(14, 22, 36, SB[0]); cv.vl(15, 22, 36, SB[5])
    cv.rect(20, 0, 8, 5, SB[3]); cv.hl(20, 27, 0, SB[5])
    for q in range(10): cv.p(22, 42 + q, SBR[2] if q < 5 else SBR[1])
    return cv
def b_panel():
    """計器の盤（丸い計器 3 つ・つまみ。針と光はコードで足す）。36x28・原点は中心"""
    cv = Cv(36, 28); cv.rect(0, 0, 36, 28, SB[1]); cv.rect(1, 1, 34, 26, SB[3]); cv.hl(1, 34, 1, SB[5]); cv.vl(1, 1, 26, SB[4]); cv.hl(1, 34, 26, SB[1]); cv.vl(34, 1, 26, SB[2])
    for cx in (8, 18, 28): cv.ell(cx, 9, 4.2, 4.2, SB[0]); cv.ell(cx, 9, 3.2, 3.2, SB[1]); cv.p(cx - 3, 6, SB[5])
    for x in range(5, 32, 5): cv.rect(x, 19, 2, 4, SB[1]); cv.p(x, 19, SB[5])
    for (x, y) in ((3, 3), (32, 3), (3, 24), (32, 24)): cv.p(x, y, SB[5])
    return cv
def b_helm():
    """舵輪と羅針儀の台"""
    cv = Cv(48, 60); cx, cy = 24, 20
    cv.rect(19, 34, 10, 24, SB[3]); cv.vl(19, 34, 57, SB[5]); cv.rect(26, 35, 3, 23, SB[2]); cv.rect(15, 56, 18, 4, SB[2]); cv.hl(15, 32, 56, SB[4]); cv.rect(17, 30, 14, 5, SB[4]); cv.hl(17, 30, 30, SB[5])
    for k in range(8):
        a = k * math.pi / 4 + .2; cv.line(cx, cy, round(cx + 19 * math.cos(a)), round(cy + 19 * math.sin(a)), SB[4]); cv.ell(cx + 19 * math.cos(a), cy + 19 * math.sin(a), 1.2, 1.2, SB[5])
    for k in range(96):
        a = k * math.pi / 48
        for r_ in (13, 14, 15): cv.p(round(cx + r_ * math.cos(a)), round(cy + r_ * math.sin(a)), SB[5] if (r_ == 15 and math.sin(a) < -.2) else SB[4] if r_ > 13 else SB[2])
    cv.ell(cx, cy, 4, 4, SB[3]); cv.ell(cx - 1, cy - 1, 2, 2, SB[5]); cv.p(cx, cy, (104, 80, 56))
    return cv
def b_console():
    """艦橋の計器盤（斜めの天板・計器・割れた画面。光はコードで足す）。104x32・原点は下の中央"""
    cv = Cv(104, 32)
    cv.rect(2, 10, 100, 22, SB[2]); cv.hl(2, 101, 10, SB[5]); cv.vl(2, 10, 31, SB[4]); cv.rect(96, 11, 6, 21, SB[1])
    for x in range(2, 102): cv.vl(x, 4 + (0 if 6 < x < 97 else 3), 9, SB[3]) 
    cv.hl(6, 97, 4, SB[5]); cv.hl(2, 101, 20, SB[1])
    for cx in (14, 26, 38): cv.ell(cx, 15, 3.6, 3.6, SB[0]); cv.p(cx - 2, 13, SB[5])
    cv.rect(48, 12, 20, 7, SB[0]); cv.hl(48, 67, 12, SB[4]); cv.line(52, 13, 58, 18, SB[4]); cv.line(58, 13, 55, 16, SB[3])     # 割れた画面
    for x in range(74, 94, 4): cv.rect(x, 13, 2, 3, SB[4]); cv.p(x, 13, SB[5]); cv.p(x, 17, SB[1])
    for x in range(8, 96, 11): cv.rect(x, 23, 7, 7, SB[1]); cv.hl(x, x + 6, 23, SB[3])
    for q in range(8): cv.p(70, 21 + q, SBR[2] if q < 4 else SBR[1])
    return cv
def b_seat():
    """船長の椅子"""
    cv = Cv(24, 38); cv.rect(5, 2, 12, 20, SB[3]); cv.vl(5, 2, 21, SB[5]); cv.hl(5, 16, 2, SB[5]); cv.rect(13, 3, 4, 19, SB[2]); cv.rect(3, 20, 18, 5, SB[4]); cv.hl(3, 20, 20, SB[5]); cv.hl(3, 20, 24, SB[1])
    cv.rect(10, 25, 3, 9, SB[2]); cv.rect(4, 34, 16, 3, SB[2]); cv.hl(4, 19, 34, SB[4]); cv.rect(1, 14, 4, 2, SB[4]); cv.rect(18, 14, 4, 2, SB[2]); return cv
def build_ship():
    def F(name, frames, ms=1000, sink=2): add(name, frames, [frames[0].w // 2, frames[0].h - 1 - sink], ms)
    def Ce(name, frames, ms=1000): add(name, frames, [frames[0].w // 2, 1], ms)
    F('sp_crate', [s_crate(1)]); F('sp_crate_b', [s_crate(4)], sink=1); F('sp_crate_o', [s_crate_open()], sink=1); F('sp_net', [s_net()], sink=1); F('sp_rope', [s_rope()], sink=1); F('sp_buoy', [s_buoy()], sink=1)
    F('sp_paper', [s_paper(i) for i in range(2)], 900, sink=0); F('sp_bulb', [s_bulb()], sink=0); F('sp_drum', [s_drum(1)]); F('sp_drum_r', [s_drum(2)]); F('sp_tool', [s_tool()], sink=0); F('sp_chair', [s_chair()], sink=1); F('sp_bottle', [s_bottle()], sink=0)
    Ce('sc_chain', [s_chain(i) for i in range(2)], 1100); Ce('sc_rust', [s_rusticle(1)]); Ce('sc_rust_b', [s_rusticle(2)]); Ce('sc_lamp_x', [s_lamp_broken(i) for i in range(2)], 1300); Ce('sc_elamp', [s_elamp(i) for i in range(2)], 1000); Ce('sc_wires', [s_wires(i) for i in range(2)], 240); F('sp_lantern', [s_lantern(i) for i in range(2)], 1000, sink=0)
    add('sb_port', [b_port()], [12, 12])
    for name, cv in (('sb_net', b_net()), ('sb_stack', b_stack()), ('sb_engine', b_engine()), ('sb_tank', b_tank()), ('sb_helm', b_helm()), ('sb_console', b_console()), ('sb_seat', b_seat())): add(name, [cv], [cv.w // 2, cv.h - 1])
    add('sb_hook', [b_hook()], [8, 0]); add('sb_panel', [b_panel()], [18, 14])

def build_d23():
    def F(name, frames, ms=1000, sink=2): add(name, frames, [frames[0].w // 2, frames[0].h - 1 - sink], ms)
    def Ce(name, frames, ms=1000): add(name, frames, [frames[0].w // 2, 1], ms)
    TEAL = (C['C2'], C['C1'], C['B3']); PURP = (C['P3'], C['P2'], C['P1'])
    # 鳴き洞（cv_*）
    F('cv_stag0', [cv_cone(1, 12, 22, True)], sink=1); F('cv_stag1', [cv_cone(2, 9, 15, True)], sink=1); F('cv_stag2', [cv_cone(3, 16, 30, True)], sink=1)
    Ce('cv_stal0', [cv_cone(4, 12, 22, False)]); Ce('cv_stal1', [cv_cone(5, 9, 14, False)]); Ce('cv_stal2', [cv_cone(6, 16, 30, False)])
    F('cv_boulder', [cv_boulder(1)], sink=2); F('cv_ore', [cv_ore()], sink=1); F('cv_cart', [cv_cart()], sink=1); F('cv_lantern', [cv_lantern(i) for i in range(2)], 700, sink=0)
    F('cv_pick', [cv_pick()], sink=0); F('cv_timber', [cv_timber()], sink=0); F('cv_rail', [cv_rail()], sink=0); F('cv_barrel', [barrel()], sink=1)
    F('cv_shroom', [glowshroom(i) for i in range(2)], 600); F('cv_crystal', [crystal([TEAL, PURP, TEAL, TEAL], 5, 16, 24)]); F('cv_moss', [glowmoss(i, 4) for i in range(3)], 500, sink=0)
    Ce('cv_drip', [cv_drip(i) for i in range(4)], 260); Ce('cv_lamp', [cv_lamp(i) for i in range(2)], 240); Ce('cv_rope', [cv_rope()]); Ce('cv_roots', [cv_roots(i) for i in range(4)], 320)
    Ce('cv_fringe', [glowfringe(i, 3) for i in range(4)], 450)
    # 旧・海洋研究所（lb_*）
    F('lb_tank', [lb_tank()], sink=1); F('lb_flask', [lb_flask()], sink=0); F('lb_chair', [lb_chair()], sink=1); F('lb_desk', [lb_desk()], sink=1); F('lb_files', [lb_files()], sink=0)
    F('lb_scope', [lb_scope()], sink=1); F('lb_glass', [lb_glass()], sink=0); F('lb_crate', [lb_crate()], sink=1); F('lb_alga', [lb_alga()], sink=1); F('lb_trolley', [lb_trolley()], sink=1); F('lb_sign', [lb_sign()], sink=1)
    Ce('lb_light', [lb_light(i) for i in range(2)], 900); Ce('lb_duct', [lb_duct()]); Ce('lb_drip', [lb_drip(i) for i in range(4)], 300); Ce('lb_cabletray', [lb_cabletray(i) for i in range(2)], 700)
    # 仕掛け・入口・番人
    add('dn_ent1', [d_ent_cave(i) for i in range(2)], [24, 55], 450); add('dn_ent2', [d_ent_lab(i) for i in range(2)], [24, 55], 450)
    add('dn_exit1', [d_exit_cave(i) for i in range(2)], [22, 22], 500); add('dn_exit2', [d_exit_lab(i) for i in range(2)], [22, 22], 500)
    add('dn_door_w', [d_door_cave_w()], [0, 0]); add('dn_door_e', [d_door_echo(i) for i in range(3)], [0, 0], 380); add('dn_door_c', [d_door_card()], [0, 0]); add('dn_door_a', [d_door_auto()], [0, 0])
    add('dn_card', [d_card(i) for i in range(2)], [11, 12], 320)
    add('dn_sw0_1', [d_winch(False, 0)], [16, 38]); add('dn_sw1_1', [d_winch(True, i) for i in range(3)], [16, 38], 160)
    add('dn_sw0_2', [d_generator(False, 0)], [16, 38]); add('dn_sw1_2', [d_generator(True, i) for i in range(3)], [16, 38], 140)
    add('dn_chest2', [d_chest_lab(i) for i in range(2)], [18, 26], 520); add('dn_note1', [d_note_cave(i) for i in range(2)], [14, 34], 380); add('dn_note2', [d_note_lab(i) for i in range(2)], [14, 34], 380)
    add('dn_guard1', [d_guard_cart(i) for i in range(2)], [23, 13], 160); add('dn_guard2', [d_guard_rock(0)], [20, 30]); add('dn_guard3', [d_guard_catfish(i) for i in range(2)], [36, 20], 420)
    add('dn_guard4', [d_guard_specimen(i, True) for i in range(2)], [26, 22], 380); add('dn_guard5', [d_guard_specimen(i, False) for i in range(2)], [14, 12], 300)
# <<D45 BEGIN>>
# ================= D4 星船の格納庫・D5 冬眠区画（dungeon 番号 3・4）。仕掛け・入口・番人・飾り。表と配線は src/dive3_dun.h・kDeco =================
HX = [hexc(c) for c in ('#080C16', '#141B2C', '#222C42', '#34415C', '#4D5D7C', '#7C8FAE')]   # 格納庫のガンメタル（暗→明）
FR = [hexc(c) for c in ('#0E2038', '#1F4264', '#3F7596', '#82BAD2', '#C6E6F2', '#F4FFFF')]   # 霜と氷（暗→明）
CM = [hexc(c) for c in ('#0A1424', '#18283E', '#2A4260', '#476585', '#7499B4', '#B4D4E4')]   # 冬眠区画の冷えた金属（暗→明）
GL = [hexc(c) for c in ('#0B2E26', '#17614A', '#2FA878', '#7CE8B0', '#C8FFE0')]               # 生体ゲル（暗→明）
JL = [hexc(c) for c in ('#12605E', '#2A9C94', '#5CD4C0', '#B8FFF0')]                          # 小さなゼリーの体
OP = [hexc(c) for c in ('#4A2412', '#8A4220', '#C8662C', '#F0A060')]                          # 橙の塗装
TP = [hexc(c) for c in ('#0E3038', '#1C5662', '#2E8494', '#5CC0CC')]                          # 青緑の塗装
def sph(cv, cx, cy, rx, ry, ramp, lx=-.45, ly=-.55):
    """光が左上から当たる球・楕円。段は ramp の長さに分ける"""
    n = len(ramp); L = (lx, ly, .7); ln = math.sqrt(lx * lx + ly * ly + .49)
    for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
        for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
            dx = (x - cx) / max(rx, .5); dy = (y - cy) / max(ry, .5); d2 = dx * dx + dy * dy
            if d2 > 1: continue
            z = math.sqrt(1 - d2); I = (dx * L[0] + dy * L[1] + z * L[2]) / ln
            cv.p(x, y, ramp[min(n - 1, max(0, int((I + .1) / 1.0 * n)))])
def haz(cv, x, y, w, h, ph=0):
    """警告の黄と黒の斜め縞"""
    for yy in range(y, y + h):
        for xx in range(x, x + w): cv.p(xx, yy, C['LT'] if ((xx - yy + ph) // 3) % 2 == 0 else C['K1'])
def snow(cv, seed, pr=.5, col=None, two=True):
    """上を向いた面（すぐ上が空）に霜を散らす。outline の前に呼ぶ"""
    r = rng(seed); m = cv.a[..., 3] > 0; col = col or FR[5]
    for y in range(1, cv.h):
        for x in range(cv.w):
            if m[y, x] and not m[y - 1, x] and r.rand() < pr:
                cv.p(x, y, col)
                if two and y + 1 < cv.h and m[y + 1, x] and r.rand() < .5: cv.p(x, y + 1, FR[4])
def speck(cv, seed, n, x0, y0, x1, y1, cols):
    r = rng(seed)
    for _ in range(n):
        x, y = r.randint(x0, x1 + 1), r.randint(y0, y1 + 1)
        if cv.get(x, y): cv.p(x, y, cols[r.randint(0, len(cols))])
def hexbolt(cv, x, y, c1, c2): cv.p(x, y, c1); cv.p(x + 1, y, c2); cv.p(x, y + 1, c2)

# ---- 入口・出口
def d_ent_hx(frame):
    """格納庫の発着口（48x56・原点は下の中央）: 厚い隔壁の枠・開いた暗い口・上の矢印が交互に点く・両脇の誘導灯・床の警告縞"""
    cv = Cv(48, 56)
    cv.rect(2, 10, 44, 45, HX[3]); cv.rect(4, 12, 40, 43, HX[2]); cv.hl(2, 45, 10, HX[5]); cv.hl(2, 45, 11, HX[5]); cv.vl(2, 10, 54, HX[5]); cv.vl(3, 10, 54, HX[4]); cv.vl(45, 10, 54, HX[0]); cv.vl(44, 12, 54, HX[1])
    for y in (24, 38): cv.hl(5, 8, y, HX[1]); cv.hl(39, 43, y, HX[1]); cv.hl(5, 8, y + 1, HX[4]); cv.hl(39, 43, y + 1, HX[3])
    cv.rect(10, 20, 28, 35, HX[0])
    for y in range(21, 55):   # 奥は下ほど明るい（発着場の照明が床に反射する）
        t = (y - 21) / 33; c = (int(8 + 24 * t), int(12 + 44 * t), int(30 + 70 * t)); cv.hl(11, 36, y, c)
    for k in range(4): cv.hl(12 + k, 35 - k, 22 + k * 2, C['H0'])   # 奥の面取り
    for x in (17, 24, 30): cv.vl(x, 30, 51, C['H1'])
    for y in (33, 41, 49): cv.hl(12, 35, y, C['H1'])
    for k in range(6): cv.hl(18 + k, 30 - k, 49 - k, C['B2']) if False else None
    cv.ell(24, 50, 9, 2, hexc('#2C6A8C')); cv.ell(24, 50, 5, 1, hexc('#6CC8D8'))
    # 梁の上の板と矢印
    cv.rect(6, 3, 36, 8, HX[3]); cv.hl(6, 41, 3, HX[5]); cv.hl(6, 41, 4, HX[4]); cv.hl(6, 41, 10, HX[0]); cv.rect(8, 5, 32, 4, C['K0'])
    for k in range(4):
        x0 = 11 + k * 7; lit = (k + frame) % 2 == 0
        for i, (dx, dy) in enumerate(((0, 0), (1, 1), (2, 2), (1, 3), (0, 4))):
            cv.p(x0 + dx, 4 + dy, (C['LT'] if i != 2 else C['CR']) if lit else HX[3])
            if lit: cv.p(x0 + dx + 1, 4 + dy, C['OR'])
    for x in (4, 40): cv.p(x, 6, C['CR']); cv.p(x + 1, 6, HX[0])
    # 誘導灯（両脇に縦に並び、交互に点く）
    for k, y in enumerate(range(22, 52, 5)):
        on = (k + frame) % 2 == 0
        for x in (7, 38): cv.rect(x, y, 3, 3, C['C2'] if on else C['B2']); cv.p(x, y, C['WH'] if on else C['B3'])
    # 上の回転灯
    cv.rect(21, 0, 6, 3, C['OR'] if frame == 0 else C['WA']); cv.p(22, 0, C['CR'])
    haz(cv, 4, 52, 40, 3)
    for (x, y) in ((5, 14), (42, 14), (5, 48), (42, 48)): hexbolt(cv, x, y, HX[5], HX[3])
    cv.outline(C['K1']); return cv
def d_ent_cy(frame):
    """冬眠区画の気密扉（48x56・原点は下の中央）: 霜の付いた厚い扉・小窓・半開きの暗い口・青い誘導灯・氷柱"""
    cv = Cv(48, 56)
    cv.rect(2, 10, 44, 45, CM[2]); cv.rect(4, 12, 40, 43, CM[1]); cv.hl(2, 45, 10, CM[5]); cv.hl(2, 45, 11, CM[4]); cv.vl(2, 10, 54, CM[4]); cv.vl(3, 10, 54, CM[3]); cv.vl(45, 10, 54, CM[0])
    cv.rect(9, 18, 30, 37, C['K0']); cv.rect(10, 19, 28, 36, hexc('#0A1A2A'))
    for x in (29, 33): cv.vl(x, 24, 52, hexc('#10263C'))   # 開いた奥
    # 扉板（左へ寄せた半開き）
    cv.rect(10, 19, 19, 36, CM[3]); cv.rect(10, 19, 19, 3, CM[4]); cv.vl(10, 19, 54, CM[5]); cv.vl(28, 19, 54, CM[1]); cv.vl(27, 19, 54, CM[2])
    for y in (30, 44): cv.hl(11, 26, y, CM[2]); cv.hl(11, 26, y + 1, CM[4])
    cv.ell(18, 29, 6, 6, CM[0]); cv.ell(18, 29, 5, 5, CM[5]); cv.ell(18, 29, 4, 4, FR[1]); cv.ell(17, 28, 2, 2, FR[3]); cv.p(15, 26, FR[5]); cv.p(16, 26, FR[4])
    for (x, y) in ((17, 30), (19, 31), (18, 28), (20, 29), (16, 31)): cv.p(x, y, FR[5])
    cv.rect(21, 40, 5, 2, CM[0]); cv.hl(21, 25, 40, CM[5])   # 取っ手
    # 上の梁と青い誘導灯
    cv.rect(6, 3, 36, 8, CM[3]); cv.hl(6, 41, 3, CM[5]); cv.hl(6, 41, 4, CM[4]); cv.hl(6, 41, 10, CM[0]); cv.rect(8, 5, 32, 4, C['K0'])
    for k in range(5):
        on = (k + frame) % 2 == 0; cv.rect(10 + k * 6, 5, 4, 4, C['C1'] if on else C['B2']); cv.hl(10 + k * 6, 13 + k * 6, 5, C['WH'] if on else C['B3'])
    for x in (8, 40): cv.vl(x, 20, 52, C['C1'] if frame == 0 else C['B3'])
    # 霜
    for (x, h) in ((8, 6), (13, 4), (20, 7), (31, 5), (38, 8), (43, 4)):
        for k in range(h): cv.p(x + (k < 2), 12 + k, FR[5] if k < 2 else FR[4] if k < h - 2 else FR[3])
    cv.ell(7, 54, 5, 3, FR[4]); cv.ell(40, 54, 6, 3, FR[4]); cv.hl(4, 12, 52, FR[5]); cv.hl(35, 43, 52, FR[5])
    speck(cv, 4, 40, 3, 12, 44, 54, [FR[4], FR[5], FR[3]])
    cv.outline(C['K1']); return cv
def d_exit_hx(frame):
    """非常扉（44x44・原点は中心）: 警告縞の枠・緑の誘導の矢印・割れ目の入った扉"""
    cv = Cv(44, 44); cv.rect(3, 1, 38, 42, HX[2]); cv.rect(4, 2, 36, 40, HX[3]); cv.hl(4, 39, 2, HX[5]); cv.vl(4, 2, 41, HX[5]); cv.vl(39, 2, 41, HX[1])
    haz(cv, 5, 38, 34, 4); haz(cv, 5, 3, 3, 35, 1); haz(cv, 36, 3, 3, 35, 1)
    cv.rect(9, 12, 26, 26, C['K0']); cv.rect(10, 13, 24, 25, HX[1]); cv.vl(21, 13, 37, C['K0']); cv.vl(22, 13, 37, HX[4]); cv.vl(20, 13, 37, HX[2])
    for y in (18, 24, 30): cv.hl(11, 19, y, HX[2]); cv.hl(24, 32, y, HX[2]); cv.hl(11, 19, y + 1, HX[4]) if y == 18 else None
    cv.line(11, 33, 17, 28, HX[0]); cv.line(26, 20, 32, 25, HX[0])
    g = hexc('#58F0A0') if frame % 2 == 0 else hexc('#2CB878')
    cv.rect(9, 4, 26, 7, hexc('#0A3A28')); cv.hl(9, 34, 4, g); cv.hl(9, 34, 10, g)
    for k in range(3):
        for i, (dx, dy) in enumerate(((0, 0), (1, 1), (2, 2), (1, 3), (0, 4))): cv.p(15 + k * 6 + dx, 5 + dy, g if (k + frame) % 2 == 0 else hexc('#1E6A48'))
    cv.p(11, 7, C['CR']); cv.p(32, 7, C['CR'])
    cv.outline(C['K1']); return cv
def d_exit_cy(frame):
    """気密扉の出口（44x44・原点は中心）: 丸い霜の付いたハッチ・ハンドル・青い光の輪"""
    cv = Cv(44, 44); cv.ell(22, 22, 20, 20, C['K1']); cv.ell(22, 22, 19, 19, CM[2]); cv.ell(22, 22, 16, 16, CM[3]); cv.ell(22, 22, 13, 13, CM[1]); cv.ell(22, 22, 10, 10, CM[2])
    for k in range(10):
        a = k * math.pi / 5; x = 22 + 17.5 * math.cos(a); y = 22 + 17.5 * math.sin(a); cv.p(x, y, CM[5]); cv.p(x + 1, y, CM[1])
    col = C['C2'] if frame % 2 == 0 else C['C1']
    for k in range(60):
        a = k * math.pi / 30; cv.p(22 + 14.2 * math.cos(a), 22 + 14.2 * math.sin(a), col if k % 6 < 4 else C['B3'])
    for k in range(3):   # ハンドルの輪の腕
        a = k * 2.094 + .5 + frame * .08; cv.line(22, 22, 22 + 9 * math.cos(a), 22 + 9 * math.sin(a), CM[5]); cv.line(22 + 1, 22, 22 + 9 * math.cos(a) + 1, 22 + 9 * math.sin(a), CM[0])
    cv.ell(22, 22, 4, 4, CM[4]); cv.ell(22, 22, 2, 2, CM[1]); cv.p(21, 21, CM[5])
    for a0 in (-2.4, -.7, 0.9, 2.5):   # 霜の吹き溜まり
        for r_ in range(6): cv.p(22 + (13 + r_ * .5) * math.cos(a0), 22 + (13 + r_ * .5) * math.sin(a0), FR[5] if r_ % 2 == 0 else FR[4])
    speck(cv, 6, 26, 3, 3, 40, 40, [FR[4], FR[5]])
    cv.outline(C['K1']); return cv
# ---- 扉（48x48・縦に並べて上下がつながる。横の継ぎ目は 48 周期）
def d_door_hx():
    """星船の扉（隔壁板）: 厚い鋼の板・発光の継ぎ目・六角のボルト・中央の錠の灯"""
    cv = Cv(48, 48); cv.rect(0, 0, 48, 48, HX[3])
    cv.rect(0, 0, 5, 48, HX[2]); cv.rect(43, 0, 5, 48, HX[1]); cv.vl(0, 0, 47, HX[5]); cv.vl(1, 0, 47, HX[4]); cv.vl(47, 0, 47, HX[0]); cv.vl(4, 0, 47, HX[0]); cv.vl(43, 0, 47, HX[0])
    for y in (0, 16, 32):   # 板の継ぎ目（48 で一巡）
        cv.hl(5, 42, y, HX[0]); cv.hl(5, 42, y + 1, HX[5] if y == 0 else HX[4]); cv.hl(5, 42, y + 2, HX[2])
    for y in range(5, 48, 16):
        cv.rect(7, y, 34, 1, HX[4]); cv.rect(7, y + 9, 34, 1, HX[2])
    for y in (4, 12, 20, 28, 36, 44): hexbolt(cv, 2, y, HX[5], HX[3]); hexbolt(cv, 44, y, HX[4], HX[1])
    for x in (8, 37):
        for y in (6, 20, 38): hexbolt(cv, x, y, HX[5], HX[3])
    for y in range(0, 48): cv.p(23, y, C['C1'] if y % 8 < 5 else C['B3']); cv.p(24, y, C['C2'] if y % 8 < 5 else C['B2'])   # 発光の継ぎ目
    for y in (13, 29, 45): cv.hl(10, 21, y, C['C1']); cv.hl(26, 37, y, C['C1']); cv.hl(10, 21, y + 1, C['B3']); cv.hl(26, 37, y + 1, C['B3'])
    # 中央の錠
    cv.rect(16, 15, 16, 18, C['K1']); cv.rect(17, 16, 14, 16, HX[2]); cv.hl(17, 30, 16, HX[5]); cv.vl(17, 16, 31, HX[4]); cv.vl(30, 16, 31, HX[1]); cv.hl(17, 30, 31, HX[0])
    cv.ell(24, 24, 5, 5, C['K1']); cv.ell(24, 24, 4, 4, C['B2']); cv.ell(24, 24, 3, 3, C['C1']); cv.ell(24, 24, 1.5, 1.5, C['WH']); cv.p(22, 22, C['C2'])
    for (x, y) in ((17, 17), (30, 17), (17, 29), (30, 29)): cv.p(x, y, C['C2'])
    cv.outline(C['K1']); return cv
def d_door_ice():
    """凍った扉（氷で塞がれた隔壁）: 厚い氷の塊・霜の結晶・透けた奥の鋼とボルト・青い錠の灯。縦に 48 で一巡する"""
    cv = Cv(48, 48); r = rng(41)
    # 奥の隔壁（氷越しに見える）
    cv.rect(0, 0, 48, 48, FR[1])
    # ボロノイ状の氷塊（y は巻き付き）
    seeds = [(r.randint(0, 48), r.randint(0, 48)) for _ in range(13)]
    cid = np.zeros((48, 48), int); dist = np.zeros((48, 48)); dist2 = np.zeros((48, 48))
    for y in range(48):
        for x in range(48):
            ds = sorted(((x - sx) ** 2 + (min(abs(y - sy), 48 - abs(y - sy))) ** 2, i) for i, (sx, sy) in enumerate(seeds))
            cid[y, x] = ds[0][1]; dist[y, x] = ds[0][0] ** .5; dist2[y, x] = ds[1][0] ** .5
    tone = [r.randint(2, 3) for _ in seeds]
    for y in range(48):
        for x in range(48):
            i = cid[y, x]; sx, sy = seeds[i]; t = tone[i]
            lit = (x - sx) * -.6 + (y - sy) * -.8   # 左上が明るい
            v = t + (1 if lit > 6 else 0) - (1 if lit < -6 else 0)
            cv.p(x, y, FR[max(1, min(4, v))] if x % 2 or y % 2 else FR[max(1, min(4, v))])
            if dist2[y, x] - dist[y, x] < 1.3: cv.p(x, y, FR[1] if (x + y) % 3 else FR[0])   # 氷塊の割れ目
            elif dist2[y, x] - dist[y, x] < 2.0 and lit > 0 and (x + y) % 2 == 0: cv.p(x, y, FR[4])               # 割れ目の縁の光
    # 氷越しに透ける扉の板・錠・ボルト（暗い青）
    cv.rect(14, 14, 20, 20, CM[1]); cv.hl(14, 33, 14, CM[3]); cv.vl(14, 14, 33, CM[3]); cv.hl(14, 33, 33, CM[0]); cv.vl(33, 14, 33, CM[0])
    cv.ell(24, 24, 6, 6, CM[0]); cv.ell(24, 24, 5, 5, CM[2]); cv.ell(24, 24, 3, 3, C['B2']); cv.ell(24, 24, 2, 2, C['C1']); cv.p(23, 23, C['WH'])
    for (x, y) in ((16, 16), (31, 16), (16, 31), (31, 31)): cv.p(x, y, CM[5]); cv.p(x + 1, y, CM[3])
    # 氷の厚み: 錠の上に覆う白い霜と筋
    for k in range(4): cv.hl(15 + k * 2, 16 + k * 2, 15 + k, FR[4])
    cv.line(10, 9, 18, 3, FR[4]); cv.line(30, 44, 38, 38, FR[4])
    # 霜の結晶（雪の結晶の形）
    def flake(cx, cy, L):
        for k in range(6):
            a = k * math.pi / 3
            for q in range(1, L + 1):
                cv.p(cx + q * math.cos(a), cy + q * math.sin(a), FR[5] if q < L else FR[4])
                if q == L - 2:
                    for s in (-1, 1): cv.p(cx + q * math.cos(a) + s * math.sin(a), cy + q * math.sin(a) - s * math.cos(a), FR[4])
        cv.p(cx, cy, C['WH'])
    flake(8, 22, 5); flake(40, 12, 4); flake(38, 36, 5); flake(9, 42, 3); flake(41, 24, 2)
    # 左右の縁を暗くして扉の枠を出す
    cv.vl(0, 0, 47, FR[5]); cv.vl(1, 0, 47, FR[4]); cv.vl(47, 0, 47, FR[0]); cv.vl(46, 0, 47, FR[1])
    cv.outline(C['K1']); return cv

# ---- 仕掛けの盤・弁（32x40・原点は下の中央 [16,38]）
def d_power_hx(on, frame):
    """電力の盤（D4）: ガンメタルの箱・画面・大きなレバー・横の導管。on: 青緑の光が流れ、画面が走る"""
    cv = Cv(32, 40)
    cv.rect(2, 8, 28, 30, HX[3]); cv.hl(2, 29, 8, HX[5]); cv.hl(2, 29, 9, HX[4]); cv.vl(2, 8, 37, HX[4]); cv.vl(29, 8, 37, HX[1]); cv.hl(2, 29, 37, HX[0])
    cv.rect(5, 11, 22, 11, C['K1']); cv.rect(6, 12, 20, 9, C['K0'])
    if on:
        for k in range(6):
            h = 2 + (k * 3 + frame * 3) % 7; cv.rect(8 + k * 3, 20 - h, 2, h, C['C1']); cv.hl(8 + k * 3, 9 + k * 3, 20 - h, C['C2'])
        cv.hl(7, 24, 13, C['B3'])
    else:
        cv.hl(8, 23, 17, hexc('#3A1820')); cv.rect(8, 15, 3, 3, C['RD']); cv.p(8, 15, C['WA'])
        for x in range(13, 24, 3): cv.p(x, 17, hexc('#5A2430'))
    # レバーの溝とレバー
    cv.rect(12, 24, 8, 10, C['K1']); cv.vl(15, 25, 32, C['K0']); cv.vl(16, 25, 32, C['K0'])
    if on:
        cv.rect(14, 25, 4, 5, HX[5]); cv.rect(13, 23, 6, 3, C['C2']); cv.hl(13, 18, 23, C['WH']); cv.vl(15, 30, 32, HX[2])
    else:
        cv.rect(14, 28, 4, 4, HX[4]); cv.rect(13, 31, 6, 3, C['LT'] if False else HX[5]); cv.hl(13, 18, 31, HX[5]); cv.rect(14, 33, 4, 1, C['WA']) if False else None
        cv.rect(13, 31, 6, 3, hexc('#8A5048')); cv.hl(13, 18, 31, hexc('#C47E70'))
    haz(cv, 3, 34, 26, 3)
    # 横の導管（流れる光）
    cv.rect(26, 14, 4, 20, HX[2]); cv.vl(26, 14, 33, HX[4])
    for y in range(15, 33, 1):
        k = (y + (frame * 4 if on else 0)) % 9
        cv.p(28, y, (C['C2'] if k < 3 else C['C1'] if k < 5 else C['B2']) if on else hexc('#2A2C44'))
    hexbolt(cv, 4, 10, HX[5], HX[2]); hexbolt(cv, 24, 10, HX[5], HX[2])
    # 上の配線と灯
    cv.line(9, 8, 6, 3, HX[1]); cv.line(6, 3, 10, 1, HX[1]); cv.rect(18, 3, 6, 5, HX[2]); cv.hl(18, 23, 3, HX[4]); cv.rect(19, 4, 4, 3, C['C1'] if on else C['RD']); cv.p(19, 4, C['WH'] if on else C['WA'])
    if on:
        for (x, y) in ((3, 4), (29, 6), (1, 16)): cv.p(x, y, C['C2'] if (x + frame) % 2 else C['WH'])
    cv.outline(C['K1']); return cv
def d_valve_cy(on, frame):
    """暖房の弁（D5）: 太い配管・丸いハンドル・圧力計。閉: 霜で白く冷たい。開: 配管が温かく、蒸気が出る"""
    cv = Cv(32, 40)
    PL = [hexc(c) for c in ('#2A2438', '#4A3A52', '#8A5C5C', '#D49478')] if on else [CM[0], CM[1], CM[3], CM[4]]
    # 配管（縦）
    cv.rect(10, 14, 12, 24, PL[1]); cv.vl(10, 14, 37, PL[3]); cv.vl(11, 14, 37, PL[2]); cv.vl(21, 14, 37, PL[0]); cv.vl(20, 14, 37, PL[0])
    for y in (14, 34): cv.rect(7, y, 18, 4, PL[1]); cv.hl(7, 24, y, PL[3]); cv.hl(7, 24, y + 3, PL[0]); hexbolt(cv, 8, y + 1, PL[3], PL[0]); hexbolt(cv, 22, y + 1, PL[2], PL[0])
    # 横へ出る管
    cv.rect(22, 22, 9, 8, PL[1]); cv.hl(22, 30, 22, PL[3]); cv.hl(22, 30, 29, PL[0]); cv.rect(28, 20, 3, 12, PL[2]); cv.vl(28, 20, 31, PL[3]); cv.vl(30, 20, 31, PL[0])
    # 弁の胴・軸
    cv.rect(12, 21, 8, 10, PL[2]); cv.hl(12, 19, 21, PL[3]); cv.vl(12, 21, 30, PL[3]); cv.vl(19, 21, 30, PL[0]); cv.hl(12, 19, 30, PL[0])
    cv.rect(15, 9, 2, 12, HX[4] if not on else hexc('#C8A890')); cv.vl(15, 9, 20, C['WH'] if on else FR[5])
    # 圧力計
    cv.ell(7, 26, 3, 3, C['K1']); cv.ell(7, 26, 2, 2, hexc('#D8E8F0')); a = (-2.4 if not on else -.5); cv.line(7, 26, 7 + 2 * math.cos(a), 26 + 2 * math.sin(a), C['BL'] if False else (C['RD'] if on else C['B2'])); cv.p(7, 26, C['K1'])
    # ハンドル（皿状の輪と腕）
    wc = (FR[4] if not on else C['WA']); wd = (FR[2] if not on else C['RD'])
    cv.ell(16, 7, 10, 3, wd); cv.ell(16, 6, 10, 3, wc); cv.ell(16, 6, 7, 2, C['K1'] if False else wd); cv.ell(16, 6, 6, 1.5, PL[0] if False else (CM[0] if not on else C['K1']))
    for k in range(6):
        a = k * math.pi / 3 + (frame * .45 if on else .2); cv.line(16, 6, 16 + 9 * math.cos(a), 6 + 2.6 * math.sin(a), wc)
    cv.ell(16, 6, 2, 1.5, HX[5] if on else FR[5])
    if not on:
        snow(cv, 5, .8); speck(cv, 7, 40, 7, 8, 30, 37, [FR[5], FR[4]])
        for k in range(4): cv.p(8 + k * 5, 36, FR[5]); cv.p(9 + k * 5, 37, FR[4])
    else:
        for k in range(4):   # 蒸気: 横の管の先から立ち上り、広がって薄れる
            ph = (frame * 3 + k * 3) % 12; rr = 1 + ph // 4; x = 28 + ph // 5 - (k % 2) * 2; y = 17 - ph
            cv.ell(x, y, rr + .5, rr, hexc('#E4F0FA') if ph < 7 else hexc('#9AB4C8')); cv.p(x - 1, y - 1, C['WH'])
        for k in range(2):
            ph = (frame * 2 + k * 4) % 8; cv.ell(9 + k * 14, 2 - ph // 4, 1.5, 1, hexc('#C6DCEC'))
    cv.outline(C['K1']); return cv
def d_frz_cy(stopped, frame):
    """冷凍機の停止盤（D5）: 冷えた金属の箱・青く脈打つ画面と輪。止めると灯りが消え、赤い停止の灯。霜が溶けて滴る"""
    cv = Cv(32, 40)
    cv.rect(2, 8, 28, 30, CM[3]); cv.hl(2, 29, 8, CM[5]); cv.hl(2, 29, 9, CM[4]); cv.vl(2, 8, 37, CM[4]); cv.vl(29, 8, 37, CM[1]); cv.hl(2, 29, 37, CM[0])
    cv.rect(5, 11, 22, 11, C['K1']); cv.rect(6, 12, 20, 9, C['K0'])
    if not stopped:
        for x in range(7, 25):
            y = 16 + round(math.sin(x * .55) * 3 * (1 if abs(x - 15) < 7 else .35)); cv.p(x, y, C['C2']); cv.p(x, y + 1, C['B3'])
        cv.hl(7, 24, 20, C['B2'])
    else:
        cv.rect(10, 15, 12, 4, hexc('#3A1820')); cv.hl(10, 21, 15, C['RD']); cv.hl(10, 21, 18, C['RD']); cv.hl(12, 19, 16, C['WA']); cv.hl(12, 19, 17, C['WA'])
    # 大きな丸い表示灯
    cv.ell(16, 29, 6, 6, C['K1']); 
    if not stopped:
        cv.ell(16, 29, 5, 5, C['B3']); cv.ell(16, 29, 3, 3, C['C1']); cv.ell(16, 29, 1.5, 1.5, C['WH']); cv.p(14, 27, C['C2'])
        for a in range(0, 360, 45): cv.p(16 + 7.5 * math.cos(math.radians(a)), 29 + 7.5 * math.sin(math.radians(a)), C['C2'] if a % 90 == 0 else C['C1'])
    else:
        cv.ell(16, 29, 5, 5, C['RD']); cv.ell(16, 29, 3, 3, hexc('#6A2030')); cv.p(14, 27, C['WA']); cv.hl(13, 18, 29, C['K1'])
    # 通気口と冷却ファンの格子
    for y in range(24, 36, 2): cv.hl(4, 8, y, CM[0]); cv.hl(24, 27, y, CM[0])
    hexbolt(cv, 4, 10, CM[5], CM[2]); hexbolt(cv, 26, 10, CM[5], CM[2])
    # 上の管と灯
    cv.rect(12, 2, 8, 6, CM[2]); cv.hl(12, 19, 2, CM[5]); cv.rect(14, 4, 4, 2, C['C1'] if not stopped else C['WA'])
    if not stopped:
        snow(cv, 8, .8); speck(cv, 9, 30, 2, 9, 29, 37, [FR[5], FR[4]])
        for (x, h) in ((4, 3), (24, 2)): cv.vl(x, 38, 38, FR[4])
    else:
        snow(cv, 8, .35); speck(cv, 9, 12, 2, 9, 29, 37, [FR[4]])
        d = (frame * 5) % 15; cv.p(5, 9 + d, FR[3]); cv.p(5, 10 + d, FR[4]) if d < 12 else None; cv.p(26, 13 + (d + 6) % 15, FR[3])
        cv.hl(1, 7, 38, hexc('#4C8CC0')); cv.hl(22, 29, 38, hexc('#4C8CC0'))
    cv.outline(C['K1']); return cv

# ---- 宝箱（36x28・[18,26]）・端末（28x36・[14,34]）
def d_chest_hx(frame):
    """星船の貨物ケース: 角に補強の付いた厚い箱・警告縞の蓋・六角の錠が青緑に脈打つ"""
    cv = Cv(36, 28)
    cv.rect(2, 8, 32, 18, HX[3]); cv.hl(2, 33, 8, HX[5]); cv.vl(2, 8, 25, HX[4]); cv.vl(33, 8, 25, HX[1]); cv.rect(2, 23, 32, 3, HX[1]); cv.hl(2, 33, 25, HX[0])
    for x in range(8, 30, 4): cv.vl(x, 12, 22, HX[2]); cv.vl(x + 1, 12, 22, HX[4]) if x < 26 else None
    cv.rect(2, 3, 32, 6, HX[2]); cv.hl(2, 33, 3, HX[5]); haz(cv, 3, 5, 30, 3)
    for x in (2, 31): cv.rect(x, 8, 3, 18, HX[2]); cv.vl(x, 8, 25, HX[5]); hexbolt(cv, x, 10, HX[5], HX[3]); hexbolt(cv, x, 21, HX[5], HX[3])
    # 六角の錠
    cv.rect(13, 11, 10, 10, C['K1'])
    for (dx, dy) in ((1, 0), (2, 0), (3, 0), (4, 0), (5, 0), (6, 0), (7, 0), (8, 0)): pass
    cv.rect(14, 12, 8, 8, HX[0]); cv.rect(15, 13, 6, 6, C['B2'] if frame == 0 else C['B3']); cv.rect(16, 14, 4, 4, C['C1'] if frame == 0 else C['C2']); cv.p(16, 14, C['WH'])
    cv.p(13, 11, HX[3]); cv.p(22, 11, HX[3]); cv.p(13, 20, HX[3]); cv.p(22, 20, HX[3])
    # 荷札と把手
    cv.rect(6, 15, 4, 5, C['LT']); cv.hl(6, 9, 15, C['CR']); cv.hl(7, 8, 17, C['K1']); cv.rect(26, 14, 4, 2, HX[5]); cv.hl(26, 29, 14, C['WH'])
    if frame: cv.p(5, 1, C['WH']); cv.p(4, 2, C['C2']); cv.p(6, 2, C['C2']); cv.p(5, 3, C['WH']); cv.p(31, 6, C['WH'])
    cv.outline(C['K1']); return cv
def d_chest_cy(frame):
    """生体ゲルの保存容器: 霜の付いた枠と、緑の光るゲルが満ちた透明の槽。泡が上る"""
    cv = Cv(36, 28)
    cv.rect(2, 21, 32, 5, CM[2]); cv.hl(2, 33, 21, CM[5]); cv.vl(2, 21, 25, CM[4]); cv.hl(2, 33, 25, CM[0]); cv.rect(5, 25, 4, 2, CM[1]); cv.rect(27, 25, 4, 2, CM[1])
    cv.rect(2, 3, 32, 4, CM[3]); cv.hl(2, 33, 3, CM[5]); cv.hl(2, 33, 6, CM[0])
    cv.rect(3, 7, 30, 14, GL[0])   # 槽
    for y in range(7, 21):
        for x in range(4, 32):
            t = (y - 7) / 13; cv.p(x, y, GL[1] if t > .55 or (x + y) % 5 == 0 and t > .2 else GL[2] if t > .15 else GL[3])
    cv.vl(4, 8, 20, GL[4]); cv.vl(5, 9, 19, GL[3]); cv.hl(6, 30, 8, GL[4]); cv.vl(31, 7, 20, GL[0]); cv.vl(32, 7, 20, CM[1])
    for k in range(4):   # 泡
        y = 19 - (k * 5 + frame * 3) % 13; x = 9 + k * 7 + (k % 2); cv.p(x, y, GL[4]); cv.p(x + 1, y + 1, GL[3]) if k % 2 else None
    for x in (3, 32): cv.vl(x, 7, 20, CM[3])
    # 中の影（小さな胞子のような種）
    cv.ell(17, 15, 3, 3, GL[0]); cv.ell(17, 15, 2, 2, GL[3] if frame else GL[2]); cv.p(16, 14, GL[4])
    # 錠と状態灯
    cv.rect(14, 22, 8, 3, C['K1']); cv.rect(15, 23, 6, 1, C['C1'] if frame else C['B3'])
    snow(cv, 11, .85); speck(cv, 12, 14, 2, 3, 33, 6, [FR[5], FR[4]])
    for x in (4, 31): cv.p(x, 3, FR[5]); cv.p(x, 2, FR[4])
    if frame: cv.p(8, 1, C['WH']); cv.p(7, 2, GL[3]); cv.p(9, 2, GL[3]); cv.p(30, 1, GL[4])
    cv.outline(C['K1']); return cv
def d_note_hx(frame):
    """管制の小型端末: 斜めの画面・アンテナ・スティックとキー・警告縞の台"""
    cv = Cv(28, 36)
    cv.rect(10, 22, 8, 12, HX[2]); cv.vl(10, 22, 33, HX[4]); cv.vl(17, 22, 33, HX[0])   # 台の柱
    cv.rect(2, 33, 24, 2, HX[1]); haz(cv, 3, 31, 22, 2)
    cv.rect(2, 8, 24, 16, C['K1']); cv.rect(3, 9, 22, 14, HX[3]); cv.hl(3, 24, 9, HX[5]); cv.vl(3, 9, 22, HX[4]); cv.vl(24, 9, 22, HX[1]); cv.hl(3, 24, 22, HX[0])
    cv.rect(5, 11, 18, 8, C['K0'])
    for k in range(3):
        L = 14 if (k + frame) % 3 else 8; cv.hl(6, 5 + L, 12 + k * 2, C['C2'] if k % 2 == 0 else C['C1'])
    cv.hl(6, 21, 18, C['WH'] if frame else C['B3'])
    for x in range(5, 22, 3): cv.p(x, 20, C['LT'] if (x + frame) % 2 == 0 else HX[2]); cv.p(x + 1, 20, HX[4])
    cv.rect(19, 25, 7, 5, HX[2]); cv.hl(19, 25, 25, HX[5]); cv.rect(21, 22, 2, 3, HX[5]); cv.p(21, 21, C['WA'] if frame else C['RD']); cv.p(22, 21, C['WA'] if frame else C['RD'])
    cv.rect(3, 26, 3, 3, C['OR']); cv.rect(7, 26, 3, 3, C['C1'])
    cv.line(4, 8, 2, 1, HX[4]); cv.p(2, 0, C['C2'] if frame else C['B3']); cv.line(23, 8, 25, 2, HX[3])
    cv.outline(C['K1']); return cv
def d_note_cy(frame):
    """医療の画面: 白く霜の付いた筐体・緑の心拍の波形・十字のしるし・点滴の管"""
    cv = Cv(28, 36)
    cv.rect(3, 6, 22, 28, C['K1']); cv.rect(4, 7, 20, 26, CM[4]); cv.hl(4, 23, 7, FR[5]); cv.vl(4, 7, 32, CM[5]); cv.vl(23, 7, 32, CM[2]); cv.hl(4, 23, 32, CM[1])
    cv.rect(6, 9, 16, 13, C['K0']); cv.rect(7, 10, 14, 11, hexc('#06201A'))
    for x in range(7, 21):
        k = (x - 7 + frame * 5) % 14
        y = 15 - (5 if k == 4 else -3 if k == 5 else 3 if k == 3 else 0); cv.p(x, y, hexc('#6CFFB0') if k < 7 else hexc('#2CB878')); cv.p(x, y + 1, hexc('#2CB878')) if k in (4, 5) else None
    cv.hl(7, 20, 20, hexc('#0E4A30'))
    cv.rect(7, 12, 4, 1, hexc('#58F0A0')); cv.hl(7, 10, 11, hexc('#2CB878'))
    cv.rect(8, 25, 3, 3, C['WA'] if frame else C['RD']); cv.rect(9, 24, 1, 5, C['WA'] if frame else C['RD']) if False else None
    cv.rect(13, 25, 8, 3, CM[2]); cv.hl(13, 20, 25, CM[5]); cv.rect(2, 33, 24, 2, CM[0])
    # 点滴の管
    cv.line(25, 10, 27, 14, FR[4]); cv.vl(27, 14, 22, FR[3]); cv.p(27, 23, GL[3] if frame else GL[2])
    snow(cv, 13, .85); speck(cv, 14, 18, 3, 7, 24, 33, [FR[5], FR[4]])
    cv.outline(C['K1']); return cv
# ---- 番人・危険
def d_guard_maint(frame):
    """整備の機械（D4）: 浮かぶ球体の本体・眼の光・垂れた 2 本のアーム・下の噴射。36x28・原点は中心"""
    cv = Cv(36, 28); b = frame % 2
    # 噴射
    for k in range(4): cv.p(17 + (k % 2), 21 + k + b, C['C2'] if k < 2 else C['C1']); cv.p(18 + (k % 2), 21 + k + b, C['B3']) if k < 3 else None
    cv.rect(15, 19, 6, 3, HX[1]); cv.hl(15, 20, 19, HX[4])
    # 腕（本体の後ろ）
    for k, (sx, dx) in enumerate(((7, -1), (29, 1))):
        o = b if k == 0 else 1 - b
        cv.line(sx, 13, sx + dx * 2, 18 + o, HX[2]); cv.line(sx + 1, 13, sx + dx * 2 + 1, 18 + o, HX[3])
        cv.rect(sx + dx * 2 - 1, 18 + o, 3, 3, HX[4]); cv.p(sx + dx * 2, 18 + o, C['C1'])
        cv.line(sx + dx * 2, 21 + o, sx + dx * 3, 24 + o, HX[3]); cv.line(sx + dx * 2 + 1, 21 + o, sx + dx * 3 + 1, 24 + o, HX[2])
        cv.line(sx + dx * 3, 24 + o, sx + dx * 3 - 2, 26 + o, HX[5]); cv.line(sx + dx * 3 + 1, 24 + o, sx + dx * 3 + 3, 26 + o, HX[4])
        cv.ell(sx, 13, 2, 2, HX[4]); cv.p(sx - 1, 12, HX[5])
    # 本体（球）
    sph(cv, 18, 11, 11, 10, HX[2:] + [HX[5]])
    cv.hl(8, 28, 12, HX[0]); cv.hl(9, 27, 13, C['B2']); cv.hl(8, 11, 13, C['C1']); cv.hl(25, 28, 13, C['C1'])   # 赤道の継ぎ目と光る線
    for x in range(9, 28, 4): cv.p(x, 12, HX[4])
    # 眼
    cv.ell(21, 10, 5, 4, C['K0']); cv.ell(21, 10, 4, 3, HX[0]); e = C['WA'] if b else C['LT']; cv.ell(22, 10, 2, 2, e); cv.p(21, 9, C['WH']); cv.hl(18, 24, 6, HX[4])
    # 上のアンテナ
    cv.vl(14, 3, 5, HX[4]); cv.p(14, 2, C['OR'] if b else C['LT']); cv.vl(24, 4, 5, HX[3])
    cv.outline(C['K1']); return cv
def d_guard_jelly(frame):
    """カプセルから出た小さな生き物（D5）: 半透明のゼリーの傘・光る核・短い触手。24x20・原点は中心"""
    cv = Cv(24, 20); b = frame % 2
    for y in range(1, 12):
        t = (y - 1) / 10; ww = int(10 * math.sin(math.pi * (.2 + .8 * min(1, t * .95))) + 1)
        for x in range(12 - ww, 12 + ww + 1):
            dx = x - 12; c = JL[3] if (dx < -ww * .55 and y < 7) else JL[2] if dx < ww * .2 else JL[1]
            if abs(dx) >= ww - 1 and y > 3: c = JL[0] if dx > 0 else JL[2]
            cv.p(x, y, c)
    for x in range(3, 22): 
        if cv.get(x, 11): cv.p(x, 11 + (x + b) % 2, JL[2])
    cv.ell(12, 6, 3, 3, hexc('#FFE870')); cv.ell(12, 6, 2, 2, hexc('#FFFBC8')); cv.p(11, 5, C['WH'])
    for (x, y) in ((6, 4), (17, 3)): cv.p(x, y, JL[3])
    for k in range(4):
        x0 = 5 + k * 4
        for q in range(7): cv.p(x0 + round(math.sin(q * .9 + b * 1.6 + k) * 1.4), 12 + q, JL[2] if q % 3 else JL[3])
    cv.outline(C['K1']); return cv
def d_guard_deep(frame):
    """目覚めた異星の生き物（D5）: 大きな深海魚とクラゲの合いの子。背に載る透ける傘・牙の口・腹の触手・尾の糸。52x34・原点は中心・頭は左"""
    cv = Cv(52, 34); b = frame % 2
    PU = [hexc(c) for c in ('#241A4A', '#4A349A', '#6B4CC8', '#8A6BE8', '#C4B0FF')]
    BD = [hexc(c) for c in ('#0E0C30', '#1C1862', '#30288E', '#4C44C0')]
    # 尾の糸と尾びれ
    for k in range(3):
        for q in range(11): cv.p(42 + q * .9, 20 + (k - 1) * 3 + round(math.sin(q * .6 + b * 1.7 + k) * 2), PU[3] if q % 3 else C['C2'])
    for x in range(38, 48):
        h = int((x - 36) * .7) + 1
        for y in range(21 - h, 22 + h):
            cv.p(x, y + (b if x > 43 else 0), BD[2] if (y + x) % 4 else PU[1])
    # 腹の触手
    for k in range(5):
        x0 = 16 + k * 4
        for q in range(8): cv.p(x0 + round(math.sin(q * .7 + b * 1.6 + k) * 1.5), 26 + q, PU[3] if q % 3 else C['C2'])
    # 魚の体
    sph(cv, 24, 21, 19, 8, BD)
    cv.ell(22, 26, 14, 1.5, PU[2]); cv.hl(12, 34, 25, PU[3])
    for k in range(6): cv.p(18 + k * 3, 21 + (k % 2), C['C1']); cv.p(18 + k * 3, 22 + (k % 2), C['B3'])   # 側線の光
    cv.line(25, 28, 32, 31 - b, BD[3]); cv.line(26, 28, 32, 30 - b, BD[2])   # 胸びれ
    # 頭と口（左）
    cv.ell(10, 21, 7, 6, BD[2]); cv.ell(9, 19, 5, 3, BD[3])
    cv.rect(2, 22, 9, 3 + b, C['K0'])
    for x in range(3, 11, 2): cv.p(x, 22, C['WH']); cv.p(x, 23, C['CR'])
    for x in range(4, 11, 3): cv.p(x, 24 + b, C['WH']); cv.p(x, 25 + b, C['CR'])
    cv.ell(10, 17, 3, 3, C['K0']); cv.ell(10, 17, 2, 2, C['WA']); cv.p(9, 16, C['CR'])
    # 背の傘（透ける）
    for y in range(3, 15):
        t = (y - 3) / 11; ww = int(13 * math.sin(math.pi * (.14 + .78 * t * .9)) + 1)
        for x in range(23 - ww, 23 + ww + 1):
            dx = x - 23; c = PU[4] if (dx < -ww * .45 and y < 9) else PU[3] if dx < ww * .2 else PU[2]
            if abs(dx) >= ww - 1 and y > 5: c = PU[1]
            cv.p(x, y, c)
    for x in range(10, 37):
        if cv.get(x, 14) and PU: cv.p(x, 14 + (x + b) % 2, PU[1])
    cv.ell(23, 9, 4, 3, C['C1']); cv.ell(23, 9, 2.5, 2, C['C2']); cv.p(22, 8, C['WH'])
    for (x, y) in ((15, 9), (31, 9), (19, 5), (28, 5)): cv.p(x, y, C['C2']); cv.p(x + 1, y, C['C1'])
    cv.outline(C['K1']); return cv
def d_turret(frame):
    """防衛の砲台（D4）: 壁に付く丸いレンズの機械。0=待機（暗い青）・1=赤く光る。26x26・原点は中心"""
    cv = Cv(26, 26); on = frame % 2 == 1
    cv.rect(10, 0, 6, 3, HX[2]); cv.rect(10, 23, 6, 3, HX[2]); cv.rect(0, 10, 3, 6, HX[2]); cv.rect(23, 10, 3, 6, HX[2])   # 固定の腕
    sph(cv, 13, 13, 12, 12, HX[1:]); 
    for k in range(8):
        a = k * math.pi / 4 + .39; hexbolt(cv, round(13 + 9.5 * math.cos(a)) - 1, round(13 + 9.5 * math.sin(a)) - 1, HX[5], HX[2])
    cv.ell(13, 13, 7, 7, C['K1']); cv.ell(13, 13, 6, 6, HX[2]); cv.ell(13, 13, 5, 5, C['K0'])
    if on:
        cv.ell(13, 13, 4, 4, C['RD']); cv.ell(13, 13, 3, 3, C['WA']); cv.ell(13, 13, 1.5, 1.5, C['CR']); cv.p(11, 11, C['WH'])
        for a in range(0, 360, 30): cv.p(13 + 8.5 * math.cos(math.radians(a)), 13 + 8.5 * math.sin(math.radians(a)), C['RD'] if a % 90 else C['WA'])
    else:
        cv.ell(13, 13, 4, 4, C['B2']); cv.ell(13, 13, 2.5, 2.5, C['B3']); cv.p(13, 13, C['C1']); cv.p(11, 11, C['C2'])
    cv.p(12, 5, HX[5]); cv.hl(9, 12, 4, HX[5])
    cv.outline(C['K1']); return cv
# ---- 床の飾り（原点は下の中央・2px 沈める）: D4 格納庫 hx_・D5 冬眠区画 cy_
def container(cv, x, y, w, h, ramp, tag=True):
    """貨物コンテナ 1 つ: 波板・角の補強・扉の把手・荷札"""
    cv.rect(x, y, w, h, ramp[2]); cv.hl(x, x + w - 1, y, ramp[3]); cv.vl(x, y, y + h - 1, ramp[3]); cv.hl(x, x + w - 1, y + h - 1, ramp[0]); cv.vl(x + w - 1, y, y + h - 1, ramp[0])
    for xx in range(x + 3, x + w - 2, 3): cv.vl(xx, y + 2, y + h - 3, ramp[1])
    for xx in range(x + 4, x + w - 2, 3): cv.vl(xx, y + 2, y + h - 3, ramp[3]) if xx < x + w - 3 else None
    for (xx, yy) in ((x, y), (x + w - 3, y), (x, y + h - 3), (x + w - 3, y + h - 3)): cv.rect(xx, yy, 3, 3, HX[3]); cv.p(xx, yy, HX[5])
    if tag: cv.rect(x + w // 2 - 2, y + h // 2 - 2, 4, 4, C['LT']); cv.hl(x + w // 2 - 2, x + w // 2 + 1, y + h // 2 - 2, C['CR']); cv.p(x + w // 2 - 1, y + h // 2, C['K1']); cv.p(x + w // 2, y + h // 2 + 1, C['K1'])
def hx_crate():
    cv = Cv(26, 26); container(cv, 0, 12, 26, 14, TP); container(cv, 3, 1, 20, 11, OP); cv.hl(3, 22, 11, HX[0]); cv.p(25, 12, HX[0]); cv.outline(C['K1']); return cv
def hx_crate_b():
    cv = Cv(30, 24); container(cv, 0, 11, 30, 13, OP, False); haz(cv, 3, 14, 24, 3); cv.rect(11, 18, 8, 4, HX[1]); cv.hl(11, 18, 18, HX[4])
    cv.rect(17, 1, 11, 10, HX[3]); cv.hl(17, 27, 1, HX[5]); cv.vl(17, 1, 10, HX[4]); cv.hl(17, 27, 10, HX[0]); haz(cv, 19, 4, 8, 3, 1); cv.p(18, 2, C['C2'])
    cv.rect(2, 4, 10, 7, TP[2]); cv.hl(2, 11, 4, TP[3]); cv.vl(2, 4, 10, TP[3]); cv.hl(2, 11, 10, TP[0])
    for x in (5, 8): cv.vl(x, 5, 9, TP[1])
    cv.outline(C['K1']); return cv
def hx_drum():
    cv = Cv(24, 18)
    for (x0, h, ramp) in ((1, 16, OP), (13, 14, TP)):
        y0 = 18 - h; w = 10
        for i in range(w):
            c = ramp[3] if i < 2 else ramp[2] if i < 5 else ramp[1] if i < 8 else ramp[0]
            cv.vl(x0 + i, y0 + 2, y0 + h - 1, c)
        cv.ell(x0 + 4.5, y0 + 2, 5, 2, ramp[3]); cv.ell(x0 + 4.5, y0 + 2, 3, 1, HX[3]); cv.p(x0 + 4, y0 + 2, HX[5])
        for dy in (4, h - 4): cv.hl(x0, x0 + w - 1, y0 + dy, ramp[0]); cv.hl(x0, x0 + 2, y0 + dy + 1, ramp[3])
        cv.rect(x0 + 3, y0 + h // 2 - 1, 4, 5, C['LT']); cv.p(x0 + 4, y0 + h // 2 + 1, C['OR']); cv.p(x0 + 5, y0 + h // 2, C['K1']); cv.p(x0 + 5, y0 + h // 2 + 2, C['K1'])
    cv.outline(C['K1']); return cv
def hx_cart():
    cv = Cv(28, 22); cv.rect(1, 7, 22, 3, HX[4]); cv.hl(1, 22, 7, HX[5]); cv.rect(1, 10, 22, 8, HX[2]); cv.hl(1, 22, 10, HX[4]); cv.vl(1, 10, 17, HX[4]); cv.hl(1, 22, 17, HX[0])
    cv.rect(3, 12, 8, 5, HX[1]); cv.hl(5, 8, 14, HX[5]); cv.rect(13, 12, 8, 5, HX[1]); cv.hl(15, 18, 14, HX[5])
    cv.rect(3, 2, 9, 5, C['OR']); cv.hl(3, 11, 2, C['LT']); cv.hl(3, 11, 6, OP[0]); cv.rect(6, 0, 3, 2, HX[5]) ; cv.p(7, 4, C['K1'])
    cv.line(14, 6, 19, 1, HX[5]); cv.line(15, 6, 20, 1, HX[3]); cv.rect(19, 3, 3, 2, TP[3]) if False else None
    cv.rect(23, 1, 2, 17, HX[3]); cv.vl(23, 1, 17, HX[5]); cv.hl(22, 26, 1, HX[5])
    for x in (4, 20): cv.ell(x, 19, 2, 2, C['K0']); cv.p(x, 19, HX[4])
    cv.outline(C['K1']); return cv
def hx_drone():
    cv = Cv(24, 16); sph(cv, 12, 8, 9, 6, HX[2:] + [HX[5]]); cv.hl(4, 20, 10, HX[1])
    cv.rect(8, 6, 8, 4, C['K0']); cv.rect(10, 7, 4, 2, hexc('#3A1820')); cv.p(10, 7, C['RD'])
    for (x0, d) in ((3, -1), (20, 1)):
        cv.line(x0, 9, x0 + d * 2, 13, HX[3]); cv.line(x0 + d * 2, 13, x0 + d * 4, 14, HX[4]); cv.p(x0 + d * 4, 14, HX[5])
    cv.line(12, 3, 12, 1, HX[4]); cv.p(12, 0, hexc('#5A3028'))
    for x in (6, 17): cv.p(x, 4, HX[4]); cv.p(x, 12, HX[1])
    cv.outline(C['K1']); return cv
def hx_beacon(frame):
    cv = Cv(10, 8); cv.rect(1, 5, 8, 3, HX[2]); cv.hl(1, 8, 5, HX[5]); cv.hl(1, 8, 7, HX[0])
    cv.rect(2, 1, 6, 4, C['OR'] if frame == 0 else OP[0]); cv.hl(3, 6, 1, C['LT'] if frame == 0 else OP[1])
    if frame == 0: cv.rect(3, 2, 3, 2, C['CR']); cv.p(1, 0, C['LT']); cv.p(8, 0, C['LT']); cv.p(0, 3, C['OR']); cv.p(9, 3, C['OR'])
    cv.outline(C['K1']); return cv
def hx_jack():
    cv = Cv(14, 26); cv.rect(0, 22, 14, 4, HX[2]); cv.hl(0, 13, 22, HX[5]); cv.hl(0, 13, 25, HX[0]); cv.rect(5, 6, 4, 16, HX[5]); cv.vl(5, 6, 21, C['WH'])
    cv.rect(3, 12, 8, 10, HX[3]); cv.vl(3, 12, 21, HX[5]); cv.vl(10, 12, 21, HX[0]); haz(cv, 3, 15, 8, 3)
    cv.rect(1, 2, 12, 5, HX[4]); cv.hl(1, 12, 2, HX[5]); cv.hl(1, 12, 6, HX[0]); cv.p(2, 4, C['LT']); cv.p(11, 4, C['LT']); cv.rect(6, 19, 2, 2, C['C1'])
    cv.outline(C['K1']); return cv
def hx_hose():
    cv = Cv(22, 12); K = [hexc(c) for c in ('#5A3A10', '#B8741C', '#F0A030', '#FFD890')]
    for k in range(3): cv.ell(9, 8 - k * 2, 9 - k * 1.3, 3.2, K[0]); 
    for k in range(3):
        cv.ell(9, 8 - k * 2, 8.5 - k * 1.3, 2.8, K[2]); cv.ell(9, 7.5 - k * 2, 7 - k * 1.3, 1.6, K[3]); cv.ell(9, 8 - k * 2, 3 - k, 1, K[0])
    cv.ell(9, 3, 3, 1.5, K[0])
    cv.rect(16, 6, 5, 4, HX[4]); cv.hl(16, 20, 6, HX[5]); cv.rect(18, 6, 2, 4, C['LT']); cv.rect(20, 7, 2, 2, HX[2])
    cv.hl(16, 19, 9, K[0]); cv.outline(C['K1']); return cv
def hx_hatch():
    cv = Cv(26, 14)
    for y in range(0, 9):   # 穴から立つ光
        w = 3 + y // 2
        for x in range(13 - w, 13 + w + 1): cv.p(x, y, C['C2'] if abs(x - 13) < 2 else C['C1'] if abs(x - 13) < w - 1 else C['B3']) if (x + y) % 2 == 0 or abs(x - 13) < w - 2 else None
    cv.rect(2, 9, 22, 5, HX[2]); cv.hl(2, 23, 9, HX[5]); cv.hl(2, 23, 13, HX[0]); cv.rect(6, 9, 14, 2, C['C1']); cv.hl(7, 18, 9, C['WH'])
    cv.line(2, 9, 0, 2, HX[3]); cv.line(3, 9, 1, 2, HX[4]); cv.line(1, 2, 0, 1, HX[5])   # 開いた蓋
    cv.line(22, 10, 25, 13, HX[0]); cv.p(24, 9, C['LT']); cv.line(5, 10, 3, 12, HX[0]); cv.p(21, 9, C['C2'])
    for x in (3, 22): hexbolt(cv, x, 11, HX[5], HX[1])
    cv.outline(C['K1']); return cv
def cy_capsule(frame):
    """立ったカプセル: 霜の付いたガラスに眠る人影・上下の金具・状態灯が点滅する（20x40）"""
    cv = Cv(20, 40)
    cv.rect(1, 33, 18, 6, CM[2]); cv.hl(1, 18, 33, CM[5]); cv.vl(1, 33, 38, CM[4]); cv.hl(1, 18, 38, CM[0]); cv.rect(3, 36, 14, 1, CM[1])
    cv.rect(0, 2, 20, 5, CM[3]); cv.hl(0, 19, 2, CM[5]); cv.hl(0, 19, 6, CM[0]); cv.vl(0, 2, 6, CM[4])
    cv.rect(3, 7, 14, 26, FR[1])
    for y in range(7, 33):
        for x in range(3, 17):
            t = (x - 3) / 13; cv.p(x, y, FR[2] if t < .25 or t > .8 and y % 3 == 0 else FR[1] if t < .8 else FR[0])
    cv.vl(4, 8, 31, FR[4]); cv.vl(5, 9, 28, FR[3]); cv.vl(15, 8, 31, FR[0]); cv.vl(16, 7, 32, CM[1]); cv.vl(3, 7, 32, CM[4])
    # 眠る人影
    cv.ell(10, 13, 3, 3, hexc('#071426')); cv.rect(9, 16, 3, 2, hexc('#071426')); cv.ell(10, 21, 5, 4, hexc('#071426')); cv.rect(7, 22, 7, 9, hexc('#071426')); cv.p(9, 12, FR[0])
    cv.hl(8, 12, 19, FR[1]); cv.p(7, 26, FR[1])
    # 霜（下と縁から這い上がる）
    r = rng(23)
    for y in range(7, 33):
        for x in range(3, 17):
            pr = .03 + .5 * max(0, (y - 24) / 9) + (.2 if x in (3, 4, 15, 16) else 0)
            if r.rand() < pr: cv.p(x, y, FR[5] if r.rand() < .45 else FR[4] if r.rand() < .6 else FR[3])
    for k in range(5): cv.line(3 + k * 3, 32, 5 + k * 3, 28 - k % 2 * 2, FR[5])
    on = frame % 2 == 0
    cv.rect(8, 3, 4, 2, C['C2'] if on else C['B3']); cv.hl(8, 11, 3, C['WH'] if on else C['C1'])
    cv.rect(3, 34, 3, 2, C['C1'] if on else C['B2']); cv.rect(8, 34, 3, 2, C['LT'] if not on else HX[2]); cv.rect(13, 34, 3, 2, C['WA'] if not on else CM[1])
    for x in (2, 16): cv.p(x, 4, CM[5]); cv.p(x, 3, CM[1])
    cv.outline(C['K1']); return cv
def cy_capsule_b():
    """割れて開いたカプセル: 割れたガラスの縁・開いた扉・こぼれたゲル（22x40）"""
    cv = Cv(22, 40)
    cv.rect(2, 33, 18, 6, CM[2]); cv.hl(2, 19, 33, CM[5]); cv.vl(2, 33, 38, CM[4]); cv.hl(2, 19, 38, CM[0]); cv.rect(4, 36, 14, 1, CM[1])
    cv.rect(1, 2, 20, 5, CM[3]); cv.hl(1, 20, 2, CM[5]); cv.hl(1, 20, 6, CM[0]); cv.vl(1, 2, 6, CM[4])
    # 残ったガラスの縁（左右でぎざぎざ）
    for (x0, d, ys) in ((3, 1, (7, 8, 11, 12, 15, 17, 21, 24, 28, 32)), (18, -1, (7, 9, 10, 14, 17, 19, 22, 26, 31, 32))):
        for y in range(7, 33):
            n = 2 + sum(1 for q in ys if q > y) // 3
            for k in range(n): cv.p(x0 + d * k, y, FR[3] if k == 0 else FR[2] if k == 1 else FR[1])
        for y in ys: cv.p(x0 + d * 3, y, FR[4]); cv.p(x0 + d * 2, y + 1, FR[5])
    # 内側の暗い空洞と垂れたゲル
    cv.rect(7, 7, 8, 26, HX[0]) if False else None
    cv.rect(7, 7, 8, 26, CM[0]); cv.vl(7, 7, 32, CM[1]); cv.vl(14, 7, 32, CM[1])
    for k in range(6): cv.hl(8, 13, 11 + k * 4, CM[1])
    cv.vl(9, 7, 14, GL[2]); cv.vl(10, 7, 16, GL[3]); cv.vl(12, 7, 12, GL[2]); cv.p(10, 17, GL[4]); cv.p(9, 15, GL[3])
    # 開いた扉（右へ折れた板）
    cv.line(19, 7, 21, 31, FR[2]); cv.line(20, 7, 21, 30, FR[3]); cv.line(18, 8, 20, 30, FR[1])
    # 足もとのゲル
    cv.hl(4, 17, 33, GL[2]); cv.hl(6, 15, 34, GL[3]); cv.p(5, 35, GL[2]); cv.p(16, 35, GL[2])
    cv.rect(4, 34, 3, 2, C['K1']); cv.rect(9, 34, 3, 2, C['WA']) ; cv.rect(14, 34, 3, 2, CM[1])
    snow(cv, 25, .7); cv.outline(C['K1']); return cv
def cy_bed():
    cv = Cv(32, 20)
    cv.rect(1, 6, 30, 4, CM[4]); cv.hl(1, 30, 6, FR[5]); cv.hl(1, 30, 9, CM[1]); cv.rect(0, 8, 32, 3, CM[3]); cv.hl(0, 31, 8, CM[5])
    cv.rect(2, 3, 11, 4, FR[4]); cv.hl(2, 12, 3, FR[5]); cv.hl(2, 12, 6, FR[2])   # 枕
    cv.rect(16, 4, 14, 3, FR[3]); cv.hl(16, 29, 4, FR[5]); cv.hl(16, 29, 6, FR[2]); cv.rect(17, 2, 11, 2, FR[3]); cv.hl(17, 27, 2, FR[4])   # 掛けた布
    for x in (3, 26): cv.rect(x, 11, 3, 7, CM[2]); cv.vl(x, 11, 17, CM[4]); cv.vl(x + 2, 11, 17, CM[0])
    cv.rect(2, 13, 28, 1, CM[1]); cv.hl(3, 28, 12, CM[3])
    for x in (4, 27): cv.ell(x, 18, 2, 2, C['K0']); cv.p(x, 18, CM[4])
    cv.rect(22, 11, 3, 2, C['C1']); snow(cv, 26, .6); speck(cv, 27, 10, 0, 6, 31, 10, [FR[5], FR[4]])
    cv.outline(C['K1']); return cv
def cy_monitor(frame):
    cv = Cv(16, 24); cv.rect(1, 1, 14, 11, C['K1']); cv.rect(2, 2, 12, 9, CM[4]); cv.hl(2, 13, 2, FR[5]); cv.rect(3, 3, 10, 7, C['K0'])
    for x in range(3, 13):
        k = (x - 3 + frame * 4) % 10
        y = 7 - (4 if k == 3 else -2 if k == 4 else 2 if k == 2 else 0); cv.p(x, y, hexc('#6CFFB0') if k < 6 else hexc('#2CB878')); cv.p(x, y + 1, hexc('#2CB878')) if k in (3, 4) else None
    cv.vl(3, 3, 9, hexc('#0E4A30')) if False else None
    cv.rect(6, 12, 4, 7, CM[2]); cv.vl(6, 12, 18, CM[4]); cv.rect(2, 19, 12, 4, CM[2]); cv.hl(2, 13, 19, CM[5]); cv.rect(11, 14, 3, 3, C['WA'] if frame else C['RD'])
    snow(cv, 28, .7); cv.outline(C['K1']); return cv
def cy_gel(frame):
    """生体ゲルの水たまり（24x6・sink=0）: 光ってゆらぐ"""
    cv = Cv(24, 6); cv.ell(12, 3, 11.5, 2.8, GL[0]); cv.ell(12, 3, 10, 2.2, GL[1]); cv.ell(11, 3, 7, 1.4, GL[2]); cv.ell(10, 2, 3, .8, GL[3])
    for k in range(3): cv.p(5 + k * 6 + (frame * 2 + k) % 3, 3 - k % 2, GL[3] if (k + frame) % 2 == 0 else GL[4])
    cv.p(14 + frame % 3, 2, GL[4]); cv.p(4, 4, GL[0]); cv.hl(9, 15, 1 if frame != 1 else 2, GL[2])
    if frame == 1: cv.p(12, 0, GL[3])
    cv.outline(hexc('#06201A')); return cv
def cy_frost():
    cv = Cv(20, 16); 
    def spike(x, w, h, lean):
        for y in range(h):
            t = y / max(1, h - 1); ww = max(1, round(w * (1 - t) ** .8)); cx = x + round(lean * t * 3)
            for xx in range(cx - ww // 2, cx - ww // 2 + ww): cv.p(xx, 15 - y, FR[5] if xx == cx - ww // 2 else FR[4] if xx < cx else FR[2] if xx - cx < ww // 2 else FR[1])
    for (x, w, h, l) in ((3, 4, 9, -1), (7, 5, 13, -1), (11, 6, 15, 0), (15, 4, 10, 1), (18, 3, 6, 1), (1, 3, 5, -1), (9, 4, 8, 1)): spike(x, w, h, l)
    cv.hl(0, 19, 15, FR[4]); cv.hl(2, 17, 14, FR[3]); cv.outline(C['K1']); return cv
def cy_tank():
    cv = Cv(18, 30)
    for x in range(1, 17):
        t = (x - 1) / 15; cv.vl(x, 5, 28, CM[5] if t < .12 else CM[4] if t < .3 else CM[3] if t < .6 else CM[2] if t < .85 else CM[1])
    cv.ell(9, 6, 8, 3, CM[4]); cv.ell(8, 5, 5, 1.5, CM[5]); cv.rect(7, 0, 4, 4, CM[2]); cv.hl(7, 10, 0, CM[5]); cv.rect(11, 2, 6, 2, CM[3]); cv.rect(15, 2, 2, 5, CM[3])
    for y in (12, 26): cv.hl(1, 16, y, CM[1]); cv.hl(1, 5, y + 1, CM[5])
    cv.rect(5, 15, 8, 9, C['K1']); cv.rect(6, 16, 6, 7, hexc('#08243C')); cv.rect(6, 19, 6, 4, C['B3']); cv.hl(6, 11, 19, C['C2']); cv.p(7, 17, C['B2'])
    cv.rect(2, 8, 3, 2, C['LT']); cv.rect(13, 8, 3, 2, C['WA']) if False else None
    snow(cv, 30, .8); speck(cv, 31, 40, 1, 14, 16, 28, [FR[5], FR[4], FR[3]])
    cv.rect(1, 28, 16, 2, CM[0]); cv.outline(C['K1']); return cv
def cy_cart():
    cv = Cv(24, 22); cv.rect(1, 7, 20, 2, CM[5]); cv.hl(1, 20, 7, FR[5]); cv.rect(1, 15, 20, 2, CM[4]); cv.hl(1, 20, 15, FR[5]); cv.vl(2, 7, 19, CM[4]); cv.vl(19, 7, 19, CM[2])
    cv.rect(3, 1, 3, 6, GL[2]); cv.rect(3, 1, 3, 2, GL[3]); cv.vl(3, 1, 6, GL[4]); cv.rect(8, 2, 2, 5, FR[4]); cv.p(8, 2, FR[5]); cv.rect(12, 4, 5, 3, CM[1]); cv.hl(12, 16, 4, CM[4]); cv.p(14, 5, C['C1'])
    cv.rect(4, 10, 6, 5, C['WH']); cv.hl(4, 9, 10, FR[5]); cv.rect(6, 11, 2, 3, C['WA']) if False else None; cv.hl(5, 8, 12, C['WA']); cv.vl(6, 11, 13, C['WA'])
    cv.rect(12, 10, 6, 5, GL[1]); cv.hl(12, 17, 10, GL[3]); cv.rect(13, 11, 4, 3, GL[2])
    cv.rect(21, 1, 2, 19, CM[3]); cv.vl(21, 1, 19, CM[5]); cv.hl(20, 23, 1, CM[5])
    for x in (4, 18): cv.ell(x, 20, 2, 2, C['K0']); cv.p(x, 20, CM[4])
    snow(cv, 32, .7); cv.outline(C['K1']); return cv

# ---- 天井の飾り（原点は上の中央）
def hx_light(frame):
    cv = Cv(30, 8); cv.rect(0, 0, 30, 2, HX[3]); cv.hl(0, 29, 0, HX[5]); cv.rect(2, 2, 26, 5, HX[2]); cv.hl(2, 27, 2, HX[4])
    cv.rect(4, 3, 22, 4, C['CR'] if frame else hexc('#C8E8E4')); cv.hl(4, 25, 3, C['WH']); cv.hl(4, 25, 6, hexc('#8CD4D0') if frame else hexc('#6AB0B4'))
    for x in (9, 15, 21): cv.vl(x, 3, 6, HX[3])
    for x in (1, 28): cv.rect(x, 3, 1, 3, C['OR'] if frame else OP[1])
    if frame: cv.p(2, 7, C['LT']); cv.p(27, 7, C['LT'])
    cv.outline(C['K1']); return cv
def hx_conduit():
    cv = Cv(32, 14); cv.rect(0, 0, 32, 2, HX[2]); cv.hl(0, 31, 0, HX[4])
    for x in (4, 14, 25): cv.rect(x, 1, 3, 4, HX[3]); cv.hl(x, x + 2, 1, HX[5])
    cv.rect(1, 4, 30, 9, HX[3]); cv.hl(1, 30, 4, HX[5]); cv.hl(1, 30, 5, HX[4]); cv.hl(1, 30, 8, HX[3]); cv.hl(1, 30, 11, HX[1]); cv.hl(1, 30, 12, HX[0])
    for x in (8, 20): cv.rect(x, 3, 3, 10, HX[2]); cv.vl(x, 3, 12, HX[5]); cv.vl(x + 2, 3, 12, HX[0])
    cv.rect(11, 6, 8, 4, C['K1']); cv.rect(12, 7, 6, 2, C['C1']); cv.hl(12, 17, 7, C['C2']); cv.rect(23, 6, 6, 4, C['K1']); cv.rect(24, 7, 4, 2, C['B2'])
    for x in (2, 30): hexbolt(cv, x - 1, 6, HX[5], HX[1])
    cv.outline(C['K1']); return cv
def hx_cables(frame):
    cv = Cv(24, 20); cv.rect(0, 0, 24, 3, HX[2]); cv.hl(0, 23, 0, HX[4]); cv.hl(0, 23, 2, HX[0])
    K = [hexc(c) for c in ('#1A2234', '#3E4A6A', '#7C8FAE')]
    for k, x in enumerate((3, 8, 14, 20)):
        L = 9 + (k * 5) % 8
        for q in range(L): 
            xx = x + round(math.sin(q * .35 + frame * 1.2 + k) * (q / 7)); cv.p(xx, 3 + q, [K[2], hexc('#38C9CB'), hexc('#F08A3C'), K[2]][k] if q % 4 < 3 else K[1]); cv.p(xx + 1, 3 + q, K[1] if q % 2 else K[0])
        xe = x + round(math.sin((L - 1) * .35 + frame * 1.2 + k) * ((L - 1) / 7))
        cv.rect(xe - 1, 3 + L, 4, 3, HX[3]); cv.hl(xe - 1, xe + 2, 3 + L, HX[5]); cv.p(xe, 6 + L, C['C2'] if (k + frame) % 2 == 0 else C['B3'])
    cv.outline(C['K1']); return cv
def hx_crane(frame):
    cv = Cv(12, 38); cv.rect(1, 0, 10, 4, HX[3]); cv.hl(1, 10, 0, HX[5]); cv.rect(4, 3, 4, 3, HX[2])
    for q in range(22):
        sw = round(math.sin(frame * math.pi) * q / 12); x = 6 + sw
        if q % 4 < 2: cv.rect(x - 1, 6 + q, 3, 2, HX[4]); cv.p(x - 1, 6 + q, HX[5]); cv.p(x + 1, 6 + q, HX[1])
        else: cv.rect(x, 6 + q, 1, 2, HX[2])
    sw = round(math.sin(frame * math.pi) * 22 / 12); x = 6 + sw
    cv.rect(x - 3, 27, 7, 4, HX[3]); cv.hl(x - 3, x + 3, 27, HX[5]); cv.rect(x - 1, 31, 3, 3, HX[2])
    cv.line(x, 34, x - 3, 36, HX[5]); cv.line(x + 1, 34, x + 4, 36, HX[4]); cv.line(x - 3, 36, x - 1, 37, HX[5]); cv.line(x + 4, 36, x + 2, 37, HX[4]); cv.hl(x - 3, x + 3, 28, C['LT'])
    cv.outline(C['K1']); return cv
def hx_arm():
    cv = Cv(18, 34); cv.rect(3, 0, 12, 4, HX[3]); cv.hl(3, 14, 0, HX[5]); cv.ell(9, 6, 4, 4, HX[4]); cv.ell(8, 5, 2, 2, HX[5]); cv.p(9, 6, C['C1'])
    cv.line(9, 9, 6, 19, HX[2]); cv.line(10, 9, 7, 19, HX[3]); cv.line(11, 9, 8, 19, HX[2]); cv.line(8, 9, 5, 19, HX[4])
    cv.ell(6, 20, 3, 3, HX[4]); cv.p(5, 19, HX[5]); cv.p(6, 20, C['WA'])
    cv.line(7, 22, 11, 28, HX[2]); cv.line(8, 22, 12, 28, HX[3]); cv.line(6, 22, 10, 28, HX[4])
    cv.line(11, 28, 8, 33, HX[5]); cv.line(12, 28, 15, 33, HX[4]); cv.line(8, 33, 9, 33, HX[5]); cv.line(15, 33, 14, 33, HX[4]); cv.rect(10, 27, 3, 3, HX[3])
    haz(cv, 8, 24, 3, 1)
    cv.outline(C['K1']); return cv
def cy_icicle(w=14, h=34, seed=1, big=True):
    r = rng(seed); cv = Cv(w, h); cx = w // 2
    for y in range(h):
        t = y / (h - 1); ww = max(1, round((w - 1) * (1 - t) ** .75)) if y > 2 else w - 1; x0 = cx - ww // 2 + (r.randint(-1, 1) if y > 6 and y % 5 == 0 else 0)
        for k in range(ww):
            u = k / max(1, ww - 1); cv.p(x0 + k, y, FR[5] if k == 0 and y > 1 else FR[4] if u < .3 else FR[3] if u < .6 else FR[2] if u < .85 else FR[1])
    for y in range(4, h - 3, 4): cv.p(cx, y, FR[5]); cv.p(cx, y + 1, FR[4])
    for x in range(0, w): cv.p(x, 0, FR[4]); cv.p(x, 1, FR[3]) if x % 3 else None
    cv.outline(C['K1']); return cv
def cy_pipe():
    cv = Cv(32, 14); cv.rect(0, 0, 32, 2, CM[2]); cv.hl(0, 31, 0, CM[4])
    for x in (5, 25): cv.rect(x, 1, 3, 4, CM[3]); cv.hl(x, x + 2, 1, CM[5])
    cv.rect(1, 4, 30, 8, CM[3]); cv.hl(1, 30, 4, CM[5]); cv.hl(1, 30, 5, CM[4]); cv.hl(1, 30, 10, CM[1]); cv.hl(1, 30, 11, CM[0])
    for x in (10, 18): cv.rect(x, 3, 3, 9, CM[2]); cv.vl(x, 3, 11, CM[5]); cv.vl(x + 2, 3, 11, CM[0])
    r = rng(33)
    for x in range(1, 31): 
        if r.rand() < .75: cv.p(x, 4, FR[5]); cv.p(x, 5, FR[4]) if r.rand() < .6 else None
    for (x, h) in ((4, 3), (13, 4), (22, 2), (28, 3)): 
        for q in range(h): cv.p(x, 12 + q, FR[5] if q == 0 else FR[4] if q < h - 1 else FR[3])
    speck(cv, 34, 20, 1, 5, 30, 11, [FR[5], FR[4]]); cv.outline(C['K1']); return cv
def cy_light(frame):
    cv = Cv(28, 8); cv.rect(1, 0, 26, 2, CM[3]); cv.hl(1, 26, 0, CM[5]); cv.rect(3, 2, 22, 4, CM[1]); 
    col = hexc('#E4F6FF') if frame == 0 else hexc('#7090A8'); cv.rect(4, 3, 20, 3, col)
    if frame == 0: cv.hl(5, 22, 3, C['WH'])
    else:
        for x in (9, 10, 16, 17, 18): cv.vl(x, 3, 5, CM[1])
    for x in (9, 16): cv.vl(x, 2, 5, CM[0]) if frame == 0 else None
    cv.rect(0, 2, 2, 3, CM[2]); cv.rect(26, 2, 2, 3, CM[2]); speck(cv, 35, 8, 3, 0, 25, 2, [FR[5]]); cv.hl(5, 8, 0, FR[5]); cv.hl(19, 23, 0, FR[4])
    cv.outline(C['K1']); return cv
def cy_drip(frame):
    cv = Cv(8, 22); cv.rect(1, 0, 6, 3, FR[2]); cv.hl(1, 6, 0, FR[5]); cv.rect(2, 3, 4, 2, FR[3]); cv.p(2, 3, FR[5]); cv.rect(3, 5, 2, 1, FR[4])
    if frame == 0: cv.rect(3, 6, 2, 2, FR[4]); cv.p(3, 6, FR[5])
    elif frame == 1: cv.rect(3, 6, 2, 4, FR[4]); cv.p(3, 6, FR[5]); cv.p(3, 10, FR[3]); cv.p(4, 11, FR[3])
    elif frame == 2: cv.rect(3, 12, 2, 3, FR[4]); cv.p(3, 12, FR[5]); cv.p(3, 15, FR[3]); cv.p(3, 6, FR[3]); cv.p(4, 7, FR[3])
    else: cv.p(1, 19, FR[4]); cv.p(6, 19, FR[4]); cv.p(3, 20, FR[5]); cv.p(4, 20, FR[3]); cv.p(2, 21, FR[3]); cv.p(5, 21, FR[3])
    cv.outline(C['K1']); return cv
def build_d45():
    def F(name, frames, ms=1000, sink=2): add(name, frames, [frames[0].w // 2, frames[0].h - 1 - sink], ms)
    def Ce(name, frames, ms=1000): add(name, frames, [frames[0].w // 2, 1], ms)
    add('dn_ent3', [d_ent_hx(i) for i in range(2)], [24, 55], 450); add('dn_ent4', [d_ent_cy(i) for i in range(2)], [24, 55], 450)
    add('dn_exit3', [d_exit_hx(i) for i in range(2)], [22, 22], 500); add('dn_exit4', [d_exit_cy(i) for i in range(2)], [22, 22], 500)
    add('dn_door_s', [d_door_hx()], [0, 0]); add('dn_door_f', [d_door_ice()], [0, 0])
    add('dn_sw0_3', [d_power_hx(False, 0)], [16, 38]); add('dn_sw1_3', [d_power_hx(True, i) for i in range(3)], [16, 38], 140)
    add('dn_sw0_4', [d_valve_cy(False, 0)], [16, 38]); add('dn_sw1_4', [d_valve_cy(True, i) for i in range(3)], [16, 38], 180)
    add('dn_sw0_4b', [d_frz_cy(False, 0)], [16, 38]); add('dn_sw1_4b', [d_frz_cy(True, i) for i in range(3)], [16, 38], 300)
    add('dn_chest3', [d_chest_hx(i) for i in range(2)], [18, 26], 520); add('dn_chest4', [d_chest_cy(i) for i in range(2)], [18, 26], 520)
    add('dn_note3', [d_note_hx(i) for i in range(2)], [14, 34], 380); add('dn_note4', [d_note_cy(i) for i in range(2)], [14, 34], 380)
    add('dn_guard6', [d_guard_maint(i) for i in range(2)], [18, 14], 380); add('dn_guard7', [d_guard_jelly(i) for i in range(2)], [12, 10], 300)
    add('dn_guard8', [d_guard_deep(i) for i in range(2)], [26, 17], 420); add('dn_turret', [d_turret(i) for i in range(2)], [13, 13], 400)
    F('hx_crate', [hx_crate()]); F('hx_crate_b', [hx_crate_b()]); F('hx_drum', [hx_drum()]); F('hx_cart', [hx_cart()], sink=1); F('hx_drone', [hx_drone()], sink=1)
    F('hx_beacon', [hx_beacon(i) for i in range(2)], 600, sink=0); F('hx_jack', [hx_jack()]); F('hx_hose', [hx_hose()], sink=1); F('hx_hatch', [hx_hatch()], sink=1)
    F('cy_capsule', [cy_capsule(i) for i in range(2)], 700); F('cy_capsule_b', [cy_capsule_b()]); F('cy_bed', [cy_bed()], sink=1); F('cy_monitor', [cy_monitor(i) for i in range(2)], 500, sink=1)
    F('cy_gel', [cy_gel(i) for i in range(3)], 420, sink=0); F('cy_frost', [cy_frost()]); F('cy_tank', [cy_tank()]); F('cy_cart', [cy_cart()], sink=1)
    Ce('hx_light', [hx_light(i) for i in range(2)], 900); Ce('hx_conduit', [hx_conduit()]); Ce('hx_cables', [hx_cables(i) for i in range(2)], 700); Ce('hx_crane', [hx_crane(i) for i in range(2)], 1100); Ce('hx_arm', [hx_arm()])
    Ce('cy_icicle', [cy_icicle(14, 34, 1)]); Ce('cy_icicle_s', [cy_icicle(8, 16, 2)]); Ce('cy_pipe', [cy_pipe()]); Ce('cy_light', [cy_light(i) for i in range(2)], 700); Ce('cy_drip', [cy_drip(i) for i in range(4)], 300)
# <<D45 END>>
# <<D678 BEGIN>>
# ================= D6 結晶の書庫・D7 落ちた軌道塔・D8 核への回廊（dungeon 番号 5・6・7）。仕掛け・入口・番人・飾り。表と配線は src/dive3_dun.h・kDeco =================
QB = [hexc(c) for c in ('#080C26', '#16205A', '#2F48A0', '#6C92E0', '#B4D2FF', '#F2F8FF')]   # 結晶の青白（暗→明）
VI = [hexc(c) for c in ('#1E1040', '#3E2A86', '#6E52C8', '#A890F0', '#DCCFFF')]               # 結晶の紫
GB = [hexc(c) for c in ('#0C101E', '#222A3E', '#414C66', '#66728C', '#8E9AB4')]               # 灯っていない結晶のくすんだ灰青
WW = [hexc(c) for c in ('#160C08', '#331E12', '#5C3A20', '#8A5A32', '#B88450')]               # 古い木
LE = [hexc(c) for c in ('#220E0E', '#4A1C1A', '#7A3228', '#B05A44')]                          # 革の背表紙
BR = [hexc(c) for c in ('#1C1410', '#4A3822', '#8A6A3A', '#C8A460', '#F0DCA0')]               # 真鍮
PN = [hexc(c) for c in ('#12161E', '#2C323E', '#4E5866', '#7C8896', '#B0BAC6', '#E6ECF0')]   # 塔の白灰のパネル
WM = [hexc(c) for c in ('#5A280C', '#B85A18', '#F0A24C', '#FFDC98')]                          # 窓の暖色
WR = [hexc(c) for c in ('#4A1006', '#A82810', '#E85A20', '#FF9C50')]                          # 警告の赤橙
EL = [hexc(c) for c in ('#7A5A00', '#E8BC18', '#FFF058', '#FFFFD8')]                          # 電光の黄
FL = [hexc(c) for c in ('#10050E', '#260A24', '#46123E', '#6C1E5C', '#94307A', '#BE4E9A')]   # 核の肉（暗→明）
CY = [hexc(c) for c in ('#083A44', '#16888E', '#3CD4DA', '#B4FFF8')]                          # 核のシアン
NG = [hexc(c) for c in ('#6A4806', '#C48E14', '#F8D048', '#FFF4B8')]                          # 核の金
BO = [hexc(c) for c in ('#3A2A30', '#7A6468', '#B8A49C', '#E6D8C8')]                          # 骨
KF = hexc('#06020A')                                                                           # 肉の輪郭
def bx(cv, x, y, w, h, r):
    """光が左上から当たる平らな箱（r は 5 段）"""
    cv.rect(x, y, w, h, r[2]); cv.hl(x, x + w - 1, y, r[4]); cv.vl(x, y, y + h - 1, r[3]); cv.hl(x, x + w - 1, y + h - 1, r[0]); cv.vl(x + w - 1, y, y + h - 1, r[1])
def poly(cv, pts, c):
    from PIL import ImageDraw
    m = Image.new('L', (cv.w, cv.h), 0); ImageDraw.Draw(m).polygon([(float(a), float(b)) for a, b in pts], fill=255); cv.a[np.array(m) > 0] = (*c, 255)
def flipv(cv): o = Cv(cv.w, cv.h); o.a = cv.a[::-1].copy(); return o
def glint(cv, x, y, c=None):
    c = c or C['WH']; cv.p(x, y, c)
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)): cv.p(x + dx, y + dy, QB[4] if c == C['WH'] or c == QB[5] else c)
def cryst(cv, cx, by, w, h, R, lean=0, ridge=True, edge=None, sho=.7):
    """多面の結晶 1 本: 左の面が明るく右が暗い。先は尖る。足元 by・中心 cx。R は 6 段（暗→明）"""
    hw = w / 2; sh = by - h * sho; tip = (cx + lean, by - h); xl = cx - hw * .3; xr = cx + hw * .3
    L = (cx - hw, by); Ls = (cx - hw, sh); Rs = (cx + hw, by - h * .64); Rb = (cx + hw, by)
    poly(cv, [L, Ls, tip, Rs, Rb], R[3])
    poly(cv, [L, Ls, tip, (xl + lean * .2, by)], R[4])
    poly(cv, [(xr, by), tip, Rs, Rb], R[2])
    poly(cv, [Ls, tip, (cx - hw * .15 + lean * .5, sh + (by - sh) * .08)], R[5])
    if ridge:
        cv.line(round(xl), round(by), round(tip[0]), round(tip[1]), R[1]); cv.line(round(xr), round(by), round(tip[0]), round(tip[1]), R[1])
        cv.line(round(cx - hw), round(sh), round(tip[0]), round(tip[1]), R[5])
        cv.line(round(cx - hw) + 1, round(by) - 1, round(cx - hw) + 1, round(sh) + 2, R[5])
    if edge is not None:
        for (p, q) in ((L, Ls), (Ls, tip), (tip, Rs), (Rs, Rb), (Rb, L)): cv.line(round(p[0]), round(p[1]), round(q[0]), round(q[1]), edge)
def dcryst(cv, cx, cy, w, h, R, edge=None):
    """両端が尖った浮かぶ結晶: 左の面が明るく右が暗い。上と下の三角の面で多面に見せる"""
    hw = w / 2; t = (cx, cy - h / 2); b = (cx + 1, cy + h / 2); yu = cy - h / 2 + h * .3; yl = cy + h / 2 - h * .3
    UL = (cx - hw, yu + 1); UR = (cx + hw, yu - 1); LL = (cx - hw * .85, yl); LR = (cx + hw * .9, yl + 1); xl = cx - hw * .32; xr = cx + hw * .3
    poly(cv, [t, UR, LR, b, LL, UL], R[3])
    poly(cv, [UL, (xl, yu - .5), (xl, yl), LL], R[4]); poly(cv, [(xr, yu - .5), UR, LR, (xr, yl)], R[2])
    poly(cv, [t, UL, (xl, yu - .5)], R[5]); poly(cv, [t, (xl, yu - .5), (xr, yu - .5)], R[4]); poly(cv, [t, (xr, yu - .5), UR], R[3])
    poly(cv, [LL, (xl, yl), b], R[2]); poly(cv, [(xl, yl), (xr, yl), b], R[1]); poly(cv, [(xr, yl), LR, b], R[0])
    for (p, q) in (((xl, yu - .5), (xl, yl)), ((xr, yu - .5), (xr, yl)), ((xl, yu - .5), (xr, yu - .5)), ((xl, yl), (xr, yl))): cv.line(round(p[0]), round(p[1]), round(q[0]), round(q[1]), R[1])
    cv.line(round(t[0]), round(t[1]), round(UL[0]), round(UL[1]), R[5]); cv.line(round(UL[0]), round(UL[1]), round(LL[0]), round(LL[1]), R[5])
    if edge is not None:
        for (p, q) in ((t, UL), (UL, LL), (LL, b), (b, LR), (LR, UR), (UR, t)): cv.line(round(p[0]), round(p[1]), round(q[0]), round(q[1]), edge)
BKC = [(LE[2], LE[3]), (LE[1], LE[2]), (WW[3], WW[4]), (WW[2], WW[3]), (VI[1], VI[3]), (QB[2], QB[4]), (LE[3], BR[3]), (BR[1], BR[3])]
def book_row(cv, x0, x1, yb, r, hmin=6, hmax=9):
    """棚に並ぶ本の列（足元 yb）。背に金の帯"""
    x = x0
    while x < x1 - 1:
        w = int(r.randint(2, 4)); h = int(r.randint(hmin, hmax + 1)); c, hi = BKC[r.randint(0, len(BKC))]; w = min(w, x1 - x)
        lean = 1 if r.rand() < .08 else 0
        cv.rect(x, yb - h - lean, w, h + lean, c); cv.vl(x, yb - h - lean, yb - 1, hi)
        if w > 2 and r.rand() < .6: cv.hl(x, x + w - 1, yb - h + 1, BR[3])
        if r.rand() < .4: cv.hl(x, x + w - 1, yb - 2, BR[2])
        x += w + (1 if r.rand() < .25 else 0)

# ---- 入口・出口（48x56 / 44x44）
def d_ent_lib(frame):
    """D6 書庫の塔の戸口（48x56・原点は下の中央）: 結晶の棚が立つ戸口・左右の書架と本・梁から生える結晶が脈打つ・暗い奥には棚の影"""
    cv = Cv(48, 56); r = rng(61); f = frame
    cv.rect(1, 12, 46, 43, WW[1]); cv.rect(3, 14, 42, 41, WW[2]); cv.hl(1, 46, 12, WW[4]); cv.hl(1, 46, 13, WW[3]); cv.vl(1, 12, 54, WW[3]); cv.vl(46, 14, 54, WW[0]); cv.vl(45, 14, 54, WW[1])
    cv.rect(12, 20, 24, 35, QB[0]); cv.ell(24, 22, 12, 6, QB[0])
    for y in range(21, 55):
        t = (y - 21) / 33; cv.hl(13, 34, y, (int(8 + 26 * t), int(12 + 36 * t), int(38 + 78 * t)))
    for (x, y0, h) in ((16, 30, 22), (24, 34, 18), (31, 28, 24)): cv.vl(x, y0, y0 + h, QB[1]); cv.vl(x + 1, y0, y0 + h, QB[0])
    for y in (34, 42, 50): cv.hl(14, 33, y, QB[1])
    cv.ell(24, 53, 9, 2, QB[3]); cv.ell(24, 53, 5, 1, QB[4])
    cv.vl(12, 22, 54, WW[4]); cv.vl(35, 22, 54, WW[0])
    for (x0, x1) in ((4, 11), (37, 44)):
        for yb in (26, 34, 42, 50): book_row(cv, x0, x1, yb, r, 5, 7); cv.hl(x0, x1 - 1, yb, WW[4]); cv.hl(x0, x1 - 1, yb + 1, WW[0])
    cv.rect(2, 4, 44, 9, WW[3]); cv.hl(2, 45, 4, WW[4]); cv.hl(2, 45, 5, WW[3]); cv.hl(2, 45, 12, WW[0]); cv.rect(4, 6, 40, 4, WW[1])
    for k in range(5): cv.p(5 + k * 9, 7, BR[3]); cv.p(6 + k * 9, 7, BR[1])
    g = QB[5] if f == 0 else QB[4]; g2 = QB[4] if f == 0 else QB[3]; R = [QB[0], QB[1], QB[2], g2, g, C['WH']]
    cryst(cv, 8, 6, 8, 13, R, -1); cryst(cv, 24, 8, 12, 18, R, 0); cryst(cv, 40, 6, 8, 12, R, 1)
    for (x, y) in ((3, 3), (14, 1), (33, 2), (44, 4)): glint(cv, x, y, g) if (x + f) % 2 == 0 else cv.p(x, y, QB[4])
    for x in (6, 41):
        cv.rect(x, 51, 2, 3, BR[2]); cv.p(x, 51, BR[4]); cv.rect(x - 1, 54, 4, 1, BR[1]); cv.p(x, 49, WM[3] if f == 0 else WM[2]); cv.p(x, 48, WM[2] if f == 0 else WM[1]); cv.p(x + f, 50, WM[3])
    cv.outline(C['K1']); return cv
def d_ent_tw(frame):
    """D7 裂けた円筒の口（48x56・原点は下の中央）: 裂けた塔の断面・曲がったパネル・奥の居住区の窓・上の警告灯が点滅・垂れるケーブルの火花"""
    cv = Cv(48, 56); f = frame
    cv.rect(2, 10, 44, 45, PN[2]); cv.rect(4, 12, 40, 43, PN[3]); cv.hl(2, 45, 10, PN[5]); cv.hl(3, 44, 11, PN[4]); cv.vl(2, 10, 54, PN[5]); cv.vl(3, 10, 54, PN[4]); cv.vl(45, 10, 54, PN[0]); cv.vl(44, 12, 54, PN[1])
    for y in range(14, 54, 8): cv.hl(4, 43, y, PN[1]); cv.hl(4, 43, y + 1, PN[4])
    cv.rect(9, 18, 30, 37, PN[0]); cv.rect(10, 19, 28, 36, hexc('#0C1018'))
    for k in range(5): cv.hl(10 + k, 37 - k, 19 + k, hexc('#161C28'))
    for x in (12, 17, 22, 27, 32):
        cv.rect(x - 1, 24, 6, 9, PN[1]); cv.rect(x, 25, 4, 7, WM[1]); cv.rect(x, 25, 3, 5, WM[2]); cv.vl(x, 25, 29, WM[3]); cv.hl(x, x + 3, 28, WM[1]); cv.hl(x - 1, x + 4, 24, PN[3])
        cv.rect(x, 36, 4, 3, WM[0]); cv.hl(x, x + 3, 36, WM[1])
    for y in range(40, 54): t = (y - 40) / 13; cv.hl(11, 36, y, (int(16 + 30 * t), int(18 + 24 * t), int(28 + 16 * t)))
    cv.hl(11, 36, 54, PN[2])
    for (x, h, d) in ((9, 9, 1), (13, 5, 1), (35, 7, -1), (38, 11, -1), (32, 4, -1)):
        for k in range(h): cv.p(x + d * (k // 3), 19 + k, PN[4] if k < 2 else PN[3]); cv.p(x + d * (k // 3) + d, 19 + k, PN[1])
    cv.rect(6, 3, 36, 8, PN[3]); cv.hl(6, 41, 3, PN[5]); cv.hl(6, 41, 4, PN[4]); cv.hl(6, 41, 10, PN[0]); cv.rect(8, 5, 32, 4, C['K0'])
    for k in range(4):
        on = (k + f) % 2 == 0
        for i, (dx, dy) in enumerate(((0, 0), (1, 1), (2, 2), (1, 3), (0, 4))):
            cv.p(11 + k * 7 + dx, 5 + dy, (WR[3] if i != 2 else C['CR']) if on else PN[2])
            if on: cv.p(12 + k * 7 + dx, 5 + dy, WR[2])
    cv.rect(21, 0, 6, 3, WR[2] if f == 0 else WR[1]); cv.p(22, 0, C['CR'] if f == 0 else WR[2])
    if f == 0: cv.p(19, 1, WR[1]); cv.p(28, 1, WR[1])
    for yy in range(52, 55):
        for xx in range(4, 44): cv.p(xx, yy, WR[2] if ((xx - yy) // 3) % 2 == 0 else C['K1'])
    for (x, y) in ((5, 14), (42, 14), (5, 48), (42, 48), (5, 30), (42, 30)): cv.p(x, y, PN[5]); cv.p(x + 1, y, PN[2])
    for q in range(8): cv.p(40 + round(math.sin(q * .6 + f * 1.4)), 20 + q, PN[3] if q % 2 else PN[1])
    cv.p(40, 28, EL[3] if f == 0 else EL[1]); cv.p(41, 29, EL[2] if f == 0 else C['K0']); cv.p(39, 29, EL[2] if f else C['K0'])
    cv.outline(C['K1']); return cv
def d_ent_co(frame):
    """D8 脈打つ肉の洞の口（48x56・原点は下の中央）: 厚い肉の唇・血管の発光（シアンと金）が脈で明滅・奥は深い赤紫"""
    cv = Cv(48, 56); f = frame
    cv.ell(24, 36, 23, 20, FL[0]); cv.rect(1, 34, 46, 21, FL[0])
    sph(cv, 24, 34, 22, 20, FL[1:]); cv.rect(2, 40, 44, 15, FL[2])
    for y in range(40, 55):
        for x in range(2, 46):
            if (x * 3 + y * 5) % 11 == 0: cv.p(x, y, FL[1])
            if (x * 7 + y * 3) % 17 == 0: cv.p(x, y, FL[3])
    cv.ell(24, 36, 14, 16, FL[0]); cv.rect(10, 36, 28, 19, FL[0])
    cv.ell(24, 37, 12, 14, hexc('#18061A')); cv.rect(12, 37, 24, 18, hexc('#18061A')); cv.ell(24, 42, 9, 11, hexc('#260C26')); cv.ell(24, 47, 6, 7, hexc('#3C1236'))
    cv.hl(8, 40, 54, FL[2])
    for k in range(40):
        a = math.pi * (1.04 + k / 40 * .92); x = 24 + 14.5 * math.cos(a); y = 38 + 17 * math.sin(a)
        cv.p(x, y, FL[5] if k < 14 else FL[4] if k < 28 else FL[3]); cv.p(x + 1, y + 1, FL[3] if k < 28 else FL[2])
    pulse = CY[3] if f == 0 else CY[2]; pulse2 = NG[3] if f == 0 else NG[2]
    for (x0, y0, dx) in ((6, 40, 1), (4, 28, 1), (42, 38, -1), (44, 26, -1), (14, 52, 1), (34, 52, -1)):
        cy_ = (x0 // 2) % 2 == 0
        for q in range(16):
            x = x0 + dx * (round(math.sin(q * .55 + x0) * 2) + q // 4); y = y0 - q
            cv.p(x, y, pulse if (q + f * 2) % 6 < 4 else (CY[2] if cy_ else NG[2])) if cy_ else cv.p(x, y, pulse2 if (q + f * 2) % 6 < 4 else NG[2]); cv.p(x + dx, y, CY[1] if cy_ else NG[1])
    for (x, y) in ((8, 20), (40, 18), (24, 12), (16, 14), (33, 14)):
        cv.p(x, y, pulse2)
        if f == 0: cv.p(x, y + 1, NG[1])
    for x in (12, 20, 28, 36): cv.vl(x, 24, 24 + (3 if (x // 4 + f) % 2 else 5), FL[3]); cv.p(x, 24 + (4 if (x // 4 + f) % 2 else 6), CY[2])
    cv.outline(KF); return cv
def d_exit_lib(frame):
    """D6 出口（44x44・原点は中心）: 木枠の丸窓。真鍮の輪・青白い結晶の光の環が脈打つ"""
    cv = Cv(44, 44); f = frame
    cv.ell(22, 22, 21, 21, C['K1']); cv.ell(22, 22, 20, 20, WW[2]); cv.ell(22, 22, 17, 17, WW[3]); cv.ell(22, 22, 15, 15, BR[1]); cv.ell(22, 22, 14, 14, BR[2]); cv.ell(22, 22, 12, 12, QB[0])
    for k in range(16): a = k * math.pi / 8; x = 22 + 18.5 * math.cos(a); y = 22 + 18.5 * math.sin(a); cv.p(x, y, WW[4]); cv.p(x + 1, y, WW[1])
    for k in range(40): a = k * math.pi / 20; cv.p(22 + 14.5 * math.cos(a), 22 + 14.5 * math.sin(a), BR[4] if math.cos(a) + math.sin(a) < 0 else BR[1])
    col = QB[5] if f == 0 else QB[4]; col2 = QB[4] if f == 0 else QB[3]
    for y in range(11, 34):
        for x in range(11, 34):
            if (x - 22) ** 2 + (y - 22) ** 2 <= 100: cv.p(x, y, (int(10 + 14 * (y - 11) / 22), int(16 + 26 * (y - 11) / 22), int(48 + 60 * (y - 11) / 22)))
    for k in range(72): a = k * math.pi / 36; cv.p(22 + 11.4 * math.cos(a), 22 + 11.4 * math.sin(a), col if k % 8 < 5 else col2)
    cv.vl(22, 12, 32, BR[2]); cv.hl(12, 32, 22, BR[2])
    cryst(cv, 22, 29, 8, 12, [QB[0], QB[1], QB[2], col2, col, C['WH']], 0); glint(cv, 16, 16, col)
    cv.outline(C['K1']); return cv
def d_exit_tw(frame):
    """D7 出口（44x44・原点は中心）: 円い装甲ハッチ。白灰のパネル・赤橙の警告縞の輪・ハンドル・赤い灯が交互に点滅"""
    cv = Cv(44, 44); f = frame
    cv.ell(22, 22, 21, 21, C['K1']); cv.ell(22, 22, 20, 20, PN[2]); cv.ell(22, 22, 19, 19, PN[3])
    for k in range(60):
        a = k * math.pi / 30
        for rr in (16, 17): cv.p(22 + rr * math.cos(a), 22 + rr * math.sin(a), WR[2] if (k // 3) % 2 == 0 else C['K1'])
    cv.ell(22, 22, 15, 15, PN[1]); cv.ell(22, 22, 13, 13, PN[2]); cv.ell(22, 22, 11, 11, PN[3]); cv.ell(21, 21, 8, 8, PN[4])
    for k in range(10): a = k * math.pi / 5; x = 22 + 19 * math.cos(a); y = 22 + 19 * math.sin(a); cv.p(x, y, PN[5]); cv.p(x + 1, y, PN[1])
    for k in range(3):
        a = k * 2.094 - .3 + f * .1; cv.line(22, 22, 22 + 10 * math.cos(a), 22 + 10 * math.sin(a), PN[1]); cv.line(21, 21, 21 + 10 * math.cos(a), 21 + 10 * math.sin(a), PN[5])
    cv.ell(22, 22, 4, 4, PN[2]); cv.ell(21, 21, 2, 2, PN[5]); cv.p(23, 23, PN[0])
    cv.rect(19, 2, 6, 3, WR[2] if f == 0 else WR[0]); cv.p(20, 2, C['CR'] if f == 0 else WR[1])
    cv.rect(19, 39, 6, 3, WR[0] if f == 0 else WR[2]); cv.p(20, 39, WR[1] if f == 0 else C['CR'])
    cv.line(10, 12, 15, 9, PN[1]); cv.line(30, 33, 34, 27, PN[0])
    cv.outline(C['K1']); return cv
def d_exit_co(frame):
    """D8 出口（44x44・原点は中心）: 肉の環の瞳孔。シアンと金の光が脈で開閉する"""
    cv = Cv(44, 44); f = frame
    cv.ell(22, 22, 21, 21, FL[0]); sph(cv, 22, 22, 20, 20, FL[1:]); cv.ell(22, 22, 14, 14, FL[1]); sph(cv, 22, 22, 13, 13, FL[1:5])
    rr0 = 7 if f == 0 else 6
    for k in range(10):
        a = k * math.pi / 5 + .2
        for rr in range(rr0 + 3, 17): cv.p(22 + rr * math.cos(a), 22 + rr * math.sin(a), (CY[2] if k % 2 else NG[2]) if (rr + f + k) % 3 else (CY[1] if k % 2 else NG[1]))
    cv.ell(22, 22, rr0 + 2, rr0 + 2, NG[1]); cv.ell(22, 22, rr0 + 1, rr0 + 1, NG[2]); cv.ell(22, 22, rr0, rr0, CY[1]); cv.ell(22, 22, rr0 - 2, rr0 - 2, CY[2]); cv.ell(22, 22, rr0 - 4, rr0 - 4, CY[3]); cv.p(20, 20, C['WH'])
    for k in range(20): a = math.pi * (1.0 + k / 20 * .7); cv.p(22 + 19.5 * math.cos(a), 22 + 19.5 * math.sin(a), FL[5])
    cv.outline(KF); return cv

# ---- 扉（48x48・縦に並べて上下がつながる。y は 48 で一巡）
def d_door_lib():
    """D6 結晶の扉: 古い木と書架の板に結晶の脈が走る。中央に多面の結晶の錠。縦に 48 で一巡する"""
    cv = Cv(48, 48); cv.rect(0, 0, 48, 48, WW[2])
    for x in range(5, 43, 7): cv.vl(x, 0, 47, WW[1]); cv.vl(x + 1, 0, 47, WW[3])
    cv.rect(0, 0, 5, 48, WW[1]); cv.rect(43, 0, 5, 48, WW[0]); cv.vl(0, 0, 47, WW[4]); cv.vl(1, 0, 47, WW[3]); cv.vl(4, 0, 47, WW[0]); cv.vl(43, 0, 47, WW[0]); cv.vl(47, 0, 47, WW[0])
    for y in (0, 16, 32): cv.hl(5, 42, y, WW[0]); cv.hl(5, 42, y + 1, WW[4]); cv.hl(5, 42, y + 2, WW[3]); cv.hl(5, 42, y + 3, WW[1])
    for y in range(8, 48, 16):
        for x in (8, 38): cv.p(x, y, BR[4]); cv.p(x + 1, y, BR[1]); cv.p(x, y + 1, BR[2])
    for x0 in (10, 33):
        for q in range(48):
            xx = x0 + round(math.sin(q * math.pi / 12 + x0) * 2); cv.p(xx, q, QB[4] if q % 6 < 4 else QB[3]); cv.p(xx + 1, q, QB[2])
            if q % 2: cv.p(xx - 1, q, QB[1])
    for (x, y) in ((14, 9), (30, 41), (36, 14), (12, 36)): cv.p(x, y, C['WH']); cv.p(x + 1, y, QB[4])
    cv.rect(15, 14, 18, 20, WW[0]); cv.rect(16, 15, 16, 18, QB[0])
    cryst(cv, 24, 32, 12, 17, [QB[0], QB[1], QB[2], QB[3], QB[4], C['WH']], 0)
    cv.hl(16, 31, 15, WW[4]); cv.vl(16, 15, 32, WW[3]); cv.hl(16, 31, 32, WW[0]); glint(cv, 20, 21, QB[5])
    for (x, y) in ((17, 16), (30, 16), (17, 31), (30, 31)): cv.p(x, y, BR[4])
    cv.outline(C['K1']); return cv
def d_door_bulk():
    """D7 隔壁: 白灰の厚いパネル・リブ・リベット・赤橙の警告縞の帯。縦に 48 で一巡する"""
    cv = Cv(48, 48); cv.rect(0, 0, 48, 48, PN[3])
    cv.rect(0, 0, 5, 48, PN[2]); cv.rect(43, 0, 5, 48, PN[1]); cv.vl(0, 0, 47, PN[5]); cv.vl(1, 0, 47, PN[4]); cv.vl(47, 0, 47, PN[0]); cv.vl(4, 0, 47, PN[0]); cv.vl(43, 0, 47, PN[0])
    for y in (0, 24): cv.hl(5, 42, y, PN[0]); cv.hl(5, 42, y + 1, PN[5]); cv.hl(5, 42, y + 2, PN[2])
    for y in (5, 29): bx(cv, 8, y, 32, 13, [PN[1], PN[4], PN[3], PN[4], PN[4]]); cv.rect(9, y + 1, 30, 11, PN[3])
    for y in range(48): cv.p(23, y, PN[1]); cv.p(24, y, PN[5]) if y % 24 > 2 else None
    for y in (4, 12, 20, 28, 36, 44):
        for x in (2, 45): cv.p(x, y, PN[5]); cv.p(x + 1, y, PN[1])
    for y0 in (19, 43):
        for yy in range(y0, y0 + 5 if y0 == 19 else 48):
            for xx in range(5, 43): cv.p(xx, yy, WR[2] if ((xx - yy + 24) // 4) % 2 == 0 else C['K1'])
        cv.hl(5, 42, y0, WR[3])
    for y in (12, 36): cv.rect(19, y - 2, 10, 10, C['K1']); cv.rect(20, y - 1, 8, 8, PN[1]); cv.ell(24, y + 3, 3, 3, WR[1]); cv.ell(24, y + 3, 2, 2, WR[2]); cv.p(23, y + 2, WR[3]); cv.p(24, y + 3, C['CR'])
    for (x, y) in ((10, 8), (36, 8), (10, 32), (36, 32), (10, 16), (36, 16), (10, 40), (36, 40)): cv.p(x, y, PN[5]); cv.p(x + 1, y, PN[1])
    cv.outline(C['K1']); return cv
def d_door_core():
    """D8 核の扉: 脈打つ肉の膜。縦に走る血管がシアンと金に光る。中央で肉が合わさる。縦に 48 で一巡する"""
    cv = Cv(48, 48)
    for y in range(48):
        for x in range(48):
            dx = (x - 23.5) / 24; i = 3 if abs(dx) < .3 else 2 if abs(dx) < .7 else 1
            n = math.sin(y * 2 * math.pi / 48 * 2 + x * .35) + math.sin(y * 2 * math.pi / 48 * 3 - x * .5)
            if n > 1.1: i += 1
            elif n < -1.2: i -= 1
            cv.p(x, y, FL[max(0, min(5, i))])
    cv.rect(0, 0, 5, 48, FL[1]); cv.rect(43, 0, 5, 48, FL[0]); cv.vl(0, 0, 47, FL[4]); cv.vl(1, 0, 47, FL[3]); cv.vl(4, 0, 47, FL[0]); cv.vl(43, 0, 47, FL[0]); cv.vl(47, 0, 47, FL[0])
    for y in range(48):
        s = round(math.sin(y * 2 * math.pi / 24) * 1.5); cv.p(23 + s, y, FL[0]); cv.p(24 + s, y, FL[0]); cv.p(22 + s, y, FL[4]); cv.p(25 + s, y, FL[1])
    for (x0, ph, c1, c2, hi) in ((9, 0, CY[2], CY[1], CY[3]), (15, 6, NG[2], NG[1], NG[3]), (32, 3, NG[2], NG[1], NG[3]), (38, 9, CY[2], CY[1], CY[3])):
        for y in range(48):
            x = x0 + round(math.sin((y + ph) * 2 * math.pi / 24) * 2); lit = ((y + ph * 2) % 12) < 7
            cv.p(x, y, c1 if lit else c2); cv.p(x + 1, y, c2 if lit else FL[1])
            if (y + ph * 2) % 12 == 3: cv.p(x, y, hi)
    cv.ell(24, 24, 7, 9, FL[0]); sph(cv, 24, 24, 6, 8, FL[1:]); cv.ell(24, 24, 3, 5, CY[1]); cv.ell(24, 24, 2, 4, CY[2]); cv.vl(24, 21, 27, CY[3]); cv.p(23, 22, C['WH'])
    cv.outline(KF); return cv

# ---- 仕掛けの盤（32x40・原点 [16,38]）
def d_gen_tw(on, frame):
    """D7 発電機（止まっている / 回っている）: 横置きの円筒の発電機・警告縞の台・赤い灯。回っている: ローターが回り黄の電光が走る"""
    cv = Cv(32, 40); f = frame
    cv.rect(2, 34, 28, 4, PN[1]); cv.hl(2, 29, 34, PN[4]); cv.hl(2, 29, 37, PN[0])
    for yy in range(35, 37):
        for xx in range(3, 29): cv.p(xx, yy, WR[2] if ((xx - yy) // 3) % 2 == 0 else C['K1'])
    cv.rect(2, 14, 28, 19, PN[2]); cv.rect(2, 14, 28, 3, PN[4]); cv.hl(2, 29, 14, PN[5]); cv.rect(2, 30, 28, 3, PN[0]); cv.vl(2, 14, 32, PN[4]); cv.vl(29, 14, 32, PN[0])
    cv.rect(3, 20, 26, 6, PN[3]); cv.hl(3, 28, 20, PN[5])
    for x in (7, 24): cv.vl(x, 14, 32, PN[1]); cv.vl(x + 1, 14, 32, PN[4])
    cv.rect(10, 17, 12, 11, C['K1']); cv.rect(11, 18, 10, 9, C['K0'])
    if on:
        cx, cy = 16, 22
        for k in range(3):
            a = k * 2.094 + f * .7; cv.line(cx, cy, cx + 4 * math.cos(a), cy + 4 * math.sin(a), EL[2]); cv.line(cx + 1, cy, cx + 1 + 4 * math.cos(a), cy + 4 * math.sin(a), EL[1])
        cv.ell(cx, cy, 1.5, 1.5, EL[3])
        for k in range(8): cv.p(11 + (k * 3 + f * 5) % 10, 19 + (k * 5) % 7, EL[3] if k % 2 else EL[2])
        r = rng(80 + f)
        for _ in range(5): cv.p(r.randint(3, 29), r.randint(2, 12), EL[3] if r.rand() < .5 else EL[2])
        cv.rect(14, 9, 4, 5, PN[2]); cv.vl(16, 5, 9, EL[2]); cv.p(15, 4 - f % 2, EL[3]); cv.p(17, 3 + f % 2, EL[2])
    else:
        for k in range(3): a = k * 2.094 + .5; cv.line(16, 22, 16 + 4 * math.cos(a), 22 + 4 * math.sin(a), PN[2])
        cv.ell(16, 22, 1.5, 1.5, PN[1])
    cv.rect(24, 7, 5, 6, PN[3]); cv.hl(24, 28, 7, PN[5]); cv.rect(25, 9, 3, 3, WR[0] if on else WR[2]); cv.p(25, 9, WR[1] if on else WR[3])
    cv.rect(5, 7, 12, 7, PN[2]); cv.hl(5, 16, 7, PN[4]); cv.vl(5, 7, 13, PN[4]); cv.rect(6, 9, 10, 3, C['K0']); cv.hl(7, 14, 10, EL[1] if on else WR[0])
    cv.outline(C['K1']); return cv
def d_res_co(on, frame):
    """D8 共鳴の盤（止まっている / 鳴っている）: 地面から生えた肉の台に、円盤の器官。鳴っている: 同心の輪がシアンと金で広がる"""
    cv = Cv(32, 40); f = frame
    cv.ell(16, 36, 14, 3, FL[0]); cv.ell(16, 35, 12, 3, FL[2]); cv.hl(8, 24, 33, FL[3])
    cv.rect(11, 22, 10, 14, FL[2]); cv.vl(11, 22, 35, FL[4]); cv.vl(12, 22, 35, FL[3]); cv.vl(20, 22, 35, FL[0]); cv.vl(19, 22, 35, FL[1])
    for y in (26, 31): cv.hl(12, 19, y, FL[1])
    cv.ell(16, 14, 14, 12, FL[0]); sph(cv, 16, 14, 13, 11, FL[1:]); cv.ell(16, 14, 9, 8, FL[0])
    if on:
        cols = ((CY[3], CY[2]), (NG[3], NG[2]), (CY[2], CY[1]))
        for k in range(3):
            rr = (k * 3 + f * 3) % 9 + 1
            for i in range(40): a = i * math.pi / 20; cv.p(16 + rr * math.cos(a), 14 + rr * .85 * math.sin(a), cols[k][0] if i % 5 < 3 else cols[k][1])
        cv.ell(16, 14, 2, 2, NG[3]); cv.p(15, 13, C['WH'])
        for (x, y) in ((3, 4), (29, 5), (2, 20), (30, 20)): cv.p(x, y, CY[3] if (x + f) % 2 else NG[3])
    else:
        cv.ell(16, 14, 6, 5, FL[1]); cv.ell(16, 14, 4, 3, FL[3]); cv.ell(16, 14, 2, 1.5, FL[2]); cv.p(15, 13, FL[5])
        for i in range(8): a = i * math.pi / 4; cv.p(16 + 8 * math.cos(a), 14 + 7 * math.sin(a), CY[0])
    for (x, y) in ((6, 22), (26, 24)): cv.p(x, y, FL[5]); cv.p(x + 1, y + 1, FL[3])
    cv.outline(KF); return cv

# ---- 結晶（D6 の主役）。約 26x34・原点は中心 [13,17]
def d_crystal(on, frame):
    """割れた多面の結晶が台座の上に浮く。灯っていない: くすんだ灰青。灯った: 明るい青白・内側の核が脈動し、周囲に小さな光点が漂う"""
    cv = Cv(26, 34); f = frame
    cv.rect(5, 28, 16, 5, WW[2]); cv.hl(5, 20, 28, WW[4]); cv.vl(5, 28, 32, WW[3]); cv.hl(5, 20, 32, WW[0]); cv.vl(20, 28, 32, WW[1]); cv.rect(8, 26, 10, 2, WW[3]); cv.hl(8, 17, 26, WW[4])
    cv.hl(5, 20, 29, BR[2] if on else BR[1]); cv.p(5, 29, BR[4] if on else BR[2])
    R = [QB[0], QB[1], QB[2], QB[3], QB[4], C['WH']] if on else [GB[0], GB[1], GB[2], GB[3], GB[4], GB[4]]
    dcryst(cv, 13, 13, 17, 24, R, R[0])
    cv.line(5, 15, 20, 10, R[0]); cv.line(6, 16, 21, 11, R[1]); cv.line(11, 20, 16, 22, R[0]); cv.line(14, 11, 17, 7, R[0])
    for x in range(6, 12): cv.p(x, 15 if x > 8 else 16, R[4])
    dcryst(cv, 3, 21, 4, 8, R, R[0]); dcryst(cv, 23, 22, 4, 9, R, R[0])
    if on:
        pul = f % 3
        cv.ell(13, 15, 2 + pul * .8, 3 + pul * .8, QB[4]); cv.ell(13, 15, 1 + pul * .5, 2 + pul * .5, C['WH'])
        for (x, y, ph) in ((3, 6, 0), (23, 8, 1), (9, 2, 2), (18, 3, 0), (2, 15, 1), (24, 17, 2), (6, 26, 1), (21, 27, 0)):
            if (ph + f) % 3 == 0: glint(cv, x, y, QB[5])
            elif (ph + f) % 3 == 1: cv.p(x, y, QB[4])
        for x in range(7, 20): cv.p(x, 25, QB[3] if (x + f) % 3 else QB[5])
    else:
        cv.ell(13, 15, 2, 3, GB[1]); cv.p(12, 13, GB[4]); cv.p(13, 14, GB[3])
    cv.outline(C['K1']); return cv

# ---- 宝箱（36x28・原点 [18,26]）
def d_chest_lib(frame):
    """D6 結晶の櫃: 古い木と革で作られた箱の蓋から結晶が生える。縁の真鍮と、結晶の光が脈打つ"""
    cv = Cv(36, 28); f = frame
    cv.rect(2, 12, 32, 14, WW[2]); cv.hl(2, 33, 12, WW[4]); cv.vl(2, 12, 25, WW[3]); cv.vl(33, 12, 25, WW[0]); cv.hl(2, 33, 25, WW[0])
    for x in range(7, 31, 6): cv.vl(x, 13, 24, WW[1]); cv.vl(x + 1, 13, 24, WW[3])
    cv.rect(2, 17, 32, 3, LE[2]); cv.hl(2, 33, 17, LE[3]); cv.hl(2, 33, 19, LE[0])
    for x in range(4, 33, 4): cv.p(x, 18, BR[3])
    cv.rect(2, 8, 32, 5, WW[3]); cv.hl(2, 33, 8, WW[4]); cv.hl(2, 33, 12, WW[0])
    for x in (2, 31): cv.rect(x, 8, 3, 18, BR[2]); cv.vl(x, 8, 25, BR[4]); cv.vl(x + 2, 8, 25, BR[0]); cv.p(x + 1, 11, BR[4]); cv.p(x + 1, 21, BR[4])
    cv.rect(15, 14, 6, 8, BR[1]); cv.rect(16, 15, 4, 6, BR[3]); cv.rect(17, 17, 2, 3, C['K1']); cv.hl(15, 20, 14, BR[4])
    g = QB[5] if f == 0 else QB[4]; g2 = QB[4] if f == 0 else QB[3]; R = [QB[0], QB[1], QB[2], g2, g, C['WH']]
    cryst(cv, 9, 9, 8, 14, R, -2, True, QB[0]); cryst(cv, 19, 9, 11, 20, R, 1, True, QB[0]); cryst(cv, 28, 9, 6, 11, [QB[0], VI[1], VI[2], VI[3], VI[4], C['WH']], 2, True, QB[0])
    for (x, y) in ((6, 3), (18, 1), (31, 2), (14, 5)): glint(cv, x, y, g) if (x + f) % 2 == 0 else cv.p(x, y, g2)
    cv.outline(C['K1']); return cv
def d_chest_tw(frame):
    """D7 工具箱兼ケース: 白灰の硬いケース。赤橙の把手・留め金・黄の荷札・稲妻の印"""
    cv = Cv(36, 28); f = frame
    cv.rect(2, 9, 32, 17, PN[3]); cv.hl(2, 33, 9, PN[5]); cv.vl(2, 9, 25, PN[4]); cv.vl(33, 9, 25, PN[1]); cv.hl(2, 33, 25, PN[0]); cv.rect(2, 22, 32, 3, PN[2])
    cv.rect(2, 3, 32, 7, PN[2]); cv.hl(2, 33, 3, PN[5]); cv.hl(2, 33, 4, PN[4]); cv.hl(2, 33, 9, PN[0])
    for x in (7, 14, 21, 28): cv.vl(x, 12, 21, PN[2]); cv.vl(x + 1, 12, 21, PN[4])
    for x in (2, 31): cv.rect(x, 3, 3, 23, PN[4]); cv.vl(x, 3, 25, PN[5]); cv.vl(x + 2, 3, 25, PN[1]); cv.p(x + 1, 6, PN[0]); cv.p(x + 1, 20, PN[0])
    cv.rect(11, 0, 14, 4, C['K1']); cv.rect(12, 1, 12, 3, WR[1]); cv.hl(12, 23, 1, WR[3]); cv.hl(12, 23, 3, WR[0])
    cv.rect(14, 12, 8, 8, C['K1']); cv.rect(15, 13, 6, 6, PN[1]); cv.rect(16, 14, 4, 4, WR[2] if f == 0 else WR[1]); cv.p(16, 14, WR[3] if f == 0 else WR[2])
    cv.rect(5, 13, 6, 7, EL[1]); cv.hl(5, 10, 13, EL[3]); cv.line(8, 14, 6, 17, C['K1']); cv.line(6, 17, 9, 17, C['K1']); cv.line(9, 17, 7, 20, C['K1'])
    cv.rect(26, 13, 5, 3, WR[2]); cv.hl(26, 30, 13, WR[3])
    if f: cv.p(5, 1, C['WH']); cv.p(4, 2, EL[3]); cv.p(6, 2, EL[3]); cv.p(5, 3, C['WH']); cv.p(30, 7, C['WH'])
    cv.outline(C['K1']); return cv
def d_chest_co(frame):
    """D8 脈打つ殻の卵: 肉の巣に立つ大きな卵。亀裂から金の光が漏れ、殻の上半分がゆっくり持ち上がる。脇に小さな卵"""
    cv = Cv(36, 28); f = frame % 2; lift = 2 * f
    cv.ell(18, 25, 17, 3, FL[0]); cv.ell(18, 24, 15, 3, FL[2]); cv.hl(6, 28, 22, FL[4]); cv.hl(9, 25, 23, FL[3])
    for (x, y, r) in ((5, 21, 3.5), (31, 22, 3)): sph(cv, x, y, r, r + 1.5, FL[1:]); cv.p(x - 1, y - 2, FL[5])
    e = Cv(36, 28); sph(e, 18, 14, 10, 12, FL[1:])
    for (x, y) in ((12, 7), (15, 4), (22, 5), (14, 11), (24, 12), (13, 18), (23, 19), (18, 21)): e.p(x, y, FL[5] if x < 16 else FL[3]); e.p(x + 1, y + 1, FL[3] if x < 16 else FL[1])
    cut = 11
    for y in range(28):
        for x in range(36):
            if e.a[y, x, 3] == 0: continue
            if y < cut: cv.p(x, y - lift, tuple(e.a[y, x, :3]))
            else: cv.p(x, y, tuple(e.a[y, x, :3]))
    for x in range(9, 28):
        if e.a[cut, x, 3] or e.a[cut - 1, x, 3]:
            yy = cut - 1 + round(math.sin(x * 1.1) * .8)
            for y in range(cut - lift - 1, cut + 1): cv.p(x, y, NG[2] if y == cut - lift - 1 + (x % 2) * 0 else NG[3] if (x + y) % 3 == 0 else NG[1])
            cv.p(x, yy - lift, NG[3]); cv.p(x, cut, NG[1] if f else FL[1])
    for (x, y, d) in ((16, 12, 1), (22, 18, -1)):
        for q in range(6): cv.p(x + d * (q % 2), y + q, CY[2] if q % 2 else CY[3]); cv.p(x + d * (q % 2) + d, y + q, CY[1])
    for (x, y) in ((7, 3), (28, 5), (18, 0)):
        if f: cv.p(x, y, NG[3]); cv.p(x + 1, y + 1, CY[3])
    cv.outline(KF); return cv
# ---- 記録の端末（28x36・原点 [14,34]）
def d_note_lib(frame):
    """D6 書見台の結晶板: 木の書見台に斜めの結晶の板が載り、青白い文字の光が流れる。足元に本"""
    cv = Cv(28, 36); f = frame
    cv.rect(11, 20, 6, 14, WW[2]); cv.vl(11, 20, 33, WW[3]); cv.vl(16, 20, 33, WW[0]); cv.rect(4, 32, 20, 3, WW[2]); cv.hl(4, 23, 32, WW[4]); cv.hl(4, 23, 34, WW[0])
    cv.rect(7, 29, 14, 3, WW[3]); cv.hl(7, 20, 29, WW[4])
    poly(cv, [(3, 20), (25, 20), (23, 5), (5, 3)], QB[0]); poly(cv, [(4, 19), (24, 19), (22, 6), (6, 4)], QB[2]); poly(cv, [(5, 18), (13, 18), (12, 6), (7, 5)], QB[3])
    cv.hl(3, 24, 20, BR[3]); cv.hl(3, 24, 21, BR[1]); cv.line(3, 20, 5, 3, BR[3]); cv.line(25, 20, 23, 5, BR[1])
    for k in range(4):
        L = 13 if (k + f) % 3 else 8; cv.hl(7 + k % 2, 4 + L + k % 2, 8 + k * 3, QB[5] if k % 2 == 0 else QB[4])
    cv.hl(7, 20, 18, QB[5] if f else QB[4])
    cryst(cv, 22, 14, 4, 7, [QB[0], QB[1], QB[2], QB[3], QB[4], C['WH']], 1, False)
    cv.rect(5, 27, 5, 2, LE[2]); cv.hl(5, 9, 27, LE[3])
    if f: glint(cv, 6, 4, QB[5])
    cv.outline(C['K1']); return cv
def d_note_tw(frame):
    """D7 壁面端末: 白灰の壁に付く暖色の画面と警告の灯・ボタン列"""
    cv = Cv(28, 36); f = frame
    cv.rect(3, 4, 22, 30, C['K1']); cv.rect(4, 5, 20, 28, PN[3]); cv.hl(4, 23, 5, PN[5]); cv.vl(4, 5, 32, PN[4]); cv.vl(23, 5, 32, PN[1]); cv.hl(4, 23, 32, PN[0])
    cv.rect(6, 8, 16, 13, C['K0']); cv.rect(7, 9, 14, 11, WM[0])
    for k in range(4): L = 11 if (k + f) % 3 else 6; cv.hl(8, 7 + L, 10 + k * 2 + (k > 1), WM[3] if k % 2 == 0 else WM[2])
    cv.hl(8, 19, 19, WM[3] if f else WM[2])
    for k in range(4): cv.rect(6 + k * 4, 24, 3, 2, [PN[1], WR[2], PN[1], EL[1]][k]); cv.p(6 + k * 4, 24, [PN[4], WR[3], PN[4], EL[3]][k])
    cv.rect(6, 28, 8, 3, PN[1]); cv.hl(6, 13, 28, PN[4]); cv.rect(17, 28, 5, 3, WR[1] if f else WR[2]); cv.p(17, 28, WR[3])
    cv.rect(2, 33, 24, 2, PN[0]); cv.line(23, 4, 26, 0, PN[3]); cv.p(26, 0, EL[2] if f else EL[0])
    for (x, y) in ((5, 6), (22, 6), (5, 31), (22, 31)): cv.p(x, y, PN[5])
    cv.outline(C['K1']); return cv
def d_note_co(frame):
    """D8 核の信号を映す結節: 床から立つ肉の茎の先に光る瘤。内側に信号の波形がシアンと金で流れる"""
    cv = Cv(28, 36); f = frame
    cv.ell(14, 33, 12, 3, FL[0]); cv.ell(14, 32, 10, 2, FL[2])
    for y in range(18, 33):
        w = 3 + (y - 18) // 4; cv.hl(14 - w, 14 + w, y, FL[2]); cv.p(14 - w, y, FL[4]); cv.p(15 - w, y, FL[3]); cv.p(14 + w, y, FL[0]); cv.p(13 + w, y, FL[1])
    for (x, y) in ((9, 24), (18, 27), (12, 30)): cv.p(x, y, CY[2] if (x + f) % 2 else NG[2])
    cv.ell(14, 11, 12, 11, FL[0]); sph(cv, 14, 11, 11, 10, FL[1:]); cv.ell(14, 11, 8, 7, FL[0]); cv.ell(14, 11, 7, 6, hexc('#1A0818'))
    for x in range(8, 21):
        k = (x - 8 + f * 4) % 13; y = 11 - (4 if k == 4 else -3 if k == 5 else 2 if k == 3 else 0)
        cv.p(x, y, CY[3] if k < 7 else CY[2])
        if k in (4, 5): cv.p(x, y + 1, CY[1])
    for x in range(8, 21): cv.p(x, 14, NG[1] if (x + f) % 3 else NG[2])
    cv.hl(9, 11, 8, NG[3] if f else NG[2])
    for (x, y) in ((6, 4), (22, 5), (3, 13)): cv.p(x, y, FL[5])
    cv.outline(KF); return cv

# ---- 番人（原点は中心。暗い海でも見分けが付くよう縁を明るい光で囲う）
def rotpts(pts, cx, cy, a):
    ca, sa = math.cos(a), math.sin(a); return [(cx + (x - cx) * ca - (y - cy) * sa, cy + (x - cx) * sa + (y - cy) * ca) for x, y in pts]
def d_guard_lib(frame):
    """書庫の司書機（D6）: 真鍮の浮かぶ学者。胸に開いた光る本・結晶の眼・背に結晶。36x32・原点は中心"""
    cv = Cv(36, 32); b = frame % 2; R = [QB[0], QB[1], QB[2], QB[4] if b else QB[3], QB[5] if b else QB[4], C['WH']]
    for k in range(5): cv.p(15 + k, 27 + (k + b) % 2, QB[4]); cv.p(16 + k % 3, 29 + b, QB[3])
    cryst(cv, 8, 16, 6, 13, R, -1, False); cryst(cv, 28, 16, 6, 11, R, 1, False)
    for k, (sx, dx) in enumerate(((9, -1), (27, 1))):   # 腕
        o = b if k == 0 else 1 - b
        cv.line(sx, 14, sx + dx * 2, 21 + o, BR[1]); cv.line(sx + 1, 14, sx + dx * 2 + 1, 21 + o, BR[3]); cv.rect(sx + dx * 2 - 2, 21 + o, 5, 4, LE[2]); cv.hl(sx + dx * 2 - 2, sx + dx * 2 + 2, 21 + o, LE[3]); cv.hl(sx + dx * 2 - 2, sx + dx * 2 + 2, 23 + o, BR[3])
    sph(cv, 18, 17, 9, 11, [BR[0], BR[1], BR[2], BR[3], BR[4]])
    for y in (11, 24): cv.hl(10, 26, y, BR[1]); cv.hl(10, 18, y + 1, BR[4])
    cv.rect(13, 14, 10, 8, C['K1']); cv.rect(14, 15, 4, 6, C['CR']); cv.rect(19, 15, 4, 6, C['BN']); cv.vl(18, 14, 21, BR[1])
    for y in (16, 18, 20): cv.hl(14, 16, y, QB[2]); cv.hl(20, 22, y, QB[3] if b else QB[2])
    cv.hl(14, 22, 14, QB[5] if b else QB[4])
    sph(cv, 18, 6, 6, 5, [BR[0], BR[1], BR[2], BR[3], BR[4]]); cv.ell(18, 6, 4, 3, C['K0']); cv.ell(19, 6, 3, 2, QB[4]); cv.ell(19, 6, 1.5, 1.5, C['WH']); cv.p(17, 5, QB[3])
    for x in (13, 18, 23): cryst(cv, x, 2, 3, 5, R, 0, False)
    cv.outline(C['K1']); 
    for (x, y) in ((3, 4), (33, 6), (2, 20), (34, 22), (18, 0)): glint(cv, x, y, QB[5]) if (x + b) % 2 else cv.p(x, y, QB[3])
    return cv
def d_guard_debris(frame):
    """漂う破片（D7）: 折れた梁と装甲板が回りながら漂う。割れ口が熱で赤橙に光る。32x24・原点は中心"""
    cv = Cv(32, 24); a = -.28 if frame % 2 == 0 else .22
    beam = rotpts([(3, 9), (20, 7), (24, 9), (27, 12), (23, 15), (19, 14), (3, 15)], 16, 12, a)
    poly(cv, beam, PN[2]); poly(cv, rotpts([(3, 9), (20, 7), (22, 9), (3, 11)], 16, 12, a), PN[4])
    poly(cv, rotpts([(4, 14), (18, 13), (3, 15)], 16, 12, a), PN[1])
    for k in range(4): x, y = rotpts([(6 + k * 4, 12)], 16, 12, a)[0]; cv.p(x, y, PN[5]); cv.p(x + 1, y, PN[1])
    for pts in (rotpts([(23, 9), (27, 12), (23, 15), (24, 12)], 16, 12, a),):
        for (x, y) in pts: cv.p(x, y, WR[3]); cv.p(x - 1, y, WR[2])
    plate = rotpts([(18, 15), (29, 17), (25, 22), (17, 20)], 16, 12, -a * 1.6)
    poly(cv, plate, PN[3]); poly(cv, [plate[0], plate[1], ((plate[0][0] + plate[1][0]) / 2, (plate[0][1] + plate[1][1]) / 2 + 2)], PN[5])
    for (x, y) in plate[1:3]: cv.p(x, y, WR[3])
    for i, (x, y) in enumerate(((5, 4), (28, 6), (2, 17), (30, 14), (10, 21))):
        if (i + frame) % 2: cv.p(x, y, WR[3]); cv.p(x + 1, y, WR[2])
        else: cv.p(x, y, EL[2])
    cv.outline(C['K1']); return cv
def d_guard_cable(frame):
    """ケーブルの蛇（D7）: 千切れたケーブルが身をくねらせる。先の端子から黄の火花が飛ぶ。40x26・原点は中心"""
    cv = Cv(40, 26); b = frame % 2; pts = []
    for i in range(14):
        t = i / 13; x = 33 - t * 27; y = 13 + math.sin(t * 6.2 + b * 1.6) * 6 * (.4 + t * .6); pts.append((x, y))
    for i, (x, y) in enumerate(pts):
        rr = 3 if i > 1 else 2.5
        cv.ell(x, y, rr, rr, C['K0']); cv.ell(x - .3, y - .3, rr - .8, rr - .8, PN[1] if i % 3 else WR[1]); cv.p(x - 1, y - 1, PN[3] if i % 3 else WR[3])
    for i in range(0, 14, 3): x, y = pts[i]; cv.p(x, y - 2, EL[2]); cv.p(x + 1, y - 2, EL[1])
    hx, hy = pts[0]
    cv.rect(int(hx) + 1, int(hy) - 4, 6, 8, PN[2]); cv.vl(int(hx) + 1, int(hy) - 4, int(hy) + 3, PN[4]); cv.hl(int(hx) + 1, int(hx) + 6, int(hy) - 4, PN[5]); cv.rect(int(hx) + 2, int(hy) - 2, 4, 4, C['K0']); cv.p(int(hx) + 3, int(hy) - 1, WR[3]) ; cv.p(int(hx) + 4, int(hy), WR[2])
    for k in (-3, 3): cv.rect(int(hx) + 7, int(hy) + k - 1, 3, 2, EL[1]); cv.p(int(hx) + 9, int(hy) + k - 1, EL[3])
    tx, ty = pts[-1]
    for k in range(4): cv.line(tx, ty, tx - 3 - k + b, ty + (k - 2) * 2, [EL[1], WR[2], PN[3], EL[2]][k])
    r = rng(100 + b)
    for _ in range(6): cv.p(r.randint(0, 39), r.randint(1, 24), EL[3] if r.rand() < .5 else EL[2])
    for (dx, dy) in ((11, -3), (12, 2), (12, -1)): cv.p(int(hx) + dx - 1 + b, int(hy) + dy, EL[3])
    cv.outline(C['K1']); return cv
def d_guard_core(frame):
    """核の守り手（D8）: 肉質の殻をかぶった丸い体。前が開いて光る核が見える。骨の棘・脚の触手・光る眼。40x36・原点は中心"""
    cv = Cv(40, 36); b = frame % 2
    for k, x in enumerate((8, 15, 25, 32)):   # 脚（触手）
        for q in range(9): cv.p(x + round(math.sin(q * .7 + b * 1.7 + k) * 2), 26 + q, FL[4] if q % 3 else CY[2]); cv.p(x + 1 + round(math.sin(q * .7 + b * 1.7 + k) * 2), 26 + q, FL[2])
    for (x, h) in ((8, 6), (14, 9), (20, 10), (26, 9), (32, 6)):   # 背の骨の棘
        for q in range(h): cv.p(x - (q < 2) , 5 - q + (4 if x in (8, 32) else 0), BO[3] if q < h - 3 else BO[2]); cv.p(x + 1, 5 - q + (4 if x in (8, 32) else 0), BO[1]) if q < h - 2 else None
    sph(cv, 20, 18, 17, 13, FL[1:]); cv.ell(20, 21, 11, 9, FL[0])
    for k in range(7): a = math.pi * (1.1 + k * .13); cv.p(20 + 15 * math.cos(a), 18 + 11.5 * math.sin(a), BO[2]); cv.p(20 + 14 * math.cos(a), 18 + 10.5 * math.sin(a), BO[1])
    r = 6 + b; cv.ell(20, 21, r + 3, r + 2, CY[0]); cv.ell(20, 21, r + 1, r, NG[1]); cv.ell(20, 21, r - 1, r - 2, NG[2]); cv.ell(20, 21, r - 3, r - 3, NG[3]); cv.ell(20, 21, max(1, r - 5), max(1, r - 5), C['WH'])
    for k in range(8): a = k * math.pi / 4 + b * .4; cv.p(20 + (r + 4) * math.cos(a), 21 + (r + 3) * math.sin(a), CY[3] if k % 2 else CY[2])
    for x in (9, 31): cv.ell(x, 12, 2, 2, C['K0']); cv.p(x, 12, CY[3]); cv.p(x - 1 if x < 20 else x + 1, 11, C['WH'])
    for x in range(8, 33, 4): cv.p(x, 7 + abs(x - 20) // 5, FL[5])
    cv.outline(C['K1']); return cv
def d_guard_larva(frame):
    """信号の子（D13・異星の生き物）: 渦を巻く半透明の幼生。大きな金の眼・透けるひれ・体を囲んで回る光の輪（シアンと金）と光の粒。44x44・原点は中心"""
    f = frame % 2
    VB = [hexc(c) for c in ('#140C40', '#2C1C78', '#5C3CBC', '#9C80F0', '#D8CCFF')]
    body = Cv(44, 44); pts = []
    for i in range(24): a = -.7 - i * .22; r = 13.5 - i * .38; pts.append((21 + r * math.cos(a), 24 + r * .85 * math.sin(a)))
    for i in range(23, -1, -1):   # 尾の先から描く
        x, y = pts[i]; rr = max(1.3, 6.2 - i * .2)
        if i % 3 == 0 and i > 2:   # 透けるひれ（体の外側へ）
            dx, dy = x - 21, y - 24; n = math.hypot(dx, dy) or 1; L = 5 + (i % 2) * 2 + f
            for q in range(1, L + 1): body.p(x + dx / n * (rr + q * .8), y + dy / n * (rr + q * .8), CY[3] if q > L - 2 else CY[2]); body.p(x + dx / n * (rr + q * .8) + 1, y + dy / n * (rr + q * .8), VB[3]) if q % 2 == 0 else None
        sph(body, x, y, rr, rr, VB)
        body.p(x - rr * .4, y - rr * .5, VB[4])
        if i % 4 == 1: body.p(x + rr * .3, y + rr * .3, CY[2])
    hx, hy = pts[0]; sph(body, hx, hy, 8.5, 8, VB); body.p(hx - 4, hy - 5, VB[4]); body.p(hx - 3, hy - 5, VB[4]); body.p(hx - 5, hy - 4, VB[4])
    body.ell(hx + 1.5, hy - .5, 5.5, 5, C['K0']); body.ell(hx + 1.5, hy - .5, 4.8, 4.3, NG[1]); body.ell(hx + 1.5, hy - .5, 3.8, 3.3, NG[2]); body.ell(hx + 2, hy - .5, 2.4, 2.4, CY[3]); body.ell(hx + 2, hy - .5, 1.2, 1.2, C['K0']); body.p(hx, hy - 2, C['WH']); body.p(hx + 4, hy + 1, NG[3])
    for k in range(3): body.line(hx - 5 - k, hy - 7 + k, hx - 9 - k * 2, hy - 11 + k * 2, CY[2] if k % 2 else VB[4]); body.p(hx - 9 - k * 2, hy - 11 + k * 2, CY[3])
    body.outline(hexc('#0A0624'))
    cv = Cv(44, 44); ph = f * math.pi / 2
    rings = ((20, 6, -.5, (CY[1], CY[2], CY[3]), CY[3]), (18, 5, .6, (NG[0], NG[1], NG[3]), NG[3]))
    def ring(front):
        for (rx, ry, tilt, cols, bead) in rings:
            for i in range(120):
                a = i * math.pi / 60; s = math.sin(a)
                if (s > 0) != front: continue
                x = rx * math.cos(a); y = ry * s; X = 22 + x * math.cos(tilt) - y * math.sin(tilt); Y = 23 + x * math.sin(tilt) + y * math.cos(tilt)
                cv.p(X, Y, cols[2] if front and abs(s) > .35 else cols[1] if front else cols[0])
                if front: cv.p(X, Y + 1, cols[1])
            a = ph + (0 if rx == 20 else 2.3); s = math.sin(a)
            if (s > 0) == front:
                x = rx * math.cos(a); y = ry * s; X = 22 + x * math.cos(tilt) - y * math.sin(tilt); Y = 23 + x * math.sin(tilt) + y * math.cos(tilt)
                cv.ell(X, Y, 1.6, 1.6, bead); cv.p(X, Y, C['WH'])
    ring(False)
    m = body.a[..., 3] > 0; cv.a[m] = body.a[m]
    ring(True)
    for (x, y, k) in ((3, 5, 0), (40, 6, 1), (4, 38, 1), (39, 39, 0), (22, 1, 1)):
        if (k + f) % 2: glint(cv, x, y, CY[3])
        else: cv.p(x, y, NG[3])
    return cv
def d_guard_fry(frame):
    """回廊の稚魚（D14・異星の生き物）: 小さな発光する魚。シアンから金へ変わる体・透ける尾びれ。22x14・原点は中心"""
    cv = Cv(22, 14); b = frame % 2
    for x in range(14, 21):   # 尾びれ
        h = int((x - 12) * .6); cv.vl(x, 7 - h + (b if x > 17 else 0), 7 + h + (b if x > 17 else 0), CY[2] if (x + b) % 2 else NG[2]); cv.p(x, 7 - h, CY[3])
    for y in range(2, 12):   # 体
        for x in range(2, 16):
            e = ((x - 8.5) / 7) ** 2 + ((y - 6.5) / 4.3) ** 2
            if e <= 1: t = (x - 2) / 13; cv.p(x, y, CY[2] if t < .35 else (CY[1] if y > 7 else CY[2]) if t < .7 else NG[2] if y < 7 else NG[1])
    for x in range(3, 12): cv.p(x, 3 + (x > 8), CY[3]) 
    cv.ell(5, 6, 1.7, 1.7, C['K0']); cv.p(4, 5, C['WH']); cv.p(5, 6, CY[3])
    cv.line(9, 3, 11, 0 + b, NG[3]); cv.line(8, 10, 10, 12 - b, NG[2]); cv.p(11, 0 + b, C['WH'])
    for k in range(3): cv.p(8 + k * 2, 6 + k % 2, CY[3] if (k + b) % 2 else NG[3])
    cv.outline(hexc('#06141C')); return cv

# ---- 床の飾り（原点は下の中央・2px 沈める）: D6 lib_・D7 tw_・D8 co_
LBR = [QB[0], QB[1], QB[2], QB[3], QB[4], C['WH']]
def tmp_blit(cv, t, x, y):
    m = t.a[..., 3] > 0; h, w = m.shape
    for yy in range(h):
        for xx in range(w):
            if m[yy, xx]: cv.p(x + xx, y + yy, tuple(t.a[yy, xx, :3]))
def cdrop(cv, cx, top, w, h, R, sho=.7):
    """天井から垂れる結晶（先が下）"""
    t = Cv(w + 4, h + 2); cryst(t, (w + 4) / 2, h + 1, w, h, R, 0, True, QB[0], sho); tmp_blit(cv, flipv(t), int(cx - (w + 4) // 2), top - 1)
def lib_shelf():
    cv = Cv(26, 60); r = rng(91)
    cv.rect(0, 2, 26, 58, WW[2]); cv.rect(3, 4, 20, 54, WW[0])
    for yb in (14, 26, 38, 50):
        cv.rect(3, yb - 9, 20, 9, WW[1]); book_row(cv, 4, 22, yb, r, 6, 9)
        cv.hl(3, 22, yb, WW[4]); cv.hl(3, 22, yb + 1, WW[2]); cv.hl(3, 22, yb + 2, WW[0])
    cv.rect(3, 51, 20, 5, WW[1]); book_row(cv, 4, 13, 56, r, 3, 4); cv.hl(3, 22, 56, WW[3])
    for y in range(2, 60): cv.p(0, y, WW[4]); cv.p(1, y, WW[3]); cv.p(24, y, WW[1]); cv.p(25, y, WW[0]); cv.p(23, y, WW[0]) if y > 3 else None
    cv.rect(0, 0, 26, 4, WW[3]); cv.hl(0, 25, 0, WW[4]); cv.hl(0, 25, 3, WW[0]); cv.hl(1, 24, 1, WW[4]); cv.rect(0, 57, 26, 3, WW[1]); cv.hl(0, 25, 57, WW[3])
    for (x, y) in ((2, 10), (23, 10), (2, 34), (23, 34)): cv.p(x, y, BR[4]); cv.p(x + 1, y, BR[1])
    cryst(cv, 19, 38, 8, 15, LBR, 1); cryst(cv, 22, 26, 5, 9, [QB[0], VI[1], VI[2], VI[3], VI[4], C['WH']], 1); cryst(cv, 8, 56, 6, 8, LBR, -1)
    glint(cv, 18, 24, QB[5]); glint(cv, 6, 46, QB[4])
    cv.outline(C['K1']); return cv
def lib_shelf_b():
    cv = Cv(40, 26); r = rng(92)
    cv.rect(2, 4, 36, 17, WW[2]); cv.hl(2, 37, 4, WW[4]); cv.vl(2, 4, 20, WW[3]); cv.hl(2, 37, 20, WW[0]); cv.vl(37, 4, 20, WW[1])
    for (x0, x1) in ((5, 14), (16, 25), (27, 36)):
        cv.rect(x0, 6, x1 - x0, 13, WW[0]); y = 7
        while y < 18:
            h = int(r.randint(2, 4)); c, hi = BKC[r.randint(0, len(BKC))]; cv.rect(x0, y, x1 - x0, h, c); cv.hl(x0, x1 - 1, y, hi); y += h
    for x in (14, 25): cv.vl(x, 4, 20, WW[3]); cv.vl(x + 1, 4, 20, WW[1])
    for (x, y, w) in ((26, 20, 8), (31, 22, 7), (22, 22, 6)): bx(cv, x, y, w, 3, [LE[0], LE[1], LE[2], LE[3], LE[3]]); cv.hl(x + 1, x + w - 2, y + 1, BR[3])
    for (x, h) in ((0, 7), (3, 5), (36, 3)): cv.vl(x, 4 + (3 - h // 2) , 4 + h, WW[3])
    cv.line(0, 6, 3, 2, WW[3]); cv.line(1, 7, 4, 3, WW[4]); cryst(cv, 13, 6, 6, 9, LBR, 1); cv.p(11, 0, QB[5]) if False else None
    glint(cv, 9, 1, QB[5]); cv.hl(1, 38, 23, WW[0])
    cv.outline(C['K1']); return cv
def lib_table():
    cv = Cv(36, 22)
    bx(cv, 0, 6, 36, 5, [WW[0], WW[1], WW[3], WW[4], WW[4]]); cv.hl(0, 35, 7, WW[4]); cv.rect(2, 11, 32, 3, WW[1]); cv.hl(2, 33, 11, WW[2])
    for x in (3, 29): bx(cv, x, 11, 4, 11, [WW[0], WW[1], WW[2], WW[3], WW[4]])
    cv.rect(4, 14, 28, 2, WW[0]); cv.hl(8, 28, 14, WW[2])
    cv.rect(5, 2, 8, 4, C['CR']); cv.hl(5, 12, 2, C['WH']); cv.rect(13, 3, 8, 3, C['CR']); cv.vl(13, 2, 5, WW[2]); cv.hl(6, 11, 3, QB[3]); cv.hl(15, 19, 4, QB[3]) ; cv.p(5, 6, LE[2])
    cv.rect(25, 3, 3, 3, BR[2]); cv.hl(25, 27, 3, BR[4]); cryst(cv, 28, 6, 6, 10, LBR, 1); cv.vl(31, 4, 5, BR[1]); cv.p(31, 3, WM[3])
    for x in (2, 34): cv.p(x, 7, BR[4])
    glint(cv, 26, 0, QB[5]); cv.outline(C['K1']); return cv
def lib_crystal():
    cv = Cv(30, 44)
    cv.ell(15, 43, 14, 2, QB[1]); cv.ell(15, 43, 10, 1, QB[3])
    VR = [QB[0], VI[1], VI[2], VI[3], VI[4], C['WH']]
    for (x, w, h, l, R) in ((6, 8, 15, -1, LBR), (24, 9, 21, 1, VR), (11, 7, 25, -1, LBR), (19, 8, 30, 1, LBR), (15, 11, 39, 0, LBR), (27, 5, 11, 1, LBR), (3, 5, 9, -1, VR)):
        cryst(cv, x, 42, w, h, R, l, True, QB[0])
    for (x, y) in ((8, 8), (22, 10), (15, 2), (4, 26), (26, 28)): glint(cv, x, y, QB[5]) if (x + y) % 3 else cv.p(x, y, QB[4])
    cv.outline(C['K1']); return cv
def lib_crystal_s():
    cv = Cv(16, 22); cv.ell(8, 21, 7, 1.5, QB[1])
    for (x, w, h, l, R) in ((4, 5, 9, -1, LBR), (12, 5, 12, 1, [QB[0], VI[1], VI[2], VI[3], VI[4], C['WH']]), (8, 7, 17, 0, LBR)): cryst(cv, x, 20, w, h, R, l, True, QB[0])
    glint(cv, 7, 5, QB[5]); cv.outline(C['K1']); return cv
def lib_books():
    cv = Cv(22, 12)
    for (x, y, w, i) in ((0, 8, 20, 0), (2, 5, 17, 3), (4, 2, 12, 5)):
        c, hi = BKC[i]; bx(cv, x, y, w, 4, [LE[0], c, c, hi, hi]); cv.vl(x + w - 2, y + 1, y + 2, C['CR']); cv.hl(x + 3, x + w - 4, y + 1, BR[3]); cv.hl(x + 3, x + w - 4, y + 2, BR[1]) if False else None
    cv.rect(18, 9, 4, 3, C['CR']); cv.hl(18, 21, 9, C['WH']); cv.p(10, 1, QB[4]); cv.p(11, 0, QB[5]); cv.vl(8, 0, 1, LE[3])
    cv.outline(C['K1']); return cv
def lib_globe():
    cv = Cv(20, 30)
    for (x0, d) in ((10, -1), (10, 1), (10, 0)): cv.line(x0, 21, x0 + d * 6, 29, WW[2]); cv.line(x0 + 1, 21, x0 + d * 6 + 1, 29, WW[1])
    cv.line(10, 21, 7, 29, WW[3]); cv.rect(8, 20, 5, 3, WW[3]); cv.hl(8, 12, 20, WW[4])
    sph(cv, 10, 11, 8, 8, [QB[0], QB[1], QB[2], QB[3], QB[4]])
    for k in range(3): cv.ell(10, 11, 8, 2 + k * 2.5, QB[0]) if False else None
    for y in (7, 11, 15): cv.hl(4 + (y == 11) * -1 , 16 + (y == 11), y, QB[1] if y != 7 else QB[2])
    for x in (7, 13): cv.vl(x, 4, 18, QB[1])
    r = rng(93)
    for _ in range(9):
        x, y = r.randint(4, 17), r.randint(4, 18)
        if (x - 10) ** 2 + (y - 11) ** 2 < 49: cv.p(x, y, C['WH']); cv.p(x + 1, y, QB[4]) if r.rand() < .4 else None
    for k in range(30): a = k * math.pi / 15; cv.p(10 + 10 * math.cos(a), 11 + 3.5 * math.sin(a) + (a > 0) * 0, BR[3] if math.sin(a) < 0 else BR[1])
    cv.vl(10, 2, 3, BR[3]); cv.p(10, 1, BR[4]); cv.outline(C['K1']); return cv
def lib_chair():
    cv = Cv(14, 22)
    bx(cv, 1, 0, 3, 14, [WW[0], WW[1], WW[2], WW[3], WW[4]]); bx(cv, 10, 3, 3, 11, [WW[0], WW[1], WW[2], WW[3], WW[3]]); bx(cv, 1, 3, 11, 3, [WW[0], WW[1], WW[2], WW[3], WW[4]]); cv.rect(5, 6, 6, 7, LE[1]) if False else None
    cv.rect(4, 6, 7, 6, LE[2]); cv.vl(4, 6, 11, LE[3]); cv.p(6, 8, BR[3]); cv.p(9, 9, BR[3])
    bx(cv, 0, 13, 14, 3, [WW[0], WW[1], LE[2], LE[3], LE[3]]); cv.rect(1, 16, 12, 1, WW[1])
    for x in (1, 11): bx(cv, x, 16, 2, 6, [WW[0], WW[1], WW[2], WW[3], WW[4]])
    cv.outline(C['K1']); return cv
def lib_chandelier(frame):
    cv = Cv(24, 30); f = frame % 2; g = QB[5] if f else QB[4]; g2 = QB[4] if f else QB[3]; R = [QB[0], QB[1], QB[2], g2, g, C['WH']]
    for y in range(0, 5): cv.p(12, y, BR[3] if y % 2 else BR[1]); cv.p(13, y, BR[1])
    cv.rect(10, 4, 5, 4, BR[2]); cv.hl(10, 14, 4, BR[4]); cv.hl(10, 14, 7, BR[0])
    for k in range(30): a = k * math.pi / 15; cv.p(12 + 10 * math.cos(a), 11 + 3 * math.sin(a), BR[3] if math.sin(a) > 0 else BR[1])
    cv.line(12, 8, 3, 11, BR[1]); cv.line(13, 8, 22, 11, BR[1])
    for (x, h, w) in ((3, 8, 4), (8, 12, 5), (12, 15, 6), (17, 11, 5), (22, 7, 4)): cdrop(cv, x, 12, w, h, R)
    cv.p(12, 12, C['WH']); 
    for (x, y) in ((3, 24), (20, 24), (12, 29), (6, 5), (19, 6)): glint(cv, x, y, g) if (x + f) % 2 else cv.p(x, y, g2)
    cv.outline(C['K1']); return cv
def lib_lantern(frame):
    cv = Cv(10, 26); f = frame % 2
    for y in range(0, 9): cv.p(5, y, BR[3] if y % 2 else BR[1])
    cv.rect(2, 8, 6, 2, BR[2]); cv.hl(2, 7, 8, BR[4]); cv.rect(3, 10, 4, 10, WM[1] if f else WM[0]); cv.rect(4, 11, 2, 7, WM[3] if f else WM[2]); cv.vl(3, 10, 19, BR[3]); cv.vl(6, 10, 19, BR[0])
    cv.rect(5, 15, 1, 3, C['CR']) if f else cv.rect(5, 16, 1, 2, WM[3]); cv.rect(2, 20, 6, 2, BR[1]); cv.hl(2, 7, 20, BR[3]); cv.p(5, 22, BR[2])
    for (x, y) in ((1, 13), (8, 15), (2, 24), (7, 24)): cv.p(x, y, WM[2] if f else WM[1])
    cv.outline(C['K1']); return cv
def lib_stal():
    cv = Cv(14, 32); cdrop(cv, 6, 1, 11, 30, LBR, .4); cdrop(cv, 11, 1, 5, 14, [QB[0], VI[1], VI[2], VI[3], VI[4], C['WH']]); cv.rect(0, 0, 14, 2, WW[1]); cv.hl(0, 13, 0, WW[3])
    glint(cv, 4, 8, QB[5]); cv.outline(C['K1']); return cv
def lib_roots():
    cv = Cv(22, 26); r = rng(94)
    for k, x0 in enumerate((3, 8, 13, 18)):
        L = 12 + (k * 5) % 12
        for q in range(L):
            x = x0 + round(math.sin(q * .45 + k * 1.3) * (1 + q / 8)); w = 3 if q < L * .4 else 2 if q < L * .75 else 1
            for i in range(w): cv.p(x + i, q, WW[3] if i == 0 else WW[1] if i == w - 1 and w > 1 else WW[2])
        if k % 2 == 0:
            xe = x0 + round(math.sin((L - 1) * .45 + k * 1.3) * (1 + (L - 1) / 8)); cryst(cv, xe, L + 5, 3, 5, LBR, 0, False) if False else cv.p(xe, L, QB[4])
    cv.rect(0, 0, 22, 2, WW[1]); cv.hl(0, 21, 0, WW[3])
    for (x, y) in ((6, 12), (16, 14), (11, 20)): cv.p(x, y, QB[4]); cv.p(x, y + 1, QB[3])
    cv.outline(C['K1']); return cv
# D7
def tw_panel():
    cv = Cv(30, 20)
    poly(cv, [(3, 19), (9, 1), (28, 4), (27, 19)], PN[2]); poly(cv, [(3, 19), (9, 1), (14, 2), (10, 19)], PN[3]); poly(cv, [(9, 1), (28, 4), (27, 6), (8, 3)], PN[5])
    cv.line(3, 19, 9, 1, PN[5]); cv.hl(3, 27, 19, PN[0]); cv.vl(27, 5, 19, PN[1]); cv.vl(26, 6, 19, PN[1])
    for y in range(8, 15):
        for x in range(8, 26):
            if ((x - y * 1) // 3) % 2 == 0 and y < 13 and y > 8: cv.p(x, y, WR[2])
            elif y in (9, 12): cv.p(x, y, C['K1']) if False else None
    for yy in range(9, 12):
        for xx in range(8, 26): cv.p(xx, yy, WR[2] if ((xx - yy) // 3) % 2 == 0 else C['K1'])
    cv.hl(8, 25, 9, WR[3])
    for (x, y) in ((11, 5), (23, 6), (11, 17), (25, 17)): cv.p(x, y, PN[5]); cv.p(x + 1, y, PN[1])
    for (x, y) in ((17, 14), (18, 14), (19, 15), (16, 15), (18, 16)): cv.p(x, y, PN[0])
    cv.line(4, 14, 9, 12, PN[0]); cv.outline(C['K1']); return cv
def tw_seat():
    cv = Cv(20, 24)
    bx(cv, 3, 1, 12, 12, [PN[0], PN[1], PN[2], PN[3], PN[4]]); cv.rect(5, 3, 8, 7, PN[1]); cv.hl(5, 12, 3, PN[3]); cv.rect(6, 0, 6, 3, PN[3]); cv.hl(6, 11, 0, PN[5])
    cv.line(5, 4, 11, 12, WR[2]); cv.line(13, 4, 7, 12, WR[1]); cv.p(9, 8, PN[5])
    bx(cv, 2, 13, 16, 4, [PN[0], PN[1], PN[2], PN[3], PN[4]]); cv.rect(4, 14, 12, 2, PN[1]); cv.hl(4, 15, 14, PN[3])
    cv.rect(8, 17, 4, 5, PN[2]); cv.vl(8, 17, 21, PN[4]); bx(cv, 3, 21, 14, 3, [PN[0], PN[1], PN[2], PN[3], PN[4]])
    cv.p(2, 15, WR[3]); cv.outline(C['K1']); return cv
def tw_locker():
    cv = Cv(14, 32)
    bx(cv, 0, 0, 14, 32, [PN[0], PN[1], PN[3], PN[4], PN[5]]); cv.rect(2, 2, 7, 28, PN[3]); cv.vl(2, 2, 29, PN[5]); cv.hl(2, 8, 2, PN[5]); cv.hl(2, 8, 29, PN[1])
    for y in (4, 6, 8): cv.hl(3, 7, y, PN[0])
    cv.rect(9, 2, 3, 28, C['K0']); cv.vl(10, 3, 28, WM[2]); cv.vl(11, 3, 28, WM[1]); cv.vl(10, 4, 8, WM[3])
    cv.rect(6, 16, 2, 4, PN[1]); cv.p(6, 16, PN[5]); cv.rect(3, 12, 4, 2, EL[1]); cv.hl(3, 6, 12, EL[3]); cv.rect(1, 30, 12, 2, PN[0])
    cv.outline(C['K1']); return cv
def tw_cabinet():
    cv = Cv(20, 28); bx(cv, 0, 4, 20, 24, [PN[0], PN[1], PN[2], PN[3], PN[5]]); cv.rect(2, 6, 16, 8, PN[0]); cv.rect(3, 7, 14, 6, WM[0])
    cv.vl(3, 7, 12, WM[2]); cv.rect(5, 9, 3, 4, C['CR']); cv.rect(10, 8, 2, 5, LE[2]); cv.rect(13, 10, 3, 3, WM[2]); cv.hl(3, 16, 7, WM[3]); cv.hl(3, 16, 13, PN[3])
    for y in (16, 22): bx(cv, 2, y, 16, 5, [PN[0], PN[1], PN[2], PN[3], PN[4]]); cv.rect(8, y + 2, 4, 1, PN[5])
    cv.rect(14, 1, 4, 4, WM[1]); cv.rect(15, 0, 2, 2, WM[3]); cv.p(14, 1, WM[3]); cv.rect(2, 27, 16, 1, PN[0]); cv.outline(C['K1']); return cv
def tw_turbine(frame):
    cv = Cv(22, 22); f = frame % 2
    cv.rect(2, 18, 18, 4, PN[1]); cv.hl(2, 19, 18, PN[4]); sph(cv, 11, 10, 10, 10, PN[1:]); cv.ell(11, 10, 8, 8, PN[0]); cv.ell(11, 10, 7, 7, hexc('#0C1018'))
    for k in range(6):
        a = k * math.pi / 3 + f * .5; x1 = 11 + 7 * math.cos(a); y1 = 10 + 7 * math.sin(a); x2 = 11 + 7 * math.cos(a + .45); y2 = 10 + 7 * math.sin(a + .45)
        poly(cv, [(11, 10), (x1, y1), (x2, y2)], PN[3] if k % 2 else PN[4]); cv.line(11, 10, x1, y1, PN[5])
    cv.ell(11, 10, 2, 2, PN[2]); cv.p(10, 9, PN[5])
    for k in range(10): a = k * math.pi / 5; cv.p(11 + 9.3 * math.cos(a), 10 + 9.3 * math.sin(a), PN[5] if k % 2 else PN[1])
    for (x, y) in ((3, 2), (19, 5), (2, 12)) if f else ((19, 14), (4, 4), (9, 1)): cv.p(x, y, EL[3]); cv.p(x + 1, y, EL[2])
    cv.outline(C['K1']); return cv
def tw_pipe():
    cv = Cv(28, 14); bx(cv, 0, 6, 28, 7, [PN[0], PN[1], PN[2], PN[3], PN[5]]); cv.hl(1, 26, 7, PN[4])
    for x in (4, 20): bx(cv, x, 4, 4, 10, [PN[0], PN[1], PN[2], PN[4], PN[5]]); cv.p(x + 1, 6, PN[0]); cv.p(x + 1, 11, PN[0])
    cv.rect(12, 2, 4, 5, PN[2]); cv.vl(12, 2, 6, PN[4]); cv.ell(14, 1, 5, 1.5, WR[2]); cv.hl(10, 17, 1, WR[3]); cv.p(14, 0, WR[1])
    cv.rect(24, 8, 3, 2, EL[1]); cv.hl(24, 26, 8, EL[3]); cv.rect(0, 13, 28, 1, PN[0]); cv.outline(C['K1']); return cv
def tw_beacon(frame):
    cv = Cv(10, 8); on = frame % 2 == 0
    cv.rect(1, 5, 8, 3, PN[2]); cv.hl(1, 8, 5, PN[5]); cv.hl(1, 8, 7, PN[0]); cv.rect(2, 1, 6, 4, WR[2] if on else WR[0]); cv.hl(3, 6, 1, WR[3] if on else WR[1])
    if on: cv.rect(3, 2, 3, 2, C['CR']); cv.p(1, 0, WR[3]); cv.p(8, 0, WR[3]); cv.p(0, 3, WR[2]); cv.p(9, 3, WR[2]); cv.p(4, 0, WR[2])
    cv.outline(C['K1']); return cv
def tw_bed():
    cv = Cv(30, 16)
    cv.rect(0, 1, 3, 15, PN[2]); cv.vl(0, 1, 15, PN[5]); cv.rect(27, 4, 3, 12, PN[1]); cv.vl(27, 4, 15, PN[3])
    cv.rect(3, 8, 24, 3, PN[3]); cv.hl(3, 26, 8, PN[5]); cv.hl(3, 26, 10, PN[0])
    cv.rect(4, 4, 7, 4, C['CR']); cv.hl(4, 10, 4, C['WH']); cv.hl(4, 10, 7, WM[2])
    cv.rect(11, 5, 16, 4, WM[1]); cv.hl(11, 26, 5, WM[2]); cv.hl(11, 26, 8, WM[0]); cv.vl(15, 5, 8, WM[0]); cv.vl(21, 5, 8, WM[0]); cv.p(12, 6, WM[3])
    cv.rect(2, 11, 26, 2, PN[1]); cv.rect(2, 14, 4, 2, PN[0]); cv.rect(23, 14, 4, 2, PN[0]); cv.outline(C['K1']); return cv
def tw_cable(frame):
    cv = Cv(16, 24); f = frame % 2
    cv.rect(0, 0, 16, 3, PN[2]); cv.hl(0, 15, 0, PN[4]); cv.hl(0, 15, 2, PN[0])
    for k, x in enumerate((3, 7, 12)):
        L = 10 + k * 3
        for q in range(L):
            xx = x + round(math.sin(q * .4 + k + f * 1.1) * (q / 8)); cv.p(xx, 3 + q, [PN[3], WR[2], PN[3]][k] if q % 4 < 3 else PN[1]); cv.p(xx + 1, 3 + q, PN[1] if q % 2 else PN[0])
        xe = x + round(math.sin((L - 1) * .4 + k + f * 1.1) * ((L - 1) / 8)); cv.p(xe, 3 + L, EL[1]); cv.p(xe + 1, 3 + L, PN[2])
        if (k + f) % 2 == 0: cv.p(xe - 1, 4 + L, EL[3]); cv.p(xe + 2, 5 + L, EL[2]); cv.p(xe, 6 + L, EL[3]) if L < 17 else None
        else: cv.p(xe + 1, 4 + L, EL[2]); cv.p(xe - 2, 5 + L, EL[3])
    cv.outline(C['K1']); return cv
def tw_light(frame):
    cv = Cv(28, 8); f = frame % 2
    cv.rect(1, 0, 26, 2, PN[3]); cv.hl(1, 26, 0, PN[5]); cv.rect(3, 2, 22, 4, PN[1]); col = hexc('#F4F8FF') if f == 0 else hexc('#7C8CA0'); cv.rect(4, 3, 20, 3, col)
    if f == 0: cv.hl(5, 22, 3, C['WH'])
    else:
        for x in (9, 10, 16, 17, 18): cv.vl(x, 3, 5, PN[1])
    cv.line(13, 3, 15, 5, PN[0]); cv.line(15, 5, 12, 5, PN[0]); cv.rect(0, 2, 2, 3, PN[2]); cv.rect(26, 2, 2, 3, PN[2])
    if f == 0: cv.p(2, 6, EL[3]); cv.p(26, 6, EL[3])
    cv.outline(C['K1']); return cv
def tw_duct():
    cv = Cv(32, 14); cv.rect(0, 0, 32, 2, PN[2]); cv.hl(0, 31, 0, PN[4])
    for x in (4, 26): cv.rect(x, 1, 3, 4, PN[3]); cv.hl(x, x + 2, 1, PN[5])
    bx(cv, 1, 4, 30, 9, [PN[0], PN[1], PN[2], PN[3], PN[5]])
    for x in (8, 22): cv.vl(x, 4, 12, PN[1]); cv.vl(x + 1, 4, 12, PN[4])
    for k in range(5): cv.hl(12, 19, 6 + k * 1.5, PN[1]) if False else cv.hl(12, 19, 6 + k, PN[1] if k % 2 == 0 else PN[3])
    cv.rect(2, 12, 28, 1, PN[0]); cv.rect(24, 6, 5, 3, WR[1]); cv.hl(24, 28, 6, WR[3]); cv.outline(C['K1']); return cv
def tw_strut():
    cv = Cv(30, 22)
    poly(cv, [(0, 0), (8, 0), (29, 15), (25, 21)], PN[2]); poly(cv, [(0, 0), (8, 0), (27, 14), (23, 15)], PN[3]); poly(cv, [(2, 0), (4, 0), (25, 15), (23, 15)], PN[5])
    cv.line(1, 0, 24, 17, PN[0])
    for k in range(4): x = 5 + k * 5; cv.p(x, 3 + k * 3, PN[5]); cv.p(x + 1, 3 + k * 3, PN[1])
    for (x, y) in ((24, 20), (27, 18), (28, 16), (26, 21)): cv.p(x, y, WR[3]); cv.p(x - 1, y, WR[2])
    cv.rect(0, 0, 10, 2, PN[1]); cv.hl(0, 9, 0, PN[4]); cv.outline(C['K1']); return cv
# D8
def co_polyp(frame):
    cv = Cv(16, 20); f = frame % 3; s = (0, 1, 0)[f]; g = (CY[2], CY[3], CY[2])[f]
    for y in range(8, 20): w = 2 + (y - 8) // 3; cv.hl(8 - w, 8 + w - 1, y, FL[2]); cv.p(8 - w, y, FL[4]); cv.p(9 - w, y, FL[3]); cv.p(8 + w - 1, y, FL[0]); cv.p(8 + w - 2, y, FL[1])
    cv.ell(8, 8, 5 + s, 5 + s, FL[0]); sph(cv, 8, 8, 4 + s, 4 + s, FL[1:]); cv.ell(8, 5, 3, 1.5, FL[0]); cv.ell(8, 5, 2, 1, g)
    cv.p(8, 4 - s, CY[3] if f == 1 else NG[3]); cv.p(7, 4, g)
    for (x, y) in ((6, 12), (10, 14), (7, 16)): cv.p(x, y, NG[2] if (x + f) % 2 else CY[1])
    cv.p(8 - 5 - s, 9, FL[5]) if False else None; cv.outline(KF); return cv
def co_vein(frame):
    cv = Cv(28, 6); f = frame % 2
    for x in range(28):
        y = 3 + round(math.sin(x * .5) * 1.2); cv.vl(x, y - 1, y + 1, FL[3]); cv.p(x, y - 1, FL[5]); cv.p(x, y + 1, FL[1])
        k = (x + f * 5) % 10
        if k < 5: cv.p(x, y, CY[3] if k in (1, 2) else CY[2]) if (x // 10) % 2 == 0 else cv.p(x, y, NG[3] if k in (1, 2) else NG[2])
        else: cv.p(x, y, FL[1])
    cv.outline(KF); return cv
def co_egg(frame):
    cv = Cv(18, 20); f = frame % 2
    cv.ell(9, 11, 8, 9, FL[0]); sph(cv, 9, 11, 7, 8, FL[1:]); cv.ell(9, 13, 4, 5, hexc('#1C0818')); cv.ell(9, 13, 3 + f * .4, 4 + f * .4, NG[1]); cv.ell(9, 13, 2, 3, NG[2]); cv.ell(9, 13, 1, 1.5, NG[3]); cv.p(8, 11, C['WH'])
    cv.p(5, 6, FL[5]); cv.p(6, 5, FL[5]); cv.p(6, 6, FL[4])
    for (x, y) in ((3, 12), (14, 10), (5, 17), (13, 16)): cv.p(x, y, FL[4]); cv.p(x + 1, y + 1, FL[3])
    cv.vl(9, 18, 19, FL[2]); cv.outline(KF); return cv
def co_node(frame):
    cv = Cv(18, 24); f = frame % 3
    for y in range(14, 24): w = 2 + (y - 14) // 3; cv.hl(9 - w, 9 + w - 1, y, FL[2]); cv.p(9 - w, y, FL[4]); cv.p(8 + w, y, FL[0])
    cv.ell(9, 9, 8, 8, FL[0]); sph(cv, 9, 9, 7, 7, FL[1:]); cv.ell(9, 9, 4, 4, hexc('#1C0818'))
    syn = ((5, 6), (13, 7), (9, 12))
    for i, (x, y) in enumerate(syn):
        cv.line(9, 9, x, y, CY[1] if i != f else CY[2])
        cv.ell(x, y, 1.4, 1.4, CY[2] if i != f else NG[3]); cv.p(x, y, CY[3] if i != f else C['WH'])
    cv.ell(9, 9, 1.5, 1.5, NG[2]); cv.p(9, 9, NG[3])
    for (x, y) in ((1, 4), (17, 3), (0, 11), (17, 12)): cv.line(9, 9, x, y, FL[4]) if False else cv.p(x, y, FL[4])
    cv.outline(KF); return cv
def co_spine():
    cv = Cv(12, 26)
    for y in range(0, 26):
        w = max(1, round(1 + y * .25)); x0 = 6 - w // 2
        for i in range(w): cv.p(x0 + i, y, BO[3] if i == 0 else BO[2] if i < w * .45 else BO[1] if i < w - 1 else BO[0])
        if y > 14 and y % 4 == 0: cv.hl(x0, x0 + w - 1, y, BO[1])
    cv.ell(6, 24, 6, 2, FL[2]); cv.hl(2, 9, 22, FL[4]); cv.hl(1, 10, 23, FL[3]); cv.rect(0, 24, 12, 2, FL[1])
    for (x, y) in ((2, 22), (10, 22)): cv.p(x, y, FL[5])
    cv.p(5, 1, C['WH']); cv.outline(KF); return cv
def co_pool(frame):
    cv = Cv(26, 6); f = frame % 3
    cv.ell(13, 3, 12.5, 2.8, FL[0]); cv.ell(13, 3, 11, 2.2, FL[2]); cv.ell(12, 3, 8, 1.5, FL[3]); cv.ell(11, 2, 4, .8, FL[4])
    for k in range(3): x = 5 + k * 7 + (f * 2 + k) % 4; cv.hl(x, x + 2, 3 - (k % 2), CY[3] if (k + f) % 2 else CY[2])
    cv.p(18 + f, 2, NG[3]); cv.p(7, 4, FL[0]); cv.outline(KF); return cv
def co_tendril(frame):
    cv = Cv(14, 36); f = frame % 4; ph = f * math.pi / 2
    cv.rect(3, 0, 8, 3, FL[3]); cv.hl(3, 10, 0, FL[5]); cv.hl(3, 10, 2, FL[1]); cv.rect(5, 3, 4, 2, FL[2])
    for q in range(5, 33):
        sw = math.sin(q * .26 + ph) * (q / 12); x = 7 + sw; w = max(2, round(5 - q * .1))
        for i in range(w): cv.p(x - w // 2 + i, q, FL[5] if i == 0 else FL[4] if i < w - 1 else FL[2])
        if q % 4 == 1 and w > 1: cv.p(x + w // 2, q, CY[1])
    xt = 7 + math.sin(32 * .26 + ph) * (32 / 12); cv.ell(xt, 33, 2, 2, NG[1]); cv.ell(xt, 33, 1, 1, NG[3] if f % 2 else CY[3]); cv.p(xt, 35, NG[2])
    cv.outline(KF); return cv
def co_glow(frame):
    cv = Cv(14, 18); f = frame % 3
    cv.rect(4, 0, 6, 3, FL[3]); cv.hl(4, 9, 0, FL[5]); cv.vl(7, 3, 8, FL[2]); cv.vl(5, 3, 6, FL[2]); cv.vl(9, 3, 7, FL[2])
    for i, (x, y, r) in enumerate(((4, 9, 2.4), (10, 8, 2.2), (7, 12, 3))):
        k = (i + f) % 3; c = (NG[1], NG[2], NG[3])[k]; cv.ell(x, y, r + 1, r + 1, NG[0]); cv.ell(x, y, r, r, c); cv.ell(x, y, r - 1.2, r - 1.2, NG[3] if k == 2 else NG[2]); cv.p(x - 1, y - 1, C['WH'] if k == 2 else NG[3])
        if k == 2: cv.p(x, y + 4 if y + 4 < 18 else 17, NG[2])
    cv.p(2, 14, CY[2]); cv.p(12, 13, CY[2]) if f % 2 else None
    cv.outline(KF); return cv
def co_drip(frame):
    cv = Cv(8, 22); f = frame % 4
    cv.rect(1, 0, 6, 3, FL[3]); cv.hl(1, 6, 0, FL[5]); cv.rect(2, 3, 4, 2, FL[2]); cv.rect(3, 5, 2, 1, CY[2])
    if f == 0: cv.rect(3, 6, 2, 2, CY[2]); cv.p(3, 6, CY[3])
    elif f == 1: cv.rect(3, 6, 2, 4, CY[2]); cv.p(3, 6, CY[3]); cv.p(3, 10, NG[2]); cv.p(4, 11, NG[1])
    elif f == 2: cv.rect(3, 12, 2, 3, NG[2]); cv.p(3, 12, NG[3]); cv.p(3, 15, NG[1]); cv.p(3, 6, CY[1]); cv.p(4, 7, CY[1])
    else: cv.p(1, 19, CY[2]); cv.p(6, 19, NG[2]); cv.p(3, 20, CY[3]); cv.p(4, 20, NG[3]); cv.p(2, 21, CY[1]); cv.p(5, 21, NG[1])
    cv.outline(KF); return cv

def build_d678():
    def F(name, frames, ms=1000, sink=2): add(name, frames, [frames[0].w // 2, frames[0].h - 1 - sink], ms)
    def Ce(name, frames, ms=1000): add(name, frames, [frames[0].w // 2, 1], ms)
    for n, a, b, c in ((5, d_ent_lib, d_exit_lib, 'g'), (6, d_ent_tw, d_exit_tw, 'b'), (7, d_ent_co, d_exit_co, 'n')):
        add(f'dn_ent{n}', [a(i) for i in range(2)], [24, 55], 450); add(f'dn_exit{n}', [b(i) for i in range(2)], [22, 22], 500)
    add('dn_door_g', [d_door_lib()], [0, 0]); add('dn_door_b', [d_door_bulk()], [0, 0]); add('dn_door_n', [d_door_core()], [0, 0])
    add('dn_sw0_6', [d_gen_tw(False, 0)], [16, 38]); add('dn_sw1_6', [d_gen_tw(True, i) for i in range(3)], [16, 38], 140)
    add('dn_sw0_7', [d_res_co(False, 0)], [16, 38]); add('dn_sw1_7', [d_res_co(True, i) for i in range(3)], [16, 38], 140)
    add('dn_crys0', [d_crystal(False, 0)], [13, 17]); add('dn_crys1', [d_crystal(True, i) for i in range(3)], [13, 17], 260)
    add('dn_chest5', [d_chest_lib(i) for i in range(2)], [18, 26], 520); add('dn_chest6', [d_chest_tw(i) for i in range(2)], [18, 26], 520); add('dn_chest7', [d_chest_co(i) for i in range(2)], [18, 26], 520)
    add('dn_note5', [d_note_lib(i) for i in range(2)], [14, 34], 380); add('dn_note6', [d_note_tw(i) for i in range(2)], [14, 34], 380); add('dn_note7', [d_note_co(i) for i in range(2)], [14, 34], 380)
    add('dn_guard9', [d_guard_lib(i) for i in range(2)], [18, 16], 380); add('dn_guard10', [d_guard_debris(i) for i in range(2)], [16, 12], 420); add('dn_guard11', [d_guard_cable(i) for i in range(2)], [20, 13], 320)
    add('dn_guard12', [d_guard_core(i) for i in range(2)], [20, 18], 400); add('dn_guard13', [d_guard_larva(i) for i in range(2)], [22, 22], 420); add('dn_guard14', [d_guard_fry(i) for i in range(2)], [11, 7], 300)
    F('lib_shelf', [lib_shelf()]); F('lib_shelf_b', [lib_shelf_b()], sink=1); F('lib_table', [lib_table()], sink=1); F('lib_crystal', [lib_crystal()]); F('lib_crystal_s', [lib_crystal_s()])
    F('lib_books', [lib_books()], sink=1); F('lib_globe', [lib_globe()]); F('lib_chair', [lib_chair()], sink=1)
    Ce('lib_chandelier', [lib_chandelier(i) for i in range(2)], 700); Ce('lib_lantern', [lib_lantern(i) for i in range(2)], 450); Ce('lib_stal', [lib_stal()]); Ce('lib_roots', [lib_roots()])
    F('tw_panel', [tw_panel()], sink=1); F('tw_seat', [tw_seat()], sink=1); F('tw_locker', [tw_locker()]); F('tw_cabinet', [tw_cabinet()]); F('tw_turbine', [tw_turbine(i) for i in range(2)], 160, sink=1)
    F('tw_pipe', [tw_pipe()], sink=1); F('tw_beacon', [tw_beacon(i) for i in range(2)], 600, sink=0); F('tw_bed', [tw_bed()], sink=1)
    Ce('tw_cable', [tw_cable(i) for i in range(2)], 420); Ce('tw_light', [tw_light(i) for i in range(2)], 700); Ce('tw_duct', [tw_duct()]); Ce('tw_strut', [tw_strut()])
    F('co_polyp', [co_polyp(i) for i in range(3)], 420); F('co_vein', [co_vein(i) for i in range(2)], 380, sink=0); F('co_egg', [co_egg(i) for i in range(2)], 600); F('co_node', [co_node(i) for i in range(3)], 360, sink=1)
    F('co_spine', [co_spine()]); F('co_pool', [co_pool(i) for i in range(3)], 450, sink=0)
    Ce('co_tendril', [co_tendril(i) for i in range(4)], 360); Ce('co_glow', [co_glow(i) for i in range(3)], 480); Ce('co_drip', [co_drip(i) for i in range(4)], 300)
# <<D678 END>>
DN_TEXT = {
 'dn_b0': ('鍵を手に入れた', 12, 'LT'), 'dn_b1': ('扉が開いた', 12, 'WH'), 'dn_b2': ('電源が入った', 12, 'C2'), 'dn_b3': ('電源の扉が開いた', 12, 'WH'),
 'dn_b4': ('最奥の宝を手に入れた', 12, 'LT'), 'dn_b5': ('宝箱を開けた', 12, 'LT'), 'dn_b6': ('鍵が要る', 12, 'WA'), 'dn_b7': ('電源が落ちている', 12, 'WA'),
 'dn_name': ('遺棄船「白鳥丸」', 12, 'CR'), 'dn_in': ('船内', 10, 'GY'), 'dn_hint': ('触れて 読む', 10, 'GY'),
 'dn_n0t': ('船倉の記録', 12, 'LT'), 'dn_n0a': ('七日ごとに 海は 書き換わる。', 12, 'WH'), 'dn_n0b': ('星船の核が 脈を打つたび、', 12, 'WH'), 'dn_n0c': ('積荷の位置も 変わってしまう。', 12, 'WH'),
 'dn_n1t': ('機関日誌', 12, 'LT'), 'dn_n1a': ('核の鼓動に 機関が 同調した。', 12, 'WH'), 'dn_n1b': ('止めれば 船は 沈むが、', 12, 'WH'), 'dn_n1c': ('動かせば 海ごと 作り直される。', 12, 'WH'),
 'dn_n2t': ('航海日誌 最後の頁', 12, 'LT'), 'dn_n2a': ('次の七日で この船も 消える。', 12, 'WH'), 'dn_n2b': ('宝は ここに 置いていく。', 12, 'WH'), 'dn_n2c': ('拾った者へ  船長', 12, 'WH'),
 'dn_b1_2': ('巻き上げ機が 動いた', 12, 'C2'), 'dn_b1_3': ('崩れた坑木が 上がった', 12, 'WH'), 'dn_b1_4': ('最奥の宝を手に入れた', 12, 'LT'), 'dn_b1_5': ('宝箱を開けた', 12, 'LT'),
 'dn_b1_7': ('巻き上げ機を 回せ', 12, 'WA'), 'dn_b1_8': ('反響の壁が 開いた', 12, 'C2'), 'dn_b1_9': ('この壁へ 泡を当てろ', 12, 'LT'),
 'dn_b2_0': ('カードキーを手に入れた', 12, 'LT'), 'dn_b2_1': ('扉が開いた', 12, 'WH'), 'dn_b2_2': ('発電機が 回った', 12, 'C2'), 'dn_b2_3': ('自動扉が 開いた', 12, 'WH'),
 'dn_b2_4': ('最奥の宝を手に入れた', 12, 'LT'), 'dn_b2_5': ('宝箱を開けた', 12, 'LT'), 'dn_b2_6': ('カードキーが要る', 12, 'WA'), 'dn_b2_7': ('電源が落ちている', 12, 'WA'),
 'dn_n3t': ('採掘者の手帳', 12, 'LT'), 'dn_n3a': ('星の落ちた夜に 洞が開いた。', 12, 'WH'), 'dn_n3b': ('掘るほど 岩が 脈を打つ。', 12, 'WH'), 'dn_n3c': ('鉱脈ではない。 核の鼓動だ。', 12, 'WH'),
 'dn_n4t': ('鳴き洞の石板', 12, 'LT'), 'dn_n4a': ('壁を 叩けば 洞が 答える。', 12, 'WH'), 'dn_n4b': ('泡を 当てた壁が 鳴く。', 12, 'WH'), 'dn_n4c': ('鳴いた先に 坑道がある。', 12, 'WH'),
 'dn_n5t': ('坑夫頭の最後の頁', 12, 'LT'), 'dn_n5a': ('核の脈に 当たって 皆 去った。', 12, 'WH'), 'dn_n5b': ('巻き上げ機は まだ 動く。', 12, 'WH'), 'dn_n5c': ('宝は 奥に 残す。  頭領', 12, 'WH'),
 'dn_n6t': ('所長の掲示', 12, 'LT'), 'dn_n6a': ('研究所は 星船の核を 調べた。', 12, 'WH'), 'dn_n6b': ('核は 七日ごとに 海を 変える。', 12, 'WH'), 'dn_n6c': ('仕組みを 解く前に 水が来た。', 12, 'WH'),
 'dn_n7t': ('実験記録 41', 12, 'LT'), 'dn_n7a': ('水槽の子らは 核の脈に 応えた。', 12, 'WH'), 'dn_n7b': ('光り 増え 壁を 食い破った。', 12, 'WH'), 'dn_n7c': ('封じる前に 割れて 逃げた。', 12, 'WH'),
 'dn_n8t': ('研究員の最後の声', 12, 'LT'), 'dn_n8a': ('連絡橋が 落ちる。 試料は 橋の先。', 12, 'WH'), 'dn_n8b': ('エビ型の 探査艇の図面を 残す。', 12, 'WH'), 'dn_n8c': ('核を 追う者に 渡したい。', 12, 'WH'),
 'dn_rc1': ('洞窟探検服', 12, 'WH'), 'dn_rs1': ('反響ソナーの兜', 12, 'WH'), 'dn_rc2': ('研究所の白衣スーツ', 12, 'WH'), 'dn_rb1': ('エビ型探査艇の設計図', 12, 'WH'),
 'dn_kc': ('新しい衣装', 12, 'LT'), 'dn_kb': ('設計図の欠片', 12, 'LT'), 'dn_ks': ('スーツの部品', 12, 'LT'),
 'dn_rc': ('白鳥丸の船長服', 12, 'WH'), 'dn_rb': ('漁船改・はくちょうの設計図', 12, 'WH'), 'dn_rs': ('船長の手袋', 12, 'WH'),
 'dn_b3_2': ('電力が つながった', 12, 'C2'), 'dn_b3_3': ('星船の扉が 開いた', 12, 'WH'), 'dn_b3_4': ('最奥の宝を手に入れた', 12, 'LT'), 'dn_b3_5': ('宝箱を開けた', 12, 'LT'), 'dn_b3_7': ('電力が 切れている', 12, 'WA'),
 'dn_b4_2': ('暖房の弁が 開いた', 12, 'C2'), 'dn_b4_3': ('凍った扉が 溶けた', 12, 'WH'), 'dn_b4_4': ('最奥の宝を手に入れた', 12, 'LT'), 'dn_b4_5': ('宝箱を開けた', 12, 'LT'), 'dn_b4_7': ('扉が 凍っている', 12, 'WA'), 'dn_b4_10': ('冷凍機が 止まった', 12, 'C2'),
 'dn_n9t': ('整備士の記録', 12, 'LT'), 'dn_n9a': ('星船は 落ちたのではない。', 12, 'WH'), 'dn_n9b': ('核が 自分で 降りたのだ。', 12, 'WH'), 'dn_n9c': ('艇が 出る前に 扉が 閉じた。', 12, 'WH'),
 'dn_n10t': ('管制官の最終報告', 12, 'LT'), 'dn_n10a': ('核は 次の星を 探している。', 12, 'WH'), 'dn_n10b': ('信号の宛先は まだ 空白。', 12, 'WH'), 'dn_n10c': ('回路を つなげば 扉は 開く。', 12, 'WH'),
 'dn_n11t': ('操縦士の遺言', 12, 'LT'), 'dn_n11a': ('核は 応える星を 待っている。', 12, 'WH'), 'dn_n11b': ('見つかるまで 海を 書き換える。', 12, 'WH'), 'dn_n11c': ('脱出艇の図面を 残す。 操縦士', 12, 'WH'),
 'dn_n12t': ('冬眠者名簿', 12, 'LT'), 'dn_n12a': ('乗員は 眠ったまま 降りた。', 12, 'WH'), 'dn_n12b': ('起こす手順は 失われた。', 12, 'WH'), 'dn_n12c': ('凍てついた 夢を 見ている。', 12, 'WH'),
 'dn_n13t': ('冷凍機の警告', 12, 'LT'), 'dn_n13a': ('冷凍機を 止めれば 水が 荒れる。', 12, 'WH'), 'dn_n13b': ('眠りは 浅くなり 目覚める。', 12, 'WH'), 'dn_n13c': ('止める前に 弁で 温めておけ。', 12, 'WH'),
 'dn_n14t': ('医師の覚え書き', 12, 'LT'), 'dn_n14a': ('異星の生き物も 眠っていた。', 12, 'WH'), 'dn_n14b': ('生体ゲルの中で 夢を 見ている。', 12, 'WH'), 'dn_n14c': ('起こさず そっとして 去れ。', 12, 'WH'),
 'dn_b5_3': ('結晶の扉が 開いた', 12, 'WH'), 'dn_b5_4': ('最奥の宝を手に入れた', 12, 'LT'), 'dn_b5_5': ('宝箱を開けた', 12, 'LT'), 'dn_b5_7': ('結晶が 光っていない', 12, 'WA'), 'dn_b5_11': ('結晶が 灯った', 11, 'C2'), 'dn_b5_12': ('順番が 違う', 11, 'WA'),
 'dn_b6_2': ('発電機が 回った', 12, 'C2'), 'dn_b6_3': ('隔壁が 開いた', 12, 'WH'), 'dn_b6_4': ('最奥の宝を手に入れた', 12, 'LT'), 'dn_b6_5': ('宝箱を開けた', 12, 'LT'), 'dn_b6_7': ('発電機が 止まっている', 12, 'WA'),
 'dn_b7_2': ('共鳴の盤が 鳴った', 12, 'C2'), 'dn_b7_3': ('核の扉が 開いた', 12, 'WH'), 'dn_b7_4': ('最奥の宝を手に入れた', 12, 'LT'), 'dn_b7_5': ('宝箱を開けた', 12, 'LT'), 'dn_b7_7': ('核の扉が 閉じている', 12, 'WA'),
 'dn_need_t': ('入れない', 11, 'WA'), 'dn_need0': ('ライトが 2 段 要る', 11, 'WH'), 'dn_need1': ('推進が 2 段 要る', 11, 'WH'), 'dn_need2': ('防衛の盾が 要る', 11, 'WH'), 'dn_need3': ('姿勢制御が 要る', 11, 'WH'), 'dn_need4': ('嵐の日だけ 開く', 11, 'WH'),
 'dn_n15t': ('書庫の棚札', 11, 'LT'), 'dn_n15a': ('結晶の棚は 海の記憶を 溜める。', 11, 'WH'), 'dn_n15b': ('昔の海は 青く 静かだった。', 11, 'WH'), 'dn_n15c': ('泡を 結晶へ 映して 起こせ。', 11, 'WH'),
 'dn_n16t': ('閲覧の間の覚え', 11, 'LT'), 'dn_n16a': ('頁は 奥から 手前へ 読む。', 11, 'WH'), 'dn_n16b': ('番号の順に 結晶を 灯せ。', 11, 'WH'), 'dn_n16c': ('逆から 触れても 目覚めない。', 11, 'WH'),
 'dn_n17t': ('記憶の種の断片', 11, 'LT'), 'dn_n17a': ('温室の結晶は 落ちる前の 海を', 11, 'WH'), 'dn_n17b': ('覚えている。 潮も 魚も 歌も。', 11, 'WH'), 'dn_n17c': ('核は これを つなぎ直している。', 11, 'WH'),
 'dn_n18t': ('飛行記録', 11, 'LT'), 'dn_n18a': ('塔は 星船から 切り離され', 11, 'WH'), 'dn_n18b': ('横倒しに 海へ 落ちた。', 11, 'WH'), 'dn_n18c': ('中の重力は 今も 狂っている。', 11, 'WH'),
 'dn_n19t': ('居住区の日誌', 11, 'LT'), 'dn_n19a': ('部屋ごとに 床の向きが 変わる。', 11, 'WH'), 'dn_n19b': ('壁に 手を付けて 進め。', 11, 'WH'), 'dn_n19c': ('錨があれば 揺れは 小さい。', 11, 'WH'),
 'dn_n20t': ('技師長の遺言', 11, 'LT'), 'dn_n20a': ('姿勢制御の 部品を 残す。', 11, 'WH'), 'dn_n20b': ('核の外郭に 入るには 要る。', 11, 'WH'), 'dn_n20c': ('ケーブルの先に 置いた。 技師長', 11, 'WH'),
 'dn_n21t': ('回廊の脈', 11, 'LT'), 'dn_n21a': ('嵐の脈で 回廊が 開く。', 11, 'WH'), 'dn_n21b': ('盾と 姿勢制御が 無ければ', 11, 'WH'), 'dn_n21c': ('核の光に 押し戻される。', 11, 'WH'),
 'dn_n22t': ('外郭の記録', 11, 'LT'), 'dn_n22a': ('核は 殻の中で 鼓動している。', 11, 'WH'), 'dn_n22b': ('魚は 光に 集まり 増える。', 11, 'WH'), 'dn_n22c': ('共鳴の盤が 扉を 開く。', 11, 'WH'),
 'dn_n23t': ('核の信号', 11, 'LT'), 'dn_n23a': ('信号は 星へ 向けて 続く。', 11, 'WH'), 'dn_n23b': ('宛先は まだ 空白のまま。', 11, 'WH'), 'dn_n23c': ('読み手を 待っている。 核', 11, 'WH'),
 'dn_side': ('脇の宝箱: 素材', 12, 'WH'), 'dn_rep': ('二度目から 素材とお金', 12, 'GY'),
}
def dn_plates():
    sys.path.insert(0, str(ROOT.parent / 'design/docs/redesign/v3/tools')); sys.path.insert(0, str(ROOT.parent / 'design/tools/concept_art'))
    import make_screens as M
    pal = {k: C[k] for k in ('WH', 'CR', 'LT', 'C2', 'WA', 'GY')}
    for name, (text, size, col) in DN_TEXT.items():
        g = M.B.label(text, size, pal[col]).convert('RGBA'); w, h = g.size
        cv = Cv(w + 2, h + 2); a = np.array(g)[..., 3] > 0
        for dy in range(3):
            for dx in range(3): cv.a[dy:dy + h, dx:dx + w, :][a] = (*C['K0'], 255)
        base = np.array(g); m = base[..., 3] > 0; sub = cv.a[1:1 + h, 1:1 + w]; sub[m] = base[m]
        add(name, [cv], [cv.w // 2, cv.h // 2])
def build():
    R0 = [hexc(c) for c in ('#27344F', '#56657E', '#9DB1C6')]; R1 = [hexc(c) for c in ('#17224A', '#3A477C', '#8A9BD0')]
    R2 = [hexc(c) for c in ('#0B1430', '#1F2850', '#4C5C96')]; R3 = [hexc(c) for c in ('#141A36', '#3A477C', '#8FA3B8')]
    # 床（原点は下の中央。2px 沈める）
    def F(name, frames, ms=1000, sink=2): add(name, frames, [frames[0].w // 2, frames[0].h - 1 - sink], ms)
    def Ce(name, frames, ms=1000): add(name, frames, [frames[0].w // 2, 1], ms)
    F('d_coral_p', [coral_branch(C['CR'], C['PK'], C['WA'], 1)]); F('d_coral_o', [coral_branch(C['LT'], C['OR'], C['WD'], 2, 20, 18)]); F('d_coral_r', [coral_branch(C['PK'], C['WA'], C['RD'], 5, 18, 24)])
    F('d_fan', [coral_fan(1)]); F('d_mound', [coral_mound(C['PK'], C['WA'], C['RD'])], sink=1); F('d_mound_y', [coral_mound(C['CR'], C['LT'], C['OR'])], sink=1)
    F('d_anemone', [anemone(i) for i in range(4)], 260); F('d_shell', [shell()], sink=0); F('d_starfish', [starfish()], sink=0)
    F('d_grass', [seagrass(i) for i in range(4)], 300); F('d_pebble0', [pebbles(R0, 1)], sink=1)
    F('d_kelp', [kelp(i, 1) for i in range(4)], 320); F('d_kelp_s', [kelp(i, 2, 30, 16) for i in range(4)], 320)
    F('d_sponge', [sponge()]); F('d_fishbone', [fishbone()], sink=1); F('d_barrel', [barrel()]); F('d_anchor', [anchor()], sink=3); F('d_amphora', [amphora()]); F('d_mussel', [mussels()], sink=1); F('d_pebble1', [pebbles(R1, 2)], sink=1)
    F('d_grass_b', [seagrass(i, ('B4', 'B3'), 4, 14, 14, 7) for i in range(4)], 300)
    TEAL = (C['C2'], C['C1'], C['B3']); PURP = (C['P3'], C['P2'], C['P1'])
    F('d_crystal_t', [crystal([TEAL, PURP, TEAL, TEAL], 1)]); F('d_crystal_p', [crystal([PURP, PURP, TEAL, PURP], 2, 16, 20)]); F('d_crystal_s', [crystal([TEAL, PURP], 3, 12, 14)])
    F('d_shroom', [glowshroom(i) for i in range(2)], 600); F('d_moss_t', [glowmoss(i, 1) for i in range(3)], 500, sink=0); F('d_moss_p', [glowmoss(i, 2, 16, 5, ('P2', 'P3', 'P1')) for i in range(3)], 500, sink=0)
    F('d_ribs', [ribs()]); F('d_vent', [vent(i) for i in range(4)], 180); F('d_tubeworm', [tubeworm(i) for i in range(4)], 280); F('d_pebble2', [pebbles(R2, 3)], sink=1)
    F('d_shard', [hull_shard(1)]); F('d_conduit', [conduit(i) for i in range(3)], 140); F('d_hexnode', [hexnode(i) for i in range(3)], 420, sink=0); F('d_antenna', [antenna(i) for i in range(2)], 700); F('d_pebble3', [pebbles(R3, 4)], sink=1)
    # 天井
    for k, rp in enumerate((R0, R1, R2)): Ce(f'c_stal{k}', [stalactite(rp, 10 + k)]); Ce(f'c_stal{k}s', [stalactite(rp, 20 + k, 8, 11)])
    Ce('c_vine', [hangvine(i, 1) for i in range(4)], 320); Ce('c_vine_s', [hangvine(i, 2, w=10, h=14) for i in range(4)], 320)
    Ce('c_fringe_t', [glowfringe(i, 1) for i in range(4)], 450); Ce('c_fringe_p', [glowfringe(i, 2, ('P2', 'P3', 'P1'), 20, 12) for i in range(4)], 450)
    Ce('c_cable', [cable(i) for i in range(2)], 800)
    # バイオームの小さな飾り
    F('d_lamp', [lamp(i) for i in range(2)], 500); F('d_window', [window_wall()]); F('d_hull', [hull_ribs()], sink=1); F('d_magnet', [magnet()]); F('d_pipe', [pipe_stub()]); F('d_gear', [gear()], sink=2)
    F('d_ice', [ice_cluster()], sink=2); F('d_slag', [slag(i) for i in range(3)], 420, sink=1); F('d_chrono', [chrono(i) for i in range(3)], 330, sink=0); F('d_corepil', [core_pillar(i) for i in range(3)], 260, sink=0)
    F('d_nano', [coral_branch(C['C2'], C['AL'], C['AD'], 7, 20, 22)]); Ce('c_pipe', [pipe_hang()]); Ce('c_icicle', [icicle()])
    # スペシャルダンジョン（絵の置き場所・状態は src/dive3_dun.h）。原点は種類ごと（扉は左上が原点＝そのまま並べる）
    add('dn_ent', [d_ent(i) for i in range(2)], [24, 55], 450); add('dn_exit', [d_exit(i) for i in range(2)], [22, 22], 500)
    for k in 'kpm': add('dn_door_' + k, [d_door(k)], [0, 0])
    add('dn_key', [d_key(i) for i in range(2)], [11, 12], 320); add('dn_sw0', [d_switch(False, 0)], [16, 38]); add('dn_sw1', [d_switch(True, i) for i in range(3)], [16, 38], 160)
    add('dn_chest', [d_chest(i) for i in range(2)], [18, 26], 520); add('dn_note', [d_note(i) for i in range(2)], [14, 34], 380); add('dn_guard', [d_guard(i) for i in range(2)], [22, 18], 260)
    dn_plates()
    build_ship()
    build_d23()
    build_d45()
    build_d678()
    # 遠景
    add('far_ship', [far_ship()], [52, 49]); add('far_whale', [far_whale(i) for i in range(4)], [36, 13], 500); add('far_manta', [far_manta(i) for i in range(4)], [23, 10], 400)
    add('far_starship', [far_starship()], [60, 63]); add('far_ruin', [far_ruin(4)], [45, 59])
def main():
    build(); OUT.mkdir(parents=True, exist_ok=True)
    for f in OUT.glob('*.png'): f.unlink()
    meta = {}
    for name, s in SPR.items():
        for i, cv in enumerate(s['frames']): cv.image().save(OUT / f'{name}_{i}.png')
        meta[name] = {'origin': s['origin'], 'frames': len(s['frames']), 'ms': s['ms']}
    (OUT / 'deco.json').write_text(json.dumps(meta, indent=1))
    px = sum(cv.w * cv.h for s in SPR.values() for cv in s['frames'])
    print('deco sprites', len(SPR), 'frames', sum(len(s['frames']) for s in SPR.values()), 'pixels', px)
    if len(sys.argv) > 1:   # 見本（4 倍）
        sh = Image.new('RGBA', (640, 300), (18, 38, 79, 255)); x = y = 4; rowh = 0
        for name, s in SPR.items():
            im = s['frames'][0].image()
            if x + im.width > 636: x = 4; y += rowh + 4; rowh = 0
            sh.alpha_composite(im, (x, y)); x += im.width + 4; rowh = max(rowh, im.height)
        sh.crop((0, 0, 640, y + rowh + 4)).resize((2560, (y + rowh + 4) * 4), Image.NEAREST).convert('RGB').save(sys.argv[1])
if __name__ == '__main__': main()
