#!/usr/bin/env python3
"""画面の作り直し 2 の見本（CoreS3 320x240）: 目標・星船の記録・研究室・ウキ・釣り・名物・売上の見込み・結果の段・売上のまとめ・嵐の確認。
前の見本（design/docs/redesign/v3/tools/make_screens.py）と同じ枠・色・文字の描き方。札は tools/screens2_defs.py と make_screen_assets.py の表を使う
（本体 src/screens2_v3.h が同じ名前・同じ座標で描く。触る場所は include/chaos/screen_hits.hpp）。
使い方: /data1tb/ControlDeck/runtime-lifecycle/.venv/bin/python tools/make_screens2.py   （先に tools/make_screen_assets.py）
出力: docs/redesign/v3/screens2/cores3_NN_*.png と @3x"""
import json, pathlib, sys
sys.dont_write_bytecode = True
from PIL import Image, ImageDraw
ROOT = pathlib.Path(__file__).resolve().parents[1]
V3 = ROOT.parent / 'design/docs/redesign/v3'
DESIGN = V3.parents[2]
for p in (V3 / 'tools', DESIGN / 'tools' / 'concept_art', ROOT / 'tools'):
    sys.path.insert(0, str(p))
import make_screens as M  # noqa: E402
import screens2_defs as D  # noqa: E402
C = M.C
OUT = ROOT / 'docs/redesign/v3/screens2'
SCR, BG = ROOT / 'assets/v2/scr', ROOT / 'assets/v2/bg'
K0, K1, CR, G1, LT, WH, C1, C2, WA = M.K0, M.K1, M.CR, M.G1, M.LT, M.WH, M.C1, M.C2, M.WA
NV, H1, H2, H3, P2, P3, GY, AD = (C[k] for k in ('NV', 'H1', 'H2', 'H3', 'P2', 'P3', 'GY', 'AD'))
NUMCOL = {'w': WH, 'g': LT, 'r': WA}
_im = None


# ---- 本体（src/screens_v3.h・screens2_v3.h）と同じ名前の道具
def plate(n): return Image.open(SCR / f'{n}.png').convert('RGBA')
def pw(n): return plate(n).width
def T(n, x, y, align=0):
    g = plate(n); _im.alpha_composite(g, (int(x - (g.width // 2 if align == 1 else g.width if align == 2 else 0)), int(y))); return g.width
def put(n, cx, cy):
    g = plate(n); _im.alpha_composite(g, (int(cx - g.width / 2.0), int(cy - g.height / 2.0)))
def num(s, x, y, col='w', align=0):
    return M.txt(_im, x, y, s.replace('Y', '¥').replace('x', '×'), 12, NUMCOL[col], 'lmr'[align])
def numw(s): return M.B.label(s.replace('Y', '¥').replace('x', '×'), 12, WH).width
def box(x0, y0, x1, y1, border, fill=K1, inner=None): M.panel(_im, (x0, y0, x1, y1), border, fill, inner)
def rect(x, y, w, h, col): ImageDraw.Draw(_im).rectangle((x, y, x + w - 1, y + h - 1), fill=col + (255,))
def line(x0, y0, x1, y1, col): ImageDraw.Draw(_im).line((x0, y0, x1, y1), fill=col + (255,))
def diamond(cx, cy, r, col): M.diamond(_im, cx, cy, r, col)
def bg(n):
    global _im
    _im = Image.open(BG / f'scr_{n}.png').convert('RGBA')
def header(): box(0, 0, 320, 24, G1, K1)
def footer(back='sh_back'):
    rect(0, 206, 320, 34, K1); rect(0, 206, 320, 1, G1); T(back, 8, 214)
def chip(b, name, border): box(b[0], b[1], b[0] + b[2], b[1] + 18, border, K1); g = plate(name); _im.alpha_composite(g, (b[0] + (b[2] - g.width) // 2, b[1] + (18 - g.height) // 2))
def button(b, name, hot):
    x, y, w, h = b; box(x, y, x + w, y + h, LT if hot else CR, NV if hot else K1, G1 if hot else None); g = plate(name); _im.alpha_composite(g, (x + (w - g.width) // 2, y + (h - g.height) // 2))
def pager(page, pages):
    s = f'{page + 1}/{pages}'; wl, wr, wn = pw('j_prev'), pw('j_next'), numw(s); x = 160 - (wl + 6 + wn + 6 + wr) // 2
    T('j_prev', x, 214); num(s, x + wl + 6, 214, 'g'); T('j_next', x + wl + 6 + wn + 6, 214)
def cost(x, y, coins, parts, okc=True, okp=True):
    x += num(f'Y{coins}', x, y, 'g' if okc else 'r') + 12; diamond(x - 6, y + 7, 4, C2); num(str(parts), x, y, 'w' if okp else 'r')
def save(name):
    OUT.mkdir(parents=True, exist_ok=True); M.OUT = OUT; M.save(_im, name)


# ---- 触る場所（include/chaos/screen_hits.hpp と同じ）
def rRow(i): return (6, 30 + i * 88, 308, 82)
def rBtn(i): return (222, 50 + i * 88, 86, 42)
lTabs = [(66, 3, 46, 18), (116, 3, 34, 18), (154, 3, 62, 18)]
def dOpt(i): return (6 + (i % 2) * 157, 30 + (i // 2) * 58, 151, 54)
dSend = (212, 148, 102, 52); dHull = (268, 3, 48, 18)
def fShadow(i): return (110 + i * 68, 84, 60, 56)
fAct = (212, 152, 102, 48); fSite = (262, 3, 54, 18); fAuto = (196, 3, 60, 18)
def spRow(i): return (12, 58 + i * 74, 296, 68)
def spTog(i): return (96, 94 + i * 74, 112, 26)
def spSell(i): return (216, 70 + i * 74, 84, 44)
stGo = (40, 152, 112, 48); stNo = (168, 152, 112, 48)
gdPrev = (8, 172, 96, 52); gdSkip = (112, 172, 96, 52); gdNext = (216, 172, 96, 52)   # 遊び方の案内
sfRetry = (40, 152, 112, 48); sfExit = (168, 152, 112, 48); sfSave = (40, 152, 240, 48)   # 保存失敗


def goals():
    bg('journal'); header(); T('gl_title', 8, 4)
    w = num('1/8', 312, 4, 'g', 2); T('gl_count', 312 - w - 4, 4, 2)
    rows = [(0, 3, 3, 60, 1, 'claim'), (1, 9, 15, 100, 2, 'lock')]
    for i, (gid, prog, target, coins, parts, st) in enumerate(rows):
        x, y, w, h = rRow(i); box(x, y, x + w, y + h, LT if st == 'claim' else CR)
        T(f'gl{gid}', 14, y + 6)
        xx = 14 + T('gl_prog', 14, y + 28) + 4; num(f'{prog}/{target}', xx, y + 27, 'w')
        xx = 104 + T('gl_rew', 104, y + 28) + 4; cost(xx, y + 27, coins, parts)
        rect(14, y + 52, 194, 10, K0); rect(15, y + 53, 192, 8, H1); rect(15, y + 53, 192 * prog // target, 8, LT if prog >= target else C1)
        if st == 'done': b = rBtn(i); box(b[0], b[1], b[0] + b[2], b[1] + b[3], H2); T('b_done', b[0] + b[2] // 2, b[1] + 13, 1)
        else: button(rBtn(i), 'b_claim' if st == 'claim' else 'b_lock', st == 'claim')
    footer('b_book'); pager(0, 4); save('cores3_11_goals')


def research(page, known, name):
    bg('chart'); header(); T('rs_title', 8, 4); relic = page >= 3
    chip((258, 3, 58, 18), 'rs_kind1' if relic else 'rs_kind0', P2)
    box(6, 30, 314, 200, P2); diamond(26, 52, 7, P2 if known else H2); diamond(26, 52, 3, C2 if known else H3)
    T(f'rs_t{page}' if known else ('rs_unk1' if relic else 'rs_unk0'), 44, 43)
    for i in range(3): T(f'rs_l{page}_{i}' if known else 'rs_dash', 24, 78 + i * 24)
    rect(24, 160, 272, 1, H2); T('rs_cache' if relic else f'rs_term{page}', 24, 172)
    footer(); pager(page, 6); T('rs_map', 312, 214, 2); save(name)


def lab():
    bg('gear'); header(); T('lb_title', 8, 4); page = 0
    for i, b in enumerate(lTabs): chip(b, f'lb_tab{i}h' if i == page else f'lb_tab{i}', LT if i == page else CR)
    w = num('7', 312, 4, 'w', 2); T('g_parts', 312 - w - 4, 4, 2)
    # 上: 研究できる（お金・部品あり）・下: 条件が足りない（記録 1 2・星もの・前の研究）
    x, y, w, h = rRow(0); box(x, y, x + w, y + h, CR); T('lb_n0', 14, y + 6); T('lb_e0', 14, y + 27); cost(14, y + 52, 80, 2); button(rBtn(0), 'lb_go', True)
    x, y, w, h = rRow(1); box(x, y, x + w, y + h, CR); T('lb_n1', 14, y + 6); T('lb_e1', 14, y + 27)
    xx = 14 + T('lb_need', 14, y + 53) + 4; xx += T('lb_rec', xx, y + 53) + 3; xx += num('1', xx, y + 52, 'r') + 2; xx += num('2', xx, y + 52, 'r') + 6; xx += T('lb_star', xx, y + 53) + 6; T('lb_prior', xx, y + 53)
    button(rBtn(1), 'b_lock', False)
    footer(); T('lb_gear', 312, 214, 2); save('cores3_13_lab')


def drone_config():
    bg('chart'); header(); T('dr_title', 8, 4); chip(dHull, 'dr_hull', CR)
    labels = ['dr_lmode', 'dr_ltime', 'dr_ldest', 'dr_lomit']
    for i in range(4):
        x, y, w, h = dOpt(i); box(x, y, x + w, y + h, CR); T(labels[i], x + 7, y + 5); diamond(x + w - 12, y + 34, 3, LT)
        if i == 0: T('dr_m1', x + 7, y + 26)
        elif i == 1: T('dr_t1', x + 7, y + 26)
        elif i == 2: xx = x + 7 + T('dr_sec', x + 7, y + 26) + 3; xx += num('3', xx, y + 27, 'w') + 3; T('dr_ku', xx, y + 26)
        else: T('dr_mod3', x + 7, y + 26); T('dr_spare', x + w - 7, y + 5, 2)
    box(6, 148, 206, 200, P2); put('ih_uki', 24, 174); T('bm1', 42, 156); xx = 42 + T('dr_tip', 42, 178) + 4; T('dr_md1', xx, 178)
    button(dSend, 'dr_send', True); footer(); save('cores3_14_uki')


def drone_active():
    bg('chart'); header(); T('dr_out', 8, 4)
    xx = 312 - T('dr_ku', 312, 4, 2) - 3; xx -= num('3', xx, 5, 'w', 2) + 3; T('dr_sec', xx, 4, 2)
    rooms = 5; box(6, 30, 314, 142, CR, K0); rect(7, 31, 306, 50, C['B2']); rect(7, 81, 306, 60, C['B1']); rect(7, 80, 306, 1, C['B3'])
    for i in range(8):
        x = 34 + i * 36; y = 104 + (i % 2) * 14
        if i: line(x - 36, 104 + ((i - 1) % 2) * 14, x, y, H3 if i > rooms else C1)
    for i in range(8):
        x = 34 + i * 36; y = 104 + (i % 2) * 14; diamond(x, y, 5, C2 if i < rooms else H3); diamond(x, y, 2, WH if i < rooms else H1)
    put('i_uki2', 34 + min(rooms, 7) * 36, 62)
    box(6, 148, 314, 200, P2); xx = 14 + T('dr_rooms', 14, 156) + 6; num(f'{rooms}/8', xx, 156, 'g')
    xx = 306 - T('dr_s', 306, 156, 2) - 3; xx -= num('1350', xx, 156, 'w', 2) + 4; T('dr_left', xx, 156, 2)
    for i in range(8): rect(14 + i * 37, 180, 33, 10, K0); rect(15 + i * 37, 181, 31, 8, C1 if i < rooms else H1)
    footer(); save('cores3_15_uki_out')


def drone_reward():
    bg('chart'); header(); T('dr_back', 8, 4)
    box(6, 30, 314, 142, CR); put('i_uki2', 40, 86)
    T('dr_rooms', 80, 38); num('6/8', 304, 38, 'g', 2); T('g_parts', 80, 58); num('+5', 304, 58, 'w', 2); rect(80, 77, 224, 1, H2)
    for i, (k, n) in enumerate((('aji', 4), ('ika', 2), ('tako', 0))): put(f'if_{k}', 112 + i * 76, 100); num(f'x{n}', 112 + i * 76, 124, 'w', 1)
    box(6, 148, 206, 200, P2); xx = 14 + T('dr_md1', 14, 167) + 4; T('dr_needs', xx, 167)
    button(dSend, 'b_claim', True); footer(); save('cores3_16_uki_back')


def drone_upgrade(tab, name):
    bg('gear'); header(); T('dr_utitle', 8, 4); chip(dHull, 'dr_nexttab', CR); num(f'{tab + 1}/5', 260, 4, 'g', 2)
    box(6, 30, 314, 142, CR); put('i_uki2', 46, 86)
    if tab == 0:
        xx = 90 + T('dr_hlv', 90, 40) + 6; num('1/2', xx, 41, 'g'); xx = 90 + T('dr_dur', 90, 66) + 6; num('3', xx, 66, 'w'); cost(90, 92, 200, 6, True, False)
    else:
        xx = 90 + T(f'dr_mod{tab - 1}', 90, 40) + 2; T('dr_bk', xx, 40); T('dr_bk1', 90, 64); T('dr_bk2', 90, 80); cost(90, 106, 180, 8)
    box(6, 148, 206, 200, P2); xx = 14 + T('g_parts', 14, 157) + 4; num('4' if tab == 0 else '9', xx, 157, 'w'); num('Y1,280', 14, 178, 'g')
    button(dSend, 'g_short' if tab == 0 else 'g_up', tab != 0); footer('b_ret'); save(name)


def floatAt(x, y):
    rect(x - 2, y - 6, 5, 4, WA); rect(x - 2, y - 2, 5, 4, WH); rect(x, y - 10, 1, 4, K1)


def fishing(phase, name):
    bg('fish'); T('i_pier', 0, 46)
    for i in range(3):
        x, y, w, h = fShadow(i)
        if not (i == 0 and phase == 'reel'): put('ig_aji', x + w // 2, y + h // 2)
        if i == 0 and phase.startswith('idle'):
            for (ax, ay, aw, ah) in ((x, y, w, 1), (x, y + h - 1, w, 1), (x, y, 1, h), (x + w - 1, y, 1, h)): rect(ax, ay, aw, ah, LT)
            diamond(x + w // 2, y - 6, 3, LT)
    header(); T('fs_pier', 8, 4); chip(fAuto, 'fs_auto0', CR)
    if phase.startswith('idle'): chip(fSite, 'fs_site', CR)
    fx = fShadow(0)[0] + 30
    if phase == 'bite':
        line(90, 46, fx, 62, CR); floatAt(fx, 72); rect(fx - 12, 66, 5, 1, WH); rect(fx + 8, 66, 5, 1, WH); num('!', fx - 2, 40, 'r')
    elif phase == 'reel':
        hx = fx - (fx - 100) * 60 // 100; line(90, 46, hx, 66, CR); put('if_aji', hx, 86)
    box(6, 152, 206, 200, P2)
    if phase.startswith('idle'):
        xx = 14 + T('fs_shadow', 14, 158) + 6; num('3/3', xx, 158, 'g'); T('fs_h0', 14, 180)
    elif phase == 'bite': T('fs_bite', 14, 158); T('fs_h2', 14, 180)
    else:
        T('fs_ten', 14, 161); rect(40, 160, 160, 11, K0); rect(41, 161, 158, 9, H1); rect(41 + 158 * 25 // 100, 161, 158 * 55 // 100, 9, AD); rect(41 + 156 * 52 // 100, 158, 3, 15, LT)
        T('fs_prog', 14, 181); rect(40, 181, 160, 9, K0); rect(41, 182, 158, 7, H1); rect(41, 182, 158 * 60 // 100, 7, C1)
    button(fAct, {'idle': 'fs_cast', 'bite': 'fs_hook', 'reel': 'fs_hold'}[phase], True); footer()
    if phase == 'reel': T('fs_h3', 160, 215, 1)
    save(name)


def coin_chip(b, s): box(b[0], b[1], b[0] + b[2], b[1] + 18, G1); num(s, b[0] + b[2] // 2, b[1] + 3, 'g', 1)


def specialty():
    bg('shop'); T('sp_title', 160, 6, 1); coin_chip((4, 36, 62, 18), 'Y1,280'); T('sp_sub', 160, 40, 1)
    rows = [('aji', 3, 1, 28, True), ('ika', 0, 0, 34, False)]
    for i, (ic, norm, high, price, on) in enumerate(rows):
        x, y, w, h = spRow(i); box(x, y, x + w, y + h, CR); ImageDraw.Draw(_im).ellipse((x + 12, y + 36, x + 68, y + 50), fill=H1 + (255,)); put(f'is_{ic}', x + 40, y + 30)
        T(f'sp_n{i}', 96, y + 6); num(f'Y{price}', 208, y + 6, 'g', 2)
        xx = 96 + T('sp_norm', 96, y + 21) + 3; xx += num(f'x{norm}', xx, y + 21, 'w') + 10; xx += T('sp_high', xx, y + 21) + 3; num(f'x{high}', xx, y + 21, 'g')
        chip_b = spTog(i); box(chip_b[0], chip_b[1], chip_b[0] + chip_b[2], chip_b[1] + chip_b[3], C1 if on else H3); g = plate('sp_auto1' if on else 'sp_auto0'); _im.alpha_composite(g, (chip_b[0] + (chip_b[2] - g.width) // 2, chip_b[1] + (chip_b[3] - g.height) // 2))
        button(spSell(i), 'sp_sell' if norm + high else 'sp_sell0', norm + high > 0)
    footer(); T('sp_fc', 312, 214, 2); save('cores3_21_specialty')


def forecast():
    bg('shop'); T('fc_title', 160, 6, 1); coin_chip((4, 36, 62, 18), 'Y1,280'); T('fc_sub', 160, 40, 1)
    box(12, 60, 308, 150, CR); sold = [6, 2, 0, 1]
    for k, ic in enumerate(('aji', 'ika', 'tako', 'star')):
        x = 24 + (k % 2) * 146; y = 68 + (k // 2) * 40; put(f'is_{ic}', x + 23, y + 16); T(f'sd{k}', x + 54, y + 2); w = num(str(sold[k]), x + 54, y + 19, 'w'); T('sh_dish', x + 54 + w + 3, y + 19)
    box(12, 156, 308, 200, LT, NV, G1); T('fc_total', 26, 169); num('+Y905', 294, 171, 'g', 2)
    footer(); T('fc_note', 160, 215, 1); T('fc_shop', 312, 214, 2); save('cores3_22_forecast')


def result_phase(kind, name):
    import math
    if kind == 'storm':
        bg('storm'); T('rp_storm', 160, 10, 1)
        pts = [(196, 30), (182, 70), (200, 74), (170, 128), (184, 132), (160, 160)]
        for a, b in zip(pts, pts[1:]): line(a[0], a[1], b[0], b[1], WH); line(a[0] + 1, a[1], b[0] + 1, b[1], P3)
        for i in range(40): x = (i * 53) % 320; y = 30 + (i * 37) % 150; line(x, y, x - 3, y + 8, H3)
        T('rp_storm2', 160, 186, 1)
    else:
        bg('journal'); T('rp_rescue', 160, 10, 1); put('i_uki2', 160, 70); line(160, 90, 160, 112, CR); put('i_diver', 160, 132)
        for i in range(6): diamond(120 + i * 16, 170 + (i % 2) * 6, 2, C2)
        T('rp_rescue2', 160, 186, 1)
    box(96, 209, 224, 231, LT); T('t_skip', 160, 213, 1); save(name)


def summary(kind, name):
    bg('storm' if kind == 'storm' else 'journal' if kind == 'lost' else 'shop')
    box(14, 8, 306, 232, G1); rect(18, 12, 284, 1, G1); rect(18, 227, 284, 1, G1)
    T({'storm': 'rp_storm', 'lost': 'rr_t2', 'sales': 'rr_t0'}[kind], 160, 16, 1)
    sold = [3, 1, 0, 1] if kind != 'lost' else [0, 0, 0, 0]
    for k, ic in enumerate(('aji', 'ika', 'tako', 'star')):
        x = 26 + (k % 2) * 138; y = 40 + (k // 2) * 30; put(f'is_{ic}', x + 23, y + 13); T(f'rk{k}', x + 54, y + 6); num(f'x{sold[k]}', x + 128, y + 6, 'w', 2)
    if kind != 'lost':
        xx = 26 + T('rr_sp0', 26, 102) + 4; num('x1', xx, 102, 'w'); xx = 164 + T('rr_sp1', 164, 102) + 4; num('x0', xx, 102, 'w')
    rect(26, 120, 268, 1, G1); T('rr_total', 26, 126); num('+Y905' if kind != 'lost' else '+Y0', 294, 128, 'g', 2)
    if kind == 'sales': T('rr_record', 26, 150)
    elif kind == 'storm': xx = 26 + T('rr_fish', 26, 150) + 4; xx += num('2', xx, 150, 'g') + 3; T('rr_kinds', xx, 150)
    xx = 26 + T('rr_beacon', 26, 170) + 6
    if kind == 'sales': xx += T('rr_sec', xx, 170) + 3; xx += num('3', xx, 170, 'w') + 3; T('rr_ku', xx, 170)
    else: T('rr_none', xx, 170)
    if kind == 'sales': xx = 26 + T('rr_salv', 26, 188) + 6; xx += T('rr_part', xx, 188) + 3; xx += num('+2', xx, 188, 'w') + 8; num('+Y30', xx, 188, 'g')
    T('t_harbor', 160, 208, 1); save(name)


def storm_confirm():
    bg('storm'); box(20, 24, 300, 140, WA, K1, None); T('st_title', 160, 36, 1); rect(40, 60, 240, 1, H2)
    T('st_l0', 160, 70, 1); T('st_l1', 160, 92, 1); T('st_l2', 160, 114, 1)
    button(stGo, 'c_dive', True); button(stNo, 'st_no', False); save('cores3_27_lastdive')


def guide(page, name):
    bg('chart'); header(); T(f'gd_t{page}', 8, 4); num(f'{page + 1}/7', 312, 4, 'g', 2)
    box(6, 30, 314, 150, CR, K1)
    for j in range(4): T(f'gd_l{page}_{j}', 16, 40 + j * 24)
    put(D.GUIDE_ICONS[page], 276, 70)
    rect(16, 134, 288, 8, K0); rect(17, 135, 286, 6, H1); rect(17, 135, 286 * (page + 1) // 7, 6, LT if page == 6 else C1)
    if page: button(gdPrev, 'gd_prev', False)
    button(gdSkip, 'gd_skip', False); button(gdNext, 'gd_play' if page == 6 else 'gd_next', True); save(name)


def save_fail(blocked, name):
    bg('journal'); box(20, 24, 300, 140, WA, K1, None); T('sf_t0' if blocked else 'sf_t1', 160, 36, 1); rect(40, 60, 240, 1, H2)
    if blocked: T('sf_a0', 160, 70, 1); T('sf_a1', 160, 92, 1); button(sfRetry, 'sf_retry', True); button(sfExit, 'sf_exit', False)
    else: T('sf_b0', 160, 70, 1); button(sfSave, 'sf_save', True)
    save(name)


def main():
    goals(); research(0, True, 'cores3_12_archive'); research(4, False, 'cores3_12b_archive_unknown'); lab()
    drone_config(); drone_active(); drone_reward(); drone_upgrade(0, 'cores3_17_uki_hull'); drone_upgrade(2, 'cores3_17b_uki_module')
    fishing('idle', 'cores3_18_fishing'); fishing('bite', 'cores3_19_fishing_bite'); fishing('reel', 'cores3_20_fishing_reel')
    specialty(); forecast(); result_phase('storm', 'cores3_23_storm'); result_phase('rescue', 'cores3_24_rescue')
    summary('sales', 'cores3_25_summary'); summary('storm', 'cores3_25b_summary_storm'); summary('lost', 'cores3_25c_summary_lost'); storm_confirm()
    guide(0, 'cores3_28_guide'); guide(3, 'cores3_28b_guide_beacon'); guide(6, 'cores3_28c_guide_last'); save_fail(True, 'cores3_29_savefail_blocked'); save_fail(False, 'cores3_29b_savefail')
    print('wrote', len(list(OUT.glob('cores3_*.png'))), 'files to', OUT)


main()
