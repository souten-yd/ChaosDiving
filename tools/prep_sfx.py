#!/usr/bin/env python3
"""SonicForge の効果音（最短 2 秒の生 WAV）を、必要な長さの短い効果音に整える（標準ライブラリのみ）。
処理: モノ化 → 鳴り始め（包絡が最大の 5% を超える点の 5ms 前）から必要な長さに切る → 前後の無音を詰める → 頭に 2ms・末尾に 20ms のフェード → -16 LUFS 程度へ正規化（ピークは -1 dBFS で頭打ち）。
長さは stage2_audio.json の requests（id が sfx.<名前>）の length_seconds（無ければ arguments.duration_seconds）。
使い方: python tools/prep_sfx.py <生WAVのフォルダ> <stage2_audio.json> <出力フォルダ> [--lufs -16] [--only 名,名]
出力は sfx.<名前>.wav → <出力>/<名前>.wav（16bit モノ・元の標本率）と、各ファイルの報告。assets/v2/pack.json の wav はここへ向ける。"""
import array, json, math, pathlib, sys, wave

TAIL_FADE_MS = 20.0
HEAD_FADE_MS = 2.0
HEAD_KEEP_MS = 5.0     # 無音を詰めるとき先頭に残す余白
TAIL_KEEP_MS = 15.0
MIN_PEAK = 0.05       # これ未満のピークの生の音は使わない
SILENCE_DB = -48.0     # ピークからこれ以下を無音とみなす


def read_mono(path):
    with wave.open(str(path), 'rb') as w:
        ch, sw, rate, n = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
        raw = w.readframes(n)
    if sw != 2:
        raise ValueError('%s: 16bit のみ対応' % path)
    a = array.array('h')
    a.frombytes(raw)
    x = [float(v) / 32768 for v in a]
    if ch > 1:
        x = [sum(x[i:i + ch]) / ch for i in range(0, len(x) - ch + 1, ch)]
    return x, rate


def write_mono(path, x, rate):
    a = array.array('h', [max(-32768, min(32767, int(round(v * 32767)))) for v in x])
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(a.tobytes())


def trim_silence(x, rate):
    pk = max((abs(v) for v in x), default=0.0)
    if pk == 0:
        return x
    thr = pk * 10 ** (SILENCE_DB / 20)
    i0 = next((i for i, v in enumerate(x) if abs(v) > thr), 0)
    i1 = len(x) - next((i for i, v in enumerate(reversed(x)) if abs(v) > thr), 0)
    i0 = max(0, i0 - int(rate * HEAD_KEEP_MS / 1000))
    i1 = min(len(x), i1 + int(rate * TAIL_KEEP_MS / 1000))
    return x[i0:i1]


def fades(x, rate):
    n = len(x)
    h = min(int(rate * HEAD_FADE_MS / 1000), n // 8)
    t = min(int(rate * TAIL_FADE_MS / 1000), n // 3)
    y = list(x)
    for i in range(h):
        y[i] *= i / h
    for i in range(t):
        y[n - 1 - i] *= i / t
    return y


def _biquad(b, a, x):
    b0, b1, b2 = b
    a1, a2 = a
    z1 = z2 = 0.0
    out = []
    for v in x:
        y = b0 * v + z1
        z1 = b1 * v - a1 * y + z2
        z2 = b2 * v - a2 * y
        out.append(y)
    return out


def k_filters(rate):
    """ITU-R BS.1770 の K 特性（高域の棚＋低域のハイパス）を標本率に合わせて設計（pyloudnorm と同じ式）。"""
    G, Q, fc = 3.999843853973347, 0.7071752369554196, 1681.9744509555319
    K = math.tan(math.pi * fc / rate)
    Vh = 10 ** (G / 20)
    Vb = Vh ** 0.4996667741545416
    a0 = 1 + K / Q + K * K
    s = ([(Vh + Vb * K / Q + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0], [2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0])
    Q2, fc2 = 0.5003270373238773, 38.13547087613982
    K = math.tan(math.pi * fc2 / rate)
    a0 = 1 + K / Q2 + K * K
    h = ([1, -2, 1], [2 * (K * K - 1) / a0, (1 - K / Q2 + K * K) / a0])
    return s, h


def lufs(x, rate):
    """ゲートなしの積分ラウドネス（短い音の目安）。無音は -inf。"""
    s, h = k_filters(rate)
    y = _biquad(*h, _biquad(*s, x))
    ms = sum(v * v for v in y) / max(1, len(y))
    return -0.691 + 10 * math.log10(ms) if ms > 0 else float('-inf')


def onset(x, rate):
    """鳴り始め: 5ms 窓の最大 |x| が全体の最大の 5% を超える最初の窓の、5ms 前（生の音は頭から鳴るとは限らない）。"""
    win = max(1, int(rate * 0.005))
    pk = max((abs(v) for v in x), default=0.0)
    for i in range(0, len(x), win):
        if max(abs(v) for v in x[i:i + win]) > pk * 0.05:
            return max(0, i - win)
    return 0


def process(x, rate, seconds, target_lufs=-16.0):
    """(整えた標本, 報告 dict)"""
    st = onset(x, rate)
    cut = x[st:st + int(round(seconds * rate))]
    y = fades(trim_silence(cut, rate), rate)
    before = lufs(y, rate)
    pk = max((abs(v) for v in y), default=0.0)
    gain = 10 ** ((target_lufs - before) / 20) if before > -math.inf else 1.0
    limited = False
    if pk * gain > 0.891:   # -1 dBFS
        gain = 0.891 / pk
        limited = True
    y = [v * gain for v in y]
    return y, {'seconds': round(len(y) / rate, 3), 'lufs': round(lufs(y, rate), 1), 'peak_db': round(20 * math.log10(max(max(abs(v) for v in y), 1e-9)), 1), 'peak_limited': limited}


def lengths(path):
    out = {}
    for r in json.loads(pathlib.Path(path).read_text())['requests']:
        out[r['id']] = float(r.get('length_seconds') or r['arguments']['duration_seconds'])
    return out


def main(argv):
    args = [a for a in argv[1:] if not a.startswith('--')]
    opt = {argv[i]: argv[i + 1] for i in range(1, len(argv) - 1) if argv[i].startswith('--')}
    if len(args) < 3:
        print(__doc__)
        return 2
    src, spec, dst = map(pathlib.Path, args[:3])
    target = float(opt.get('--lufs', -16))
    only = set(opt['--only'].split(',')) if '--only' in opt else None
    ln = lengths(spec)
    dst.mkdir(parents=True, exist_ok=True)
    for f in sorted(src.glob('sfx.*.wav')):
        name = f.stem[4:]
        if only and name not in only:
            continue
        if 'sfx.' + name not in ln:
            print('SKIP %s: requests に長さが無い' % name)
            continue
        x, rate = read_mono(f)
        if max((abs(v) for v in x), default=0) < MIN_PEAK:
            print('SKIP %s: ほぼ無音（peak < %.2f）。作り直しが要る' % (name, MIN_PEAK))
            continue
        y, rep = process(x, rate, ln['sfx.' + name], target)
        write_mono(dst / (name + '.wav'), y, rate)
        print('%-24s 要求 %.2fs → %.3fs  %.1f LUFS  peak %.1f dB%s' % (name, ln['sfx.' + name], rep['seconds'], rep['lufs'], rep['peak_db'], '  (ピーク制限)' if rep['peak_limited'] else ''))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
