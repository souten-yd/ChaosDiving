#!/usr/bin/env python3
"""test/render_screens が書いた PPM を PNG にし、見本（design/docs/redesign/v3/screens）と並べた比較画像を作る。
使い方: python tools/compare_screens.py <ppm の置き場> <出力の置き場> [見本の置き場] [比較画像の置き場]
画面の作り直し 2 は: tools/compare_screens.py <ppm> <出力> docs/redesign/v3/screens2 docs/redesign/v3/screens2（見本と同じ所へ compare_*.png だけを置く）
出力: <名前>.png（実寸）・<名前>@3x.png・compare_<名前>.png（左=見本 / 中=本体の描画 / 右=差の印 を 2 倍で）"""
import pathlib, sys
from PIL import Image, ImageChops
src, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
ref = pathlib.Path(sys.argv[3]) if len(sys.argv) > 3 else pathlib.Path(__file__).resolve().parents[2] / 'design/docs/redesign/v3/screens'
MOCK = {'title': 'cores3_01_title', 'harbor': 'cores3_02_harbor', 'shop': 'cores3_03_shop', 'gear': 'cores3_04_gear', 'chart': 'cores3_05_chart', 'journal': 'cores3_06_journal', 'newfish': 'cores3_09_newfish'}
MOCK.update({'goals': 'cores3_11_goals', 'archive': 'cores3_12_archive', 'archive_unknown': 'cores3_12b_archive_unknown', 'lab': 'cores3_13_lab', 'uki': 'cores3_14_uki', 'uki_out': 'cores3_15_uki_out',
             'uki_back': 'cores3_16_uki_back', 'uki_hull': 'cores3_17_uki_hull', 'uki_module': 'cores3_17b_uki_module', 'fishing': 'cores3_18_fishing', 'fishing_bite': 'cores3_19_fishing_bite',
             'fishing_reel': 'cores3_20_fishing_reel', 'specialty': 'cores3_21_specialty', 'forecast': 'cores3_22_forecast', 'storm': 'cores3_23_storm', 'rescue': 'cores3_24_rescue',
             'summary': 'cores3_25_summary', 'summary_storm': 'cores3_25b_summary_storm', 'summary_lost': 'cores3_25c_summary_lost', 'lastdive': 'cores3_27_lastdive',
             'guide': 'cores3_28_guide', 'guide_beacon': 'cores3_28b_guide_beacon', 'guide_last': 'cores3_28c_guide_last', 'savefail_blocked': 'cores3_29_savefail_blocked', 'savefail': 'cores3_29b_savefail'})   # 画面の作り直し 2
cmp = pathlib.Path(sys.argv[4]) if len(sys.argv) > 4 else out
out.mkdir(parents=True, exist_ok=True); cmp.mkdir(parents=True, exist_ok=True)
for f in sorted(src.glob('*.ppm')):
    n = f.stem; im = Image.open(f).convert('RGB'); name = MOCK.get(n, n)
    im.save(out / f'{name}.png'); im.resize((960, 720), Image.NEAREST).save(out / f'{name}@3x.png')
    m = ref / f'{MOCK[n]}.png' if n in MOCK else None
    if m and m.exists():
        mock = Image.open(m).convert('RGB'); diff = ImageChops.difference(mock, im).convert('L').point(lambda v: 255 if v > 24 else 0)
        W = Image.new('RGB', (320 * 2 * 3 + 20, 480), (40, 40, 40))
        W.paste(mock.resize((640, 480), Image.NEAREST), (0, 0)); W.paste(im.resize((640, 480), Image.NEAREST), (650, 0)); W.paste(diff.convert('RGB').resize((640, 480), Image.NEAREST), (1300, 0))
        W.save(cmp / f'compare_{name}.png'); print(name, 'diff pixels', sum(1 for v in diff.getdata() if v))
