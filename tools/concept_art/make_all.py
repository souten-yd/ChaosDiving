"""すべてのコンセプトアートを作り直す。
使い方: /data1tb/ControlDeck/runtime-lifecycle/.venv/bin/python tools/concept_art/make_all.py
乱数の種は各場面の中で固定しているので、何度作っても同じ絵になる。
"""
import os
from PIL import Image
import numpy as np
from px import Cv, C, PAL, OUT
import s1_key, s2_harbor, s3_deep, s4_interior, s5_mock, s6_sheet


def palette_card():
    """全体のパレットの見本（企画書 §9 の基本色 9 色は上の段）。"""
    base = ["K1", "B3", "C1", "AL", "C2", "G1", "WD", "LT", "WA"]
    rest = [k for k in PAL if k not in base and k != "BK"]
    cols = 12
    rows = 1 + (len(rest) + cols - 1) // cols
    sw, sh = 18, 14
    cv = Cv(cols * sw + 4, rows * (sh + 8) + 14, C["K0"])
    cv.text(3, 2, "BASE 9 (PLAN 9)", C["CR"])
    for i, k in enumerate(base):
        cv.rect(3 + i * sw, 9, sw - 2, sh, C[k]); cv.text(3 + i * sw, 9 + sh + 1, k, C["GY"])
    for i, k in enumerate(rest):
        x = 3 + (i % cols) * sw; y = 9 + (1 + i // cols) * (sh + 8)
        cv.rect(x, y, sw - 2, sh, C[k]); cv.text(x, y + sh + 1, k, C["GY"])
    cv.save("00_palette", 4)


def check_pixel_art():
    """原寸と拡大が最近傍の整数倍で一致することを確かめる。"""
    for f in sorted(os.listdir(OUT)):
        if "@" not in f or not f.endswith(".png"):
            continue
        base, rest = f.rsplit("@", 1)
        k = int(rest.split("x")[0])
        nat = os.path.join(OUT, base + ".png")
        if not os.path.exists(nat):
            continue
        a = np.array(Image.open(nat).convert("RGB")); b = np.array(Image.open(os.path.join(OUT, f)).convert("RGB"))
        assert b.shape[0] == a.shape[0] * k and (np.repeat(np.repeat(a, k, 0), k, 1) == b).all(), f
    print("pixel check ok")


if __name__ == "__main__":
    palette_card()
    s1_key.main(); s2_harbor.main(); s3_deep.main(); s4_interior.main()
    s5_mock.mock_cores3(); s5_mock.mock_stopwatch(); s6_sheet.main()
    check_pixel_art()
