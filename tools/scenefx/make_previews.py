#!/usr/bin/env python3
"""一枚絵の動き・天気・時間帯の見本（docs/redesign/v3/scenefx/preview/）。参照描画 tools/scenefx/sfx.py をそのまま使う。
使い方: /data1tb/ControlDeck/runtime-lifecycle/.venv/bin/python tools/scenefx/make_previews.py [名前の一部... | --all]（何も渡さないとリポジトリに置く分 KEEP だけ）
出力: 港の 4 時間帯 × 4 天気の表（静止画）、画面ごとの動く GIF（CoreS3 は 12 コマ/秒、丸い画面は 8 コマ/秒）、領域の図"""
import pathlib, sys
sys.dont_write_bytecode = True
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import numpy as np
from PIL import Image, ImageDraw
import sfx
ROOT = sfx.ROOT; OUT = ROOT / 'docs/redesign/v3/scenefx/preview'
JP = {'dawn': '朝', 'day': '昼', 'dusk': '夕', 'night': '夜', 'clear': '晴れ', 'fog': '霧', 'rain': '風雨', 'storm': '嵐'}
EN = {'dawn': 'DAWN', 'day': 'DAY', 'dusk': 'DUSK', 'night': 'NIGHT', 'clear': 'CLEAR', 'fog': 'FOG', 'rain': 'RAIN', 'storm': 'STORM'}

def overlay(kind):
    """いまの画面の見本から、下地と違う画素（札・ボタン）だけを取り出す。動く絵の上に重ねて、札が読めるかを見るため"""
    if kind == 'harbor_c':
        ui = Image.open(ROOT.parent / 'design/docs/redesign/v3/screens/cores3_02_harbor.png').convert('RGB'); bg = Image.open(sfx.BG / 'scr_harbor.png').convert('RGB')
    elif kind == 'harbor_r':
        ui = Image.open(ROOT / 'docs/redesign/v3/screens_round/round_02_harbor.png').convert('RGB'); bg = sfx.render('harbor', 0, None, 0, 1, True, 'day')
        fr = sfx.Frame(sfx.scene('harbor'), sfx.Env('harbor', tod='day'), 0, True); tab, lit = sfx.build_tables(fr.sc, fr.env, 0, 64); sfx.base_layer_static(fr, tab); sfx.extend_round(fr, fr.env); bg = fr.rgb()
    else: return None
    a, b = np.array(ui, np.int32), np.array(bg, np.int32); m = np.abs(a - b).sum(-1) > 24
    o = np.zeros(a.shape[:2] + (4,), np.uint8); o[..., :3] = a; o[..., 3] = m * 255; return Image.fromarray(o, 'RGBA')

def gif(name, scene, tod, wx, seed=1, round_=False, secs=3.0, t0=0, ui=None, scale=1):
    fps = 8 if round_ else 12; n = int(secs * fps); frames = []
    for i in range(n):
        im = sfx.render(scene, t0 + i * 1000 // fps, None, sfx.WX.index(wx), seed, round_, tod)
        if ui is not None: im = im.convert('RGBA'); im.alpha_composite(ui); im = im.convert('RGB')
        if scale > 1: im = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
        frames.append(im)
    # 全コマ共通の色の表（最大 255 色）にして小さくする
    strip = Image.new('RGB', (frames[0].width * len(frames[::max(1, n // 6)]), frames[0].height))
    for i, f in enumerate(frames[::max(1, n // 6)]): strip.paste(f, (i * f.width, 0))
    pal = strip.quantize(255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    q = [f.quantize(palette=pal, dither=Image.Dither.NONE) for f in frames]
    OUT.mkdir(parents=True, exist_ok=True); p = OUT / f'{name}.gif'
    q[0].save(p, save_all=True, append_images=q[1:], duration=1000 // fps, loop=0, optimize=False, disposal=1)
    print(f'{p.name}: {p.stat().st_size // 1024} KB, {n} コマ'); return frames

def grid(name, scene, t=1700, crop_h=180, seed=1):
    """4 時間帯（横）× 4 天気（縦）の表。嵐の段は稲光のコマ（左から 2 つ目だけ光らせる）も見えるよう時刻を選ぶ"""
    lab = 14; W, H = 320, crop_h; g = Image.new('RGB', (lab + W * 4 + 3, lab + (H + 1) * 4), (5, 10, 26)); d = ImageDraw.Draw(g)
    for i, tod in enumerate(sfx.TOD):
        d.text((lab + i * (W + 1) + 4, 2), EN[tod], fill=(255, 241, 201))
        for j, wx in enumerate(sfx.WX):
            tt = t
            if wx == 'storm' and i == 1:   # 稲光の最初のコマを探す
                env = sfx.Env(scene, None, 3, seed, tod); tt = next(x for x in range(0, 6400, 30) if sfx.flash_level(env, x)[0] == 256)
            im = sfx.render(scene, tt, None, j, seed, False, tod).crop((0, 0, W, H)); g.paste(im, (lab + i * (W + 1), lab + j * (H + 1)))
    for j, wx in enumerate(sfx.WX):
        lb = Image.new('RGB', (H, lab), (5, 10, 26)); ImageDraw.Draw(lb).text((H // 2 - 14, 2), EN[wx], fill=(255, 241, 201)); g.paste(lb.rotate(90, expand=True), (0, lab + j * (H + 1)))
    OUT.mkdir(parents=True, exist_ok=True); g.save(OUT / f'{name}.png', optimize=True); print(f'{name}.png: {(OUT / (name + ".png")).stat().st_size // 1024} KB')

def regions(scene):
    pal = np.array([(20, 20, 30), (120, 180, 255), (255, 255, 255), (0, 80, 200), (60, 160, 60), (150, 100, 60), (255, 220, 0), (255, 120, 0), (0, 40, 90), (0, 255, 255), (255, 0, 0)], np.uint8)
    Image.fromarray(pal[sfx.scene(scene).reg], 'RGB').save(OUT / f'regions_{scene}.png', optimize=True)

def storm_t0(scene, tod, seed=1, lead=700):
    env = sfx.Env(scene, None, 3, seed, tod); return max(0, next(x for x in range(0, 9600, 30) if sfx.flash_level(env, x)[0] == 256) - lead)

JOBS = {
    'harbor_grid': lambda: grid('harbor_grid', 'harbor'),
    'harbor_day_clear': lambda: gif('harbor_day_clear', 'harbor', 'day', 'clear', secs=4),
    'harbor_dusk_clear': lambda: gif('harbor_dusk_clear', 'harbor', 'dusk', 'clear'),
    'harbor_night_clear': lambda: gif('harbor_night_clear', 'harbor', 'night', 'clear'),
    'harbor_dawn_fog': lambda: gif('harbor_dawn_fog', 'harbor', 'dawn', 'fog'),
    'harbor_day_rain': lambda: gif('harbor_day_rain', 'harbor', 'day', 'rain'),
    'harbor_dusk_storm': lambda: gif('harbor_dusk_storm', 'harbor', 'dusk', 'storm', t0=storm_t0('harbor', 'dusk')),
    'harbor_night_storm': lambda: gif('harbor_night_storm', 'harbor', 'night', 'storm', t0=storm_t0('harbor', 'night')),
    'harbor_day_clear_ui': lambda: gif('harbor_day_clear_ui', 'harbor', 'day', 'clear', ui=overlay('harbor_c')),
    'harbor_night_rain_ui': lambda: gif('harbor_night_rain_ui', 'harbor', 'night', 'rain', ui=overlay('harbor_c')),
    'harbor_round_day_clear': lambda: gif('harbor_round_day_clear', 'harbor', 'day', 'clear', round_=True, secs=2.5),
    'harbor_round_night_storm_ui': lambda: gif('harbor_round_night_storm_ui', 'harbor', 'night', 'storm', round_=True, secs=2.5, t0=storm_t0('harbor', 'night'), ui=overlay('harbor_r')),
    'harbor_round_dusk_fog_ui': lambda: gif('harbor_round_dusk_fog_ui', 'harbor', 'dusk', 'fog', round_=True, secs=2.5, ui=overlay('harbor_r')),
    'title_dusk_clear': lambda: gif('title_dusk_clear', 'title', 'dusk', 'clear'),
    'title_night_clear': lambda: gif('title_night_clear', 'title', 'night', 'clear'),
    'title_day_rain': lambda: gif('title_day_rain', 'title', 'day', 'rain'),
    'title_dawn_fog': lambda: gif('title_dawn_fog', 'title', 'dawn', 'fog'),
    'title_round_dusk_clear': lambda: gif('title_round_dusk_clear', 'title', 'dusk', 'clear', round_=True, secs=2.5),
    'title_grid': lambda: grid('title_grid', 'title', crop_h=120),
    'fish_day_clear': lambda: gif('fish_day_clear', 'fish', 'day', 'clear'),
    'fish_dusk_rain': lambda: gif('fish_dusk_rain', 'fish', 'dusk', 'rain'),
    'fish_night_fog': lambda: gif('fish_night_fog', 'fish', 'night', 'fog'),
    'fish_dawn_storm': lambda: gif('fish_dawn_storm', 'fish', 'dawn', 'storm', t0=storm_t0('fish', 'dawn')),
    'fish_round_day_clear': lambda: gif('fish_round_day_clear', 'fish', 'day', 'clear', round_=True, secs=2.5),
    'fish_grid': lambda: grid('fish_grid', 'fish', crop_h=200),
    'storm_dusk': lambda: gif('storm_dusk', 'storm', 'dusk', 'storm', t0=storm_t0('storm', 'dusk')),
    'storm_round_night': lambda: gif('storm_round_night', 'storm', 'night', 'storm', round_=True, secs=2.5, t0=storm_t0('storm', 'night')),
    'shop_dusk': lambda: gif('shop_dusk', 'shop', 'dusk', 'rain'),
    'shop_night_storm': lambda: gif('shop_night_storm', 'shop', 'night', 'storm', t0=storm_t0('shop', 'night')),
    'regions': lambda: [regions(s) for s in sfx.DEF['scenes']],
}
# リポジトリに置く見本（一覧と、1 画面 2 本までの GIF。合計 3MB 以内）。ほかは名前を渡すか --all で手元に作る
KEEP = ('harbor_grid', 'title_grid', 'fish_grid', 'regions', 'harbor_dawn_fog', 'harbor_round_night_storm_ui', 'title_dusk_clear', 'title_night_clear',
        'fish_day_clear', 'fish_night_fog', 'storm_dusk', 'storm_round_night', 'shop_night_storm')
if __name__ == '__main__':
    pick = [a for a in sys.argv[1:] if a != '--all']
    for k, f in JOBS.items():
        if '--all' in sys.argv or (k in KEEP if not pick else any(p in k for p in pick)): f()
