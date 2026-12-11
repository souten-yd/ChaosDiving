#!/usr/bin/env python3
"""一枚絵の動き・天気・時間帯の参照描画（設計は docs/redesign/v3/scenefx/SCENEFX.md、定義は tools/scenefx/scenes.json）。
本体（C++）が同じ絵を出せるよう、式は整数だけ・色は RGB565・乱数は種の決まった xorshift32・時刻は ms の整数。
numpy は「全画素に同じ整数の式を当てる」ためだけに使う（浮動小数・PIL のフィルタは使わない）。
負の数の右シフト asr() は切り下げ（C の算術シフトと同じ）。割り算は負にならない数にだけ使う。"""
import json, pathlib, sys
sys.dont_write_bytecode = True
import numpy as np
from PIL import Image
HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BG, FX = ROOT / 'assets/v2/bg', ROOT / 'assets/v2/fx'
DEF = json.load(open(HERE / 'scenes.json'))
REG = {n: i for i, n in enumerate(DEF['regions'])}
TOD = DEF['tod']; WX = DEF['weather']
B4 = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]], np.int32)
# sin の表（256 分割・-127..127）。本体はヘッダへ書き出した同じ表を引く
import math
SIN8 = [int(math.floor(127 * math.sin(2 * math.pi * i / 256) + 0.5)) for i in range(256)]
SIN8N = np.array(SIN8, np.int32)
K0 = (0x05, 0x0A, 0x1A)


# ---- 整数の道具（本体と同じ）
def hx(s): v = int(s, 16); return (v >> 16, v >> 8 & 255, v & 255)
def p565(c): return (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3
def u565(v): r, g, b = v >> 11, v >> 5 & 63, v & 31; return (r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2)
def mix3(a, b, t): return tuple((a[i] * (256 - t) + b[i] * t) >> 8 for i in range(3))
def clamp(v, lo, hi): return lo if v < lo else hi if v > hi else v
def asr(v, n): return v >> n   # Python の >> は切り下げ（C の算術シフトと同じ）
def xs32(x):
    x &= 0xFFFFFFFF; x ^= (x << 13) & 0xFFFFFFFF; x ^= x >> 17; x ^= (x << 5) & 0xFFFFFFFF; return x
def hsh(a, b=0, c=0):
    """種から 32bit の乱数。h = xs32(xs32(xs32(a*0x9E3779B1 + b*0x85EBCA6B + c + 1) ) )。0 にならないよう | 1"""
    x = (a * 0x9E3779B1 + b * 0x85EBCA6B + c * 0xC2B2AE35 + 1) & 0xFFFFFFFF
    return xs32(xs32(xs32(x | 1)))
def lerp_i(a, b, w): return a + ((b - a) * w >> 8)   # w: 0..255（風の強さ）


# ---- 時間帯と天気
def tod_state(minute):
    """分（0..1439・日本時間）→ (前の時間帯, 次の時間帯, 混ぜ具合 0..256)。境の時刻から blend_minutes 分かけて移る"""
    H = DEF['tod_hours']; bl = H['blend_minutes']; order = [('dawn', H['dawn'] * 60), ('day', H['day'] * 60), ('dusk', H['dusk'] * 60), ('night', H['night'] * 60)]
    cur = 3
    for i, (_, st) in enumerate(order):
        if minute >= st: cur = i
    if minute < order[0][1]: cur = 3
    st = order[cur][1]; prev = (cur - 1) % 4
    if st <= minute < st + bl: return (prev, cur, (minute - st) * 256 // bl)
    return (cur, cur, 0)
def weather_of(day, tide):
    """日（1..7）と潮（0=Clear 1=Haze 2=Current）→ 天気。7 日目は嵐"""
    return 3 if day == 7 else (0, 1, 2)[tide]
class Env:
    """描くための条件。minute=None は画面ごとの既定の時間帯。seed は日ごとの種（雲の並びなど）"""
    def __init__(self, scene, minute=None, weather=0, seed=1, tod=None):
        sc = DEF['scenes'][scene]
        if sc.get('force_weather'): weather = WX.index(sc['force_weather'])
        self.weather = weather; self.wx = DEF['wx'][WX[weather]]; self.seed = seed
        if tod is not None: self.tod = (TOD.index(tod),) * 2 + (0,)
        elif minute is None: self.tod = (TOD.index(sc['default_tod']),) * 2 + (0,)
        else: self.tod = tod_state(minute)
        a, b, k = self.tod
        self.lamp = max(lerp2(DEF['tod_lamp'][TOD[a]], DEF['tod_lamp'][TOD[b]], k), self.wx['lamp'])   # 灯りの強さ 0..256（夜と、暗い天気）
        self.night = lerp2(256 if a == 3 else 0, 256 if b == 3 else 0, k)   # 星・月の出具合
        self.dawn = lerp2(256 if a == 0 else 0, 256 if b == 0 else 0, k)   # 朝靄の出具合
        self.wind0 = clamp(self.wx['wind'] + hsh(seed, 77) % 24, 0, 255)
    def wind(self, t):
        """風の強さ 0..255。ゆっくりした強弱（約 8 秒周期）を足す"""
        return clamp(self.wind0 + asr(SIN8[(t >> 5) & 255] * (self.wind0 >> 2), 7), 0, 255)
    def todmix(self, table):
        a, b, k = self.tod; return mix3(hx(table[TOD[a]]), hx(table[TOD[b]]), k)
def lerp2(a, b, k): return (a * (256 - k) + b * k) >> 8


# ---- 場面（下地 → 領域 → 組（色×領域）の番号の表）
class Sprite:
    def __init__(self, name):
        im = Image.open(FX / f'{name}.png').convert('RGBA'); self.w, self.h = im.size; px = im.load()
        self.px = [[(p565(px[x, y][:3]) if px[x, y][3] >= 128 else -1) for x in range(self.w)] for y in range(self.h)]
_spr = {}
def spr(name):
    if name not in _spr: _spr[name] = Sprite(name)
    return _spr[name]

class Scene:
    def __init__(self, name):
        self.name = name; d = self.d = DEF['scenes'][name]
        im = Image.open(BG / f"{d['bg']}.png").convert('RGB'); px = im.load()
        for x, y, c in d.get('patch', []): px[x, y] = hx(c)
        self.c565 = np.array([[p565(px[x, y]) for x in range(320)] for y in range(240)], np.int32)
        self.reg = self._regions()
        key = self.c565 * 16 + self.reg; uniq = sorted(set(key.flatten().tolist()))
        assert len(uniq) <= 256, f'{name}: 組が {len(uniq)} 個（256 まで）'
        self.classes = [(k >> 4, k & 15) for k in uniq]   # (色 565, 領域)
        lut = {k: i for i, k in enumerate(uniq)}; self.cls = np.vectorize(lut.get)(key).astype(np.int32)
        self.remap = {REG[r]: {p565(hx(s)): m for s, m in mp.items()} for r, mp in d.get('remap', {}).items()}
    def _regions(self):
        R = np.zeros((240, 320), np.int32); C = self.c565
        for rule in self.d['rules']:
            x0, y0, x1, y1 = rule.get('rect', [0, 0, 320, 240]); m = np.zeros((240, 320), bool); m[y0:y1, x0:x1] = True
            if 'colors' in rule: m &= np.isin(C, [p565(hx(c)) for c in rule['colors']])
            if 'within' in rule: m &= R == REG[rule['within']]
            if 'not_within' in rule: m &= R != REG[rule['not_within']]
            if 'flood' in rule:   # 種の点から、色の集合の中を 4 方向へ広げる
                ok = m; m = np.zeros((240, 320), bool); st = [tuple(p) for p in rule['flood']]
                while st:
                    x, y = st.pop()
                    if not (0 <= x < 320 and 0 <= y < 240) or m[y, x] or not ok[y, x]: continue
                    m[y, x] = True; st += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
            R[m] = REG[rule['region']]
        return R
    def grade_of(self, tod, region):
        g = self.d.get('grades', {}).get(tod, {}).get(region)
        return g if g is not None else DEF['grades'][tod][region]

_scn = {}
def scene(name):
    if name not in _scn: _scn[name] = Scene(name)
    return _scn[name]


# ---- 色の変換（時間帯 → 天気 → 稲光）。1 色ずつ。表を作る時と小さな絵を描く時に使う
def grade1(rgb, region, tod, sc, c565=None):
    """時間帯 1 つぶん。sc=None は小さな絵（既定の表だけ）"""
    rn = DEF['regions'][region]
    if sc is not None and c565 is not None:
        m = sc.remap.get(region, {}).get(c565)
        if m and tod in m: return hx(m[tod])
    g = sc.grade_of(tod, rn) if sc is not None else DEF['grades'][tod][rn]
    return tuple(clamp((rgb[i] * g[i] >> 6) + g[3 + i], 0, 255) for i in range(3))
def weather1(rgb, region, tod, env, sc):
    if region == REG['fix'] or (sc is not None and sc.d.get('weather_tint') is False): return rgb
    w = env.wx; k = w['k_sky'] if region in (REG['sky'], REG['cloud'], REG['sun']) else 0 if region in (REG['glow'], REG['neon']) else w['k_other']
    if k: rgb = mix3(rgb, hx(w['mix'][tod]), k)
    if region not in (REG['glow'], REG['neon']) and w['mul'] != 64: rgb = tuple(c * w['mul'] >> 6 for c in rgb)
    return rgb
def color_for(rgb, region, env, sc, flash=0, c565=None, pulse=64):
    a, b, k = env.tod
    ca = weather1(grade1(rgb, region, TOD[a], sc, c565), region, TOD[a], env, sc)
    if k: ca = mix3(ca, weather1(grade1(rgb, region, TOD[b], sc, c565), region, TOD[b], env, sc), k)
    if region == REG['neon'] and pulse != 64: ca = tuple(clamp(c * pulse >> 6, 0, 255) for c in ca)
    if flash and region != REG['fix']:
        F = DEF['flash']; ca = mix3(ca, hx(F['color']), flash * (F['k_sky'] if region in (REG['sky'], REG['cloud']) else F['k_other']) >> 8)
    return ca
HAZE_N = 8   # 霧の段の数（0=なし .. 8=その領域の一番強い寄せ方）
def haze_rows(sc, env, t):
    """霧・朝靄の強さを絵の行ごとに。戻り値 (f[240], 霧の色)。f は 1/16 段（0..128）。霧でも朝でもなければ (None, None)。
    高さごとの濃さ（profile の 0..16）に、ゆっくり上下へ流れる帯を 2 つ足す。clip_y より下は 0"""
    d = sc.d
    if d.get('indoor'): return None, None
    if env.wx['fog']: prof, lvl, col, mist = d.get('fog_profile'), 256, env.todmix(env.wx['mix']), False
    elif env.weather == 0 and env.dawn > 0: prof, lvl, col, mist = d.get('mist_profile'), env.dawn, hx(DEF['mist_color']), True
    else: return None, None
    if not prof: return None, None
    wind = env.wind(t); f = [0] * 240
    for y in range(min(240, d.get('clip_y', 240))):
        if y < prof[0][0]: base = 0 if mist else prof[0][1] * 16
        elif y >= prof[-1][0]: base = 0 if mist else prof[-1][1] * 16
        else:
            (ya, da), (yb, db) = next((p, q) for p, q in zip(prof, prof[1:]) if p[0] <= y < q[0]); base = da * 16 + (db - da) * 16 * (y - ya) // (yb - ya)   # 1/16 単位の濃さ（0..256）
        if base <= 0: continue
        w = asr(SIN8[(y * 5 + asr(t * (6 + (wind >> 3)), 6)) & 255] * 40 + SIN8[(y * 13 - asr(t * 5, 6) + 80) & 255] * 20, 7)   # 流れる帯（±2.5 ほど）
        f[y] = clamp((base + w) * lvl >> 9, 0, HAZE_N * 16)
    return f, col
def haze_tables(sc, tab, col):
    """霧へ寄せた表 [段 0..8][組]。寄せる強さは領域ごと（fog_k。遠景・水面・空は強く、建物と人は弱く、灯りはほとんど寄せない）"""
    K = DEF['fog_k']; out = []
    for l in range(HAZE_N + 1):
        out.append([int(tab[i]) if l == 0 else p565(mix3(u565(int(tab[i])), col, K[DEF['regions'][region]] * l >> 3)) for i, (_, region) in enumerate(sc.classes)])
    return np.array(out, np.int32)
def build_tables(sc, env, flash, pulse):
    """組ごとの色（565）。tab=ふつう、lit=灯りの溜まりの中（元の色を暖かくして半分まぜる）"""
    tab, lit = [], []
    for c565, region in sc.classes:
        o = u565(c565); c = color_for(o, region, env, sc, flash, c565, pulse); tab.append(p565(c))
        warm = (clamp(o[0] * 72 >> 6, 0, 255), o[1] * 58 >> 6, o[2] * 40 >> 6)
        lit.append(p565(c if region in (REG['fix'], REG['sky'], REG['cloud'], REG['glow'], REG['neon']) else mix3(c, warm, 150)))
    return np.array(tab, np.int32), np.array(lit, np.int32)
def flash_level(env, t):
    """稲光の強さ 0..256。window_ms ごとに 1 回、種で決まった時刻から levels の順に光る。嵐だけ"""
    if env.weather != 3: return 0, 0, 0
    F = DEF['flash']; win = t // F['window_ms']; h = hsh(env.seed, 911, win); n = len(F['levels']); slots = F['window_ms'] // F['step_ms']
    start = h % (slots - n); s = (t % F['window_ms']) // F['step_ms'] - start
    return (F['levels'][s] if 0 <= s < n else 0), s, h


# ---- 描く
class Frame:
    def __init__(self, sc, env, t, round_=False):
        self.sc, self.env, self.t, self.round = sc, env, t, round_
        self.W, self.H = (466, 466) if round_ else (320, 240)
        self.ox, self.oy = (sc.d['round']['ox'], sc.d['round']['oy']) if round_ else (0, 0)
        self.F = np.zeros((self.H, self.W), np.int32)
        self.haze = (None, None); self.cy = sc.d.get('clip_y', 240)   # 天気（雨・霧）を描く下の端（絵の中の y）
    def region_at(self, x, y):
        """画面の座標 → 領域。絵の外は端の列・行をそのまま（丸い画面の伸ばした所）。絵より下は fix"""
        sy = y - self.oy
        if sy >= 240: return REG['fix']
        return int(self.sc.reg[clamp(sy, 0, 239), clamp(x - self.ox, 0, 319)])
    def put(self, x, y, c, mask=None):
        if 0 <= x < self.W and 0 <= y < self.H and (mask is None or self.region_at(x, y) in mask): self.F[y, x] = c
    def blit(self, s, x, y, region, flip=False, mask=None, flash=0):
        """小さな絵。色は領域 region の決まりで変換（1 枚 8 色ほどなので色ごとに 1 回）"""
        cache = {}; hz, hcol = self.haze
        for j in range(s.h):
            for i in range(s.w):
                v = s.px[j][s.w - 1 - i if flip else i]
                if v < 0: continue
                l = (hz[clamp(y + j - self.oy, 0, 239)] + 8) >> 4 if hz is not None and y + j - self.oy < 240 else 0   # 小さな絵も行の段で霧へ寄せる（網目なし）
                if (v, l) not in cache:
                    c = color_for(u565(v), region, self.env, None, flash)
                    cache[(v, l)] = p565(mix3(c, hcol, DEF['fog_k'][DEF['regions'][region]] * l >> 3) if l else c)
                self.put(x + i, y + j, cache[(v, l)], mask)
    def rgb(self):
        r, g, b = self.F >> 11, self.F >> 5 & 63, self.F & 31
        a = np.stack([r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2], -1).astype(np.uint8)
        im = Image.fromarray(a, 'RGB')
        if self.round:   # 円の外は黒（見本だけ。実機は画面が丸い）
            yy, xx = np.mgrid[0:466, 0:466]; a[(xx - 233) ** 2 + (yy - 233) ** 2 > 233 * 233] = 0; im = Image.fromarray(a, 'RGB')
        return im

SKY = (REG['sky'], REG['cloud'], REG['sun'])
WATER = (REG['sea'], REG['glint'])

def base_layer(fr, tab, lit):
    """下地を組の表で塗る。海のゆらぎ・暖簾・人の小さな動き・灯りの溜まりは「どの画素を読むか」を変えるだけ"""
    sc, env, t = fr.sc, fr.env, fr.t; cls, reg = sc.cls, sc.reg; wind = env.wind(t)
    sx = np.tile(np.arange(320, dtype=np.int32), (240, 1)); sy = np.tile(np.arange(240, dtype=np.int32)[:, None], (1, 320))
    X, Y = sx.copy(), sy.copy()
    for e in sc.d['fx']:
        k = e['fx']
        if k not in ('shimmer', 'wobble', 'nudge', 'drift', 'heave'): continue
        x0, y0, x1, y1 = e['rect']; xs, ys = X[y0:y1, x0:x1], Y[y0:y1, x0:x1]
        if k == 'shimmer':   # 行ごとに横へ。水の画素同士だけ入れ替える
            amp = lerp_i(e['amp'][0], e['amp'][1], wind); spd = lerp_i(e['speed'][0], e['speed'][1], wind)
            ph = (ys * 37 + asr(t * spd, 6)) & 255; ph2 = (ys * 11 - asr(t * spd, 7) + 90) & 255
            dx = asr(SIN8N[ph] * amp + SIN8N[ph2] * (amp >> 1) + 1024, 11)
            nx = np.clip(xs + dx, x0, x1 - 1); ok = np.isin(reg[ys, nx], WATER) & np.isin(reg[ys, xs], WATER)
            sx[y0:y1, x0:x1] = np.where(ok, nx, xs)
        elif k == 'wobble':   # 上で留めた布。下ほど大きく横へ（風で大きく・風下へ傾く）
            scale = e.get('scale', 256); w = wind * scale >> 8
            amp = lerp_i(e['amp'][0], e['amp'][1], w); spd = lerp_i(e['speed'][0], e['speed'][1], w); h = y1 - y0
            d = (ys - y0 + 1) * 256 // h; ph = (asr(t * spd, 6) - ys * 4 - asr(xs, 4) * 40) & 255
            dx = asr((SIN8N[ph] * amp + 127 * (e['lean'] * w >> 8)) * d + (1 << 18), 19)
            sx[y0:y1, x0:x1] = np.clip(xs - dx, x0, x1 - 1)
        elif k == 'nudge':   # 決まった間だけ 1 画素ずらす（人の傾き・浮きの上下）
            if (t + e['phase']) % e['period'] < e['dur']:
                sx[y0:y1, x0:x1] = np.clip(xs - e['dx'], x0, x1 - 1); sy[y0:y1, x0:x1] = np.clip(ys - e['dy'], y0, y1 - 1)
        elif k == 'drift':   # 嵐の雲: 帯ごとにゆっくり横へ（空の画素だけ）
            ph = ((ys // e['band']) * 53 + asr(t, 5)) & 255; dx = asr(SIN8N[ph] * e['amp'] + 64, 7)
            nx = np.clip(xs + dx, x0, x1 - 1); ok = (reg[ys, nx] == REG['sky']) & (reg[ys, xs] == REG['sky'])
            sx[y0:y1, x0:x1] = np.where(ok, nx, xs)
        elif k == 'heave':   # 波の線: 列ごとに上下へ（うねり）
            amp = lerp_i(e['amp'][0], e['amp'][1], wind)
            dy = asr(SIN8N[(xs * 3 + asr(t, 3)) & 255] * amp + SIN8N[(xs * 7 - asr(t, 2)) & 255] * (amp >> 1) + 64, 7)
            sy[y0:y1, x0:x1] = np.clip(ys + dy, y0, y1 - 1)
    C = cls[sy, sx]; out = tab[C]
    # 霧・朝靄: 行ごとの段で「霧へ寄せた表」を引く。段の境目（端数 4/16..12/16）だけ Bayer の網目で隣の段となじませる
    hz, hcol = haze_rows(sc, env, t); fr.haze = (hz, hcol); lev = None
    if hz is not None:
        f = np.array(hz, np.int32); dth = np.clip(((f & 15) - 4) * 2, 0, 16)
        lev = np.minimum(HAZE_N, (f >> 4)[:, None] + (B4[sy & 3, np.tile(np.arange(320, dtype=np.int32), (240, 1)) & 3] < dth[:, None]))
        out = haze_tables(sc, tab, hcol)[lev, C]; lit_h = haze_tables(sc, lit, hcol)
    # 灯りの溜まり（Bayer の網目で lit の表へ）
    lamp = env.lamp
    if lamp > 0:
        for i, e in enumerate(sc.d['fx']):
            if e['fx'] != 'pool': continue
            cx, cy = e['at']; rx = e['r']; ry = e.get('ry', rx)
            fl = hsh(i, t // 120) % 3   # 灯りのゆらぎ（0..2 段。flicker の無い灯りは半分）
            x0, x1, y0, y1 = max(0, cx - rx), min(320, cx + rx + 1), max(0, cy - ry), min(240, cy + ry + 1)
            yy, xx = np.mgrid[y0:y1, x0:x1]
            d = ((xx - cx) * (xx - cx) * 256) // (rx * rx) + ((yy - cy) * (yy - cy) * 256) // (ry * ry)   # 0..256 が円の中
            lv = ((256 - d) * e['lv'] >> 8) * lamp >> 8; lv = lv - (fl if e.get('flicker') else (fl >> 1))
            m = (d < 256) & (B4[yy & 3, xx & 3] < lv)
            sub = out[y0:y1, x0:x1]; sub[m] = (lit[C[y0:y1, x0:x1]] if lev is None else lit_h[lev[y0:y1, x0:x1], C[y0:y1, x0:x1]])[m]
    fr.F[fr.oy:fr.oy + 240, fr.ox:fr.ox + 320] = out

def base_layer_static(fr, tab):
    """動きなしの下地（見本の札の取り出し用）"""
    fr.F[fr.oy:fr.oy + 240, fr.ox:fr.ox + 320] = tab[fr.sc.cls]

def extend_round(fr, env):
    """丸い画面: 置いた絵を外へ伸ばす（src/screens_round.h の bgR と同じ式）。色の変換を済ませた絵から作るので、時間帯・天気にそのまま付いてくる"""
    sc = fr.sc; rd = sc.d['round']; ox, oy, W = fr.ox, fr.oy, 466; G = fr.F; y0, y1 = max(0, oy), min(W, oy + 240); dk = np.array(K0, np.int32)
    def un(a): r, g, b = a >> 11, a >> 5 & 63, a & 31; return np.stack([r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2], -1)
    def pk(a): return (a[..., 0] >> 3) << 11 | (a[..., 1] >> 2) << 5 | a[..., 2] >> 3
    src = un(G[y0:y1, ox:ox + 320])   # (240,320,3)
    for side in (0, 1):
        ex, bx, w = (ox + 319, 304, W - (ox + 320)) if side else (ox, 0, ox)
        blk = src[:, bx:bx + 16, :].sum(1)   # 行ごとの 16 列の和
        cs = np.concatenate([np.zeros((1, 3), np.int64), np.cumsum(blk, 0)]); n = y1 - y0
        lo = np.maximum(0, np.arange(n) - 3); hi = np.minimum(n - 1, np.arange(n) + 3) + 1
        band = (cs[hi] - cs[lo]) // ((hi - lo) * 16)[:, None]; edge = src[:, 319 if side else 0, :]
        for d in range(1, w + 1):
            c = (edge * (256 - min(d, 8) * 32) + band * (min(d, 8) * 32)) >> 8; t2 = d * 80 // w
            c = (c * (256 - t2) + dk * t2) >> 8; G[y0:y1, ex + d if side else ex - d] = pk(c)
    if y0 > 0:
        row = un(G[y0])
        if 'top' in rd:
            z = np.array(top_color(env, rd), np.int32)
            for y in range(y0): t2 = (y0 - y) * 192 // y0; G[y] = pk((row * (256 - t2) + z * t2) >> 8)
        else: G[:y0] = G[y0]
    G[y1:] = G[y1 - 1]
    if 'below' in rd and y1 < W: G[y1:] = p565(hx(rd['below']))
def top_color(env, rd):
    """上へ伸ばす先の色: 時間帯ごとの色（round.top）に、空と同じ天気の変換を掛ける"""
    a, b, k = env.tod; ca = weather1(hx(rd['top'][TOD[a]]), REG['sky'], TOD[a], env, None)
    return mix3(ca, weather1(hx(rd['top'][TOD[b]]), REG['sky'], TOD[b], env, None), k) if k else ca

def draw_fx(fr, flash, fl_s, fl_h):
    sc, env, t = fr.sc, fr.env, fr.t; wind = env.wind(t); W, H, ox, oy = fr.W, fr.H, fr.ox, fr.oy; d = sc.d
    # 空の物（雲・鳥・星・雨）は画面いっぱいに出す（丸い画面の伸ばした所にも）。region_at が絵の外を端の領域として返す
    for ei, e in enumerate(d['fx']):
        k = e['fx']
        if k == 'stars' and env.night > 0 and env.weather in (0, 1):
            x0, y0, x1, y1 = e['rect']; n = e['n'] * (2 if fr.round else 1); xa, xb = (0, W) if fr.round else (x0, x1); ya = 0 if fr.round else y0
            for i in range(n):
                h = hsh(env.seed, 300 + ei, i); x = xa + h % (xb - xa); y = ya + (h >> 12) % (y1 + oy - ya)
                if hsh(i, t >> 9, 5) % 6 == 0 or (h >> 24) * 256 >> 8 > env.night * (2 if env.weather == 0 else 1) >> 1: continue   # またたき・出はじめは少なく
                fr.put(x, y, p565(hx(DEF['star_color'][0 if (h >> 20) % 3 == 0 else 1])), (REG['sky'],))
        elif k == 'moon' and env.night > 128 and env.weather in (0, 1):
            fr.blit(spr('sx_moon'), ox + e['at'][0], oy + e['at'][1], REG['glow'], mask=SKY)
        elif k == 'beam' and env.lamp >= 128:   # 灯台の光: 左右へゆっくり振れる三角。Bayer の網目で薄く
            L = asr(SIN8[(t >> 4) & 255] * e['len'], 7); cx, cy = ox + e['at'][0], oy + e['at'][1]; sgn = 1 if L >= 0 else -1; cream = hx('fff1c9')
            for dd in range(3, abs(L)):
                hh = dd >> 3; kk = 110 - dd * 80 // e['len']   # 遠いほど薄い。ここだけ画素ごとに色を混ぜる（多くて 600 画素）
                for yy in range(cy - hh, cy + hh + 1):
                    x = cx + sgn * dd
                    if 0 <= x < W and 0 <= yy < H and fr.region_at(x, yy) in SKY + WATER + (REG['land'],): fr.F[yy, x] = p565(mix3(u565(int(fr.F[yy, x])), cream, kk))
        elif k == 'clouds':
            n = env.wx['clouds'] + (hsh(env.seed, 41) % 2 if env.weather == 0 else 0); n = n * 3 // 2 if fr.round else n; span = W + 120
            for i in range(n):
                h = hsh(env.seed, 500, i); s = spr(f'sx_cloud_{(h >> 4) % 3 if env.weather < 2 else 2 - (i % 2) * 2}')
                spd = (3 + (wind * 40 >> 8)) * (4 + i % 3); x = (h % span + asr(t * spd, 12)) % span - 60
                yb = e['y'][0] + (h >> 12) % (e['y'][1] - e['y'][0]); y = oy + yb - (30 * (i % 2) if fr.round else 0)
                fr.blit(s, x, y, REG['cloud'], mask=SKY, flash=flash)
        elif k == 'gulls':
            n = env.wx['gulls']; n = 0 if env.night > 128 else n + (2 if env.dawn > 128 else 0)
            span = W + 80; base = asr(t * (22 + (wind >> 4)), 10)
            for i in range(n):
                h = hsh(env.seed, 600, i); near = i < e['near']; s0 = 'sx_gull' if near else 'sx_gullf'
                x = span - 40 - (h % 90 + i * 37 + base * (5 if near else 3) // 4) % span   # 風上（左）へ飛ぶ
                y = oy + e['y'][0] + (h >> 10) % (e['y'][1] - e['y'][0]) + asr(SIN8[((t >> 4) + i * 50) & 255] * (2 + (wind >> 6)), 6)
                ph = ((t + i * 170) // 130) % 8; f = (0, 1, 2, 1, 0, 1, 1, 1)[ph] if hsh(i, (t + i * 170) // 1040) % 3 else 1   # 羽ばたき・ときどき滑空
                fr.blit(spr(f'{s0}_{f}'), x, y, REG['obj'], mask=None if near else SKY)
        elif k == 'boat':
            x = ox + e['at'][0] - (asr(t, 8) % e['drift']); y = oy + e['at'][1] + asr(SIN8[(t >> 3) & 255] * (1 + (wind >> 6)) + 64, 7)
            fr.blit(spr('sx_boat'), x, y - 6, REG['obj'])
            if env.lamp >= 128: fr.put(x + 11, y - 3, p565(hx('ffd181'))); fr.put(x + 11, y - 4, p565(hx('fff1c9')))
        elif k == 'anim':
            if e['mode'] == 'flag':   # 風が弱いと垂れる。強いほど速くはためく
                per = 300 - (wind * 200 >> 8); f = 0 if wind < 28 and hsh(7, t // 900) % 3 else 1 + (t // per) % 4
            else:   # 干物: 風下へ揺れる
                per = 520 - wind; seq = (0, 1, 0, 3) if wind < 100 else (1, 2, 1, 0) if wind < 200 else (2, 1, 2, 2); f = seq[(t // per) % 4]
            fr.blit(spr(f"{e['name']}_{f}"), ox + e['at'][0], oy + e['at'][1], REG[e['region']], flash=flash)
        elif k == 'walker' and env.weather != 3:
            cyc = t // e['period']; h = hsh(env.seed, 700, cyc); present = (4, 4, 4, 1)[env.tod[1]]
            if h % 4 < present:
                tt = t % e['period']; span = e['x'][1] - e['x'][0]; pos = asr(tt * e['speed'], 10)
                if pos < span:
                    left = (cyc + env.seed) & 1; x = ox + (e['x'][1] - pos if left else e['x'][0] + pos); y = oy + e['y'] - 16
                    s = spr(f"sx_walk{'ab'[(h >> 5) & 1]}_{(tt // 170) % 4}"); fr.blit(s, x, y, REG['obj'], flip=bool(left), flash=flash)
                    if env.weather == 2: fr.blit(spr('sx_umbrella'), x - 2, y - 6, REG['obj'], flash=flash)
                    elif env.lamp >= 128: fr.blit(spr('sx_lantern'), x + (-3 if left else 9), y + 8, REG['glow'])
        elif k == 'bubbles' and env.weather < 2 and env.tod[1] in (1, 2):   # 泡やのしゃぼん玉: 昼と夕・晴れと霧だけ
            for i in range(e['n']):
                life = 4200; a = (t + i * (life // e['n'])) % life; g = (t + i * (life // e['n'])) // life; h = hsh(env.seed, 800 + i, g)
                x = ox + e['at'][0] + h % 9 + asr(a * (4 + (wind >> 2)), 10) + asr(SIN8[(a >> 3) & 255] * 3, 7); y = oy + e['at'][1] - asr(a * 13, 10) - (h >> 8) % 6
                if a < life - 250: fr.blit(spr(f'sx_bubble_{(h >> 4) & 1}'), x, y, REG['glint'])
        elif k == 'divebubbles':   # 潜水士の泡: 水面まで上がる
            for i in range(e['n']):
                life = 2600; a = (t + i * (life // e['n'])) % life; g = (t + i * (life // e['n'])) // life; h = hsh(env.seed, 850 + ei * 9 + i, g)
                x = ox + e['at'][0] + h % 7 - 3 + asr(SIN8[((a >> 2) + i * 60) & 255] * 2, 7); y = oy + e['at'][1] - a * (e['at'][1] - e['top']) // life
                if y > oy + e['top']: fr.blit(spr(f'sx_bubble_{1 if a < life // 2 else (h >> 4) & 1}'), x - 1, y - 1, REG['neon'])
        elif k == 'wcap' and wind >= 120:   # 白波: 風が強いときだけ、海の画素の上に
            x0, y0, x1, y1 = e['rect']; n = e['n'] * (wind - 90) // 80
            for i in range(n):
                life = 900; a = (t + i * 211) % life; g = (t + i * 211) // life; h = hsh(env.seed, 900 + ei * 31 + i, g)
                x = ox + x0 + h % (x1 - x0 - 12) + asr(a * 20, 10); y = oy + y0 + (h >> 10) % (y1 - y0)
                fr.blit(spr(f'sx_wcap_{a * 3 // life}'), x, y, REG['sea'], mask=WATER, flash=flash)

def draw_weather(fr, flash, fl_s, fl_h):
    """雨・しぶき・稲妻（霧と朝靄は base_layer が色の表で出す）。絵の中の y が clip_y より上だけ（下の操作の場所へは描かない）。横は画面いっぱい"""
    sc, env, t = fr.sc, fr.env, fr.t; d = sc.d; W, ox, oy = fr.W, fr.ox, fr.oy; ybot = min(fr.H, oy + fr.cy); wind = env.wind(t)
    if d.get('indoor') or ybot <= 0: return
    # 稲妻（光り始めの 2 段だけ）: 上から折れ線。空の画素の上にだけ
    if flash and fl_s < 2:
        x = 30 + (fl_h >> 8) % (W - 60); y = 0; col = p565(hx('f2fff4')); hh = fl_h
        while y < ybot:
            hh = xs32(hh); nx = x + hh % 7 - 3
            for i in range(5):
                xx = x + (nx - x) * i // 4 if nx >= x else x - (x - nx) * i // 4
                if fr.region_at(xx, y) not in SKY: y = ybot; break
                fr.put(xx, y, col); fr.put(xx + 1, y, col); y += 1
            x = nx
    # 雨: 1 本ずつ種で決めた列を、風で傾けて落とす
    n = env.wx['rain']
    if n:
        n = n * (W * ybot) // (320 * 180); col = p565(env.todmix(DEF['rain_color'])); slope = wind * 10 >> 8   # 16 画素落ちる間に横へ slope 画素
        ln = 5 + (wind >> 6); Hf = ybot + 16; Wf = W + 160
        for i in range(n):
            h = hsh(env.seed, 1000, i); vy = 230 + (h >> 8) % 120 + wind // 2
            y = ((h >> 16) % Hf + asr(t * vy, 10)) % Hf - 8; x0 = (h % Wf + asr(y * slope, 4)) % Wf - 150
            for j in range(ln):
                yy = y - j; xx = x0 - (j * slope >> 4)
                if 0 <= yy < ybot and (j & 1 == 0 or j < 3): fr.put(xx, yy, col)
        # しぶき: 地面・水面の決まった行に点
        rows = next((e['rows'] for e in d['fx'] if e['fx'] == 'splash'), [])
        if rows:
            m = n // 5
            for i in range(m):
                h = hsh(env.seed, 1100 + i, t // 110); xa, xb, yy = rows[h % len(rows)]
                if fr.round and xa == 0: xa = -ox
                if fr.round and xb == 320: xb = W - ox
                x = ox + xa + (h >> 6) % (xb - xa); y = oy + yy; fr.put(x, y - 1, col); fr.put(x - 1, y, col); fr.put(x + 1, y, col)

def render(scene_name, t, minute=None, weather=0, seed=1, round_=False, tod=None):
    """1 コマ。t は ms。戻り値は PIL の RGB（565 に丸めた色）"""
    sc = scene(scene_name); env = Env(scene_name, minute, weather, seed, tod); fr = Frame(sc, env, t, round_)
    flash, fl_s, fl_h = flash_level(env, t)
    if sc.d.get('indoor') and flash: flash >>= 1
    per = next((e['period'] for e in sc.d['fx'] if e['fx'] == 'neon'), 0)
    pulse = 64 if not per else 52 + ((SIN8[(t * 256 // per) & 255] + 127) * 28 // 254)   # 星船の回路の明滅（52..80/64）
    tab, lit = build_tables(sc, env, flash, pulse)
    base_layer(fr, tab, lit)
    if round_: extend_round(fr, env)
    draw_fx(fr, flash, fl_s, fl_h); draw_weather(fr, flash, fl_s, fl_h)
    return fr.rgb()

if __name__ == '__main__':
    import argparse
    ap = argparse.ArgumentParser(); ap.add_argument('scene'); ap.add_argument('--tod', default=None); ap.add_argument('--wx', default='clear'); ap.add_argument('--t', type=int, default=0)
    ap.add_argument('--round', action='store_true'); ap.add_argument('-o', default='out.png'); a = ap.parse_args()
    render(a.scene, a.t, None, WX.index(a.wx), 1, a.round, a.tod).save(a.o)
