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
]
# 上面（床）の帯の色: 明・中・暗
CAP = [
    [hexc('#E9D5AA'), hexc('#CBA66F'), hexc('#8E7A58')],   # 砂（dive3_view.h の色 c・b と同じ）
    [hexc('#8FD07A'), hexc('#3F9A5A'), hexc('#236C4A')],   # 藻
    [hexc('#4C5C96'), hexc('#313E72'), hexc('#1F2850')],   # 玄武岩の縁（細い）
    [hexc('#8FA3B8'), hexc('#5C6CA6'), hexc('#3A477C')],   # 金属の縁（明るすぎると暗がりの網目から点線に見えるので GY まで）
    [hexc('#C98A5E'), hexc('#8E5A40'), hexc('#4A2C26')],   # 錆びた縁（WL より少し暗い・WD・WK）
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
def mat_ship(rng, variant):
    """遺棄船の鉄板: 上段は幅 48 の板（継ぎ目は左端 x=0 だけ）・下段は幅 24 の板 2 枚（継ぎ目は x=0 と 24）。段の境は y=0 と 24。どの変種でも同じ位置なので隣とつながる。
    鋲（板の四隅）と錆の筋は全部の変種に。素の岩の 8 変種: 0 鉄板・1 丸窓・2 横の配管・3 縦の配管・4 ハッチ・5 錆びた板・6 通気口・7 灯りの窓（2 つ）"""
    variant = (0, 5, 0, 5, 0, 1, 2, 7)[variant % 8]   # 8 変種のうち 5 つは飾りなし（窓・配管・灯りは少なめ。壁一面が模様にならないように）
    t = np.full((T, T), 2, np.int8); ov = np.full((T, T, 3), -1, np.int16)
    BR, BRD, ST, STH, STD, GL, GLH = (212, 140, 90), (142, 90, 64), (92, 108, 142), (143, 163, 184), (35, 44, 85), (11, 23, 50), (56, 201, 203)
    plates = [(0, 0, 47, 23), (0, 24, 23, 47), (24, 24, 47, 47)]
    for (x0, y0, x1, y1) in plates:
        t[y0, x0:x1 + 1] = 0; t[y0:y1 + 1, x0] = 0                          # 継ぎ目（上と左）
        t[y0 + 1, x0 + 1:x1] = 3; t[y0 + 1:y1, x0 + 1] = 3                  # 光は左上（上と左の縁を 1 段明るく）
        t[y1, x0 + 1:x1 + 1] = np.where(y1 == 47, t[y1, x0 + 1:x1 + 1], 1); t[y0 + 1:y1 + 1, x1] = np.where(x1 == 47, t[y0 + 1:y1 + 1, x1], 1)   # 下と右は暗く（端の行・列は隣の継ぎ目と重なるので触らない）
    # 板の中の濃淡（ゆるいまだら）
    for (x0, y0, x1, y1) in plates:
        for _ in range(rng.i(1, 3)):
            w, h = rng.i(8, 16), rng.i(4, 8); x, y = rng.i(x0 + 3, max(x0 + 3, x1 - w - 3)), rng.i(y0 + 3, max(y0 + 3, y1 - h - 3))
            t[y:y + h, x:x + w] = np.clip(t[y:y + h, x:x + w] + rng.pick([-1, 1]), 0, 5)
    # 鋲（四隅。明るい点＋下に影）
    for (x0, y0, x1, y1) in plates:
        for (rx, ry) in ((x0 + 4, y0 + 4), (x1 - 4, y0 + 4), (x0 + 4, y1 - 5), (x1 - 4, y1 - 5)):
            if 2 <= rx < T - 2 and 2 <= ry < T - 3: ov[ry, rx] = (160, 130, 110); ov[ry + 1, rx] = (46, 34, 38)
    # 錆の筋（鋲の下へ垂れる。端の 3px には出ない）
    for _ in range(rng.i(3, 6) + (6 if variant == 5 else 0)):
        x = rng.i(5, 42); y = rng.i(4, 30); L = rng.i(3, 9)
        for q in range(L):
            if y + q < T - 4 and ov[y + q, x, 0] < 0: ov[y + q, x] = BRD if q % 3 else (110, 68, 50)
        if variant == 5 and rng.p(60):
            for q in range(L // 2):
                if y + q < T - 4 and x + 1 < T - 4: ov[y + q, x + 1] = (110, 68, 50)
    def disc(cx, cy, r, c):
        for yy in range(cy - r, cy + r + 1):
            for xx in range(cx - r, cx + r + 1):
                if (xx - cx) ** 2 + (yy - cy) ** 2 <= r * r + r // 2 and 0 <= xx < T and 0 <= yy < T: ov[yy, xx] = c
    if variant == 1:    # 丸窓: 真鍮の枠・暗いガラス・左上に光
        disc(24, 12, 9, BRD); disc(24, 12, 8, BR); disc(24, 12, 6, GL)
        for (dx, dy) in ((-3, -3), (-2, -3), (-3, -2), (-2, -2)): ov[12 + dy, 24 + dx] = GLH
        ov[16, 27] = (26, 90, 130); ov[15, 28] = (26, 90, 130)
    elif variant == 2:  # 横の配管（全部の変種で y=28..36・隣へつながる）
        for y in range(28, 37):
            tone = STH if y == 29 else ST if y < 33 else STD if y < 36 else (20, 26, 52)
            ov[y, :] = tone
        for fx in (10, 36):
            ov[26:39, fx:fx + 3] = (62, 78, 120); ov[26:39, fx] = STH; ov[26, fx:fx + 3] = STH
    elif variant == 3:  # 縦の配管（x=20..28・上から下まで）
        for x in range(20, 29):
            tone = STH if x == 21 else ST if x < 25 else STD if x < 27 else (20, 26, 52)
            ov[:, x] = tone
        for fy in (8, 34):
            ov[fy:fy + 3, 18:31] = (62, 78, 120); ov[fy, 18:31] = STH
    elif variant == 4:  # ハッチ: 暗い枠・丸い取っ手
        ov[13:35, 10:38] = (46, 34, 38); ov[14:34, 11:37] = (80, 62, 58); ov[14, 11:37] = (143, 118, 100)
        disc(24, 24, 5, BRD); disc(24, 24, 4, BR); ov[24, 20:29] = BRD; ov[20:29, 24] = BRD
    elif variant == 6:  # 通気口: 横の溝 4 本
        ov[13:35, 12:36] = (20, 14, 22)
        for k in range(4): ov[15 + k * 5, 13:35] = (110, 80, 66); ov[16 + k * 5, 13:35] = (46, 34, 38)
    elif variant == 7:  # 灯りの窓 2 つ（小さい・青緑に光る）
        for cx in (12, 36):
            ov[8:16, cx - 4:cx + 5] = (46, 34, 38); ov[9:15, cx - 3:cx + 4] = GLH; ov[9:12, cx - 3:cx + 4] = (129, 245, 219); ov[14, cx - 3:cx + 4] = (26, 90, 130)
    return t, ov
def material(rng, layer, variant=0):
    if layer == 4: return mat_ship(rng, variant)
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
    t, ov = material(rng, layer, variant if code == 0 else 0)
    N, E, S, W = bool(code & 1), bool(code & 2), bool(code & 4), bool(code & 8)
    NW, NE, SE, SW = bool(code & 16), bool(code & 32), bool(code & 64), bool(code & 128)
    solid = np.ones((T, T), bool)
    metal = layer >= 3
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
    capT = {0: 4, 1: 4, 2: 2, 3: 3, 4: 3}[layer]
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
    if layer < 3:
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
