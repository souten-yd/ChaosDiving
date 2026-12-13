#!/usr/bin/env python3
"""設定の画面の札（assets/v2/gfx → spr_gfx.cds）が、C++ の参照と assets と pack.json の間で揃っていることの試験（tools/test_screen_plates.py と同じ考え）。
- src/settings_v3.h・include/chaos/settings.hpp が名前で引く札（"g_..."）は、gfx/plates.json に全部ある。逆に、使われない札は無い（作り道具の足し忘れ・消し忘れを防ぐ）
- gfx/*.png が 1 枚ずつ pack.json の spr_gfx.cds に入っている（外の素材。本体の予備には入れない）。spr_scr.cds には札を足さない（配り直しを避ける）
- 札の名前は 15 字まで（cdpack の名前の幅）。画面の枠に入る幅（StopWatch の項目 150px・CoreS3 の項目 148px の札 2 枚ぶん）に収まる
- 港の札「設定」は 港の絵（screens_v3.h・screens_round.h）から kPlSet の名前で引く"""
import json, pathlib, re, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
META = json.loads((ROOT / 'assets/v2/gfx/plates.json').read_text())
SRC = (ROOT / 'src/settings_v3.h').read_text() + (ROOT / 'include/chaos/settings.hpp').read_text()
SCREENS = (ROOT / 'src/screens_v3.h').read_text() + (ROOT / 'src/screens_round.h').read_text() + (ROOT / 'src/screens2_v3.h').read_text()
class T(unittest.TestCase):
    def referenced(self):
        names = set(re.findall(r'"(g_[a-z0-9_]+)"', SRC))
        # 状態から選ぶ札は表で持つ（snd・q・item・state）。表の中の名前も上の正規表現で拾える。無印と h の組は gs::snd・gs::q が作る
        return names
    def test_every_reference_exists(self):
        names = self.referenced()
        self.assertGreater(len(names), 25)
        for n in sorted(names): self.assertIn(n, META, f'settings_v3.h が引く札が無い: {n}')
    def test_no_unused_plates(self):
        used = self.referenced()
        for n in META: self.assertIn(n, used, f'使われない札: {n}（tools/make_gfx_plates.py から消す）')
    def test_pack_has_everything(self):
        pack = json.loads((ROOT / 'assets/v2/pack.json').read_text())
        g = next(it for it in pack['items'] if it['out'] == 'spr_gfx.cds')
        got = {s['name'] for s in g['sprites']}
        self.assertEqual(got, set(META))
        self.assertFalse(g.get('builtin'), '本体の予備に入れない（外の素材。取れなければ港の札は「音」のまま）')
        for n in got: self.assertLessEqual(len(n), 15, n)
        scr = next(it for it in pack['items'] if it['out'] == 'spr_scr.cds')
        self.assertTrue(all(not s['name'].startswith('g_set') for s in scr['sprites']), 'spr_scr.cds へ札を足さない')
    def test_assets_exist_and_fit(self):
        for n, v in META.items():
            self.assertTrue((ROOT / f'assets/v2/gfx/{n}.png').exists(), n)
        for n in ('g_snd', 'g_gfx', 'g_fine', 'g_shaft', 'g_far', 'g_wash', 'g_deco', 'g_drift', 'g_fullh', 'g_half', 'g_onh', 'g_off'): self.assertLessEqual(META[n]['w'], 70, n)
        for n in ('g_order', 'g_next', 'g_cushd'): self.assertLessEqual(META[n]['w'], 230, n)   # 円の内側（半径 217）の横幅に収まる
        self.assertTrue(len(list((ROOT / 'assets/v2/gfx').glob('*.png'))) == len(META))
    def test_harbor_uses_set_plate(self):
        self.assertIn('kPlSet', SCREENS)
        self.assertIn('kPlSet="g_set"', SRC.replace(' ', ''))
if __name__ == '__main__': unittest.main()
