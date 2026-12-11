#!/usr/bin/env python3
"""一枚絵の動き・天気・時間帯（tools/scenefx）の試験。
目的と根拠:
- 同じ条件（画面・時刻 ms・分・天気・種・丸い画面か）なら同じ絵が出る（本体の host 試験が同じ CRC を出せば、式が揃っている証拠になる）→ golden.json
- 時刻を渡すと決まった時間帯になる（依頼: 朝 5–9・昼 9–16・夕 16–19・夜 19–5、境から 16 分かけて移る）
- 潮と日から天気が決まる（Clear→晴れ・Haze→霧・Current→風雨・7 日目→嵐）
- 組（色×領域）は 1 画面 256 個まで（本体は 8bit の番号の表を持つ）
- 足した小さな絵は合計 300KB 以内（依頼: 数百 KB 以内。StopWatch は Wi-Fi で取る）
- ヘッダ include/chaos/scenefx_data.hpp が scenes.json と揃っている・港の patch が素材を作る道具の結果と揃っている
使い方: /data1tb/ControlDeck/runtime-lifecycle/.venv/bin/python tools/scenefx/test_scenefx.py   （golden の作り直しは --regen）"""
import json, pathlib, subprocess, sys, unittest, zlib
sys.dont_write_bytecode = True
HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import numpy as np
import sfx
GOLD = HERE / 'golden.json'
# (画面, t ms, 分 or None, 天気, 種, 丸い画面)
CASES = [('harbor', 0, None, 0, 1, False), ('harbor', 1234, 12 * 60, 0, 3, False), ('harbor', 2500, 17 * 60, 1, 2, False), ('harbor', 900, 22 * 60, 2, 5, False), ('harbor', 2610, 6 * 60, 3, 1, False),
         ('harbor', 700, 19 * 60 + 8, 0, 1, False), ('harbor', 900, 21 * 60, 3, 1, True), ('harbor', 900, 10 * 60, 0, 1, True),
         ('title', 500, None, 0, 1, False), ('title', 1500, 23 * 60, 0, 4, False), ('title', 800, 11 * 60, 2, 1, True),
         ('fish', 300, None, 0, 1, False), ('fish', 2000, 18 * 60, 2, 2, False), ('fish', 2000, 2 * 60, 1, 2, True),
         ('storm', 400, None, 3, 1, False), ('storm', 2700, 1 * 60, 3, 2, True), ('shop', 100, None, 0, 1, False), ('shop', 1900, 20 * 60, 3, 1, True)]
def crc(case):
    """RGB565（リトルエンディアン）の全画素の CRC32。丸い画面も 466x466 の四角のまま（円の外も含む）"""
    s, t, minute, wx, seed, rd = case; sc = sfx.scene(s); env = sfx.Env(s, minute, wx, seed); fr = sfx.Frame(sc, env, t, rd)
    flash, fs, fh = sfx.flash_level(env, t)
    if sc.d.get('indoor') and flash: flash >>= 1
    per = next((e['period'] for e in sc.d['fx'] if e['fx'] == 'neon'), 0); pulse = 64 if not per else 52 + ((sfx.SIN8[(t * 256 // per) & 255] + 127) * 28 // 254)
    tab, lit = sfx.build_tables(sc, env, flash, pulse); sfx.base_layer(fr, tab, lit)
    if rd: sfx.extend_round(fr, env)
    sfx.draw_fx(fr, flash, fs, fh); sfx.draw_weather(fr, flash, fs, fh)
    return zlib.crc32(fr.F.astype('<u2').tobytes())
def key(c): return '/'.join(map(str, c))
class T(unittest.TestCase):
    def test_golden(self):
        g = json.loads(GOLD.read_text())
        for c in CASES: self.assertEqual(g[key(c)], crc(c), key(c))
    def test_deterministic(self):
        self.assertEqual(crc(CASES[4]), crc(CASES[4]))
    def test_tod(self):
        S = sfx.tod_state; N = sfx.TOD.index
        for m, want in ((4 * 60 + 59, 'night'), (5 * 60 + 16, 'dawn'), (8 * 60 + 59, 'dawn'), (9 * 60 + 16, 'day'), (15 * 60 + 59, 'day'), (16 * 60 + 16, 'dusk'), (19 * 60 + 16, 'night'), (0, 'night'), (23 * 60 + 59, 'night')):
            self.assertEqual(S(m), (N(want), N(want), 0), m)
        self.assertEqual(S(5 * 60), (N('night'), N('dawn'), 0)); self.assertEqual(S(16 * 60 + 8), (N('day'), N('dusk'), 128)); self.assertEqual(S(19 * 60 + 15), (N('dusk'), N('night'), 240))
    def test_weather(self):
        self.assertEqual([sfx.weather_of(d, t) for d, t in ((1, 0), (2, 1), (3, 2), (7, 2), (7, 0))], [0, 1, 2, 3, 3])
    def test_classes_fit_8bit(self):
        for n in sfx.DEF['scenes']: self.assertLessEqual(len(sfx.scene(n).classes), 256, n)
    def test_weather_changes_picture(self):
        a = [crc(('harbor', 900, 12 * 60, w, 1, False)) for w in range(4)]; self.assertEqual(len(set(a)), 4)
        b = [crc(('harbor', 900, m, 0, 1, False)) for m in (6 * 60, 12 * 60, 17 * 60, 23 * 60)]; self.assertEqual(len(set(b)), 4)
    def test_fix_region_untouched(self):
        """港の下の操作の場所（y>=180）は、どの時間帯・天気でも元の絵のまま（札の下地を変えない）"""
        base = np.array(sfx.render('harbor', 0, None, 0, 1, False, 'day'))[181:]
        for tod in sfx.TOD:
            for w in range(4): self.assertTrue((np.array(sfx.render('harbor', 2610, None, w, 1, False, tod))[181:] == base).all(), (tod, w))
    def test_asset_budget(self):
        fs = sorted(sfx.FX.glob('sx_*.png')); self.assertGreater(len(fs), 20); self.assertLess(sum(f.stat().st_size for f in fs), 300 * 1024)
        for f in fs: self.assertLessEqual(len(f.stem), 15, f.name)   # cdpack の名前の幅
    def test_header_in_sync(self):
        self.assertEqual(subprocess.run([sys.executable, str(HERE / 'export_header.py'), '--check']).returncode, 0, 'export_header.py を流し直す')
    def test_patch_in_sync(self):
        import make_fx_assets as A
        self.assertEqual(A.lift_harbor(), sfx.DEF['scenes']['harbor']['patch'])
if __name__ == '__main__':
    if '--regen' in sys.argv:
        GOLD.write_text(json.dumps({key(c): crc(c) for c in CASES}, indent=1) + '\n'); print('golden.json を作り直した'); sys.exit(0)
    unittest.main()
