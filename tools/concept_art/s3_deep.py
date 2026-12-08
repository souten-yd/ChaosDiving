"""3. 深い帯の潜水: 発光峡谷〜落星の近く（320x180）"""
import numpy as np
from px import Cv, C
import sprites as S
from world import bubble, sparkle, hexagon, hex_pts

W, H = 320, 180
SEA = [C[k] for k in ("K0", "K1", "B1", "B2", "B3", "B4", "C1", "C2")]
ROCK = [C[k] for k in ("K0", "K1", "B1", "B2", "B3", "C1")]
FAR = [C[k] for k in ("K0", "K1", "P0", "H1", "H2", "H3")]


def halo(xx, yy, x0, y0, R, lv, pw=1.6, sx=1.0, sy=1.0):
    dd = np.sqrt(((xx - x0) * sx) ** 2 + ((yy - y0) * sy) ** 2)
    return lv * np.clip(1 - dd / R, 0, 1) ** pw


def main():
    rng = np.random.default_rng(3303)
    cv = Cv(W, H, C["K0"])
    yy, xx = cv.grid()

    # ---------- 水の明るさ ----------
    v = 0.24 + 0.08 * (1 - yy / H)
    # 落星の裂け目から漏れる光が峡谷の水を照らす
    v += halo(xx, yy, 232, 84, 150, 0.74, pw=1.5, sx=1.0, sy=0.85)
    cv.ramp(v, SEA[:5], hard=2.2)

    # ---------- ゆらぎ潮: 光の幕（オーロラのように垂れる。船体の向こう側） ----------
    def veil(y0, A, Lw, ph, core, mid, vc, x0, x1, lmin, lmax):
        lens = rng.integers(lmin, lmax, size=W + 8).astype(float)
        lens = np.convolve(lens, np.ones(5) / 5, mode="same")
        tx = rng.random(W)
        for x in range(x0, x1):
            yc = int(y0 + A * np.sin(x / Lw + ph) + 2.5 * np.sin(x / 9.0 + ph * 2))
            fade = min(1.0, (x - x0) / 40.0, (x1 - x) / 40.0)
            L = max(3, int(lens[x] * (0.5 + 0.5 * fade)))
            for k in range(L):
                dens = (1 - k / L) ** 1.3 * fade
                if tx[x] < dens * 0.95:
                    cv.p(x, yc + k, C[mid] if (k < 2 + L // 6 and tx[x] < 0.45) else C[vc])
            if tx[x] < fade * 1.3:
                cv.p(x, yc, C[core]); cv.p(x, yc - 1, C[mid])
                if tx[x] < 0.25:
                    cv.p(x, yc - 2, C[vc])
    veil(20, 5, 60.0, 4.0, "P2", "P1", "P0", 70, 320, 8, 22)
    veil(40, 9, 46.0, 0.4, "C2", "C1", "B3", 20, 300, 10, 34)
    veil(64, 7, 34.0, 2.1, "P2", "P1", "P1", 0, 236, 8, 26)

    # ---------- 遠景: 落星の舳先（傾いた一枚岩のような船体） ----------
    prow = cv.poly_mask([(168, 180), (206, 62), (224, 22), (262, 22), (276, 60), (306, 180)])
    fin = cv.poly_mask([(262, 22), (290, 8), (296, 8), (276, 60)])
    hm = prow | fin
    # 光を背にした影。左の面だけ少し紫に明るい
    hv = 0.30 + (240 - xx) * 0.002 - (yy - 22) / 700.0
    hv = np.where(xx > 240, 0.16, hv)
    cv.ramp(hv, FAR[:4], mask=hm, hard=3.0)
    # 面の境の稜線・板の目地
    cv.line(240, 22, 240, 180, C["K1"])
    for y in range(40, 180, 17):
        for x in range(160, 310):
            if hm[y, x] and x != 240:
                cv.p(x, y + ((x - 240) // 14 if x > 240 else (240 - x) // 22), C["K1"])
    upm = np.zeros_like(hm); upm[1:] = hm[:-1]
    lft = np.zeros_like(hm); lft[:, 1:] = hm[:, :-1]
    cv.fill(hm & ~lft & (yy > 22), C["H3"]); cv.fill(hm & ~upm, C["GY"])
    # 裂け目（光が漏れる）: 折れ線
    crack = [(236, 34), (239, 50), (236, 62), (240, 78), (237, 92), (241, 108), (238, 124), (240, 142)]
    for (a, b) in zip(crack[:-1], crack[1:]):
        cv.line(a[0] - 1, a[1], b[0] - 1, b[1], C["P1"]); cv.line(a[0] + 1, a[1], b[0] + 1, b[1], C["C1"])
        cv.line(a[0], a[1], b[0], b[1], C["C2"])
    for (x, y) in ((239, 50), (240, 78), (241, 108)):
        cv.p(x, y, C["WH"]); cv.p(x, y + 1, C["WH"])
    # 窓の列（遠いので 1px）と六角の紋
    for y in range(46, 170, 11):
        for x in range(176, 300, 4):
            if hm[y, x] and abs(x - 240) > 7 and (x * 7 + y * 3) % 5 < 2:
                cv.p(x, y, C["C1"] if (x + y) % 3 else C["P2"])
    hexagon(cv, 222, 70, 5, C["P1"]); hexagon(cv, 222, 70, 3, C["C1"]); cv.p(222, 70, C["C2"])
    hexagon(cv, 258, 118, 5, C["P1"]); hexagon(cv, 258, 118, 3, C["P2"]); cv.p(258, 118, C["C2"])
    # 裂け目の光が水へにじむ
    g = halo(xx, yy, 238, 86, 30, 1.8, sx=2.0, sy=0.42)
    cv.lift(g, SEA, mask=~hm)
    cv.lift(halo(xx, yy, 238, 86, 12, 2.0, sx=1.0, sy=0.16), FAR, mask=hm)

    # ---------- 中景の岩柱（柱状の岩。1 段だけ明るい縁） ----------
    def columns(x0, x1, base, hmin, hmax, wmin, wmax, body, rim, capglow=0.0):
        x = x0
        tops = []
        while x < x1:
            w = int(rng.integers(wmin, wmax))
            h = int(rng.integers(hmin, hmax))
            cv.rect(x, base - h, w, H - base + h, body)
            cv.vl(x, base - h, H, rim)
            cv.hl(x, x + w - 1, base - h, rim)
            tops.append((x, base - h, w))
            x += w
        return tops
    columns(40, 200, 156, 2, 26, 5, 11, C["B1"], C["B2"])       # 奥
    columns(52, 150, 162, 8, 46, 5, 10, C["K1"], C["B1"])        # 手前
    columns(268, 320, 150, 20, 80, 5, 10, C["K1"], C["B1"])

    # ---------- 近景: 両側の壁と海底 ----------
    rock = np.zeros((H, W), bool)
    xl = 46
    y = 0
    while y < H:                      # 左の壁
        L = int(rng.integers(5, 14))
        rock[y:y + L, :xl] = True
        y += L
        xl = int(np.clip(xl + rng.integers(-9, 10), 22, 58))
        if 100 < y < 118:
            xl = 86                   # ビーコンの棚
        elif y >= 118:
            xl = int(np.clip(xl, 70, 100)) + 3
    xr = 286
    y = 0
    while y < H:                      # 右の壁
        L = int(rng.integers(6, 16))
        rock[y:y + L, xr:] = True
        y += L
        xr = int(np.clip(xr + rng.integers(-8, 9), 272, 304))
    x = 0
    fy = 164
    while x < W:                      # 海底
        L = int(rng.integers(4, 10))
        rock[fy:, x:x + L] = True
        x += L
        fy = int(np.clip(fy + rng.integers(-3, 4), 156, 172))
    up = np.zeros_like(rock); up[1:] = rock[:-1]
    rg = np.zeros_like(rock); rg[:, :-1] = rock[:, 1:]
    lf = np.zeros_like(rock); lf[:, 1:] = rock[:, :-1]
    edge = rock & (~up | ~rg | ~lf)
    rv = np.full((H, W), 0.03) + rng.random((H, W)) * 0.05
    rv = np.where(edge, 0.30, rv)
    cv.ramp(rv, ROCK[:4], mask=rock, hard=3.0)
    # 柱状の割れ目
    for x in range(0, W, 1):
        if (x * 13) % 7 == 0:
            for y in range(H):
                if rock[y, x] and not edge[y, x] and ((y + x * 5) // 23) % 2 == 0:
                    cv.p(x, y, C["K1"])

    # 星の光がしみた岩の筋（割れ目が青く光る）
    for _ in range(26):
        x = int(rng.integers(0, W)); y = int(rng.integers(10, H - 4))
        if not rock[y, x] or edge[y, x]:
            continue
        for i in range(int(rng.integers(4, 12))):
            if not (0 <= x < W and 0 <= y < H and rock[y, x]):
                break
            cv.p(x, y, C["B3"] if i % 4 else C["C1"])
            r = rng.random()
            if r < 0.6: y += 1
            elif r < 0.8: x += 1
            else: x -= 1
    # 光る結晶（六角柱の束）と房
    def crystal(x, y, h, c1, c2, c3):
        cv.rect(x, y - h, 3, h, c1); cv.vl(x, y - h, y - 1, c2); cv.p(x + 1, y - h - 1, c2); cv.p(x + 1, y - h, c3)
    for x in range(2, W - 2, 1):
        col = np.nonzero(rock[:, x])[0]
        if not len(col):
            continue
        yt = col[0] if col[0] > 100 else None
        if yt and rng.random() < 0.10 and not (60 < x < 100):
            kind = rng.random()
            if kind < 0.5:
                h = int(rng.integers(3, 9))
                crystal(x, yt, h, C["P1"], C["P2"], C["WH"])
                if rng.random() < 0.6:
                    crystal(x + 3, yt, max(2, h - 3), C["B3"], C["C1"], C["C2"])
            else:
                for k in range(int(rng.integers(2, 5))):
                    hh = int(rng.integers(3, 8))
                    cv.vl(x + k * 2, yt - hh, yt - 1, C["B3"]); cv.p(x + k * 2, yt - hh, C["C2"])
    # 壁から生える光の房
    for (x, y, d) in ((44, 26, 1), (40, 64, 1), (52, 80, 1), (292, 44, -1), (300, 96, -1), (286, 122, -1), (30, 48, 1)):
        for k in range(3):
            xx_ = x + d * k * 2
            if 0 <= xx_ < W:
                cv.p(xx_, y + k, C["C1"]); cv.p(xx_ + d, y + k, C["C2"] if k == 2 else C["B3"])

    # 手前の大きな結晶（六角柱。明るい面・暗い面・白い稜）
    def prism(x, yb, w, h, lean, cl, cd, ce):
        for i in range(h):
            xo = x + (lean * i) // h
            cv.hl(xo, xo + w - 1, yb - i, cd)
            cv.hl(xo, xo + w // 2 - 1, yb - i, cl)
            cv.p(xo + w // 2, yb - i, ce if i % 5 else cl)
        xo = x + lean
        for j in range(w // 2 + 1):
            cv.hl(xo + j, xo + w - 1 - j, yb - h - j, cl)
        cv.p(xo + w // 2, yb - h - w // 2, ce)
    for (x, yb, w, h, lean, pal) in (
        (6, 180, 9, 34, 5, "p"), (18, 180, 7, 22, -3, "c"), (26, 180, 5, 13, 2, "p"),
        (292, 180, 9, 40, -6, "c"), (304, 180, 7, 26, 3, "p"), (282, 180, 5, 16, -2, "p"), (236, 180, 5, 10, 2, "c"),
    ):
        if pal == "p":
            prism(x, yb, w, h, lean, C["P2"], C["P1"], C["WH"])
        else:
            prism(x, yb, w, h, lean, C["C1"], C["B3"], C["WH"])

    # ---------- ビーコン（灯っている）と六角の波紋 ----------
    bx = 60
    ys = np.nonzero(rock[:, bx + 8])[0]; ys = ys[ys > 90]
    by_ = ys[0] - 31
    gb = halo(xx, yy, bx + 8, by_ + 3, 26, 2.2)
    cv.lift(gb, SEA, mask=~rock & ~hm)
    cv.lift(gb * 0.5, ROCK, mask=rock & edge)
    for h_, c in ((7, "C2"), (12, "C1"), (18, "B3")):
        pts = hex_pts(bx + 8, by_ + 3, h_)
        pts = pts + [pts[0]]
        for (a, b) in zip(pts[:-1], pts[1:]):
            n = max(abs(b[0] - a[0]), abs(b[1] - a[1]))
            for i in range(n):
                if (i // 2) % 2 == 0 or h_ == 7:
                    px_ = a[0] + (b[0] - a[0]) * i // n; py_ = a[1] + (b[1] - a[1]) * i // n
                    if 0 <= px_ < W and 0 <= py_ < H and not rock[py_, px_]:
                        cv.p(px_, py_, C[c])
    for y in range(by_ - 34, by_ - 9, 3):
        cv.p(bx + 8, y, C["C2"] if (y // 3) % 2 else C["C1"])
    cv.blit(S.BEACON_ON, bx, by_)
    # 空気だまり（棚の下にたまった泡）
    for (x, y, r) in ((98, by_ + 24, 3), (104, by_ + 19, 2), (95, by_ + 17, 1), (101, by_ + 12, 1), (106, by_ + 26, 1)):
        bubble(cv, x, y, r)

    # ---------- 星もの ----------
    rx, ry = 150, 52
    cv.lift(halo(xx, yy, rx + 16, ry + 8, 20, 1.4), SEA, mask=~rock & ~hm)
    cv.blit(S.HOSHIEI, rx, ry)
    for i in range(6):
        cv.p(rx - 4 - i * 4, ry + 7 + (i % 2), C["C1"] if i < 3 else C["B3"])
    for (x, y, f) in ((176, 118, False), (196, 108, False), (160, 130, False), (214, 126, True), (188, 138, False)):
        cv.lift(halo(xx, yy, x + 8, y + 6, 9, 1.3), SEA, mask=~rock & ~hm)
        cv.blit(S.AKARIUO, x, y, flip=f)
    cv.blit(S.QMARK, 201, 99)

    # ---------- 潜水士（頭の灯りが前を照らす） ----------
    dx, dy = 104, 70
    with np.errstate(divide="ignore", invalid="ignore"):
        cone = np.clip(1 - np.abs((yy - dy - 5) - (xx - dx - 22) * 0.18) / (3 + (xx - dx - 22) * 0.30), 0, 1) * (xx > dx + 21) * np.clip(1 - (xx - dx - 22) / 46.0, 0, 1)
    cone = np.nan_to_num(cone)
    cv.lift(cone * 1.7, SEA, mask=~rock & ~hm)
    cv.blit(S.DIVER[2], dx, dy)
    cv.p(dx + 22, dy + 4, C["LT"]); cv.p(dx + 22, dy + 5, C["WH"])
    for (x, y, r) in ((dx + 12, dy - 5, 1), (dx + 9, dy - 12, 0), (dx + 13, dy - 19, 2), (dx + 10, dy - 28, 0), (dx + 14, dy - 37, 1), (dx + 11, dy - 49, 0)):
        bubble(cv, x, y, r)

    # ---------- ただよう光の粒 ----------
    for _ in range(150):
        x = int(rng.integers(0, W)); y = int(rng.integers(0, H))
        if rock[y, x] or hm[y, x]:
            continue
        cur = cv.get(x, y)
        if cur in SEA[:5]:
            r = rng.random()
            cv.p(x, y, C["C2"] if r < 0.12 else C["P2"] if r < 0.22 else SEA[min(5, SEA.index(cur) + 1)])
    cv.save("03_deep_canyon", 4)


if __name__ == "__main__":
    main()
