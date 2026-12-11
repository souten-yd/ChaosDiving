#!/usr/bin/env python3
"""新しい音（overhaul/design の docs/redesign/v3/audio）を本体の素材 assets/v2/snd へ取り込む。

どの音を採るかは assets/v2/snd/selection.json に書く（無ければ既定の選び方で作って書き出す。手で書き換えて再実行すれば入れ替わる）。
 - 効果音: 生成 AI の候補（pick.json の best）。音の高さが決まっている音（連鎖・ため・数え・完璧）はチップ音源。tools/prep_sfx.py で必要な長さに整える。
 - 音楽: 生成 AI の 2 候補のうち pick.json の点が高い方。22050Hz モノ・-16 LUFS（ffmpeg loudnorm）・尾の 0.6 秒を頭へ重ねてループの継ぎ目を消す。
 - ジングル: 鳴っている長さ（尾の無音を除く）が頼んだ長さに近い候補。尾を 0.3 秒でフェード。
使い方: python3 tools/import_v3_audio.py <design の docs/redesign/v3/audio> [--force]
要るもの: ffmpeg（標本率の変換と音量の正規化）。標準ライブラリのみ。
"""
import array, json, math, pathlib, subprocess, sys, tempfile, wave

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / 'assets/v2/snd'
sys.path.insert(0, str(ROOT / 'tools'))
import prep_sfx  # noqa: E402

CHIP_SFX = {'chain_1', 'chain_2', 'chain_3', 'chain_4', 'chain_5', 'chain_6', 'charge_step', 'count_tick', 'perfect'}
MUSIC_RATE = 22050
LOOP_XFADE = 0.6


def ff_mono(src, rate, extra=()):
    with tempfile.NamedTemporaryFile(suffix='.wav', delete=False) as t:
        dst = t.name
    subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', str(src), *extra, '-ac', '1', '-ar', str(rate), '-sample_fmt', 's16', dst], check=True)
    x, r = prep_sfx.read_mono(dst)
    pathlib.Path(dst).unlink()
    return x, r


def sounding_len(x, rate, db=-40.0):
    pk = max((abs(v) for v in x), default=0.0) or 1e-9
    thr = pk * 10 ** (db / 20)
    i1 = len(x) - next((i for i, v in enumerate(reversed(x)) if abs(v) > thr), len(x))
    i0 = next((i for i, v in enumerate(x) if abs(v) > thr), 0)
    return i0, i1


def default_selection(src, pick, req):
    sel = {'_note': '値は "ai:<候補番号>" か "chip"。書き換えて tools/import_v3_audio.py を再実行すると入れ替わる'}
    for k in req['sfx']:
        n = 'sfx.' + k
        if k in CHIP_SFX and (src / 'synth/44k' / (n + '.wav')).exists():
            sel[n] = 'chip'
        elif n in pick:
            sel[n] = 'ai:%d' % pick[n]['best']
    for k in req['music']:
        if k in pick:
            sel[k] = 'ai:%d' % max(pick[k]['cands'], key=lambda c: c['score'])['cand']
    for k, v in req['jingles'].items():
        best, bd = None, 1e9
        for c in pick.get(k, {}).get('cands', []):
            x, r = ff_mono(src / 'cand' / ('%s.%d.wav' % (k, c['cand'])), MUSIC_RATE)
            i0, i1 = sounding_len(x, r)
            d = abs((i1 - i0) / r - v['duration'])
            if d < bd:
                best, bd = c['cand'], d
        if best is not None:
            sel[k] = 'ai:%d' % best
    return sel


def source(src, name, choice):
    if choice == 'chip':
        return src / 'synth/44k' / (name + '.wav')
    return src / 'cand' / ('%s.%s.wav' % (name, choice.split(':')[1]))


def loop_music(x, rate, bpm):
    """頭（鳴り始め）から小節ちょうどの長さで切り、その後ろ LOOP_XFADE 秒を頭へ等パワーで重ねる。
    切る所は尾のフェードアウトより前（0.25 秒ごとの音量が中央値 -6 dB を保っている最後の所）。"""
    n = int(rate * LOOP_XFADE)
    i0, _ = sounding_len(x, rate, -50.0)
    w = int(rate * 0.25)
    env = [math.sqrt(sum(v * v for v in x[i:i + w]) / w) + 1e-9 for i in range(0, len(x) - w, w)]
    mid = sorted(env)[len(env) // 2]
    loud = max(i for i, e in enumerate(env) if e >= mid * 0.5) * w + w
    bar = rate * 240.0 / bpm
    k = int((loud - n - i0) // bar)
    if k < 2:
        return x[i0:]
    L = int(round(k * bar))
    body = list(x[i0:i0 + L])
    tail = x[i0 + L:i0 + L + n]
    for i in range(len(tail)):
        a = math.sin(0.5 * math.pi * i / n)
        b = math.cos(0.5 * math.pi * i / n)
        body[i] = body[i] * a + tail[i] * b
    return body


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    src = pathlib.Path(argv[1]).resolve()
    pick = json.loads((src / 'pick.json').read_text())
    req = json.loads((src / 'requests.json').read_text())
    OUT.mkdir(parents=True, exist_ok=True)
    selp = OUT / 'selection.json'
    sel = json.loads(selp.read_text()) if selp.exists() and '--force' not in argv else default_selection(src, pick, req)
    selp.write_text(json.dumps(sel, ensure_ascii=False, indent=1) + '\n')
    report = []
    for name, choice in sel.items():
        if name.startswith('_'):
            continue
        p = source(src, name, choice)
        if not p.exists():
            report.append('%s: 元が無い（%s）' % (name, p))
            continue
        if name.startswith('sfx.'):
            k = name[4:]
            x, r = prep_sfx.read_mono(p) if choice == 'chip' else ff_mono(p, 44100)
            y, _ = prep_sfx.process(x, r, float(req['sfx'][k]['length']) + (0.15 if choice != 'chip' else 0.5))
            prep_sfx.write_mono(OUT / (k + '.wav'), y, r)
            report.append('%s <- %s  %.2fs' % (k, choice, len(y) / r))
        elif name.startswith('bgm.'):
            x, r = ff_mono(p, MUSIC_RATE, ['-af', 'loudnorm=I=-16:TP=-1.5:LRA=11'])
            y = loop_music(x, r, float(req['music'][name]['bpm']))
            prep_sfx.write_mono(OUT / (name.replace('.', '_') + '.wav'), y, r)
            report.append('%s <- %s  %.1fs' % (name, choice, len(y) / r))
        elif name.startswith('jingle.'):
            x, r = ff_mono(p, MUSIC_RATE, ['-af', 'loudnorm=I=-16:TP=-1.5:LRA=11'])
            i0, i1 = sounding_len(x, r)
            i0 = max(0, i0 - int(r * 0.005))
            i1 = min(len(x), i1 + int(r * 0.3))
            y = list(x[i0:i1])
            f = int(r * 0.3)
            for i in range(min(f, len(y))):
                y[len(y) - 1 - i] *= i / f
            prep_sfx.write_mono(OUT / (name.replace('.', '_') + '.wav'), y, r)
            report.append('%s <- %s  %.1fs' % (name, choice, len(y) / r))
    print('\n'.join(report))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
