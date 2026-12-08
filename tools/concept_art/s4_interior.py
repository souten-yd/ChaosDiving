"""4. 落星の施設の区画をウキが進む（放置遠征のイメージ、320x180）"""
import numpy as np
from px import Cv, C
import sprites as S
from world import bubble, sparkle, hexagon, hex_pts, hex_grid, circuit, seaweed

W, H = 320, 180
CEIL, FLOOR = 34, 142
WALL = [C[k] for k in ("K0", "H0", "H1", "H2", "H3", "C1", "C2")]
CORE = [C[k] for k in ("K0", "P0", "P1", "P2", "C1", "C2", "WH")]


def hexdist(xx, yy, cx, cy):
    """六角の距離（上下が水平の六角。等しい値の線が六角になる）。"""
    dx = np.abs(xx - cx); dy = np.abs(yy - cy)
    return np.maximum(dy, (dx + dy) / 2.0)


def main():
    rng = np.random.default_rng(4404)
    cv = Cv(W, H, C["K0"])
    yy, xx = cv.grid()

    # ---------- 奥の壁（装甲板） ----------
    wv = 0.36 - np.abs(yy - 88) / 260.0 + ((xx // 40) % 2) * 0.03
    cv.ramp(wv, WALL[:4], hard=3.0)
    allm = np.ones((H, W), bool)
    seam = Cv(W, H, (0, 0, 0)); hex_grid(seam, allm, 10, (255, 255, 255), ox=0, oy=8)
    cv.fill((seam.a[..., 0] > 0) & (yy > CEIL) & (yy < FLOOR), C["H0"])
    for x in range(0, W, 40):
        cv.vl(x, CEIL, FLOOR, C["K0"]); cv.vl(x + 1, CEIL, FLOOR, C["H2"])

    # ---------- 大窓の向こう: 炉心の間 ----------
    wx, wy, wh = 192, 88, 36
    win = cv.poly_mask(hex_pts(wx, wy, wh))
    hd = hexdist(xx, yy, wx + 6, wy - 2)
    ang = np.arctan2(yy - (wy - 2), xx - (wx + 6))
    rays = (np.cos(ang * 6) > 0.72) * 0.10
    cvv = np.clip(1 - hd / 62.0, 0, 1) ** 1.25 * 0.72 + rays * np.clip(1 - hd / 70.0, 0, 1)
    cv.ramp(cvv, CORE[:5], mask=win, hard=2.4)
    # 奥の柱（遠い影）
    for x0, w_ in ((wx - 52, 7), (wx - 30, 5), (wx + 36, 6), (wx + 54, 8)):
        m = win & (xx >= x0) & (xx < x0 + w_)
        cv.fill(m, C["K0"]); cv.fill(m & (xx == x0), C["P1"])
    # 炉心: 入れ子の六角と支えの梁
    ccx, ccy = wx + 6, wy - 2
    for (a, b) in (((ccx - 60, ccy - 30), (ccx + 60, ccy + 30)), ((ccx - 60, ccy + 30), (ccx + 60, ccy - 30))):
        tmp = Cv(W, H, (0, 0, 0)); tmp.line(a[0], a[1], b[0], b[1], (255, 255, 255))
        cv.fill((tmp.a[..., 0] > 0) & win & (hd > 15), C["P0"])
    pts = hex_pts(ccx, ccy, 14)
    for i, (a, b) in enumerate(zip(pts, pts[1:] + pts[:1])):      # 欠けた外輪
        if i in (1, 4):
            continue
        cv.line(a[0], a[1], b[0], b[1], C["P2"])
    hexagon(cv, ccx, ccy, 9, C["C1"])
    hexagon(cv, ccx, ccy, 6, C["C2"], fill=C["C1"])
    hexagon(cv, ccx, ccy, 3, C["WH"], fill=C["WH"])
    cv.rect(ccx - 3, ccy - 1, 7, 3, C["WH"])
    for d in (20, 27):
        cv.p(ccx, ccy - d, C["C2"]); cv.p(ccx, ccy + d, C["C2"])
    for (x, y) in ((ccx - 31, ccy - 9), (ccx + 28, ccy + 12), (ccx - 18, ccy + 22), (ccx + 21, ccy - 19), (ccx + 40, ccy - 3)):
        if win[y, x]:
            cv.p(x, y, C["C2"]); cv.p(x + 1, y, C["P2"])
    # 窓の枠（落星の金の象嵌）
    for h_, c in ((wh, "K0"), (wh + 1, "G1"), (wh + 2, "H3"), (wh + 3, "H1"), (wh + 4, "K0")):
        hexagon(cv, wx, wy, h_, C[c])
    for i, p_ in enumerate(hex_pts(wx, wy, wh + 2)):
        cv.rect(p_[0] - 1, p_[1] - 1, 3, 3, C["G1"]); cv.p(p_[0], p_[1], C["WH"] if i % 2 == 0 else C["G0"])

    # 左の小窓（消えている）と右の小窓（弱く灯る）
    for (x, y, lit) in ((48, 82, False),):
        hexagon(cv, x, y, 12, C["H3"], fill=C["K0"])
        hexagon(cv, x, y, 13, C["G0"])
        hexagon(cv, x, y, 8, C["P1"] if lit else C["H1"], fill=C["P0"] if lit else C["K0"])
        cv.p(x, y, C["C2"] if lit else C["H2"])
        if lit:
            hexagon(cv, x, y, 4, C["P2"]); cv.rect(x - 1, y, 3, 1, C["C2"])
        else:                                   # ひび
            cv.path([(x - 8, y - 6), (x - 2, y - 1), (x - 4, y + 3), (x + 3, y + 8)], C["H2"])

    # ---------- 壁の回路 ----------
    wallm = (yy > CEIL + 4) & (yy < FLOOR - 4) & ~cv.poly_mask(hex_pts(wx, wy, wh + 6)) & ~cv.poly_mask(hex_pts(48, 82, 15))
    for (sx, sy, dirs, n, c, nd) in (
        (wx + wh * 2 + 6, wy, [(1, 0), (1, 1), (1, 0), (0, 1)], 7, "C1", "C2"),
        (wx - wh * 2 - 6, wy, [(-1, 0), (-1, -1), (-1, 0), (0, -1)], 8, "C1", "C2"),
        (wx - wh - 4, wy - wh - 2, [(-1, -1), (-1, 0), (0, -1)], 5, "P1", "P2"),
        (wx + wh + 4, wy + wh + 2, [(1, 1), (1, 0), (0, 1)], 5, "P1", "P2"),
        (10, 118, [(1, 0), (1, -1), (1, 0), (0, -1)], 7, "H3", "GY"),        # 死んだ回路
        (100, 124, [(-1, 0), (-1, 1), (0, 1)], 4, "H3", "GY"),
        (96, 52, [(1, 0), (0, 1), (-1, 1)], 4, "C1", "C2"),
    ):
        circuit(cv, rng, sx, sy, n, C[c], node=C[nd], mask=wallm, dirs=dirs, seg=(4, 12))
    # 落星の文字（幾何の印）が並ぶ板
    gx, gy = 16, 46
    cv.rect(gx - 2, gy - 2, 62, 11, C["K0"]); cv.box(gx - 3, gy - 3, 64, 13, C["H3"])
    for i in range(9):
        x = gx + i * 6 + 2
        k = (i * 5 + 3) % 6
        c = C["C1"] if i < 6 else C["H2"]
        if k == 0: cv.box(x, gy + 1, 4, 5, c)
        elif k == 1: cv.vl(x + 1, gy, gy + 6, c); cv.hl(x, x + 3, gy + 3, c)
        elif k == 2: cv.line(x, gy + 6, x + 3, gy, c); cv.p(x + 3, gy + 6, c)
        elif k == 3: cv.hl(x, x + 3, gy, c); cv.hl(x, x + 3, gy + 6, c); cv.p(x + 1, gy + 3, c)
        elif k == 4: cv.path([(x, gy + 3), (x + 2, gy), (x + 4, gy + 3), (x + 2, gy + 6), (x, gy + 3)], c)
        else: cv.vl(x, gy, gy + 6, c); cv.vl(x + 3, gy + 2, gy + 6, c)

    # ---------- 炉心の光が部屋へ漏れる ----------
    g = np.clip(1 - hexdist(xx, yy, ccx, ccy) / 86.0, 0, 1) ** 1.5 * 2.3
    cv.lift(g, WALL, mask=~win & (yy > CEIL) & (yy < FLOOR))

    # ---------- 天井と床（導管） ----------
    cv.rect(0, 0, W, CEIL, C["K0"]); cv.rect(0, FLOOR, W, H - FLOOR, C["K0"])
    cv.rect(0, CEIL - 4, W, 4, C["H1"]); cv.hl(0, W, CEIL - 1, C["H3"]); cv.hl(0, W, CEIL - 4, C["H0"])
    cv.rect(0, FLOOR, W, 5, C["H2"]); cv.hl(0, W, FLOOR, C["GY"]); cv.hl(0, W, FLOOR + 4, C["H0"])
    cv.rect(0, FLOOR + 5, W, 12, C["H0"])
    for x in range(0, W, 20):                         # 床板の継ぎ目（45 度）
        cv.line(x, FLOOR + 5, x + 6, FLOOR + 16, C["K0"]); cv.p(x + 10, FLOOR + 2, C["H0"])
    # 床の光の帯: 炉心に近い所だけ生きている
    for x in range(4, W - 4, 2):
        on = abs(x - ccx) < 70 or (x // 16) % 5 == 0
        cv.p(x, FLOOR + 2, C["C2"] if (on and abs(x - ccx) < 30) else C["C1"] if on else C["H1"])
    # 天井の導管: 太い管と止め金
    cv.rect(0, 8, W, 6, C["H1"]); cv.hl(0, W, 8, C["H2"]); cv.hl(0, W, 13, C["K0"])
    cv.rect(0, 18, W, 3, C["H0"]); cv.hl(0, W, 18, C["H1"])
    for x in range(12, W, 44):
        cv.rect(x, 6, 5, 10, C["H2"]); cv.vl(x, 6, 15, C["H3"]); cv.rect(x + 1, 10, 3, 2, C["G1"])
    for x in range(0, W, 3):
        if (x // 24) % 3 != 1:
            cv.p(x, 19, C["P1"] if (x // 3) % 4 else C["P2"])
    # 肋材（六角の半分のような斜めの梁）
    for rx in (0, 100, 280, 316):
        cv.poly([(rx - 4, CEIL), (rx + 8, CEIL), (rx + 8, CEIL + 10), (rx + 4, CEIL + 16), (rx, CEIL + 16), (rx - 4, CEIL + 10)], C["H0"])
        cv.poly([(rx - 4, FLOOR), (rx + 8, FLOOR), (rx + 8, FLOOR - 8), (rx + 4, FLOOR - 14), (rx, FLOOR - 14), (rx - 4, FLOOR - 8)], C["H0"])
        cv.rect(rx, CEIL + 16, 4, FLOOR - CEIL - 30, C["H0"])
        cv.vl(rx, CEIL + 16, FLOOR - 15, C["H3"]); cv.vl(rx + 3, CEIL + 16, FLOOR - 15, C["K0"])
        cv.line(rx - 4, CEIL + 10, rx, CEIL + 16, C["H3"]); cv.line(rx - 4, FLOOR - 8, rx, FLOOR - 14, C["H3"])
        cv.vl(rx + 1, CEIL + 22, FLOOR - 22, C["G0"])
        for y in range(CEIL + 24, FLOOR - 22, 12):
            cv.p(rx + 1, y, C["G1"])

    # ---------- 障害: 光の格子（まだ生きている防壁） ----------
    fx = 300
    cv.poly([(fx - 4, CEIL), (fx + 5, CEIL), (fx + 3, CEIL + 6), (fx - 2, CEIL + 6)], C["H3"]); cv.rect(fx - 1, CEIL + 6, 3, 2, C["P2"])
    cv.poly([(fx - 4, FLOOR), (fx + 5, FLOOR), (fx + 3, FLOOR - 6), (fx - 2, FLOOR - 6)], C["H3"]); cv.rect(fx - 1, FLOOR - 8, 3, 2, C["P2"])
    for y in range(CEIL + 8, FLOOR - 8):
        ph = (y // 3) % 4
        cv.p(fx, y, C["WH"] if ph == 0 else C["P2"])
        if ph in (0, 1):
            cv.p(fx - 2, y, C["P1"]); cv.p(fx + 2, y, C["P1"])
        if ph == 0 and (y // 12) % 2 == 0:
            cv.hl(fx - 4, fx + 4, y, C["P2"]); cv.p(fx, y, C["WH"])
    gb = np.clip(1 - np.abs(xx - fx) / 14.0, 0, 1) * 1.2
    PW = [C["K0"], C["H0"], C["H1"], C["P1"], C["P2"]]
    cv.lift(gb, PW, mask=(yy > CEIL) & (yy < FLOOR))

    # ---------- 海の時間（藻・貝・ただよう物） ----------
    for x in range(6, W, 7):
        r = rng.random()
        if r < 0.45 and not (fx - 8 < x < fx + 8):
            seaweed(cv, rng, x, FLOOR - 1, int(rng.integers(4, 15)), C["AD"], C["H1"])
        elif r < 0.6:
            cv.p(x, FLOOR - 1, C["GD"]); cv.p(x + 1, FLOOR - 1, C["GY"]); cv.p(x, FLOOR - 2, C["GD"])
    for x in range(10, W, 13):                         # 天井から垂れる
        if rng.random() < 0.5:
            L = int(rng.integers(3, 11))
            for i in range(L):
                cv.p(x + (1 if (i // 3) % 2 else 0), CEIL + i, C["AD"])
    # 壊れた板と、落ちている部品（落星の金）
    cv.poly([(14, FLOOR - 1), (22, FLOOR - 9), (36, FLOOR - 6), (40, FLOOR - 1)], C["H1"]); cv.line(14, FLOOR - 1, 22, FLOOR - 9, C["H3"]); cv.line(22, FLOOR - 9, 36, FLOOR - 6, C["GY"])
    cv.ring(126, FLOOR - 5, 4, C["G1"]); cv.ring(126, FLOOR - 5, 2, C["G0"]); cv.p(126, FLOOR - 10, C["G1"]); cv.p(121, FLOOR - 5, C["G1"]); cv.p(131, FLOOR - 5, C["G1"]); cv.p(123, FLOOR - 8, C["G1"]); cv.p(129, FLOOR - 8, C["G1"])

    # ---------- 記録片（浮いている小さな板） ----------
    px_, py_ = 158, 104
    cv.lift(np.clip(1 - np.hypot(xx - px_, yy - py_) / 12.0, 0, 1) * 1.6, WALL, mask=~win)
    cv.poly([(px_ - 3, py_), (px_, py_ - 4), (px_ + 3, py_), (px_, py_ + 4)], C["C1"])
    cv.line(px_ - 3, py_, px_, py_ - 4, C["WH"]); cv.p(px_, py_, C["WH"]); cv.p(px_ + 1, py_ + 1, C["C2"])
    sparkle(cv, px_ + 6, py_ - 6); cv.p(px_ - 6, py_ + 5, C["C2"])

    # ---------- ウキ（灯りで先を探る） ----------
    ux, uy = 66, 92
    with np.errstate(divide="ignore", invalid="ignore"):
        cone = np.clip(1 - np.abs((yy - uy - 9) + (xx - ux - 22) * 0.05) / (3 + (xx - ux - 22) * 0.26), 0, 1) * (xx > ux + 21) * np.clip(1 - (xx - ux - 22) / 80.0, 0, 1)
    cone = np.nan_to_num(cone)
    cv.lift(cone * 2.4, WALL, mask=(yy > CEIL) & (yy < FLOOR) & ~win)
    cv.lift(cone * 1.2, CORE, mask=win)
    cv.blit(S.UKI[0], ux, uy)
    for (x, y, r) in ((ux - 5, uy + 8, 1), (ux - 11, uy + 5, 0), (ux - 16, uy + 9, 1), (ux - 24, uy + 6, 0), (ux - 31, uy + 4, 0)):
        bubble(cv, x, y, r)
    # 探査の点線（これから進む道）
    for i, x in enumerate(range(ux + 30, px_ - 8, 4)):
        cv.p(x, uy + 9 + (i // 6), C["WH"] if i % 2 else C["C2"])

    # 星ものの稚魚が窓の前を横切る
    cv.blit(S.AKARIUO, 238, 116, flip=True)
    # ただよう粒
    for _ in range(110):
        x = int(rng.integers(0, W)); y = int(rng.integers(CEIL + 2, FLOOR - 2))
        cur = cv.get(x, y)
        if cur in WALL[:4]:
            cv.p(x, y, WALL[min(5, WALL.index(cur) + 2)])

    # ---------- 手前の影（奥行き） ----------
    cv.poly([(0, H), (0, 150), (14, 150), (22, 158), (40, 158), (48, 166), (90, 166), (96, H)], C["K0"])
    cv.poly([(W, H), (W, 146), (300, 146), (292, 154), (270, 154), (262, 164), (230, 164), (224, H)], C["K0"])
    cv.line(0, 150, 14, 150, C["H1"]); cv.line(14, 150, 22, 158, C["H1"]); cv.line(22, 158, 40, 158, C["H1"])
    cv.line(300, 146, W, 146, C["H1"]); cv.line(292, 154, 300, 146, C["H1"]); cv.line(270, 154, 292, 154, C["H1"])
    # ---------- 遠征の道のり（放置のあいだに進む区画。済み・今・この先・防壁・宝） ----------
    ry = 172
    nodes = [(108, "done"), (134, "done"), (160, "now"), (186, "todo"), (212, "goal")]
    for (x0, k0), (x1, k1) in zip(nodes[:-1], nodes[1:]):
        for x in range(x0 + 4, x1 - 3):
            if k1 in ("done", "now"):
                cv.p(x, ry, C["C1"])
            elif x % 3 == 0:
                cv.p(x, ry, C["H3"])
    for (x, k) in nodes:
        if k == "done":
            hexagon(cv, x, ry, 2, C["C1"], fill=C["C1"])
        elif k == "now":
            hexagon(cv, x, ry, 2, C["WH"], fill=C["C2"]); cv.p(x, ry - 5, C["WH"]); cv.hl(x - 1, x + 1, ry - 6, C["WH"])
        elif k == "todo":
            hexagon(cv, x, ry, 2, C["H3"])
        else:
            cv.path([(x - 3, ry), (x, ry - 3), (x + 3, ry), (x, ry + 3), (x - 3, ry)], C["G1"]); cv.p(x, ry, C["WH"])
    cv.vl(199, ry - 3, ry + 3, C["P2"]); cv.p(198, ry - 3, C["P2"]); cv.p(200, ry + 3, C["P2"])
    cv.save("04_starfall_interior", 4)


if __name__ == "__main__":
    main()
