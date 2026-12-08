#!/usr/bin/env python3
"""試し用の仮素材（絵・音）を作る。見た目の完成は目的ではない。デザイン担当が assets/v2/pack.json を置けばそちらが使われる。
形式の 4 つの入り口（frames 連番 / Aseprite シート / MediaForge rgb565 / 単独 PNG）と、不透明・色キー・4bit アルファの 3 モード、
ストリーム音楽・本体の予備の有無を、全部 1 つの pack で通すように作ってある。"""
import json, math, pathlib, struct, sys, wave
from PIL import Image, ImageDraw

SEA = [(10, 38, 78), (18, 70, 120), (30, 110, 150)]


def save(im, path):
    path.parent.mkdir(parents=True, exist_ok=True)
    im.save(path)


def diver_frame(t, swim):
    im = Image.new('RGBA', (24, 24), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    bob = int(round(math.sin(t * math.pi / 2) * 1))
    kick = [0, 2, 0, -2][t % 4] if swim else 0
    d.ellipse((6, 6 + bob, 16, 16 + bob), fill=(240, 200, 60, 255), outline=(20, 20, 40, 255))      # 体
    d.ellipse((14, 5 + bob, 21, 12 + bob), fill=(170, 230, 255, 255), outline=(20, 20, 40, 255))    # マスク
    d.rectangle((3, 8 + bob, 6, 13 + bob), fill=(80, 90, 110, 255))                                 # タンク
    d.line((5, 15 + bob, 2, 19 + bob + kick), fill=(20, 20, 40, 255), width=2)                     # 足
    return im


def fish_frame(kind, t):
    im = Image.new('RGBA', (24, 16), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    col = {'aji': (120, 190, 220), 'tai': (240, 110, 110), 'tako': (200, 90, 200), 'star': (250, 220, 90)}[kind]
    wag = [0, 1, 0][t % 3]
    d.ellipse((4, 3, 20, 13), fill=col + (255,), outline=(15, 25, 50, 255))
    d.polygon([(4, 8), (0, 3 + wag), (0, 13 - wag)], fill=col + (255,), outline=(15, 25, 50, 255))
    d.point((17, 7), fill=(10, 10, 20, 255))
    return im


def glow(n, size=16):
    im = Image.new('RGBA', (size, size), (0, 0, 0, 0))
    px = im.load()
    c = (size - 1) / 2
    for y in range(size):
        for x in range(size):
            r = math.hypot(x - c, y - c) / c
            a = max(0.0, 1 - r) * (0.6 + 0.4 * math.sin(n * math.pi / 2))
            px[x, y] = (170, 235, 255, int(255 * a))
    return im


def bubble():
    im = Image.new('RGBA', (12, 12), (0, 0, 0, 0))
    px = im.load()
    for y in range(12):
        for x in range(12):
            r = math.hypot(x - 5.5, y - 5.5)
            if 4.2 < r < 5.6:
                px[x, y] = (210, 245, 255, 190)
            elif r <= 4.2:
                px[x, y] = (150, 220, 255, 30)
    px[3, 3] = (255, 255, 255, 230)
    return im


def far_layer(w, h):
    im = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for i in range(0, w, 1):  # 遠い稜線（左右でつながる）
        y = int(h * 0.55 + math.sin(i / w * 2 * math.pi * 2) * h * 0.12 + math.sin(i / w * 2 * math.pi * 5) * h * 0.04)
        d.line((i, y, i, h), fill=(16, 52, 96, 255))
    for k in range(3):  # 光の筋
        x = int(w * (k + .5) / 3)
        d.polygon([(x - 2, 0), (x + 2, 0), (x + 14, h // 2), (x - 14, h // 2)], fill=(60, 130, 190, 90))
    return im


def mid_layer(w, h):
    im = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for k in range(6):
        x = int(w * (k + .3) / 6)
        for s in range(0, h, 4):
            d.ellipse((x + int(math.sin(s / 9 + k) * 3) - 2, h - s - 4, x + int(math.sin(s / 9 + k) * 3) + 2, h - s), fill=(20, 120, 90, 255))
    return im


def tileset():
    im = Image.new('RGBA', (32 * 4, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for i in range(4):
        x0 = i * 32
        d.rectangle((x0, 0, x0 + 31, 31), fill=(58, 64, 82, 255))
        for k in range(10):
            xx, yy = x0 + (k * 11 + i * 5) % 28, (k * 7 + i * 3) % 28
            d.rectangle((xx, yy, xx + 3, yy + 2), fill=(76, 84, 104, 255))
        if i == 1:
            d.rectangle((x0, 0, x0 + 31, 3), fill=(120, 150, 110, 255))
        if i == 2:
            d.rectangle((x0, 28, x0 + 31, 31), fill=(34, 38, 52, 255))
        if i == 3:
            d.rectangle((x0, 0, x0 + 2, 31), fill=(34, 38, 52, 255))
    return im


def wide_layer(w, h):
    im = Image.new('RGBA', (w, h))
    px = im.load()
    for y in range(h):
        for x in range(w):
            t = y / (h - 1)
            px[x, y] = (int(10 + 20 * t), int(40 + 60 * t + 12 * math.sin(x / 40)), int(90 + 60 * t), 255)
    return im


def wav(path, samples, rate):
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(struct.pack('<%dh' % len(samples), *[max(-32768, min(32767, int(v))) for v in samples]))


def tone_env(f0, f1, ms, rate, vol=0.5, shape='sine', attack=.01, release=.25):
    n = int(rate * ms / 1000)
    out = []
    ph = 0.0
    for i in range(n):
        t = i / n
        f = f0 + (f1 - f0) * t
        ph += 2 * math.pi * f / rate
        v = math.sin(ph) if shape == 'sine' else (1 if math.sin(ph) > 0 else -1) * .6
        a = min(1, t / attack if attack else 1) * min(1, (1 - t) / release if release else 1)
        out.append(32767 * vol * a * v)
    return out


def music(seconds, rate, bpm=96):
    """ゆったりした和音の上で泡のような短い音が鳴る。全体が 1 周期なので継ぎ目なしにループする。"""
    n = int(seconds * rate)
    out = [0.0] * n
    beat = 60 / bpm
    chords = [[220, 277.2, 329.6], [196, 246.9, 293.7], [174.6, 220, 261.6], [196, 246.9, 293.7]]
    per = n / len(chords)
    for ci, ch in enumerate(chords):
        for f in ch:
            for i in range(int(per)):
                t = i / per
                env = math.sin(math.pi * t) ** 0.5
                idx = int(ci * per) + i
                out[idx % n] += 2800 * env * math.sin(2 * math.pi * f * idx / rate)
    step = 0
    notes = [660, 784, 880, 988, 880, 784]
    t = 0.0
    while t < seconds - 0.2:
        f = notes[step % len(notes)] * (1 if (step // 6) % 2 == 0 else 0.75)
        s0 = int(t * rate)
        for i in range(int(0.18 * rate)):
            e = math.exp(-i / (0.05 * rate))
            out[(s0 + i) % n] += 2200 * e * math.sin(2 * math.pi * f * i / rate)
        t += beat / 2
        step += 1
    return out


def make(base, extras=True):
    """base に入力（PNG・JSON・WAV）を書き、pack の spec(dict) を返す。"""
    base = pathlib.Path(base)
    for t in range(4):
        save(diver_frame(t, False), base / ('diver/idle_%d.png' % t))
    # Aseprite 互換のシート（fish: 横に並べ、frameTags あり）
    for kind in ('aji', 'tai', 'tako'):
        sheet = Image.new('RGBA', (24 * 3, 16), (0, 0, 0, 0))
        frames = []
        for t in range(3):
            sheet.paste(fish_frame(kind, t), (24 * t, 0))
            frames.append({'filename': '%s %d' % (kind, t), 'frame': {'x': 24 * t, 'y': 0, 'w': 24, 'h': 16}, 'rotated': False, 'trimmed': False,
                           'spriteSourceSize': {'x': 0, 'y': 0, 'w': 24, 'h': 16}, 'sourceSize': {'w': 24, 'h': 16}, 'duration': 140})
        save(sheet, base / ('fish/%s.png' % kind))
        (base / ('fish/%s.json' % kind)).write_text(json.dumps({'frames': frames, 'meta': {'app': 'placeholder', 'frameTags': [{'name': 'swim', 'from': 0, 'to': 2, 'direction': 'pingpong'}], 'slices': []}}))
    # MediaForge の rgb565（透過は 0xF81F）+ 寸法の JSON
    raw = bytearray()
    for t in range(3):
        im = fish_frame('star', t)
        for p in im.getdata():
            v = ((p[0] >> 3) << 11) | ((p[1] >> 2) << 5) | (p[2] >> 3) if p[3] >= 128 else 0xF81F
            raw += struct.pack('<H', v)
    (base / 'fish').mkdir(parents=True, exist_ok=True)
    (base / 'fish/star.rgb565').write_bytes(bytes(raw))
    (base / 'fish/star.json').write_text(json.dumps({'width': 24, 'height': 16, 'frames': 3}))
    # 砂煙・光（4bit アルファ）
    for n in range(4):
        save(glow(n), base / ('fx/glow_%d.png' % n))
    save(bubble(), base / 'fx/bubble.png')
    save(far_layer(128, 80), base / 'bg/far.png')
    save(mid_layer(128, 64), base / 'bg/mid.png')
    save(tileset(), base / 'bg/tiles.png')
    wav(base / 'snd/bgm_dive.wav', music(3.0, 16000), 16000)
    wav(base / 'snd/pop.wav', tone_env(900, 380, 110, 16000, .55), 16000)
    wav(base / 'snd/catch.wav', tone_env(520, 520, 70, 16000, .5) + tone_env(780, 780, 70, 16000, .5) + tone_env(1040, 1040, 140, 16000, .5), 16000)
    wav(base / 'snd/warn.wav', tone_env(330, 330, 120, 16000, .5, 'square') + [0] * 1600 + tone_env(330, 330, 120, 16000, .5, 'square'), 16000)
    wav(base / 'snd/tap.wav', tone_env(1400, 1000, 40, 16000, .4), 16000)
    items = [
        {'out': 'spr_main.cds', 'type': 'sprites', 'builtin': True, 'sprites': [
            {'name': 'diver_idle', 'frames': ['diver/idle_%d.png' % t for t in range(4)], 'ms': 180, 'origin': [12, 12]},
            {'name': 'fish_aji', 'sheet': 'fish/aji.png', 'json': 'fish/aji.json', 'origin': [12, 8], 'prefix': False},
            {'name': 'fish_tai', 'sheet': 'fish/tai.png', 'json': 'fish/tai.json', 'origin': [12, 8], 'prefix': False},
            {'name': 'fish_tako', 'sheet': 'fish/tako.png', 'json': 'fish/tako.json', 'origin': [12, 8], 'prefix': False},
            {'name': 'fish_star', 'rgb565': 'fish/star.rgb565', 'json': 'fish/star.json', 'origin': [12, 8], 'ms': 140, 'loop': 'pingpong'}]},
        {'out': 'spr_fx.cds', 'type': 'sprites', 'builtin': True, 'sprites': [
            {'name': 'glow', 'frames': ['fx/glow_%d.png' % n for n in range(4)], 'ms': 120, 'origin': [8, 8]},
            {'name': 'bubble', 'frames': ['fx/bubble.png'], 'origin': [6, 6]}]},
        {'out': 'bg_far.cdl', 'type': 'layer', 'builtin': True, 'image': 'bg/far.png', 'mode': 'key', 'parallax': [0.2, 0.1], 'wrap': [True, False]},
        {'out': 'bg_mid.cdl', 'type': 'layer', 'builtin': True, 'image': 'bg/mid.png', 'mode': 'key', 'parallax': [0.5, 0.3], 'wrap': [True, False]},
        {'out': 'tiles.cdl', 'type': 'tilemap', 'builtin': True, 'tileset': 'bg/tiles.png', 'tileSize': [32, 32], 'map': [[0]], 'mode': 'key'},
        {'out': 'bgm_dive.cda', 'type': 'music', 'builtin': True, 'wav': 'snd/bgm_dive.wav', 'loopWhole': True},
        {'out': 'sfx_pop.cda', 'type': 'sfx', 'builtin': True, 'wav': 'snd/pop.wav'},
        {'out': 'sfx_catch.cda', 'type': 'sfx', 'builtin': True, 'wav': 'snd/catch.wav'},
        {'out': 'sfx_warn.cda', 'type': 'sfx', 'builtin': True, 'wav': 'snd/warn.wav'},
        {'out': 'sfx_tap.cda', 'type': 'sfx', 'builtin': True, 'wav': 'snd/tap.wav'},
    ]
    if extras:  # 外（SD・Wi-Fi）にだけ置く大きい物。本体の予備には入れない
        save(wide_layer(640, 240), base / 'bg/wide.png')
        wav(base / 'snd/bgm_long.wav', music(24.0, 22050, 84), 22050)
        items += [{'out': 'bg_wide.cdl', 'type': 'layer', 'image': 'bg/wide.png', 'mode': 'opaque', 'parallax': [0.3, 0.0], 'wrap': [True, False]},
                  {'out': 'bgm_long.cda', 'type': 'music', 'wav': 'snd/bgm_long.wav', 'loopWhole': True, 'stream': True}]
    return {'packVersion': 1, 'items': items}


if __name__ == '__main__':
    out = pathlib.Path(sys.argv[1])
    spec = make(out)
    (out / 'pack.json').write_text(json.dumps(spec, indent=1))
    print(out / 'pack.json')
