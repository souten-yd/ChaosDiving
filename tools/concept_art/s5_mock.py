"""5. 実機画面のモック: CoreS3（160x120 を 2 倍）と StopWatch（232x232 を 2 倍・円形）

世界は論理解像度で描き、最近傍で 2 倍にしてから、HUD（空気の帯・数字・浮上ボタン）を実解像度で描く。
空気の帯は UX_PROPOSALS §3.2 のとおり 余裕（べた）→ 帰りの分（斜線）→ 使った分（点）。
"""
import os
import numpy as np
from PIL import Image
from px import Cv, C, OUT
import sprites as S
from world import bubble, sparkle, seaweed, coral, draw_rock, steps_mask, hex_pts

SEA = [C[k] for k in ("K0", "K1", "B1", "B2", "B3", "B4", "C1", "C2")]
ROCK = [C[k] for k in ("K0", "K1", "H1", "TL", "GD")]


def halo(xx, yy, x0, y0, R, lv, pw=1.6):
    return lv * np.clip(1 - np.hypot(xx - x0, yy - y0) / R, 0, 1) ** pw


def target_ring(cv, cx, cy, r, c1, c2, tag=False):
    """指を離した瞬間に出る輪（点線）。"""
    m = cv.ring_mask(cx, cy, r)
    ys, xs = np.nonzero(m)
    for x, y in zip(xs, ys):
        a = np.arctan2(y - cy, x - cx)
        if int((a + np.pi) / (np.pi / 6)) % 2 == 0:
            cv.p(x, y, c1)
    for dx, dy in ((r + 2, 0), (-r - 2, 0), (0, r + 2), (0, -r - 2)):
        cv.p(cx + dx, cy + dy, c2)


def upscale(cv, k):
    big = Cv(cv.w * k, cv.h * k)
    big.a = np.repeat(np.repeat(cv.a, k, axis=0), k, axis=1).copy()
    return big


# ---- 実解像度の数字（潜水計のような 7 セグメント風・線の太さ 2px） ----
SEG = {"0": "abcdef", "1": "bc", "2": "abged", "3": "abgcd", "4": "fgbc", "5": "afgcd", "6": "afgedc",
       "7": "abc", "8": "abcdefg", "9": "abfgcd"}


def digit(cv, x, y, ch, c, s=1):
    w, h, t = 7 * s, 12 * s, 2 * s
    if ch == "/":
        for i in range(h):
            xo = x + (w - t) - (i * (w - t)) // (h - 1)
            cv.rect(xo, y + i, t, 1, c)
        return w + 2 * s
    seg = SEG[ch]
    hh = (h - t) // 2
    if "a" in seg: cv.rect(x + s, y, w - 2 * s, t, c)
    if "g" in seg: cv.rect(x + s, y + hh, w - 2 * s, t, c)
    if "d" in seg: cv.rect(x + s, y + h - t, w - 2 * s, t, c)
    if "f" in seg: cv.rect(x, y + s, t, hh, c)
    if "b" in seg: cv.rect(x + w - t, y + s, t, hh, c)
    if "e" in seg: cv.rect(x, y + hh + s, t, hh, c)
    if "c" in seg: cv.rect(x + w - t, y + hh + s, t, hh, c)
    return w + 2 * s


def number(cv, x, y, s_, c, s=1, shadow=None):
    for ch in s_:
        if shadow is not None:
            digit(cv, x + s, y + s, ch, shadow, s)
        x += digit(cv, x, y, ch, c, s)
    return x


def basket(cv, x, y, c, c2):
    """かごの印（実解像度 16x14）。"""
    cv.rect(x + 4, y, 8, 2, c); cv.rect(x + 2, y + 2, 2, 3, c); cv.rect(x + 12, y + 2, 2, 3, c)
    cv.rect(x, y + 5, 16, 2, c)
    for i in range(7):
        cv.rect(x + 1 + i // 3, y + 7 + i, 14 - 2 * (i // 3), 1, c2 if i % 2 else c)
    for xx_ in (4, 8, 11):
        cv.rect(x + xx_, y + 7, 1, 7, c)


def chevrons(cv, cx, cy, c, c2, n=2, w=12, t=3, gap=9):
    """浮上の印: 上向きの山形を重ねる（文字なし）。"""
    for k in range(n):
        y0 = cy - (n - 1) * gap // 2 + k * gap
        for i in range(w + 1):
            for j in range(t):
                cv.p(cx - i, y0 + i + j, c if k == 0 else c2)
                cv.p(cx + i, y0 + i + j, c if k == 0 else c2)


def button(cv, x, y, w, h, edge, glow=None, cut=8):
    """浮上ボタン: 世界を隠さないよう、中は市松の網で暗くするだけ。角は斜めに落とす。"""
    yy, xx = cv.grid()
    inside = (xx >= x) & (xx < x + w) & (yy >= y) & (yy < y + h)
    u = xx - x; v = yy - y
    inside &= (u + v >= cut) & ((w - 1 - u) + v >= cut) & (u + (h - 1 - v) >= cut) & ((w - 1 - u) + (h - 1 - v) >= cut)
    cv.a[inside & ((xx // 2 + yy // 2) % 2 == 0)] = C["K0"]
    inner = np.zeros_like(inside)
    inner[2:-2, 2:-2] = inside[2:-2, 2:-2] & inside[:-4, 2:-2] & inside[4:, 2:-2] & inside[2:-2, :-4] & inside[2:-2, 4:]
    cv.a[inside & ~inner] = edge
    if glow is not None:
        out = np.zeros_like(inside)
        out[2:-2, 2:-2] = inside[:-4, 2:-2] | inside[4:, 2:-2] | inside[2:-2, :-4] | inside[2:-2, 4:]
        cv.a[out & ~inside & ((xx + yy) % 2 == 0)] = glow


def hatch(x, y):
    return (x + y) % 6 < 3


# =====================================================================
def world_cores3():
    """岩棚の帯（中くらいの深さ）。160x120。"""
    rng = np.random.default_rng(55)
    W, H = 160, 120
    cv = Cv(W, H, C["B2"])
    yy, xx = cv.grid()
    d = yy / H
    v = 0.74 - d * 0.50
    s = xx - yy * 0.45
    for c0, wd in ((30, 7), (58, 4), (92, 9), (120, 5), (150, 8)):
        v += (np.abs(s - c0) < wd) * 0.07 * np.clip(1 - d * 1.6, 0, 1)
    far = steps_mask((H, W), rng, "floor", 86, 70, 100, step=(4, 10), jump=(-6, 7))
    v = np.where(far, v - 0.11, v)
    cv.ramp(v, SEA[:7], hard=2.2)
    # 岩: 左下の山、右の棚、海底
    rock = steps_mask((H, W), rng, "floor", 112, 108, 116, step=(4, 9), jump=(-2, 3))
    mound = steps_mask((H, W), rng, "floor", 92, 90, 118, step=(3, 6), jump=(1, 5))
    rock |= mound & (xx < 46)
    shelf = steps_mask((H, W), rng, "right", 126, 116, 140, step=(3, 6), jump=(-5, 6))
    rock |= shelf & (yy > 50) & (yy < 76)
    rock |= (xx > 150) & (yy > 40)
    draw_rock(cv, rock, v * 0.75 + 0.06, ROCK, rng, crack=C["K1"])
    for x in range(2, W, 4):
        col = np.nonzero(rock[:, x])[0]
        if len(col) and rng.random() < 0.55 and col[0] > 60:
            r = rng.random()
            if r < 0.6:
                seaweed(cv, rng, x, col[0] - 1, int(rng.integers(4, 11)), C["AL"], C["AD"])
            elif r < 0.85:
                coral(cv, rng, x, col[0] - 1, 3, C["WA"], C["PK"])
    for x in range(120, 150, 5):
        col = np.nonzero(rock[:, x])[0]
        if len(col) and 44 < col[0] < 60:
            seaweed(cv, rng, x, col[0] - 1, int(rng.integers(3, 7)), C["AL"], C["AD"])
    water = ~rock
    # 魚
    for (x, y, f) in ((22, 74, False), (8, 62, False), (34, 60, False)):
        cv.blit(S.AJI, x, y, flip=f)
    # 星もの（光る影と ?）
    sx, sy = 74, 86
    cv.lift(halo(xx, yy, sx + 8, sy + 6, 14, 1.8), SEA, mask=water)
    cv.blit(S.AKARIUO, sx, sy)
    cv.blit(S.QMARK, sx + 6, sy - 9)
    # 空気だまり
    ax, ay = 54, 104
    for (x, y, r) in ((ax, ay, 3), (ax + 6, ay - 4, 2), (ax - 4, ay - 5, 1), (ax + 2, ay - 9, 1), (ax + 9, ay + 2, 1)):
        bubble(cv, x, y, r)
    cv.hl(ax + 12, ax + 16, ay - 10, C["WH"]); cv.vl(ax + 14, ay - 12, ay - 8, C["WH"])
    # ねらった魚: 輪と、飛んでいく泡
    fx, fy = 110, 40
    cv.blit(S.TAI, fx - 10, fy - 6)
    target_ring(cv, fx, fy, 14, C["WH"], C["C2"])
    # 潜水士と泡
    dx, dy = 52, 22
    cv.blit(S.DIVER[0], dx, dy)
    for (x, y, r) in ((dx + 12, dy - 4, 1), (dx + 9, dy - 10, 0), (dx + 13, dy - 16, 1), (dx + 10, dy - 21, 0)):
        bubble(cv, x, y, r)
    for (x, y, r) in ((dx + 27, dy + 11, 1), (dx + 33, dy + 12, 2), (dx + 40, dy + 14, 3)):
        bubble(cv, x, y, r)
    for _ in range(40):
        x = int(rng.integers(0, W)); y = int(rng.integers(0, H))
        cur = cv.get(x, y)
        if cur in SEA[1:6] and not rock[y, x]:
            cv.p(x, y, SEA[SEA.index(cur) + 1])
    return cv


def mock_cores3():
    w = world_cores3()
    w.save("05a_cores3_world_160x120", 4)
    cv = upscale(w, 2)                      # 320x240 = 実機の解像度
    # (1)(2) 空気: 左端の縦の帯。上から 余裕 → 帰りの分（斜線） → 使った分（点）
    x0, y0, bw, bh = 3, 8, 6, 224
    spare, ret = 0.44, 0.27
    a = int(bh * spare); b = int(bh * (spare + ret))
    cv.rect(x0 - 1, y0 - 1, bw + 2, bh + 2, C["K0"])
    for j in range(bh):
        for i in range(bw):
            x, y = x0 + i, y0 + j
            if j < a:
                c = C["C1"] if i < 2 else C["B4"]
            elif j < b:
                c = C["LT"] if hatch(x, y) else C["OD"]
            else:
                c = C["B2"] if (i % 3 == 1 and j % 3 == 1) else C["K1"]
            cv.p(x, y, c)
    cv.rect(x0 - 1, y0 + a, bw + 4, 1, C["WH"])          # 余裕と帰りの分の境の刻み
    # (3) かご: 右上（変わったときに 2 秒だけ出る）
    basket(cv, 258, 8, C["CR"], C["G1"])
    number(cv, 279, 9, "3/6", C["CR"], 1, shadow=C["K0"])
    # (8) 浮上: 右下 64px。細く暗め
    button(cv, 250, 170, 64, 64, C["B3"])
    chevrons(cv, 282, 190, C["C1"], C["B4"])
    Image.fromarray(cv.a).save(os.path.join(OUT, "05a_cores3_dive_320x240.png"))
    cv.image(2).save(os.path.join(OUT, "05a_cores3_dive_320x240@2x.png"))
    print("05a_cores3_dive_320x240      colors=%d" % cv.ncolors())


# =====================================================================
def world_stopwatch():
    """発光峡谷の帯（深い）。232x232。円の外は使わないが、四隅まで描いておく。"""
    rng = np.random.default_rng(77)
    W, H = 232, 232
    cv = Cv(W, H, C["K1"])
    yy, xx = cv.grid()
    v = 0.36 - yy / H * 0.20
    v += halo(xx, yy, 178, 150, 80, 0.22)
    far = steps_mask((H, W), rng, "floor", 160, 140, 186, step=(4, 11), jump=(-8, 9))
    v = np.where(far, v - 0.09, v)
    cv.ramp(v, SEA[:5], hard=2.2)
    # ゆらぎ潮の幕（上の方に薄く）
    tx = rng.random(W)
    for x in range(20, 212):
        yc = int(40 + 6 * np.sin(x / 30.0) + 2 * np.sin(x / 8.0))
        L = int(6 + 5 * np.sin(x / 6.0) + 6 * tx[x])
        fade = min(1.0, (x - 20) / 40.0, (212 - x) / 40.0)
        for k in range(L):
            if tx[x] < (1 - k / L) * fade * 0.8:
                cv.p(x, yc + k, C["P1"])
        if tx[x] < fade:
            cv.p(x, yc, C["P2"])
    # 岩: 左の壁、海底、右下の棚
    rock = steps_mask((H, W), rng, "floor", 196, 188, 206, step=(4, 10), jump=(-3, 4))
    left = steps_mask((H, W), rng, "left", 34, 20, 58, step=(5, 12), jump=(-9, 10))
    rock |= left & (yy > 70)
    rock |= (steps_mask((H, W), rng, "right", 190, 176, 204, step=(4, 9), jump=(-6, 7)) & (yy > 168))
    ROCKD = [C[k] for k in ("K0", "K1", "B1", "B2", "B3", "C1")]
    draw_rock(cv, rock, v * 0.25 + 0.10, ROCKD[:4], rng, crack=C["K0"])
    water = ~rock
    for x in range(4, W, 5):
        col = np.nonzero(rock[:, x])[0]
        if len(col) and rng.random() < 0.4 and col[0] > 150:
            h = int(rng.integers(3, 8))
            if rng.random() < 0.5:
                cv.rect(x, col[0] - h, 3, h, C["P1"]); cv.vl(x, col[0] - h, col[0] - 1, C["P2"]); cv.p(x + 1, col[0] - h - 1, C["WH"])
            else:
                cv.vl(x, col[0] - h, col[0] - 1, C["B3"]); cv.p(x, col[0] - h, C["C2"])
    # ビーコン（右下の棚の上。まだ半分だけ灯っている）
    bx = 176
    col = np.nonzero(rock[:, bx + 8])[0]
    by = col[0] - 31
    g = halo(xx, yy, bx + 8, by + 3, 24, 2.0)
    cv.lift(g, SEA, mask=water); cv.lift(g * 0.6, ROCKD, mask=rock)
    pts = hex_pts(bx + 8, by + 3, 9); pts = pts + [pts[0]]
    for (p0, p1) in zip(pts[:-1], pts[1:]):
        n = max(abs(p1[0] - p0[0]), abs(p1[1] - p0[1]))
        for i in range(n):
            if (i // 2) % 2 == 0:
                cv.p(p0[0] + (p1[0] - p0[0]) * i // n, p0[1] + (p1[1] - p0[1]) * i // n, C["C1"])
    cv.blit(S.BEACON_ON, bx, by)
    # 魚
    for (x, y) in ((40, 100), (56, 110), (30, 116)):
        cv.blit(S.AJI, x, y)
    # 星もの
    sx, sy = 100, 132
    cv.lift(halo(xx, yy, sx + 16, sy + 8, 24, 1.8), SEA, mask=water)
    cv.blit(S.HOSHIEI, sx, sy)
    cv.blit(S.QMARK, sx + 16, sy - 9)
    for (x, y) in ((72, 152), (86, 164)):
        cv.lift(halo(xx, yy, x + 8, y + 6, 9, 1.3), SEA, mask=water)
        cv.blit(S.AKARIUO, x, y)
    # 空気だまり
    ax, ay = 150, 176
    for (x, y, r) in ((ax, ay, 3), (ax + 6, ay - 4, 2), (ax - 4, ay - 5, 1), (ax + 2, ay - 9, 1)):
        bubble(cv, x, y, r)
    cv.hl(ax + 10, ax + 14, ay - 10, C["WH"]); cv.vl(ax + 12, ay - 12, ay - 8, C["WH"])
    # ねらった魚と輪
    fx, fy = 166, 96
    cv.blit(S.TAKO, fx - 8, fy - 8)
    target_ring(cv, fx, fy, 14, C["WH"], C["C2"])
    # 潜水士（空気が少ない: 泡がまばら）
    dx, dy = 100, 58
    cv.blit(S.DIVER[2], dx, dy)
    for (x, y, r) in ((dx + 12, dy - 6, 0), (dx + 10, dy - 17, 1)):
        bubble(cv, x, y, r)
    for (x, y, r) in ((dx + 28, dy + 12, 1), (dx + 37, dy + 17, 2)):
        bubble(cv, x, y, r)
    for _ in range(90):
        x = int(rng.integers(0, W)); y = int(rng.integers(0, H))
        cur = cv.get(x, y)
        if cur in SEA[:4] and not rock[y, x]:
            cv.p(x, y, C["C2"] if rng.random() < 0.1 else SEA[SEA.index(cur) + 1])
    return cv


def mock_stopwatch():
    w = world_stopwatch()
    w.save("05b_stopwatch_world_232x232", 3)
    N, R = 466, 233
    cv = Cv(N, N, C["BK"])
    big = upscale(w, 2)
    cv.a[1:465, 1:465] = big.a
    yy, xx = cv.grid()
    dx = xx - (R - 0.5); dy = yy - (R - 0.5)
    rr = np.hypot(dx, dy)
    # (1)(2) 外周の弧: 12 時から時計回りに 余裕 → 帰りの分（斜線） → 使った分（点）
    # この図は「斜線まで 15 以内」の警告の段: 弧が太く明るく、数字が出て、浮上ボタンが光る
    spare, ret = 0.11, 0.33
    th = (np.arctan2(dx, -dy) / (2 * np.pi)) % 1.0
    band = (rr >= R - 12) & (rr < R - 3)
    cv.a[(rr >= R - 14) & (rr < R - 1)] = C["BK"]
    cv.a[band & (th < spare)] = C["C2"]
    cv.a[band & (th < spare) & (rr < R - 9)] = C["WH"]
    m = band & (th >= spare) & (th < spare + ret)
    stripe = ((th * 2 * np.pi * (R - 8) + (rr - (R - 12)) * 1.0) % 8) < 4
    cv.a[m & stripe] = C["LT"]; cv.a[m & ~stripe] = C["OD"]
    m = band & (th >= spare + ret)
    dot = (((th * 2 * np.pi * (R - 8)).astype(int) % 8) < 2) & (rr >= R - 9) & (rr < R - 6)
    cv.a[m] = C["K1"]; cv.a[m & dot] = C["B2"]
    # 境の刻み
    for f in (0.0, spare, spare + ret):
        tk = (np.abs(((th - f + 0.5) % 1.0) - 0.5) * 2 * np.pi * (R - 8) < 1.2) & (rr >= R - 16) & (rr < R - 1)
        cv.a[tk] = C["WH"]
    # 警告の数字と三角の印（上の端。短い語 1 つまで）
    tx_, ty_ = 233 - 30, 30
    for i in range(12):                              # 三角
        cv.rect(tx_ + 11 - i, ty_ + 2 + i * 2, 2 + i * 2, 2, C["WA"])
    cv.rect(tx_ + 10, ty_ + 10, 4, 8, C["K0"]); cv.rect(tx_ + 10, ty_ + 20, 4, 3, C["K0"])
    number(cv, tx_ + 32, ty_ + 2, "12", C["WH"], 2, shadow=C["K0"])
    # (3) かご: 左下
    basket(cv, 84, 318, C["CR"], C["G1"])
    number(cv, 106, 319, "3/6", C["CR"], 1, shadow=C["K0"])
    # (8) 浮上: 下の中央 80px。警告の段なので光る
    button(cv, 193, 352, 80, 80, C["C2"], glow=C["C1"], cut=10)
    chevrons(cv, 233, 374, C["WH"], C["C2"], w=14, t=4, gap=12)
    # 円の外は黒
    cv.a[rr >= R] = C["BK"]
    # 安全域（半径 217）の検査: HUD の四隅
    for (x, y) in ((193, 352), (272, 352), (193, 431), (272, 431), (84, 318), (140, 332), (tx_, ty_), (tx_ + 68, ty_ + 26)):
        assert np.hypot(x - 232.5, y - 232.5) <= 217, (x, y, np.hypot(x - 232.5, y - 232.5))
    Image.fromarray(cv.a).save(os.path.join(OUT, "05b_stopwatch_dive_466x466.png"))
    cv.image(2).save(os.path.join(OUT, "05b_stopwatch_dive_466x466@2x.png"))
    print("05b_stopwatch_dive_466x466   colors=%d" % cv.ncolors())


if __name__ == "__main__":
    mock_cores3()
    mock_stopwatch()
