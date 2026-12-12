#!/usr/bin/env python3
"""地形の tileset の絵（48px・層 4 つ）。1 ドットずつコードで描く（design/docs/redesign/v3/ART.md の決まり: 平らな色面・段の境だけ Bayer・光は左上・岩は段々）。
  層 0 浅場   … 明るい灰青の岩に砂の上面・珊瑚の点
  層 1 中層   … 青い岩に藻の上面・割れ目の苔
  層 2 深場   … 暗い玄武岩（縦の柱の目地）に光る苔
  層 3 星船の域 … 金属板（六角の目地）と回路
  層 4 遺棄船   … 錆びた鉄板（段違いの継ぎ目・鋲・錆の筋）と丸窓・配管・ハッチ・通気口（素の岩の 8 変種）。ダンジョンの部屋と入口の船体だけ
  層 5 鳴き洞 / 層 6 旧・海洋研究所 … 石灰岩の洞・青緑のタイル張り（素の壁 8 変種）
  層 7 星船の格納庫 … 暗いガンメタルの大きな六角板（幅 48・高さ 32 の平らな頂点が上下の六角・目地と面の縁と鋲は全変種で同じ）。8 変種: 0 素・1 発光の継ぎ目と回路・2 配線の束と導管・3 通気格子・4 番号札・5 黄黒の警告縞・6 表示灯の盤・7 丸い覗き窓。縁は床が黄黒の縞＋レール・天井が導管と発光の線・側面が縦の灯り列
  層 8 冬眠区画 … 霜の付いた白い壁（横 24・縦 16 の化粧板が行ごとにずれ、継ぎ目と隅に霜が溜まる）。8 変種: 0 霜の板・1 結晶（雪の花）・2 冷却管の束・3 状態灯の盤・4 カプセルの窓（眠る人影）・5 霜の割れ目・6 札・7 氷で塞がれた点検口。縁は床が霜の帯と崩れた縁・天井が氷柱と冷却管・側面が霜の縦筋
  層 9 結晶の書庫（D6） … 青紫の石の壁に古い木の書架（高さ 16px の段 3 つ・縦の柱は x45〜2）と背表紙・食い込む青白い結晶。8 変種: 0 背表紙の書架と小さい結晶・1 結晶の段・2 燭台・3 本の山と結晶の欠片・4 結晶の群（大）・5 金文字の背表紙の段・6 巻物の棚・7 星図の板。縁は床が結晶の白い縁＋小さな結晶・天井が結晶の氷柱と木の縁板
  層 10 落ちた軌道塔（D7） … 白灰のパネル（横 24・縦 24 の板が行ごとにずれ、リブの溝とリベット）。8 変種: 0 擦り傷・1 錆の垂れと番号・2 ケーブルの束と点検箱・3 焦げ・4 居住区の窓の列（暖色の灯）・5 赤橙の警告縞・6 電光の盤・7 外れかけの板。縁は金属の継ぎ目と段（滑り止め・赤橙の標識・梁と鋲）
  層 11 核への回廊（D8） … 濃い赤紫の肉の塊（周期の Voronoi）とシアン（横）・金（縦）の太い血管（縁をまたいでつながる）。8 変種: 0 細い血管の枝・1 粘膜のひだ・2 瘤・3 繊毛と粘液・4 大きな脈の節・5 目玉のような光る核・6 卵嚢・7 骨の棘。縁は粘膜の艶の帯・天井が粘膜の滴
つなぎ目の決まり（どの変種が隣り合っても切れ目が出ない）:
  - 岩の層の境の高さ（COURSE_Y）と、上下の端をまたぐ層の縦の目地（WRAP_JOINT）は全部の変種で同じ。端に触れる石の明るさは基準のまま
  - 玄武岩の柱の縦の目地（BASALT_X）・金属板の六角の目地は 48px で繰り返す
  - 層 7〜11 は壁の骨組み（目地・面・霜の溜まり・書架の段と柱・塔の板とリブ・肉の塊と太い血管）を全変種で同じにし、変種の物は端の 3px に出さない
  - 開いた辺の切れ込みの深さは、辺の両端 4px で 1px に固定（隣の縁とつながる）
使い方: build_bank() → 936 枚（12 帯 × 78 枚）の RGBA（numpy）。並びは terrain_autotile.py の slot の決まり。"""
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
    [hexc(c) for c in ('#06070E', '#101320', '#1B1F31', '#2A2F47', '#424866', '#6A7196')],   # 星船の格納庫: 暗いガンメタル（青黒〜紫がかった鉄）
    [hexc(c) for c in ('#1B3550', '#3A6385', '#6C9DBC', '#A3CBDF', '#C8E3F0', '#EEF9FF')],   # 冬眠区画: 霜の付いた白い壁（冷たい青白）
    [hexc(c) for c in ('#120F2E', '#241F58', '#3C3688', '#5E58B4', '#908CDE', '#D4D8FF')],   # 結晶の書庫: 青紫の石（結晶の青白を引き立てる深い藍）
    [hexc(c) for c in ('#15141C', '#30303C', '#585A68', '#8A8C9A', '#B8BAC6', '#EEF0F4')],   # 落ちた軌道塔: 白灰のパネル（青みの灰）
    [hexc(c) for c in ('#160618', '#34102E', '#58204A', '#82326A', '#B0508A', '#EC8CBE')],   # 核への回廊: 濃い赤紫の肉（粘膜の艶は桃色）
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
    [hexc('#9AA2C8'), hexc('#454B6C'), hexc('#1B1F31')],   # 格納庫の床: 明るいレール・暗い鉄（黄黒の縞は縁の分岐で描く）
    [hexc('#F4FCFF'), hexc('#D6EEF8'), hexc('#96C4DE')],   # 冬眠区画の床: 霜の白・淡い氷・影の青
    [hexc('#E4F6FF'), hexc('#9AB4F4'), hexc('#4A4EAA')],   # 書庫の床: 結晶の白・青紫の面・暗い藍
    [hexc('#F4F6FA'), hexc('#A8AABA'), hexc('#3A3C4C')],   # 軌道塔の床: 白い縁・灰の面・暗い溝
    [hexc('#FFC8E4'), hexc('#D8588C'), hexc('#6E1E56')],   # 回廊の床: 粘膜の艶・生の肉・暗い赤紫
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
    """鳴き洞の岩。層の筋のある岩（mat_strata の骨組み）を地にして、面の質感で語る。大きな物（坑木・化石）は置かない（奥の壁と飾りが受け持つ）。端の 3px には重ねない（隣と切れ目が出ないように）。
    variant: 0 素の岩・1 湿った暗いしみ・2 埋まった大きな石（左上が明るい出っ張り）・3 くぼみと割れ目・4 流れ石（淡い石灰の縦の筋）・5 濡れた岩と苔・6 青い水晶の小さな群れ（光る）・7 細い金の鉱脈。-1 は縁の石
    素の岩 8 変種のうち 0〜3 がよく出て、4〜7 はまれ（terrain_autotile.py の plain_variant の重み）"""
    t, ov = mat_strata(rng, 5)
    kind = variant % 8 if variant >= 0 else -1
    R = RAMP[5]
    def mix(c, k, f): return tuple(int(c[i] * f + R[k][i] * (1 - f)) for i in range(3))   # 岩の色へ寄せる（目立ちすぎない）
    LM1, LM2 = mix((200, 194, 172), 3, .45), mix((236, 232, 214), 4, .5)                  # 石灰（地・明）
    GO0, GO1, GO2 = (120, 82, 40), (196, 146, 60), (248, 214, 120)                        # 金の鉱脈
    WE0, WE1 = (44, 78, 104), (84, 140, 168)                                              # 水の照り
    def blob(cx, cy, rx, ry):
        m = np.zeros((T, T), bool)
        for y in range(max(3, cy - ry - 1), min(T - 3, cy + ry + 2)):
            wob = rng.i(-1, 1)
            for x in range(max(3, cx - rx - 1), min(T - 3, cx + rx + 2)):
                dx, dy = (x - cx - wob) / max(1, rx), (y - cy) / max(1, ry)
                if dx * dx + dy * dy <= 1.0: m[y, x] = True
        return m
    if kind == 1:      # 湿った暗いしみ: 大きな暗い面が 1〜2 つ
        for _ in range(rng.i(1, 2)):
            m = blob(rng.i(12, 36), rng.i(12, 36), rng.i(7, 12), rng.i(5, 9)); t[m] = np.clip(t[m] - 1, 0, 5)
    elif kind == 2:    # 埋まった大きな石: 左と上の縁が明るく、右と下が暗い
        for _ in range(rng.i(1, 2)):
            cx, cy, rx, ry = rng.i(14, 34), rng.i(14, 34), rng.i(7, 11), rng.i(5, 8)
            m = blob(cx, cy, rx, ry); base = 3
            t[m] = base
            sh = np.zeros_like(m); sh[1:, 1:] = m[:-1, :-1]
            t[m & ~sh] = base + 1          # 左上の縁
            sh2_ = np.zeros_like(m); sh2_[:-1, :-1] = m[1:, 1:]
            t[m & ~sh2_] = base - 1        # 右下の縁
            lo = np.zeros_like(m); lo[2:, 1:] = m[:-2, :-1]
            t[lo & ~m] = np.clip(t[lo & ~m] - 1, 0, 5)   # 石の下の影
    elif kind == 3:    # くぼみと割れ目: 暗い穴（上の縁に影）と、斜めに走る割れ目
        m = blob(rng.i(14, 34), rng.i(14, 32), rng.i(5, 9), rng.i(3, 6)); t[m] = 1
        up = np.zeros_like(m); up[:-1] = m[1:]; t[m & ~up] = 0
        dn = np.zeros_like(m); dn[1:] = m[:-1]; t[dn & ~m] = np.clip(t[dn & ~m] + 1, 0, 4)
        x, y = rng.i(6, 20), rng.i(5, 12)
        for k in range(rng.i(14, 24)):
            if 3 <= y < T - 3 and 3 <= x < T - 3: t[y, x] = max(0, t[y, x] - 2)
            y += 1; x += rng.pick([-1, 0, 1, 1])
    elif kind == 4:    # 流れ石: 石灰が縦に流れた淡い筋（上が太く、下で先細り）
        for _ in range(rng.i(2, 3)):
            x0 = rng.i(8, 38); w = rng.i(2, 4); y0 = rng.i(4, 12); L = rng.i(16, 30)
            for q in range(L):
                ww = max(1, w - q * w // L)
                for dx in range(ww):
                    x = x0 + dx + (q // 10)
                    if 3 <= x < T - 3 and y0 + q < T - 3: ov[y0 + q, x] = LM2 if dx == 0 else LM1
    elif kind == 5:    # 濡れた岩と苔: 暗いしみ・水の照り（横長の青い点線）・小さな苔
        m = blob(rng.i(12, 36), rng.i(12, 36), rng.i(6, 10), rng.i(4, 7)); t[m] = np.clip(t[m] - 1, 0, 5)
        for _ in range(rng.i(3, 5)):
            x, y = rng.i(5, 38), rng.i(5, 42); L = rng.i(3, 6)
            for q in range(L):
                if rng.p(70): ov[y, x + q] = WE1 if q % 3 == 0 else WE0
        for _ in range(rng.i(1, 2)):
            x, y = rng.i(5, 40), rng.i(6, 40)
            for q in range(rng.i(2, 4)): ov[y, x + q] = AD; ov[y + 1, x + q] = AL if q == 1 else AD
    elif kind == 6:    # 青い水晶の小さな群れ: 2〜3 本の先の尖った柱（左が明るく右が暗い）
        base_x, base_y = rng.i(16, 30), rng.i(26, 36)
        for _ in range(rng.i(2, 3)):
            bx = base_x + rng.i(-5, 5); h = rng.i(6, 11); lean = rng.pick([-1, 0, 0, 1])
            for q in range(h):
                w = 3 if q < h - 3 else max(1, (h - q))
                xx0 = bx + (lean * q) // 4
                for dx in range(w):
                    x, y = xx0 + dx, base_y - q
                    if 3 <= x < T - 3 and 3 <= y < T - 3: ov[y, x] = C2 if dx == 0 else (35, 108, 160) if dx == w - 1 and w > 2 else C1
    elif kind == 7:    # 細い金の鉱脈: 斜めに走る 1px の脈と、きらめく粒
        x, y = rng.i(6, 14), rng.i(10, 34); dirv = rng.pick([-1, 1])
        for k in range(rng.i(16, 26)):
            xx, yy = x + k, y + int(k * dirv * .3) + (k % 4 == 0)
            if 3 <= xx < T - 3 and 3 <= yy < T - 3 and k % 6 != 5: ov[yy, xx] = GO1 if k % 3 else GO0
        for _ in range(rng.i(2, 4)):
            xx, yy = x + rng.i(0, 22), y + rng.i(-4, 6)
            if 3 <= xx < T - 3 and 3 <= yy < T - 3: ov[yy, xx] = GO2
    return t, ov
# ---- 旧・海洋研究所（帯 6）: タイル張りの壁・ガラス・配管・案内の文字
def mat_lab(rng, variant):
    """研究所の壁。12px のタイル（48px を 4 等分。どの変種でも目地の位置が同じなので、隣と切れ目が出ない）。目地は 1 段暗いだけ・上の縁が 1 段明るいだけ（市松に見えないよう、濃淡は色を少し振るだけ）。
    variant: 0 きれいなタイル・1 水垢の垂れと苔・2 剥がれと割れ・3 大きな板（2x2 枚ぶんの化粧板と鋲）・4 案内の札（矢印と番号）・5 通気口・6 配電盤・7 窓（ガラス）。-1 は縁の板
    素の壁 8 変種のうち 0〜3 がよく出て、4〜7 はまれ（terrain_autotile.py の plain_variant の重み）"""
    t = np.full((T, T), 3, np.int8); ov = np.full((T, T, 3), -1, np.int16)
    kind = variant % 8 if variant >= 0 else -1
    TINT = [(54, 97, 113), (78, 128, 142), (47, 86, 102), (58, 104, 120), (84, 134, 146)]
    for ty in range(4):
        for tx in range(4):
            x0, y0 = tx * 12, ty * 12
            t[y0, x0:x0 + 12] = 4
            t[y0 + 11, x0:x0 + 12] = 2; t[y0:y0 + 12, x0 + 11] = 2
            if kind >= 0:
                r = rng.i(0, 19)
                if r < 8: ov[y0 + 1:y0 + 11, x0:x0 + 11] = TINT[r % 5]
    PIP0, PIP1, PIP2, PIP3 = (30, 52, 62), (66, 112, 126), (122, 178, 188), (214, 240, 238)   # 金物（影・地・明・照り）
    RU0, RU1 = (30, 54, 64), (40, 72, 82)   # 水垢の垂れ（暗い青緑）
    GLS0, GLS1, GLS2 = (10, 22, 48), (22, 52, 92), (92, 150, 200)
    def text(x0, y0, txt, c):
        for k, ch in enumerate(txt):
            g = LET3.get(ch) or DIG3.get(ch)
            if not g: continue
            for i, b in enumerate(g):
                if b == '1': ov[y0 + i // 3, x0 + k * 4 + (i % 3)] = c
    def drip(x, y, L):
        for q in range(L):
            if 3 <= y + q < T - 3: ov[y + q, x] = RU1 if q < L * 2 // 3 else RU0
    if kind == 1:      # 水垢の垂れ（目地から下へ）と、下の目地の苔
        for _ in range(rng.i(3, 5)):
            x = rng.i(5, 41); y = rng.pick([12, 24]); L = rng.i(10, 22); drip(x, y, L)
            if rng.p(60): drip(x + 1, y, L * 2 // 3)
        x0, y0 = rng.pick([12, 24]), rng.pick([12, 24])   # 水の跡で 1 枚ぶん暗い
        ov[y0 + 1:y0 + 11, x0:x0 + 11] = (44, 82, 98)
        for _ in range(rng.i(2, 4)):
            x, y = rng.i(5, 40), rng.pick([22, 34])
            for q in range(rng.i(2, 4)): ov[y, x + q] = AD; ov[y - 1, x + q] = (46, 96, 86) if q % 2 else AD
    elif kind == 2:    # 剥がれと割れ: 1〜2 枚が抜け（下地のコンクリートが見える）・割れ目
        for _ in range(rng.i(1, 2)):
            tx, ty = rng.i(0, 3), rng.i(1, 2); x0, y0 = tx * 12, ty * 12 + 1
            if x0 < 3: x0 = 12
            if x0 + 11 > T - 3: x0 = 24
            ov[y0:y0 + 10, x0:x0 + 11] = (34, 52, 60)
            ov[y0, x0:x0 + 11] = (16, 28, 36); ov[y0:y0 + 10, x0] = (16, 28, 36)
            for _q in range(rng.i(5, 9)): ov[y0 + rng.i(2, 8), x0 + rng.i(2, 9)] = rng.pick([(46, 68, 76), (24, 40, 48)])
            if rng.p(50): ov[y0 + 8, x0 + rng.i(2, 6)] = AD; ov[y0 + 9, x0 + 3:x0 + 7] = AD
        x, y = rng.i(8, 38), rng.i(5, 14)
        for k in range(rng.i(10, 18)):
            if 3 <= y < T - 3 and 3 <= x < T - 3: ov[y, x] = (22, 40, 52)
            y += 1; x += rng.pick([-1, 0, 0, 1])
    elif kind == 3:    # 大きな板: 2x2 枚ぶんの化粧板（縁が明るく、四隅に鋲）
        x0, y0 = rng.pick([12, 24]), rng.pick([12, 24])
        ov[y0:y0 + 23, x0:x0 + 23] = (62, 108, 122)
        ov[y0, x0:x0 + 23] = (112, 158, 168); ov[y0:y0 + 23, x0] = (92, 140, 152); ov[y0 + 22, x0:x0 + 23] = (38, 70, 86); ov[y0:y0 + 23, x0 + 22] = (38, 70, 86)
        for xx in (x0 + 2, x0 + 20):
            for yy in (y0 + 2, y0 + 20): ov[yy, xx] = (176, 210, 212); ov[yy + 1, xx] = (30, 56, 68)
    elif kind == 4:    # 案内の札: 矢印と行き先
        x0, y0, w, h = 8, 16, 32, 13
        ov[y0:y0 + h, x0:x0 + w] = (20, 44, 56); ov[y0, x0:x0 + w] = (150, 190, 196); ov[y0:y0 + h, x0] = (150, 190, 196); ov[y0 + h - 1, x0:x0 + w] = (10, 22, 28); ov[y0:y0 + h, x0 + w - 1] = (10, 22, 28)
        txt = rng.pick(['LAB', 'EXIT', 'B2', 'R-4', '3F', 'A-1'])
        text(x0 + 3, y0 + 4, txt[:5], (220, 240, 238))
        ax = x0 + w - 9; ov[y0 + 6, ax:ax + 6] = C1
        for q in range(3): ov[y0 + 6 - q, ax + 5 - q] = C1; ov[y0 + 6 + q, ax + 5 - q] = C1
    elif kind == 5:    # 通気口（よろい戸）: 苔むした格子
        x0, y0, w, h = 12, 14, 24, 16
        ov[y0:y0 + h, x0:x0 + w] = (10, 20, 26); ov[y0, x0:x0 + w] = PIP2; ov[y0:y0 + h, x0] = PIP2; ov[y0 + h - 1, x0:x0 + w] = (6, 12, 16)
        for k in range(1, h - 2, 3): ov[y0 + k + 1, x0 + 2:x0 + w - 2] = PIP1; ov[y0 + k + 2, x0 + 2:x0 + w - 2] = (6, 14, 18)
        for q in range(rng.i(4, 8)): ov[y0 + h - 2 - rng.i(0, 3), x0 + rng.i(2, w - 3)] = AD
        for x in (x0 + 2, x0 + w - 3):
            for y in (y0 + 2, y0 + h - 3): ov[y, x] = (196, 214, 214)
        drip(x0 + rng.i(4, 18), y0 + h, rng.i(6, 12))
    elif kind == 6:    # 配電盤: 金属の扉・小さな画面（緑の波形）・ランプ 3 つ
        x0, y0, w, h = 10, 10, 28, 26
        ov[y0:y0 + h, x0:x0 + w] = (44, 62, 72); ov[y0, x0:x0 + w] = PIP3; ov[y0:y0 + h, x0] = PIP2; ov[y0 + h - 1, x0:x0 + w] = (10, 20, 26); ov[y0:y0 + h, x0 + w - 1] = (20, 34, 40)
        ov[y0 + 4:y0 + 12, x0 + 4:x0 + 17] = (6, 18, 14); ov[y0 + 4, x0 + 4:x0 + 17] = (38, 70, 60)
        for k in range(11): ov[y0 + 8 + int(round(2 * np.sin(k * .9))), x0 + 5 + k] = (96, 240, 150)
        for k, c in enumerate([(240, 90, 80), (240, 200, 70), (96, 240, 150)]): ov[y0 + 6, x0 + 20 + k * 2] = c
        for k in range(3): ov[y0 + 15 + k * 3, x0 + 4:x0 + 24] = (30, 46, 54); ov[y0 + 16 + k * 3, x0 + 4:x0 + 24] = (60, 84, 94)
    elif kind == 7:    # 窓: 24x24 のガラス（暗い青・斜めの照り・桟）。ときに割れ
        gx, gy = 12, 12
        ov[gy - 1:gy + 25, gx - 1:gx + 25] = PIP1
        ov[gy - 1, gx - 1:gx + 25] = PIP3; ov[gy - 1:gy + 25, gx - 1] = PIP2; ov[gy + 24, gx - 1:gx + 25] = PIP0; ov[gy - 1:gy + 25, gx + 24] = PIP0
        for y in range(gy, gy + 24):
            for x in range(gx, gx + 24): ov[y, x] = GLS1 if y > gy + 12 else GLS0
        for k in range(0, 40, 13):   # 斜めの照り
            for q in range(12):
                x, y = gx + 3 + k - q, gy + 2 + q
                if gx <= x < gx + 24 and gy <= y < gy + 24: ov[y, x] = GLS2
        ov[gy:gy + 24, gx + 11:gx + 13] = (70, 100, 116); ov[gy + 11:gy + 13, gx:gx + 24] = (70, 100, 116)   # 桟
        if rng.p(50):   # 割れ
            cx, cy = gx + rng.i(5, 18), gy + rng.i(4, 18)
            for a in range(6):
                ang = a * 1.05
                for r in range(1, rng.i(4, 8)):
                    x, y = int(round(cx + r * np.cos(ang))), int(round(cy + r * np.sin(ang)))
                    if gx <= x < gx + 24 and gy <= y < gy + 24: ov[y, x] = (214, 236, 240)
    if kind == -1 and rng.p(60):   # 縁の板の軽い汚れ（水垢の垂れ）
        drip(rng.i(6, 40), rng.pick([12, 24]), rng.i(6, 12))
    return t, ov
# ---- スペシャルダンジョン: 星船の格納庫（帯 7）・冬眠区画（帯 8）
GLY = dict(LET3); GLY.update(DIG3); GLY.update({'H': '101101111101101', 'P': '111101111100100', 'O': '111101101101111'})
def _rect(ov, x, y, w, h, c): ov[y:y + h, x:x + w] = c
def _text(ov, x0, y0, txt, c, scale=1, gap=1):
    """3x5 の字を scale 倍で ov へ"""
    for k, ch in enumerate(txt):
        g = GLY.get(ch)
        if not g: continue
        for i, b in enumerate(g):
            if b == '1':
                xx, yy_ = x0 + k * (3 * scale + gap * scale) + (i % 3) * scale, y0 + (i // 3) * scale
                ov[yy_:yy_ + scale, xx:xx + scale] = c
def _blob(rng, cx, cy, rx, ry):
    m = np.zeros((T, T), bool)
    for y in range(max(3, cy - ry - 1), min(T - 3, cy + ry + 2)):
        wob = rng.i(-1, 1)
        for x in range(max(3, cx - rx - 1), min(T - 3, cx + rx + 2)):
            dx, dy = (x - cx - wob) / max(1, rx), (y - cy) / max(1, ry)
            if dx * dx + dy * dy <= 1.0: m[y, x] = True
    return m
_HANGAR = None
def _hangar_base():
    """格納庫の板の骨組み（全変種で同じ・48px で繰り返す）。平らな頂点が上下の六角（幅 48・高さ 32・行間 24）。
    返り値: 明るさの段 t・目地 seam・鋲の位置"""
    global _HANGAR
    if _HANGAR is None:
        N2 = 2 * T; ys, xs = np.mgrid[0:N2, 0:N2]; px, py = xs - T // 2 + .5, ys - T // 2 + .5     # 周りも含めた 96x96 で調べて中央 48x48 を切り出す
        best = np.full((N2, N2), 9e9); cell = np.zeros((N2, N2), np.int16); n = 0
        for k in range(-4, 6):
            cy = 12 + 24 * k
            for j in range(-3, 4):
                cx = (24 if k % 2 == 0 else 0) + 48 * j
                dx, dy = np.abs(px - cx), np.abs(py - cy)
                d = np.maximum(dx / 24, dy / 16 + .5 * dx / 24); n += 1; m = d < best
                best = np.where(m, d, best); cell = np.where(m, n, cell)
        sm = (cell != np.roll(cell, -1, axis=1)) | (cell != np.roll(cell, -1, axis=0))
        sl_ = slice(T // 2, T // 2 + T); seam = sm[sl_, sl_]; best = best[sl_, sl_]
        t = np.full((T, T), 2, np.int8)
        inside = best < .80
        er = inside & np.roll(inside, 1, 0) & np.roll(inside, -1, 0) & np.roll(inside, 1, 1) & np.roll(inside, -1, 1)
        ring = inside & ~er
        t[inside] = 3                                                    # 板の面（一段高い）
        lit_up = ~np.roll(inside, 1, 0) | ~np.roll(inside, 1, 1)
        t[ring] = 1; t[ring & lit_up] = 4                                # 面の縁: 左上が明るく右下が暗い
        sl = (np.roll(seam, 1, axis=1) | np.roll(seam, 1, axis=0)) & ~seam
        sd = (np.roll(seam, -1, axis=1) | np.roll(seam, -1, axis=0)) & ~seam & ~sl
        t[sd] = np.minimum(t[sd], 1); t[sl] = 3                          # 目地の左上は 1 段明るく、右下は暗く
        t[seam] = 0
        riv = [(8, 7), (40, 7), (8, 17), (40, 17), (16, 31), (32, 31), (16, 41), (32, 41)]
        for (x, y) in riv: t[y, x] = 5; t[y + 1, x] = 0
        _HANGAR = (t, seam, riv)
    return _HANGAR
def mat_hangar(rng, variant):
    """星船の格納庫（暗いガンメタルの大きな六角板）。六角の目地・面・鋲は全変種で同じ（隣と切れ目が出ない）。変種の物は端の 3px に出さない。
    variant: 0 きれいな六角板・1 発光の継ぎ目と回路・2 配線の束と導管・3 通気格子と鋲・4 番号札（H-3 等）・5 黄黒の警告縞・6 表示灯の盤・7 丸い覗き窓（星空）。-1 は縁の板
    素の壁 8 変種のうち 0〜3 がよく出て、4〜7 はまれ"""
    t0, seam, riv = _hangar_base(); t = t0.copy(); ov = np.full((T, T, 3), -1, np.int16)
    kind = variant % 8 if variant >= 0 else -1
    ys, xs = np.mgrid[0:T, 0:T]; inner = (xs >= 3) & (xs <= 44) & (ys >= 3) & (ys <= 44)
    TD, TG = (10, 44, 58), (22, 90, 100)
    # 面の傷（短い横の擦り傷。全変種に少し）
    for _ in range(rng.i(5, 9)):
        x, y = rng.i(4, 38), rng.i(5, 43); L = rng.i(3, 7)
        for q in range(L):
            if t[y, x + q] == 3 and not seam[y, x + q]: t[y, x + q] = 2 if q % 3 else 4
    # 煤けた汚れ（暗い面）
    for _ in range(rng.i(0, 2)):
        m = _blob(rng, rng.i(10, 38), rng.i(8, 40), rng.i(4, 7), rng.i(2, 4)); m &= (t == 3); t[m] = 2
    if kind == 1:      # 継ぎ目に走る発光（8px の区間ごとに点・消）と、回路の筋
        blk = rng.r.rand(6, 6) < .88; pur = rng.r.rand(6, 6) < .2
        g = seam & inner & blk[ys // 8, xs // 8]
        for (y, x) in np.argwhere(g):
            if pur[y // 8, x // 8]: ov[y, x] = P2 if (x + y) % 5 else (196, 176, 255)
            else: ov[y, x] = C1 if (x + y) % 6 else C2
        halo = np.zeros((T, T), bool)
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)): halo |= np.roll(np.roll(g, dy, 0), dx, 1)
        halo &= ~seam & inner
        for (y, x) in np.argwhere(halo):
            k = pur[y // 8, x // 8]; ov[y, x] = (52, 36, 110) if k else (14, 74, 90)
        for _ in range(rng.i(2, 3)):
            x, y = rng.i(8, 38), rng.i(7, 41); col = C1 if rng.p(75) else P2; hor = rng.p(50)
            for seg in range(rng.i(3, 5)):
                L = rng.i(4, 9); sgn = rng.pick([-1, 1])
                for q in range(L):
                    nx, ny = (x + sgn * q, y) if hor else (x, y + sgn * q)
                    if 4 <= nx <= 43 and 5 <= ny <= 43 and t[ny, nx] != 0:
                        ov[ny, nx] = col if q % 5 else (C2 if col == C1 else (196, 176, 255))
                        if ny + 1 < T and ov[ny + 1, nx, 0] < 0: ov[ny + 1, nx] = TD if col == C1 else (30, 20, 70)
                x, y = (x + sgn * (L - 1), y) if hor else (x, y + sgn * (L - 1)); x = int(np.clip(x, 5, 42)); y = int(np.clip(y, 6, 42)); hor = not hor
            _rect(ov, x - 1, y - 1, 3, 3, C2 if col == C1 else (196, 176, 255)); ov[y, x] = (240, 255, 250)
    elif kind == 2:    # 配線の束（4 本・途中で段差・留め金）と縦の導管
        y0 = rng.pick([7, 10, 13]); dy = rng.pick([-3, 3]) if y0 in (10,) else (3 if y0 == 7 else -3)
        xb = rng.i(16, 28); WC = [(74, 90, 150), (140, 76, 170), (44, 170, 178), (186, 142, 64)]
        for i in range(4):
            c = WC[i]; ca = tuple(min(255, int(v * 1.3)) for v in c)
            for x in range(8, 40):
                y = y0 + i + (dy if x > xb + i else 0)
                ov[y, x] = ca if x % 7 == i else c
            for y in range(min(y0 + i, y0 + i + dy), max(y0 + i, y0 + i + dy) + 1): ov[y, xb + i] = c
        for xc in (12, 22 if xb > 20 else 34, 36):
            for y in range(y0 - 1, y0 + 4 + abs(dy) + 1):
                ov[y, xc:xc + 2] = (120, 128, 160); ov[y, xc + 2] = (24, 28, 46)
        for xs_ in (5, 40):   # 端の接続箱
            _rect(ov, xs_, y0 - 1, 4, 6, (52, 58, 84)); ov[y0 - 1, xs_:xs_ + 4] = (130, 138, 170); ov[y0 + 4, xs_:xs_ + 4] = (14, 16, 30)
        px = rng.pick([9, 14, 30, 36])   # 縦の導管（下の板へ）
        for y in range(24, 43):
            ov[y, px:px + 5] = [(150, 160, 196), (104, 112, 150), (70, 78, 112), (44, 50, 78), (24, 28, 48)]
        for yb in (24, 41): _rect(ov, px - 1, yb, 7, 3, (92, 100, 134)); ov[yb, px - 1:px + 6] = (160, 168, 204); ov[yb + 2, px - 1:px + 6] = (18, 20, 36)
        ov[32, px + 1] = C2; ov[33, px + 1] = C1
    elif kind == 3:    # 通気格子と鋲
        x0, y0, w, h = rng.pick([12, 14, 16]), 6, 22, 14
        _rect(ov, x0, y0, w, h, (6, 8, 18)); ov[y0, x0:x0 + w] = (120, 128, 164); ov[y0:y0 + h, x0] = (100, 108, 144)
        ov[y0 + h - 1, x0:x0 + w] = (14, 16, 30); ov[y0:y0 + h, x0 + w - 1] = (24, 28, 46)
        for k in range(2, h - 2, 3):
            ov[y0 + k, x0 + 2:x0 + w - 2] = (74, 82, 118); ov[y0 + k + 1, x0 + 2:x0 + w - 2] = (24, 28, 46)
        for xx in (x0 + 2, x0 + w - 3):
            for yy_ in (y0 + 2, y0 + h - 3): ov[yy_, xx] = (196, 204, 232); ov[yy_ + 1, xx] = (14, 16, 30)
        ov[y0 + 5, x0 + 4:x0 + w - 4] = (20, 64, 76) if rng.p(50) else ov[y0 + 5, x0 + 4:x0 + w - 4]
        ov[y0 + 3, x0 + w + 3] = C1; ov[y0 + 4, x0 + w + 3] = TD
        for k in range(3):   # 下の板の鋲の列
            xx = rng.i(8, 12) + k * 5
            if rng.p(80): ov[34, xx] = (170, 178, 210); ov[35, xx] = (10, 12, 24)
        for k in range(4): ov[38, 28 + k * 4] = (170, 178, 210); ov[39, 28 + k * 4] = (10, 12, 24)
    elif kind == 4:    # 格納庫の番号札: 暗い札・発光の字
        txt = rng.pick(['H-3', 'H-7', 'H-2', 'H-5']); x0, y0, w, h = 10, 6, 28, 14
        _rect(ov, x0, y0, w, h, (8, 12, 26)); ov[y0, x0:x0 + w] = (140, 148, 182); ov[y0:y0 + h, x0] = (112, 120, 156)
        ov[y0 + h - 1, x0:x0 + w] = (14, 16, 30); ov[y0:y0 + h, x0 + w - 1] = (24, 28, 46)
        _text(ov, x0 + 5, y0 + 2, txt, TG, 2); _text(ov, x0 + 4, y0 + 2, txt, C1, 2)
        for k in range(3): ov[y0 + 3 + k * 3, x0 + 2] = (232, 190, 40); ov[y0 + 3 + k * 3, x0 + w - 3] = (232, 190, 40)
        for xx in (x0 + 2, x0 + w - 3): ov[y0 + h - 3, xx] = (170, 178, 210)
    elif kind == 5:    # 警告縞の板（黄と黒の 45 度の縞）
        x0, y0, w, h = 5, 7, 38, 12
        for y in range(y0, y0 + h):
            for x in range(x0, x0 + w):
                yel = ((x - y) // 4) % 2 == 0
                c = (236, 194, 44) if yel else (24, 22, 30)
                if y == y0: c = (255, 232, 120) if yel else (60, 58, 70)
                elif y == y0 + h - 1: c = (150, 110, 24) if yel else (8, 8, 14)
                if x == x0 or x == x0 + w - 1: c = (14, 14, 22)
                ov[y, x] = c
        for _ in range(rng.i(8, 14)):   # はげ・擦れ
            x, y = rng.i(x0 + 1, x0 + w - 2), rng.i(y0 + 1, y0 + h - 2)
            ov[y, x] = (96, 78, 36) if ov[y, x, 0] > 100 else (44, 42, 56)
        for xx in (x0 + 2, x0 + w - 3): ov[y0 + h + 1, xx] = (170, 178, 210); ov[y0 + h + 2, xx] = (10, 12, 24)
    elif kind == 6:    # 表示灯の盤: 緑・橙・赤の灯
        x0, y0, w, h = 8, 6, 32, 15
        _rect(ov, x0, y0, w, h, (14, 18, 34)); ov[y0, x0:x0 + w] = (130, 138, 172); ov[y0:y0 + h, x0] = (104, 112, 148)
        ov[y0 + h - 1, x0:x0 + w] = (8, 10, 20); ov[y0:y0 + h, x0 + w - 1] = (24, 28, 46)
        ON = [((110, 250, 160), (24, 70, 50)), ((250, 170, 60), (84, 52, 22)), ((255, 90, 80), (84, 28, 30))]
        for r_, yy_ in enumerate((y0 + 3, y0 + 7)):
            for i in range(6):
                on, off = ON[rng.pick([0, 0, 1, 2]) if r_ == 0 else rng.pick([0, 1, 0, 1, 2])]
                c = on if rng.p(65) else off
                xx = x0 + 3 + i * 5; _rect(ov, xx, yy_, 3, 3, c)
                if c is on: ov[yy_, xx] = tuple(min(255, v + 40) for v in c)
        for i in range(8):   # 下の表示（棒の高さ）
            hh = rng.i(1, 4); xx = x0 + 3 + i * 3
            for q in range(hh): ov[y0 + h - 3 - q, xx:xx + 2] = C1 if q < hh - 1 else C2
    elif kind == 7:    # 丸い覗き窓: 外の星空・遠い惑星・小さな光点
        cx, cy, R = rng.i(20, 28), 22, 11
        stars = [(rng.i(-6, 6), rng.i(-6, 6), rng.pick([(240, 244, 255), (150, 200, 255), P2, (255, 230, 170)])) for _ in range(rng.i(9, 14))]
        for y in range(cy - R, cy + R + 1):
            for x in range(cx - R, cx + R + 1):
                d2 = (x - cx) ** 2 + (y - cy) ** 2
                if d2 > R * R + R // 2: continue
                dxy = (x - cx) + (y - cy)
                if d2 > 9 * 9 + 4: ov[y, x] = (24, 26, 40)
                elif d2 > 8 * 8 + 3: ov[y, x] = (170, 178, 210) if dxy < 0 else (72, 78, 108)
                elif d2 > 7 * 7 + 2: ov[y, x] = (12, 14, 26)
                else: ov[y, x] = (4, 6, 22) if (x + y) % 9 else (8, 12, 40)
        for dx, dy, c in stars:
            if dx * dx + dy * dy <= 40: ov[cy + dy, cx + dx] = c
        px_, py_ = cx + 4, cy + 4
        for y in range(py_ - 4, py_ + 5):
            for x in range(px_ - 4, px_ + 5):
                if (x - px_) ** 2 + (y - py_) ** 2 <= 14 and (x - cx) ** 2 + (y - cy) ** 2 <= 7 * 7 + 1:
                    ov[y, x] = (96, 130, 220) if (x - px_) + (y - py_) < -2 else (34, 56, 130) if (x - px_) + (y - py_) < 2 else (16, 26, 70)
        for k in range(5): ov[cy - 6 + k, cx - 4 - k + 1] = (80, 100, 170) if k else (150, 170, 230)    # ガラスの照り
        ov[cy + 1, cx - 2] = C2; ov[cy - 3, cx + 2] = (255, 160, 90)
        for k in range(4):
            a = k * 1.5708 + .785; ov[int(round(cy + 9.4 * np.sin(a))), int(round(cx + 9.4 * np.cos(a)))] = (232, 190, 40)
    return t, ov
# ---- 冬眠区画（帯 8）: 霜の付いた白い壁・カプセルの窓・冷却管
_CRYO = None
def _cryo_base():
    """冬眠区画の壁の骨組み（全変種で同じ・48px で繰り返す）: 横 24px・縦 16px の化粧板（行ごとに継ぎ目がずれる）と、継ぎ目・隅に溜まる霜"""
    global _CRYO
    if _CRYO is None:
        t = np.full((T, T), 4, np.int8); seam = np.zeros((T, T), bool)
        raw = np.random.RandomState(8008).rand(T, T)
        sm = sum(np.roll(np.roll(raw, dy, 0), dx, 1) for dy in (-1, 0, 1) for dx in (-1, 0, 1)) / 9
        noise = (np.argsort(np.argsort(sm.ravel())).reshape(T, T) + .5) / (T * T)      # 3x3 でならした乱数の順位（霜が塊になる・周期 48px）
        for r, off in enumerate((11, 19, 3)):
            y0 = r * 16
            seam[y0 + 15, :] = True
            for x in (off, off + 24): seam[y0:y0 + 15, x % 48] = True
        sl = (np.roll(seam, 1, axis=1) | np.roll(seam, 1, axis=0)) & ~seam
        sd = (np.roll(seam, -1, axis=1) | np.roll(seam, -1, axis=0)) & ~seam & ~sl
        t[sd] = 3; t[sl] = 5; t[seam] = 2
        t[(raw > .985) & ~seam] = 5; t[(raw < .015) & ~seam] = 3
        # 霜: 継ぎ目からの距離（周期の中で）と、継ぎ目の込み具合（隅）
        dk = np.full((T, T), 9, np.int8); cur = seam.copy(); dk[seam] = 0
        for k in range(1, 6):
            nxt = cur | np.roll(cur, 1, 0) | np.roll(cur, -1, 0) | np.roll(cur, 1, 1) | np.roll(cur, -1, 1)
            dk[nxt & ~cur] = k; cur = nxt
        dens = np.zeros((T, T))
        for dy in range(-4, 5):
            for dx in range(-4, 5): dens += np.roll(np.roll(seam, dy, 0), dx, 1)
        pr = np.clip(dens / 81 * 4.2 - .1 * dk + .08, 0, 1)
        frost = (noise < pr) & (dk >= 1) & (dk <= 5)
        _CRYO = (t, seam, frost, dk, noise)
    return _CRYO
FR0, FR1, FR2, FR3 = (255, 255, 255), (232, 247, 252), (190, 224, 240), (140, 186, 212)   # 霜（白・明・中・影）
def mat_cryo(rng, variant):
    """冬眠区画の壁。横 24px・縦 16px の白い化粧板（行ごとに継ぎ目がずれる）と、継ぎ目・隅に溜まる霜（骨組みは全変種で同じ）。
    variant: 0 霜の付いた白い板（縁と隅に霜）・1 氷の結晶が張り付いた板（枝状の霜）・2 冷却管の束・3 状態灯の小さな盤・4 カプセルの窓（眠る人影）・5 大きな霜の割れ目・6 札（C-07 等）・7 氷で塞がれた点検口。-1 は縁の板
    素の壁 8 変種のうち 0〜3 がよく出て、4〜7 はまれ"""
    t0, seam, frost, dk, noise = _cryo_base(); t = t0.copy(); ov = np.full((T, T, 3), -1, np.int16)
    kind = variant % 8 if variant >= 0 else -1
    for (y0, x0, x1) in ((0, 11, 35), (16, 19, 43), (32, 3, 27)):   # 端に触れない板だけ、変種ごとに明るさを変える
        tone = rng.pick([4, 4, 4, 5, 5, 4]); blk = np.zeros((T, T), bool); blk[y0 + 1:y0 + 15, x0 + 2:x1 - 1] = True
        t[blk & (t0 == 4)] = tone
    for (y, x) in np.argwhere(frost):
        ov[y, x] = FR0 if dk[y, x] <= 3 and noise[y, x] < .3 else FR1
    def line(x0, y0, x1, y1, c, margin=3):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1):
            x = x0 + (x1 - x0) * i // n; y = y0 + (y1 - y0) * i // n
            if margin <= x < T - margin and margin <= y < T - margin: ov[y, x] = c
    def dendrite(cx, cy, L):
        """8 本の腕の雪の結晶（軸の腕は長く枝が付き、斜めの腕は短い）"""
        for (dx, dy) in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (-1, 1), (1, -1), (-1, -1)):
            diag = dx * dy != 0; l = max(2, L * 2 // 3) if diag else L
            for q in range(1, l + 1):
                x, y = cx + dx * q, cy + dy * q
                if 3 <= x < T - 3 and 3 <= y < T - 3: ov[y, x] = (252, 254, 255) if q == l else (120, 172, 208) if q % 2 == 0 else (176, 214, 236)
                if not diag and q in (l // 2 + 1, l - 1) and q > 1:
                    for s_ in (-1, 1):
                        bx, by = (x + dx, y + s_) if dy == 0 else (x + s_, y + dy)
                        if 3 <= bx < T - 3 and 3 <= by < T - 3: ov[by, bx] = (150, 196, 224)
        ov[cy, cx] = (252, 254, 255); ov[cy + 1, cx] = (96, 148, 190)
    def pipe(y0, x0, x1, blue):
        PW = [(236, 248, 252), (186, 214, 230), (120, 160, 190), (66, 100, 134)]
        PB = [(150, 214, 255), (90, 160, 228), (52, 100, 180), (28, 56, 112)]
        P_ = PB if blue else PW
        for i, c in enumerate(P_): ov[y0 + i, x0:x1] = c
        ov[y0 + 4, x0 + 1:x1 + 1] = (20, 44, 70)
        for fx in (x0, x1 - 3): ov[y0 - 1:y0 + 5, fx:fx + 3] = (96, 138, 170); ov[y0 - 1:y0 + 5, fx] = (206, 232, 244); ov[y0 + 4, fx:fx + 3] = (24, 50, 76)
        for jx in range(x0 + 10, x1 - 6, 12):   # 継ぎ手
            ov[y0 - 1:y0 + 5, jx:jx + 3] = (210, 232, 244); ov[y0 - 1:y0 + 5, jx + 2] = (80, 120, 156)
    def board(x0, y0, w, h, face, hi, lo):
        _rect(ov, x0, y0, w, h, face); ov[y0, x0:x0 + w] = hi; ov[y0:y0 + h, x0] = hi; ov[y0 + h - 1, x0:x0 + w] = lo; ov[y0:y0 + h, x0 + w - 1] = lo
    if kind == 0:      # 縁と隅に溜まった霜: 隅に結晶の塊
        for _ in range(rng.i(2, 3)):
            cx, cy = rng.pick([11, 35, 23, 19, 43]) , rng.pick([15, 31, 47])
            if 4 <= cx <= 43 and 4 <= cy <= 43: dendrite(cx, cy, rng.i(4, 5))
        for _ in range(rng.i(6, 10)):
            x, y = rng.i(4, 43), rng.i(4, 43)
            if not seam[y, x]: ov[y, x] = FR0; ov[y, x + 1] = FR1
    elif kind == 1:    # 氷の結晶が張り付いた板: 枝状の霜 2〜3 つ
        for (cx, cy, L) in [(rng.i(11, 19), rng.i(11, 20), rng.i(7, 9)), (rng.i(30, 37), rng.i(26, 36), rng.i(6, 8)), (rng.i(10, 38), rng.i(36, 40), rng.i(3, 4))][:rng.i(2, 3)]:
            dendrite(cx, cy, L)
        for _ in range(rng.i(5, 9)):
            x, y = rng.i(4, 43), rng.i(4, 43); ov[y, x] = FR1
    elif kind == 2:    # 冷却管の束
        ya = rng.pick([8, 9]); pipe(ya, 4, 44, False); pipe(ya + 7, 4, 44, True)
        yb = rng.pick([26, 27, 28]); pipe(yb, 4, 44, True); pipe(yb + 7, 4, 44, False)
        for y in range(ya + 11, yb): ov[y, 14:17] = (186, 214, 230) if y % 5 else (96, 138, 170); ov[y, 14] = (236, 248, 252)
        for (px_, py_) in ((rng.i(9, 36), ya + 12), (rng.i(9, 36), yb + 12), (rng.i(9, 36), ya + 5)):   # 結露
            if py_ < 44:
                ov[py_, px_] = (120, 190, 240); ov[py_ + 1, px_] = (214, 240, 252)
        for _ in range(rng.i(3, 5)):
            x = rng.i(8, 40); ov[ya - 2, x:x + 3] = FR0; ov[yb - 2, x + 1:x + 4] = FR1
    elif kind == 3:    # 状態灯の小さな盤
        x0, y0, w, h = rng.pick([13, 14]), 6, 22, 14
        board(x0, y0, w, h, (60, 98, 130), (222, 240, 248), (22, 44, 72))
        _rect(ov, x0 + 3, y0 + 3, 11, 6, (8, 22, 40)); ov[y0 + 3, x0 + 3:x0 + 14] = (30, 70, 96)
        _text(ov, x0 + 4, y0 + 4, '-18', (150, 230, 255))
        for i, c in enumerate([(90, 190, 255), (120, 250, 170), (50, 100, 150)]):
            ov[y0 + 4, x0 + 16 + i * 2] = c; ov[y0 + 5, x0 + 16 + i * 2] = c
        for i in range(5): ov[y0 + 11, x0 + 3 + i * 3: x0 + 5 + i * 3] = (90, 190, 255) if i < 3 else (40, 80, 120)
        for xx in (x0 + 1, x0 + w - 2): ov[y0 + 1, xx] = (240, 250, 255)
        ov[y0 + h, x0 + 2:x0 + w + 1] = (92, 134, 166); ov[y0 - 1, x0:x0 + w] = FR1
        dendrite(x0 + w + 4, y0 + h + 6, 3)
        for k in range(4): ov[24 + k * 5, rng.i(6, 12)] = FR1
    elif kind == 4:    # カプセルの窓: 角丸の窓・霜・眠る人影
        x0, y0, w, h = 12, 4, 24, 36; rr = 9
        def inrr(x, y, a):
            xa, ya_ = x - x0, y - y0
            cx_ = min(max(xa, rr - a), w - 1 - (rr - a)); cy_ = min(max(ya_, rr - a), h - 1 - (rr - a))
            return (xa - cx_) ** 2 + (ya_ - cy_) ** 2 <= (rr - a) ** 2 + (rr - a) // 2 and 0 <= xa < w and 0 <= ya_ < h
        for y in range(y0, y0 + h):
            for x in range(x0, x0 + w):
                if inrr(x, y, 0):
                    ov[y, x] = (24, 48, 78)                                                            # 外の縁取り
                    if inrr(x, y, 1): ov[y, x] = (176, 208, 226) if x + y < x0 + y0 + 16 else (92, 130, 162)    # 枠
                    if inrr(x, y, 2): ov[y, x] = (96, 134, 166) if x + y < x0 + y0 + 16 else (56, 90, 126)
                    if inrr(x, y, 3):
                        gy = (y - y0) / h; ov[y, x] = (30, 88, 130) if gy < .5 else (22, 70, 108)       # ガラス（青緑）
        gx, gy0 = x0 + w // 2, y0 + 11   # 眠る人影（頭・肩・胴・脚）
        for y in range(y0 + 5, y0 + h - 5):
            for x in range(x0 + 4, x0 + w - 4):
                rel = y - gy0; hw = 0
                if -6 <= rel <= 0: hw = int(round((3.4 ** 2 - (rel + 3) ** 2) ** .5)) if abs(rel + 3) <= 3.4 else 0   # 頭
                elif 2 <= rel <= 5: hw = 5 + (rel - 2) // 2
                elif 6 <= rel <= 19: hw = 5 - (rel - 6) // 7
                elif 20 <= rel <= 24: hw = 3
                if hw and abs(x - gx) <= hw and ov[y, x, 0] >= 0: ov[y, x] = (20, 56, 94) if x - gx < hw - 1 else (16, 46, 82)
        for k in range(5): ov[y0 + 6 + k, x0 + 5 + k] = (140, 190, 220) if k < 3 else (80, 130, 170)   # ガラスの照り
        for _ in range(26):   # ガラスの縁の霜（縁ほど濃く）
            a = rng.i(0, 3 * 38); x, y = rng.i(x0 + 3, x0 + w - 4), rng.i(y0 + 3, y0 + h - 4)
            if inrr(x, y, 3) and not inrr(x, y, 6): ov[y, x] = FR1 if rng.p(50) else FR2
        for (fx, fy) in ((x0 + 4, y0 + h - 5), (x0 + w - 5, y0 + h - 5), (x0 + 4, y0 + 5), (x0 + w - 5, y0 + 5)):
            for k in range(4):
                for s in range(4 - k):
                    xx, yy_ = fx + (s if fx < gx else -s), fy + (k if fy < gy0 + 6 else -k)
                    if inrr(xx, yy_, 3): ov[yy_, xx] = FR0 if (s + k) < 2 else FR1
        ov[y0 + h + 1, gx - 2:gx + 3] = (90, 190, 255); ov[y0 + h + 2, gx - 2:gx + 3] = (30, 70, 110)
    elif kind == 5:    # 大きな霜の割れ目: 斜めに走る裂け目と、節の霜の花
        x, y = rng.i(6, 12), 5; pts = []
        while y < 43 and x < 42:
            pts.append((x, y)); y += rng.i(2, 4); x += rng.pick([-1, 1, 2, 2, 3])
            x = max(5, min(x, 42))
        for (a, b) in zip(pts, pts[1:]):
            line(a[0], a[1], b[0], b[1], (30, 64, 100)); line(a[0] + 1, a[1], b[0] + 1, b[1], FR1)
        for (a, b) in pts[1:-1:2]: dendrite(a, b, rng.i(3, 5))
        for (a, b) in pts[::3]:
            for q in range(1, rng.i(4, 8)): line(a, b, a + q * rng.pick([-1, 1]), b + q, (30, 64, 100))
    elif kind == 6:    # 札: 冷たい青の札と暗い字
        txt = rng.pick(['C-07', 'C-12', 'C-03', 'C-18']); x0, y0, w, h = 6, 7, 36, 16
        board(x0, y0, w, h, (214, 236, 246), (255, 255, 255), (70, 110, 146))
        _text(ov, x0 + 3, y0 + 3, txt, (20, 56, 96), 2)
        for k in range(h - 2): ov[y0 + 1 + k, x0 + w - 3] = (60, 150, 230) if k % 3 else (214, 236, 246)
        ov[y0 + h, x0 + 3:x0 + w - 2] = (70, 110, 146)
        ov[y0 - 1, x0 + 2:x0 + 12] = FR0; ov[y0 + h - 1, x0 + w - 8:x0 + w - 1] = FR1
        dendrite(x0 + w - 4, y0 + h - 4, 2)
        for q in range(rng.i(5, 9)): ov[y0 + h + 1 + q % 3, x0 + 4 + q * 3 if x0 + 4 + q * 3 < 40 else 38] = FR2
    elif kind == 7:    # 氷で塞がれた点検口
        x0, y0, w, h = 11, 7, 26, 22
        board(x0, y0, w, h, (98, 134, 162), (214, 234, 246), (30, 56, 86))
        _rect(ov, x0 + 3, y0 + 3, w - 6, h - 6, (66, 100, 130)); ov[y0 + 3, x0 + 3:x0 + w - 3] = (120, 156, 182)
        for yy_ in (y0 + 5, y0 + h - 7): ov[yy_:yy_ + 3, x0 - 2:x0 + 1] = (40, 70, 100)       # 蝶番
        ov[y0 + 9:y0 + 14, x0 + w - 8:x0 + w - 4] = (210, 232, 244); ov[y0 + 10:y0 + 13, x0 + w - 7:x0 + w - 5] = (24, 50, 76)
        m = _blob(rng, x0 + w // 2, y0 + h - 6, 12, 7)   # 氷（下に溜まる）
        m2 = _blob(rng, x0 + w // 2 + 2, y0 + h - 2, 14, 5); m |= m2
        for (y, x) in np.argwhere(m):
            ov[y, x] = (150, 206, 236) if (x + y) % 5 else (186, 226, 246)
            if y == 0 or not m[y - 1, x]: ov[y, x] = FR0
            elif x == 0 or not m[y, x - 1]: ov[y, x] = FR1
            elif y + 1 < T and not m[y + 1, x]: ov[y, x] = (84, 138, 184)
        for k in range(3):   # つらら
            x = x0 + 3 + k * 8 + rng.i(0, 3); L = rng.i(3, 6)
            for q in range(L):
                yy_ = y0 + h + q
                if yy_ < 42: ov[yy_, x] = (190, 226, 244) if q < L - 1 else (110, 160, 200); ov[yy_, x + 1] = (120, 170, 206) if q < L - 2 else -1
        for a, b in ((x0 + w - 6, y0 + 4), (x0 + 5, y0 + 8)): dendrite(a, b, 2)
    if True:   # 薄い霜の粒（どの板にも少し）
        for _ in range(rng.i(4, 8)):
            x, y = rng.i(4, 43), rng.i(4, 43)
            if not seam[y, x] and ov[y, x, 0] < 0: ov[y, x] = FR0 if rng.p(60) else FR1
    return t, ov
# ---- スペシャルダンジョン後半: 結晶の書庫（帯 9）・落ちた軌道塔（帯 10）・核への回廊（帯 11）
def _dil(m, n=1):
    o = m.copy()
    for _ in range(n): o = o | np.roll(o, 1, 0) | np.roll(o, -1, 0) | np.roll(o, 1, 1) | np.roll(o, -1, 1)
    return o
def _shade(c, k): return tuple(int(max(0, min(255, v * k))) for v in c)
def _mix(a, b, k): return tuple(int(a[i] * (1 - k) + b[i] * k) for i in range(3))
# ---- 結晶の書庫（帯 9）: 青紫の石の壁に古い木の書架（高さ 16px の段が 3 つ・縦の柱・背表紙）と、食い込む青白い結晶
LWOOD = [(190, 138, 92), (144, 96, 66), (104, 68, 52), (58, 36, 42)]                       # 木: 明・中・暗・影
SPINE = [(150, 48, 74), (44, 112, 108), (190, 136, 64), (62, 76, 150), (112, 62, 138), (96, 108, 56), (164, 96, 58), (210, 196, 168)]
CR = {'w': (240, 252, 255), 'l': (168, 228, 255), 'm': (100, 156, 242), 'd': (64, 80, 190), 'k': (30, 30, 104), 'v': (178, 134, 246)}   # 結晶: 白・明・中・暗・縁・紫
_LIB = None
def _lib_base():
    """書架の骨組み（全変種で同じ・48px で繰り返す）: 段の板（y0〜y0+3・16px ごと）と縦の柱（x 45〜2）。背の壁は 3〜44 の間（変種の物はここだけ）"""
    global _LIB
    if _LIB is None:
        t = np.full((T, T), 2, np.int8); ov = np.full((T, T, 3), -1, np.int16)
        post = [LWOOD[0], LWOOD[1], LWOOD[1], LWOOD[1], LWOOD[2], LWOOD[3]]
        for i, x in enumerate((45, 46, 47, 0, 1, 2)): ov[:, x] = post[i]
        for y in range(T):
            if (y * 7) % 11 in (0, 1): ov[y, 46] = LWOOD[2]
            if (y * 5) % 13 == 3: ov[y, 0] = LWOOD[2]
            if (y * 3) % 17 == 5: ov[y, 45] = LWOOD[1]
        for b in range(3):
            y0 = b * 16
            t[y0 + 4:y0 + 6, 3:45] = 1; t[y0 + 6:y0 + 16, 3:45] = 2
            t[y0 + 6:y0 + 16, 3:5] = 1                                       # 柱の陰
            for dy, c in enumerate((LWOOD[0], LWOOD[1], LWOOD[1], LWOOD[3])): ov[y0 + dy, :] = c
            for x in (8, 24, 40): ov[y0 + 1, x] = (222, 188, 118)             # 真鍮の釘
            for x in (15, 33): ov[y0 + 2, x] = LWOOD[2]
        _LIB = (t, ov)
    return _LIB[0].copy(), _LIB[1].copy()
def _lib_spine(ov, x, w, yb, h, col, rng):
    hi, lo = _shade(col, 1.35), _shade(col, .6)
    for xi in range(w):
        c = hi if xi == 0 else (lo if xi == w - 1 and w > 2 else col)
        ov[yb - h + 1:yb + 1, x + xi] = c
    ov[yb - h + 1, x:x + w] = hi
    if h >= 7 and w >= 3:
        ly = yb - h + 3 + rng.i(0, 1)
        ov[ly, x + 1:x + w - 1] = (234, 214, 164); ov[ly + 1, x + 1:x + w - 1] = (150, 120, 84) if w > 3 else (234, 214, 164)
        ov[yb - 2, x:x + w] = (216, 178, 86)
    ov[yb, x:x + w] = _shade(col, .45)
def _lib_books(ov, rng, y0, x0=3, x1=45, dense=False):
    yb = y0 + 15; x = x0
    while x < x1 - 1:
        if not dense and rng.p(11): x += rng.i(2, 4); continue
        w = rng.i(2, 4); h = rng.i(8, 11) if dense else rng.i(6, 11)
        if x + w > x1: w = x1 - x
        if w < 2: break
        _lib_spine(ov, x, w, yb, h, rng.pick(SPINE), rng); x += w
def _crystal(ov, cm, cx, yb, h, hw, xlo=3, xhi=44, ylo=3):
    m = np.zeros((T, T), bool); tipx = {}
    for dx in range(-hw, hw + 1):
        x = cx + dx
        if not (xlo <= x <= xhi): continue
        frac = abs(dx) / (hw + .6); top = yb - int(round(h * (1 - frac ** 1.3)))
        for y in range(max(ylo, top), yb + 1): m[y, x] = True
    er = m & np.roll(m, 1, 0) & np.roll(m, -1, 0) & np.roll(m, 1, 1) & np.roll(m, -1, 1)
    ys_, xs_ = np.nonzero(m)
    for y, x in zip(ys_, xs_):
        rel = (x - cx) / (hw + .5)
        k = 'l' if rel < -.35 else 'w' if rel < .15 else 'm' if rel < .55 else 'd'
        if (yb - y) % max(5, h // 3) == 0 and y < yb - 2: k = {'l': 'm', 'w': 'l', 'm': 'd', 'd': 'd'}[k]
        if not er[y, x]: k = 'k' if (y < yb or True) else k
        if y == yb - h or (x == cx and y <= yb - h + 1): k = 'w'
        ov[y, x] = CR[k]
    cm |= m
def _crystal_glow(t, cm, ov=None):
    g = _dil(cm, 3) & ~cm
    t[g & (t < 3)] = 3
    g2 = _dil(cm, 1) & ~cm
    t[g2] = 4
def mat_library(rng, variant):
    """結晶の書庫（青紫の石の壁・古い木の書架・食い込む結晶）。書架の骨組み（段の板と縦の柱）は全変種で同じ（隣と切れ目が出ない）。変種の物は端の 3px に出さない。
    variant: 0 背表紙の書架（小さい結晶が 1 つ）・1 結晶の段（書架の 1 段が結晶で埋まる）・2 燭台と書架・3 本の山と結晶の欠片・4 結晶の群（大）・5 背表紙の段（金文字の背で満ちる）・6 巻物の棚・7 星図の板。-1 は縁の板
    素の壁 8 変種のうち 0〜3 がよく出て、4〜7 はまれ"""
    t, ov = _lib_base(); kind = variant % 8 if variant >= 0 else -1
    cm = np.zeros((T, T), bool)
    def bays(skip=()):
        for b in range(3):
            if b not in skip: _lib_books(ov, rng, b * 16)
    def dust(n):
        for _ in range(n):
            x, y = rng.i(5, 43), rng.i(7, 44)
            if ov[y, x, 0] >= 0 and ov[y, x, 0] < 120 and rng.p(60): ov[y, x] = (150, 140, 190)
    if kind in (-1, 0):
        b = rng.i(0, 2); bays()
        if kind == 0 or rng.p(50):
            cx = rng.i(10, 38); _crystal(ov, cm, cx, b * 16 + 15, rng.i(9, 12), rng.i(2, 3))
            if rng.p(60): _crystal(ov, cm, cx + rng.pick([-5, 5]), b * 16 + 15, rng.i(5, 8), 2)
    elif kind == 1:
        b = rng.i(0, 2); bays((b,)); y0 = b * 16
        for cx, h, hw in ((rng.i(8, 12), rng.i(7, 9), 2), (rng.i(15, 21), rng.i(10, 12), 3), (rng.i(25, 30), rng.i(6, 9), 2), (rng.i(34, 40), rng.i(8, 11), 3)):
            _crystal(ov, cm, cx, y0 + 15, h, hw)
    elif kind == 2:
        bays(); b = rng.i(0, 2); yb = b * 16 + 15; cx = rng.i(14, 34)
        ov[yb - 11:yb + 1, cx - 7:cx + 8] = -1; t[yb - 11:yb + 1, cx - 7:cx + 8] = 2
        for x in range(cx - 7, cx + 8): ov[yb, x] = LWOOD[2]   # 空いた棚
        for dx in (-1, 0, 1): ov[yb - 1, cx + dx] = (200, 160, 80)
        ov[yb - 2:yb - 8:-1, cx] = (222, 184, 96); ov[yb - 8, cx - 1:cx + 2] = (240, 204, 120); ov[yb - 9, cx - 1:cx + 2] = (160, 120, 60)
        ov[yb - 13:yb - 9, cx] = (250, 236, 200); ov[yb - 13, cx] = (255, 220, 120); ov[yb - 14, cx] = (255, 168, 60)
        ov[yb - 10, cx] = (255, 240, 220)
        for dy in range(-12, -6):
            for dx in (-3, -2, 2, 3):
                if (dx * dx + (dy + 9) ** 2) <= 10 and ov[yb + dy, cx + dx, 0] < 0: ov[yb + dy, cx + dx] = (92, 66, 92) if dx * dx + (dy + 9) ** 2 > 5 else (140, 100, 90)
        for dx in (-5, 5): _crystal(ov, cm, cx + dx, yb, rng.i(4, 5), 1)
    elif kind == 3:
        bays(); b = rng.i(0, 2); yb = b * 16 + 15
        x = rng.i(8, 12)   # 横積みの本の山
        for k in range(3):
            w = rng.i(12, 16); xx = x + rng.i(-1, 2); c = rng.pick(SPINE)
            ov[yb - 2 - k * 3:yb - k * 3 + 1, xx:xx + w] = _shade(c, .7); ov[yb - 2 - k * 3, xx:xx + w] = _shade(c, 1.3)
            ov[yb - 1 - k * 3, xx + 2:xx + w - 2] = (232, 214, 170)
        _crystal(ov, cm, x + 21, yb, 11, 3); _crystal(ov, cm, x + 27, yb, 7, 2)
        for _ in range(rng.i(3, 5)): ov[rng.i(6, 44), rng.i(4, 8)] = CR['l']
    elif kind == 4:
        for dx, h, hw in ((-12, 14, 3), (-5, 24, 5), (4, 31, 6), (12, 18, 4), (19, 10, 3), (-17, 8, 2)):
            _crystal(ov, cm, 24 + dx, 44, h, hw)
        for _ in range(7):
            x, y = rng.i(6, 42), rng.i(6, 40)
            if cm[y, x]: ov[y, x] = CR['v'] if rng.p(40) else CR['w']
    elif kind == 5:
        for b in range(3): _lib_books(ov, rng, b * 16, dense=True)
        for b in range(3):
            yb = b * 16 + 15
            for x in range(4, 44, 6): ov[yb - 6, x] = (240, 210, 120)
        for b in range(3):
            y0 = b * 16
            ov[y0 + 4:y0 + 16, 22] = LWOOD[0]; ov[y0 + 4:y0 + 16, 23] = LWOOD[1]; ov[y0 + 4:y0 + 16, 24] = LWOOD[3]    # 書架の仕切り板
    elif kind == 6:
        x0, y0, cw, ch = 4, 4, 8, 10
        for gy in range(4):
            for gx in range(5):
                cx0, cy0 = x0 + gx * cw, y0 + gy * ch
                ov[cy0:cy0 + ch, cx0:cx0 + cw] = LWOOD[3]; ov[cy0 + 1:cy0 + ch - 1, cx0 + 1:cx0 + cw - 1] = (34, 26, 52)
                ov[cy0, cx0:cx0 + cw] = LWOOD[1]; ov[cy0:cy0 + ch, cx0] = LWOOD[1]
                if rng.p(88):
                    ccx, ccy = cx0 + 4, cy0 + 5
                    for dy in range(-3, 4):
                        for dx in range(-3, 3):
                            d = dx * dx + dy * dy
                            if d <= 9: ov[ccy + dy, ccx + dx] = (240, 224, 180) if dx + dy < 0 else (196, 170, 128)
                            if d <= 2: ov[ccy + dy, ccx + dx] = (130, 100, 76)
                    ov[ccy, ccx] = (60, 40, 40); ov[ccy, ccx - 1] = (200, 60, 70) if rng.p(50) else (64, 112, 200)
        for gy in range(1, 4): ov[y0 + gy * ch, x0:x0 + 5 * cw] = LWOOD[0]
        _crystal(ov, cm, 41, 43, 9, 2, xhi=44)
    elif kind == 7:
        cx, cy, R = 24, 24, 15
        for y in range(cy - R, cy + R + 1):
            for x in range(cx - R, cx + R + 1):
                d2 = (x - cx) ** 2 + (y - cy) ** 2
                if d2 > R * R + 4: continue
                if d2 > 13 * 13 + 2: ov[y, x] = (226, 188, 108) if x + y < cx + cy else (136, 98, 52)
                elif d2 > 12 * 12: ov[y, x] = (60, 40, 40)
                else: ov[y, x] = (14, 18, 62) if (x * 3 + y * 5) % 11 else (24, 30, 92)
        for a in range(0, 360, 15):
            r0 = 10 if a % 45 else 9; ang = np.radians(a)
            for r in range(r0, 12): ov[int(round(cy + r * np.sin(ang))), int(round(cx + r * np.cos(ang)))] = (196, 160, 90)
        st = [(rng.i(-8, 8), rng.i(-8, 8)) for _ in range(9)]
        st = [(a, b) for a, b in st if a * a + b * b <= 64]
        for (a, b), (c, d) in zip(st, st[1:]):
            n = max(abs(c - a), abs(d - b), 1)
            for i in range(n + 1): ov[cy + b + (d - b) * i // n, cx + a + (c - a) * i // n] = (58, 96, 170)
        for a, b in st: ov[cy + b, cx + a] = CR['w']; ov[cy + b, cx + a + 1] = CR['l']
        ov[cy - 11, cx - 1:cx + 2] = (240, 204, 120); ov[cy + 11, cx - 1:cx + 2] = (240, 204, 120)
        ov[cy - 3:cy + 4, cx] = (110, 150, 230); ov[cy, cx - 3:cx + 4] = (110, 150, 230); ov[cy, cx] = CR['w']
        for x in (cx - 19, cx + 18): ov[cy - 3:cy + 4, x:x + 2] = LWOOD[1]
    if cm.any(): _crystal_glow(t, cm)
    dust(rng.i(6, 12))
    return t, ov
# ---- 落ちた軌道塔（帯 10）: 横倒しの塔の白灰のパネル（横 24・縦 24 の板が行ごとにずれる）・押し出しのリブ・リベット・居住区の窓
_TOWER = None
def _tower_base():
    """塔の外板の骨組み（全変種で同じ・48px で繰り返す）: 板の継ぎ目・リブの溝・リベット"""
    global _TOWER
    if _TOWER is None:
        t = np.full((T, T), 3, np.int8); seam = np.zeros((T, T), bool)
        for y in (23, 47): seam[y, :] = True
        for x in (1, 25): seam[0:23, x] = True
        for x in (13, 37): seam[24:47, x] = True
        sl = (np.roll(seam, 1, axis=1) | np.roll(seam, 1, axis=0)) & ~seam
        sd = (np.roll(seam, -1, axis=1) | np.roll(seam, -1, axis=0)) & ~seam & ~sl
        t[sd] = 2; t[sl] = 4; t[seam] = 0
        # リブ（押し出しの溝）: 板の中ほどに横 1 本。端の 2px は空ける
        for (y, xa, xb) in ((11, 3, 24), (11, 27, 48), (35, 15, 36), (35, 39, 48)):
            t[y, xa:xb] = 1; t[y + 1, xa:xb] = 4
        t[35, 0:3] = 1; t[36, 0:3] = 4                      # 行 1 の右の板の続き（x=39..47 と 0..11）
        t[35, 3:12] = 1; t[36, 3:12] = 4
        rv = [(x, y) for y in (3, 19) for x in (5, 13, 21, 29, 37, 45)] + [(x, y) for y in (27, 43) for x in (17, 25, 33, 41, 1, 9)]
        for (x, y) in rv: t[y, x] = 5; t[y, x + 1] = 4; t[y + 1, x] = 1; t[y + 1, x + 1] = 0 if x + 1 < T else 0
        _TOWER = (t, seam, rv)
    return _TOWER
def mat_tower(rng, variant):
    """落ちた軌道塔の外板（白灰のパネル）。板の継ぎ目・リブ・リベットは全変種で同じ（隣と切れ目が出ない）。変種の物は端の 3px に出さない。
    variant: 0 きれいな板（擦り傷）・1 煤と錆の筋と番号・2 ケーブルの束と点検箱・3 焦げと凹み・4 居住区の窓の列（暖色の灯）・5 警告の赤橙の縞・6 電光の盤・7 外れかけの板。-1 は縁の板
    素の壁 8 変種のうち 0〜3 がよく出て、4〜7 はまれ"""
    t0, seam, rv = _tower_base(); t = t0.copy(); ov = np.full((T, T, 3), -1, np.int16)
    kind = variant % 8 if variant >= 0 else -1
    ys, xs = np.mgrid[0:T, 0:T]
    for (ya, yb_, xa, xb) in ((2, 21, 3, 24), (26, 45, 15, 36)):   # 端に触れない板だけ、変種ごとに明るさを変える
        tone = rng.pick([3, 3, 3, 4, 2]); blk = np.zeros((T, T), bool); blk[ya:yb_, xa:xb] = True
        t[blk & (t0 == 3)] = tone
    for _ in range(rng.i(5, 9)):   # 擦り傷
        x, y = rng.i(4, 38), rng.i(5, 43); L = rng.i(3, 7)
        for q in range(L):
            if t[y, x + q] == 3 and not seam[y, x + q]: t[y, x + q] = 2 if q % 3 else 4
    if kind in (0, -1):
        for _ in range(rng.i(1, 2)):
            x, y = rng.i(6, 36), rng.i(5, 40)
            for q in range(rng.i(4, 8)): ov[y + q // 3, x + q] = (214, 218, 226) if q % 2 else (100, 106, 124)
    elif kind == 1:
        for (x, y) in rv:      # 錆と煤の垂れ
            if 4 <= x <= 42 and 4 <= y <= 40 and rng.p(60):
                L = rng.i(4, 12)
                for q in range(L):
                    if not seam[y + 2 + q, x]: ov[y + 2 + q, x] = (150, 106, 80) if q < L - 2 else (110, 82, 70)
                if x + 1 < 44: ov[y + 2, x + 1] = (180, 130, 96)
        txt = rng.pick(['T-114', 'S-07', 'A-31', 'K-208']); _text(ov, 6, 14, txt, (60, 66, 90), 1); _text(ov, 5, 14, txt, (232, 236, 244), 1)
    elif kind == 2:
        y0 = rng.pick([6, 7, 8]); xb = rng.i(16, 28); CC = [(212, 70, 64), (70, 110, 214), (232, 190, 64), (80, 190, 130)]
        for i in range(4):
            c = CC[i]; ca = _shade(c, 1.3)
            for x in range(6, 42):
                y = y0 + i + (3 if x > xb + i else 0); ov[y, x] = ca if x % 7 == i else c
            for y in range(y0 + i, y0 + i + 4): ov[y, xb + i] = c
        for xc in (10, 22, 36):
            for y in range(y0 - 1, y0 + 9): ov[y, xc:xc + 2] = (170, 176, 192); ov[y, xc + 2] = (60, 64, 84)
        x0, y1 = rng.pick([30, 32]), 28   # 点検箱
        _rect(ov, x0, y1, 11, 9, (200, 204, 214)); ov[y1, x0:x0 + 11] = (246, 248, 252); ov[y1 + 8, x0:x0 + 11] = (70, 74, 94); ov[y1:y1 + 9, x0 + 10] = (96, 102, 122)
        _rect(ov, x0 + 2, y1 + 2, 7, 4, (50, 56, 76)); ov[y1 + 3, x0 + 3] = (255, 150, 60); ov[y1 + 3, x0 + 5] = (110, 240, 150); ov[y1 + 3, x0 + 7] = (255, 150, 60)
        ov[y1 + 7, x0 + 4:x0 + 7] = (30, 32, 48)
    elif kind == 3:
        cx, cy = rng.i(16, 32), rng.i(14, 32)
        m = _blob(rng, cx, cy, rng.i(7, 10), rng.i(5, 8)); m &= ~seam
        for (y, x) in np.argwhere(m):
            d = (x - cx) ** 2 / 90 + (y - cy) ** 2 / 50
            ov[y, x] = (26, 24, 32) if d < .3 else (58, 54, 66) if d < .6 else (96, 92, 104) if (x + y) % 3 else (70, 66, 80)
        for a in range(5):
            ang = rng.i(0, 62) / 10; 
            for r in range(8, rng.i(11, 15)):
                x, y = int(round(cx + r * np.cos(ang))), int(round(cy + r * .75 * np.sin(ang)))
                if 4 <= x <= 43 and 4 <= y <= 43 and ov[y, x, 0] < 0 and not seam[y, x]: ov[y, x] = (236, 240, 246) if r % 3 else (60, 62, 76)
        for _ in range(rng.i(2, 3)):      # 剥がれた塗装の欠け
            x, y = rng.i(6, 38), rng.i(5, 40); _rect(ov, x, y, 3, 2, (112, 116, 132)); ov[y, x] = (240, 244, 250)
    elif kind == 4:
        xs_ = [5, 11, 17, 30, 36, 41]; y0, h = 6, 15
        for k, x0 in enumerate(xs_):
            _rect(ov, x0 - 1, y0 - 1, 6, h + 2, (50, 56, 76))
            ov[y0 - 1, x0 - 1:x0 + 5] = (240, 244, 250); ov[y0 - 1:y0 + h + 1, x0 - 1] = (200, 206, 218)
            on = rng.p(80); lit = [(255, 214, 120), (250, 170, 76), (236, 126, 56)] if on else [(40, 46, 66), (30, 34, 52), (24, 26, 40)]
            for y in range(y0, y0 + h):
                c = lit[0] if y - y0 < 4 else lit[1] if y - y0 < 10 else lit[2]; ov[y, x0:x0 + 4] = c
            if on:
                ov[y0:y0 + h, x0] = _shade(lit[0], .8); ov[y0, x0 + 1:x0 + 3] = (255, 244, 200)
                f = rng.i(0, 3)
                if f == 0: ov[y0 + 11:y0 + h, x0 + 1:x0 + 4] = (120, 62, 40); ov[y0 + 9:y0 + 11, x0 + 2] = (150, 80, 50)         # 家具
                elif f == 1: ov[y0 + 8:y0 + h, x0 + 1:x0 + 3] = (110, 56, 40); ov[y0 + 6:y0 + 8, x0 + 1:x0 + 3] = (132, 70, 46)   # 人影
            ov[y0 + h + 1, x0 - 2:x0 + 6] = (210, 214, 224); ov[y0 + h + 2, x0 - 2:x0 + 6] = (84, 88, 108)
        ov[y0 + h + 3, 3:45] = (150, 100, 56) if False else ov[y0 + h + 3, 3:45]
    elif kind == 5:
        x0, y0, w, h = 5, 7, 38, 13
        for y in range(y0, y0 + h):
            for x in range(x0, x0 + w):
                red = ((x - y) // 4) % 2 == 0; c = (236, 92, 52) if red else (232, 232, 236)
                if y == y0: c = (255, 150, 100) if red else (255, 255, 255)
                elif y == y0 + h - 1: c = (150, 44, 30) if red else (120, 122, 140)
                if x == x0 or x == x0 + w - 1: c = (40, 30, 40)
                ov[y, x] = c
        for _ in range(rng.i(8, 13)):
            x, y = rng.i(x0 + 1, x0 + w - 2), rng.i(y0 + 1, y0 + h - 2); ov[y, x] = (120, 54, 44) if ov[y, x, 0] > 200 else (150, 150, 164)
        for xx in (x0 + 2, x0 + w - 3): ov[y0 + h + 1, xx] = (236, 240, 246); ov[y0 + h + 2, xx] = (60, 64, 84)
        _rect(ov, 20, 28, 8, 8, (200, 56, 40)); ov[28, 20:28] = (255, 140, 100); ov[35, 20:28] = (110, 30, 30)
        ov[30:34, 23:25] = (255, 240, 230); ov[35 - 1, 23:25] = (255, 240, 230)
    elif kind == 6:
        x0, y0, w, h = 8, 6, 32, 20
        _rect(ov, x0, y0, w, h, (28, 32, 50)); ov[y0, x0:x0 + w] = (200, 206, 222); ov[y0:y0 + h, x0] = (170, 176, 196)
        ov[y0 + h - 1, x0:x0 + w] = (20, 22, 36); ov[y0:y0 + h, x0 + w - 1] = (50, 54, 76)
        for xx, yy_ in ((x0 + 5, y0 + 4), (x0 + w - 6, y0 + 4)):   # 端子
            _rect(ov, xx - 1, yy_ - 1, 3, 3, (232, 236, 244)); ov[yy_, xx] = (255, 250, 200)
        pts = [(x0 + 5, y0 + 4)]; x = x0 + 5
        while x < x0 + w - 6:
            x += rng.i(2, 4); pts.append((min(x, x0 + w - 6), y0 + 4 + rng.i(-1, 8)))
        pts.append((x0 + w - 6, y0 + 4))
        for (a, b), (c, d) in zip(pts, pts[1:]):
            n = max(abs(c - a), abs(d - b), 1)
            for i in range(n + 1):
                px, py = a + (c - a) * i // n, b + (d - b) * i // n
                for dx, dy in ((0, 1), (0, -1), (1, 0), (-1, 0)):
                    if ov[py + dy, px + dx, 0] < 40: ov[py + dy, px + dx] = (120, 100, 30)
                ov[py, px] = (255, 244, 130)
        for (a, b) in pts[1:-1:2]: ov[b, a] = (255, 255, 255)
        for k in range(6): ov[y0 + h - 5, x0 + 3 + k * 5:x0 + 6 + k * 5] = (255, 210, 70) if k % 2 == rng.i(0, 1) else (60, 52, 30)
        ov[y0 + h + 2, x0 + 2:x0 + w - 2] = (60, 64, 84)
    elif kind == 7:      # 外れかけの板: 上の 2 本のボルトで留まり、下が手前へ傾いて開く。後ろの暗い空洞にケーブルと火花
        x0, y0, x1, y1 = 6, 5, 43, 33
        _rect(ov, x0, y0, x1 - x0, y1 - y0, (12, 14, 24)); ov[y0, x0:x1] = (60, 64, 84)
        for k in range(4):
            c = [(212, 70, 64), (70, 110, 214), (232, 190, 64), (110, 118, 140)][k]; y = y0 + 3 + k * 5
            for x in range(x0 + 1, x0 + 14 + k * 2): ov[y + (1 if (x // 5) % 2 else 0), x] = c
        for yy in range(y0 + 1, y1 - 2):
            sh = (yy - y0) // 4; xa, xb = x0 + 8 + sh, x0 + 8 + 27 + sh // 2 - (yy - y0) // 9
            xb = min(xb, x1 - 1)
            for x in range(xa, xb):
                ov[yy, x] = (214, 218, 228) if (x + yy) % 19 else (180, 184, 198)
                if (yy - y0) % 11 == 6: ov[yy, x] = (150, 154, 172)
            ov[yy, xa] = (250, 252, 255); ov[yy, xb - 1] = (70, 72, 92); ov[yy, xb - 2] = (130, 134, 152)
            if yy < y1 - 3: ov[yy, min(xb, x1 - 1)] = (4, 4, 10) if xb < x1 else ov[yy, min(xb, x1 - 1)]
        ya = y1 - 3; ov[ya, x0 + 8 + 7:x0 + 8 + 27 + 3] = (60, 62, 80)
        for x in range(x0 + 8 + 8, min(x1, x0 + 8 + 27 + 3)): ov[ya + 1, x] = (6, 6, 14)
        for (x, y) in ((x0 + 10, y0 + 2), (x0 + 33, y0 + 2)): _rect(ov, x - 1, y - 1, 3, 3, (250, 252, 255)); ov[y + 1, x] = (60, 62, 80)
        for k in range(3): ov[y0 + 12 + k * 3, x0 + 3 + k] = (255, 220, 100) if k != 1 else (255, 255, 255)   # 火花
        ov[y1 - 1, x0 + 4:x0 + 7] = (255, 210, 90)
    return t, ov
# ---- 核への回廊（帯 11）: 濃い赤紫の肉質の壁（筋の束の丸い塊）と、シアンと金の発光の血管
_CORE = None
VC = [(40, 210, 222), (120, 244, 244), (40, 210, 222), (22, 150, 176)]      # シアンの血管の芯（脈の明滅）
VG = [(252, 202, 72), (255, 236, 150), (252, 202, 72), (184, 128, 44)]      # 金の血管の芯
def _core_base():
    """核の回廊の壁の骨組み（全変種で同じ・48px で繰り返す）: 肉の塊（周期の Voronoi）・粘膜の艶・シアンと金の太い血管（縁をまたいでもつながる）"""
    global _CORE
    if _CORE is None:
        rs = np.random.RandomState(1108); ys, xs = np.mgrid[0:T, 0:T]
        pts = [(16 * i + 8 + rs.randint(-4, 5), 16 * j + 8 + rs.randint(-4, 5) + (8 if i % 2 else 0)) for i in range(3) for j in range(3)]
        d1 = np.full((T, T), 9e9); d2 = np.full((T, T), 9e9); cell = np.zeros((T, T), int); dc = np.full((T, T), 9e9)
        for n, (px, py) in enumerate(pts):
            d = np.full((T, T), 9e9)
            for sx in (-T, 0, T):
                for sy in (-T, 0, T): d = np.minimum(d, np.hypot(xs - px - sx, ys - py - sy))
            m = d < d1; d2 = np.where(m, d1, np.minimum(d2, d)); d1 = np.where(m, d, d1); cell = np.where(m, n, cell)
        edge = d2 - d1
        t = np.full((T, T), 3, np.int8)
        t[edge < 3.2] = 2; t[edge < 1.6] = 1
        # 上左が明るい塊: セルの中心より左上にいる所を明るく
        lit = np.zeros((T, T), bool)
        for n, (px, py) in enumerate(pts):
            dx = (xs - px + T // 2) % T - T // 2; dy = (ys - py + T // 2) % T - T // 2
            lit |= (cell == n) & (edge > 3.2) & (dx + dy < -3) & (np.hypot(dx + 3, dy + 3) < 9)
        t[lit] = 4
        raw = np.random.RandomState(2208).rand(T, T)
        t[(raw > .985) & (t >= 3)] = 5; t[(raw < .02) & (t >= 2)] = 1
        ov = np.full((T, T, 3), -1, np.int16)
        va = np.array([14 + int(round(3.5 * np.sin(2 * np.pi * x / 48 + .6))) for x in range(T)])
        vb = np.array([31 + int(round(3 * np.sin(2 * np.pi * y / 48 + 2.0))) for y in range(T)])
        vm = np.zeros((T, T), bool)
        for x in range(T):
            yc = va[x]; vm[yc - 2:yc + 3, x] = True
        for y in range(T):
            xc = vb[y]; vm[y, xc - 2:xc + 3] = True
        # 光の染み出し（芯から 2〜3px・隣は 1 段）
        halo = _dil(vm, 2) & ~vm
        for (y, x) in np.argwhere(halo):
            k = 1 if (x + y) % 2 == 0 else 0
            base = RAMP[11][min(5, t[y, x] + 1)]
            glow = (60, 190, 200) if abs(y - va[x]) < abs(x - vb[y]) + 6 and abs(x - vb[y]) > 3 else (240, 190, 90)
            ov[y, x] = _mix(base, glow, .22 if k else .1)
        for x in range(T):
            yc = va[x]; c = VC[(x // 3) % 4]
            ov[yc - 2, x] = (52, 12, 56); ov[yc + 2, x] = (36, 8, 44); ov[yc - 1, x] = _shade(c, .55); ov[yc + 1, x] = _shade(c, .5); ov[yc, x] = c
        for y in range(T):
            xc = vb[y]; c = VG[(y // 3) % 4]
            ov[y, xc - 2] = (52, 12, 56); ov[y, xc + 2] = (36, 8, 44); ov[y, xc - 1] = _shade(c, .6); ov[y, xc + 1] = _shade(c, .5); ov[y, xc] = c
        _CORE = (t, ov, va, vb, edge)
    return _CORE[0].copy(), _CORE[1].copy(), _CORE[2], _CORE[3], _CORE[4]
def _vein(ov, rng, x, y, L, col, dirx=1, diry=0):
    """細い血管（1px の芯と 1px の暗い縁）。ランダムウォーク。端 4px には出さない"""
    for q in range(L):
        if not (4 <= x <= 43 and 4 <= y <= 43): break
        c = col[(q // 3) % 4]
        if ov[y, x, 0] < 0 or True: ov[y, x] = c
        if ov[y + 1, x, 0] < 0: ov[y + 1, x] = (46, 10, 50)
        r = rng.i(0, 5)
        if r == 0: dirx, diry = diry or 1, dirx
        elif r == 1: dirx, diry = -(diry or 1), -dirx
        x += dirx; y += diry
    return x, y
def _core_nodule(ov, cx, cy, r, c0, c1):
    for y in range(cy - r - 1, cy + r + 2):
        for x in range(cx - r - 1, cx + r + 2):
            d = (x - cx) ** 2 + (y - cy) ** 2
            if d <= (r + 1) ** 2: ov[y, x] = (44, 10, 48)
            if d <= r * r: ov[y, x] = c1 if (x - cx) + (y - cy) < -1 else c0
    ov[cy - r // 2, cx - r // 2] = (255, 255, 255)
def mat_core(rng, variant):
    """核への回廊の壁（濃い赤紫の肉と脈打つ血管）。肉の塊と太い血管（シアンの横・金の縦）は全変種で同じ（隣と切れ目が出ない）。変種の物は端の 3px に出さない。
    variant: 0 細い血管の枝・1 粘膜のひだ・2 小さな瘤・3 繊毛と粘液・4 大きな脈の節・5 目玉のような光る核・6 卵嚢・7 骨の棘。-1 は縁の板
    素の壁 8 変種のうち 0〜3 がよく出て、4〜7 はまれ"""
    t, ov, va, vb, edge = _core_base(); kind = variant % 8 if variant >= 0 else -1
    pk = [(30, 8, 30), (90, 28, 70), (160, 70, 120), (238, 150, 190), (255, 224, 240)]
    if kind in (0, -1):      # 太い血管から出る細い枝（先に明るい節）
        for _ in range(rng.i(4, 6)):
            x = rng.i(5, 42); d = rng.pick([-1, 1]); yb = va[x] + 3 * d; col = VC if rng.p(55) else VG
            ex, ey = _vein(ov, rng, x, yb, rng.i(10, 18), col, 0, d)
            if 4 <= ex <= 43 and 4 <= ey <= 43: _rect(ov, ex - 1, ey - 1, 2, 2, col[1]); ov[ey - 1, ex - 1] = (255, 255, 255)
        for _ in range(rng.i(2, 3)):
            y = rng.i(5, 42); d = rng.pick([-1, 1]); xb = vb[y] + 3 * d
            ex, ey = _vein(ov, rng, xb, y, rng.i(8, 14), VG if rng.p(60) else VC, d, 0)
    elif kind == 1:    # 粘膜のひだ: 暗い溝と、その下の艶の 2 段
        for _ in range(rng.i(3, 4)):
            x, y = rng.i(5, 26), rng.i(7, 41); L = rng.i(14, 20); bow = rng.pick([-1, 1])
            if abs(y - va[min(47, x + L // 2)]) < 7 or y > 42: continue
            for q in range(L):
                yy_ = y + int(round(bow * 3 * np.sin(np.pi * q / L)))
                if 4 <= x + q <= 43 and 4 <= yy_ <= 42:
                    ov[yy_, x + q] = (28, 4, 34); ov[yy_ + 1, x + q] = (60, 12, 56)
                    ov[yy_ + 2, x + q] = pk[3] if q % 5 else pk[4]; ov[yy_ + 3, x + q] = pk[2] if q % 2 else pk[1]
    elif kind == 2:
        for _ in range(rng.i(3, 5)):
            cx, cy = rng.i(7, 40), rng.i(7, 41)
            if abs(cy - va[cx]) < 6 or abs(cx - vb[cy]) < 6: continue
            _core_nodule(ov, cx, cy, rng.i(2, 4), (150, 52, 100), (216, 112, 160))
            ov[cy, cx] = (70, 224, 230) if rng.p(60) else (252, 206, 80)
    elif kind == 3:
        for _ in range(rng.i(4, 6)):     # 繊毛の房: 3 本が開く
            x, y = rng.i(8, 40), rng.i(8, 40)
            for sx in (-1, 0, 1):
                for q in range(rng.i(4, 7)):
                    px, py = x + sx * (q // 2 + 1) if q else x, y - q
                    if 4 <= px <= 43 and 4 <= py <= 43: ov[py, px] = pk[4] if q == 5 else pk[3] if q % 2 else pk[2]
            ov[y + 1, x - 1:x + 2] = (40, 8, 44)
        for _ in range(rng.i(2, 3)):       # 粘液の垂れ（2px の筋と丸い先）
            x, y = rng.i(8, 38), rng.i(5, 22)
            if abs(x - vb[y]) < 5: x += 7
            L = rng.i(8, 14)
            for q in range(L): ov[y + q, x] = (224, 150, 198) if q % 3 else (255, 220, 236); ov[y + q, x + 1] = (120, 44, 96)
            ov[y + L, x - 1:x + 3] = (255, 220, 236); ov[y + L + 1, x:x + 2] = (224, 150, 198); ov[y + L, x - 1] = (255, 255, 255)
    elif kind == 4:
        cx, cy = 24 + rng.i(-3, 3), 24
        for ang in range(0, 360, 45):
            a = np.radians(ang + rng.i(-8, 8)); col = VC if ang % 90 == 0 else VG
            x, y = float(cx), float(cy)
            for r in range(5, 17):
                px, py = int(round(cx + r * np.cos(a))), int(round(cy + r * np.sin(a)))
                if 4 <= px <= 43 and 4 <= py <= 43: ov[py, px] = col[(r // 3) % 4]; ov[py + 1, px] = (46, 10, 50) if ov[py + 1, px, 0] < 0 else ov[py + 1, px]
        for r, c in ((9, (60, 16, 62)), (8, (152, 52, 112)), (7, (210, 104, 156))): 
            for y in range(cy - r, cy + r + 1):
                for x in range(cx - r, cx + r + 1):
                    if (x - cx) ** 2 + (y - cy) ** 2 <= r * r: ov[y, x] = c
        for y in range(cy - 5, cy + 6):
            for x in range(cx - 5, cx + 6):
                d = (x - cx) ** 2 + (y - cy) ** 2
                if d <= 25: ov[y, x] = (252, 208, 84) if d > 12 else (130, 244, 246) if d > 4 else (255, 255, 255)
        ov[cy - 2, cx - 2] = (255, 255, 255)
    elif kind == 5:
        cx, cy, rx, ry = 24, 24, 17, 11
        for y in range(cy - ry - 2, cy + ry + 3):
            for x in range(cx - rx - 2, cx + rx + 3):
                d = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2
                if d <= 1.25: ov[y, x] = (36, 6, 38)
                if d <= 1.0: ov[y, x] = (250, 232, 232) if y < cy else (226, 196, 204)
                if d <= .92 and y > cy + 4: ov[y, x] = (196, 150, 164)
        for y in range(cy - ry, cy + ry + 1):
            for x in range(cx - rx, cx + rx + 1):
                d = (x - cx) ** 2 + (y - cy) ** 2
                if d <= 8 ** 2: ov[y, x] = (252, 206, 82) if d > 5 ** 2 else (70, 226, 232) if d > 3 ** 2 else (8, 8, 24)
        ov[cy - 3:cy + 4, cx] = (8, 8, 24); ov[cy - 2:cy + 3, cx - 1] = (8, 8, 24)
        ov[cy - 5, cx - 5] = (255, 255, 255); ov[cy - 5, cx - 4] = (255, 255, 255); ov[cy - 4, cx - 5] = (255, 255, 255)
        for x in range(cx - rx + 2, cx + rx - 1, 3):    # 白目の血筋
            ov[cy - ry + 2 + (x % 3), x] = (206, 60, 80); ov[cy + ry - 2 - (x % 2), x] = (206, 60, 80)
        for x in range(cx - rx - 1, cx + rx + 2): ov[cy - ry - 1 - (1 if 3 < abs(x - cx) < 12 else 0), x] = (60, 12, 56) if ov[cy - ry - 1, x, 0] < 0 or True else ov[cy - ry - 1, x]
    elif kind == 6:
        for (cx, cy, r) in ((17, 34, 6), (28, 36, 5), (22, 25, 5), (34, 28, 4), (11, 26, 4)):
            for y in range(cy - r - 1, cy + r + 2):
                for x in range(cx - r - 1, cx + r + 2):
                    d = (x - cx) ** 2 + (y - cy) ** 2
                    if d <= (r + 1) ** 2: ov[y, x] = (40, 8, 44)
                    if d <= r * r: ov[y, x] = (206, 150, 176) if (x - cx) + (y - cy) < -r // 2 else (140, 70, 120) if (x - cx) + (y - cy) > r // 2 else (176, 106, 146)
                    if d <= (r - 2) ** 2: ov[y, x] = (96, 220, 226) if (x + y) % 5 else (150, 240, 240)
            ov[cy - 1:cy + 2, cx - 1:cx + 2] = (255, 236, 150); ov[cy, cx] = (255, 255, 255)
            ov[cy - r + 1, cx - r + 2] = (255, 255, 255)
        ov[40:43, 8:40] = np.where(ov[40:43, 8:40] < 0, (150, 52, 100), ov[40:43, 8:40])
    elif kind == 7:
        for (bx, h, w) in ((rng.i(8, 12), rng.i(14, 18), 4), (rng.i(18, 22), rng.i(18, 24), 5), (rng.i(29, 32), rng.i(12, 16), 4), (rng.i(36, 39), rng.i(9, 12), 3)):
            by = 42; bw = max(4, w + 2)
            for dx in range(-bw, bw + 1):                                 # 付け根の肉の盛り上がり
                for dy in range(0, 4 - abs(dx) // 2):
                    if 4 <= bx + dx <= 43: ov[by + 1 - dy, bx + dx] = (126, 44, 90) if dy else (224, 130, 172)
            for q in range(h):
                wq = max(0, int(round(w * (1 - q / h) ** .9)))
                for dx in range(-wq, wq + 1):
                    x, y = bx + dx, by - q
                    if 4 <= x <= 43 and y >= 4: ov[y, x] = (252, 244, 220) if dx < -wq // 3 else (214, 200, 170) if dx < wq // 2 else (150, 130, 110)
                    if abs(dx) == wq and 4 <= x <= 43 and y >= 4: ov[y, x] = (80, 66, 62)
                if q % 5 == 2 and 4 <= bx <= 43: ov[by - q, bx] = (170, 154, 130)
    return t, ov
def material(rng, layer, variant=0):
    if layer == 9: return mat_library(rng, variant)
    if layer == 10: return mat_tower(rng, variant)
    if layer == 11: return mat_core(rng, variant)
    if layer == 7: return mat_hangar(rng, variant)
    if layer == 8: return mat_cryo(rng, variant)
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
def _frost_crenel(rng):
    """冬眠区画の床の縁: 霜の結晶で上の縁が 0〜2px 崩れる。両端 4px は 1px に固定（隣とつながる）"""
    d = np.ones(T, np.int8); x = 4
    while x < T - 4:
        L = rng.i(1, 4); d[x:min(T - 4, x + L)] = rng.pick([0, 0, 1, 1, 2]); x += L
    return d
def _icicles(rng):
    """冬眠区画の天井の下面: 基準の線を 3px 切り上げ、そこから短い氷柱（中央は 3px・両脇は 1px）が下がる。両端 4px は基準のまま"""
    d = np.full(T, 3, np.int8); x = rng.i(6, 9)
    while x < T - 6:
        d[x] = 0; d[x - 1] = min(d[x - 1], 2); d[x + 1] = min(d[x + 1], 2)
        if rng.p(40): d[x] = 1
        x += rng.i(5, 10)
    return d
def _crystal_top(rng):
    """書庫の床の縁: 面が少し下がり、小さな結晶（三角の尖り）が生える。返り値 (切れ込み d・尖りを除いた基準 bs)。両端 4px は 3px で固定（隣とつながる）"""
    bs = np.full(T, 3, np.int8); x = 4
    while x < T - 4:
        L = rng.i(4, 10); bs[x:min(T - 4, x + L)] = rng.pick([3, 3, 4, 5]); x += L
    d = bs.copy(); x = rng.i(7, 10)
    while x < T - 8:
        w = rng.i(2, 3); h = rng.i(3, 5)
        for dx in range(-w, w + 1):
            if 4 <= x + dx < T - 4: d[x + dx] = min(d[x + dx], max(0, bs[x + dx] - h + abs(dx) * (h // (w + 1) + 1)))
        x += rng.i(7, 12)
    return d, bs
def _crystal_hang(rng):
    """書庫の天井の下面: 結晶の氷柱。基準の線（4px 切り上げ）から短い尖りが下がる。両端 4px は基準のまま"""
    bs = np.full(T, 4, np.int8); x = 4
    while x < T - 4:
        L = rng.i(4, 10); bs[x:min(T - 4, x + L)] = rng.pick([3, 4, 4, 5]); x += L
    d = bs.copy(); x = rng.i(7, 10)
    while x < T - 8:
        w = rng.i(1, 2); h = rng.i(4, 7)
        for dx in range(-w, w + 1):
            if 4 <= x + dx < T - 4: d[x + dx] = min(d[x + dx], max(0, bs[x + dx] - h + abs(dx) * (h // (w + 1) + 1)))
        x += rng.i(6, 12)
    return d, bs
def _flesh_top(rng):
    """回廊の床の縁: 脈打つ肉の丸い盛り上がり（なだらかな起伏）。両端 4px は 1px"""
    d = np.ones(T, np.int8); x = 4
    while x < T - 4:
        L = rng.i(5, 11); v = rng.i(1, 4)
        for q in range(L):
            if x + q < T - 4: d[x + q] = max(1, v + (0 if 0 < q < L - 1 else 1) - (1 if L > 7 and 2 < q < L - 3 else 0))
        x += L
    return d
def _flesh_drips(rng):
    """回廊の天井の下面: 粘膜の滴（丸い先の垂れ）。基準の線（5px 切り上げ）から垂れる。両端 4px は基準のまま"""
    bs = np.full(T, 5, np.int8); d = bs.copy(); x = rng.i(7, 10)
    while x < T - 7:
        w = rng.i(1, 2); h = rng.i(4, 6)
        for dx in range(-w, w + 1): d[x + dx] = max(0, 5 - h + (abs(dx) if h > 4 else 2 * abs(dx)))
        x += rng.i(6, 11)
    return d, bs
def make_tile(layer, code, variant):
    rng = Rng((layer * 1000003 + code * 7919 + variant * 104729 + 12345) & 0x7fffffff)
    t, ov = material(rng, layer, variant if code == 0 else (-1 if layer >= 4 else 0))
    N, E, S, W = bool(code & 1), bool(code & 2), bool(code & 4), bool(code & 8)
    NW, NE, SE, SW = bool(code & 16), bool(code & 32), bool(code & 64), bool(code & 128)
    solid = np.ones((T, T), bool)
    metal = layer in (3, 4, 6, 7, 8, 10)
    dN = bsN = dS = bsS = None
    # 開いた辺の切れ込み（金属は切れ込まない＝まっすぐな板。下だけ少し）
    if N:
        d = _profile(rng, 0 if metal else 2, 0) if not metal else np.zeros(T, np.int8)
        if layer == 2: d = _columns(rng, 0, 3)
        if not metal: d[:4] = 1; d[-4:] = 1
        if layer == 8: d = _frost_crenel(rng)
        if layer == 9: d, bsN = _crystal_top(rng); dN = d.copy()
        if layer == 11: d = _flesh_top(rng)
        for x in range(T): solid[:d[x], x] = False
    if S:
        d = _profile(rng, 1 if metal else 5, 0 if metal else 1)
        if layer == 2: d = _columns(rng, 1, 7)
        if metal: d[:] = 0
        if layer == 8: d = _icicles(rng)
        if layer == 9: d, bsS = _crystal_hang(rng); dS = d.copy()
        if layer == 11: d, bsS = _flesh_drips(rng); dS = d.copy()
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
    capT = {0: 4, 1: 4, 2: 2, 3: 3, 4: 3, 5: 3, 6: 3, 7: 5, 8: 4, 9: 4, 10: 4, 11: 4}[layer]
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
    elif layer == 7:   # 格納庫の縁: 床は明るいレール＋黄黒の警告縞の細い帯／天井の下面は導管と発光の線／左右の面は縦の灯り列
        m = (dU >= 0) & (dU < capT)
        img = np.where((m & (dU == 0))[..., None], np.array(cap[0], np.int16), img)
        stripe = (((xx + dU) // 4) % 2 == 0)
        img = np.where((m & (dU >= 1) & (dU <= 3) & stripe)[..., None], np.array((236, 194, 44), np.int16), img)
        img = np.where((m & (dU >= 1) & (dU <= 3) & ~stripe)[..., None], np.array((22, 20, 30), np.int16), img)
        img = np.where((m & (dU == 4))[..., None], np.array(cap[2], np.int16), img)
        img = np.where((m & (dU == 1) & stripe)[..., None], np.array((255, 226, 110), np.int16), img)
        side = ~m
        if S:   # 導管（3px・8px ごとに留め金）と、その下の発光の線
            for dy_, c in ((2, (150, 158, 194)), (3, (96, 104, 142)), (4, (52, 58, 86)), (5, (20, 22, 38))):
                img = np.where(((dD == dy_) & side)[..., None], np.array(c, np.int16), img)
            img = np.where(((dD >= 1) & (dD <= 6) & side & (xx % 12 == 5))[..., None], np.array((170, 178, 210), np.int16), img)
            img = np.where(((dD >= 1) & (dD <= 6) & side & (xx % 12 == 6))[..., None], np.array((14, 16, 30), np.int16), img)
            glow = ((dD == 8) & side & (xx % 16 < 11))
            img = np.where(glow[..., None], np.array(C1, np.int16), img)
            img = np.where((glow & (xx % 16 == 4))[..., None], np.array(C2, np.int16), img)
            img = np.where(((dD == 9) & side & (xx % 16 < 11))[..., None], np.array((14, 62, 76), np.int16), img)
        ml = (dL == 0) & side; img = np.where(ml[..., None], np.array(cap[1], np.int16), img)
        mr = (dR == 0) & side; img = np.where(mr[..., None], np.array(RAMP[7][0], np.int16), img)
        for dd, wd in ((dL, 4), (dR, 4)):   # 縦の灯り列（8px ごと・青緑・青緑の明・紫）
            lamp = (dd >= wd) & (dd < wd + 2) & side & (dD > 6) & (dU > capT + 1) & (yy % 8 < 3)
            col = np.array([C1, C2, P2], np.int16)[(yy // 8) % 3]
            img = np.where(lamp[..., None], col, img)
        img = np.where(((dL == 3) & side & (dD > 6) & (dU > capT + 1) & (yy % 8 < 3))[..., None], np.array((8, 10, 22), np.int16), img)
        img = np.where(((dR == 3) & side & (dD > 6) & (dU > capT + 1) & (yy % 8 < 3))[..., None], np.array((8, 10, 22), np.int16), img)
        mdn = (dD == 0) & side; img = np.where(mdn[..., None], np.array(RAMP[7][0], np.int16), img)
    elif layer == 8:   # 冬眠区画の縁: 床は白い霜の帯＋結晶／天井の下面は氷柱と冷却管／左右の面は霜の縦筋
        m = (dU >= 0) & (dU < capT)
        for k, c in enumerate(((244, 252, 255), (214, 238, 248), (150, 196, 222), (96, 146, 184))): img = np.where((m & (dU == k))[..., None], np.array(c, np.int16), img)
        if N:
            for _ in range(rng.i(4, 7)):   # 結晶（白い十字）
                x = rng.i(5, T - 8); col = np.where(m[:, x])[0]
                if len(col):
                    y = col.min() + 1; img[y, x] = (255, 255, 255)
                    for (ax, ay) in ((1, 0), (-1, 0), (0, 1)):
                        if m[y + ay, x + ax]: img[y + ay, x + ax] = (236, 250, 255)
            for _ in range(rng.i(3, 6)):   # 霜の粒
                x = rng.i(5, T - 8); col = np.where(m[:, x])[0]
                if len(col): img[min(T - 1, col.min() + 2), x] = (255, 255, 255) if rng.p(50) else (180, 218, 238)
        side = ~m
        if S:
            for dy_, c in ((0, (150, 196, 222)), (1, (190, 224, 240))):   # 基準の線（氷柱の脇）
                img = np.where(((dD == dy_) & side & (yy <= 44))[..., None], np.array(c, np.int16), img)
            ice = solid & (yy >= 45)
            left_not = np.zeros_like(ice); left_not[:, 1:] = ~ice[:, :-1]; left_not[:, 0] = True
            right_not = np.zeros_like(ice); right_not[:, :-1] = ~ice[:, 1:]; right_not[:, -1] = True
            img = np.where(ice[..., None], np.array((196, 226, 242), np.int16), img)
            img = np.where((ice & left_not)[..., None], np.array((246, 253, 255), np.int16), img)
            img = np.where((ice & right_not & ~left_not)[..., None], np.array((112, 164, 202), np.int16), img)
            for dy_, c in ((0, (236, 248, 252)), (1, (186, 214, 230)), (2, (120, 160, 190)), (3, (66, 100, 134))):   # 冷却管（全部の天井の縁で同じ高さ）
                img = np.where((side & (yy == 35 + dy_) & (yy < 45))[..., None], np.array(c, np.int16), img)
            img = np.where((side & (yy == 39) & (yy < 45))[..., None], np.array((20, 44, 70), np.int16), img)
            ring = side & (yy >= 34) & (yy <= 39) & (xx % 16 >= 6) & (xx % 16 <= 8)
            img = np.where(ring[..., None], np.array((120, 168, 204), np.int16), img)
            img = np.where((ring & (xx % 16 == 6))[..., None], np.array((220, 240, 250), np.int16), img)
            for _ in range(rng.i(2, 4)):   # 結露の滴
                x = rng.i(5, T - 6)
                if x % 16 not in (5, 6, 7, 8, 9) and solid[41, x]: img[40, x] = (120, 190, 240); img[41, x] = (214, 240, 252)
        ml = (dL == 0) & ~m; img = np.where(ml[..., None], np.array((190, 226, 242), np.int16), img)
        mr = (dR == 0) & ~m; img = np.where(mr[..., None], np.array(RAMP[8][1], np.int16), img)
        for _ in range(rng.i(3, 5)):   # 霜の縦筋（側面。端の 4px には出さない）
            y0 = rng.i(5, T - 20); L = rng.i(5, 14); k = rng.i(2, 5)
            if W and dL[y0, k] > 0 and dL[min(T - 1, y0 + L), k] > 0:
                for q in range(L): img[y0 + q, k] = (246, 253, 255) if q % 4 else (190, 224, 240)
            k = rng.i(2, 5)
            if E and dR[y0, T - 1 - k] > 0 and dR[min(T - 1, y0 + L), T - 1 - k] > 0:
                for q in range(L): img[y0 + q, T - 1 - k] = (214, 238, 248) if q % 4 else (140, 186, 212)
    elif layer == 9:   # 書庫の縁: 床は結晶の白い縁＋青紫の面・小さな結晶が生える／天井の下面は結晶の氷柱／左右の面は結晶のきらめき
        shN = (dN - bsN).astype(np.int16) if bsN is not None else np.zeros(T, np.int16)
        dUb = np.where(dU >= 0, dU + shN[xx], dU)
        m = (dUb >= 0) & (dUb < capT)
        for k in range(3): img = np.where((m & (dUb == k))[..., None], np.array(cap[k], np.int16), img)
        img = np.where((m & (dUb == 3) & (xx % 5 < 3))[..., None], np.array(RAMP[9][1], np.int16), img)
        if N:
            sp = solid & (dUb < 0) & (dU >= 0)
            le = sp & ~np.roll(sp, 1, axis=1); re_ = sp & ~np.roll(sp, -1, axis=1); re2 = sp & ~re_ & np.roll(re_, 1, axis=1)
            img = np.where(sp[..., None], np.array(CR['w'], np.int16), img)
            img = np.where(le[..., None], np.array(CR['l'], np.int16), img)
            img = np.where(re2[..., None], np.array(CR['m'], np.int16), img)
            img = np.where((re_ & ~le)[..., None], np.array(CR['d'], np.int16), img)
            for _ in range(rng.i(3, 6)):   # 面のきらめき
                x = rng.i(5, T - 8); col = np.where(m[:, x])[0]
                if len(col): img[col.min() + rng.i(1, 2), x] = CR['w'] if rng.p(60) else CR['l']
        side = ~m
        ml = (dL == 0) & side; img = np.where(ml[..., None], np.array(cap[1], np.int16), img)
        mr = (dR == 0) & side; img = np.where(mr[..., None], np.array(RAMP[9][0], np.int16), img)
        mdn = (dD == 0) & side; img = np.where(mdn[..., None], np.array(RAMP[9][0], np.int16), img)
        for _ in range(rng.i(2, 4)):   # 側面の結晶のかけら（端の 4px には出さない）
            y0 = rng.i(8, T - 14)
            if W and dL[y0, 2] > 0: img[y0:y0 + 3, 2] = CR['l']; img[y0 + 1, 3] = CR['w']; img[y0 + 2, 3] = CR['m']
            y1 = rng.i(8, T - 14)
            if E and dR[y1, 2] > 0: img[y1:y1 + 3, T - 3] = CR['m']; img[y1 + 1, T - 4] = CR['l']
        if S and bsS is not None:   # 氷柱: 基準の線より下に伸びた分が結晶（基準の線は木の縁板）
            sp = solid & (yy >= T - bsS[xx])
            for dy_, c in ((0, LWOOD[3]), (1, LWOOD[1]), (2, LWOOD[0])): img = np.where(((dD == dy_) & side & ~sp)[..., None], np.array(c, np.int16), img)
            le = sp & ~np.roll(sp, 1, axis=1); re_ = sp & ~np.roll(sp, -1, axis=1); re2 = sp & ~re_ & np.roll(re_, 1, axis=1)
            img = np.where(sp[..., None], np.array(CR['w'], np.int16), img)
            img = np.where(le[..., None], np.array(CR['l'], np.int16), img)
            img = np.where(re2[..., None], np.array(CR['m'], np.int16), img)
            img = np.where((re_ & ~le)[..., None], np.array(CR['d'], np.int16), img)
            img = np.where((sp & (dD == 0))[..., None], np.array(CR['k'], np.int16), img)
    elif layer == 10:   # 塔の縁: 床は白い縁＋灰の面＋暗い溝と滑り止め・継ぎ目と段・赤橙の標識／天井の下面は縁の梁と鋲／左右の面は鋲
        m = (dU >= 0) & (dU < capT)
        img = np.where((m & (dU == 0))[..., None], np.array(cap[0], np.int16), img)
        img = np.where((m & (dU == 1))[..., None], np.array(cap[1], np.int16), img)
        img = np.where((m & (dU == 1) & ((xx % 48 >= 5) & (xx % 48 < 12) | (xx % 48 >= 29) & (xx % 48 < 36)))[..., None], np.array((232, 100, 56), np.int16), img)
        img = np.where((m & (dU == 2))[..., None], np.array(RAMP[10][1], np.int16), img)
        img = np.where((m & (dU == 3) & (xx % 4 < 2))[..., None], np.array(RAMP[10][2], np.int16), img)
        img = np.where((m & (xx % 24 == 11))[..., None], np.array(RAMP[10][0], np.int16), img)
        img = np.where((m & (xx % 24 == 12) & (dU <= 1))[..., None], np.array(cap[0], np.int16), img)
        side = ~m
        if S:
            img = np.where(((dD == 1) & side)[..., None], np.array((50, 52, 68), np.int16), img)
            img = np.where(((dD == 2) & side)[..., None], np.array(cap[1], np.int16), img)
            img = np.where(((dD == 3) & side)[..., None], np.array((120, 122, 138), np.int16), img)
            br = side & (dD <= 7) & (xx % 24 >= 10) & (xx % 24 <= 12)
            img = np.where(br[..., None], np.array((196, 200, 212), np.int16), img)
            img = np.where((br & (xx % 24 == 12))[..., None], np.array((60, 62, 80), np.int16), img)
            img = np.where((side & (dD == 5) & (xx % 8 == 2))[..., None], np.array((240, 242, 246), np.int16), img)
        ml = (dL == 0) & side; img = np.where(ml[..., None], np.array(cap[1], np.int16), img)
        img = np.where(((dL == 3) & side & (yy % 12 == 5) & (dD > 4) & (dU > capT + 1))[..., None], np.array((240, 242, 246), np.int16), img)
        img = np.where(((dL == 2) & side & (yy % 12 == 5) & (dD > 4) & (dU > capT + 1))[..., None], np.array(RAMP[10][1], np.int16), img)
        mr = (dR == 0) & side; img = np.where(mr[..., None], np.array(RAMP[10][0], np.int16), img)
        img = np.where(((dR == 3) & side & (yy % 12 == 5) & (dD > 4) & (dU > capT + 1))[..., None], np.array((200, 204, 214), np.int16), img)
        mdn = (dD == 0) & side; img = np.where(mdn[..., None], np.array(RAMP[10][0], np.int16), img)
    elif layer == 11:   # 回廊の縁: 床は粘膜の艶＋生の肉＋暗い赤紫（脈の光と艶の点）／天井の下面は粘膜の滴／左右の面は艶と血管の筋
        m = (dU >= 0) & (dU < capT)
        for k, c in enumerate(((255, 206, 230), (226, 112, 160), (150, 48, 98), (86, 24, 70))): img = np.where((m & (dU == k))[..., None], np.array(c, np.int16), img)
        if N:
            for _ in range(rng.i(3, 5)):   # 艶の点
                x = rng.i(5, T - 8); col = np.where(m[:, x])[0]
                if len(col): y = col.min(); img[y, x] = (255, 248, 252); img[y, x + 1] = (255, 206, 230); img[min(T - 1, y + 1), x] = (255, 206, 230)
            if rng.p(55):   # 肉の下に透ける脈（シアンか金の 1px の筋）
                x = rng.i(6, T - 18); c = (70, 220, 228) if rng.p(60) else (252, 206, 80)
                for q in range(rng.i(5, 10)):
                    col = np.where(m[:, x + q])[0]
                    if len(col) and col.max() >= col.min() + 2: img[col.min() + 2, x + q] = c if q % 4 else _shade(c, .6)
        side = ~m
        ml = (dL == 0) & side; img = np.where(ml[..., None], np.array((232, 128, 170), np.int16), img)
        mr = (dR == 0) & side; img = np.where(mr[..., None], np.array(RAMP[11][0], np.int16), img)
        mdn = (dD == 0) & side; img = np.where(mdn[..., None], np.array(RAMP[11][0], np.int16), img)
        img = np.where(((dD == 1) & side)[..., None], np.array((200, 90, 140), np.int16), img)
        if S and bsS is not None:
            sp = solid & (yy >= T - bsS[xx])
            le = sp & ~np.roll(sp, 1, axis=1); re_ = sp & ~np.roll(sp, -1, axis=1)
            img = np.where(sp[..., None], np.array((150, 56, 104), np.int16), img)
            img = np.where(le[..., None], np.array((240, 140, 184), np.int16), img)
            img = np.where((re_ & ~le)[..., None], np.array((90, 24, 70), np.int16), img)
            img = np.where((sp & (dD == 0) & ~re_)[..., None], np.array((255, 232, 244), np.int16), img)
        for _ in range(rng.i(2, 3)):   # 側面の脈（端の 4px には出さない）
            y0 = rng.i(6, T - 18); L = rng.i(6, 11); c = (70, 220, 228) if rng.p(60) else (252, 206, 80)
            if W and dL[y0, 3] > 0 and dL[y0 + L, 3] > 0:
                for q in range(L): img[y0 + q, 3] = c if q % 4 else _shade(c, .6)
            y1 = rng.i(6, T - 18)
            if E and dR[y1, T - 4] > 0 and dR[y1 + L, T - 4] > 0:
                for q in range(L): img[y1 + q, T - 4] = c if q % 4 else _shade(c, .6)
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
