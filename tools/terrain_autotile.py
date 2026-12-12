#!/usr/bin/env python3
"""地形の autotile（include/chaos/seabed.hpp の autotileIndex と同じ決まり）。
  - 岩のマスごとに、水の向き 4 つ（北1・東2・南4・西8）と、斜めの角の水 4 つ（左上16・右上32・右下64・左下128。両隣が岩のときだけ）で 47 通り。
  - 帯は行で 3 つ（〜7 行・8 行・9 行〜）。1 帯 98 枚（素の岩 6 変種＋残り 46 通り×2）。計 294 枚。
  - 絵は手描きの地形（assets/painted: 40x13 の 1 枚絵を 48px に切ったもの）から、素の岩・縁の帯・角を借りて組み合わせて作る。
使い方: python tools/terrain_autotile.py   → assets/v2/bg/terrain_tiles.png（tileset）と terrain_map.json（手描きの地図の見た目の地図＝既定）
他から: index_map(rows, seed) で '#'/'.' の行から見た目の地図（番号の表。水は -1）、render(rows, seed) で絵（PIL の RGBA）を作る。"""
import json, pathlib, collections
import numpy as np
from PIL import Image
ROOT = pathlib.Path(__file__).resolve().parents[1]
TILE = 48; COLS = 40; ROWS_OLD = 13; SEA_OFF = 15; ROWS = ROWS_OLD + SEA_OFF   # 縦は水面から海底まで 28 行（上の 15 行は開けた水・下が従来の 13 行の海底）
SLOT = 98; BANDS = 3; TILES = SLOT * BANDS
HAND = ["##..####################################", "#.......####......########......########", "#..........#.........####.........######", "#.................................######",
        "###...####....###......######...########", "#......######################....#######", "#..#..........................#...######", "####......####..#####.....##......######",
        "######....######....###...#####..#######", "#######..########.....................##", "####.......####...######....###.......##", "####...........................##.....##",
        "########################################"]
# 手描きの地図を、開けた水（SEA_OFF 行）の下へ置いたもの（C++ の handmade() と同じ。行 0〜2 はそのまま・行 3 以降を下げる）
HAND_FULL = [HAND[r] if r < 3 else ('#' + '.' * (COLS - 2) + '#') if r < 3 + SEA_OFF else HAND[r - SEA_OFF] for r in range(ROWS)]
def _table():
    a = [255] * 256; n = 0
    for code in range(256):
        o, d = code & 15, code >> 4; ok = True
        if (d & 1) and (o & 9): ok = False
        if (d & 2) and (o & 3): ok = False
        if (d & 4) and (o & 6): ok = False
        if (d & 8) and (o & 12): ok = False
        if ok: a[code] = n; n += 1
    return a
CLS = _table()
def band_of_row_old(r): return 0 if r <= 7 else 1 if r == 8 else 2
def band_of_row(r): return band_of_row_old(r - SEA_OFF)   # 海底（下の 13 行）の行で見る。C++ の bandOfRow と同じ
def tile_index(code, c, r, seed):
    h = ((c * 73856093) ^ (r * 19349663) ^ ((seed & 0xFFFFFFFF) * 2654435761 & 0xFFFFFFFF)) & 0xFFFFFFFF
    h ^= h >> 13; h = (h * 0x5bd1e995) & 0xFFFFFFFF; h ^= h >> 15
    o = CLS[code]
    slot = h % 6 if o == 0 else 6 + (o - 1) * 2 + ((h >> 7) & 1)
    return band_of_row(r) * SLOT + slot
def cell_code(rows, c, r):
    def solid(c, r): return c < 0 or r < 0 or c >= COLS or r >= len(rows) or rows[r][c] == '#'
    code = 0
    if not solid(c, r - 1): code |= 1
    if not solid(c + 1, r): code |= 2
    if not solid(c, r + 1): code |= 4
    if not solid(c - 1, r): code |= 8
    if not (code & 9) and not solid(c - 1, r - 1): code |= 16
    if not (code & 3) and not solid(c + 1, r - 1): code |= 32
    if not (code & 6) and not solid(c + 1, r + 1): code |= 64
    if not (code & 12) and not solid(c - 1, r + 1): code |= 128
    return code
def index_map(rows, seed=0):
    out = []
    for r in range(len(rows)):
        line = []
        for c in range(COLS):
            line.append(tile_index(cell_code(rows, c, r), c, r, seed) if rows[r][c] == '#' else -1)
        out.append(line)
    return out
# ---- 組み合わせ
def _load_painted():
    ts = Image.open(ROOT / 'assets/painted/terrain_painted_tiles.png').convert('RGBA')
    pm = json.load(open(ROOT / 'assets/painted/terrain_painted_map.json'))['map']
    def T(i): return np.array(ts.crop(((i % 24) * TILE, (i // 24) * TILE, (i % 24) * TILE + TILE, (i // 24) * TILE + TILE)))
    donors = collections.defaultdict(list)   # (band, code) -> [array]
    for r in range(ROWS_OLD):
        for c in range(COLS):
            if HAND[r][c] != '#' or pm[r][c] < 0: continue
            donors[(band_of_row_old(r), cell_code(HAND, c, r))].append(T(pm[r][c]))
    return donors
def build_bank():
    donors = _load_painted()
    def get(band, code):
        for b in (band, 1, 0, 2):
            if donors.get((b, code)): return donors[(b, code)]
        return []
    bank = []
    for band in range(BANDS):
        plain = [t for t in donors.get((band, 0), []) if t[..., 3].min() == 255]
        if len(plain) < 6:   # 帯に素の岩が足りなければ、近い帯から借りて 6 つにする
            for b in (band, 1, 0, 2):
                plain += [t for t in donors.get((b, 0), []) if t[..., 3].min() == 255 and not any((t == q).all() for q in plain)]
                if len(plain) >= 6: break
        if len(plain) > 6:   # 目立つ飾り（光の筋など）の無い、帯の色に近い 6 枚
            med = np.median(np.array([t[..., :3].reshape(-1, 3).mean(0) for t in plain]), axis=0)
            plain.sort(key=lambda t: float(np.abs(t[..., :3].astype(int) - med).mean() + 6 * (t[..., :3].max(axis=2) > 200).mean() * 255))
            plain = plain[:6]
        while len(plain) < 6: plain.append(plain[len(plain) % max(1, len(plain))])
        slots = [None] * SLOT
        for v in range(6): slots[v] = plain[v]
        codes = [c for c in range(256) if CLS[c] != 255 and CLS[c] > 0]
        codes.sort(key=lambda c: CLS[c])
        side_don = {s: get(band, s) for s in (1, 2, 4, 8)}
        diag_don = {s: get(band, s) for s in (16, 32, 64, 128)}
        for code in codes:
            for v in range(2):
                t = plain[(v * 3 + CLS[code]) % 6].copy()
                D = 8
                def strip(side, n=D):
                    ds = side_don[side]
                    return ds[(v + CLS[code]) % len(ds)] if ds else None
                s = strip(1)
                if (code & 1) and s is not None: t[:10] = s[:10]
                s = strip(4)
                if (code & 4) and s is not None: t[-D:] = s[-D:]
                s = strip(2)
                if (code & 2) and s is not None: t[:, -D:] = s[:, -D:]
                s = strip(8)
                if (code & 8) and s is not None: t[:, :D] = s[:, :D]
                for bit, (ys, xs) in ((16, (slice(0, 10), slice(0, 10))), (32, (slice(0, 10), slice(-10, None))), (64, (slice(-10, None), slice(-10, None))), (128, (slice(-10, None), slice(0, 10)))):
                    if code & bit and diag_don[bit]:
                        d = diag_don[bit][(v + CLS[code]) % len(diag_don[bit])]; t[ys, xs] = d[ys, xs]
                slots[6 + (CLS[code] - 1) * 2 + v] = t
        bank += slots
    assert len(bank) == TILES
    return bank
def write_tileset(path, bank):
    per = 24; sheet = Image.new('RGBA', (per * TILE, ((len(bank) + per - 1) // per) * TILE), (0, 0, 0, 0))
    for i, t in enumerate(bank): sheet.paste(Image.fromarray(t, 'RGBA'), ((i % per) * TILE, (i // per) * TILE))
    sheet.save(path, optimize=True)
_bank = None
def render(rows, seed=0, bg=(30, 64, 112, 255)):
    global _bank
    if _bank is None: _bank = build_bank()
    im = Image.new('RGBA', (COLS * TILE, len(rows) * TILE), bg)
    for r, line in enumerate(index_map(rows, seed)):
        for c, i in enumerate(line):
            if i >= 0: im.alpha_composite(Image.fromarray(_bank[i], 'RGBA'), (c * TILE, r * TILE))
    return im
if __name__ == '__main__':
    bank = build_bank()
    write_tileset(ROOT / 'assets/v2/bg/terrain_tiles.png', bank)
    (ROOT / 'assets/v2/bg/terrain_map.json').write_text(json.dumps({'tile': TILE, 'cols': COLS, 'rows': ROWS, 'tiles': TILES, 'map': index_map(HAND_FULL, 0)}))
    print('terrain autotile bank', TILES, 'tiles')
