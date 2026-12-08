"""場面で共通に使う描き方（泡・岩・六角・回路の筋など）。"""
import numpy as np
from px import C


def bubble(cv, cx, cy, r, hi=C["WH"], mid=C["C2"], lo=C["C1"], dim=C["B4"]):
    """泡: 左上が明るく右下が暗い輪。中は塗らない（魚が透けて見える）。"""
    if r <= 0:
        cv.p(cx, cy, mid); return
    if r == 1:
        cv.p(cx, cy - 1, hi); cv.p(cx - 1, cy, mid); cv.p(cx + 1, cy, lo); cv.p(cx, cy + 1, lo); return
    m = cv.ring_mask(cx, cy, r)
    ys, xs = np.nonzero(m)
    for x, y in zip(xs, ys):
        d = ((x - cx) + (y - cy)) / (r * 1.4142)  # -1 左上 .. +1 右下
        c = hi if d < -0.75 else mid if d < -0.1 else lo if d < 0.6 else dim
        cv.p(x, y, c)
    if r >= 4:  # 内側の照り
        k = int(r * 0.55)
        cv.p(cx - k, cy - k + 1, hi); cv.p(cx - k + 1, cy - k, hi)
        if r >= 7:
            cv.p(cx - k - 1, cy - k + 2, mid); cv.p(cx - k + 2, cy - k - 1, mid)
            cv.p(cx + k, cy + k, dim)


def sparkle(cv, x, y, c=C["WH"], c2=C["C2"], big=False):
    cv.p(x, y, c)
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        cv.p(x + dx, y + dy, c2)
    if big:
        for dx, dy in ((2, 0), (-2, 0), (0, 2), (0, -2)):
            cv.p(x + dx, y + dy, c2)


def hex_pts(cx, cy, h):
    """上下が水平の六角。斜めの辺は 45 度（ドットで段がそろう）。幅 4h、高さ 2h。"""
    return [(cx - 2 * h, cy), (cx - h, cy - h), (cx + h, cy - h), (cx + 2 * h, cy), (cx + h, cy + h), (cx - h, cy + h)]


def hexagon(cv, cx, cy, h, c, fill=None):
    pts = hex_pts(cx, cy, h)
    if fill is not None:
        cv.poly(pts, fill)
    cv.path(pts + [pts[0]], c)


def hex_grid(cv, mask, h, c, ox=0, oy=0):
    """mask の中にだけ六角の目地を引く。"""
    tmp = type(cv)(cv.w, cv.h, (0, 0, 0))
    for i, cx in enumerate(range(ox - 6 * h, cv.w + 6 * h, 3 * h)):
        for cy in range(oy - 4 * h + (h if i % 2 else 0), cv.h + 4 * h, 2 * h):
            hexagon(tmp, cx, cy, h, (255, 255, 255))
    m = (tmp.a[..., 0] > 0) & mask
    cv.a[m] = c


def circuit(cv, rng, x, y, n, c, node=None, mask=None, dirs=None, seg=(3, 9)):
    """回路のような筋: 水平・垂直・45 度だけで折れる線。終わりに節を打つ。"""
    dirs = dirs or [(1, 0), (0, 1), (1, 1), (1, -1), (0, -1)]
    d = dirs[rng.integers(len(dirs))]
    for _ in range(n):
        L = int(rng.integers(seg[0], seg[1]))
        for _ in range(L):
            if mask is not None and not (0 <= y < cv.h and 0 <= x < cv.w and mask[y, x]):
                break
            cv.p(x, y, c)
            x += d[0]; y += d[1]
        nd = dirs[rng.integers(len(dirs))]
        if nd[0] == -d[0] and nd[1] == -d[1]:
            nd = d
        d = nd
    if node is not None:
        if mask is None or (0 <= y < cv.h and 0 <= x < cv.w and mask[y, x]):
            cv.rect(x - 1, y - 1, 2, 2, node)
    return x, y


def rock_profile(rng, w, base, amp, step=(2, 6), jump=(-3, 4)):
    """岩の稜線: 平らな段と急な段でできた高さの列。"""
    out = np.zeros(w, int)
    y = base
    x = 0
    while x < w:
        L = int(rng.integers(step[0], step[1]))
        out[x:x + L] = y
        x += L
        y = int(np.clip(y + rng.integers(jump[0], jump[1]), base - amp, base + amp))
    return out


def seaweed(cv, rng, x, y, h, c1, c2):
    """ゆれる海藻: 1〜2px の幅で左右へ折れながら伸びる。"""
    dx = 0
    for i in range(h):
        if i % 3 == 2:
            dx += int(rng.integers(-1, 2))
            dx = max(-2, min(2, dx))
        cv.p(x + dx, y - i, c1)
        if i < h - 2:
            cv.p(x + dx + 1, y - i, c2)
        if i % 4 == 1 and i < h - 3:
            cv.p(x + dx - 1, y - i, c1)


def coral(cv, rng, x, y, h, c1, c2):
    """枝サンゴ: 上へ二またに分かれる。"""
    def br(x, y, h, d):
        for i in range(h):
            cv.p(x, y - i, c1)
            if i == h - 1:
                cv.p(x, y - i, c2)
        if d > 0 and h >= 2:
            br(x - 1 - int(rng.integers(0, 2)), y - h, max(1, h - 1 - int(rng.integers(0, 2))), d - 1)
            br(x + 1 + int(rng.integers(0, 2)), y - h, max(1, h - 1 - int(rng.integers(0, 2))), d - 1)
    br(x, y, h, 2)


def draw_rock(cv, rock, v, ramp, rng, crack=None):
    """岩: 上の縁を明るく、横の縁を 1 段明るく、中は水の明るさに沿って暗く。"""
    H, W = rock.shape
    yy, xx = cv.grid()
    up = np.zeros_like(rock); up[1:] = rock[:-1]
    top = rock & ~up
    top2 = np.zeros_like(rock); top2[1:] = top[:-1]; top2 &= rock
    rg = np.zeros_like(rock); rg[:, :-1] = rock[:, 1:]
    lf = np.zeros_like(rock); lf[:, 1:] = rock[:, :-1]
    side = rock & (~rg | ~lf)
    rv = v + ((yy // 5 + xx // 19) % 2) * 0.06 + rng.random((H, W)) * 0.05
    cv.ramp(np.where(top, rv + 0.42, np.where(top2 | side, rv + 0.2, rv)), ramp, mask=rock, hard=2.6)
    if crack is not None:
        for _ in range(int(rock.sum() / 90)):
            x0 = int(rng.integers(0, W - 8)); y0 = int(rng.integers(2, H - 2))
            L = int(rng.integers(3, 8))
            for i in range(L):
                if rock[y0, x0 + i] and rock[y0 - 1, x0 + i] and rock[y0 - 2, x0 + i]:
                    cv.p(x0 + i, y0, crack)


def steps_mask(shape, rng, kind, start, lo, hi, step=(3, 8), jump=(-3, 4)):
    """段々の輪郭から岩の面を作る。kind: 'floor'（x ごとの高さ）/ 'left' / 'right'（y ごとの張り出し）。"""
    H, W = shape
    m = np.zeros(shape, bool)
    n = W if kind == "floor" else H
    v = start
    i = 0
    while i < n:
        L = int(rng.integers(step[0], step[1]))
        if kind == "floor":
            m[v:, i:i + L] = True
        elif kind == "left":
            m[i:i + L, :v] = True
        else:
            m[i:i + L, v:] = True
        i += L
        v = int(np.clip(v + rng.integers(jump[0], jump[1]), lo, hi))
    return m
