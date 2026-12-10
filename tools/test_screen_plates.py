#!/usr/bin/env python3
"""新しい画面の札・小さな絵が、C++（src/screens_v3.h）の参照と assets の間で揃っていることの試験。
- screens_v3.h が名前で引く札（"h_exit" "sn%02d" など）は、tools/make_screen_assets.py が作った scr/plates.json に全部ある
- scr/*.png 1 枚ずつが pack.json の spr_scr.cds に入っている（外の素材として配られる）。下地 7 枚も layer として入っている
- 札の名前は 15 字まで（cdpack の名前の幅）"""
import json, pathlib, re, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
META = json.loads((ROOT / 'assets/v2/scr/plates.json').read_text())
SRC = (ROOT / 'src/screens_v3.h').read_text()
class T(unittest.TestCase):
    def test_every_reference_exists(self):
        lits = set(re.findall(r'"([a-z][a-z0-9_%]*)"', SRC))
        names = set(META)
        checked = 0
        for l in sorted(lits):
            if '%s' in l or not ('_' in l or '%' in l): continue      # 種類の組み立て（if_/ig_ + kindKey）と、札でない文字列
            pat = re.compile('^' + re.escape(l).replace('%02d', r'\d\d').replace('%d', r'\d') + '$')
            self.assertTrue(any(pat.match(n) for n in names), f'screens_v3.h が引く札が無い: {l}')
            checked += 1
        self.assertGreater(checked, 80)
        for pre in ('if', 'ig'):
            for k in ('aji', 'ika', 'tako', 'star'): self.assertIn(f'{pre}_{k}', names)
        for k in ('aji', 'ika', 'tako', 'star'): self.assertIn(f'is_{k}', names); self.assertIn(f'ix_{k}', names)
    def test_species_plates_cover_all_species(self):
        for i in range(50): self.assertIn(f'sn{i:02d}', META); self.assertIn(f'sb{i:02d}', META)
    def test_pack_has_everything(self):
        pack = json.loads((ROOT / 'assets/v2/pack.json').read_text())
        scr = next(it for it in pack['items'] if it['out'] == 'spr_scr.cds')
        got = {s['name'] for s in scr['sprites']}
        self.assertEqual(got, set(META))
        self.assertFalse(scr.get('builtin'), '本体の予備に入れない（外の素材。取れなければ従来の画面）')
        for n in got: self.assertLessEqual(len(n), 15, n)
        outs = {it['out'] for it in pack['items']}
        for n in ('title', 'harbor', 'shop', 'gear', 'chart', 'journal', 'newfish'): self.assertIn(f'scr_{n}.cdl', outs)
    def test_assets_exist(self):
        for n in META: self.assertTrue((ROOT / f'assets/v2/scr/{n}.png').exists(), n)
        for n in ('title', 'harbor', 'shop', 'gear', 'chart', 'journal', 'newfish'): self.assertTrue((ROOT / f'assets/v2/bg/scr_{n}.png').exists(), n)
if __name__ == '__main__': unittest.main()
