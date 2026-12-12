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
