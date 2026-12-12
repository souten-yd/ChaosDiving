#!/usr/bin/env python3
"""地形の autotile（include/chaos/seabed.hpp の autotileIndex と同じ決まり）。
  - 岩のマスごとに、水の向き 4 つ（北1・東2・南4・西8）と、斜めの角の水 4 つ（左上16・右上32・右下64・左下128。両隣が岩のときだけ）で 47 通り。
  - 帯は 12（浅場・中層・深場・星船の域＝層 0〜3 と、ダンジョンの壁 8 帯＝遺棄船・鳴き洞・研究所・格納庫・冬眠区画・結晶の書庫・落ちた軌道塔・核への回廊）。1 帯 78 枚（素の岩 8 変種・まっすぐな縁 4 変種ずつ・薄い板と細い柱 3 変種ずつ・角 2 変種ずつ・残り 1 つ）。計 936 枚。
  - 絵は tools/terrain_art.py が 1 ドットずつ描く（層ごとの岩の質感・上面の帯・陰・切れ込み）。手描きの 1 枚絵（assets/painted）は見比べ用に残す。
使い方: python tools/terrain_autotile.py   → assets/v2/bg/terrain_tiles.png（層 0〜3）・terrain_d1..d8.png（ダンジョンの壁 1 帯ずつ）と terrain_map.json（手描きの地図の見た目の地図＝既定）
他から: index_map(rows, seed, layer) で '#'/'.' の行から見た目の地図（番号の表。水は -1）、render(rows, seed, layer) で絵（PIL の RGBA）を作る。"""
import json, pathlib, sys
import numpy as np
from PIL import Image
ROOT = pathlib.Path(__file__).resolve().parents[1]
TILE = 48; COLS = 40; ROWS_OLD = 13; SEA_OFF = 15; ROWS = ROWS_OLD + SEA_OFF   # 縦は水面から海底まで 28 行（上の 15 行は開けた水・下が従来の 13 行の海底）
SLOT = 78; BANDS = 12; TILES = SLOT * BANDS; PLAIN = 8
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
def variants(code):
    if code == 0: return PLAIN
    if code in (1, 2, 4, 8): return 4
    if code in (5, 10): return 3   # 薄い板・細い柱（洞に多い）
    if code in (3, 6, 12, 9, 16, 32, 64, 128): return 2
    return 1
def _slot_base():
    a = {}; n = 0
    for code in sorted((c for c in range(256) if CLS[c] != 255), key=lambda c: CLS[c]): a[code] = n; n += variants(code)
    assert n == SLOT
    return a
SLOT_BASE = _slot_base()
def band_of_layer(layer): return max(0, min(BANDS - 1, layer))
def plain_variant(k, band=5):
    """鳴き洞・研究所・格納庫〜核の回廊（帯 5 以降）の素の壁の変種の選び方: 0〜3（面の質感）がほとんどで、4〜7（水晶・鉱脈・札・窓などの目立つ物）はまれ（洞は 1/32 ずつ・研究所は 2/32 ずつ）。C++ の autotilePlainVariant と同じ"""
    k %= 32
    if band >= 6: return k % 4 if k < 24 else 4 + (k - 24) // 2
    return k % 4 if k < 28 else 4 + (k - 28)
def tile_index(code, c, r, seed, layer=0):
    h = ((c * 73856093) ^ (r * 19349663) ^ ((seed & 0xFFFFFFFF) * 2654435761 & 0xFFFFFFFF)) & 0xFFFFFFFF
    h ^= h >> 13; h = (h * 0x5bd1e995) & 0xFFFFFFFF; h ^= h >> 15
    band = band_of_layer(layer)
    v = plain_variant(h >> 7, band) if code == 0 and band >= 5 else (h >> 7) % variants(code)
    return band * SLOT + SLOT_BASE[code] + v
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
def index_map(rows, seed=0, layer=0):
    out = []
    for r in range(len(rows)):
        line = []
        for c in range(COLS):
            line.append(tile_index(cell_code(rows, c, r), c, r, seed, layer) if rows[r][c] == '#' else -1)
        out.append(line)
    return out
def build_bank():
    import terrain_art
    bank = []
    for layer in range(BANDS):
        for code in sorted(SLOT_BASE, key=lambda c: SLOT_BASE[c]):
            for v in range(variants(code)): bank.append(terrain_art.make_tile(layer, code, v))
    assert len(bank) == TILES
    return bank
def write_tileset(path, bank):
    per = 24; sheet = Image.new('RGBA', (per * TILE, ((len(bank) + per - 1) // per) * TILE), (0, 0, 0, 0))
    for i, t in enumerate(bank): sheet.paste(Image.fromarray(t, 'RGBA'), ((i % per) * TILE, (i // per) * TILE))
    sheet.save(path, optimize=True)
_bank = None
def render(rows, seed=0, layer=0, bg=(30, 64, 112, 255)):
    global _bank
    if _bank is None: _bank = build_bank()
    im = Image.new('RGBA', (COLS * TILE, len(rows) * TILE), bg)
    for r, line in enumerate(index_map(rows, seed, layer)):
        for c, i in enumerate(line):
            if i >= 0: im.alpha_composite(Image.fromarray(_bank[i], 'RGBA'), (c * TILE, r * TILE))
    return im
if __name__ == '__main__':
    sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
    bank = build_bank()
    # パックへは分けて入れる: terrain.cdl＝層 0〜3 の 312 枚（常に読む）・terrain_d1..d8.cdl＝ダンジョンの壁 1 帯 78 枚ずつ（その海に入口があるときだけ読む。メモリの予算のため）
    write_tileset(ROOT / 'assets/v2/bg/terrain_tiles.png', bank[:4 * SLOT])
    for k in range(1, BANDS - 3): write_tileset(ROOT / f'assets/v2/bg/terrain_d{k}.png', bank[(3 + k) * SLOT:(4 + k) * SLOT])
    (ROOT / 'assets/v2/bg/terrain_map.json').write_text(json.dumps({'tile': TILE, 'cols': COLS, 'rows': ROWS, 'tiles': 4 * SLOT, 'map': index_map(HAND_FULL, 0)}))
    print('terrain autotile bank', TILES, 'tiles')
