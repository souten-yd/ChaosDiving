"""6. キャラクター・物のシート"""
import numpy as np
from px import Cv, C, silhouette, text_w
import sprites as S
from world import bubble, sparkle


def air_bar(cv, x, y, w, h, spare, ret, vertical=True):
    """空気の帯: 上から 余裕（べた）→ 帰りの分（斜線）→ 使った分（点）。"""
    n = h if vertical else w
    a = int(round(n * spare)); b = int(round(n * (spare + ret)))
    for i in range(n):
        for j in range(w if vertical else h):
            px_, py_ = (x + j, y + i) if vertical else (x + i, y + j)
            if i < a:
                c = C["C2"] if j == 0 else C["C1"]
            elif i < b:
                c = C["LT"] if (i + j) % 3 == 0 else C["OD"]
            else:
                c = C["B2"] if (i % 2 == 0 and j % 2 == 0) else C["K1"]
            cv.p(px_, py_, c)


def main():
    W, H = 320, 200
    cv = Cv(W, H, C["K1"])
    # 下 1/3 は明るい地（影だけで種が分かるかを両方の地で見る）
    cv.rect(0, 0, W, 9, C["B1"])
    cv.text(4, 2, "CHAOSDIVING  SPRITE SHEET  CONCEPT V0.1", C["C2"])
    lab = C["GY"]

    # --- 行 1: 潜水士・泡・ウキ・ビーコン ---
    y = 22
    cv.text(4, 12, "DIVER 24X24  SWIM 4F", lab)
    for i, d in enumerate(S.DIVER):
        cv.blit(d, 2 + i * 22, y)
    cv.text(96, 12, "BUBBLE", lab)
    for i, r in enumerate([1, 3, 5, 8]):
        bubble(cv, 96 + i * 13 + r // 2, y + 12, r)
    # 包んだ瞬間
    cx, cy = 160, y + 12
    cv.blit(S.AJI, cx - 8, cy - 4)
    bubble(cv, cx, cy, 11)
    sparkle(cv, cx + 10, cy - 10); sparkle(cv, cx - 13, cy + 6, big=False)
    cv.text(182, 12, "UKI 24X17  / REPAIR", lab)
    cv.blit(S.UKI[0], 182, y + 4)
    cv.blit(S.UKI[1], 208, y + 4)
    cv.blit(S.UKI_BROKEN, 234, y + 4)
    cv.text(264, 12, "BEACON 16X31", lab)
    cv.blit(S.BEACON_OFF, 270, y - 4)
    cv.blit(S.BEACON_ON, 292, y - 4)

    # --- 行 2: 魚 ---
    y = 62
    cv.text(4, y - 8, "AJI 16X8", lab); cv.blit(S.AJI, 6, y + 4)
    cv.text(44, y - 8, "TAI 20X12", lab); cv.blit(S.TAI, 46, y + 2)
    cv.text(88, y - 8, "TAKO 16X16", lab); cv.blit(S.TAKO, 92, y)
    cv.text(134, y - 8, "MAGURO 32X15", lab); cv.blit(S.MAGURO, 136, y)
    cv.text(196, y - 8, "STAR: AKARIUO", C["C2"]); cv.blit(S.AKARIUO, 204, y + 2)
    cv.text(258, y - 8, "STAR: HOSHIEI", C["C2"]); cv.blit(S.HOSHIEI, 268, y)

    # --- 行 3: 寿司・空気の帯 ---
    y = 96
    cv.text(4, y - 8, "SUSHI 16X16  AJI / TAI / TAKO / STAR GUNKAN", lab)
    for i, s in enumerate([S.SUSHI_AJI, S.SUSHI_TAI, S.SUSHI_TAKO, S.SUSHI_STAR]):
        cv.blit(s, 6 + i * 22, y)
    cv.text(196, y - 8, "AIR: SPARE / RETURN / USED", lab)
    air_bar(cv, 196, y + 2, 100, 3, 0.45, 0.30, vertical=False)
    air_bar(cv, 196, y + 9, 100, 3, 0.10, 0.42, vertical=False)
    cv.text(300, y + 8, "!", C["WA"])

    # --- 行 4: 影だけ（明るい地と暗い地） ---
    y0 = 122
    cv.rect(0, y0, W, 40, C["D1"])
    cv.rect(0, y0 + 40, W, 38, C["K0"])
    cv.text(4, y0 + 2, "SILHOUETTE TEST", C["B2"])
    items = [S.DIVER[0], S.DIVER[2], S.UKI[0], S.BEACON_ON, S.AJI, S.TAI, S.TAKO, S.MAGURO, S.AKARIUO, S.HOSHIEI]
    x = 6
    for s in items:
        h = s.shape[0]
        cv.blit(silhouette(s, C["K1"]), x, y0 + 38 - h - (0 if h > 24 else 2))
        cv.blit(silhouette(s, C["C1"]), x, y0 + 76 - h - (0 if h > 24 else 2))
        x += s.shape[1] + 9
    cv.save("06_sprite_sheet", 4)


if __name__ == "__main__":
    main()
