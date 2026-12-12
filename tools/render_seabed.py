#!/usr/bin/env python3
"""海底の全体図（PNG）。C++ の生成結果（test/dump_seabed）を、地形の tileset で描き、魚の置き場所などの印を重ねる。
同時に Python 側の autotile（tools/terrain_autotile.py）が C++ の見た目の地図と一致することを確かめる（一致しなければ失敗）。
使い方: python tools/render_seabed.py <dump_seabed の実行ファイル> <出力フォルダ> <種>...   （種は 5 か 5z7＝種 5 の海の区 7）   （手描きの地図は hand_autotile.png・hand_painted.png も作る）"""
import json, pathlib, subprocess, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import terrain_autotile as ta
ROOT = ta.ROOT; TILE = ta.TILE
COL = {18: (255, 90, 60), 0: (255, 214, 90), 1: (255, 120, 200), 2: (255, 150, 60), 3: (255, 255, 255), 4: (120, 255, 190), 5: (90, 255, 255), 6: (200, 120, 255), 7: (90, 160, 255), 8: (255, 60, 60)}
DUN = {10: ('K', (255, 220, 90)), 11: ('S', (120, 255, 120)), 12: ('$', (255, 190, 60)), 13: ('N', (230, 230, 255)), 14: ('X', (120, 255, 255)), 15: ('G', (255, 60, 60)), 16: ('D', (255, 150, 90)), 17: ('G', (200, 140, 255))}   # ObjKind 10..17
def sea_bg():
    im = Image.open(ROOT / 'assets/v2/bg/bg_sea.png').convert('RGBA'); return im.resize((ta.COLS * TILE, ta.ROWS * TILE))
def draw(d, bank_im):
    im = sea_bg(); ts = bank_im
    for r in range(ta.ROWS):
        for c in range(ta.COLS):
            i = d['tiles'][r * ta.COLS + c]
            if i >= 0: im.alpha_composite(ts.crop(((i % 24) * TILE, (i // 24) * TILE, (i % 24) * TILE + TILE, (i // 24) * TILE + TILE)), (c * TILE, r * TILE))
    base = im; im = Image.new('RGBA', base.size, (0, 0, 0, 0)); g = ImageDraw.Draw(im)
    for o in d['items']:
        k = o['k']; x, y = o['c'] * TILE, o['r'] * TILE
        if k == 7:   # 流れ（矢印つきの帯）
            g.rectangle([x, y + 4, x + o['w'] * TILE, y + o['h'] * TILE - 4], outline=COL[7] + (255,), fill=COL[7] + (40,))
            ax = x + o['w'] * TILE / 2; s = 1 if o['vx'] > 0 else -1
            g.polygon([(ax - 14 * s, y + 14), (ax + 14 * s, y + 24), (ax - 14 * s, y + 34)], fill=COL[7] + (255,))
        elif k == 6: g.rectangle([x, y, x + o['w'] * TILE, y + o['h'] * TILE], outline=COL[6] + (255,), fill=COL[6] + (70,)); g.text((x + 4, y + 2), 'SECRET', fill=(255, 255, 255, 255))
        elif k == 5: g.polygon([(x, y - 22), (x + 9, y - 6), (x - 9, y - 6)], fill=COL[5] + (255,)); g.line([(x, y - 6), (x, y)], fill=COL[5] + (255,), width=2)
        elif k == 3: g.regular_polygon((x, y, 14), 4, fill=COL[3] + (255,), outline=(255, 80, 200, 255)); g.text((x - 18, y + 14), 'STAR', fill=(255, 255, 255, 255))
        elif k == 0:
            g.ellipse([x - 22, y - 12, x + 22, y + 12], outline=COL[0] + (255,), width=2)
            g.text((x - 4, y - 5), str(o['n']), fill=COL[0] + (255,))
        elif k == 1: g.ellipse([x - 9, y - 9, x + 9, y + 9], fill=COL[1] + (255,)); g.text((x - 3, y - 5), 'I', fill=(0, 0, 0, 255))
        elif k == 2: g.rectangle([x - 9, y - 9, x + 9, y + 9], fill=COL[2] + (255,)); g.text((x - 3, y - 5), 'T', fill=(0, 0, 0, 255))
        elif k == 4: g.ellipse([x - 3, y - 3, x + 3, y + 3], fill=COL[4] + (255,))
        elif k == 8: g.rectangle([x - 8, y - 8, x + 8, y + 8], fill=COL[8] + (255,))
        elif k in DUN:   # ダンジョン: 鍵・盤・宝箱・記録・出口・番人・扉・入口の船体
            nm_, colr = DUN[k]
            if k in (14, 16): g.rectangle([x, y, x + max(o['w'], 1) * TILE, y + max(o['h'], 1) * TILE], outline=colr + (255,), width=3)
            elif k == 17: g.rectangle([x, y, x + o['w'] * TILE, y + o['h'] * TILE], outline=colr + (255,), width=2)
            else: g.rectangle([x - 12, y - 12, x + 12, y + 12], fill=colr + (255,), outline=(0, 0, 0, 255)); g.text((x - 4, y - 5), nm_, fill=(0, 0, 0, 255))
    ex = d['exit']; g.polygon([(ex * TILE, 2), (ex * TILE - 10, 16), (ex * TILE + 10, 16)], fill=(255, 255, 255, 255)); g.text((ex * TILE + 14, 4), 'EXIT', fill=(255, 255, 255, 255))
    # 凡例
    g.rectangle([4, ta.ROWS * TILE - 20, 560, ta.ROWS * TILE - 4], fill=(0, 0, 0, 150))
    g.text((8, ta.ROWS * TILE - 16), 'school(n)=yellow ring  I=squid  T=octopus  star=diamond  triangle=beacon  dot=shard  blue band=current  purple=secret', fill=(255, 255, 255, 255))
    g.text((8, 20), d['name'], fill=(255, 255, 255, 255))
    base.alpha_composite(im); return base
def main():
    exe, out = sys.argv[1], pathlib.Path(sys.argv[2]); seeds = sys.argv[3:]; out.mkdir(parents=True, exist_ok=True)
    bank_im = Image.new('RGBA', (24 * TILE, ((ta.TILES + 23) // 24) * TILE), (0, 0, 0, 0))   # パックでは分かれている帯（terrain.cdl＋terrain_d1..d5.cdl）を 1 枚へ並べ直す
    parts = [(Image.open(ROOT / 'assets/v2/bg/terrain_tiles.png').convert('RGBA'), 4 * ta.SLOT)] + [(Image.open(ROOT / f'assets/v2/bg/terrain_d{k}.png').convert('RGBA'), ta.SLOT) for k in range(1, ta.BANDS - 3)]
    gi = 0
    for sheet, n in parts:
        for j in range(n): bank_im.paste(sheet.crop(((j % 24) * TILE, (j // 24) * TILE, (j % 24) * TILE + TILE, (j // 24) * TILE + TILE)), ((gi % 24) * TILE, (gi // 24) * TILE)); gi += 1
    def run(args): return [json.loads(l) for l in subprocess.run([exe] + args, check=True, capture_output=True, text=True).stdout.splitlines()]
    bad = 0
    for d in run(['hand']) + (run(seeds) if seeds else []):
        py = ta.index_map(d['rows'], d['seed'], d.get('layer', 0))
        for o in d['items']:   # 入口（DunGate・kind 17）の中の岩は、そのダンジョンの帯（4 船体・5 洞・6 研究所・7 格納庫・8 冬眠区画）で描く。seabed.hpp の finalize と同じ決まり
            if o['k'] == 17:
                for r in range(int(o['r']), int(o['r'] + o['h'])):
                    for c in range(int(o['c']), int(o['c'] + o['w'])):
                        if py[r][c] >= 0: py[r][c] = (3 + min(5, max(1, int(o.get('tag', 1))))) * ta.SLOT + py[r][c] % ta.SLOT
        cpp = [d['tiles'][r * ta.COLS:(r + 1) * ta.COLS] for r in range(ta.ROWS)]
        if py != cpp: bad += 1; print('MISMATCH autotile python/C++:', d['name'])
        nm = 'hand_autotile' if d['name'] == 'hand' else 'seed_' + d['name']
        draw(d, bank_im).convert('RGB').save(out / (nm + '.png'))
    if (ROOT / 'assets/painted/terrain_painted_tiles.png').exists():
        pm = json.load(open(ROOT / 'assets/painted/terrain_painted_map.json'))['map']; pt = Image.open(ROOT / 'assets/painted/terrain_painted_tiles.png').convert('RGBA')
        im = sea_bg()
        for r in range(ta.ROWS_OLD):
            for c in range(ta.COLS):
                i = pm[r][c]
                if i >= 0: im.alpha_composite(pt.crop(((i % 24) * TILE, (i // 24) * TILE, (i % 24) * TILE + TILE, (i // 24) * TILE + TILE)), (c * TILE, r * TILE))
        im.convert('RGB').save(out / 'hand_painted.png')
    print('autotile python==C++' if not bad else f'{bad} mismatches'); sys.exit(1 if bad else 0)
main()
