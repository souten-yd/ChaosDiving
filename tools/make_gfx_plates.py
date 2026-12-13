#!/usr/bin/env python3
"""設定の画面（音と画質）の日本語の札を assets/v2/gfx へ作る（束 spr_gfx.cds の入力。tools/gen_pack_json.py が束にする）。
  - gfx/*.png    : 札。名前は g_ で始める（C++ の settings_v3.h・include/chaos/settings.hpp が名前で引く）
  - gfx/plates.json : 札の名前→文字・大きさ・色・寸法（試験 tools/test_gfx_plates.py が C++ の参照と突き合わせる）
港などの札（assets/v2/scr。元の作り道具 tools/make_screen_assets.py は design/ が要り、この環境では動かない）と見た目を合わせる:
  ドットのフォント DotGothic16 を 1 画素の字（アンチエイリアス無し）で描き、横へ 1 画素太らせて縦の線を 2 画素にし、まわりに暗い縁（11,23,50）をぼかして付ける。
  元の札は 1 字ごとの幅がフォントの送り幅（大きさ 12 なら 12）で、半角の空きは約 2 画素。
使い方: /data1tb/ControlDeck/runtime-lifecycle/.venv/bin/python tools/make_gfx_plates.py [フォントの場所]   （PIL・numpy が要る）
フォントの既定は ~/.cache/chaosdiving/DotGothic16.ttf（SIL OFL。リポジトリには入れない）。出力は git に入れる。"""
import json, pathlib, sys, os
sys.dont_write_bytecode = True
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = ROOT / 'assets/v2/gfx'
FONT = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else pathlib.Path.home() / '.cache/chaosdiving/DotGothic16.ttf'
COL = {'WH': (242, 255, 244), 'LT': (255, 209, 129), 'C1': (56, 201, 203), 'GY': (143, 163, 184), 'C2': (129, 245, 219), 'CR': (255, 241, 201), 'WA': (255, 104, 92)}
EDGE = (11, 23, 50)
SPACE = 2          # 半角の空きの送り幅（元の札の「音 小」の字の間から）
PAD = 2            # 縁の分の余白
BLUR, GAIN = 0.7, 1.6   # 縁: 太らせた字を 1 画素広げてからぼかす。元の札の縁の濃さ（字から 1・2・3 画素の外側の平均 242・88・10）に合わせた値

P = {}   # 名前: (文字, 大きさ, 色)
def plate(name, text, size, col): P[name] = (text, size, col)
# 画面の見出し・行の名前
plate('g_set', '設定', 12, 'WH'); plate('g_title', '設定', 13, 'CR'); plate('g_snd', '音', 12, 'WH'); plate('g_gfx', '画質', 12, 'WH')
# 選択肢の札。名前の後ろの h は選ばれている方（LT＝灯りの色）、無印は選ばれていない方（GY）。使う物だけ作る（試験が、足りない札と使わない札の両方を見つける）
for k, t in (('off', '切'), ('lo', '小'), ('hi', '大'), ('q_hi', '高'), ('q_mid', '中'), ('q_lite', '軽'), ('q_cus', 'カスタム')):
    plate(f'g_{k}', t, 12, 'GY'); plate(f'g_{k}h', t, 12, 'LT')
plate('g_half', '半分', 12, 'GY'); plate('g_fullh', '等倍', 12, 'LT'); plate('g_onh', '入', 12, 'LT')   # 細かさ（等倍＝高と同じ・半分）と入。切は g_off を使う
plate('g_cusgo', 'カスタム ›', 12, 'GY'); plate('g_cusgoh', 'カスタム ›', 12, 'LT')
plate('g_fine', '細かさ', 12, 'WH'); plate('g_shaft', '光の筋', 12, 'WH'); plate('g_far', '遠景', 12, 'WH'); plate('g_wash', '水の色', 12, 'WH')
plate('g_deco', '飾り', 12, 'WH'); plate('g_drift', '漂う粒', 12, 'WH')
plate('g_back', '◀ 戻る', 12, 'WH'); plate('g_cushd', '画質 カスタム', 13, 'CR')
plate('g_about', '約', 11, 'GY'); plate('g_fps', 'fps', 11, 'GY')
plate('g_order', '効き目の大きい順（上ほど速くなる）', 12, 'GY'); plate('g_next', '次の潜水から効きます', 12, 'C1')


def text_mask(text, size):
    """文字の核（1 画素の字・太らせる前）。基線は札ごとに決めず、大きさで決める（上端 y=2 に基準の字「国」の上端が来る）"""
    font = ImageFont.truetype(str(FONT), size)
    adv = [font.getlength(ch) if ch != ' ' else SPACE for ch in text]
    total = int(round(sum(adv)))
    ref = Image.new('L', (size * 2, size * 3), 0); rd = ImageDraw.Draw(ref); rd.fontmode = '1'; rd.text((2, size), '国', font=font, fill=255)
    ty = 2 - (int(np.where(np.asarray(ref).any(1))[0].min()) - size)    # 基準の字「国」の核の上端を y=2 に
    W, H = total + 2 * PAD + 2, size + 2 * PAD + 2
    im = Image.new('L', (W, H), 0); d = ImageDraw.Draw(im); d.fontmode = '1'
    x = 0.0
    for ch, a in zip(text, adv):
        if ch == '◀':   # DotGothic16 に無い字。ドットの三角（高さ 9・幅 5・字の真ん中）を描く
            tx = PAD + int(round(x)) + 2
            for j in range(9):
                w = j + 1 if j < 5 else 9 - j
                d.line((tx + 5 - w, 2 + (size - 9) // 3 + j, tx + 4, 2 + (size - 9) // 3 + j), fill=255)
        elif ch != ' ': d.text((PAD + int(round(x)), ty), ch, font=font, fill=255)
        x += a
    return np.asarray(im) > 0


def render(text, size, col):
    core = text_mask(text, size)
    fill = core | np.roll(core, 1, 1)                                           # 横へ 1 画素太らせる（縦の線が 2 画素・横の線は 1 画素。元の札の「出る」「音」と同じ形）
    xs = np.where(fill.any(0))[0]
    x0, x1 = xs.min() - 2, xs.max() + 2                                         # 左 2・右 1 の余白（縁の分）。元の札の幅（字の幅 + 3）と同じ
    h = size + 3                                                                # 同じ大きさの札は同じ高さ・同じ基線（元の札: 大きさ 12 で高さ 15）
    fill = np.pad(fill, ((0, 0), (3, 3)))[:h, x0 + 3:x1 + 3]
    w = fill.shape[1]
    dark = fill.copy()
    dark = dark | np.roll(dark, 1, 0) | np.roll(dark, -1, 0) | np.roll(dark, 1, 1) | np.roll(dark, -1, 1)
    halo = Image.fromarray((np.pad(dark, 3) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(BLUR))
    ea = np.clip(np.asarray(halo).astype(float)[3:-3, 3:-3] * GAIN, 0, 255)
    out = np.zeros((h, w, 4), np.uint8)
    out[..., 0], out[..., 1], out[..., 2] = EDGE
    out[..., 3] = (ea + .5).astype(np.uint8)
    out[fill] = (*COL[col], 255)
    return Image.fromarray(out, 'RGBA')


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for f in OUT.glob('*.png'): f.unlink()
    meta = {}
    for n, (t, s, c) in sorted(P.items()):
        im = render(t, s, c); im.save(OUT / f'{n}.png', optimize=True)
        meta[n] = {'text': t, 'size': s, 'color': c, 'w': im.width, 'h': im.height}
    (OUT / 'plates.json').write_text(json.dumps(meta, ensure_ascii=False, indent=1, sort_keys=True) + '\n', encoding='utf-8')
    print(len(meta), 'plates ->', OUT)


if __name__ == '__main__':
    main()
