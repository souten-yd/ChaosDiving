"""素材の道具（cdpack.py）の試験。python tools/test_cdpack.py（CI で実行）。PIL が要る。"""
import json, math, pathlib, struct, sys, tempfile, unittest, zlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import cdpack
from cdpack import Img, FrameDef, SpriteDef


def solid(w, h, c=(255, 0, 0, 255)):
    return Img(w, h, [c] * (w * h))


class T(unittest.TestCase):
    def test_header_layout(self):
        blob = cdpack.write_sprites([SpriteDef('a', [FrameDef(solid(3, 2), 70, 1, 1)])])
        self.assertEqual(blob[:4], b'CDS2')
        self.assertEqual(blob[4], 2)
        self.assertEqual(struct.unpack('<I', blob[12:16])[0], zlib.crc32(blob[16:]))
        off, w, h, ox, oy, ms = struct.unpack('<IHHhhH', blob[16 + 24:16 + 24 + 14])
        self.assertEqual((w, h, ox, oy, ms), (3, 2, 1, 1, 70))
        self.assertEqual(off % 4, 0)

    def test_opaque_pixel_never_becomes_key(self):
        c = (0xF8, 0x00, 0xF8, 255)  # rgb565 = 0xF81F になる色
        self.assertEqual(cdpack.rgb565(*c[:3]), cdpack.KEY)
        blob = cdpack.write_sprites([SpriteDef('k', [FrameDef(Img(1, 1, [c]), 100)])], 'key')
        pix = struct.unpack('<H', blob[16 + 24 + 16:16 + 24 + 18])[0]
        self.assertNotEqual(pix, cdpack.KEY)
        self.assertLessEqual(abs(pix - cdpack.KEY), 1)

    def test_transparent_becomes_key_and_a4_detected(self):
        im = Img(2, 1, [(1, 2, 3, 0), (9, 9, 9, 255)])
        blob = cdpack.write_sprites([SpriteDef('k', [FrameDef(im, 100)])])
        self.assertEqual(blob[5], 0)
        self.assertEqual(struct.unpack('<H', blob[56:58])[0], cdpack.KEY)
        half = Img(2, 1, [(255, 255, 255, 128), (0, 0, 0, 255)])
        blob = cdpack.write_sprites([SpriteDef('a', [FrameDef(half, 100)])])
        self.assertEqual(blob[5], 1)
        self.assertEqual(blob[-1] if len(blob) % 4 == 0 else 0, blob[-1])
        alpha = blob[16 + 24 + 16 + 4:16 + 24 + 16 + 5]
        self.assertEqual(alpha[0] >> 4, 8)  # 128/255 ≒ 8/15
        self.assertEqual(alpha[0] & 15, 15)

    def test_names_validated(self):
        for bad in ('', 'x' * 17, '日本語', 'a/b'):
            with self.assertRaises(ValueError):
                SpriteDef(bad, [])
        with self.assertRaises(ValueError):
            cdpack.write_manifest([('../x', 'sprite', 0, b'')], 1)
        with self.assertRaises(ValueError):
            cdpack.write_manifest([('y' * 29, 'sprite', 0, b'')], 1)

    def test_ima_roundtrip_quality_and_blocks(self):
        s = [int(9000 * math.sin(i * 0.05) + 2000 * math.sin(i * 0.3)) for i in range(5000)]
        for bb in (64, 256, 512):
            d, spb, nb = cdpack.ima_encode(s, bb)
            self.assertEqual(len(d), bb * nb)
            self.assertEqual(spb, (bb - 4) * 2 + 1)
            dec = cdpack.ima_decode(d, bb)[:len(s)]
            self.assertGreater(cdpack.snr_db(s, dec), 25)
            self.assertEqual(dec[0], s[0])
        with self.assertRaises(ValueError):
            cdpack.ima_encode(s, 1024)

    def test_downsample_does_not_alias(self):
        rms = lambda x: math.sqrt(sum(v * v for v in x) / len(x))
        tone = lambda f: [int(12000 * math.sin(2 * math.pi * f * i / 48000)) for i in range(9600)]
        self.assertGreater(rms(cdpack.resample(tone(3000), 48000, 16000)[50:-50]), 8000)   # 通過域はそのまま
        self.assertLess(rms(cdpack.resample(tone(12000), 48000, 16000)[50:-50]), 300)      # 新しいナイキスト(8k)より上は落とす（折り返し 4kHz にならない）
        self.assertEqual(len(cdpack.resample([0] * 480, 48000, 16000)), 160)

    def test_audio_header_and_loop(self):
        s = [0] * 3000
        blob = cdpack.write_audio(s, 16000, 1, 'ima', (100, 2900))
        rate, total, ls, le = struct.unpack('<IIII', blob[8:24])
        self.assertEqual((rate, total, ls, le), (16000, 3000, 100, 2900))
        with self.assertRaises(ValueError):
            cdpack.write_audio(s, 16000, 1, 'ima', (100, 9000))
        with self.assertRaises(ValueError):
            cdpack.write_audio([], 16000, 0)

    def test_sfx_auto_codec_switches_for_square(self):
        import make_placeholder_v2 as ph
        with tempfile.TemporaryDirectory() as t:
            spec = ph.make(t)
            cdpack.REPORT.clear()
            files, _ = cdpack.build_pack(spec, t, pathlib.Path(t) / 'out')
            self.assertEqual(files['sfx_warn.cda'][5], 0)  # 矩形波は PCM
            self.assertEqual(files['sfx_pop.cda'][5], 1)
            self.assertTrue(any('sfx_warn' in r for r in cdpack.REPORT))
            man = files['manifest2.bin']
            self.assertEqual(man[:4], b'CDM2')
            self.assertEqual(len(man), 16 + 40 * struct.unpack('<H', man[6:8])[0])

    def test_aseprite_trim_and_tags(self):
        from PIL import Image
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t)
            sheet = Image.new('RGBA', (8, 4), (0, 0, 0, 0))
            for x in range(3):
                sheet.putpixel((x, 1), (255, 0, 0, 255))
            sheet.save(t / 's.png')
            meta = {'frames': {'a': {'frame': {'x': 0, 'y': 0, 'w': 4, 'h': 4}, 'spriteSourceSize': {'x': 2, 'y': 3, 'w': 4, 'h': 4}, 'sourceSize': {'w': 10, 'h': 10}, 'duration': 90},
                               'b': {'frame': {'x': 4, 'y': 0, 'w': 4, 'h': 4}, 'spriteSourceSize': {'x': 0, 'y': 0, 'w': 4, 'h': 4}, 'sourceSize': {'w': 10, 'h': 10}, 'duration': 40}},
                    'meta': {'frameTags': [{'name': 'idle', 'from': 0, 'to': 0, 'direction': 'forward'}, {'name': 'run', 'from': 0, 'to': 1, 'direction': 'pingpong'}],
                             'slices': [{'name': 'anchor', 'keys': [{'frame': 0, 'pivot': {'x': 5, 'y': 9}}]}]}}
            (t / 's.json').write_text(json.dumps(meta))
            out = cdpack.sprites_from_item({'name': 'hero', 'sheet': 's.png', 'json': 's.json'}, t)
            self.assertEqual([s.name for s in out], ['hero_idle', 'hero_run'])
            self.assertEqual(out[1].loop, 2)
            f = out[1].frames[0]
            self.assertEqual((f.ox, f.oy, f.ms), (5 - 2, 9 - 3, 90))  # トリムで切った分だけ原点がずれる
            self.assertEqual(out[1].frames[1].ms, 40)

    def test_mediaforge_rgb565(self):
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t)
            raw = struct.pack('<HHHH', cdpack.KEY, 0x07E0, 0xF800, cdpack.KEY)
            (t / 'x.rgb565').write_bytes(raw)
            (t / 'x.json').write_text(json.dumps({'width': 2, 'height': 1, 'frames': 2}))
            out = cdpack.sprites_from_item({'name': 'x', 'rgb565': 'x.rgb565', 'json': 'x.json'}, t)[0]
            self.assertEqual(len(out.frames), 2)
            self.assertEqual(out.frames[0].img.px[0][3], 0)       # 0xF81F は透明
            self.assertEqual(out.frames[0].img.px[1], (0, 255, 0, 255))
            (t / 'x.json').write_text(json.dumps({'width': 3, 'height': 1, 'frames': 2}))
            with self.assertRaises(ValueError):                    # 大きさが合わなければ明確に失敗
                cdpack.sprites_from_item({'name': 'x', 'rgb565': 'x.rgb565', 'json': 'x.json'}, t)

    def test_layer_and_tilemap_validation(self):
        with self.assertRaises(ValueError):
            cdpack.write_layer(Img(1, 1, [(0, 0, 0, 0)]), mode='opaque')
        with self.assertRaises(ValueError):
            cdpack.write_tilemap([solid(3, 3)], 3, 3, [[0]])
        blob = cdpack.write_tilemap([solid(2, 2), solid(2, 2)], 2, 2, [[0, 1], [None, 1]])
        self.assertEqual(blob[:4], b'CDL2')
        self.assertEqual(struct.unpack('<I', blob[16:20])[0], zlib.crc32(blob[48:]))



def decode_layer(blob):
    """CDL2 を読み戻す（mode 0〜4）。tiles は枚数×(w*h) の RGB565 の列（色キーの画素は key の色）。返り値: (mode, keyIdx, key, w, h, count, 画素の列, 地図)"""
    assert blob[:4] == b'CDL2'
    mode, key, kind = blob[6], struct.unpack('<H', blob[12:14])[0], blob[5]
    w, h, cols, rows, count, kidx = struct.unpack('<HHHHHH', blob[20:32])
    pix_off, map_off, alpha_off, pal_off = struct.unpack('<IIII', blob[32:48])
    n = w * h * (count if kind == 1 else 1)
    if mode >= 3:
        assert pal_off == 48 and pal_off % 4 == 0 and pix_off % 4 == 0
        pal = struct.unpack('<256H', blob[pal_off:pal_off + 512])
        idx = blob[pix_off:pix_off + n]
        px = [pal[i] for i in idx]
    else:
        px = list(struct.unpack('<%dH' % n, blob[pix_off:pix_off + n * 2]))
    mp = struct.unpack('<%dH' % (cols * rows), blob[map_off:map_off + cols * rows * 2]) if kind == 1 else ()
    return mode, kidx, key, w, h, count, px, mp


class Pal8(unittest.TestCase):
    """CDL2 の 8bit パレット（mode 3 色キー・4 不透明）。目的: 256 色以下の層・タイルを無劣化で半分の大きさにし、
    256 色を超えるものは 16bit のまま。0.9.6 と同じ束は --no-pal8（pal8=False）で作れる。"""

    def img(self, w, h, ncolors, with_key=False):
        px = []
        for i in range(w * h):
            if with_key and i % 5 == 0:
                px.append((9, 9, 9, 0))
            else:
                c = i % ncolors
                px.append(((c * 8) & 255, ((c // 32) * 8 + 4) & 255, (c * 3) & 255, 255))
        return Img(w, h, px)

    def test_layer_opaque_becomes_mode4_and_lossless(self):
        im = self.img(16, 9, 200)
        a = cdpack.write_layer(im, mode='opaque', pal8=False)
        b = cdpack.write_layer(im, mode='opaque')
        self.assertEqual((a[6], b[6]), (2, 4))
        self.assertEqual(decode_layer(a)[6], decode_layer(b)[6])
        self.assertLess(len(b), len(a) + 512)
        self.assertEqual(struct.unpack('<I', b[16:20])[0], zlib.crc32(b[48:]))
        self.assertEqual(struct.unpack('<I', b[32:36])[0] % 4, 0)

    def test_layer_key_becomes_mode3_with_key_index(self):
        im = self.img(10, 10, 40, with_key=True)
        a = cdpack.write_layer(im, mode='key', pal8=False)
        b = cdpack.write_layer(im, mode='key')
        self.assertEqual((a[6], b[6]), (0, 3))
        da, db = decode_layer(a), decode_layer(b)
        self.assertEqual(da[6], db[6])
        self.assertEqual(db[1], 255)   # keyIdx
        self.assertEqual(db[2], cdpack.KEY)
        self.assertIn(cdpack.KEY, db[6])   # 透明の画素は key の色に戻る

    def test_too_many_colors_stays_16bit(self):
        self.assertEqual(cdpack.write_layer(self.img(32, 32, 300), mode='opaque')[6], 2)
        self.assertEqual(cdpack.write_layer(self.img(16, 16, 256), mode='opaque')[6], 4)   # ちょうど 256 色は入る
        self.assertEqual(cdpack.write_layer(self.img(16, 16, 255), mode='key')[6], 3)   # key 以外が 255 色までなら入る
        self.assertEqual(cdpack.write_layer(self.img(16, 16, 256), mode='key')[6], 0)   # key 以外が 256 色だと key の番号が無い→16bit
        im = Img(2, 1, [(255, 255, 255, 128), (0, 0, 0, 255)])
        self.assertEqual(cdpack.write_layer(im, mode='a4')[6], 1)   # A4 は対象外

    def test_tilemap_shares_one_palette(self):
        tiles = [self.img(4, 4, 20, with_key=True), self.img(4, 4, 60)]
        a = cdpack.write_tilemap(tiles, 4, 4, [[0, 1, None]], mode='key', pal8=False)
        b = cdpack.write_tilemap(tiles, 4, 4, [[0, 1, None]], mode='key')
        self.assertEqual((a[6], b[6]), (0, 3))
        da, db = decode_layer(a), decode_layer(b)
        self.assertEqual(da[6], db[6])
        self.assertEqual(da[7], db[7])
        self.assertEqual(db[5], 2)

    def test_no_pal8_pack_has_only_16bit_layers_and_env(self):
        import os
        spec = {'packVersion': 1, 'items': []}
        with tempfile.TemporaryDirectory() as tmp:
            im = self.img(8, 8, 30)
            try:
                from PIL import Image
            except ImportError:
                self.skipTest('PIL が無い')
            im2 = Image.new('RGBA', (8, 8))
            im2.putdata(im.px)
            im2.save(pathlib.Path(tmp) / 'a.png')
            spec['items'] = [{'type': 'layer', 'out': 'l.cdl', 'image': 'a.png', 'mode': 'opaque'}]
            f8, _ = cdpack.build_pack(spec, tmp, pathlib.Path(tmp) / 'o8')
            f16, _ = cdpack.build_pack(spec, tmp, pathlib.Path(tmp) / 'o16', pal8=False)
            self.assertEqual((f8['l.cdl'][6], f16['l.cdl'][6]), (4, 2))
            os.environ['CDPACK_NO_PAL8'] = '1'
            try:
                fe, _ = cdpack.build_pack(spec, tmp, pathlib.Path(tmp) / 'oe')
            finally:
                del os.environ['CDPACK_NO_PAL8']
            self.assertEqual(fe['l.cdl'], f16['l.cdl'])
            spec['items'][0]['pal8'] = False
            fo, _ = cdpack.build_pack(spec, tmp, pathlib.Path(tmp) / 'oo')
            self.assertEqual(fo['l.cdl'], f16['l.cdl'])
            self.assertEqual(decode_layer(f8['l.cdl'])[6], decode_layer(f16['l.cdl'])[6])


class RealPack(unittest.TestCase):
    """assets/v2/pack.json（デザイン担当の素材）の検査。目的: 予備が小さいこと・名前が dive_v2.h と合うこと。"""
    @classmethod
    def setUpClass(cls):
        root = pathlib.Path(__file__).resolve().parents[1] / 'assets/v2'
        spec = json.loads((root / 'pack.json').read_text())
        cls.files, cls.builtin = cdpack.build_pack(spec, root, tempfile.mkdtemp())

    def test_builtin_is_small(self):
        self.assertLessEqual(sum(len(b) for b in self.builtin.values()), 100 * 1024)

    def test_diver_moves_present(self):
        for f, names in (('spr_diver.cds', ['diver_swim', 'diver_idle', 'diver_bubble', 'diver_tired', 'diver_ascend', 'diver_hit']), ('spr_main.cds', ['diver_swim', 'diver_idle', 'fish_aji'])):
            blob = self.files[f]
            n = struct.unpack('<H', blob[6:8])[0]
            got = [blob[16 + 24 * i:16 + 24 * i + 16].rstrip(b'\0').decode() for i in range(n)]
            for nm in names:
                self.assertIn(nm, got)

    def test_sfx_onset_and_silence_guard(self):
        import prep_sfx
        r = 8000
        x = [0.0] * 4000 + [0.5] * 800 + [0.0] * 4000
        self.assertLess(abs(prep_sfx.onset(x, r) - (4000 - 40)), 41)
        y, rep = prep_sfx.process(x, r, 0.05)
        self.assertLessEqual(rep['seconds'], 0.06)

if __name__ == '__main__':
    unittest.main()
