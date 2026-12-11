#!/usr/bin/env python3
"""丸い画面（StopWatch 466x466）: test/render_screens … round が書いた PPM を PNG にし、見本（docs/redesign/v3/screens_round）と並べた比較画像を作る。
使い方: python tools/compare_screens_round.py <ppm の置き場> <出力の置き場> [比較画像の置き場]
出力: <名前>.png（実寸）・<名前>@2x.png・compare_<名前>.png（左=見本 / 中=本体の描画 / 右=差の印）。見本に無い状態は名前のまま PNG だけ。"""
import pathlib, sys
from PIL import Image, ImageChops
src, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
ref = pathlib.Path(__file__).resolve().parents[1] / 'docs/redesign/v3/screens_round'
cmp = pathlib.Path(sys.argv[3]) if len(sys.argv) > 3 else out
MOCK = {'title': '01_title', 'harbor': '02_harbor', 'shop': '03_shop', 'gear': '04_gear', 'chart': '05_chart', 'journal': '06_journal', 'newfish': '09_newfish', 'goals': '11_goals', 'archive': '12_archive',
        'lab': '13_lab', 'uki': '14_uki', 'uki_out': '15_uki_out', 'uki_back': '16_uki_back', 'uki_hull': '17_uki_hull', 'fishing': '18_fishing', 'fishing_bite': '19_fishing_bite', 'fishing_reel': '20_fishing_reel',
        'specialty': '21_specialty', 'forecast': '22_forecast', 'storm': '23_storm', 'rescue': '24_rescue', 'summary': '25_summary', 'summary_storm': '25b_summary_storm', 'summary_lost': '25c_summary_lost',
        'sales': '26_sales', 'lastdive': '27_lastdive',
        'guide': '28_guide', 'guide_beacon': '28b_guide_beacon', 'guide_last': '28c_guide_last', 'savefail_blocked': '29_savefail_blocked', 'savefail': '29b_savefail'}
out.mkdir(parents=True, exist_ok=True); cmp.mkdir(parents=True, exist_ok=True)
for f in sorted(src.glob('*.ppm')):
    n = f.stem; im = Image.open(f).convert('RGB'); name = 'round_' + MOCK.get(n, n)
    assert im.size == (466, 466), (n, im.size)
    im.save(out / f'{name}.png'); im.resize((932, 932), Image.NEAREST).save(out / f'{name}@2x.png')
    m = ref / f'{name}.png'
    if n in MOCK and m.exists():
        mock = Image.open(m).convert('RGB'); diff = ImageChops.difference(mock, im).convert('L').point(lambda v: 255 if v > 24 else 0)
        W = Image.new('RGB', (466 * 3 + 20, 466), (40, 40, 40)); W.paste(mock, (0, 0)); W.paste(im, (476, 0)); W.paste(diff.convert('RGB'), (952, 0))
        W.save(cmp / f'compare_{name}.png'); print(name, 'diff pixels', sum(1 for v in diff.getdata() if v))
