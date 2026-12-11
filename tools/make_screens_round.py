#!/usr/bin/env python3
"""丸い画面（StopWatch 466x466）の、潜水以外の画面の見本。
基準は design/docs/redesign/v3/screens/stopwatch_01_harbor・03_result（円の内側 半径 217 に収める・縦長で中央寄せ・押す場所は 48px 以上）。
札・小さな絵・下地は CoreS3 と同じ物（assets/v2/scr・bg。増やさない）。下地 320x240 は置いた所から外へ端の色を伸ばす（見本の港と同じやり方）。
本体 src/screens_round.h が同じ名前・同じ座標で描く。触る場所は include/chaos/screen_hits_round.hpp（下の表と同じ数字）。
使い方: /data1tb/ControlDeck/runtime-lifecycle/.venv/bin/python tools/make_screens_round.py
出力: docs/redesign/v3/screens_round/round_NN_*.png と @2x"""
import math, pathlib, sys
sys.dont_write_bytecode = True
from PIL import Image, ImageDraw
ROOT = pathlib.Path(__file__).resolve().parents[1]
V3 = ROOT.parent / 'design/docs/redesign/v3'
DESIGN = V3.parents[2]
for p in (V3 / 'tools', DESIGN / 'tools' / 'concept_art', ROOT / 'tools'):
    sys.path.insert(0, str(p))
import make_screens as M  # noqa: E402
import screens2_defs as D  # noqa: E402
OUT = ROOT / 'docs/redesign/v3/screens_round'
SCR, BG = ROOT / 'assets/v2/scr', ROOT / 'assets/v2/bg'
def hx(v): return ((v >> 16) & 255, (v >> 8) & 255, v & 255)
# 色は src/screens_v3.h の pal() と同じ
K0, K1, CR, G1, LT, WH, C1, C2, WA, NV = map(hx, (0x050A1A, 0x0B1732, 0xFFF1C9, 0xCBA66F, 0xFFD181, 0xF2FFF4, 0x38C9CB, 0x81F5DB, 0xFF685C, 0x27306B))
H1, H2, H3, P0, P1, P2, P3, GY, B2, B3, TL, GD = map(hx, (0x232C55, 0x3A477C, 0x5C6CA6, 0x241A4A, 0x4A349A, 0x8A6BE8, 0xC4B0FF, 0x8FA3B8, 0x17407A, 0x236CA0, 0x3B4A6B, 0x56657E))
AD = hx(0x2F6B58)
NUMCOL = {'w': WH, 'g': LT, 'r': WA, 'c': C2}
_im = None


# ---- 本体（src/screens_v3.h・screens_round.h）と同じ名前の道具
def plate(n): return Image.open(SCR / f'{n}.png').convert('RGBA')
def pw(n): return plate(n).width
def T(n, x, y, align=0):
    g = plate(n); _im.alpha_composite(g, (int(x - (g.width // 2 if align == 1 else g.width if align == 2 else 0)), int(y))); return g.width
def put(n, cx, cy):
    g = plate(n); _im.alpha_composite(g, (int(cx - g.width / 2.0), int(cy - g.height / 2.0)))
def fmt(s): return s.replace('Y', '¥').replace('x', '×')
def num(s, x, y, col='w', align=0): return M.txt(_im, x, y, fmt(s), 12, NUMCOL[col], 'lmr'[align])
def numw(s): return M.B.label(fmt(s), 12, WH).width
def box(x0, y0, x1, y1, border, fill=K1, inner=None): M.panel(_im, (x0, y0, x1, y1), border, fill, inner)
def boxHit(b, border, fill=K1, inner=None): box(b[0], b[1], b[0] + b[2], b[1] + b[3], border, fill, inner)
def rect(x, y, w, h, col): ImageDraw.Draw(_im).rectangle((x, y, x + w - 1, y + h - 1), fill=col + (255,))
def line(x0, y0, x1, y1, col): ImageDraw.Draw(_im).line((x0, y0, x1, y1), fill=col + (255,))
def diamond(cx, cy, r, col): M.diamond(_im, cx, cy, r, col)
def ellipse(x0, y0, x1, y1, col): ImageDraw.Draw(_im).ellipse((x0, y0, x1, y1), fill=col + (255,))
def center(b, n): g = plate(n); _im.alpha_composite(g, (b[0] + (b[2] - g.width) // 2, b[1] + (b[3] - g.height) // 2))
def q565(c): return ((c[0] >> 3) << 3 | c[0] >> 5, (c[1] >> 2) << 2 | c[1] >> 6, (c[2] >> 3) << 3 | c[2] >> 5)
def mix3(a, b, t): return tuple((a[i] * (256 - t) + b[i] * t) >> 8 for i in range(3))
def bgR(n, ox, oy, below=None, top=None):
    """下地 320x240 を (ox,oy) に置き、外へ伸ばす（src/screens_round.h の bgR と同じ整数の式・16bit 色）。
    横は端の 16 列×前後 3 行の平均へ 8px で移して外ほど K0 へ寄せる、上は一番上の行を写して top の色へ寄せる、below があれば下は単色。"""
    global _im
    src = Image.open(BG / f'scr_{n}.png').convert('RGB').load(); W = 466
    G = [[q565(K0)] * W for _ in range(W)]
    for y in range(240):
        for x in range(320): G[oy + y][ox + x] = q565(src[x, y])
    y0, y1 = max(0, oy), min(W, oy + 240); dk = q565(K0)
    for y in range(y0, y1):
        for side in (0, 1):
            ex, bx, w = (ox + 319, ox + 304, W - (ox + 320)) if side else (ox, ox, ox)
            if w <= 0: continue
            px = [G[yy][x] for yy in range(max(y0, y - 3), min(y1 - 1, y + 3) + 1) for x in range(bx, bx + 16)]
            band = tuple(sum(p[i] for p in px) // len(px) for i in range(3)); edge = G[y][ex]
            for d in range(1, w + 1): G[y][ex + d if side else ex - d] = q565(mix3(mix3(edge, band, min(d, 8) * 32), dk, d * 80 // w))
    for y in range(y0):
        G[y] = list(G[y0]) if top is None else [q565(mix3(p, q565(top), (y0 - y) * 192 // y0)) for p in G[y0]]
    for y in range(y1, W): G[y] = list(G[y1 - 1])
    _im = Image.new('RGB', (W, W)); _im.putdata([p for row in G for p in row]); _im = _im.convert('RGBA')
    if below: rect(0, oy + 240, 466, 466 - oy - 240, below)
def softBg(kind):
    """暗い下地（chart・journal・gear・newfish）はコードで描く（src/screens_round.h の softBg と同じ整数の式）。"""
    global _im
    import numpy as np
    Bm = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]); y, x = np.mgrid[0:466, 0:466]
    B1c, B2c, H0c, P1c = hx(0x12264F), hx(0x17407A), hx(0x141A36), hx(0x4A349A)
    ramp, seg = {'chart': ((K0, K1, B1c, B1c), 2), 'journal': ((K0, K1, B1c, B2c), 3), 'gear': ((K0, H0c, H1, H1), 2), 'newfish': ((K0, P0, P1c, P1c), 2)}[kind]
    if kind == 'chart': L = np.full((466, 466), 11)
    elif kind == 'journal': L = 24 - y * 48 // 820
    elif kind == 'gear': L = (176 - y * 320 // 970 + ((x // 40 + y // 40) % 2) * 26) // 10
    else: d = np.floor(np.sqrt((x - 233) ** 2 + (y - 200) ** 2)).astype(int); L = np.floor_divide((285 - 2 * d) * 16, 190)
    L = np.clip(L, 0, seg * 16); i = np.minimum(seg - 1, L // 16); t = L - i * 16; pick = i + (Bm[y & 3, x & 3] < t)
    def q(c): return ((c[0] >> 3) << 3 | c[0] >> 5, (c[1] >> 2) << 2 | c[1] >> 6, (c[2] >> 3) << 3 | c[2] >> 5)   # 本体と同じ 16bit 色
    _im = Image.fromarray(np.array([q(c) for c in ramp], np.uint8)[pick], 'RGB').convert('RGBA')
def button(b, n, hot): boxHit(b, LT if hot else CR, NV if hot else K1, G1 if hot else None); center(b, n)
def chip(b, n, border): box(b[0], b[1], b[0] + b[2], b[1] + 18, border, K1); center((b[0], b[1], b[2], 18), n)
def coin_chip(b, s): box(b[0], b[1], b[0] + b[2], b[1] + 18, G1); num(s, b[0] + b[2] // 2, b[1] + 3, 'g', 1)
def cost(x, y, coins, parts, okc=True, okp=True):
    x += num(f'Y{coins}', x, y, 'g' if okc else 'r') + 12; diamond(x - 6, y + 7, 4, C2); num(str(parts), x, y, 'w' if okp else 'r')
def arrows(): button(jPrev, 'j_prev', False); button(jNext, 'j_next', False)
def pager(s, y):
    wl, wr, wn = pw('j_prev'), pw('j_next'), numw(s); x = 233 - (wl + 6 + wn + 6 + wr) // 2
    T('j_prev', x, y); num(s, x + wl + 6, y, 'g'); T('j_next', x + wl + 6 + wn + 6, y)
def row(y, parts):
    """札と数字を横に並べて中央へ。parts: ('p', 名前, dy) / ('n', 文字, 色, dy) / ('g', すきま)"""
    w = sum(pw(p[1]) if p[0] == 'p' else numw(p[1]) if p[0] == 'n' else p[1] for p in parts); x = 233 - w // 2
    for p in parts:
        if p[0] == 'p': x += T(p[1], x, y + (p[2] if len(p) > 2 else 0))
        elif p[0] == 'n': x += num(p[1], x, y + (p[3] if len(p) > 3 else 0), p[2])
        else: x += p[1]
def save(name):
    OUT.mkdir(parents=True, exist_ok=True); M.OUT = OUT; M.round_save(_im, name)


# ---- 触る場所（include/chaos/screen_hits_round.hpp と同じ）
kBack = (138, 378, 92, 48); kFootR = (236, 378, 92, 48); jPrev = (24, 185, 48, 96); jNext = (394, 185, 48, 96)
hCoins = (144, 40, 62, 18); hTide = (210, 40, 112, 18); hGain = (202, 62, 62, 18)
hShop = (70, 312, 74, 52); hDive = (154, 336, 74, 52); hFish = (238, 336, 74, 52); hUki = (322, 312, 74, 52)
hGear = (25, 185, 48, 48); hBook = (25, 237, 48, 48); hSound = (393, 185, 48, 48); hExit = (393, 237, 48, 48)
def sCard(i): return (85 + i * 102, 100, 92, 88)
sOpen = (165, 250, 136, 52); sCoins = (168, 58, 62, 18); sRep = (234, 58, 64, 18); sRequest = (85, 196, 296, 46); sCoins1 = (202, 58, 62, 18)
def gRow(i): return (85, 88 + i * 52, 296, 48)
gUp = (143, 300, 180, 48); cGo = (285, 234, 102, 56)
def jCard(i): return (77 + (i % 4) * 78, 90 + (i // 4) * 62, 74, 58)
jMap = (79, 272, 100, 48); jRec = (183, 272, 100, 48); jHelp = (287, 272, 100, 48)
def rRow(i): return (79, 112 + i * 88, 308, 82)
def rBtn(i): return (295, 132 + i * 88, 86, 48)
def lTab(i): return (109 + i * 84, 58, 80, 48)
def dOpt(i): return (79 + (i % 2) * 157, 92 + (i // 2) * 58, 151, 54)
dSend = (165, 264, 136, 52)
def fShadow(i): return (183 + i * 68, 154, 60, 56)
fAct = (285, 242, 102, 56); fSite = (237, 54, 100, 48); fAuto = (129, 54, 100, 48)
def spRow(i): return (85, 96 + i * 102, 296, 96)
def spTog(i): return (169, 138 + i * 102, 112, 48)
def spSell(i): return (289, 138 + i * 102, 86, 48)
stGo = (89, 236, 140, 56); stNo = (237, 236, 140, 56)
gdPrev = (79, 310, 96, 52); gdSkip = (185, 310, 96, 52); gdNext = (291, 310, 96, 52)   # 遊び方の案内
sfRetry = (89, 270, 140, 56); sfExit = (237, 270, 140, 56); sfSave = (89, 270, 288, 56)   # 保存失敗


def menu_button(b, label, icon, hot, badge):
    x, y, w, h = b; boxHit(b, LT if hot else CR, NV if hot else K1, G1 if hot else None); put(icon, x + w // 2, y + h // 2 - 7); T(label, x + w // 2, y + h - 17, 1)
    if badge:
        d = ImageDraw.Draw(_im); d.ellipse((x + w - 13, y - 4, x + w - 3, y + 6), fill=WA + (255,), outline=WH + (255,)); d.rectangle((x + w - 9, y - 2, x + w - 8, y + 2), fill=WH + (255,)); d.point((x + w - 9, y + 4), fill=WH + (255,))


def title():
    bgR('title', 73, 96, K0, hx(0x241A4A)); T('tl_sub', 233, 60, 1); T('tl_main', 233, 278, 1)
    box(169, 318, 297, 366, LT, K1); T('tl_tap', 233, 335, 1)
    T('tl_ver', 190, 392); w = T('tl_day', 276, 392, 2); num('3', 276 - w - 3, 392, 'w', 2); save('round_01_title')


def harbor():
    bgR('harbor', 73, 120, None, hx(0x3E8FD0)); coin_chip(hCoins, 'Y1,280'); chip(hTide, 'h_thaze', CR); diamond(hTide[0] + 10, hTide[1] + 9, 5, P2)
    button(hGear, 'h_gear', False); button(hBook, 'h_book', False); button(hSound, 'h_snd1', False); button(hExit, 'h_exit', False)
    menu_button(hShop, 'h_shop', 'ih_sushi', False, True); menu_button(hDive, 'h_dive', 'ih_diver', True, False)
    menu_button(hFish, 'h_fish', 'ih_aji', False, False); menu_button(hUki, 'h_uki', 'ih_uki', False, False); save('round_02_harbor')


def shop_head(title_plate, sub):
    bgR('shop', 73, 22); T(title_plate, 233, 28, 1); T(sub, 233, 80, 1)


def shop():
    shop_head('sh_title', 'sh_tonight'); coin_chip(sCoins, 'Y1,280')
    boxHit(sRep, CR); T('sh_rep', sRep[0] + 6, sRep[1] + 3)
    for i in range(3): diamond(sRep[0] + 40 + i * 9, sRep[1] + 9, 3, LT if i < 2 else H3)
    for i, (k, price, n, hot) in enumerate(((0, 10, 6, False), (1, 15, 2, False), (3, 65, 1, True))):
        x, y = sCard(i)[0], sCard(i)[1]; box(x, y, x + 92, y + 88, LT if hot else CR, K1, G1 if hot else None); ellipse(x + 18, y + 34, x + 74, y + 48, H1)
        put('is_' + ('aji', 'ika', 'tako', 'star')[k], x + 46, y + 28); T(f'sd{k}h' if hot else f'sd{k}', x + 46, y + 52, 1)
        num(f'Y{price}', x + 8, y + 69, 'g'); num(f'x{n}', x + 84, y + 69, 'w', 2)
        if hot: T('sh_sign', x + 46, y + 2, 1)
    boxHit(sRequest, P2); diamond(99, 219, 7, P2); diamond(99, 219, 3, C2)
    w = T('sh_req', 113, 201); T('sd2', 113 + w + 4, 201); w = T('sh_rew', 113, 221); num('Y12', 113 + w + 4, 221, 'g')
    button(sOpen, 'sh_open', True); T('sh_hint3', 233, 312, 1)
    row(332, [('p', 'sh_stock'), ('g', 4), ('n', '9', 'w'), ('g', 4), ('p', 'sh_dish')])
    button(kBack, 'sh_back', False); button(kFootR, 'sh_spec', False); save('round_03_shop')


def gear():
    softBg('gear'); T('g_title', 233, 24, 1); row(48, [('p', 'g_parts'), ('g', 4), ('n', '7', 'w')])
    for i, (lv, cc, pp) in enumerate(((2, 0, 0), (1, 180, 3), (1, 180, 3), (0, 60, 1))):
        b = gRow(i); x, y = b[0], b[1]; hot = i == 1; boxHit(b, LT if hot else CR, NV if hot else K1)
        T(f'gn{i}h' if hot else f'gn{i}', x + 8, y + 5)
        for j in range(2): rect(x + 84 + j * 12, y + 9, 9, 7, C1 if j < lv else H1); ImageDraw.Draw(_im).rectangle((x + 84 + j * 12, y + 9, x + 92 + j * 12, y + 15), outline=K0 + (255,))
        T(f'ge{i}', x + 8, y + 27)
        if lv >= 2: T('g_mx', x + 288, y + 16, 2)
        else: num(f'Y{cc}', x + 258, y + 16, 'g', 2); diamond(x + 266, y + 23, 4, C2); num(str(pp), x + 288, y + 16, 'w', 2)
    button(gUp, 'g_up', True)
    row(356, [('p', 'g_air'), ('g', 14), ('p', 'g_cap'), ('g', 4), ('n', '8', 'w'), ('g', 4), ('p', 'g_slot')])
    button(kBack, 'sh_back', False); button(kFootR, 'g_lab', False); save('round_04_gear')


def chart():
    softBg('chart'); T('c_title', 233, 18, 1); T('c_home', 233, 38, 1); chip((204, 58, 58, 18), 'c_thaze', C1)
    box(80, 84, 386, 210, CR, K0); CW, CH, OX, OY = 15, 12, 83, 87
    top = [2, 2, 1, 1, 1, 2, 2, 1, 1, 1, 1, 2, 2, 2, 1, 1, 2, 2, 2, 2]; bot = [8, 8, 7, 7, 6, 6, 7, 8, 8, 8, 7, 7, 8, 8, 9, 9, 8, 8, 8, 8]
    for r in range(10):
        for q in range(20):
            x, y = OX + q * CW, OY + r * CH; solid = r < top[q] or r >= bot[q] or (r == 0 and q != 1)
            if solid:
                rect(x, y, CW, CH, H1 if r >= 7 else TL)
                if r > 0 and not (r - 1 < top[q] or r - 1 >= bot[q]): rect(x, y, CW, 1, H3 if r >= 7 else GD)
            else:
                rect(x, y, CW, CH, B3 if r < 4 else B2 if r < 7 else P0)
                if r == 4 and 6 <= q <= 11:
                    cy = y + CH // 2; line(x + 3, cy, x + CW - 4, cy, C1); line(x + CW - 4, cy, x + CW - 6, cy - 2, C1); line(x + CW - 4, cy, x + CW - 6, cy + 2, C1)
    def mark(q, r, col, ring):
        x, y = OX + q * CW + CW // 2, OY + r * CH + CH // 2; diamond(x, y, 4, col)
        if ring: ImageDraw.Draw(_im).ellipse((x - 6, y - 6, x + 6, y + 6), outline=col + (255,))
    mark(1, 0, LT, False); mark(18, 7, P3, True)
    for i, (n, col) in enumerate((('cl_in', LT), ('cl_beacon', C2), ('cl_flow', C1), ('c_lrec', P3))): diamond(96 + i * 74, 224, 4, col); T(n, 104 + i * 74, 216)
    box(79, 234, 279, 290, CR)
    x = 87; x += T('c_seen', x, 238) + 4; x += num('4/48', x, 238, 'w') + 4; T('c_species', x, 238)
    T('bm0', 87, 254); T('c_tthaze', 87, 271)
    boxHit(cGo, LT, NV, G1); T('c_from', 336, 244, 1); T('c_dive', 336, 264, 1)
    pager('0/0', 302); arrows(); button(kBack, 'sh_back', False); button(kFootR, 'c_scan', False); save('round_05_chart')


def journal():
    softBg('journal'); T('j_title', 233, 22, 1); row(46, [('n', '4/50', 'g'), ('g', 3), ('p', 'j_species')])
    names = ['aji', 'ika', 'tako', 'star']; kinds = [0, 1, 2, 3, 0, 2, 0, 2]
    for i in range(8):
        b = jCard(i); known = i < 4; hot = i == 3; boxHit(b, LT if hot else CR if known else H2, NV if hot else K1)
        put(('if_' if known else 'ig_') + names[kinds[i]], b[0] + 37, b[1] + 24); T(f'sn{i:02d}' if known else 'j_unk', b[0] + 37, b[1] + 41, 1)
    box(79, 216, 387, 264, P2); put('if_star1', 113, 240); T('sn03', 149, 219); T('jk3', 149, 234); w = T('jz2', 149, 247); T('jw4', 149 + w + 8, 247)
    button(jMap, 'j_map', False); button(jRec, 'j_rec', False); button(jHelp, 'j_help', False)
    pager('1/7', 334); arrows(); button(kBack, 'sh_back', False); button(kFootR, 'j_goal', False); save('round_06_journal')


def newfish():
    softBg('newfish'); d = ImageDraw.Draw(_im)
    for a in range(0, 360, 30):
        ca, sa = math.cos(math.radians(a)), math.sin(math.radians(a)); d.line((int(233 + ca * 62), int(200 + sa * 62), int(233 + ca * 86), int(200 + sa * 86)), fill=C2 + (255,))
    d.ellipse((233 - 52, 200 - 52, 233 + 52, 200 + 52), outline=C2 + (255,)); put('ix_star', 233, 200); T('nf_star', 233, 70, 1)
    box(133, 296, 333, 340, P2, K1, G1); T('sb03', 233, 300, 1); row(318, [('p', 'nk3'), ('g', 6), ('p', 'nf_dot'), ('g', 6), ('p', 'nz2')])
    T('nf_reg', 233, 356, 1); save('round_09_newfish')


def goals():
    softBg('journal'); T('gl_title', 233, 24, 1); row(54, [('p', 'gl_count'), ('g', 4), ('n', '0/8', 'g')])
    for i, (gid, prog, target, coins, parts, st) in enumerate(((0, 3, 3, 60, 1, 'claim'), (1, 9, 15, 100, 2, 'lock'))):
        b = rRow(i); x, y = b[0], b[1]; boxHit(b, LT if st == 'claim' else CR); T(f'gl{gid}', x + 8, y + 6)
        xx = x + 8 + T('gl_prog', x + 8, y + 28) + 4; num(f'{prog}/{target}', xx, y + 27, 'w'); xx = x + 98 + T('gl_rew', x + 98, y + 28) + 4; cost(xx, y + 27, coins, parts)
        rect(x + 8, y + 52, 194, 10, K0); rect(x + 9, y + 53, 192, 8, H1); rect(x + 9, y + 53, 192 * prog // target, 8, LT if prog >= target else C1)
        button(rBtn(i), 'b_claim' if st == 'claim' else 'b_lock', st == 'claim')
    pager('1/4', 302); arrows(); button(kBack, 'b_book', False); save('round_11_goals')


def archive():
    softBg('chart'); T('rs_title', 233, 24, 1); chip((204, 50, 58, 18), 'rs_kind0', P2)
    box(79, 88, 387, 292, P2); diamond(101, 112, 7, P2); diamond(101, 112, 3, C2); T('rs_t0', 119, 103)
    for i in range(3): T(f'rs_l0_{i}', 99, 140 + i * 26)
    rect(99, 226, 268, 1, H2); T('rs_term0', 99, 240)
    pager('1/6', 306); arrows(); button(kBack, 'sh_back', False); button(kFootR, 'rs_map', False); save('round_12_archive')


def lab():
    softBg('gear'); T('lb_title', 233, 16, 1); row(37, [('p', 'g_parts'), ('g', 4), ('n', '7', 'w')])
    for i in range(3): boxHit(lTab(i), LT if i == 0 else CR, NV if i == 0 else K1); center(lTab(i), f'lb_tab{i}h' if i == 0 else f'lb_tab{i}')
    b = rRow(0); x, y = b[0], b[1]; boxHit(b, CR); T('lb_n0', x + 8, y + 6); T('lb_e0', x + 8, y + 27); cost(x + 8, y + 52, 80, 2); button(rBtn(0), 'lb_go', True)
    b = rRow(1); x, y = b[0], b[1]; boxHit(b, CR); T('lb_n1', x + 8, y + 6); T('lb_e1', x + 8, y + 27)
    xx = x + 8 + T('lb_need', x + 8, y + 53) + 4; xx += T('lb_rec', xx, y + 53) + 3; xx += num('2', xx, y + 52, 'r') + 6; T('lb_prior', xx, y + 53)
    button(rBtn(1), 'b_lock', False); button(kBack, 'sh_back', False); button(kFootR, 'lb_gear', False); save('round_13_lab')


def drone_config():
    softBg('chart'); T('dr_title', 233, 24, 1)
    for i, lab_ in enumerate(('dr_lmode', 'dr_ltime', 'dr_ldest', 'dr_lomit')):
        b = dOpt(i); x, y, w = b[0], b[1], b[2]; boxHit(b, CR); T(lab_, x + 7, y + 5); diamond(x + w - 12, y + 34, 3, LT)
        if i == 0: T('dr_m1', x + 7, y + 26)
        elif i == 1: T('dr_t1', x + 7, y + 26)
        elif i == 2: xx = x + 7 + T('dr_sec', x + 7, y + 26) + 3; xx += num('3', xx, y + 27, 'w') + 3; T('dr_ku', xx, y + 26)
        else: T('dr_mod3', x + 7, y + 26); T('dr_spare', x + w - 7, y + 5, 2)
    box(79, 212, 387, 256, P2); put('ih_uki', 97, 234); T('bm1', 115, 216); xx = 115 + T('dr_tip', 115, 236) + 4; T('dr_md1', xx, 236)
    button(dSend, 'dr_send', True); button(kBack, 'sh_back', False); button(kFootR, 'dr_hull', False); save('round_14_uki')


def drone_active():
    softBg('chart'); T('dr_out', 233, 24, 1); row(50, [('p', 'dr_sec'), ('g', 3), ('n', '3', 'w', 1), ('g', 3), ('p', 'dr_ku')]); rooms = 5
    box(79, 84, 387, 204, CR, K0); rect(80, 85, 306, 54, B2); rect(80, 139, 306, 64, hx(0x12264F)); rect(80, 138, 306, 1, B3)
    def at(i): return 107 + i * 36, 164 + (i % 2) * 14
    for i in range(1, 8): line(*at(i - 1), *at(i), H3 if i > rooms else C1)
    for i in range(8): diamond(*at(i), 5, C2 if i < rooms else H3); diamond(*at(i), 2, WH if i < rooms else H1)
    put('i_uki2', 107 + min(rooms, 7) * 36, 118)
    box(79, 212, 387, 264, P2); xx = 87 + T('dr_rooms', 87, 220) + 6; num(f'{rooms}/8', xx, 220, 'g')
    xx = 379 - T('dr_s', 379, 220, 2) - 3; xx -= num('1350', xx, 220, 'w', 2) + 4; T('dr_left', xx, 220, 2)
    for i in range(8): rect(87 + i * 37, 244, 33, 10, K0); rect(88 + i * 37, 245, 31, 8, C1 if i < rooms else H1)
    button(kBack, 'sh_back', False); save('round_15_uki_out')


def drone_reward():
    softBg('chart'); T('dr_back', 233, 24, 1); box(79, 84, 387, 204, CR); put('i_uki2', 113, 144)
    T('dr_rooms', 153, 94); num('6/8', 377, 94, 'g', 2); T('g_parts', 153, 116); num('+5', 377, 116, 'w', 2); rect(153, 137, 224, 1, H2)
    for i, (k, n) in enumerate((('aji', 4), ('ika', 2), ('tako', 0))): put(f'if_{k}', 185 + i * 76, 160); num(f'x{n}', 185 + i * 76, 184, 'w', 1)
    box(79, 212, 387, 256, P2); xx = 87 + T('dr_md1', 87, 227) + 4; T('dr_needs', xx, 227)
    button(dSend, 'b_claim', True); button(kBack, 'sh_back', False); save('round_16_uki_back')


def drone_upgrade():
    softBg('gear'); T('dr_utitle', 233, 24, 1); num('1/5', 233, 50, 'g', 1)
    box(79, 84, 387, 204, CR); put('i_uki2', 119, 144)
    xx = 163 + T('dr_hlv', 163, 96) + 6; num('1/2', xx, 97, 'g'); xx = 163 + T('dr_dur', 163, 122) + 6; num('3', xx, 122, 'w'); cost(163, 148, 200, 6, True, False)
    box(79, 212, 387, 256, P2); xx = 87 + T('g_parts', 87, 227) + 4; num('4', xx, 227, 'w'); num('Y1,280', 379, 227, 'g', 2)
    button(dSend, 'g_short', False); button(kBack, 'b_ret', False); button(kFootR, 'dr_nexttab', False); save('round_17_uki_hull')


def floatAt(x, y): rect(x - 2, y - 6, 5, 4, WA); rect(x - 2, y - 2, 5, 4, WH); rect(x, y - 10, 1, 4, K1)


def fishing(phase, name):
    bgR('fish', 73, 70, K0); T('i_pier', 73, 116)
    for y in range(136, 143): rect(0, y, 73, 1, _im.getpixel((73, y))[:3])   # 桟橋の板を左の端まで
    for i in range(3):
        x, y, w, h = fShadow(i)
        if not (i == 0 and phase == 'reel'): put('ig_aji', x + w // 2, y + h // 2)
        if i == 0 and phase == 'idle':
            for (ax, ay, aw, ah) in ((x, y, w, 1), (x, y + h - 1, w, 1), (x, y, 1, h), (x + w - 1, y, 1, h)): rect(ax, ay, aw, ah, LT)
            diamond(x + w // 2, y - 6, 3, LT)
    T('fs_pier', 233, 26, 1); button(fAuto, 'fs_auto0', False)
    if phase == 'idle': button(fSite, 'fs_site', False)
    fx = fShadow(0)[0] + 30
    if phase == 'bite':
        line(163, 116, fx, 132, CR); floatAt(fx, 142); rect(fx - 12, 136, 5, 1, WH); rect(fx + 8, 136, 5, 1, WH); num('!', fx - 2, 110, 'r')
    elif phase == 'reel':
        hx_ = fx - (fx - 173) * 60 // 100; line(163, 116, hx_, 136, CR); put('if_aji', hx_, 156)
    box(79, 242, 279, 298, P2)
    if phase == 'idle': xx = 87 + T('fs_shadow', 87, 250) + 6; num('3/3', xx, 250, 'g'); T('fs_h0', 87, 274)
    elif phase == 'bite': T('fs_bite', 87, 250); T('fs_h2', 87, 274)
    else:
        T('fs_ten', 87, 253); rect(113, 252, 160, 11, K0); rect(114, 253, 158, 9, H1); rect(114 + 158 * 25 // 100, 253, 158 * 55 // 100, 9, AD); rect(114 + 156 * 52 // 100, 250, 3, 15, LT)
        T('fs_prog', 87, 275); rect(113, 275, 160, 9, K0); rect(114, 276, 158, 7, H1); rect(114, 276, 158 * 60 // 100, 7, C1)
    button(fAct, {'idle': 'fs_cast', 'bite': 'fs_hook', 'reel': 'fs_hold'}[phase], True); button(kBack, 'sh_back', False)
    if phase == 'reel': T('fs_h3', 233, 312, 1)
    save(name)


def specialty():
    shop_head('sp_title', 'sp_sub'); coin_chip(sCoins1, 'Y1,280')
    for i, (ic, norm, high, price, on) in enumerate((('maguro', 3, 1, 28, True), ('ikasugata', 0, 0, 34, False))):
        b = spRow(i); x, y = b[0], b[1]; boxHit(b, CR); ellipse(x + 12, y + 40, x + 68, y + 54, H1); put(f'is_{ic}', x + 40, y + 34)
        T(f'sp_n{i}', x + 84, y + 6); num(f'Y{price}', x + 288, y + 6, 'g', 2)
        xx = x + 84 + T('sp_norm', x + 84, y + 23) + 3; xx += num(f'x{norm}', xx, y + 23, 'w') + 10; xx += T('sp_high', xx, y + 23) + 3; num(f'x{high}', xx, y + 23, 'g')
        boxHit(spTog(i), C1 if on else H3); center(spTog(i), 'sp_auto1' if on else 'sp_auto0'); button(spSell(i), 'sp_sell' if norm + high else 'sp_sell0', norm + high > 0)
    button(kBack, 'sh_back', False); button(kFootR, 'sp_fc', False); save('round_21_specialty')


def forecast():
    shop_head('fc_title', 'fc_sub'); coin_chip(sCoins1, 'Y1,280'); box(85, 102, 381, 202, CR)
    for k, n in enumerate((2, 1, 0, 0)):   # 在庫 6・2・0・1 のうち、いまの客足で売れる数（game.forecast）
        x, y = 97 + (k % 2) * 146, 110 + (k // 2) * 46; put('is_' + ('aji', 'ika', 'tako', 'star')[k], x + 23, y + 16); T(f'sd{k}', x + 54, y + 2); w = num(str(n), x + 54, y + 19, 'w'); T('sh_dish', x + 54 + w + 3, y + 19)
    box(85, 210, 381, 262, LT, NV, G1); T('fc_total', 99, 227); num('+Y51', 367, 229, 'g', 2); T('fc_note', 233, 274, 1)
    button(kBack, 'sh_back', False); button(kFootR, 'fc_shop', False); save('round_22_forecast')


def skip_box(): box(169, 328, 297, 370, LT, K1); T('t_skip', 233, 342, 1)


def storm():
    bgR('storm', 73, 113); T('rp_storm', 233, 60, 1); B_ = [(196, 30), (182, 70), (200, 74), (170, 128), (184, 132), (160, 160)]
    for i in range(5): line(B_[i][0] + 73, B_[i][1] + 90, B_[i + 1][0] + 73, B_[i + 1][1] + 90, WH); line(B_[i][0] + 74, B_[i][1] + 90, B_[i + 1][0] + 74, B_[i + 1][1] + 90, P3)
    for i in range(60): x = (i * 53) % 466; y = 90 + (i * 37) % 230; line(x, y, x - 3, y + 8, H3)
    T('rp_storm2', 233, 300, 1); skip_box(); save('round_23_storm')


def rescue():
    softBg('journal'); T('rp_rescue', 233, 60, 1); put('i_uki2', 233, 160); line(233, 180, 233, 202, CR); put('i_diver', 233, 222)
    for i in range(6): diamond(193 + i * 16, 262 + (i % 2) * 6, 2, C2)
    T('rp_rescue2', 233, 300, 1); skip_box(); save('round_24_rescue')


def sales():
    bgR('shop', 73, 22); T('rp_sales', 233, 28, 1); i = 0
    for k, n in ((0, 3), (1, 1), (3, 1)):
        for _ in range(n): x, y = 117 + (i % 5) * 58, 130 + (i // 5) * 52; ellipse(x - 28, y + 6, x + 28, y + 18, H1); put('is_' + ('aji', 'ika', 'tako', 'star')[k], x, y); i += 1
    skip_box(); save('round_26_sales')


def summary(kind, name):
    (softBg('journal') if kind == 'lost' else bgR('shop', 73, 22) if kind == 'ret' else bgR('storm', 73, 113)); d = ImageDraw.Draw(_im)
    d.ellipse((233 - 205, 233 - 205, 233 + 205, 233 + 205), fill=K1 + (255,), outline=G1 + (255,)); d.ellipse((233 - 201, 233 - 201, 233 + 201, 233 + 201), outline=H2 + (255,))
    T({'ret': 'rr_t0', 'storm': 'rp_storm', 'lost': 'rr_t2'}[kind], 233, 52, 1); sold = (0, 0, 0, 0) if kind == 'lost' else (3, 1, 0, 1)
    for k in range(4):
        x, y = 99 + (k % 2) * 138, 86 + (k // 2) * 36; put('is_' + ('aji', 'ika', 'tako', 'star')[k], x + 23, y + 13); T(f'rk{k}', x + 54, y + 6); num(f'x{sold[k]}', x + 128, y + 6, 'w', 2)
    if kind != 'lost': x = 99 + T('rr_sp0', 99, 162) + 4; num('x1', x, 162, 'w'); x = 237 + T('rr_sp1', 237, 162) + 4; num('x0', x, 162, 'w')
    rect(99, 184, 268, 1, G1); T('rr_total', 99, 194); num('+Y0' if kind == 'lost' else '+Y905', 367, 196, 'g', 2)
    if kind == 'ret': T('rr_record', 99, 224)
    elif kind == 'storm': x = 99 + T('rr_fish', 99, 224) + 4; x += num('2', x, 224, 'g') + 3; T('rr_kinds', x, 224)
    x = 99 + T('rr_beacon', 99, 248) + 6
    if kind == 'ret': x += T('rr_sec', x, 248) + 3; x += num('3', x, 248, 'w') + 3; T('rr_ku', x, 248)
    else: T('rr_none', x, 248)
    if kind == 'ret': x = 99 + T('rr_salv', 99, 270) + 6; x += T('rr_part', x, 270) + 3; x += num('+2', x, 270, 'w') + 8; num('+Y30', x, 270, 'g')
    box(169, 316, 297, 358, LT, NV, G1); T('t_harbor', 233, 330, 1); save(name)


def lastdive():
    bgR('storm', 73, 113); box(93, 84, 373, 204, WA); T('st_title', 233, 98, 1); rect(113, 124, 240, 1, H2); T('st_l0', 233, 136, 1); T('st_l1', 233, 158, 1); T('st_l2', 233, 180, 1)
    button(stGo, 'c_dive', True); button(stNo, 'st_no', False); save('round_27_lastdive')


def guide(page, name):
    softBg('chart'); T(f'gd_t{page}', 233, 92, 1); put(D.GUIDE_ICONS[page], 233, 134)
    box(79, 158, 387, 270, CR, K1)
    for j in range(4): T(f'gd_l{page}_{j}', 233, 166 + j * 22, 1)
    rect(113, 258, 240, 6, K0); rect(114, 259, 238, 4, H1); rect(114, 259, 238 * (page + 1) // 7, 4, LT if page == 6 else C1)
    num(f'{page + 1}/7', 233, 278, 'g', 1)
    if page: button(gdPrev, 'gd_prev', False)
    button(gdSkip, 'gd_skip', False); button(gdNext, 'gd_play' if page == 6 else 'gd_next', True); save(name)


def save_fail(blocked, name):
    softBg('journal'); box(93, 130, 373, 250, WA); T('sf_t0' if blocked else 'sf_t1', 233, 144, 1); rect(113, 170, 240, 1, H2)
    if blocked: T('sf_a0', 233, 184, 1); T('sf_a1', 233, 208, 1); button(sfRetry, 'sf_retry', True); button(sfExit, 'sf_exit', False)
    else: T('sf_b0', 233, 190, 1); button(sfSave, 'sf_save', True)
    save(name)


if __name__ == '__main__':
    title(); harbor(); shop(); gear(); chart(); journal(); newfish(); goals(); archive(); lab(); drone_config(); drone_active(); drone_reward(); drone_upgrade()
    fishing('idle', 'round_18_fishing'); fishing('bite', 'round_19_fishing_bite'); fishing('reel', 'round_20_fishing_reel'); specialty(); forecast(); storm(); rescue(); sales()
    summary('ret', 'round_25_summary'); summary('storm', 'round_25b_summary_storm'); summary('lost', 'round_25c_summary_lost'); lastdive()
    guide(0, 'round_28_guide'); guide(3, 'round_28b_guide_beacon'); guide(6, 'round_28c_guide_last'); save_fail(True, 'round_29_savefail_blocked'); save_fail(False, 'round_29b_savefail')
    print('wrote', len(list(OUT.glob('round_*.png'))), 'files to', OUT)
