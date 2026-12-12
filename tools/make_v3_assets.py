#!/usr/bin/env python3
"""新しい潜水（v3 試作）の素材を assets/v2 へ取り込む。正本は design/docs/redesign/v3/proto/assets（試作の絵）。
  - terrain.png（40x13 マス・48px。手描きの地形）→ 手描きの 1 枚絵を切った素材 assets/painted/terrain_painted_{tiles.png,map.json}（透明のマスは -1）。
    パックへ入る tileset（bg/terrain_tiles.png・terrain_map.json）は tools/terrain_autotile.py と terrain_art.py が層ごとに描く（海底は本体が生成して autotile するため。手描きの絵は見比べ用）
  - bg_sea.png → bg/bg_sea.png（そのまま）
  - 文字の札 l_*.png → ui/l_*.png（そのまま）／数字の帯 num_{w,g,r,big}.png → ui/n_{w,g,r,big}_NN.png（1 字 1 コマ）
使い方: python tools/make_v3_assets.py [試作の assets のパス]   （PIL が要る）。出力は git に入れる（pack.json の入力）。"""
import json, pathlib, sys
from PIL import Image
ROOT = pathlib.Path(__file__).resolve().parents[1]
SRC = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT.parent / 'design/docs/redesign/v3/proto/assets'
OUT = ROOT / 'assets/v2'
TILE = 48
def main():
    (OUT / 'bg').mkdir(parents=True, exist_ok=True); (OUT / 'ui').mkdir(parents=True, exist_ok=True)
    ter = Image.open(SRC / 'terrain.png').convert('RGBA')
    cols, rows = ter.width // TILE, ter.height // TILE
    uniq, grid = {}, []
    for r in range(rows):
        line = []
        for c in range(cols):
            t = ter.crop((c * TILE, r * TILE, (c + 1) * TILE, (r + 1) * TILE))
            if t.getchannel('A').getextrema()[1] == 0:
                line.append(-1); continue
            b = t.tobytes()
            if b not in uniq: uniq[b] = (len(uniq), t)
            line.append(uniq[b][0])
        grid.append(line)
    n = len(uniq); per = 24; sheet = Image.new('RGBA', (per * TILE, ((n + per - 1) // per) * TILE), (0, 0, 0, 0))
    for i, t in sorted(uniq.values(), key=lambda v: v[0]): sheet.paste(t, ((i % per) * TILE, (i // per) * TILE))
    (OUT.parent / 'painted').mkdir(exist_ok=True); sheet.save(OUT.parent / 'painted/terrain_painted_tiles.png', optimize=True)
    (OUT.parent / 'painted/terrain_painted_map.json').write_text(json.dumps({'tile': TILE, 'cols': cols, 'rows': rows, 'tiles': n, 'map': grid}))
    Image.open(SRC / 'bg_sea.png').convert('RGB').save(OUT / 'bg/bg_sea.png', optimize=True)
    sea_r()
    for f in sorted(SRC.glob('l_*.png')): Image.open(f).convert('RGBA').save(OUT / 'ui' / f.name, optimize=True)
    for k, cw in (('w', 9), ('g', 9), ('r', 9), ('big', 14)):
        im = Image.open(SRC / f'num_{k}.png').convert('RGBA'); cnt = im.width // cw
        for i in range(cnt): im.crop((i * cw, 0, (i + 1) * cw, im.height)).save(OUT / f'ui/n_{k}_{i:02d}.png')
    print('terrain tiles', n, 'of', cols * rows, 'cells;', 'labels', len(list(SRC.glob('l_*.png'))))
def sea_r():
    # StopWatch（丸い 466x466 を 1 倍で見せる）用に、奥の海を左右へ 40px ずつ鏡写しで広げて 480x560 にする（継ぎ目は鏡なので連続）
    im = Image.open(SRC / 'bg_sea.png').convert('RGB'); w, h = im.size; pad = 40
    out = Image.new('RGB', (w + pad * 2, h))
    out.paste(im, (pad, 0))
    out.paste(im.crop((0, 0, pad, h)).transpose(Image.FLIP_LEFT_RIGHT), (0, 0))
    out.paste(im.crop((w - pad, 0, w, h)).transpose(Image.FLIP_LEFT_RIGHT), (w + pad, 0))
    out.save(OUT / 'bg/bg_sea_r.png', optimize=True)
main()
