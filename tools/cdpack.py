#!/usr/bin/env python3
"""素材の形式 v2 の書き手と取り込み（docs/ENGINE_V2.md が正本）。C++ 側の読み手は include/engine/format.hpp。
入力: PNG の連番・スプライトシート（Aseprite 互換 JSON）・MediaForge の rgb565・WAV。出力: CDS2/CDL2/CDA2/CDM2。
使い方: python tools/cdpack.py [--no-pal8] <pack.json> <出力フォルダ>   （pack.json の書き方は docs/ENGINE_V2.md）
層・タイルは 256 色以下なら自動で 8bit パレット（CDL2 mode 3・4）。--no-pal8（または環境変数 CDPACK_NO_PAL8=1・項目の "pal8": false）で 16bit のまま
"""
import json, math, os, pathlib, struct, sys, wave, zlib

KEY = 0xF81F  # MediaForge の rgb565 と同じ透過色
MAX_NAME = 16
MAX_PATH = 28
IMA_STEP = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
IMA_IDX = [-1,-1,-1,-1,2,4,6,8,-1,-1,-1,-1,2,4,6,8]


def rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def parse_color(s):
    if isinstance(s, int):
        return s
    s = s.lstrip('#')
    return rgb565(*bytes.fromhex(s))


def pad4(buf):
    while len(buf) % 4:
        buf.append(0)


def check_name(name, limit, what):
    if not name or not name.isascii() or len(name.encode()) > limit - (1 if what == 'path' else 0) or '/' in name or '..' in name:
        raise ValueError('%s %r は ASCII で %d 文字以内（/ や .. を含まない）' % (what, name, limit - (1 if what == 'path' else 0)))
    return name


# ---------------------------------------------------------------- 画像の取り込み
class Img:
    """RGBA の画素（行の列）。PNG は PIL、rgb565 は自前。"""
    def __init__(self, w, h, px):
        self.w, self.h, self.px = w, h, px  # px: [(r,g,b,a)] を行順

    def crop(self, x, y, w, h):
        return Img(w, h, [self.px[(y + j) * self.w + x + i] for j in range(h) for i in range(w)])


def load_png(path):
    from PIL import Image
    im = Image.open(path).convert('RGBA')
    return Img(im.width, im.height, list(im.getdata()))


def load_rgb565(path, w, h, frames=1):
    raw = pathlib.Path(path).read_bytes()
    if len(raw) != w * h * 2 * frames:
        raise ValueError('%s: 大きさ %d が %dx%dx%d コマ（%d バイト）と合わない' % (path, len(raw), w, h, frames, w * h * 2 * frames))
    out = []
    for f in range(frames):
        px = []
        for i in range(w * h):
            v = raw[(f * w * h + i) * 2] | (raw[(f * w * h + i) * 2 + 1] << 8)
            if v == KEY:
                px.append((0, 0, 0, 0))
            else:
                px.append((((v >> 11) & 31) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31, 255))
        out.append(Img(w, h, px))
    return out


def trim(img):
    """全透明の余白を切る。切った量（左・上）と新しい画像を返す。全部透明なら 1x1。"""
    xs = [i % img.w for i, p in enumerate(img.px) if p[3] > 0]
    ys = [i // img.w for i, p in enumerate(img.px) if p[3] > 0]
    if not xs:
        return 0, 0, Img(1, 1, [(0, 0, 0, 0)])
    x0, x1, y0, y1 = min(xs), max(xs), min(ys), max(ys)
    return x0, y0, img.crop(x0, y0, x1 - x0 + 1, y1 - y0 + 1)


class FrameDef:
    def __init__(self, img, ms=100, ox=0, oy=0):
        self.img, self.ms, self.ox, self.oy = img, ms, ox, oy


class SpriteDef:
    def __init__(self, name, frames, loop=0):
        self.name, self.frames, self.loop = check_name(name, MAX_NAME, 'name'), frames, loop


LOOPS = {'loop': 0, 'once': 1, 'pingpong': 2}


def origin_of(spec, w, h):
    if spec is None or spec == 'center':
        return w // 2, h // 2
    if spec == 'bottom-center':
        return w // 2, h - 1
    if spec == 'top-left':
        return 0, 0
    return int(spec[0]), int(spec[1])


def sprites_from_item(item, base):
    """pack.json の sprite 1 項目 → [SpriteDef]。4 つの入り方（frames / sheet+json / rgb565 / grid）。"""
    name = item['name']
    loop = LOOPS[item.get('loop', 'loop')]
    ms = item.get('ms', 100)
    org = item.get('origin')
    trim_it = item.get('trim', False)

    def mk(imgs, durs, nm, lp, pivot=None):
        frames = []
        for i, im in enumerate(imgs):
            ox, oy = (pivot if pivot else origin_of(org, im.w, im.h))
            d = durs[i] if isinstance(durs, list) else durs
            if trim_it:
                tx, ty, im = trim(im)
                ox, oy = ox - tx, oy - ty
            frames.append(FrameDef(im, d, ox, oy))
        return SpriteDef(nm, frames, lp)

    if 'frames' in item:
        imgs = [load_png(base / f) for f in item['frames']]
        return [mk(imgs, ms, name, loop)]
    if 'png' in item and 'grid' in item:
        sheet = load_png(base / item['png'])
        gw, gh = item['grid']
        n = item.get('count', (sheet.w // gw) * (sheet.h // gh))
        cols = sheet.w // gw
        imgs = [sheet.crop((i % cols) * gw, (i // cols) * gh, gw, gh) for i in range(n)]
        return [mk(imgs, ms, name, loop)]
    if 'rgb565' in item:  # MediaForge: <name>.rgb565 + 寸法の JSON
        meta = json.loads((base / item['json']).read_text()) if 'json' in item else {}
        w = meta.get('width', meta.get('w', item.get('w')))
        h = meta.get('height', meta.get('h', item.get('h')))
        n = meta.get('frames', meta.get('frame_count', item.get('count', 1)))
        if isinstance(n, list):
            n = len(n)
        if not w or not h:
            raise ValueError('rgb565 の寸法が JSON（width/height）にも item（w/h）にも無い: ' + item['rgb565'])
        imgs = load_rgb565(base / item['rgb565'], int(w), int(h), int(n))
        dur = meta.get('duration_ms', meta.get('frame_ms', ms))
        return [mk(imgs, dur, name, loop)]
    if 'sheet' in item:  # Aseprite 互換 JSON（frames は配列でもハッシュでも可・frameTags があれば 1 タグ = 1 スプライト）
        sheet = load_png(base / item['sheet'])
        meta = json.loads((base / item['json']).read_text())
        fr = meta['frames']
        if isinstance(fr, dict):
            fr = list(fr.values())
        pivot = None
        for sl in meta.get('meta', {}).get('slices', []):
            if sl.get('name', '').lower() in ('anchor', 'pivot', 'origin'):
                k = sl['keys'][0]
                if 'pivot' in k:
                    pivot = (k['pivot']['x'], k['pivot']['y'])
        imgs, durs, offs = [], [], []
        for f in fr:
            r = f['frame']
            ss = f.get('spriteSourceSize', {'x': 0, 'y': 0, 'w': r['w'], 'h': r['h']})
            src = f.get('sourceSize', {'w': ss['w'], 'h': ss['h']})
            imgs.append(sheet.crop(r['x'], r['y'], r['w'], r['h']))
            durs.append(int(f.get('duration', ms)))
            offs.append((ss['x'], ss['y'], src['w'], src['h']))

        def frames_for(idxs):
            out = []
            for i in idxs:
                im = imgs[i]
                sx, sy, sw, sh = offs[i]
                ox, oy = pivot if pivot else origin_of(org, sw, sh)
                out.append(FrameDef(im, durs[i], ox - sx, oy - sy))  # トリム済みの画像の中での原点
            return out
        tags = meta.get('meta', {}).get('frameTags', [])
        if not tags:
            return [SpriteDef(name, frames_for(range(len(imgs))), loop)]
        outs = []
        for t in tags:
            lp = {'forward': 0, 'pingpong': 2}.get(t.get('direction', 'forward'), 0)
            if item.get('loop') in LOOPS and item['loop'] != 'loop':
                lp = LOOPS[item['loop']]
            nm = name if len(tags) == 1 else (name + '_' if item.get('prefix', True) else '') + t['name']
            outs.append(SpriteDef(nm[:MAX_NAME], frames_for(range(t['from'], t['to'] + 1)), lp))
        return outs
    raise ValueError('sprite item に frames / png+grid / rgb565 / sheet+json のどれかが要る: ' + name)


# ---------------------------------------------------------------- 書き出し
def px565(p, key=KEY):
    r, g, b, a = p
    v = rgb565(r, g, b)
    return v if v != key else (v ^ 1)  # 不透明の画素が透過色に化けないよう青を 1 ずらす


def encode_pixels(img, mode, key=KEY):
    pix = bytearray()
    alpha = bytearray()
    nibs = []
    for p in img.px:
        a = p[3]
        if mode == 1:
            na = (a + 8) // 17
            nibs.append(na)
            pix += struct.pack('<H', rgb565(p[0], p[1], p[2]) if na else 0)
        elif mode == 0:
            pix += struct.pack('<H', key if a < 128 else px565(p, key))
        else:
            pix += struct.pack('<H', rgb565(p[0], p[1], p[2]))
    if mode == 1:
        for i in range(0, len(nibs), 2):
            alpha.append((nibs[i] << 4) | (nibs[i + 1] if i + 1 < len(nibs) else 0))
    return bytes(pix), bytes(alpha)


def needs_alpha(imgs):
    return any(0 < p[3] < 255 for im in imgs for p in im.px)


def write_sprites(sprites, mode='auto', key=KEY):
    allimgs = [f.img for s in sprites for f in s.frames]
    if mode == 'auto':
        m = 1 if needs_alpha(allimgs) else 0
        if m:
            part = sum(1 for im in allimgs for p in im.px if 0 < p[3] < 255)
            REPORT.append('スプライトの組に半透明の画素が %d 個あり、全体が 4bit アルファ（1 画素 2.5 バイト・描画は色キーより遅い）になった。'
                          '半透明が要るスプライトだけ別の組（別の out）に分けると他が軽くなる' % part)
    else:
        m = {'key': 0, 'a4': 1}[mode]
    if len(sprites) > 0xFFFF or sum(len(s.frames) for s in sprites) > 0xFFFF:
        raise ValueError('スプライトまたはコマが多すぎる')
    dirent = bytearray()
    frames = bytearray()
    data = bytearray()
    nf = 0
    first = []
    for s in sprites:
        first.append(nf)
        nf += len(s.frames)
    base = 16 + 24 * len(sprites) + 16 * nf
    base = (base + 3) & ~3
    for s, f0 in zip(sprites, first):
        dirent += s.name.encode().ljust(16, b'\0') + struct.pack('<HHBBH', f0, len(s.frames), s.loop, 0, 0)
        for f in s.frames:
            pix, alpha = encode_pixels(f.img, m, key)
            off = base + len(data)
            frames += struct.pack('<IHHhhHH', off, f.img.w, f.img.h, f.ox, f.oy, min(f.ms, 65535), 0)
            data += pix + alpha
            pad4(data)
    body = bytes(dirent) + bytes(frames)
    body += b'\0' * (base - 16 - len(body))
    body += bytes(data)
    return b'CDS2' + struct.pack('<BBHHHI', 2, m, len(sprites), key, nf, zlib.crc32(body)) + body


PAL_KEY_IDX = 255  # mode 3（パレット＋色キー）の透明の番号。表の 255 番は key の色（番号 0〜254 に実際の色）


def palettize(pix, m, key):
    """16bit の画素列 pix（encode_pixels の出力）を 8bit の番号＋256 色の表にする。無劣化にできるときだけ (新しい mode, 表 512B, 番号の列) を返し、
    色が多すぎる（mode 0・3 は key 以外 255 色まで・mode 2・4 は 256 色まで）・A4 のときは None（16bit のまま）。"""
    if m not in (0, 2):
        return None
    vals = struct.unpack('<%dH' % (len(pix) // 2), pix)
    limit = 255 if m == 0 else 256
    order = {}
    for v in vals:
        if m == 0 and v == key:
            continue
        if v not in order:
            if len(order) >= limit:
                return None
            order[v] = len(order)
    pal = [0] * 256
    for v, i in order.items():
        pal[i] = v
    if m == 0:
        pal[PAL_KEY_IDX] = key
        idx = bytes(PAL_KEY_IDX if v == key else order[v] for v in vals)
    else:
        idx = bytes(order[v] for v in vals)
    return (3 if m == 0 else 4), struct.pack('<256H', *pal), idx


def write_layer(img, parallax=(1.0, 1.0), wrap=(True, False), mode='opaque', key=KEY, offset_y=0, pal8=True):
    m = {'key': 0, 'a4': 1, 'opaque': 2}[mode]
    pix, alpha = encode_pixels(img, m, key)
    if m == 2 and any(p[3] < 255 for p in img.px):
        raise ValueError('opaque の層に透明の画素がある（mode を key か a4 に）')
    pl = palettize(pix, m, key) if pal8 else None
    if pl:
        return _layer_blob(0, pl[0], wrap, parallax, key, offset_y, img.w, img.h, 0, 0, 0, pl[2], b'', b'', pl[1])
    return _layer_blob(0, m, wrap, parallax, key, offset_y, img.w, img.h, 0, 0, 0, pix, b'', alpha)


def write_tilemap(tiles, tw, th, mapgrid, parallax=(1.0, 1.0), wrap=(False, False), mode='key', key=KEY, offset_y=0, pal8=True):
    if (tw * th) % 2:
        raise ValueError('タイルの 1 枚の画素数は偶数（4bit アルファの位置のため）')
    m = {'key': 0, 'a4': 1, 'opaque': 2}[mode]
    pix = b''
    alphas = b''
    nibs_all = []
    for t in tiles:
        p, a = encode_pixels(t, m, key)
        pix += p
        alphas += a
    cols = len(mapgrid[0])
    rows = len(mapgrid)
    mp = b''.join(struct.pack('<H', 0xFFFF if v is None or v < 0 else v) for r in mapgrid for v in r)
    pl = palettize(pix, m, key) if pal8 else None   # 層の全タイルで 1 つの表
    if pl:
        return _layer_blob(1, pl[0], wrap, parallax, key, offset_y, tw, th, cols, rows, len(tiles), pl[2], mp, b'', pl[1])
    return _layer_blob(1, m, wrap, parallax, key, offset_y, tw, th, cols, rows, len(tiles), pix, mp, alphas)


def _layer_blob(kind, m, wrap, parallax, key, offset_y, w, h, cols, rows, count, pix, mp, alpha, pal=None):
    """pal（512B）があれば mode 3・4: 48 に表・その後ろ（4 の倍数）に 1 画素 1 バイトの番号。ヘッダの 30 に keyIdx・44 に palOff"""
    pal_off = 48 if pal else 0
    pix_off = 48 + len(pal or b'')
    assert pix_off % 4 == 0
    map_off = pix_off + len(pix)
    alpha_off = map_off + len(mp)
    body = (pal or b'') + pix + mp + alpha
    pad = (-len(body)) % 4
    body += b'\0' * pad
    flags = (1 if wrap[0] else 0) | (2 if wrap[1] else 0)
    head = b'CDL2' + struct.pack('<BBBBHHHh', 2, kind, m, flags, int(parallax[0] * 256), int(parallax[1] * 256), key, offset_y)
    head += struct.pack('<I', zlib.crc32(body))
    head += struct.pack('<HHHHHH', w, h, cols, rows, count, PAL_KEY_IDX if m == 3 else 0)
    head += struct.pack('<IIII', pix_off, map_off, alpha_off, pal_off)
    assert len(head) == 48, len(head)
    return head + body


# ---------------------------------------------------------------- 音
def read_wav(path):
    with wave.open(str(path), 'rb') as w:
        ch, sw, rate, n = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
        raw = w.readframes(n)
    if sw == 2:
        s = list(struct.unpack('<%dh' % (len(raw) // 2), raw))
    elif sw == 1:
        s = [(b - 128) << 8 for b in raw]
    elif sw == 3:
        s = [int.from_bytes(raw[i:i + 3], 'little', signed=True) >> 8 for i in range(0, len(raw), 3)]
    else:
        raise ValueError('%s: %d バイト幅の WAV は未対応（16bit に直す）' % (path, sw))
    if ch > 1:
        s = [sum(s[i:i + ch]) // ch for i in range(0, len(s), ch)]
    return s, rate


def resample(s, src, dst):
    """src→dst。下げるとき（dst < src）は新しいナイキスト以上を窓つき sinc で落としてから間引く（折り返しを防ぐ）。上げるときは線形。"""
    if src == dst:
        return list(s)
    n = int(len(s) * dst / src)
    if dst > src:
        out = []
        for i in range(n):
            p = i * src / dst
            j = int(p)
            f = p - j
            a = s[j]
            b = s[min(j + 1, len(s) - 1)]
            out.append(int(a + (b - a) * f))
        return out
    cutoff = 0.45 * dst / src          # 元の標本率に対する正規化周波数
    half = int(8 / (2 * cutoff)) + 1    # 零交差 8 個ぶん
    out = []
    ln = len(s)
    for i in range(n):
        c = i * src / dst
        j0 = int(c)
        acc = 0.0
        norm = 0.0
        for j in range(max(0, j0 - half), min(ln, j0 + half + 1)):
            x = j - c
            w = 0.5 + 0.5 * math.cos(math.pi * x / (half + 1))
            h = 2 * cutoff if x == 0 else math.sin(2 * math.pi * cutoff * x) / (math.pi * x)
            h *= w
            acc += s[j] * h
            norm += h
        out.append(int(max(-32768, min(32767, acc / norm if norm else 0))))
    return out


def ima_encode(samples, block_bytes=256):
    if not (8 <= block_bytes <= 512 and block_bytes % 4 == 0):
        raise ValueError('ADPCM の blockBytes は 8..512 の 4 の倍数')
    """標準の IMA-ADPCM。ブロックの先頭 = 予測値 i16 + index + 0。index はブロックをまたいで引き継ぐ。"""
    spb = (block_bytes - 4) * 2 + 1
    out = bytearray()
    idx = 0
    n = len(samples)
    nblocks = max(1, (n + spb - 1) // spb)
    for b in range(nblocks):
        chunk = samples[b * spb:(b + 1) * spb]
        if not chunk:
            chunk = [0]
        chunk = chunk + [chunk[-1]] * (spb - len(chunk))
        pred = chunk[0]
        out += struct.pack('<hBB', pred, idx, 0)
        nibs = []
        for x in chunk[1:]:
            step = IMA_STEP[idx]
            diff = x - pred
            nib = 0
            if diff < 0:
                nib = 8
                diff = -diff
            if diff >= step:
                nib |= 4
                diff -= step
            step >>= 1
            if diff >= step:
                nib |= 2
                diff -= step
            step >>= 1
            if diff >= step:
                nib |= 1
            # 復号側と同じ状態更新
            step = IMA_STEP[idx]
            d = step >> 3
            if nib & 1:
                d += step >> 2
            if nib & 2:
                d += step >> 1
            if nib & 4:
                d += step
            pred = max(-32768, min(32767, pred - d if nib & 8 else pred + d))
            idx = max(0, min(88, idx + IMA_IDX[nib]))
            nibs.append(nib)
        for i in range(0, len(nibs), 2):
            out.append(nibs[i] | (nibs[i + 1] << 4))
    return bytes(out), spb, nblocks


def ima_decode(data, block_bytes=256):
    """検証用（C++ の adpcmDecodeBlock と同じ結果になること）"""
    out = []
    for o in range(0, len(data), block_bytes):
        blk = data[o:o + block_bytes]
        pred, idx = struct.unpack('<hB', blk[:3])
        out.append(pred)
        for byte in blk[4:]:
            for nib in (byte & 15, byte >> 4):
                step = IMA_STEP[idx]
                d = step >> 3
                if nib & 1:
                    d += step >> 2
                if nib & 2:
                    d += step >> 1
                if nib & 4:
                    d += step
                pred = max(-32768, min(32767, pred - d if nib & 8 else pred + d))
                idx = max(0, min(88, idx + IMA_IDX[nib]))
                out.append(pred)
    return out


def write_audio(samples, rate, role, codec='ima', loop=None, block_bytes=256):
    """loop = (start, end) をサンプル単位で。None = ループなし。"""
    total = len(samples)
    if total == 0:
        raise ValueError('空の音')
    if loop:
        ls, le = loop
        if not (0 <= ls < le <= total):
            raise ValueError('loop %r は 0 <= start < end <= %d' % (loop, total))
    else:
        ls = le = 0
    if codec == 'ima':
        data, spb, nb = ima_encode(samples, block_bytes)
        c = 1
    else:
        if not (2 <= block_bytes <= 2048 and block_bytes % 2 == 0):
            raise ValueError('PCM の blockBytes は 2..2048 の偶数')
        spb = block_bytes // 2
        nb = max(1, (total + spb - 1) // spb)
        padded = samples + [0] * (nb * spb - total)
        data = struct.pack('<%dh' % len(padded), *padded)
        c = 0
    head = b'CDA2' + struct.pack('<BBBB', 2, c, role, 0) + struct.pack('<IIII', rate, total, ls, le)
    head += struct.pack('<HHIII', block_bytes, spb, 48, len(data), zlib.crc32(data)) + b'\0' * 8
    assert len(head) == 48, len(head)
    return head + data


# ---------------------------------------------------------------- 目録・全体
REPORT = []   # build_pack が積む品質の報告（SNR・コーデックの選択）。main が表示する
SNR_MIN_DB = 20.0


def snr_db(ref, got):
    sig = sum(x * x for x in ref)
    err = sum((x - y) ** 2 for x, y in zip(ref, got))
    return 99.0 if err == 0 else (10 * math.log10(sig / err) if sig else 0.0)


KINDS = {'sprite': 1, 'layer': 2, 'music': 3, 'sfx': 4}


def write_manifest(entries, pack_version):
    """entries: [(path, kind名, flags, bytes)]"""
    out = b'CDM2' + struct.pack('<BBHI', 2, 0, len(entries), pack_version) + b'\0' * 4
    for path, kind, flags, blob in entries:
        check_name(path, MAX_PATH + 1, 'path')
        out += path.encode().ljust(28, b'\0') + struct.pack('<BBHII', KINDS[kind], flags, 0, len(blob), zlib.crc32(blob))
    return out


def build_pack(spec, base, out_dir, only=None, pal8=None):
    """spec(dict) を読み、out_dir へファイルと manifest2.bin を書く。書いたファイルの {path: bytes} を返す。
    only: パスの集合を渡すと、その部分集合の目録（本体の予備用）を manifest2.bin として返す（files には全部が入る）。"""
    if pal8 is None:   # 既定は入れる。CDPACK_NO_PAL8=1 または --no-pal8 で 0.9.6 と同じ 16bit だけの束
        pal8 = os.environ.get('CDPACK_NO_PAL8') != '1'
    base = pathlib.Path(base)
    files = {}
    meta = []  # (path, kind, flags)
    for it in spec['items']:
        out = check_name(it['out'], MAX_PATH + 1, 'path')
        t = it['type']
        if t == 'sprites':
            sprites = []
            for s in it['sprites']:
                sprites += sprites_from_item(s, base)
            names = [s.name for s in sprites]
            if len(set(names)) != len(names):
                raise ValueError('スプライト名の重複: ' + out)
            blob = write_sprites(sprites, it.get('mode', 'auto'), parse_color(it.get('key', KEY)))
            kind, flags = 'sprite', 0
        elif t == 'layer':
            blob = write_layer(load_png(base / it['image']), tuple(it.get('parallax', [1, 1])), tuple(it.get('wrap', [True, False])),
                               it.get('mode', 'opaque'), parse_color(it.get('key', KEY)), it.get('offsetY', 0), pal8 and it.get('pal8', True))
            kind, flags = 'layer', 0
        elif t == 'tilemap':
            sheet = load_png(base / it['tileset'])
            tw, th = it['tileSize']
            cols = sheet.w // tw
            n = it.get('count', cols * (sheet.h // th))
            tiles = [sheet.crop((i % cols) * tw, (i // cols) * th, tw, th) for i in range(n)]
            blob = write_tilemap(tiles, tw, th, it.get('map', [[0]]), tuple(it.get('parallax', [1, 1])), tuple(it.get('wrap', [False, False])),
                                 it.get('mode', 'key'), parse_color(it.get('key', KEY)), it.get('offsetY', 0), pal8 and it.get('pal8', True))
            kind, flags = 'layer', 0
        elif t in ('music', 'sfx'):
            s, rate = read_wav(base / it['wav'])
            dst = it.get('rate', rate)
            s = resample(s, rate, dst)
            loop = it.get('loop')
            if loop:
                loop = [int(loop[0] * dst) if isinstance(loop[0], float) else loop[0], int(loop[1] * dst) if isinstance(loop[1], float) else loop[1]]
            if it.get('loopWhole'):
                loop = [0, len(s)]
            codec = it.get('codec', 'auto')
            if codec == 'auto':  # 効果音は ADPCM の誤差を測り、SNR が低い（矩形波など角のある音）なら PCM にする
                codec = 'ima'
                if t == 'sfx' and len(s) <= 48000:
                    d, _, _ = ima_encode(s, it.get('blockBytes', 256))
                    q = snr_db(s, ima_decode(d, it.get('blockBytes', 256))[:len(s)])
                    if q < SNR_MIN_DB:
                        codec = 'pcm'
                        REPORT.append('%s: ADPCM の SNR %.1f dB < %.0f dB のため PCM に切り替え' % (out, q, SNR_MIN_DB))
            if t == 'music' and codec != 'ima':
                raise ValueError('音楽は ima のみ（ストリームのため）: ' + out)
            blob = write_audio(s, dst, 1 if t == 'music' else 0, codec, loop, it.get('blockBytes', 256))
            if t == 'music':
                d, _, _ = ima_encode(s, it.get('blockBytes', 256))
                q = snr_db(s, ima_decode(d, it.get('blockBytes', 256))[:len(s)])
                if q < SNR_MIN_DB:
                    REPORT.append('%s: 音楽の ADPCM の SNR %.1f dB が低い（音源を見直す）' % (out, q))
            kind = t
            flags = 1 if (t == 'music' and it.get('stream', False)) else 0
        else:
            raise ValueError('未知の type: ' + t)
        files[out] = blob
        meta.append((out, kind, flags, bool(it.get('builtin', False))))
    version = int(spec.get('packVersion', 1))
    entries = [(p, k, f, files[p]) for p, k, f, b in meta]
    files['manifest2.bin'] = write_manifest(entries, version)
    mini = [(p, k, f, files[p]) for p, k, f, b in meta if b]
    builtin = {p: files[p] for p, k, f, b in meta if b}
    builtin['manifest2.bin'] = write_manifest(mini, version)
    out_dir = pathlib.Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    for p, blob in files.items():
        (out_dir / p).write_bytes(blob)
    return files, builtin


def main(argv):
    pal8 = None
    if '--no-pal8' in argv:
        argv = [a for a in argv if a != '--no-pal8']
        pal8 = False
    if len(argv) != 3:
        print(__doc__)
        return 2
    spec = json.loads(pathlib.Path(argv[1]).read_text())
    files, builtin = build_pack(spec, pathlib.Path(argv[1]).parent, argv[2], pal8=pal8)
    for r in REPORT:
        print('注意:', r)
    for p, b in sorted(files.items()):
        print('%-28s %8d B%s' % (p, len(b), '  (本体の予備にも入る)' if p in builtin else ''))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
