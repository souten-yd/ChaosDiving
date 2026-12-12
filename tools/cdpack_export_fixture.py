#!/usr/bin/env python3
"""C++ の host 試験用の入力を作る: <出力>/ に仮素材の pack（外の道）と、Python の復号結果（*.ref16 = i16 リトルエンディアン）。
C++ の復号が Python の復号とビット一致することを test_engine.cpp が確かめる。"""
import pathlib, struct, sys, tempfile
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import cdpack, make_placeholder_v2 as ph

def main(out):
    out = pathlib.Path(out)
    with tempfile.TemporaryDirectory() as tmp:
        spec = ph.make(tmp)
        files, builtin = cdpack.build_pack(spec, tmp, out / 'ext', pal8=False)   # 試験は 16bit の層（mode 0〜2）を読む。パレットは test_pal8 が別に確かめる
        _, b2 = cdpack.build_pack({'packVersion': 1, 'items': [i for i in spec['items'] if i.get('builtin')]}, tmp, out / 'bi', pal8=False)
    for name in ('sfx_pop.cda', 'sfx_catch.cda', 'bgm_dive.cda'):
        blob = files[name]
        pcm = cdpack.ima_decode(blob[48:], 256)
        total = struct.unpack('<I', blob[12:16])[0]
        (out / (name + '.ref16')).write_bytes(struct.pack('<%dh' % total, *pcm[:total]))
    return 0

if __name__ == '__main__':
    sys.exit(main(sys.argv[1]))
