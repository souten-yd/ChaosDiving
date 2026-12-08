"""2. 港と寿司屋「泡や」（夕方前の明るい港、320x180）"""
import numpy as np
from px import Cv, C
import sprites as S
from world import sparkle

W, H = 320, 180
GROUND = 138      # 岸壁・桟橋の上面
HORIZON = 104
FRONT = 158       # 手前の水面


def cloud(cv, x, y, parts):
    m = np.zeros((H, W), bool)
    for dx, dy, r in parts:
        m |= cv.disc_mask(x + dx, y + dy, r)
    yy, xx = cv.grid()
    m &= yy <= y + 2
    cv.fill(m, C["WH"])
    low = m & (yy >= y)
    cv.fill(low, C["D1"])
    cv.stipple(m & (yy == y - 1), C["D1"], 0.5)


def main():
    rng = np.random.default_rng(1208)
    cv = Cv(W, H, C["D0"])
    yy, xx = cv.grid()
    # 空: 上は水色、水平線へ向かって黄みがかる（日が傾きはじめ）
    sky = [C["D0"], C["D1"], C["CR"], C["LT"]]
    cv.ramp(np.clip((yy - 8) / 100.0, 0, 1) ** 1.3, sky, hard=2.4)
    cloud(cv, 196, 40, [(0, 0, 7), (9, -3, 9), (20, 0, 7), (-8, 2, 4), (28, 2, 4)])
    cloud(cv, 268, 62, [(0, 0, 5), (7, -2, 6), (15, 0, 5), (22, 2, 3)])
    cloud(cv, 30, 30, [(0, 0, 6), (8, -3, 8), (18, -1, 7), (27, 1, 4)])
    cloud(cv, 120, 20, [(0, 0, 4), (6, -1, 5), (12, 1, 3)])
    for g in ((150, 52), (226, 70), (172, 30)):
        cv.blit(S.GULL, *g)

    # 遠い海と岬
    sea = [C["B3"], C["B4"], C["C1"], C["C2"]]
    cv.ramp(np.clip((yy - HORIZON) / float(H - HORIZON), 0, 1) ** 0.8 * 0.95, [C["C1"], C["B4"], C["B3"], C["B2"]], mask=(yy >= HORIZON), hard=2.2)
    for _ in range(110):
        x = int(rng.integers(120, W)); y = int(rng.integers(HORIZON + 1, GROUND - 2))
        L = int(rng.integers(2, 6))
        cv.hl(x, x + L, y, C["C2"] if rng.random() < 0.55 else C["WH"])
    cv.hl(0, W, HORIZON, C["C2"])
    for x in range(262, W):                         # 岬
        h = int(4 + (x - 262) * 0.22 + (1 if (x // 5) % 2 else 0))
        cv.vl(x, HORIZON - h, HORIZON, C["AD"])
        cv.p(x, HORIZON - h, C["AL"])
    cv.rect(300, HORIZON - 30, 5, 16, C["WH"]); cv.rect(300, HORIZON - 24, 5, 3, C["WA"]); cv.rect(299, HORIZON - 33, 7, 3, C["TL"])
    cv.rect(301, HORIZON - 32, 3, 1, C["LT"]); cv.vl(304, HORIZON - 30, HORIZON - 15, C["D1"])

    # 裏山（左）: 段々の緑と家
    hill = np.zeros((H, W), bool)
    for x in range(0, 214):
        top = 58 + int(0.0016 * (x - 40) ** 2) + int(3 * np.sin(x / 9.0)) + (x // 6 % 2)
        hill[top:GROUND, x] = True
    cv.fill(hill, C["AL"])
    cv.stipple(hill & (yy > 92), C["AD"], 0.5)
    upm = np.zeros_like(hill); upm[1:] = hill[:-1]
    cv.fill(hill & ~upm, C["LT"])
    for _ in range(46):                             # 木のかたまり
        x = int(rng.integers(0, 205)); y = int(rng.integers(64, 128))
        if hill[y - 4, x]:
            r = int(rng.integers(2, 5))
            cv.disc(x, y, r, C["AD"]); cv.p(x - 1, y - r + 1, C["AL"]); cv.p(x, y - r, C["AL"])
    for (x, y, rc) in ((168, 96, "WA"), (184, 104, "TL"), (10, 74, "TL"), (158, 80, "TL")):   # 家
        cv.rect(x, y, 9, 6, C["CR"]); cv.rect(x - 1, y - 3, 11, 3, C[rc]); cv.rect(x + 2, y + 2, 2, 2, C["B3"]); cv.rect(x + 6, y + 3, 2, 3, C["WK"])
    # 山の上の小さな鳥居
    cv.rect(96, 51, 1, 6, C["WA"]); cv.rect(101, 51, 1, 6, C["WA"]); cv.hl(94, 103, 51, C["WA"]); cv.hl(95, 102, 53, C["WA"])

    # ---------- 桟橋（右）と舟 ----------
    # 舟（桟橋の向こう）
    bx = 196
    cv.poly([(bx - 4, 127), (bx + 34, 127), (bx + 29, 135), (bx + 1, 135)], C["WD"])
    cv.hl(bx - 4, bx + 34, 127, C["CR"]); cv.hl(bx - 3, bx + 33, 128, C["WA"]); cv.hl(bx, bx + 30, 133, C["WK"])
    cv.rect(bx + 22, 122, 7, 5, C["G1"]); cv.box(bx + 22, 122, 7, 5, C["WK"])
    cv.vl(bx + 8, 100, 126, C["WK"]); cv.poly([(bx + 9, 101), (bx + 17, 104), (bx + 9, 107)], C["WA"])
    cv.rect(150, GROUND, 170, 3, C["WD"]); cv.hl(150, W, GROUND, C["G1"]); cv.hl(150, W, GROUND + 2, C["WK"])
    for x in range(154, W, 8):
        cv.p(x, GROUND + 1, C["WK"])
    for x in (204, 232, 262, 290, 314):
        cv.rect(x, GROUND + 3, 3, 40, C["WK"]); cv.vl(x, GROUND + 3, H, C["WD"])
        cv.hl(x - 1, x + 3, GROUND + 10, C["WK"])
    cv.line(206, GROUND + 6, 232, GROUND + 18, C["WK"]); cv.line(264, GROUND + 6, 290, GROUND + 18, C["WK"])

    # ---------- 岸壁（左） ----------
    cv.rect(0, GROUND, 200, 22, C["GD"])
    cv.rect(0, GROUND, 200, 2, C["GY"]); cv.hl(0, 199, GROUND, C["CR"])
    for y in (GROUND + 6, GROUND + 12, GROUND + 18):
        cv.hl(0, 199, y, C["TL"])
    for r, y in enumerate((GROUND + 2, GROUND + 7, GROUND + 13, GROUND + 19)):
        for x in range((r % 2) * 7, 200, 14):
            cv.vl(x, y, y + 3, C["TL"])
    cv.vl(199, GROUND, GROUND + 21, C["TL"])
    for x in range(4, 196, 3):                       # 水ぎわの藻
        if rng.random() < 0.5:
            cv.vl(x, GROUND + 20 - int(rng.integers(0, 3)), GROUND + 21, C["AD"])
    # 係船柱と綱
    cv.rect(186, GROUND - 6, 5, 6, C["TL"]); cv.rect(185, GROUND - 7, 7, 2, C["GD"]); cv.hl(185, 191, GROUND - 7, C["GY"])
    for i in range(10):
        cv.p(192 + i, GROUND - 4 + (i // 3), C["CR"])
    cv.blit(S.GULL, 184, GROUND - 11)

    # ---------- 寿司屋「泡や」 ----------
    X0, X1, RT, EV = 20, 146, 54, 82          # 左端・右端・棟・軒
    # 壁
    cv.rect(X0 + 4, EV, X1 - X0 - 8, GROUND - EV, C["WD"])
    for x in range(X0 + 4, X1 - 4, 6):
        cv.vl(x, EV, GROUND - 1, C["WK"])
    cv.rect(X0 + 4, GROUND - 8, X1 - X0 - 8, 8, C["WK"])
    for x in range(X0 + 5, X1 - 5, 3):
        cv.p(x, GROUND - 5, C["WD"])
    cv.rect(X0 + 4, EV, 3, GROUND - EV, C["WK"]); cv.rect(X1 - 7, EV, 3, GROUND - EV, C["WK"])
    # 屋根（瓦）
    roof = cv.poly_mask([(X0 - 6, EV), (X0 + 14, RT), (X1 - 14, RT), (X1 + 6, EV)])
    cv.fill(roof, C["TL"])
    for y in range(RT, EV):
        for x in range(X0 - 6, X1 + 7):
            if roof[y, x]:
                r = (y - RT) // 4
                if (y - RT) % 4 == 3:
                    cv.p(x, y, C["B1"])
                elif (x + r * 3) % 6 == 0:
                    cv.p(x, y, C["B1"])
                elif (y - RT) % 4 == 0 and (x + r * 3) % 6 in (2, 3):
                    cv.p(x, y, C["GD"])
    cv.rect(X0 + 12, RT - 3, X1 - X0 - 24, 3, C["B1"]); cv.hl(X0 + 12, X1 - 13, RT - 3, C["GY"])
    cv.rect(X0 + 9, RT - 5, 5, 6, C["B1"]); cv.rect(X1 - 14, RT - 5, 5, 6, C["B1"]); cv.p(X0 + 10, RT - 5, C["GY"]); cv.p(X1 - 13, RT - 5, C["GY"])
    cv.rect(X0 - 6, EV, X1 - X0 + 13, 2, C["K1"]); cv.hl(X0 - 6, X1 + 6, EV + 2, C["WK"])
    # 屋根の看板（泡の紋）
    sx = 66
    cv.rect(sx, RT - 16, 34, 14, C["CR"]); cv.box(sx, RT - 16, 34, 14, C["WK"]); cv.hl(sx + 1, sx + 32, RT - 15, C["WH"])
    cv.rect(sx + 4, RT - 2, 2, 2, C["WK"]); cv.rect(sx + 28, RT - 2, 2, 2, C["WK"])
    cv.ring(sx + 11, RT - 8, 4, C["NV"]); cv.ring(sx + 20, RT - 11, 2, C["NV"]); cv.ring(sx + 24, RT - 6, 3, C["NV"])
    cv.p(sx + 9, RT - 10, C["B4"]); cv.p(sx + 23, RT - 7, C["B4"])
    # 店の開口部（カウンター）
    ox, ow, oy = X0 + 14, 78, EV + 8
    cv.rect(ox, oy, ow, GROUND - oy, C["LT"])
    cv.rect(ox, oy, ow, 22, C["OR"])                   # 奥の壁（灯りで橙）
    cv.stipple((xx >= ox) & (xx < ox + ow) & (yy >= oy + 16) & (yy < oy + 26), C["LT"], 0.5)
    # 奥の棚・品書き
    cv.hl(ox + 2, ox + ow - 3, oy + 17, C["WK"])
    for i, x in enumerate(range(ox + 5, ox + ow - 6, 7)):
        if i % 4 == 3:
            continue
        hgt = 4 + (i * 3) % 3
        cv.rect(x, oy + 17 - hgt, 3, hgt, C[("AD", "B3", "CR", "RD")[i % 4]]); cv.p(x + 1, oy + 16 - hgt, C["WK"])
    for i, x in enumerate(range(ox + 40, ox + 74, 7)):
        cv.rect(x, oy + 20, 5, 9, C["CR"]); cv.vl(x + 2, oy + 22, oy + 26, C["WK"]); cv.p(x + 1, oy + 21, C["WA"])
    # カウンター
    cy_ = GROUND - 17
    cv.rect(ox, cy_, ow, 3, C["G1"]); cv.hl(ox, ox + ow - 1, cy_, C["CR"]); cv.rect(ox, cy_ + 3, ow, 14, C["WD"])
    for x in range(ox + 3, ox + ow, 9):
        cv.vl(x, cy_ + 3, GROUND - 1, C["WK"])
    cv.hl(ox, ox + ow - 1, cy_ + 3, C["WK"])
    # カウンターの皿（小さく）と湯のみ
    for i, x in enumerate((ox + 6, ox + 14, ox + 40, ox + 50)):
        cv.hl(x, x + 5, cy_ - 1, C["WH"]); cv.rect(x + 1, cy_ - 3, 4, 2, C[("WA", "CR", "C2", "RD")[i]]); cv.hl(x + 1, x + 4, cy_ - 2, C["CR"])
    cv.rect(ox + 60, cy_ - 4, 3, 4, C["AD"]); cv.p(ox + 61, cy_ - 6, C["WH"]); cv.p(ox + 62, cy_ - 8, C["WH"])
    # 客（後ろ姿）と腰掛け
    for (g, x) in ((S.GUEST_A, ox + 24), (S.GUEST_B, ox + 66)):
        cv.blit(g, x, GROUND - 27)
        cv.vl(x + 2, GROUND - 11, GROUND - 1, C["WK"]); cv.vl(x + 7, GROUND - 11, GROUND - 1, C["WK"]); cv.hl(x + 2, x + 7, GROUND - 6, C["WK"])
    x = ox + 46
    cv.rect(x, GROUND - 12, 8, 2, C["G1"]); cv.vl(x + 1, GROUND - 10, GROUND - 1, C["WK"]); cv.vl(x + 6, GROUND - 10, GROUND - 1, C["WK"]); cv.hl(x + 1, x + 6, GROUND - 6, C["WK"])
    # のれん（藍に泡の紋、あ・わ・や）
    ny = oy
    cv.rect(ox - 2, ny - 2, ow + 4, 2, C["WK"])
    pw = ow // 5
    for i in range(5):
        px_ = ox + i * pw + (1 if i else 0)
        wd = pw - 1 if i < 4 else ow - 4 * pw - 1
        ln = 15 if i in (0, 4) else 16
        cv.rect(px_, ny, wd, ln, C["NV"])
        cv.hl(px_, px_ + wd - 1, ny, C["B1"])
        cv.vl(px_ + wd - 1, ny, ny + ln - 1, C["B1"])
        if i in (1, 2, 3):
            cv.blit((S.KANA_A, S.KANA_WA, S.KANA_YA)[i - 1], px_ + 3, ny + 4)
        else:
            cv.ring(px_ + 7, ny + 8, 3, C["CR"]); cv.p(px_ + 6, ny + 7, C["B4"])
    cv.box(ox - 1, oy - 1, ow + 2, GROUND - oy + 1, C["WK"])
    # 提灯
    for lx in (ox - 6, ox + ow + 5):
        cv.vl(lx, EV + 3, EV + 7, C["K1"])
        cv.rect(lx - 3, EV + 8, 7, 11, C["WA"]); cv.rect(lx - 2, EV + 7, 5, 13, C["WA"])
        cv.rect(lx - 1, EV + 10, 3, 6, C["LT"]); cv.p(lx, EV + 12, C["CR"])
        cv.hl(lx - 2, lx + 2, EV + 7, C["K1"]); cv.hl(lx - 2, lx + 2, EV + 19, C["K1"])
        cv.vl(lx + 3, EV + 9, EV + 17, C["RD"])
    # 右の壁: 窓と潜水の道具
    wx = ox + ow + 12
    cv.rect(wx, EV + 10, 18, 14, C["LT"]); cv.box(wx - 1, EV + 9, 20, 16, C["WK"]); cv.vl(wx + 8, EV + 10, EV + 23, C["WK"]); cv.hl(wx, wx + 17, EV + 16, C["WK"])
    cv.rect(wx + 1, EV + 11, 4, 3, C["CR"])
    cv.hl(wx - 2, wx + 20, EV + 26, C["G1"])
    # 兜と空気の筒（店の主は潜水士）
    cv.blit(S.HELMET, wx + 6, GROUND - 19)
    cv.rect(wx + 5, GROUND - 10, 12, 10, C["WD"]); cv.box(wx + 5, GROUND - 10, 12, 10, C["WK"]); cv.hl(wx + 6, wx + 15, GROUND - 6, C["WK"])
    cv.rect(wx - 3, GROUND - 16, 5, 16, C["GY"]); cv.vl(wx - 3, GROUND - 16, GROUND - 1, C["GD"]); cv.rect(wx - 2, GROUND - 18, 3, 2, C["GD"])
    cv.rect(wx - 2, GROUND - 12, 2, 8, C["C2"]); cv.box(wx - 4, GROUND - 17, 7, 18, C["K1"])
    # 左の植木と樽
    cv.rect(X0 - 12, GROUND - 9, 9, 9, C["WD"]); cv.box(X0 - 12, GROUND - 9, 9, 9, C["WK"]); cv.hl(X0 - 11, X0 - 5, GROUND - 6, C["WK"]); cv.hl(X0 - 11, X0 - 5, GROUND - 3, C["WK"])
    cv.blit(S.CAT, X0 - 13, GROUND - 15)
    cv.rect(4, GROUND - 5, 5, 5, C["OD"]); cv.disc(6, GROUND - 9, 4, C["AD"]); cv.p(5, GROUND - 11, C["AL"]); cv.p(7, GROUND - 12, C["AL"]); cv.p(4, GROUND - 9, C["WA"])

    # ---------- 干し魚の綱・釣り人 ----------
    cv.vl(154, GROUND - 26, GROUND - 1, C["WK"]); cv.vl(180, GROUND - 26, GROUND - 1, C["WK"])
    for x in range(154, 181):
        cv.p(x, GROUND - 25 + (1 if 160 < x < 174 else 0), C["CR"])
    for x in (158, 163, 168, 173):
        cv.blit(S.DRYFISH, x, GROUND - 24)
    cv.blit(S.ANGLER, 214, GROUND - 13)
    cv.line(224, GROUND - 6, 240, GROUND - 26, C["WK"])
    for y in range(GROUND - 26, GROUND + 22, 2):
        cv.p(240, y, C["CR"])
    cv.rect(239, GROUND + 22, 3, 2, C["WA"]); cv.rect(239, GROUND + 24, 3, 1, C["CR"])

    # ---------- 桟橋の工房（右端）: 直りかけのウキ ----------
    hx, hw, hy = 248, 68, 88
    cv.rect(hx, hy + 8, hw, GROUND - hy - 8, C["WK"])                       # 中は暗い
    inner = (xx > hx + 3) & (xx < hx + hw - 4) & (yy > hy + 12) & (yy < GROUND)
    cv.fill(inner, C["K1"])
    lamp = np.clip(1 - np.hypot((xx - (hx + 30)) / 1.2, (yy - (hy + 16)) * 1.0) / 40.0, 0, 1)
    cv.ramp(lamp ** 0.9 * 1.0, [C["K1"], C["WK"], C["WD"], C["OR"]], mask=inner, hard=2.2)
    # 道具の壁
    cv.hl(hx + 6, hx + hw - 8, hy + 20, C["WK"])
    cv.vl(hx + 10, hy + 21, hy + 29, C["GY"]); cv.rect(hx + 9, hy + 21, 3, 2, C["GY"])          # 金づち
    cv.vl(hx + 16, hy + 21, hy + 30, C["GY"]); cv.p(hx + 15, hy + 21, C["GY"]); cv.p(hx + 17, hy + 21, C["GY"])  # スパナ
    cv.ring(hx + 50, hy + 26, 4, C["CR"]); cv.ring(hx + 50, hy + 26, 3, C["G1"])                   # 巻いた綱
    cv.rect(hx + 56, hy + 22, 5, 7, C["WA"]); cv.rect(hx + 56, hy + 26, 5, 3, C["CR"])           # 予備の浮き
    # 裸電球
    cv.vl(hx + 30, hy + 8, hy + 14, C["K1"]); cv.rect(hx + 29, hy + 15, 3, 3, C["LT"]); cv.p(hx + 30, hy + 16, C["WH"])
    # 作業台とウキ
    ty = GROUND - 14
    cv.rect(hx + 8, ty, 46, 3, C["G1"]); cv.hl(hx + 8, hx + 53, ty, C["CR"]); cv.hl(hx + 8, hx + 53, ty + 2, C["WK"])
    cv.rect(hx + 10, ty + 3, 3, 11, C["WD"]); cv.rect(hx + 49, ty + 3, 3, 11, C["WD"]); cv.hl(hx + 13, hx + 48, ty + 8, C["WD"])
    cv.blit(S.UKI_BROKEN, hx + 16, ty - 17)
    cv.p(hx + 26, ty - 8, C["C2"])                                                # まだ弱い目の光
    sparkle(cv, hx + 28, ty - 12, C["WH"], C["C2"])
    cv.rect(hx + 12, ty - 2, 4, 2, C["GY"]); cv.rect(hx + 44, ty - 3, 3, 3, C["G1"]); cv.p(hx + 45, ty - 2, C["WK"])
    # 星のかけら（箱の中で光る）
    cv.rect(hx + 56, GROUND - 8, 9, 8, C["WD"]); cv.box(hx + 56, GROUND - 8, 9, 8, C["WK"])
    cv.poly([(hx + 58, GROUND - 8), (hx + 60, GROUND - 13), (hx + 63, GROUND - 8)], C["P1"]); cv.line(hx + 60, GROUND - 12, hx + 61, GROUND - 9, C["C2"]); cv.p(hx + 60, GROUND - 13, C["WH"])
    # 柱・屋根（波板）
    cv.rect(hx, hy + 8, 4, GROUND - hy - 8, C["WD"]); cv.rect(hx + hw - 4, hy + 8, 4, GROUND - hy - 8, C["WD"])
    cv.vl(hx, hy + 8, GROUND - 1, C["G1"]); cv.vl(hx + 3, hy + 8, GROUND - 1, C["WK"]); cv.vl(hx + hw - 1, hy + 8, GROUND - 1, C["WK"])
    roof = cv.poly_mask([(hx - 6, hy + 10), (hx + 2, hy), (hx + hw + 4, hy - 6), (hx + hw + 4, hy + 4)])
    cv.fill(roof, C["GY"])
    cv.fill(roof & (xx % 4 == 0), C["GD"]); cv.fill(roof & (xx % 4 == 1), C["D1"])
    for x in range(hx - 6, min(W, hx + hw + 5)):
        col = np.nonzero(roof[:, x])[0]
        if len(col):
            cv.p(x, col[-1], C["TL"]); cv.p(x, col[0], C["WH"])
    cv.fill(roof & (((xx * 7 + yy * 3) % 31) == 0), C["OD"])                          # さび
    # 工房の看板と、吊り上げの腕
    cv.rect(hx + 18, hy - 12, 30, 9, C["G1"]); cv.box(hx + 18, hy - 12, 30, 9, C["WK"])
    cv.text(hx + 22, hy - 10, "KOUBOU", C["WK"])
    cv.rect(hx + 24, hy - 3, 2, 4, C["WK"]); cv.rect(hx + 40, hy - 4, 2, 4, C["WK"])
    cv.line(hx, hy + 14, hx - 16, hy + 6, C["TL"]); cv.line(hx, hy + 15, hx - 16, hy + 7, C["GD"]); cv.vl(hx - 16, hy + 7, hy + 24, C["K1"])
    cv.rect(hx - 18, hy + 24, 5, 3, C["GD"]); cv.p(hx - 16, hy + 27, C["GD"])

    # ---------- 手前の水 ----------
    for _ in range(120):
        x = int(rng.integers(0, W)); y = int(rng.integers(FRONT + 3, H))
        L = int(rng.integers(2, 7))
        c = C["C2"] if rng.random() < 0.5 else C["C1"]
        for i in range(L):
            cur = cv.get(x + i, y)
            if cur in (C["B4"], C["B3"], C["B2"], C["C1"]):
                cv.p(x + i, y, c)
    # 映り込み: 岸壁の石・提灯・灯り
    for (x0, x1, c, p) in ((0, 199, "GD", 0.35), (30, 34, "WA", 0.9), (117, 121, "WA", 0.9), (40, 110, "LT", 0.55)):
        for k in range(1, 12):
            y = FRONT + 1 + k
            x = x0 + int(rng.integers(0, 3))
            while x < x1:
                L = int(rng.integers(1, 5))
                if rng.random() < p - k * 0.04:
                    cv.hl(x, min(x1, x + L), y, C[c])
                x += L + int(rng.integers(1, 4))
    cv.hl(0, 199, FRONT + 2, C["C2"]); cv.hl(0, 199, FRONT + 1, C["TL"]); cv.hl(0, 199, FRONT, C["TL"])
    cv.remap({"OD": "RD"})
    cv.save("02_harbor_awaya", 4)


if __name__ == "__main__":
    main()
