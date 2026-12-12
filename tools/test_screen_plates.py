#!/usr/bin/env python3
"""新しい画面の札・小さな絵が、C++（src/screens_v3.h）の参照と assets の間で揃っていることの試験。
- screens_v3.h が名前で引く札（"h_exit" "sn%02d" など）は、tools/make_screen_assets.py が作った scr/plates.json に全部ある
- scr/*.png 1 枚ずつが pack.json の spr_scr.cds に入っている（外の素材として配られる）。下地 7 枚も layer として入っている
- 札の名前は 15 字まで（cdpack の名前の幅）"""
import json, pathlib, re, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
META = json.loads((ROOT / 'assets/v2/scr/plates.json').read_text())
SRC = (ROOT / 'src/screens_v3.h').read_text() + (ROOT / 'src/screens2_v3.h').read_text() + (ROOT / 'src/screens_round.h').read_text() + (ROOT / 'src/fishing_view.h').read_text()   # 釣り（F1）の絵も同じ決まり。 画面の作り直し 2・丸い画面も同じ決まり（丸い画面は札を増やさない）
BGS = ('title', 'harbor', 'shop', 'gear', 'chart', 'journal', 'newfish', 'fish', 'storm')
class T(unittest.TestCase):
    def test_every_reference_exists(self):
        lits = set(re.findall(r'"([a-z][a-z0-9_%]*)"', SRC))
        names = set(META)
        checked = 0
        for l in sorted(lits):
            if '%s' in l or not ('_' in l or '%' in l): continue      # 種類の組み立て（if_/ig_ + kindKey）と、札でない文字列
            pat = re.compile('^' + re.escape(l).replace('%02d', r'\d\d').replace('%d', r'\d').replace('%u', r'\d').replace('%c', '[a-z]') + '$')
            self.assertTrue(any(pat.match(n) for n in names), f'screens_v3.h が引く札が無い: {l}')
            checked += 1
        self.assertGreater(checked, 200)
        for pre in ('if', 'ig'):
            for k in ('aji', 'ika', 'tako', 'star'): self.assertIn(f'{pre}_{k}', names)
        for k in ('aji', 'ika', 'tako', 'star'): self.assertIn(f'is_{k}', names); self.assertIn(f'ix_{k}', names)
    def test_species_plates_cover_all_species(self):
        for i in range(54): self.assertIn(f'sn{i:02d}', META); self.assertIn(f'sb{i:02d}', META)   # 50〜53＝図鑑の特別枠（異星の生き物）。species.hpp の SpeciesCount と同じ数（理由: 54 種に増えたのに札が 50 までだと、特別枠の名前が出ない退行になる）
    def test_pack_has_everything(self):
        pack = json.loads((ROOT / 'assets/v2/pack.json').read_text())
        scr = next(it for it in pack['items'] if it['out'] == 'spr_scr.cds')
        got = {s['name'] for s in scr['sprites']}
        self.assertEqual(got, set(META))
        self.assertFalse(scr.get('builtin'), '本体の予備に入れない（外の素材。取れなければ従来の画面）')
        for n in got: self.assertLessEqual(len(n), 15, n)
        outs = {it['out'] for it in pack['items']}
        for n in BGS: self.assertIn(f'scr_{n}.cdl', outs)
    def test_screens2_tables_cover_game_tables(self):
        # 札の番号は英字の元の表（目標 8・記録と遺物 6×3 行・研究 6・道具 4・海の種類 12）と同じ数だけある
        for i in range(8): self.assertIn(f'gl{i}', META)
        for i in range(6):
            self.assertIn(f'rs_t{i}', META); self.assertIn(f'lb_n{i}', META); self.assertIn(f'lb_n{i}h', META); self.assertIn(f'lb_e{i}', META)
            for j in range(3): self.assertIn(f'rs_l{i}_{j}', META)
        for i in range(4): self.assertIn(f'dr_mod{i}', META); self.assertIn(f'dr_md{i}', META); self.assertIn(f'rk{i}', META)
        for i in range(12): self.assertIn(f'bm{i}', META)
        for i in range(3): self.assertIn(f'dr_t{i}', META); self.assertIn(f'rs_term{i}', META); self.assertIn(f'lb_tab{i}', META); self.assertIn(f'lb_tab{i}h', META)
        import re as _re
        need = _re.search(r'need\[\]=\{([^}]*)\}', SRC).group(1)   # ready2() が確かめる札は実在する
        for n in _re.findall(r'"([^"]+)"', need): self.assertIn(n, META)
    def test_fishing_plates(self):
        # 釣り（F1・F2）: 強化の木の名前・効果の札は 3 枝（糸と針・市場・寄せ餌）x 6 段、数の単位は 万 億 兆 京（shortNum の unit 1〜4）。目的: 段や単位を足して札を忘れ、画面に文字が出ない退行を防ぐ
        for i in range(6):
            for pre in ('ln', 'le', 'mn', 'me', 'bn', 'be', 'sn', 'se'): self.assertIn(f'{pre}{i}', META)   # F2: 3 本目の枝（寄せ餌 bn/be）・F3: 4 本目の枝（星船の技術 sn/se）
        for i in range(1, 5): self.assertIn(f'fu_{i}', META)
        for k in ('ft_l', 'ft_m', 'ft_buy', 'ft_own', 'fs_cast', 'fs_again', 'fs_tree', 'fs_gold', 'fs_res', 'fs_none', 'fs_h0', 'fs_h1', 'fs_h2', 'fs_h3', 'rr_fish', 'rr_kinds', 'ft_b', 'fs_left', 'fs_empty', 'fs_cleared', 'fs_title', 'fs_chest', 'fw_storm', 'fw_haze', 'fw_rain', 'fw_night', 'h_left', 'ft_s', 'fs_need', 'fs_away', 'fs_got', 'h_away', 'fx_net', 'fx_well', 'fx_beam'): self.assertIn(k, META)   # F3: 星船の技術・留守の釣果・網の演出の札
        for i in range(4): self.assertIn(f'mt{i}', META)   # 素材 4 種の名前
        for k, v in META.items():
            if k.startswith(('ln', 'le', 'mn', 'me', 'bn', 'be', 'sn', 'se')) and k[2:].isdigit(): self.assertLessEqual(len(v['text']), 28, k)   # 札の文は 28 文字まで
    def test_guide_and_savefail_plates(self):
        # 案内の札は guide.hpp のページ数（7）× 題 1・行 4 と同じだけある。保存失敗・ボタンの札も揃う（目的: ページを足したのに札が無く英字へ戻る退行を防ぐ）
        n = len(re.findall(r'^\s*\{"\d / ', (ROOT / 'include/chaos/guide.hpp').read_text(), re.M))
        self.assertEqual(n, 7)
        for i in range(n):
            self.assertIn(f'gd_t{i}', META)
            for j in range(4): self.assertIn(f'gd_l{i}_{j}', META)
        for k in ('gd_skip', 'gd_prev', 'gd_next', 'gd_play', 'sf_t0', 'sf_t1', 'sf_a0', 'sf_a1', 'sf_b0', 'sf_retry', 'sf_exit', 'sf_save'): self.assertIn(k, META)
        for k, v in META.items():
            if k.startswith(('gd_l', 'gd_t', 'sf_')): self.assertLessEqual(v['w'], 260, k)   # 札は案内の枠（幅 308）の内側に入る
    def test_skill_plates(self):
        # スキルツリー（WORLD_PLAN 6c 改定・P4d）: マスすべてに名前 tn・効果の文 td があり、枝の名前・画面の札も揃う。目的: マスを足したのに札が無く空欄になる事故を防ぐ
        import skilltree_def as sd
        for i in range(len(sd.NODES)): self.assertIn(f'tn{i}', META)
        for i in range(len(sd.DESCS)): self.assertIn(f'td{i}', META)
        for i in range(len(sd.BR_JP)): self.assertIn(f'trb{i}', META)
        for k in ('sk_title', 'sk_up', 'sk_upx', 'sk_max', 'sk_lock', 'sk_all', 'sk_near', 'sk_nowl', 'sk_nextl', 'sk_bp', 'sk_biome', 'sk_memg', 'sk_part', 'sk_hint', 'h_tree', 'mm_title', 'mm_get', 'mm_new', 'mm_sum', 'fu_5'): self.assertIn(k, META)
        for i in range(len(sd.NODES)): self.assertLessEqual(META[f'tn{i}']['w'], 150, f'tn{i}')   # 名前は札の枠（カードの左 2/3）に入る
        for i in range(len(sd.DESCS)): self.assertLessEqual(META[f'td{i}']['w'], 250, f'td{i}')
        for k in ('kn0', 'ke0', 'xp_title', 'sk_t0', 'sk_dan', 'h_dan'): self.assertNotIn(k, META)   # 経験・段・旧い 33 スキルの札は無い
    def test_assets_exist(self):
        for n in META: self.assertTrue((ROOT / f'assets/v2/scr/{n}.png').exists(), n)
        for n in BGS: self.assertTrue((ROOT / f'assets/v2/bg/scr_{n}.png').exists(), n)
if __name__ == '__main__': unittest.main()
