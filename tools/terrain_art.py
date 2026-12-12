#!/usr/bin/env python3
"""地形の tileset の絵（48px・層 4 つ）。1 ドットずつコードで描く（design/docs/redesign/v3/ART.md の決まり: 平らな色面・段の境だけ Bayer・光は左上・岩は段々）。
  層 0 浅場   … 明るい灰青の岩に砂の上面・珊瑚の点
  層 1 中層   … 青い岩に藻の上面・割れ目の苔
  層 2 深場   … 暗い玄武岩（縦の柱の目地）に光る苔
  層 3 星船の域 … 金属板（六角の目地）と回路
  層 4 遺棄船   … 錆びた鉄板（段違いの継ぎ目・鋲・錆の筋）と丸窓・配管・ハッチ・通気口（素の岩の 8 変種）。ダンジョンの部屋と入口の船体だけ
つなぎ目の決まり（どの変種が隣り合っても切れ目が出ない）:
  - 岩の層の境の高さ（COURSE_Y）と、上下の端をまたぐ層の縦の目地（WRAP_JOINT）は全部の変種で同じ。端に触れる石の明るさは基準のまま
  - 玄武岩の柱の縦の目地（BASALT_X）・金属板の六角の目地は 48px で繰り返す
  - 開いた辺の切れ込みの深さは、辺の両端 4px で 1px に固定（隣の縁とつながる）
使い方: build_bank() → 390 枚（層 5 × 78 枚）の RGBA（numpy）。並びは terrain_autotile.py の slot の決まり。"""
import numpy as np
T = 48
B4 = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]])
def hexc(s): return (int(s[1:3], 16), int(s[3:5], 16), int(s[5:7], 16))
# 明るさの段（0 が一番暗い・5 が一番明るい）。岩の地は 2〜3
RAMP = [
    [hexc(c) for c in ('#172038', '#27344F', '#3B4A6B', '#56657E', '#7387A2', '#9DB1C6')],   # 浅場: 灰青（ART の岩 TL・GD・GY）
    [hexc(c) for c in ('#0B1732', '#17224A', '#232C55', '#3A477C', '#5C6CA6', '#8A9BD0')],   # 中層: 青い岩（H1・H2・H3）
    [hexc(c) for c in ('#050A1A', '#0B1430', '#141A36', '#1F2850', '#313E72', '#4C5C96')],   # 深場: 玄武岩（K0・K1・H0・H1）
    [hexc(c) for c in ('#0B1230', '#141A36', '#232C55', '#3A477C', '#5C6CA6', '#8FA3B8')],   # 星船: 外殻（H0〜H3・GY）
    [hexc(c) for c in ('#120E16', '#2A2028', '#46363C', '#6B5048', '#8E6A55', '#B98C68')],   # 遺棄船: 錆びた鉄（暖かい灰褐色。WK・WD・WL に寄せる）
    [hexc(c) for c in ('#0B0D18', '#1A1C2C', '#2E2E40', '#4A4452', '#6E6462', '#9C8C7C')],   # 鳴き洞: 湿った石灰岩（青みの黒から暖かい灰へ。上の面は泥と石灰）
    [hexc(c) for c in ('#0A1520', '#16293A', '#25465A', '#41707F', '#74A2AC', '#BCD8DA')],   # 旧・海洋研究所: 冷たい青緑のタイル張り（コンクリートの灰青）
]
# 上面（床）の帯の色: 明・中・暗
CAP = [
    [hexc('#E9D5AA'), hexc('#CBA66F'), hexc('#8E7A58')],   # 砂（dive3_view.h の色 c・b と同じ）
    [hexc('#8FD07A'), hexc('#3F9A5A'), hexc('#236C4A')],   # 藻
    [hexc('#4C5C96'), hexc('#313E72'), hexc('#1F2850')],   # 玄武岩の縁（細い）
    [hexc('#8FA3B8'), hexc('#5C6CA6'), hexc('#3A477C')],   # 金属の縁（明るすぎると暗がりの網目から点線に見えるので GY まで）
    [hexc('#C98A5E'), hexc('#8E5A40'), hexc('#4A2C26')],   # 錆びた縁（WL より少し暗い・WD・WK）
    [hexc('#C9B896'), hexc('#8A7458'), hexc('#4C3E3A')],   # 洞の床: 乾いた石灰の縁・湿った泥・暗い泥
    [hexc('#D2EAEA'), hexc('#7FA3B0'), hexc('#25465A')],   # 研究所の床: 磨いたタイルの縁・巾木・暗い溝
]
C1, C2, WH = hexc('#38C9CB'), hexc('#81F5DB'), hexc('#F2FFF4')
P0, P1, P2 = hexc('#241A4A'), hexc('#4A349A'), hexc('#8A6BE8')
WA, PK, OR_, AL, AD = hexc('#FF685C'), hexc('#F7A4A0'), hexc('#F08A3C'), hexc('#70B96A'), hexc('#2F6B58')
COURSE_Y = [9, 21, 34, 45]      # 岩の層の境（全変種で同じ）
WRAP_JOINT = [17, 39]           # 上下の端をまたぐ層（y 45〜9）の縦の目地
BASALT_X = [7, 19, 30, 41]      # 玄武岩の柱の境
class Rng:
    def __init__(self, seed): self.r = np.random.RandomState(seed & 0x7fffffff)
    def i(self, a, b): return int(self.r.randint(a, b + 1))
    def p(self, pct): return self.r.randint(0, 100) < pct
    def pick(self, xs): return xs[self.r.randint(0, len(xs))]
# ---- 岩の地（明るさの段の配列 48x48 と、上に載せる色 ov（-1=無し））
def mat_strata(rng, layer):
    """層の筋のある自然の岩。層の境は段々に上下し、所々に埋まった石（左上が明るく右下が暗い＝出っ張り）・くぼみ・割れ目を入れる"""
    t = np.full((T, T), 2, np.int8); ov = np.full((T, T, 3), -1, np.int16)
    ys = COURSE_Y
    # 層の境の線の高さ（列ごと）。両端 4px は決まった高さ・中は 6〜12px ごとに ±1〜2 上下する
    line = {}
    for y in ys:
        h = np.full(T, y, np.int16); x = 4
        while x < T - 4:
            L = rng.i(6, 13); h[x:min(T - 4, x + L)] = y + rng.pick([0, 0, 0, 1, -1, 2, -2]); x += L
        line[y] = h
    # 層ごとの明るさ（中の 3 つの層だけ。端の 4px は基準のまま、中は区間ごとに ±1）
    for k in range(3):
        y0, y1 = ys[k], ys[k + 1]; x = rng.i(4, 12)
        while x < T - 8:
            L = rng.i(8, 20); x1 = min(T - 4, x + L); tone = rng.pick([2, 2, 3, 1, 2, 3])
            for xx_ in range(x, x1): t[line[y0][xx_] + 1:line[y1][xx_], xx_] = tone
            if tone == 3 and rng.p(70):
                for xx_ in range(x + 1, x1 - rng.i(1, 4)): t[line[y0][xx_] + 1, xx_] = 4      # 上の縁（光は上から）
            if rng.p(55):   # 縦の目地（半分だけの事も多い）
                yj0 = line[y0][x]; yj1 = line[y1][x]; t[yj0:(yj0 + yj1) // 2 if rng.p(45) else yj1, x] = 1
            x = x1 + rng.i(0, 5)
    # 層の境の線（暗い）。所々切れる・K0 の濃い所が混じる
    for y in ys:
        x = 0
        while x < T:
            L = rng.i(5, 13); x1 = min(T, x + L)
            gap = (4 <= x and x1 <= T - 4) and rng.p(22)
            if not gap:
                tone = 0 if rng.p(25) else 1
                for xx_ in range(x, x1): t[line[y][xx_], xx_] = tone
            x = x1
    # 埋まった石（出っ張り）: 角を落とした四角。上と左が明るく、下と右が暗い
    for _ in range(rng.i(1, 2)):
        w, h = rng.i(9, 18), rng.i(8, 15); x, y = rng.i(4, T - 5 - w), rng.i(4, T - 5 - h); tone = rng.pick([3, 3, 2])
        t[y:y + h, x:x + w] = tone
        t[y, x:x + w] = tone + 1; t[y:y + h, x] = tone + 1; t[y + 1, x + 1:x + w - 3] = tone + 1 if rng.p(40) else tone
        t[y + h - 1, x:x + w] = 1; t[y:y + h, x + w - 1] = 1; t[y + h, x + 1:x + w] = 0
        for (cx, cy) in ((x, y), (x + w - 1, y), (x, y + h - 1), (x + w - 1, y + h - 1)): t[cy, cx] = 1   # 角を落とす
        t[y + 1, x + 1] = tone + 1
        if rng.p(50):   # 石の割れ目
            cx = x + rng.i(3, w - 4); t[y + 2:y + h - 2 - rng.i(0, 3), cx] = tone - 1
    # くぼみ（暗い穴。下の縁が明るい）
    for _ in range(rng.i(1, 3)):
        w, h = rng.i(3, 7), rng.i(2, 4); x, y = rng.i(4, T - 5 - w), rng.i(4, T - 6 - h)
        t[y:y + h, x:x + w] = 1; t[y, x:x + w] = 0; t[y + h, x + 1:x + w] = np.minimum(5, t[y + h, x + 1:x + w] + 1)
    # 割れ目（K0 の短い水平線が段々に下がる）
    for _ in range(rng.i(1, 3)):
        x, y = rng.i(5, 30), rng.i(5, 38)
        for k in range(rng.i(2, 4)):
            L = rng.i(2, 5); t[y, x:x + L] = 0; x += L - 1; y += rng.pick([1, 1, 2])
            if x > T - 8 or y > T - 5: break
    for _ in range(rng.i(6, 11)):   # 粒（明暗の点）
        x, y = rng.i(3, 44), rng.i(3, 44); t[y, x] = int(np.clip(t[y, x] + rng.pick([-1, 1, 1]), 0, 5))
    # 層ごとの差し色
    if layer == 0:
        if rng.p(55):   # 砂の混じった層の筋（暗い砂色の 2px の帯の切れ端）
            y = rng.pick([ys[0], ys[1], ys[2]]) + rng.i(3, 6); x = rng.i(5, 20); L = rng.i(10, 22)
            ov[y, x:x + L] = (122, 116, 110); ov[y + 1, x + 2:x + L - 3] = (146, 136, 118)
        for _ in range(rng.i(0, 2)):   # 珊瑚・貝のかけらの点
            x, y = rng.i(4, 42), rng.i(4, 42); c = rng.pick([PK, WA, OR_, (233, 213, 170)])
            ov[y, x] = c; ov[y, x + 1] = c
            if rng.p(50): ov[y + 1, x] = tuple(int(v * .7) for v in c)
    elif layer == 1:
        for _ in range(rng.i(1, 3)):   # 目地の苔
            y = rng.pick(ys); x = rng.i(4, 36)
            for k in range(rng.i(3, 8)):
                if rng.p(75): ov[y - (1 if rng.p(30) else 0), x + k] = AD if rng.p(65) else AL
        if rng.p(35):   # 青い鉱脈
            x, y = rng.i(6, 30), rng.i(6, 40)
            for k in range(rng.i(4, 9)): ov[y + (k // 3), x + k] = (44, 151, 188) if k % 3 else (56, 201, 203)
    return t, ov
def mat_basalt(rng):
    """玄武岩: 縦の柱。柱ごとに明るさを変え、横の割れ目で段を作る。光る苔と紫の鉱脈がまれに付く"""
    t = np.full((T, T), 2, np.int8); ov = np.full((T, T, 3), -1, np.int16)
    xs = BASALT_X; edges = [0] + xs + [T]
    base = [2, 3, 2, 3, 2]   # 柱の基準の明るさ（全変種で同じ。上下の端でつながる）
    for k in range(len(edges) - 1):
        a, b = edges[k], edges[k + 1]; t[:, a:b] = base[k]
        # 横の割れ目で段に分ける。端（y<3, y>44）には置かない
        y = rng.i(5, 16)
        while y < T - 5:
            t[y, a:b] = 1
            seg_tone = int(np.clip(base[k] + rng.pick([-1, 0, 0, 1]), 1, 4)); y2 = min(T - 4, y + rng.i(9, 20))
            t[y + 1:y2, a:b] = seg_tone
            if seg_tone >= 2: t[y + 1, a + 1:b - 1] = seg_tone + 1   # 段の上の縁
            y = y2
            if y < T - 5: t[y, a:b] = 1; t[y + 1:T - 3 if y + 6 > T - 5 else y + 1, a:b] = base[k]
            y += rng.i(6, 14)
        t[T - 3:, a:b] = base[k]; t[:3, a:b] = base[k]
    for x in xs: t[:, x] = 0; t[:, x + 1] = np.minimum(5, t[:, x + 1] + 0)
    for x in xs:   # 柱の左の縁を 1 段明るく（光は左上）
        if x + 1 < T: t[3:T - 3, x + 1] = np.clip(t[3:T - 3, x + 1] + (np.arange(T - 6) % 7 != 3), 0, 5)
    for _ in range(rng.i(1, 3)):
        x, y, L = rng.i(4, 36), rng.i(5, 42), rng.i(2, 5); t[y, x:x + L] = 0
    if rng.p(45):   # 光る苔（割れ目に沿った点）
        x = rng.pick(xs) + rng.pick([-1, 1]); y = rng.i(6, 34)
        for k in range(rng.i(3, 7)):
            if rng.p(70): ov[y + k * 2, x] = C1 if rng.p(70) else C2
    if rng.p(30):   # 紫の鉱脈
        x, y = rng.i(5, 32), rng.i(8, 40)
        for k in range(rng.i(4, 8)): ov[y + (k % 2), x + k] = P1 if k % 3 else P2
    return t, ov
def mat_hull(rng):
    """星船の外殻: 六角の目地（48px で繰り返す）＋板ごとの明るさ＋回路の筋（水平・垂直・45 度）と節・鋲"""
    t = np.full((T, T), 2, np.int8); ov = np.full((T, T, 3), -1, np.int16)
    # 平らな頂点の六角。幅 32・列の間隔 24・高さ 24（行は 12 ずらす）→ 横 48・縦 24 で繰り返す
    def hex_id(x, y):
        best = None
        for cx in range(-24, T + 49, 24):
            col = cx // 24
            for cy in range(-24, T + 49, 24):
                yy = cy + (12 if col % 2 else 0)
                dx, dy = abs(x - cx), abs(y - yy)
                d = max(dy, dx * 0.75 + dy * 0.5)   # 平らな頂点の六角の距離
                if best is None or d < best[0]: best = (d, cx % 48, yy % 48)
        return best
    ids = {}
    cell = np.zeros((T, T), np.int16); dist = np.zeros((T, T))
    for y in range(T):
        for x in range(T):
            d, cx, cy = hex_id(x, y); k = ids.setdefault((cx, cy), len(ids)); cell[y, x] = k; dist[y, x] = d
    # 目地: 隣の画素と板が違う所
    seam = np.zeros((T, T), bool)
    cw = np.roll(cell, -1, axis=1); ch = np.roll(cell, -1, axis=0)
    seam |= (cell != cw) | (cell != ch)
    # 板の明るさ: 端にかかる板は基準（2）。中だけの板は変種ごと
    inner = {}
    for k in range(len(ids)):
        m = cell == k
        touches = m[0].any() or m[-1].any() or m[:, 0].any() or m[:, -1].any()
        inner[k] = not touches
    for k in range(len(ids)):
        m = cell == k
        tone = rng.pick([2, 3, 3, 2, 1]) if inner[k] else 2
        t[m] = tone
    # 板の左上の縁を明るく（目地のすぐ右下の画素）
    sl = np.roll(seam, 1, axis=1) | np.roll(seam, 1, axis=0)
    hi = sl & ~seam
    t[hi] = np.minimum(5, t[hi] + 1)
    t[seam] = 0
    # 鋲（板の中心に近い所に 1px の明るい点）
    for (cx, cy), k in ids.items():
        if inner[k] and rng.p(60):
            for dx in (-6, 6):
                x, y = cx + dx, cy
                if 2 <= x < T - 2 and 2 <= y < T - 2: t[y, x] = 4; t[y + 1, x] = 1
    # 回路: 中から始めて水平・垂直・45 度で折れ、終わりに 2x2 の節。端（3px）には出ない
    if rng.p(55):
        x, y = rng.i(8, 38), rng.i(8, 38); col = C1 if rng.p(75) else P2
        dirs = [(1, 0), (0, 1), (1, 1), (1, -1), (-1, 0), (0, -1)]; d = rng.pick(dirs)
        for seg in range(rng.i(2, 4)):
            for k in range(rng.i(5, 12)):
                if not (4 <= x < T - 4 and 4 <= y < T - 4): break
                ov[y, x] = col; x += d[0]; y += d[1]
            x = int(np.clip(x, 4, T - 5)); y = int(np.clip(y, 4, T - 5))
            d = rng.pick([q for q in dirs if q != (-d[0], -d[1])])
        ov[y:y + 2, x:x + 2] = C2 if col == C1 else (196, 176, 255)
    if rng.p(25):   # 通気口（暗い横の溝 3 本）
        x, y = rng.i(6, 30), rng.i(8, 34)
        for k in range(3): t[y + k * 3, x:x + 9] = 0; t[y + k * 3 + 1, x:x + 9] = 4
    if rng.p(20):   # 光る窓（古代光の紫）
        x, y = rng.i(8, 34), rng.i(8, 36); ov[y:y + 3, x:x + 5] = P1; ov[y, x:x + 5] = P2; ov[y + 1, x + 1] = (196, 176, 255)
    return t, ov
SHIP_SEAM_Y = (10, 30)   # 遺棄船: 外板の条（横の継ぎ目）の高さ。全部の変種で同じ（左右の隣とつながる）
SHIP_WRAP_X = 37         # 遺棄船: 上下の端をまたぐ条（y 30〜10）の縦の継ぎ目。全部の変種で同じ（上下の隣とつながる）
DIG3 = {'0': '111101101101111', '1': '010110010010111', '2': '111001111100111', '3': '111001111001111', '4': '101101111001001', '5': '111100111001111',
        '7': '111001010010010', '8': '111101111101111', 'A': '010101111101101', 'S': '111100111001111', 'W': '101101101111101', 'N': '111101101101101', '-': '000000111000000'}
def mat_ship(rng, variant):
    """遺棄船の外板。横の継ぎ目は y=10 と 30（どの板でも同じ）・縦の継ぎ目は、端をまたぐ条では x=37 に固定し、中の条（y 10〜30）では変種ごとに 0〜2 本を好きな所へ。
    48px の升目に見えないよう、板の境をタイルの端に置かない。継ぎ目に沿って鋲が並ぶ（6px ごと・位相は固定）。
    その上に、錆の染みと垂れ・塗装のはげ残り・へこみ・フジツボ・苔・当て板・丸窓・配管・番号の刷り込みを重ねる。どれも端の 3px には出さない。
    variant: 素の板の 8 変種（0 素・1 錆びた板・2 塗装の残り・3 へこみとフジツボ・4 当て板・5 丸窓・6 配管か通気口・7 番号の刷り込み）。-1 は縁の板（軽い汚れだけ）"""
    t = np.full((T, T), 2, np.int8); ov = np.full((T, T, 3), -1, np.int16)
    BR, BRD, ST, STH, STD, GL, GLH = (212, 140, 90), (142, 90, 64), (92, 108, 142), (143, 163, 184), (35, 44, 85), (11, 23, 50), (56, 201, 203)
    RU0, RU1, RU2 = (104, 62, 48), (146, 86, 56), (190, 112, 62)          # 錆（暗・中・明）
    PA0, PA1, PA2 = (74, 86, 100), (108, 122, 132), (150, 162, 164)       # 白い塗装のはげ残り（陰・地・明）
    TE0, TE1 = (30, 74, 70), (44, 104, 90)                                # 喫水線の緑の塗装
    BN0, BN1, BN2 = (72, 60, 58), (150, 132, 104), (204, 188, 152)        # フジツボ
    MO0, MO1 = (36, 92, 82), (70, 150, 118)                               # 苔
    kind = variant % 8 if variant >= 0 else -1
    def blob(cx, cy, rx, ry):
        """ふちの欠けた楕円の面（bool 48x48）。端の 3px には出ない"""
        m = np.zeros((T, T), bool)
        for y in range(max(3, cy - ry - 1), min(T - 3, cy + ry + 2)):
            wob = rng.i(-1, 1)
            for x in range(max(3, cx - rx - 1), min(T - 3, cx + rx + 2)):
                dx, dy = (x - cx - wob) / max(1, rx), (y - cy) / max(1, ry)
                if dx * dx + dy * dy <= 1.0: m[y, x] = True
        return m
    # 中の条の縦の継ぎ目と、板ごとの明るさ（左右の端にかかる板は基準のまま）
    joints = []
    for _ in range(rng.pick([0, 1, 1, 2, 2])):
        x = rng.i(6, 41)
        if all(abs(x - j) >= 10 for j in joints): joints.append(x)
    joints.sort()
    if len(joints) == 2: t[SHIP_SEAM_Y[0] + 1:SHIP_SEAM_Y[1], joints[0] + 1:joints[1]] = rng.pick([3, 3, 1, 2])
    # ゆるいまだら（板の中の濃淡）
    for _ in range(rng.i(2, 4)):
        m = blob(rng.i(8, 40), rng.i(6, 42), rng.i(4, 10), rng.i(2, 5)); d = rng.pick([-1, 1, 1])
        t[m] = np.clip(t[m] + d, 1, 3)
    # 継ぎ目: 横（上の板の下の縁は暗く・下の板の上の縁は明るく＝光は左上）
    for y in SHIP_SEAM_Y: t[y - 1, :] = np.minimum(t[y - 1, :], 1); t[y, :] = 0; t[y + 1, :] = 3
    ys_wrap = list(range(SHIP_SEAM_Y[1] + 1, T)) + list(range(0, SHIP_SEAM_Y[0] - 1))
    for y in ys_wrap: t[y, SHIP_WRAP_X] = 0; t[y, SHIP_WRAP_X + 1] = 3; t[y, SHIP_WRAP_X - 1] = min(t[y, SHIP_WRAP_X - 1], 1) if y % 3 else t[y, SHIP_WRAP_X - 1]
    for j in joints:
        for y in range(SHIP_SEAM_Y[0] + 1, SHIP_SEAM_Y[1] - 1): t[y, j] = 0; t[y, j + 1] = 3
    # 鋲: 横の継ぎ目の下に 6px ごと（位相は固定）・縦の継ぎ目の右に 5px ごと。まれに抜けて穴になる
    def rivet(x, y, strong=True):
        if not (2 <= x < T - 2 and 2 <= y < T - 3) or t[y, x] == 0: return
        if rng.p(8): t[y, x] = 0; return
        t[y, x] = 4 if strong else 3; t[y + 1, x] = 1
    for y in SHIP_SEAM_Y:
        for x in range(3, T, 6): rivet(x, y + 3)
        for x in range(0, T, 6): rivet(x, y - 4, False)
    for y in (34, 39, 44, 3): rivet(SHIP_WRAP_X + 3, y)
    for j in joints:
        for y in range(SHIP_SEAM_Y[0] + 7, SHIP_SEAM_Y[1] - 3, 5): rivet(j + 3, y)
    def put(m, c):
        ov[m] = c
    def rust(cx, cy, rx, ry, run=True):
        m = blob(cx, cy, rx, ry); put(m, RU1)
        ysx = np.argwhere(m)
        for (y, x) in ysx:
            if rng.p(18): ov[y, x] = RU2
            if y + 1 < T and not m[y + 1, x]: ov[y, x] = RU0
        if run:   # 下へ垂れる筋（長さは列ごと。先は 1 つ置きに消える）
            for x in range(max(3, cx - rx), min(T - 3, cx + rx + 1)):
                if not m[:, x].any() or rng.p(45): continue
                y0 = int(np.where(m[:, x])[0].max()) + 1; L = rng.i(3, 13)
                for q in range(L):
                    y = y0 + q
                    if y >= T - 3: break
                    if q > L * .6 and q % 2: continue
                    ov[y, x] = RU1 if q < L * .4 else RU0
    def paint(cx, cy, rx, ry):
        m = blob(cx, cy, rx, ry)
        for (y, x) in np.argwhere(m):
            if t[y, x] == 0 or rng.p(13): continue              # 継ぎ目の溝と、はげた所は地のまま
            edge_b = (y + 1 >= T) or not m[min(T - 1, y + 1), x] or not m[y, min(T - 1, x + 1)]
            edge_t = not m[max(0, y - 1), x]
            ov[y, x] = PA0 if edge_b else PA2 if edge_t and rng.p(60) else PA1
    def barnacle(cx, cy, n):
        for _ in range(n):
            x, y = cx + rng.i(-4, 4), cy + rng.i(-2, 2)
            if 3 <= x < T - 4 and 3 <= y < T - 4: ov[y, x] = BN2; ov[y, x + 1] = BN1; ov[y + 1, x] = BN1; ov[y + 1, x + 1] = BN0
    def moss(y, x0, L):
        for x in range(x0, min(T - 3, x0 + L)):
            if rng.p(80): ov[y + 1, x] = MO0
            if rng.p(35):
                for q in range(rng.i(1, 3)):
                    if y + 2 + q < T - 3: ov[y + 2 + q, x] = MO0 if q == 0 else MO1
    def dent(cx, cy, rx, ry):
        for y in range(cy - ry, cy + ry + 1):
            for x in range(cx - rx, cx + rx + 1):
                if not (3 <= x < T - 3 and 3 <= y < T - 3) or t[y, x] == 0: continue
                dx, dy = (x - cx) / rx, (y - cy) / ry; d = dx * dx + dy * dy
                if d > 1: continue
                if d > .55: t[y, x] = max(0, t[y, x] - 1) if (dx + dy) < 0 else min(5, t[y, x] + 1)
                elif (dx + dy) < -.2: t[y, x] = max(1, t[y, x] - 1)
    def disc(cx, cy, r, c):
        for yy in range(cy - r, cy + r + 1):
            for xx in range(cx - r, cx + r + 1):
                if (xx - cx) ** 2 + (yy - cy) ** 2 <= r * r + r // 2 and 0 <= xx < T and 0 <= yy < T: ov[yy, xx] = c
    # ---- 変種ごとの大きな物
    if kind == 1:      # 錆びた板: 大きな染みと長い垂れ
        rust(rng.i(12, 34), rng.i(12, 20), rng.i(6, 10), rng.i(3, 5)); rust(rng.i(8, 38), rng.i(30, 36), rng.i(3, 6), rng.i(1, 3))
        for _ in range(rng.i(2, 4)): rust(rng.i(6, 41), rng.i(5, 38), rng.i(1, 3), 1)
    elif kind == 2:    # 塗装の残り: 白いはげ残りと緑の帯の切れ端
        paint(rng.i(14, 32), rng.i(14, 24), rng.i(8, 12), rng.i(4, 7))
        if rng.p(60): paint(rng.i(8, 38), rng.i(34, 41), rng.i(3, 6), rng.i(2, 3))
        if rng.p(55):
            y = rng.pick([22, 23, 40]); x0 = rng.i(4, 14); x1 = rng.i(28, 43)
            for x in range(x0, x1):
                if t[y, x] == 0 or rng.p(22): continue
                ov[y, x] = TE1; ov[y + 1, x] = TE1 if rng.p(70) else TE0; ov[y + 2, x] = TE0
        rust(rng.i(8, 40), rng.i(6, 40), rng.i(1, 3), 1)
    elif kind == 3:    # へこみとフジツボ
        dent(rng.i(13, 34), rng.i(16, 24), rng.i(6, 9), rng.i(4, 6))
        barnacle(rng.i(10, 36), rng.i(34, 42), rng.i(4, 7)); barnacle(rng.i(8, 38), rng.i(5, 8), rng.i(1, 3))
        moss(SHIP_SEAM_Y[1], rng.i(4, 26), rng.i(5, 12))
    elif kind == 4:    # 当て板（溶接の継ぎ当て。四隅に鋲）
        w, h = rng.i(13, 19), rng.i(10, 14); x, y = rng.i(5, T - 6 - w), rng.i(12, T - 6 - h)
        t[y:y + h, x:x + w] = 3; t[y, x:x + w] = 4; t[y:y + h, x] = 4; t[y + h - 1, x + 1:x + w] = 2; t[y + 1:y + h, x + w - 1] = 2
        t[y + h, x + 1:x + w + 1] = 0; t[y + 1:y + h + 1, x + w] = 0
        for (rx_, ry_) in ((x + 2, y + 2), (x + w - 3, y + 2), (x + 2, y + h - 3), (x + w - 3, y + h - 3)): ov[ry_, rx_] = (196, 150, 110); ov[ry_ + 1, rx_] = (46, 34, 38)
        rust(x + rng.i(2, w - 3), y + h - 1, rng.i(1, 2), 1)
        if rng.p(50): paint(rng.i(8, 38), rng.i(4, 8), rng.i(3, 6), 2)
    elif kind == 5:    # 丸窓: 真鍮の枠・暗いガラス・左上に光。半分は割れている
        cx, cy = rng.i(14, 33), rng.i(19, 28)
        disc(cx, cy, 9, (30, 22, 28)); disc(cx, cy, 8, BRD); disc(cx - 1, cy - 1, 7, BR); disc(cx, cy, 6, BRD); disc(cx, cy, 5, GL)
        for (dx, dy) in ((-3, -3), (-2, -3), (-3, -2), (-2, -2), (-1, -4)): ov[cy + dy, cx + dx] = GLH
        ov[cy + 3, cx + 2] = (26, 90, 130); ov[cy + 2, cx + 3] = (26, 90, 130)
        for k in range(4):
            a = k * 1.5708 + .785; ov[int(round(cy + 7.4 * np.sin(a))), int(round(cx + 7.4 * np.cos(a)))] = (240, 190, 130)
        if rng.p(50):
            for q in range(-4, 5): ov[cy + q // 2 + (1 if q > 1 else 0), cx + q] = (60, 96, 140) if q % 3 else (130, 170, 200)
        rust(cx + rng.i(-3, 3), cy + 10, rng.i(2, 4), 1)
    elif kind == 6:    # 配管の切れ端（両端は壁へ入る）とバルブ、または通気口
        if True:
            y0 = rng.pick([15, 17, 36]); x0, x1 = rng.i(5, 10), rng.i(36, 42)
            for y in range(y0, y0 + 6):
                c = (150, 112, 88) if y == y0 + 1 else (104, 78, 66) if y < y0 + 3 else (66, 50, 50) if y < y0 + 5 else (38, 28, 34)
                ov[y, x0:x1] = c
            ov[y0 + 6, x0 + 1:x1 + 1] = (22, 16, 22); ov[y0 + 7, x0 + 2:x1 + 1] = (30, 22, 28)       # 落ちる影
            for fx in (x0, x1 - 3): ov[y0 - 1:y0 + 7, fx:fx + 3] = (84, 64, 58); ov[y0 - 1:y0 + 7, fx] = (150, 112, 88); ov[y0 - 1, fx:fx + 3] = (150, 112, 88)
            vx = (x0 + x1) // 2; disc(vx, y0 - 3, 2, (120, 46, 46)); ov[y0 - 4, vx - 1] = (184, 70, 60); ov[y0 - 3, vx] = (60, 30, 34); ov[y0 - 1:y0, vx] = (66, 50, 50)
            rust(rng.i(x0 + 3, x1 - 4), y0 + 6, 2, 1)
        else:
            x, y = rng.i(8, 18), rng.pick([13, 34]) ; w, h = 20, 11
            ov[y:y + h, x:x + w] = (26, 18, 24); ov[y, x:x + w] = (112, 84, 70); ov[y:y + h, x] = (112, 84, 70); ov[y + h - 1, x:x + w] = (18, 12, 18)
            for k in range(3): ov[y + 2 + k * 3, x + 2:x + w - 2] = (104, 78, 66); ov[y + 3 + k * 3, x + 2:x + w - 2] = (58, 44, 46)
            moss(y + h - 1, x + rng.i(1, 8), rng.i(4, 9))
    elif kind == 7:    # 番号の刷り込み（はげかけ）と白い塗装
        txt = rng.pick(['07', '12', '3A', 'SW', '58', 'N4']); x0, y0 = rng.i(8, 20), rng.pick([14, 15, 16])
        if rng.p(60): paint(x0 + 6, y0 + 5, rng.i(6, 8), rng.i(3, 4))
        for k, ch in enumerate(txt):
            for i, b in enumerate(DIG3[ch]):
                if b == '1':
                    x, y = x0 + 3 + k * 4 + (i % 3), y0 + 3 + (i // 3)
                    if not rng.p(10) and t[y, x] != 0: ov[y, x] = (40, 34, 44) if ov[y, x, 0] >= 0 else (150, 134, 110)
        rust(rng.i(8, 40), rng.i(34, 40), rng.i(2, 4), 1)
    # ---- どの板にも付く軽い汚れ（変種ごとに量を変える）
    light = 1 if kind in (5, 6, 7, 4) else 2
    for _ in range(rng.i(0, light)): rust(rng.i(6, 41), rng.i(5, 40), rng.i(1, 3), rng.i(1, 2), rng.p(75))
    if rng.p(30 if kind != 3 else 0): moss(rng.pick(SHIP_SEAM_Y), rng.i(4, 30), rng.i(3, 9))
    if rng.p(22 if kind not in (3, 5) else 0): barnacle(rng.i(8, 38), rng.i(6, 42), rng.i(1, 3))
    if kind in (-1, 0) and rng.p(30): paint(rng.i(10, 36), rng.i(14, 26), rng.i(3, 7), rng.i(2, 4))
    if kind in (-1, 0) and rng.p(18): dent(rng.i(12, 34), rng.i(15, 25), rng.i(4, 6), rng.i(3, 4))
    for _ in range(rng.i(4, 8)):   # 粒
        x, y = rng.i(3, 44), rng.i(3, 44)
        if t[y, x] in (2, 3): t[y, x] += rng.pick([-1, 1])
    return t, ov

# ---- 鳴き洞（帯 5）: 湿った石灰岩の層・流れ石・鉱脈・坑木
LET3 = {'L': '100100100100111', 'A': '010101111101101', 'B': '110101110101110', 'E': '111100110100111', 'X': '101101010101101', 'I': '111010010010111',
        'T': '111010010010010', 'R': '110101110110101', 'F': '111100110100100', 'C': '011100100100011', '>': '100010001010100'}
def mat_cave(rng, variant):
    """鳴き洞の岩。層の筋のある岩（mat_strata の骨組み）の上に、変種ごとの大きな物を重ねる。端の 3px には重ねない（隣と切れ目が出ないように）。
    variant: 0 素の岩・1 湿った岩（水の照り）・2 流れ石（白い石灰の縦の筋）・3 金の鉱脈・4 青い水晶の群れ（光る）・5 坑木の梁・6 坑木の柱・7 アンモナイトの化石。-1 は縁の石（軽い汚れだけ）"""
    t, ov = mat_strata(rng, 5)
    kind = variant % 8 if variant >= 0 else -1
    TM0, TM1, TM2, TM3 = (58, 38, 30), (104, 70, 44), (148, 102, 60), (190, 140, 84)       # 坑木（影・地・明・縁）
    LM0, LM1, LM2 = (150, 142, 124), (200, 194, 172), (236, 232, 214)                       # 石灰（陰・地・明）
    GO0, GO1, GO2 = (140, 92, 38), (222, 164, 60), (255, 220, 120)                          # 金の鉱脈
    WE0, WE1 = (44, 78, 104), (84, 140, 168)                                                # 水の照り
    def blob(cx, cy, rx, ry):
        m = np.zeros((T, T), bool)
        for y in range(max(3, cy - ry - 1), min(T - 3, cy + ry + 2)):
            wob = rng.i(-1, 1)
            for x in range(max(3, cx - rx - 1), min(T - 3, cx + rx + 2)):
                dx, dy = (x - cx - wob) / max(1, rx), (y - cy) / max(1, ry)
                if dx * dx + dy * dy <= 1.0: m[y, x] = True
        return m
    def nail(x, y):
        if 3 <= x < T - 3 and 3 <= y < T - 3: ov[y, x] = (196, 196, 206); ov[y + 1, x] = (40, 30, 34)
    if kind == 1:      # 湿った岩: 暗いしみと、水の照り（横長の青い点線）・小さな苔
        for _ in range(rng.i(2, 3)):
            m = blob(rng.i(10, 38), rng.i(10, 38), rng.i(5, 10), rng.i(3, 6)); t[m] = np.clip(t[m] - 1, 0, 5)
        for _ in range(rng.i(6, 10)):
            x, y = rng.i(5, 38), rng.i(5, 42); L = rng.i(3, 6)
            for q in range(L):
                if rng.p(75): ov[y, x + q] = WE1 if q % 3 == 0 else WE0
        for _ in range(rng.i(1, 3)):
            x, y = rng.i(5, 40), rng.i(6, 40)
            for q in range(rng.i(2, 4)): ov[y, x + q] = AD; ov[y + 1, x + q] = AL if q == 1 else AD
    elif kind == 2:    # 流れ石: 石灰が縦に流れた筋（上が太く、下で先細り。段々に細る）
        for _ in range(rng.i(2, 4)):
            x0 = rng.i(8, 38); w = rng.i(3, 6); y0 = rng.i(4, 12); L = rng.i(18, 32)
            for q in range(L):
                ww = max(1, w - q * w // L - (1 if q > L * .6 else 0))
                for dx in range(ww):
                    x = x0 + dx + (q // 9)
                    if 3 <= x < T - 3 and y0 + q < T - 3:
                        ov[y0 + q, x] = LM2 if dx == 0 else LM1 if dx < ww - 1 else LM0
            ye = y0 + L
            if ye < T - 3: ov[ye, x0 + (L // 9)] = LM1
        for _ in range(rng.i(3, 6)):   # 石灰の粒
            x, y = rng.i(4, 42), rng.i(4, 42); ov[y, x] = LM1
    elif kind == 3:    # 金の鉱脈: 斜めに走る脈と、きらめく粒
        x, y = rng.i(5, 12), rng.i(8, 34); dirv = rng.pick([-1, 0, 1])
        for k in range(rng.i(20, 30)):
            ww = 1 + (k % 5 == 0) + (k % 7 == 0)
            for q in range(ww):
                xx, yy = x + k + q, y + int(k * dirv * .35) + (k % 3 == 0)
                if 3 <= xx < T - 3 and 3 <= yy < T - 3: ov[yy, xx] = GO1 if q == 0 else GO0
        for _ in range(rng.i(5, 9)):
            xx, yy = x + rng.i(0, 24), y + rng.i(-6, 8)
            if 3 <= xx < T - 3 and 3 <= yy < T - 3: ov[yy, xx] = GO2
    elif kind == 4:    # 青い水晶の群れ: 3〜5 本の先の尖った柱（左が明るく右が暗い）。壁から斜めに生える
        base_x, base_y = rng.i(14, 32), rng.i(28, 40)
        for _ in range(rng.i(3, 5)):
            bx = base_x + rng.i(-8, 8); h = rng.i(8, 15); lean = rng.pick([-1, 0, 0, 1])
            for q in range(h):
                w = 4 if q < h - 4 else max(1, (h - q))
                xx0 = bx + (lean * q) // 4
                for dx in range(w):
                    x, y = xx0 + dx, base_y - q
                    if 3 <= x < T - 3 and 3 <= y < T - 3: ov[y, x] = C2 if dx == 0 else (35, 108, 160) if dx == w - 1 and w > 2 else C1
        for _ in range(rng.i(3, 6)):
            x, y = rng.i(5, 42), rng.i(5, 42)
            if rng.p(60): ov[y, x] = C1
    elif kind == 5:    # 坑木の梁（横）: 両端は岩へ入る・木目と鉄の継ぎ金具・下に影
        y0 = rng.pick([16, 18, 20]); h = 9
        for y in range(y0, y0 + h):
            c = TM3 if y == y0 else TM2 if y < y0 + 3 else TM1 if y < y0 + h - 2 else TM0
            ov[y, 3:T - 3] = c
        ov[y0 + h, 4:T - 2] = (24, 16, 22); ov[y0 + h + 1, 6:T - 3] = (32, 22, 28)
        for _ in range(rng.i(3, 5)):   # 木目
            x = rng.i(5, 34); L = rng.i(5, 12)
            for q in range(L):
                if x + q < T - 4: ov[y0 + rng.i(2, h - 3), x + q] = TM0 if rng.p(60) else TM3
        for x in (7, 40): nail(x, y0 + 3)
        x = rng.i(16, 28); ov[y0:y0 + h, x:x + 4] = (92, 96, 112); ov[y0:y0 + h, x] = (150, 156, 170); nail(x + 2, y0 + 3); nail(x + 2, y0 + h - 4)
    elif kind == 6:    # 坑木の柱（縦）: 上に笠木
        x0 = rng.i(16, 26); w = 8
        for x in range(x0, x0 + w):
            c = TM3 if x == x0 else TM2 if x < x0 + 3 else TM1 if x < x0 + w - 2 else TM0
            ov[3:T - 3, x] = c
        for _ in range(rng.i(3, 5)):
            y = rng.i(6, 34); L = rng.i(5, 10)
            for q in range(L): ov[y + q, x0 + rng.i(2, w - 3)] = TM0 if rng.p(60) else TM3
        ov[3:6, x0 - 3:x0 + w + 3] = TM2; ov[3, x0 - 3:x0 + w + 3] = TM3; ov[5, x0 - 3:x0 + w + 3] = TM0
        for y in (12, 26, 38): nail(x0 + 3, y)
    elif kind == 7:    # アンモナイトの化石: 渦の巻いた殻（石灰色）
        cx, cy = rng.i(17, 30), rng.i(17, 30); R0 = rng.i(8, 10)
        for a in np.linspace(0, 6.1 * np.pi, 150):
            r = 1.5 + R0 * a / (6.1 * np.pi)
            x, y = int(round(cx + r * np.cos(a))), int(round(cy + r * np.sin(a)))
            if 3 <= x < T - 3 and 3 <= y < T - 3: ov[y, x] = LM1 if int(a * 2) % 2 else LM0
        for a in np.linspace(.4, 6.1 * np.pi, 75):   # 外側の明るい縁
            r = 2.5 + R0 * a / (6.1 * np.pi)
            x, y = int(round(cx + r * np.cos(a) - 1)), int(round(cy + r * np.sin(a) - 1))
            if 3 <= x < T - 3 and 3 <= y < T - 3 and ov[y, x, 0] < 0: ov[y, x] = LM2
    # どの岩にも付く軽い汚れ
    if kind in (-1, 0):
        for _ in range(rng.i(0, 2)):
            x, y = rng.i(5, 40), rng.i(6, 40)
            for q in range(rng.i(2, 5)): ov[y, x + q] = WE0 if rng.p(70) else WE1
    if kind in (-1, 0, 1, 2) and rng.p(30):   # 小さな金の粒・石灰の染み
        x, y = rng.i(6, 40), rng.i(6, 40); ov[y, x] = GO1; ov[y, x + 1] = GO0
    return t, ov
# ---- 旧・海洋研究所（帯 6）: タイル張りの壁・ガラス・配管・案内の文字
def mat_lab(rng, variant):
    """研究所の壁。12px のタイル（48px を 4 等分。どの変種でも目地の位置が同じなので、隣と切れ目が出ない）。
    variant: 0 タイルの壁・1 割れて剥がれたタイル・2 窓（ガラス）・3 配管・4 案内の札と警戒の縞・5 通気口・6 むき出しのコンクリートと錆・7 制御盤。-1 は縁の板"""
    t = np.full((T, T), 3, np.int8); ov = np.full((T, T, 3), -1, np.int16)
    kind = variant % 8 if variant >= 0 else -1
    # タイルの面（目地は暗い 1px・各タイルの左と上は 1 段明るい）
    for ty in range(4):
        for tx in range(4):
            x0, y0 = tx * 12, ty * 12; tone = 3 + rng.pick([0, 0, 0, -1, 1])
            t[y0:y0 + 12, x0:x0 + 12] = tone
            t[y0, x0:x0 + 12] = min(5, tone + 1); t[y0:y0 + 12, x0] = min(5, tone + 1)
            t[y0 + 11, x0:x0 + 12] = max(0, tone - 2); t[y0:y0 + 12, x0 + 11] = max(0, tone - 2)
            t[y0 + 1, x0 + 1] = min(5, tone + 2)
    PIP0, PIP1, PIP2, PIP3 = (30, 52, 62), (66, 112, 126), (122, 178, 188), (214, 240, 238)   # 配管（影・地・明・照り）
    RU0, RU1, RU2 = (28, 44, 50), (46, 70, 76), (70, 100, 104)   # 汚れの垂れ（錆でなく、暗い青緑の水垢。白いタイルの上で目立ちすぎない）
    YE, BK = (232, 196, 56), (38, 34, 36)
    GLS0, GLS1, GLS2 = (10, 22, 48), (22, 52, 92), (92, 150, 200)
    def text(x0, y0, txt, c):
        for k, ch in enumerate(txt):
            g = LET3.get(ch) or DIG3.get(ch)
            if not g: continue
            for i, b in enumerate(g):
                if b == '1': ov[y0 + i // 3, x0 + k * 4 + (i % 3)] = c
    def rust(cx, cy, rx, ry):
        for y in range(max(3, cy - ry), min(T - 3, cy + ry + 1)):
            for x in range(max(3, cx - rx), min(T - 3, cx + rx + 1)):
                if ((x - cx) / max(1, rx)) ** 2 + ((y - cy) / max(1, ry)) ** 2 <= 1 and rng.p(85): ov[y, x] = RU1
        for x in range(max(3, cx - rx), min(T - 3, cx + rx + 1)):
            if rng.p(50): continue
            for q in range(rng.i(3, 10)):
                y = cy + ry + q
                if y < T - 3: ov[y, x] = RU1 if q < 5 else RU0
    if kind == 1:      # 割れて剥がれたタイル: 2〜3 枚が抜け（コンクリートが見える）・割れ目
        for _ in range(rng.i(2, 3)):
            tx, ty = rng.i(0, 3), rng.i(1, 3); x0, y0 = tx * 12 + 1, ty * 12 + 1
            if x0 < 3 or y0 < 3 or x0 + 10 > T - 3 or y0 + 10 > T - 3: continue
            t[y0:y0 + 10, x0:x0 + 10] = 1
            for _q in range(rng.i(6, 12)): t[y0 + rng.i(0, 9), x0 + rng.i(0, 9)] = rng.pick([0, 2])
            t[y0:y0 + 10, x0 + 9] = 0; t[y0 + 9, x0:x0 + 10] = 0
        for _ in range(rng.i(2, 3)):
            x, y = rng.i(6, 38), rng.i(5, 20)
            for k in range(rng.i(8, 16)):
                if 3 <= y < T - 3 and 3 <= x < T - 3: ov[y, x] = (14, 24, 30)
                y += 1; x += rng.pick([-1, 0, 0, 1])
    elif kind == 2:    # 窓: 24x24 のガラス（暗い青・斜めの照り・桟）。ときに割れて穴
        gx, gy = 12, 12
        t[gy - 2:gy + 26, gx - 2:gx + 26] = 2
        t[gy - 2, gx - 2:gx + 26] = 5; t[gy - 2:gy + 26, gx - 2] = 4; t[gy + 25, gx - 2:gx + 26] = 0; t[gy - 2:gy + 26, gx + 25] = 0
        for y in range(gy, gy + 24):
            for x in range(gx, gx + 24): ov[y, x] = GLS1 if y > gy + 12 else GLS0
        for k in range(0, 40, 9):   # 斜めの照り
            for q in range(14):
                x, y = gx + 3 + k - q, gy + 2 + q
                if gx <= x < gx + 24 and gy <= y < gy + 24: ov[y, x] = GLS2
        ov[gy:gy + 24, gx + 11:gx + 13] = (70, 100, 116); ov[gy + 11:gy + 13, gx:gx + 24] = (70, 100, 116)   # 桟
        if rng.p(55):   # 割れ
            cx, cy = gx + rng.i(5, 18), gy + rng.i(4, 18)
            for a in range(7):
                ang = a * 0.9
                for r in range(1, rng.i(5, 9)):
                    x, y = int(round(cx + r * np.cos(ang))), int(round(cy + r * np.sin(ang)))
                    if gx <= x < gx + 24 and gy <= y < gy + 24: ov[y, x] = (214, 236, 240)
    elif kind == 3:    # 配管の切れ端（両端は壁へ入る）・バルブ・継ぎ手
        for y0 in (rng.pick([8, 10]), rng.pick([28, 30, 32])):
            x0, x1 = rng.i(4, 8), rng.i(40, 44)
            for y in range(y0, y0 + 6):
                ov[y, x0:x1] = PIP3 if y == y0 + 1 else PIP2 if y == y0 else PIP1 if y < y0 + 4 else PIP0
            ov[y0 + 6, x0 + 1:x1 + 1] = (10, 20, 26)
            for fx in (x0, x1 - 3): ov[y0 - 1:y0 + 7, fx:fx + 3] = PIP1; ov[y0 - 1:y0 + 7, fx] = PIP3
            for fx in range(x0 + 10, x1 - 6, 14): ov[y0:y0 + 6, fx:fx + 2] = PIP0
            if rng.p(70):
                vx = rng.i(x0 + 8, x1 - 10); ov[y0 - 4:y0, vx] = PIP1; ov[y0 - 5, vx - 2:vx + 3] = (172, 60, 54); ov[y0 - 6, vx - 1:vx + 2] = (210, 96, 84)
        if rng.p(60): rust(rng.i(12, 36), 34, rng.i(2, 4), 1)
    elif kind == 4:    # 案内の札: 上に案内の文字・下に警戒の縞
        x0, y0, w, h = 6, 12, 36, 14
        ov[y0:y0 + h, x0:x0 + w] = (20, 44, 56); ov[y0, x0:x0 + w] = (184, 216, 220); ov[y0:y0 + h, x0] = (184, 216, 220); ov[y0 + h - 1, x0:x0 + w] = (10, 22, 28); ov[y0:y0 + h, x0 + w - 1] = (10, 22, 28)
        txt = rng.pick(['LAB', 'EXIT', 'B2', 'R-4', 'ITEF', '3F>'])
        text(x0 + 3, y0 + 4, txt[:7], (230, 246, 244))
        for x in range(x0, x0 + w):   # 警戒の縞（斜め）
            for y in range(y0 + h + 3, y0 + h + 9):
                ov[y, x] = YE if ((x + y) // 4) % 2 else BK
        ov[y0 + h + 2, x0:x0 + w] = (10, 22, 28); ov[y0 + h + 9, x0:x0 + w] = (10, 22, 28)
    elif kind == 5:    # 通気口（よろい戸）: 苔むした格子
        x0, y0, w, h = rng.i(10, 14), rng.i(12, 16), 24, 16
        ov[y0:y0 + h, x0:x0 + w] = (10, 20, 26); ov[y0, x0:x0 + w] = PIP2; ov[y0:y0 + h, x0] = PIP2; ov[y0 + h - 1, x0:x0 + w] = (6, 12, 16)
        for k in range(1, h - 2, 3): ov[y0 + k + 1, x0 + 2:x0 + w - 2] = PIP1; ov[y0 + k + 2, x0 + 2:x0 + w - 2] = (6, 14, 18)
        for q in range(rng.i(4, 8)): ov[y0 + h - 2 - rng.i(0, 3), x0 + rng.i(2, w - 3)] = AD
        for x in (x0 + 2, x0 + w - 3):
            for y in (y0 + 2, y0 + h - 3): ov[y, x] = (196, 214, 214)
    elif kind == 6:    # むき出しのコンクリート: 割れた壁から錆びた鉄筋
        x0, y0, w, h = rng.i(6, 14), rng.i(8, 14), rng.i(22, 30), rng.i(20, 26)
        for y in range(y0, y0 + h):
            for x in range(x0, x0 + w):
                if ((x - x0 - w / 2) / (w / 2)) ** 2 + ((y - y0 - h / 2) / (h / 2)) ** 2 <= 1.0 and rng.p(94):
                    ov[y, x] = (70, 78, 80) if (x + y) % 5 else (52, 60, 64)
        for k in range(rng.i(3, 4)):
            x = x0 + 4 + k * (w // 4); ov[y0 + 3:y0 + h - 2, x] = RU1; ov[y0 + 3:y0 + h - 2, x + 1] = RU0
            for q in range(rng.i(4, 9)): ov[y0 + h - 3 + (q // 2), x - (q % 2)] = RU2
        rust(x0 + w // 2, y0 + h - 2, w // 2, 1)
    elif kind == 7:    # 制御盤: 金属の扉・小さな画面（緑の波形）・ランプ 3 つ
        x0, y0, w, h = 8, 8, 32, 30
        ov[y0:y0 + h, x0:x0 + w] = (44, 62, 72); ov[y0, x0:x0 + w] = PIP3; ov[y0:y0 + h, x0] = PIP2; ov[y0 + h - 1, x0:x0 + w] = (10, 20, 26); ov[y0:y0 + h, x0 + w - 1] = (20, 34, 40)
        ov[y0 + 4:y0 + 14, x0 + 4:x0 + 20] = (6, 18, 14); ov[y0 + 4, x0 + 4:x0 + 20] = (38, 70, 60)
        for k in range(14): ov[y0 + 9 + int(round(2.5 * np.sin(k * .9))), x0 + 5 + k] = (96, 240, 150)
        for k, c in enumerate([(240, 90, 80), (240, 200, 70), (96, 240, 150)]): ov[y0 + 6, x0 + 24 + k * 3] = c; ov[y0 + 7, x0 + 24 + k * 3] = tuple(int(v * .6) for v in c)
        for k in range(3): ov[y0 + 18 + k * 3, x0 + 4:x0 + 28] = (30, 46, 54); ov[y0 + 19 + k * 3, x0 + 4:x0 + 28] = (60, 84, 94)
        ov[y0 + h:y0 + h + 6, x0 + 12] = (18, 18, 22); ov[y0 + h:y0 + h + 6, x0 + 13] = (60, 60, 70)   # 垂れた配線
    # 軽い汚れ（藻の染み・水垢の垂れ）
    if kind in (-1, 0, 1, 5) and rng.p(55):
        x, y = rng.i(6, 38), rng.i(8, 30)
        for q in range(rng.i(5, 14)):
            if y + q < T - 3: ov[y + q, x] = (46, 96, 86) if q < 8 else (30, 66, 60)
    if kind in (-1, 0) and rng.p(35): rust(rng.i(8, 40), rng.i(8, 24), rng.i(2, 4), 1)
    for _ in range(rng.i(4, 8)):
        x, y = rng.i(3, 44), rng.i(3, 44)
        if 2 <= t[y, x] <= 4: t[y, x] += rng.pick([-1, 1])
    return t, ov
def material(rng, layer, variant=0):
    if layer == 4: return mat_ship(rng, variant)
    if layer == 5: return mat_cave(rng, variant)
    if layer == 6: return mat_lab(rng, variant)
    if layer == 2: return mat_basalt(rng)
    if layer == 3: return mat_hull(rng)
    return mat_strata(rng, layer)
# ---- 縁（開いた辺の切れ込み・上面の帯・陰）
def _profile(rng, maxd, lo=0):
    """辺に沿った切れ込みの深さ 48 個。段々（水平と垂直だけ）。両端 4px は 1px に固定"""
    d = np.ones(T, np.int8); x = 4
    while x < T - 4:
        L = rng.i(4, 11); v = rng.i(lo, maxd); d[x:min(T - 4, x + L)] = v; x += L
    return d
def _columns(rng, lo, hi):
    """玄武岩: 柱ごとに高さが違う（柱の境で段になる）。端にかかる柱は 1px"""
    d = np.ones(T, np.int8); e = [0] + BASALT_X + [T]
    for k in range(1, len(e) - 2): d[e[k] + 1:e[k + 1] + 1] = rng.i(lo, hi)
    return d
def make_tile(layer, code, variant):
    rng = Rng((layer * 1000003 + code * 7919 + variant * 104729 + 12345) & 0x7fffffff)
    t, ov = material(rng, layer, variant if code == 0 else (-1 if layer in (4, 5, 6) else 0))
    N, E, S, W = bool(code & 1), bool(code & 2), bool(code & 4), bool(code & 8)
    NW, NE, SE, SW = bool(code & 16), bool(code & 32), bool(code & 64), bool(code & 128)
    solid = np.ones((T, T), bool)
    metal = layer in (3, 4, 6)
    # 開いた辺の切れ込み（金属は切れ込まない＝まっすぐな板。下だけ少し）
    if N:
        d = _profile(rng, 0 if metal else 2, 0) if not metal else np.zeros(T, np.int8)
        if layer == 2: d = _columns(rng, 0, 3)
        if not metal: d[:4] = 1; d[-4:] = 1
        for x in range(T): solid[:d[x], x] = False
    if S:
        d = _profile(rng, 1 if metal else 5, 0 if metal else 1)
        if layer == 2: d = _columns(rng, 1, 7)
        if metal: d[:] = 0
        for x in range(T):
            if d[x]: solid[T - d[x]:, x] = False
    if W:
        d = _profile(rng, 0 if metal else 3, 0)
        if metal: d[:] = 0
        for y in range(T): solid[y, :d[y]] = False
    if E:
        d = _profile(rng, 0 if metal else 3, 0)
        if metal: d[:] = 0
        for y in range(T):
            if d[y]: solid[y, T - d[y]:] = False
    # 外の角（2 辺が開いている）: 段々に落とす
    def chamfer(cx, cy, size):
        for y in range(T):
            for x in range(T):
                dx = x if cx == 0 else T - 1 - x; dy = y if cy == 0 else T - 1 - y
                if (dx // 2) * 2 + (dy // 2) * 2 < size: solid[y, x] = False
    cs = 4 if metal else rng.pick([6, 8, 8, 10])
    if N and W: chamfer(0, 0, cs)
    if N and E: chamfer(1, 0, cs if metal else rng.pick([6, 8, 10]))
    if S and W: chamfer(0, 1, cs if metal else rng.pick([6, 8, 10]))
    if S and E: chamfer(1, 1, cs if metal else rng.pick([6, 8, 10]))
    # 内の角（斜めだけが水）: 小さく欠く。隣の縁（1px の切れ込み）とつながる
    def notch(cx, cy):
        n = 2 if metal else 4
        for y in range(n):
            for x in range(n):
                if (x // 2) * 2 + (y // 2) * 2 < n - 1 or (not metal and x < 1 and y < n) or (not metal and y < 1 and x < n):
                    xx = x if cx == 0 else T - 1 - x; yy = y if cy == 0 else T - 1 - y; solid[yy, xx] = False
    if not metal:
        if NW: notch(0, 0)
        if NE: notch(1, 0)
        if SE: notch(1, 1)
        if SW: notch(0, 1)
    # 周りの 1px を足した面で、各向きの「水までの距離」を数える
    P = np.ones((T + 2, T + 2), bool); P[1:-1, 1:-1] = solid
    P[0, 1:-1] = not N; P[-1, 1:-1] = not S; P[1:-1, 0] = not W; P[1:-1, -1] = not E
    P[0, 0] = not (N or W or NW); P[0, -1] = not (N or E or NE); P[-1, -1] = not (S or E or SE); P[-1, 0] = not (S or W or SW)
    BIG = 99
    def dist(axis, rev):
        A = P if not rev else (P[::-1] if axis == 0 else P[:, ::-1])
        D = np.full(A.shape, BIG, np.int16)
        if axis == 0:
            run = np.full(A.shape[1], BIG, np.int16)
            for y in range(A.shape[0]):
                run = np.where(A[y], np.minimum(run + 1, BIG), -1); D[y] = run
        else:
            run = np.full(A.shape[0], BIG, np.int16)
            for x in range(A.shape[1]):
                run = np.where(A[:, x], np.minimum(run + 1, BIG), -1); D[:, x] = run
        if rev: D = D[::-1] if axis == 0 else D[:, ::-1]
        return D[1:-1, 1:-1]
    dU, dD, dL, dR = dist(0, False), dist(0, True), dist(1, False), dist(1, True)
    rgb = np.array(RAMP[layer], np.int16)
    cap = CAP[layer]
    # 陰と光（明るさの段を上げ下げ。段の境は Bayer）
    yy, xx = np.mgrid[0:T, 0:T]; bay = B4[yy & 3, xx & 3]
    tt = t.astype(np.int16)
    capT = {0: 4, 1: 4, 2: 2, 3: 3, 4: 3, 5: 3, 6: 3}[layer]
    # 上面の下: 明るい帯（10px。下へ向かって Bayer で消える）
    lit = (dU >= 0) & (dU < capT + 11)
    k = np.clip((capT + 11 - dU) * 16 // 11, 0, 16)
    tt = np.where(lit & (bay < k), tt + 1, tt)
    # 左の縁: 1 段明るく（2px）・その内側を Bayer で 4px
    tt = np.where((dL >= 0) & (dL < 2), tt + 1, tt)
    tt = np.where((dL >= 2) & (dL < 6) & (bay < 6), tt + 1, tt)
    # 右の縁: 1 段暗く（3px）・内側を Bayer で 5px
    tt = np.where((dR >= 0) & (dR < 3), tt - 1, tt)
    tt = np.where((dR >= 3) & (dR < 8) & (bay < 7), tt - 1, tt)
    # 下の面: 暗い（4px は 2 段・その上 8px を Bayer で 1 段）
    tt = np.where((dD >= 0) & (dD < 4), tt - 2, tt)
    k = np.clip((14 - dD) * 16 // 10, 0, 16)
    tt = np.where((dD >= 4) & (dD < 14) & (bay < k), tt - 1, tt)
    tt = np.clip(tt, 0, 5)
    img = rgb[tt]
    has = ov[..., 0] >= 0
    img = np.where(has[..., None], ov, img)
    # 上面の帯（床）
    if layer in (0, 1):
        thick = np.full(T, capT, np.int8); x = 4
        while x < T - 4:
            L = rng.i(3, 9); thick[x:min(T - 4, x + L)] = capT + rng.pick([-1, 0, 0, 1, 2]); x += L
        th = thick[xx]
        m = (dU >= 0) & (dU < th)
        img = np.where((m & (dU == 0))[..., None], np.array(cap[0], np.int16), img)
        img = np.where((m & (dU > 0))[..., None], np.array(cap[1], np.int16), img)
        img = np.where((m & (dU == th - 1) & (th > 2))[..., None], np.array(cap[2], np.int16), img)
        # 帯の中の粒（砂の影・苔の明るい点）
        for _ in range(8):
            x, y = rng.i(0, T - 1), rng.i(0, T - 1)
            if m[y, x] and dU[y, x] > 0: img[y, x] = cap[2] if rng.p(60) else cap[0]
        # 帯の下に垂れる（砂のこぼれ・苔の房）: 2〜5px の縦の筋
        for _ in range(rng.i(2, 5)):
            x = rng.i(5, T - 6); L = rng.i(2, 6 if layer == 1 else 4)
            col = np.where(m[:, x])[0]
            if len(col):
                y0 = col.max() + 1
                for q in range(L):
                    if y0 + q < T and solid[y0 + q, x]: img[y0 + q, x] = cap[1] if q < L - 1 else cap[2]
        if layer == 0:   # 珊瑚・貝の点が砂に載る
            for _ in range(rng.i(0, 2)):
                x = rng.i(6, T - 8)
                col = np.where(m[:, x])[0]
                if len(col):
                    c = rng.pick([PK, WA, OR_, WH]); y = col.min() + 1; img[y, x] = c; img[y, x + 1] = c
    elif layer == 2:
        m = (dU >= 0) & (dU < capT)
        img = np.where((m & (dU == 0))[..., None], np.array(cap[0], np.int16), img)
        img = np.where((m & (dU == 1))[..., None], np.array(cap[1], np.int16), img)
        # 光る苔が縁に付く（まれ。暗がりで目印になる分は飾りの絵で足す）
        for _ in range(rng.i(1, 4)):
            x = rng.i(4, T - 6)
            col = np.where(m[:, x])[0]
            if len(col) and rng.p(60):
                y = col.min(); L = rng.i(2, 4)
                for q in range(L):
                    if x + q < T and m[y, x + q]: img[y, x + q] = C1 if q else C2
                if rng.p(50) and y + 2 < T and solid[y + 2, x]: img[y + 1, x] = C1; img[y + 2, x] = (35, 108, 160)
        # 下の面にも紫の苔
        md = (dD == 0)
        for _ in range(rng.i(0, 3)):
            x = rng.i(4, T - 6)
            col = np.where(md[:, x])[0]
            if len(col): y = col.max(); img[y, x] = P2; img[y, x + 1] = P1
    elif layer == 5:   # 洞の縁: 床は乾いた石灰の縁＋湿った泥の帯・小石・水たまりの照り／天井の下面に石灰の滴りの筋・左右の面に水の筋
        m = (dU >= 0) & (dU < capT)
        for k in range(3): img = np.where((m & (dU == k))[..., None], np.array(cap[k], np.int16), img)
        if N:
            for _ in range(rng.i(2, 5)):   # 小石（明るい 2px と影）
                x = rng.i(5, T - 8); col = np.where(m[:, x])[0]
                if len(col): y = col.min(); img[y, x] = (206, 198, 176); img[y, x + 1] = (150, 138, 116); img[min(T - 1, y + 1), x + 1] = cap[2]
            if rng.p(50):   # 水たまり（泥の帯に青い照り）
                x = rng.i(6, T - 18)
                for q in range(rng.i(6, 12)):
                    if m[1, x + q]: img[1, x + q] = (60, 110, 134) if q % 4 else (120, 180, 200)
        mdn = (dD == 0)
        for _ in range(rng.i(2, 5)):   # 滴り: 下の縁から上へ向かって細く
            x = rng.i(5, T - 6); col = np.where(mdn[:, x])[0]
            if len(col):
                y = col.max(); L = rng.i(3, 7)
                for q in range(L):
                    if y - q >= 0 and solid[y - q, x]: img[y - q, x] = (200, 194, 172) if q % 3 == 0 else (150, 142, 124)
        for _ in range(rng.i(1, 3)):   # 水の筋（左右の面）
            y = rng.i(8, T - 10)
            if W and dL[y, 3] > 0: img[y:y + rng.i(3, 7), 1] = (70, 124, 150)
            if E and dR[y, T - 4] > 0: img[y:y + rng.i(3, 7), T - 2] = (44, 78, 104)
    elif layer == 4:   # 遺棄船の縁: 床は木の甲板（明るい縁 1px＋板 2px＋影 1px・12px ごとに板の合わせ目）・左右の面は鋲の列・天井は梁の影と鋲
        WOOD_HI, WOOD, WOOD_LO, K = (206, 146, 100), (146, 94, 66), (70, 42, 38), np.array(RAMP[4][0], np.int16)
        m = (dU >= 0) & (dU < capT + 1)
        img = np.where((dU == 0)[..., None], np.array(WOOD_HI, np.int16), img)
        img = np.where(((dU == 1) | (dU == 2))[..., None], np.array(WOOD, np.int16), img)
        img = np.where((((dU == 1) | (dU == 2)) & (xx % 12 == 5))[..., None], np.array(WOOD_LO, np.int16), img)
        img = np.where(((dU == 2) & (xx % 12 == 9))[..., None], np.array(WOOD_LO, np.int16), img)       # 釘
        img = np.where((dU == 3)[..., None], K, img)
        if N:
            for _ in range(rng.i(1, 4)):   # すり減り（明るい傷）と、板の間の苔
                x = rng.i(4, T - 8); L = rng.i(2, 5)
                for q in range(L):
                    if dU[1, x + q] == 1: img[1, x + q] = WOOD_HI if rng.p(50) else (112, 70, 54)
            if rng.p(45):
                x = rng.i(4, T - 12)
                for q in range(rng.i(3, 8)):
                    if dU[0, x + q] == 0 and rng.p(80): img[0, x + q] = (70, 150, 118); img[1, x + q] = (36, 92, 82)
        side = ~m
        ml = (dL == 0) & side; img = np.where(ml[..., None], np.array(cap[1], np.int16), img)
        img = np.where(((dL == 4) & side & (yy % 6 == 3) & (dD > 4))[..., None], np.array(RAMP[4][5], np.int16), img)
        img = np.where(((dL == 4) & side & (yy % 6 == 4) & (dD > 4))[..., None], K, img)
        mr = (dR == 0) & side; img = np.where(mr[..., None], K, img)
        img = np.where(((dR == 4) & side & (yy % 6 == 3) & (dD > 4))[..., None], np.array(RAMP[4][3], np.int16), img)
        mdn = (dD == 0) & side; img = np.where(mdn[..., None], K, img)
        img = np.where(((dD == 1) & side)[..., None], np.array((30, 22, 28), np.int16), img)
        img = np.where(((dD == 2) & side & (xx % 8 == 4) & (dL > 1) & (dR > 1))[..., None], np.array(RAMP[4][3], np.int16), img)   # 梁の鋲
        img = np.where(((dD == 5) & side & (dL > 1) & (dR > 1))[..., None], np.array(RAMP[4][1], np.int16), img)                  # 梁の上の縁の影
    elif layer == 6:   # 研究所の縁: 床は磨いたタイルの縁（明）＋巾木＋暗い溝／天井の下面に蛍光灯の帯と配線／左右の面は目地
        m = (dU >= 0) & (dU < capT)
        for k in range(3): img = np.where((m & (dU == k))[..., None], np.array(cap[k], np.int16), img)
        img = np.where(((dU == 3) & (xx % 12 == 5))[..., None], np.array(RAMP[6][0], np.int16), img)
        if N and rng.p(50):   # 床の上の水垢の筋・剥がれ
            x = rng.i(6, T - 14)
            for q in range(rng.i(4, 9)):
                if m[1, x + q]: img[1, x + q] = (96, 140, 150)
        mdn = (dD == 0) & ~m; img = np.where(mdn[..., None], np.array(RAMP[6][0], np.int16), img)
        img = np.where(((dD == 1) & ~m)[..., None], np.array((8, 16, 22), np.int16), img)
        if S:
            x0 = rng.pick([10, 14, 18, 22]); L = rng.pick([12, 16, 20])
            for x in range(x0, min(T - 4, x0 + L)):   # 蛍光灯の帯（点いているのは半分。切れた灯は暗い）
                on = rng.p(80)
                for dy, c in ((3, (226, 248, 242) if on else (60, 78, 84)), (4, (150, 214, 214) if on else (40, 56, 62)), (5, (76, 120, 130))):
                    yy = np.where(dD[:, x] == dy)[0]
                    if len(yy) and solid[yy[0], x]: img[yy[0], x] = c
            for x in range(T):   # 配線（1px の暗い線）
                yy = np.where(dD[:, x] == 8)[0]
                if len(yy) and solid[yy[0], x] and x % 3 != 2: img[yy[0], x] = (10, 24, 30)
        ml = (dL == 0) & ~m; img = np.where(ml[..., None], np.array(cap[1], np.int16), img)
        img = np.where(((dL == 5) & ~m & (yy % 12 == 6))[..., None], np.array(RAMP[6][5], np.int16), img)
        mr = (dR == 0) & ~m; img = np.where(mr[..., None], np.array(RAMP[6][0], np.int16), img)
    else:   # 金属の縁: 明るいレール 1px＋中間 1px＋暗い溝 1px。所々に光る窓
        m = (dU >= 0) & (dU < capT)
        img = np.where((m & (dU == 0))[..., None], np.array(cap[0], np.int16), img)
        img = np.where((m & (dU == 1))[..., None], np.array(cap[1], np.int16), img)
        img = np.where((m & (dU == 2))[..., None], np.array(RAMP[layer][0], np.int16), img)
        if N:
            x = rng.i(4, 14)
            while x < T - 10:
                L = rng.i(4, 8)
                for q in range(L):
                    if dU[4, x + q] == 4: img[4, x + q] = C1 if q not in (0, L - 1) else (44, 151, 188)
                x += L + rng.i(8, 18)
        ml = (dL == 0) & ~m; img = np.where(ml[..., None], np.array(cap[1], np.int16), img)
        mr = (dR == 0) & ~m; img = np.where(mr[..., None], np.array(RAMP[layer][0], np.int16), img)
        mdn = (dD == 0) & ~m; img = np.where(mdn[..., None], np.array(RAMP[layer][0], np.int16), img)
    # 左の縁の 1px の明るい線（岩）
    if layer < 3 or layer == 5:
        ml = (dL == 0) & (dU > capT)
        hi = np.clip(tt + 1, 0, 5)
        img = np.where(ml[..., None] & ~has[..., None], rgb[hi], img)
        # 下の面の一番下: K0 に近い線（縁が締まる）
        mdn = (dD == 0)
        img = np.where(mdn[..., None], rgb[np.zeros_like(tt)], img)
        if layer == 1:   # 中層は下の面に藻が垂れる
            for _ in range(rng.i(0, 3)):
                x = rng.i(5, T - 6); col = np.where(mdn[:, x])[0]
                if len(col):
                    y = col.max()
                    for q in range(rng.i(1, 3)):
                        if y - q >= 0: img[y - q, x] = AD
    out = np.zeros((T, T, 4), np.uint8); out[..., :3] = np.clip(img, 0, 255).astype(np.uint8); out[..., 3] = np.where(solid, 255, 0)
    out[~solid, :3] = 0
    return out
