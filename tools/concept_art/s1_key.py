"""1. キービジュアル: 夕暮れの港と、海の底の落星（320x180）"""
import numpy as np
from px import Cv, C
import sprites as S
from world import bubble, sparkle, hexagon, hex_grid, circuit, seaweed, coral

W, H, WL = 320, 180, 50  # WL = 水面の y
SEA = [C[k] for k in ("K0", "K1", "B1", "B2", "B3", "B4", "C1", "C2")]
ROCK = [C[k] for k in ("K0", "K1", "H1", "TL", "GD")]
HULL = [C[k] for k in ("K0", "H0", "H1", "H2", "H3", "C1", "C2")]


def hull_parts(cv):
    """船体: 鼻先を左下の砂へ突っ込み、右上へせり上がる大きなくさび形。"""
    body = cv.poly_mask([(92, 180), (112, 160), (148, 148), (212, 134), (320, 116), (320, 180)])
    deck = cv.poly_mask([(212, 134), (224, 120), (296, 108), (320, 108), (320, 117)])       # 上甲板
    tower = cv.poly_mask([(240, 118), (243, 82), (257, 82), (260, 114)])                     # 艦橋の塔
    tower |= cv.poly_mask([(245, 82), (247, 76), (253, 76), (255, 82)])
    wing = cv.poly_mask([(146, 149), (160, 124), (167, 124), (180, 141)])                    # 折れた翼
    return body, deck, tower, wing


def hull_mask(cv):
    a, b, c, d = hull_parts(cv)
    return a | b | c | d


def main():
    rng = np.random.default_rng(20261208)
    cv = Cv(W, H, C["K0"])
    yy, xx = cv.grid()

    # ---------- 海の中の明るさの場 ----------
    d = np.clip((yy - WL) / (H - WL), 0, 1)
    v = (1 - d) ** 1.25 * 0.80
    # 光の筋（水面から斜めに差し、深さで消える）
    s = xx - (yy - WL) * 0.45
    shaft = np.zeros_like(v)
    for c0, wd in ((128, 9), (150, 4), (178, 12), (214, 6), (236, 10), (272, 5), (296, 9)):
        shaft += (np.abs(s - c0) < wd)
    v += shaft * 0.085 * np.clip(1 - d * 2.3, 0, 1)
    # 沈む日の下は少し明るい
    v += 0.10 * np.clip(1 - np.abs(xx - 236) / 70, 0, 1) * np.clip(1 - d * 3, 0, 1)
    # 遠くの岩の影（1 段暗い層で奥行き）
    far = np.zeros((H, W), bool)
    prof = [0] * W
    yv = 118
    x = 0
    while x < W:
        L = int(rng.integers(3, 9))
        for i in range(x, min(W, x + L)):
            prof[i] = yv
        x += L
        yv = int(np.clip(yv + rng.integers(-5, 6), 96, 132))
    for x in range(W):
        far[prof[x]:, x] = True
    v = np.where(far, v - 0.10, v)
    cv.ramp(v, SEA[:7], hard=2.2)
    water = yy >= WL

    # ---------- ゆらぎ潮（落星の脈動が流れる紫の帯） ----------
    for x in range(52, 250):
        yc = 112 + 7 * np.sin(x / 30.0) + 3 * np.sin(x / 11.0 + 1.0)
        th = 1.5 + 1.5 * np.sin(x / 17.0 + 2.0)
        for y in range(int(yc - th - 1), int(yc + th + 2)):
            lv = 0.75 - abs(y - yc) / (th + 1.5) * 0.6
            if cv.bayer()[y, x] < lv:
                cv.p(x, y, C["P1"])
        if x % 13 == 5:
            cv.p(x, int(yc), C["P2"])

    # ---------- 左の岸壁と海底 ----------
    rock = np.zeros((H, W), bool)
    xr = 112
    edge = {}
    y = WL
    while y < H:
        L = int(rng.integers(3, 8))
        for j in range(y, min(H, y + L)):
            edge[j] = xr
        y += L
        if y < 62:
            xr = max(84, xr - int(rng.integers(6, 14)))
        elif y < 104:
            xr = max(34, xr - int(rng.integers(3, 12)))
        elif y < 126:
            xr = int(np.clip(xr + rng.integers(-3, 3), 26, 40))
        elif y < 132:
            xr = 76                                # ビーコンの棚
        else:
            xr = min(118, xr + int(rng.integers(2, 9)))
    for y in range(WL, H):
        rock[y, :edge[y]] = True
    # 手前の海底
    hy = 172
    x = 0
    while x < 140:
        L = int(rng.integers(3, 8))
        rock[hy:, x:x + L] = True
        x += L
        hy = int(np.clip(hy + rng.integers(-2, 3), 166, 176))
    up = np.zeros_like(rock); up[1:] = rock[:-1]
    top = rock & ~up
    top2 = np.zeros_like(rock); top2[1:] = top[:-1]; top2 &= rock
    rgt = np.zeros_like(rock); rgt[:, :-1] = rock[:, 1:]
    side = rock & ~rgt
    rv = v * 0.80 + 0.10
    # 地層のような横の縞と、ざらつき
    rv = rv + ((yy // 5 + xx // 23) % 2) * 0.07 + rng.random((H, W)) * 0.05
    cv.ramp(np.where(top, rv + 0.40, np.where(top2 | side, rv + 0.20, rv)), ROCK, mask=rock, hard=2.5)
    # 岸壁の続きの石積み（水面のすぐ下）
    for y in range(WL + 3, WL + 12, 4):
        for x in range(0, 112):
            if rock[y, x] and rock[y, min(W - 1, x + 2)]:
                cv.p(x, y, C["H1"])
        for x in range((y % 8), 112, 10):
            if rock[y + 1, x] and rock[y + 3, x] and rock[y, min(W - 1, x + 3)]:
                cv.vl(x, y + 1, y + 3, C["H1"])
    # 石の割れ目
    for _ in range(70):
        x0 = int(rng.integers(0, 112)); y0 = int(rng.integers(WL + 4, H - 4))
        L = int(rng.integers(3, 9))
        for i in range(L):
            if rock[y0, min(W - 1, x0 + i)] and rock[y0 - 1, min(W - 1, x0 + i)] and rock[y0, min(W - 1, x0 + i + 2)]:
                cv.p(x0 + i, y0, C["K0"] if y0 > 100 else C["K1"])
    # 岸壁の生き物（浅い所は藻とサンゴ、深い所は少ない）
    for y in range(WL + 6, 126, 1):
        if y in edge and edge.get(y - 1, 0) > edge[y] + 2:   # 段の上
            x0, x1 = edge[y] + 1, edge[y - 1] - 1
            for x in range(x0, x1, 3):
                r = rng.random()
                if r < 0.5:
                    seaweed(cv, rng, x, y - 1, int(rng.integers(4, 10)), C["AL"] if y < 90 else C["AD"], C["AD"])
                elif r < 0.75 and y < 100:
                    coral(cv, rng, x, y - 1, 3, C["WA"], C["PK"])
    for x in range(4, 120, 5):
        if rng.random() < 0.5:
            ys = np.nonzero(rock[:, x])[0]
            ys = ys[ys > 150]
            if len(ys):
                seaweed(cv, rng, x, ys[0] - 1, int(rng.integers(3, 7)), C["AD"], C["B1"])

    # ---------- 落星の船体 ----------
    body, deck, tower, wing = hull_parts(cv)
    hm = body | deck | tower | wing
    upm = np.zeros_like(hm); upm[1:] = hm[:-1]
    htop = hm & ~upm
    dist = np.zeros((H, W))
    bd = body | deck
    for x in range(W):
        col = np.nonzero(bd[:, x])[0]
        if len(col):
            dist[col, x] = col - col[0]
    # 面ごとの明るさ: 上を向く面は明るく、横の面は下ほど暗い
    hv = 0.74 - dist / 85.0
    hv = np.where(deck, 0.80 - dist / 30.0, hv)
    hv = np.where(tower, 0.50 + (xx - 250) * 0.03, hv)
    hv = np.where(wing & ~body, 0.58 - (xx - 160) * 0.02, hv)
    bevel = body & (dist < 5)                      # 上の面（細い帯）
    hv = np.where(bevel, 0.90, hv)
    cv.ramp(hv, HULL[:5], mask=hm, hard=2.6)
    # 装甲の目地: 六角と、船体の傾きに沿う長い線
    seam = Cv(W, H, (0, 0, 0))
    hex_grid(seam, hm, 6, (255, 255, 255), ox=3, oy=2)
    sm = (seam.a[..., 0] > 0) & body & (dist > 6)
    cv.lift(np.where(sm, -1.0, 0.0), HULL[:5])
    for off in (5, 26):
        for x in range(92, W):
            col = np.nonzero(body[:, x])[0]
            if len(col) and col[0] + off < H and body[col[0] + off, x]:
                cv.p(x, col[0] + off, C["H0"])
    # 上の縁の照り
    cv.fill(htop, C["GY"])
    cv.fill(htop & (xx < 212) & (xx % 9 == 0), C["H3"])
    # 塔: 明るい左の稜線、横の窓の切れ目、てっぺんの灯
    for y in range(82, 118):
        col = np.nonzero(tower[y])[0]
        if len(col):
            cv.p(col[0], y, C["GY"]); cv.p(col[-1], y, C["H0"])
    for y in (88, 94, 100, 106):
        cv.hl(246, 254, y, C["K0"])
    cv.hl(247, 251, 88, C["C2"]); cv.hl(249, 254, 94, C["C1"]); cv.hl(246, 249, 100, C["C2"]); cv.hl(250, 253, 106, C["P2"])
    cv.hl(245, 255, 82, C["GY"]); cv.hl(247, 253, 76, C["GY"])
    cv.vl(250, 62, 75, C["H3"])
    cv.p(250, 61, C["WH"]); cv.p(250, 60, C["C2"]); cv.p(249, 61, C["C2"]); cv.p(251, 61, C["C2"]); cv.p(250, 58, C["C1"])
    # 積もった砂と貝（古さ）
    for x in range(118, 320):
        col = np.nonzero(hm[:, x])[0]
        if len(col) and rng.random() < 0.22 and not (238 < x < 262):
            cv.p(x, col[0], C["AD"])
            if rng.random() < 0.4:
                cv.p(x, col[0] - 1, C["AL"] if rng.random() < 0.3 else C["AD"])
    # 炉心の窓（六角の同心）
    cx, cy = 190, 160
    hexagon(cv, cx, cy, 12, C["GY"], fill=C["K0"])
    hexagon(cv, cx, cy, 11, C["H3"])
    hexagon(cv, cx, cy, 9, C["P1"], fill=C["P0"])
    hexagon(cv, cx, cy, 6, C["P2"], fill=C["P1"])
    hexagon(cv, cx, cy, 4, C["C2"], fill=C["C1"])
    cv.rect(cx - 2, cy - 1, 5, 3, C["C2"]); cv.rect(cx - 1, cy - 1, 3, 2, C["WH"])
    for a, b in (((cx - 18, cy), (cx - 22, cy)), ((cx + 18, cy), (cx + 22, cy))):
        cv.line(a[0], a[1], b[0], b[1], C["C1"])
    # 回路の筋: 炉心から船体へ
    cm = hm & (dist > 3)
    for (sx, sy, dirs, n) in (
        (cx + 23, cy, [(1, 0), (1, -1), (1, 0), (0, -1)], 9),
        (cx + 23, cy + 2, [(1, 0), (1, 1), (1, 0)], 6),
        (cx - 23, cy, [(-1, 0), (-1, 1), (-1, 0), (0, 1)], 5),
        (cx + 6, cy - 13, [(1, -1), (1, 0), (0, -1), (1, 0)], 8),
        (cx - 6, cy + 13, [(-1, 1), (1, 0), (0, 1)], 3),
        (230, 140, [(1, 0), (1, -1), (0, -1), (1, 0)], 9),
        (268, 150, [(1, 0), (1, 1), (0, 1), (1, 0)], 7),
        (284, 124, [(1, 0), (0, 1), (1, 1)], 6),
    ):
        circuit(cv, rng, sx, sy, n, C["C1"], node=C["C2"], mask=cm, dirs=dirs, seg=(3, 10))
    # 紫の脇の筋
    for (sx, sy, dirs, n) in ((150, 160, [(1, 0), (0, 1), (-1, 1)], 4), (300, 140, [(1, 0), (0, 1), (1, 1)], 5),
                              (236, 160, [(1, 0), (1, 1), (0, 1)], 6)):
        circuit(cv, rng, sx, sy, n, C["P1"], node=C["P2"], mask=cm, dirs=dirs, seg=(3, 8))
    # 上甲板の小さな窓の列（大きさの手がかり）
    for i, x in enumerate(range(232, 318, 5)):
        col = np.nonzero(hm[:, x])[0]
        if len(col) and i % 4 != 2:
            cv.rect(x, col[0] + 4, 2, 1, C["C2"] if i % 3 else C["P2"])
    # 折れた翼の縁
    cv.line(160, 124, 167, 124, C["GY"]); cv.line(147, 148, 160, 124, C["H3"])

    # ---------- 光のにじみ（パレットをずらす） ----------
    def halo(x0, y0, R, lv, pw=1.6, sy=1.0):
        dd = np.sqrt((xx - x0) ** 2 + ((yy - y0) * sy) ** 2)
        return lv * np.clip(1 - dd / R, 0, 1) ** pw
    g = halo(cx, cy, 46, 3.0) + halo(250, 61, 9, 1.4)
    # 炉心から立ちのぼる光
    beam = np.clip(1 - np.abs(xx - cx - (cy - yy) * 0.10) / (5 + (cy - yy) * 0.10), 0, 1) * (yy < cy) * np.clip(1 - (cy - yy) / 70, 0, 1)
    g += beam * 1.6
    cv.lift(g, SEA, mask=water & ~hm & ~rock)
    cv.lift(g * 0.7, HULL, mask=hm)
    cv.lift(g * 0.6, ROCK, mask=rock)

    # ---------- ビーコン（棚の上、灯っている） ----------
    bx, by = 44, 0
    ys = np.nonzero(rock[:, bx + 8])[0]
    ys = ys[ys > 120]
    by = ys[0] - 31
    gb = halo(bx + 8, by + 3, 20, 2.4)
    cv.lift(gb, SEA, mask=water & ~rock)
    cv.lift(gb, ROCK, mask=rock)
    for y in range(by - 22, by - 2, 2):       # 上へ伸びる信号の点線
        cv.p(bx + 8, y, C["C1"] if y % 4 else C["C2"])
    cv.blit(S.BEACON_ON, bx, by)

    # ---------- 生き物 ----------
    cv.blit(S.HOSHIEI, 276, 86, flip=True)
    for (x, y, f) in ((132, 128, False), (150, 121, False), (120, 137, True)):
        cv.blit(S.AKARIUO, x, y, flip=f)
        cv.lift(halo(x + 8, y + 6, 9, 1.4), SEA, mask=water & ~hm & ~rock)
    cv.blit(S.TAI, 80, 104)
    ty_ = np.nonzero(rock[:, 66])[0]; ty_ = ty_[ty_ > 120][0]
    cv.blit(S.TAKO, 58, ty_ - 15)
    for (x, y) in ((196, 74), (212, 82), (224, 70), (206, 94), (238, 88), (228, 100)):
        cv.blit(S.AJI, x, y)
    cv.blit(S.MAGURO, 270, 60, flip=True)
    # ウキ（船体を照らす）
    ux, uy = 222, 104
    lamp = np.clip(1 - np.abs((yy - uy - 12) - (ux - xx) * 0.9) / (2 + (ux - xx) * 0.35), 0, 1) * (xx < ux) * (xx > ux - 26)
    cv.lift(lamp * 1.5, SEA, mask=water & ~hm & ~rock)
    cv.lift(lamp * 1.5, HULL, mask=hm)
    cv.blit(S.UKI[0], ux - 4, uy - 6, flip=True)

    # ---------- 潜水士と、泡で包む瞬間 ----------
    dx_, dy_ = 112, 68
    cv.blit(S.DIVER[0], dx_, dy_)
    for (x, y, r) in ((dx_ + 9, dy_ - 5, 1), (dx_ + 12, dy_ - 11, 0), (dx_ + 7, dy_ - 16, 1), (dx_ + 11, dy_ - 24, 0), (dx_ + 8, dy_ - 31, 2), (dx_ + 12, dy_ - 40, 0)):
        bubble(cv, x, y, r)
    fx, fy = 163, 82
    cv.lift(halo(fx, fy, 17, 1.3), SEA, mask=water & ~rock)
    for (x, y, r) in ((dx_ + 26, dy_ + 11, 1), (dx_ + 31, dy_ + 12, 0), (dx_ + 35, dy_ + 12, 2)):
        bubble(cv, x, y, r)
    cv.blit(S.AJI, fx - 8, fy - 4)
    bubble(cv, fx, fy, 12)
    sparkle(cv, fx + 12, fy - 11, big=True); sparkle(cv, fx - 14, fy + 9); sparkle(cv, fx + 15, fy + 6)
    cv.p(fx - 3, fy - 15, C["C2"]); cv.p(fx + 6, fy + 15, C["C1"])

    # ---------- ただよう粒 ----------
    for _ in range(170):
        x = int(rng.integers(0, W)); y = int(rng.integers(WL + 10, H))
        if not (rock[y, x] or hm[y, x]):
            cur = cv.get(x, y)
            if cur in SEA[:5]:
                near = np.hypot(x - cx, y - cy) < 60 or np.hypot(x - 250, y - 76) < 20
                cv.p(x, y, C["C2"] if (near and rng.random() < 0.5) else SEA[min(6, SEA.index(cur) + 1)])

    # ================= 水面より上 =================
    sky = [C[k] for k in ("S0", "S1", "S2", "S3", "S4")]
    sv = np.clip(yy / (WL - 2.0), 0, 1) ** 1.2
    cv.ramp(sv, sky, mask=yy < WL, hard=2.6)
    for (x, y) in ((14, 3), (58, 6), (97, 2), (140, 8), (171, 4), (205, 2), (262, 5), (300, 9), (120, 13), (30, 12)):
        cv.p(x, y, C["CR"])
    # 落ちた星の名残: 細い流れ星
    for i in range(7):
        cv.p(286 - i * 2, 4 + i, C["WH"] if i < 2 else C["P3"] if i < 5 else C["S1"])
    # 沈む日
    sun = cv.disc_mask(236, WL - 1, 11) & (yy < WL)
    cv.fill(sun, C["LT"]); cv.fill(cv.disc_mask(236, WL - 1, 8) & (yy < WL), C["CR"])
    for y, x0, x1 in ((43, 224, 240), (46, 229, 248)):
        cv.hl(x0, x1, y, C["S4"])
    # 雲（平たい帯）
    for (x0, y0, L, c) in ((120, 22, 40, "S2"), (132, 24, 44, "S2"), (150, 20, 18, "S3"), (252, 26, 50, "S3"), (262, 28, 40, "S3"),
                          (196, 33, 26, "S4"), (60, 12, 30, "S1"), (74, 14, 22, "S1"), (270, 15, 36, "S2"), (284, 13, 14, "S2")):
        cv.hl(x0, x0 + L, y0, C[c])
    # 遠い岬と灯台
    for x in range(268, W):
        h = int(3 + (x - 268) * 0.16 + (2 if (x // 7) % 2 else 0))
        cv.vl(x, WL - h, WL - 1, C["S1"])
    cv.rect(304, WL - 19, 3, 9, C["CR"]); cv.rect(303, WL - 21, 5, 2, C["S0"]); cv.p(305, WL - 20, C["LT"])
    for x in range(0, 30):
        cv.vl(x, WL - 22 + x // 4, WL - 1, C["S0"])

    # 岸壁（石積み）と桟橋
    cv.rect(0, 39, 113, 11, C["GD"])
    cv.hl(0, 112, 39, C["S4"]); cv.hl(0, 112, 40, C["GY"])
    for y in (43, 47):
        cv.hl(0, 112, y, C["TL"])
    for x in range(0, 113, 9):
        cv.vl(x + 4, 41, 42, C["TL"]); cv.vl(x, 44, 46, C["TL"]); cv.vl(x + 5, 48, 49, C["TL"])
    cv.rect(113, 41, 44, 2, C["WD"]); cv.hl(113, 156, 41, C["WL"])
    for x in (120, 136, 152):
        cv.rect(x, 43, 2, 16, C["WK"])
    for x in range(116, 156, 6):
        cv.p(x, 42, C["WK"])
    # 寿司屋「泡や」
    X, Y = 22, 13
    cv.rect(X + 2, Y + 8, 50, 18, C["WD"])
    for x in range(X + 2, X + 52, 4):
        cv.vl(x, Y + 8, Y + 25, C["WK"])
    cv.poly([(X - 3, Y + 8), (X + 5, Y), (X + 49, Y), (X + 57, Y + 8)], C["TL"])
    for i in range(0, 8, 2):
        cv.hl(X - 3 + (8 - i) - 1 + 0, X + 57 - (8 - i), Y + i, C["B1"])
    cv.hl(X + 5, X + 49, Y, C["S3"]); cv.hl(X - 3, X + 57, Y + 8, C["K1"])
    cv.rect(X - 3, Y + 9, 61, 1, C["WK"])
    # 入口の灯りとのれん
    cv.rect(X + 8, Y + 12, 19, 14, C["LT"]); cv.rect(X + 10, Y + 19, 15, 7, C["CR"])
    for i in range(3):
        nx = X + 8 + i * 6 + (1 if i else 0)
        cv.rect(nx, Y + 12, 6, 7, C["NV"])
        cv.ring(nx + 3 - (1 if i == 2 else 0), Y + 15, 1, C["CR"])
    cv.box(X + 7, Y + 11, 21, 15, C["WK"])
    # 窓
    cv.rect(X + 33, Y + 13, 14, 8, C["LT"]); cv.box(X + 32, Y + 12, 16, 10, C["WK"])
    cv.vl(X + 39, Y + 13, Y + 20, C["WK"]); cv.hl(X + 33, X + 46, Y + 17, C["WK"]); cv.rect(X + 34, Y + 14, 3, 2, C["CR"])
    # 提灯
    for lx in (X + 4, X + 29):
        cv.vl(lx, Y + 10, Y + 11, C["K1"]); cv.rect(lx - 1, Y + 12, 3, 5, C["WA"]); cv.p(lx, Y + 14, C["LT"]); cv.p(lx, Y + 13, C["LT"])
        cv.p(lx - 1, Y + 12, C["RD"]); cv.p(lx + 1, Y + 16, C["RD"])
    # 縦の看板と煙突の湯気
    cv.rect(X + 53, Y + 11, 5, 13, C["CR"]); cv.box(X + 53, Y + 11, 5, 13, C["WK"])
    cv.ring(X + 55, Y + 14, 1, C["NV"]); cv.p(X + 55, Y + 18, C["NV"]); cv.hl(X + 54, X + 56, Y + 20, C["NV"])
    cv.rect(X + 40, Y - 4, 4, 5, C["TL"]); cv.hl(X + 40, X + 43, Y - 4, C["S3"])
    for (x, y) in ((X + 42, Y - 7), (X + 43, Y - 9), (X + 42, Y - 11), (X + 44, Y - 12)):
        cv.p(x, y, C["PK"])
    # 灯りが岸壁へ落ちる
    for x in range(X + 6, X + 50):
        if cv.bayer()[40, x] < 0.6:
            cv.p(x, 39, C["LT"])
        if cv.bayer()[41, x] < 0.3 and X + 8 < x < X + 28:
            cv.p(x, 40, C["LT"])
    # 樽・魚箱・猫
    cv.rect(84, 33, 6, 6, C["WD"]); cv.hl(84, 89, 34, C["WK"]); cv.hl(84, 89, 37, C["WK"]); cv.hl(84, 89, 33, C["WL"])
    cv.rect(92, 35, 8, 4, C["WL"]); cv.box(92, 35, 8, 4, C["WK"]); cv.hl(93, 98, 35, C["D1"])
    cv.blit(S.CAT, 101, 33, flip=True)
    # 小舟とブイ
    bx0 = 168
    cv.poly([(bx0, WL - 4), (bx0 + 26, WL - 4), (bx0 + 22, WL), (bx0 + 3, WL)], C["WD"])
    cv.hl(bx0, bx0 + 26, WL - 4, C["CR"]); cv.hl(bx0 + 2, bx0 + 23, WL - 1, C["WK"])
    cv.vl(bx0 + 8, WL - 14, WL - 5, C["WK"]); cv.rect(bx0 + 7, WL - 16, 3, 3, C["WA"]); cv.p(bx0 + 8, WL - 15, C["LT"])
    cv.rect(bx0 + 15, WL - 7, 5, 3, C["WL"]); cv.box(bx0 + 15, WL - 7, 5, 3, C["WK"])
    cv.rect(142, WL - 3, 3, 2, C["WA"]); cv.rect(142, WL - 1, 3, 1, C["CR"]); cv.vl(143, WL - 6, WL - 4, C["K1"]); cv.p(143, WL - 7, C["C2"])
    gulls = ((70, 6), (196, 14))
    for g_ in gulls:
        cv.blit(S.GULL, *g_)

    # ---------- 水面: 波の線と映り込み ----------
    for k in range(1, 10):
        ty = WL + k
        x = int(rng.integers(0, 4))
        while x < W:
            L = int(rng.integers(2, 6 if k < 4 else 4))
            src = cv.get(min(W - 1, x + 1), WL - k)
            if src is not None and rng.random() < (0.78 - k * 0.07) and src not in (C["S0"], C["S1"], C["TL"], C["K1"], C["B1"]):
                for i in range(L):
                    if x + i < W and not (rock[ty, x + i] and k > 2):
                        cv.p(x + i, ty, src)
            x += L + int(rng.integers(1, 5))
    for x in range(W):
        wv = (x // 4 + (x // 11)) % 3
        cv.p(x, WL, C["CR"] if wv == 0 else C["S4"] if wv == 1 else C["C1"])
        if wv == 0 and x % 2:
            cv.p(x, WL + 1, C["C1"])
    cv.remap({"P3": "P2", "D1": "WH", "S4": "LT", "WL": "G1", "G0": "WD", "PK": "S3", "RD": "OD", "H0": "K1", "NV": "H1"})
    cv.save("01_key_visual", 4)


if __name__ == "__main__":
    main()
