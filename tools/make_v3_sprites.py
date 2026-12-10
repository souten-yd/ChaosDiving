#!/usr/bin/env python3
"""新しい潜水の描き上がったドット絵（泡・潜水士のため/ダッシュ・魚の驚く/疲れる/包まれる・イカの噴射と墨・タコの穴・星ものの消えかけ・かごの札）を
assets/v2/fx へ取り込む。正本は design/docs/redesign/a-pixel/v3_sprites（読むだけ）。
  - 名前を平らにして fx/<名前>_<番号>.png に写す（gen_pack_json.py が拾う）
  - 手を入れるのは 2 つだけ: タコの「空の穴」（穴の絵 0 番から目を消す）／かごの札を 3 つに切る（枠数が 8 より多いとき中ほどを繰り返して伸ばすため）
  - 手先の位置（anchors.json）は fx/anchors.json へ写す。C++（src/dive3_view.h）の kHand と tools/test_v3_sprites.py が揃っていることを見張る
使い方: python tools/make_v3_sprites.py [v3_sprites のパス]   （PIL が要る）。出力は git に入れる（pack.json の入力）。"""
import json, pathlib, shutil, sys
from PIL import Image
ROOT = pathlib.Path(__file__).resolve().parents[1]
SRC = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT.parent / 'design/docs/redesign/a-pixel/v3_sprites'
OUT = ROOT / 'assets/v2/fx'
def put(src, dst):
    for i in range(10):
        f = SRC / f'{src}_{i}.png'
        if not f.exists(): break
        shutil.copyfile(f, OUT / f'{dst}_{i}.png')
def main():
    if OUT.exists(): shutil.rmtree(OUT)
    OUT.mkdir(parents=True)
    for s in 'sml':
        put(f'bubble/shot_{s}', f'b_shot_{s}'); put(f'bubble/pop_{s}', f'b_pop_{s}'); put(f'bubble/wrap_{s}', f'b_wrap_{s}')
    put('ika/ink', 'ink')
    put('diver/charge', 'dv_charge'); put('diver/dash', 'dv_dash')
    shutil.copyfile(SRC / 'diver/anchors.json', OUT / 'anchors.json')
    for k in ('aji', 'ika'): put(f'fish/{k}_surprise', f'f_{k}_sur')
    put('fish/ika_tired', 'f_ika_tir'); put('ika/ika_jet', 'f_ika_jet')
    for k in ('aji', 'ika', 'tako', 'star'): put(f'fish/{k}_wrap', f'f_{k}_wrap')
    put('star/star_fade', 'f_star_fade'); put('tako/tako_hole', 'f_tako_hole')
    # タコの穴: 絵の台座（段々の灰色の石）は捨て、体と目だけを残す。穴の口と縁は描き手（dive3_view.h）が地形の岩の色で床へ開ける
    # 体の色（赤系・目の白）と、それに接する輪郭の暗い画素（0b1732）だけを残す。穴の口の高さ（行 63）から下は切る
    body = {(0xc6, 0x5b, 0x45), (0x6c, 0x3c, 0x3a), (0xd2, 0x7f, 0x6d), (0x4d, 0x2b, 0x29), (0xf4, 0xbf, 0xa6), (0xf4, 0xf7, 0xf8)}
    for i in range(6):
        im = Image.open(OUT / f'f_tako_hole_{i}.png').convert('RGBA'); w, h = im.size; src = im.copy()
        def isbody(x, y): return 0 <= x < w and 0 <= y < h and src.getpixel((x, y))[3] > 0 and src.getpixel((x, y))[:3] in body
        for y in range(h):
            for x in range(w):
                p = src.getpixel((x, y))
                if p[3] == 0 or y < 55: continue
                keep = y < 63 and (p[:3] in body or (p[:3] == (0x0b, 0x17, 0x32) and any(isbody(x + dx, y + dy) for dx in (-1, 0, 1) for dy in (-1, 0, 1))))
                if not keep: im.putpixel((x, y), (0, 0, 0, 0))
        im.save(OUT / f'f_tako_hole_{i}.png')
    # かご: 札 3 状態（空・一杯・あふれる）。left=0..30、mid=31..38（枠の上の飾りを消した 1 枠分）、rest=31..97。枠数 8 は left+rest、n 枠は left+mid*(n-8)+rest
    for n, st in (('t0', 'tag_empty'), ('t1', 'tag_full'), ('t2', 'tag_over')):
        for i in range(10):
            f = SRC / f'basket/{st}_{i}.png'
            if not f.exists(): break
            t = Image.open(f).convert('RGBA'); w, h = t.size
            top = next(y for y in range(h) if t.getpixel((5, y))[3] > 0)   # 枠の左の太い縦棒の一番上＝枠の上端
            t.crop((0, 0, 31, h)).save(OUT / f'bk_{n}_a_{i}.png')
            m = t.crop((31, 0, 39, h))
            for y in range(top): 
                for x in range(8): m.putpixel((x, y), (0, 0, 0, 0))
            m.save(OUT / f'bk_{n}_m_{i}.png')
            t.crop((31, 0, w, h)).save(OUT / f'bk_{n}_b_{i}.png')
    for k in ('aji', 'ika', 'tako', 'star'): put(f'basket/chip_{k}', f'bk_c_{k}')
    put('basket/slot_empty', 'bk_slot'); put('basket/slot_pending', 'bk_slotp')
    for n in (6, 14, 22): put(f'basket/fill_{n}', f'bk_f{n}')
    print('fx files', len(list(OUT.glob('*.png'))))
main()
