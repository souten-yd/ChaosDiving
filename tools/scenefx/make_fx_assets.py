#!/usr/bin/env python3
"""一枚絵に足す小さな絵（assets/v2/fx/sx_*.png）を、点を打って作る。色は画面の絵と同じ色（src/screens_v3.h の pal と下地の色）だけ。
旗と干物は下地（scr_harbor.png）から切り出し、傾けたコマを作る（下地の側は scenes.json の patch で消す）。
使い方: /data1tb/ControlDeck/runtime-lifecycle/.venv/bin/python tools/scenefx/make_fx_assets.py"""
import pathlib, sys
sys.dont_write_bytecode = True
from PIL import Image
ROOT = pathlib.Path(__file__).resolve().parents[2]
FX, BG = ROOT / 'assets/v2/fx', ROOT / 'assets/v2/bg'
PAL = {'W': 0xF2FFF4, 'C': 0xFFF1C9, 'G': 0xCBA66F, 'L': 0xFFD181, 'K': 0x0B1732, 'N': 0x27306B, 'R': 0xFF685C, 'r': 0xB8344A, 'B': 0x236CA0, 'b': 0x17407A,
       'S': 0x8FA3B8, 's': 0x56657E, 'T': 0x38C9CB, 't': 0x81F5DB, 'O': 0xF08A3C, 'o': 0xA86142, 'd': 0x5E3229, 'P': 0xF7A4A0, 'g': 0x2F6B58, 'e': 0x70B96A, 'h': 0x3B4A6B, 'c': 0xC9F0F4}
def art(name, rows, swap=None):
    rows = [r for r in rows.strip('\n').split('\n')]; w = max(len(r) for r in rows); im = Image.new('RGBA', (w, len(rows)))
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch in '. ': continue
            ch = (swap or {}).get(ch, ch); v = PAL[ch]; im.putpixel((x, y), (v >> 16, v >> 8 & 255, v & 255, 255))
    im.save(FX / f'{name}.png', optimize=True); return im
def frames(name, lst, swap=None):
    for i, r in enumerate(lst): art(f'{name}_{i}', r, swap)

# ---- かもめ（近く 9x4・遠く 5x3。0=翼を上げる 1=水平 2=下げる）
GULL = ['''
.s.....s.
..s...s..
...sWs...
....W....''', '''
.........
sss...sss
...sWs...
....W....''', '''
.........
...sWs...
.ss.W.ss.
s.......s''']
GULLF = ['''
s...s
.s.s.
..s..''', '''
.....
ss.ss
..s..''', '''
.....
.sss.
s...s''']
# ---- 歩く人（9x16・右向き。0/2=足を開く 1/3=閉じる）。a=髪 b=服 c=ズボン
WALK = ['''
...aaa...
..aaaaa..
..aaPPP..
..aPPPP..
...PPP...
..bbbbb..
.bbbbbbb.
.bPbbbbP.
.bPbbbbb.
..bbbbbP.
..ccccc..
..ccccc..
.ccc.ccc.
.cc...cc.
cc.....cc
KK.....KK''', '''
.........
...aaa...
..aaaaa..
..aaPPP..
..aPPPP..
...PPP...
..bbbbb..
.bbbbbbb.
.bbPbbb..
.bbPbbb..
..bbbbb..
..ccccc..
..ccccc..
...ccc...
...ccc...
...KKK...''', '''
...aaa...
..aaaaa..
..aaPPP..
..aPPPP..
...PPP...
..bbbbb..
.bbbbbbb.
.Pbbbbbb.
.Pbbbbbb.
..bbbbPb.
..ccccc..
..ccccc..
.ccc.ccc.
.cc...cc.
cc.....cc
KK.....KK''', '''
.........
...aaa...
..aaaaa..
..aaPPP..
..aPPPP..
...PPP...
..bbbbb..
.bbbbbbb.
..bbPbb..
..bbPbb..
..bbbbb..
..ccccc..
..ccccc..
...ccc...
...ccc...
...KKK...''']
UMBRELLA = '''
....RRRRR....
..RRRRRRRRR..
.RRRWRRRWRRR.
RRRWRRRRRWRRR
r..r..d..r..r
......d......
......d......'''
LANTERN = '''
.d.
OLO
OLO
.O.'''
BOAT = '''
.......K.......
.......K.......
.....CCCC......
.....CNCC..L...
dddddddddddddd.
.oooooooooooo..
..oooooooooo...'''
MOON = '''
...CCC...
.CCCCCCC.
.CCCCCLC.
CCLCCCCCC
CCCCCCCCC
CCCCCLCCC
.CLCCCCC.
.CCCCCCC.
...CCC...'''
BUBBLE = ['''
.ttt.
t.W.t
t...t
t...t
.ttt.''', '''
.t.
t.t
.t.''']
WCAP = ['''
............
....WW......
..cWWWWc....''', '''
.....WWW....
..cWWWWWWc..
.cc......cc.''', '''
............
.c..W..W.c..
..cc.cc.c...''']

def cloud(name, w, h, bumps):
    """底が平らな雲。bumps=(中心 x, 半径) の円の重ね。上の縁から下へ W、底の 1 行は c（影）"""
    im = Image.new('RGBA', (w, h)); base = h - 1
    for y in range(h):
        for x in range(w):
            hit = any((x - cx) * (x - cx) + (y - base) * (y - base) * 2 <= r * r * 2 and y <= base for cx, r in bumps) or (y >= base - 1 and bumps[0][0] - bumps[0][1] - 3 <= x <= bumps[-1][0] + bumps[-1][1] + 3)
            if hit:
                v = PAL['c'] if y == base else PAL['W']; im.putpixel((x, y), (v >> 16, v >> 8 & 255, v & 255, 255))
    im.save(FX / f'{name}.png', optimize=True)

def lift_harbor():
    """港の旗（赤）と干物を下地から切り出し、傾けたコマにする。戻り値は下地を埋める点（scenes.json の patch と同じ。test が照らす）"""
    src = Image.open(BG / 'scr_harbor.png').convert('RGB'); px = src.load(); patch = []
    def hexc(c): return '%02x%02x%02x' % c
    # 旗: 赤 2 色、x 205..214・y 100..107。棒は x=204
    flag = {(x, y): px[x, y] for y in range(100, 108) for x in range(205, 215) if hexc(px[x, y]) in ('ff685c', 'b8344a')}
    edge = {101: 207, 102: 209, 103: 211}   # 旗の裏を通る丘の縁（これより右は空）
    for (x, y) in sorted(flag):
        hill = x <= edge.get(y, 213); c = ('2f6b58' if (x + y) % 2 == 0 else '70b96a') if hill else 'ffd181'; patch.append([x, y, c])
    # コマ: 0=垂れる、1..4=はためく（列ごとに上下へずらす。棒から離れるほど大きく）
    W, H = 12, 14   # 置き場所は (205, 97)
    wave = [[0, 0, 0, 0, 1, 1, 1, 0, 0, 0], [0, 0, 1, 1, 1, 0, 0, -1, -1, 0], [0, 0, 0, -1, -1, -1, 0, 0, 1, 1], [0, 0, -1, -1, 0, 0, 1, 1, 1, 0]]
    im = Image.new('RGBA', (W, H))
    for y in range(8):   # 垂れる: 棒に沿って下がる 3 列
        for x in range(3 if y < 6 else 2 if y < 7 else 1): im.putpixel((x, 3 + y), (0xFF, 0x68, 0x5C, 255) if x < 2 else (0xB8, 0x34, 0x4A, 255))
    im.save(FX / 'sx_flag_0.png', optimize=True)
    for i, wv in enumerate(wave):
        im = Image.new('RGBA', (W, H))
        for (x, y), c in flag.items():
            dx = x - 205; ny = y - 97 + wv[min(dx, 9)]
            if 0 <= ny < H: im.putpixel((dx, ny), c + (255,))
        im.save(FX / f'sx_flag_{i + 1}.png', optimize=True)
    # 干物: 輪郭（0b1732）と身（cba66f）、x 158..176・y 114..119。綱（fff1c9）は下地に残す
    dry = {(x, y): px[x, y] for y in range(114, 120) for x in range(158, 177) if hexc(px[x, y]) in ('0b1732', 'cba66f')}
    def bgc(x, y):
        l = next((hexc(px[xx, y]) for xx in range(x - 1, 150, -1) if (xx, y) not in dry), '2f6b58'); r = next((hexc(px[xx, y]) for xx in range(x + 1, 184) if (xx, y) not in dry), '2f6b58')
        return '2f6b58' if l == r == '2f6b58' else ('2f6b58' if (x + y) % 2 == 0 else '70b96a')
    for (x, y) in sorted(dry): patch.append([x, y, 'fff1c9' if y == 114 and hexc(px[x - 1, y]) == 'fff1c9' and hexc(px[x + 1, y]) == 'fff1c9' else bgc(x, y)])
    # コマ: 0=まっすぐ、1=右へ少し、2=右へ大きく、3=左へ少し（行ごとに横へずらす。綱から離れるほど大きく）。置き場所は (156, 114)
    for i, sh in enumerate(([0] * 6, [0, 0, 0, 1, 1, 1], [0, 0, 1, 1, 2, 2], [0, 0, 0, -1, -1, -1])):
        im = Image.new('RGBA', (23, 6))
        for (x, y), c in dry.items(): im.putpixel((x - 156 + sh[y - 114], y - 114), c + (255,))
        im.save(FX / f'sx_dry_{i}.png', optimize=True)
    return patch

def main():
    frames('sx_gull', GULL); frames('sx_gullf', GULLF)
    frames('sx_walka', WALK, {'a': 'K', 'b': 'N', 'c': 'h'})   # 紺の法被の人
    frames('sx_walkb', WALK, {'a': 'L', 'b': 'C', 'c': 'B'})   # 麦わら帽子の人
    art('sx_umbrella', UMBRELLA); art('sx_lantern', LANTERN); art('sx_boat', BOAT); art('sx_moon', MOON)
    frames('sx_bubble', BUBBLE); frames('sx_wcap', WCAP)
    cloud('sx_cloud_0', 34, 9, [(9, 5), (17, 8), (25, 5)]); cloud('sx_cloud_1', 24, 7, [(8, 5), (15, 6)]); cloud('sx_cloud_2', 52, 12, [(10, 6), (20, 10), (32, 11), (43, 6)])
    patch = lift_harbor()
    files = sorted(FX.glob('sx_*.png')); print(len(files), 'files', sum(f.stat().st_size for f in files), 'bytes'); return patch
if __name__ == '__main__': main()
