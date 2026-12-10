#!/usr/bin/env python3
"""新しい潜水の絵（泡・ため・ダッシュ・魚の状態・タコの穴・星ものの消えかけ・かごの札）が、C++（src/dive3_view.h）の参照・手先の位置と assets の間で揃っていることの試験。
目的: 絵の名前の取り違えや、手先の位置（anchors.json）と C++ の kHand のずれを、描画を見る前に見張る。根拠: 絵は design の正本から tools/make_v3_sprites.py が写す。
- C++ が bind() で引く名前は、全部 pack.json のどれかの sprite にある（外の素材。本体の予備には入れない）
- 絵のコマ数が C++ の使い方と合う（弾 2・弾ける 4・包む輪 2・ため 3・ダッシュ 2・穴 6・星の消えかけ 4・札 1/1/2）
- kHand は anchors.json の hand（原点 (48,24) を引いた値）と同じ
- 名前は 15 字まで"""
import json, pathlib, re, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
PACK = json.loads((ROOT / 'assets/v2/pack.json').read_text())
VIEW = (ROOT / 'src/dive3_view.h').read_text()
def table():
    t = {}
    for it in PACK['items']:
        if it['type'] == 'sprites':
            for s in it['sprites']: t[(it['out'], s['name'])] = len(s['frames'])
    return t
T = table()
def frames(out, name): return T[(out, name)]
class V3Sprites(unittest.TestCase):
    def test_bubbles(self):
        for s in 'sml':
            self.assertEqual(frames('spr_bub.cds', f'b_shot_{s}'), 2)
            self.assertEqual(frames('spr_bub.cds', f'b_pop_{s}'), 4)   # 弾ける 4 コマ（C++ は min(3, k*4)）
            self.assertEqual(frames('spr_bub.cds', f'b_wrap_{s}'), 2)
        self.assertEqual(frames('spr_bub.cds', 'ink'), 4)
    def test_diver(self):
        self.assertEqual(frames('spr_diver.cds', 'diver_charge'), 3)
        self.assertEqual(frames('spr_diver.cds', 'diver_dash'), 2)
    def test_fish(self):
        want = {'f_aji_sur': 2, 'f_ika_sur': 2, 'f_ika_tir': 2, 'f_ika_jet': 4, 'f_aji_wrap': 3, 'f_ika_wrap': 3, 'f_tako_wrap': 3, 'f_star_wrap': 3,
                'f_star_fade': 4, 'f_tako_hole': 6, 'f_tako_empty': 1}
        for n, c in want.items(): self.assertEqual(frames('spr_fish.cds', n), c, n)
    def test_basket(self):
        for st, c in ((0, 1), (1, 1), (2, 2)):
            for p in 'amb': self.assertEqual(frames('spr_ui.cds', f'bk_t{st}_{p}'), c)
        for n in ('bk_c_aji', 'bk_c_ika', 'bk_c_tako', 'bk_c_star', 'bk_slot', 'bk_slotp'): self.assertEqual(frames('spr_ui.cds', n), 1)
        for n in ('bk_f6', 'bk_f14', 'bk_f22'): self.assertEqual(frames('spr_ui.cds', n), 2)
    def test_cpp_names_exist(self):
        names = {n for (_, n) in T}
        lits = set(re.findall(r'"((?:b_|f_|bk_|diver_|ink)[a-z0-9_%]*)"', VIEW))
        self.assertGreater(len(lits), 14)
        for l in sorted(lits):
            if '%' in l: continue   # b_shot_%c など。組み立ては test_bubbles・test_basket が見る
            self.assertIn(l, names, f'dive3_view.h が引く絵が無い: {l}')
    def test_external_not_builtin(self):
        for it in PACK['items']:
            if it['out'] in ('spr_bub.cds', 'spr_fish.cds', 'spr_diver.cds', 'spr_ui.cds'): self.assertFalse(it.get('builtin'), it['out'])
    def test_names_fit(self):
        for (_, n) in T: self.assertLessEqual(len(n), 15, n)
    def test_hand_anchors(self):
        a = json.loads((ROOT / 'assets/v2/fx/anchors.json').read_text())
        w, h = a['size']; ox, oy = w // 2, h // 2
        m = re.search(r'kHand\[3\]\[2\]=\{\{([^}]*)\},\{([^}]*)\},\{([^}]*)\}\}', VIEW)
        self.assertTrue(m)
        got = [tuple(float(v) for v in g.split(',')) for g in m.groups()]
        want = [(a['hand'][f'charge_{i}'][0] - ox, a['hand'][f'charge_{i}'][1] - oy) for i in range(3)]
        self.assertEqual(got, want)
        # 原点は pack の diver と同じ (48,24)
        for it in PACK['items']:
            if it['out'] == 'spr_diver.cds':
                for s in it['sprites']:
                    if s['name'] in ('diver_charge', 'diver_dash'): self.assertEqual(s['origin'], [ox, oy])
if __name__ == '__main__': unittest.main()
