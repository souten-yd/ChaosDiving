#!/usr/bin/env python3
"""岩の 48x48 タイルを Pillow で 1 ドットずつ描く（輪郭 #0B1732・明/中/影の 3 段・光は左上）。pip install pillow。
使い方: python tools/make_rock_tiles.py [出力.png]  （既定 assets/v2/bg/rock_tiles.png）
タイル番号 = 変種 * 16 + mask。mask は隣が岩なら立つビット: 上=1・下=2・左=4・右=8（マップの外は岩として扱う）。
変種 0 = 苔と海藻、変種 1 = フジツボと珊瑚（上が空いているタイルにだけ飾りが付く）。シートは 8 列 x 4 行（384x192）。
同じ向きの辺は x（または y）だけで決まる揺れなので、隣のタイルと継ぎ目が合う。"""
import math, pathlib, sys
from PIL import Image

T = 48
OUT = (11, 23, 50, 255)
SHADOW = (40, 40, 56, 255)
MID = (76, 72, 84, 255)
LIGHT = (122, 114, 118, 255)
HI = (156, 146, 140, 255)
MOSS_D = (40, 96, 44, 255)
MOSS = (70, 140, 50, 255)
MOSS_L = (118, 186, 64, 255)
BARN = (226, 216, 192, 255)
BARN_S = (150, 134, 122, 255)
CORAL = (240, 150, 60, 255)
CORAL_L = (255, 200, 110, 255)
CORAL_D = (170, 80, 50, 255)


def h(*a):
    v = 2166136261
    for x in a:
        v = ((v ^ (x & 0xFFFFFFFF)) * 16777619) & 0xFFFFFFFF
    v ^= v >> 13
    return v & 0xFFFF


def jit(i, var, amp):
    """0 以上の揺れ。i=0 と i=47 で 0（隣のタイルと継ぎ目が合う）。"""
    k1, k2 = (2, 3) if var == 0 else (1, 4)
    v = amp * (math.sin(2 * math.pi * k1 * i / 47) * 0.6 + math.sin(2 * math.pi * k2 * i / 47) * 0.4)
    return max(0, int(round(v + amp * 0.5)) ) if 0 < i < 47 else 0


def tile(mask, var):
    U, D, L, R = bool(mask & 1), bool(mask & 2), bool(mask & 4), bool(mask & 8)
    im = Image.new('RGBA', (T, T), (0, 0, 0, 0))
    px = im.load()
    topoff = [(8 + jit(x, var, 3)) if not U else 0 for x in range(T)]
    botoff = [(1 + jit(x, var, 2)) if not D else 0 for x in range(T)]
    lefoff = [(2 + jit(y, var, 3)) if not L else 0 for y in range(T)]
    rigoff = [(2 + jit(y, var, 3)) if not R else 0 for y in range(T)]
    inside = [[False] * T for _ in range(T)]
    for y in range(T):
        for x in range(T):
            ok = y >= topoff[x] and y <= T - 1 - botoff[x] and x >= lefoff[y] and x <= T - 1 - rigoff[y]
            if ok and not U and not L and x + y < 14:
                ok = False
            if ok and not U and not R and (T - 1 - x) + y < 14:
                ok = False
            if ok and not D and not L and x + (T - 1 - y) < 8:
                ok = False
            if ok and not D and not R and (T - 1 - x) + (T - 1 - y) < 8:
                ok = False
            inside[y][x] = ok

    def dist(x, y):
        """露出している辺までの距離（上・左は光、下・右は影の判定に使う）。"""
        return (y - topoff[x] if not U else 99, x - lefoff[y] if not L else 99,
                (T - 1 - botoff[x]) - y if not D else 99, (T - 1 - rigoff[y]) - x if not R else 99)
    for y in range(T):
        for x in range(T):
            if not inside[y][x]:
                continue
            # 輪郭: 周りに外があれば
            edge = False
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < T and 0 <= ny < T and not inside[ny][nx]:
                    edge = True
            if edge:
                px[x, y] = OUT
                continue
            dt, dl, db, dr = dist(x, y)
            n = h(x, y, var)
            c = MID
            if dt <= 2 or dl <= 1:
                c = HI
            elif dt <= 5 or dl <= 3:
                c = LIGHT if (n % 5) else HI
            elif db <= 3 or dr <= 2:
                c = SHADOW
            elif db <= 6 or dr <= 4:
                c = SHADOW if (n % 3 == 0) else MID
            else:
                r = n % 20
                c = SHADOW if r < 2 else (LIGHT if r == 2 else MID)
            # 地層の筋（y だけで決まるので左右のタイルとつながる）
            if y in (13, 29, 41) and (h(x // 5, y, 7) % 3) and c == MID:
                c = SHADOW
            px[x, y] = c
    if not U:
        deco_top(px, inside, topoff, var, L, R)
    if mask == 15 and var == 1:
        barnacle(px, 10 + h(1, 2) % 26, 14 + h(3, 4) % 20, True)
    return im


def barnacle(px, cx, cy, big=False):
    for dx, dy, c in ((-1, 0, OUT), (-1, 1, OUT), (2, 0, OUT), (2, 1, OUT), (0, -1, OUT), (1, -1, OUT), (0, 2, OUT), (1, 2, OUT), (0, 0, BARN), (1, 0, BARN), (0, 1, BARN_S), (1, 1, BARN_S), (0, -2, BARN), (1, -2, BARN), (-1, -1, OUT), (2, -1, OUT), (0, -3, OUT), (1, -3, OUT)):
        x, y = cx + dx, cy + dy
        if 0 <= x < T and 0 <= y < T:
            px[x, y] = c


def blade(px, x, y0, hgt, lean):
    """海藻の葉: 2 ドット幅。下から上へ、y0 は岩の上面。"""
    for i in range(hgt):
        y = y0 - i
        xx = x + (lean if i > hgt // 2 else 0)
        if y < 0 or xx < 0 or xx + 1 >= T:
            continue
        px[xx, y] = MOSS_L
        px[xx + 1, y] = MOSS_D if i < hgt - 1 else px[xx + 1, y]
        if i == hgt - 1:
            px[xx, y] = MOSS


def deco_top(px, inside, topoff, var, L, R):
    xs = [x for x in range(4, T - 4)]
    if var == 0:
        # 苔: 上面の下 1〜3 ドットを緑に（途切れ途切れ）
        for x in range(T):
            if not inside[topoff[x]][x] if topoff[x] < T else True:
                continue
            run = h(x // 3, 11) % 4
            if run == 0:
                continue
            y = topoff[x]
            for k in range(2 + (run > 2)):
                if y + k < T and px[x, y + k][3] and px[x, y + k] != OUT:
                    px[x, y + k] = MOSS_L if k == 0 else MOSS
            if y + 1 < T and px[x, y][3] and px[x, y] != OUT:
                pass
        # 海藻 2 本
        for i, bx in enumerate((8 + h(5) % 8, 26 + h(6) % 12)):
            blade(px, bx, topoff[bx] - 1, 6 + h(i, 9) % 3, (-1, 1)[i % 2])
    else:
        for i, bx in enumerate((6 + h(7) % 6, 20 + h(8) % 6, 34 + h(9) % 6)):
            y = topoff[bx]
            barnacle(px, bx, y - 2) if i != 1 else coral(px, bx, y - 1)


def coral(px, x, y0):
    for dx, dy, c in ((0, 0, CORAL_D), (1, 0, CORAL_D), (0, -1, CORAL), (1, -1, CORAL), (0, -2, CORAL), (1, -2, CORAL_L), (-1, -3, CORAL), (0, -3, CORAL_L), (2, -3, CORAL), (1, -4, CORAL_L), (3, -4, CORAL_L), (-1, -4, CORAL_L)):
        xx, yy = x + dx, y0 + dy
        if 0 <= xx < T and 0 <= yy < T:
            px[xx, yy] = c


def main(out):
    sheet = Image.new('RGBA', (8 * T, 4 * T), (0, 0, 0, 0))
    for var in (0, 1):
        for m in range(16):
            i = var * 16 + m
            sheet.paste(tile(m, var), ((i % 8) * T, (i // 8) * T))
    pathlib.Path(out).parent.mkdir(parents=True, exist_ok=True)
    sheet.save(out)
    print('wrote', out)


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else str(pathlib.Path(__file__).resolve().parents[1] / 'assets/v2/bg/rock_tiles.png'))
