#!/usr/bin/env python3
"""test/render_screens が書いた PPM を PNG にし、見本（design/docs/redesign/v3/screens）と並べた比較画像を作る。
使い方: python tools/compare_screens.py <ppm の置き場> <出力の置き場> [見本の置き場]
出力: <名前>.png（実寸）・<名前>@3x.png・compare_<名前>.png（左=見本 / 中=本体の描画 / 右=差の印 を 2 倍で）"""
import pathlib, sys
from PIL import Image, ImageChops
src, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
ref = pathlib.Path(sys.argv[3]) if len(sys.argv) > 3 else pathlib.Path(__file__).resolve().parents[2] / 'design/docs/redesign/v3/screens'
MOCK = {'title': 'cores3_01_title', 'harbor': 'cores3_02_harbor', 'shop': 'cores3_03_shop', 'gear': 'cores3_04_gear', 'chart': 'cores3_05_chart', 'journal': 'cores3_06_journal', 'newfish': 'cores3_09_newfish'}
out.mkdir(parents=True, exist_ok=True)
for f in sorted(src.glob('*.ppm')):
    n = f.stem; im = Image.open(f).convert('RGB'); name = MOCK.get(n, n)
    im.save(out / f'{name}.png'); im.resize((960, 720), Image.NEAREST).save(out / f'{name}@3x.png')
    m = ref / f'{MOCK[n]}.png' if n in MOCK else None
    if m and m.exists():
        mock = Image.open(m).convert('RGB'); diff = ImageChops.difference(mock, im).convert('L').point(lambda v: 255 if v > 24 else 0)
        W = Image.new('RGB', (320 * 2 * 3 + 20, 480), (40, 40, 40))
        W.paste(mock.resize((640, 480), Image.NEAREST), (0, 0)); W.paste(im.resize((640, 480), Image.NEAREST), (650, 0)); W.paste(diff.convert('RGB').resize((640, 480), Image.NEAREST), (1300, 0))
        W.save(out / f'compare_{name}.png'); print(name, 'diff pixels', sum(1 for v in diff.getdata() if v))
