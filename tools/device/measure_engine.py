#!/usr/bin/env python3
"""engine v2 の実機測定（Opus が実機で実行する。この道具を書いた側は実機に触れていない）。
前提: 潜水画面に入ってから実行する（港で「DIVE」。潜水中でないと frame が回らない）。pyserial が要る。
  python tools/device/measure_engine.py --port /dev/ttyACM0 --label cores3 --presents full,diff,dma,dbuf,dbufdiff --sec 20 --stress 0,16 --json out.json
やること: 方式ごとに `perf reset` → sec 秒待つ → `perf` を読み、ENGINE 行の fps・遅れたフレーム・転送の内訳と、描画区間（scene/compose/particles/present/mix/stream）を表にする。
音: ENGINE_AUDIO の gaps（途切れ）・music_underruns・stream_misses が 0 であること。
ポートを開くのも書き込みも実機の操作なので、決まり（M5BootLoader の rules.md）に従い、ランチャーで入れたアプリを動かした状態で使う。"""
import argparse, json, re, sys, time

try:
    import serial
except ImportError:
    sys.exit('pip install pyserial')


def kv(line):
    return {k: v for k, v in re.findall(r'(\w+)=(\S+)', line)}


def read_until(ser, end, timeout=6.0):
    lines, t0 = [], time.time()
    while time.time() - t0 < timeout:
        raw = ser.readline().decode('utf-8', 'replace').strip()
        if raw:
            lines.append(raw)
            if raw.startswith(end):
                break
    return lines


def perf(ser):
    ser.reset_input_buffer()
    ser.write(b'perf\n')
    lines = read_until(ser, 'frame_interval')
    out = {'sections': {}}
    for ln in lines:
        if ln.startswith('ENGINE_PRESENT'):
            out['present'] = kv(ln)
        elif ln.startswith('ENGINE_AUDIO'):
            out['audio'] = kv(ln)
        elif ln.startswith('ENGINE_STORE'):
            out['store'] = kv(ln)
        elif ln.startswith('ENGINE_MEM'):
            out['mem'] = kv(ln)
        elif ln.startswith('ENGINE '):
            out['engine'] = kv(ln)
        else:
            m = re.match(r'(\w+) n=(\d+) avg_us=(\d+) p95_upper_us=(\d+) max_us=(\d+)', ln)
            if m:
                out['sections'][m.group(1)] = {'n': int(m.group(2)), 'avg_us': int(m.group(3)), 'p95_us': int(m.group(4)), 'max_us': int(m.group(5))}
    return out


def cmd(ser, c):
    ser.write((c + '\n').encode())
    time.sleep(0.3)
    ser.reset_input_buffer()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port', required=True)
    ap.add_argument('--label', default='')
    ap.add_argument('--presents', default='full,diff,dma,dbuf,dbufdiff')
    ap.add_argument('--sec', type=float, default=20)
    ap.add_argument('--stress', default='0')
    ap.add_argument('--json')
    a = ap.parse_args()
    ser = serial.Serial(a.port, 115200, timeout=0.5)
    res = {}
    print('%-9s %-6s %5s %6s %6s | %6s %6s %6s %6s | %5s %5s %5s | %s' % ('present', 'stress', 'fps', 'slow33', 'slow50', 'scene', 'compos', 'present', 'mix', 'gaps', 'under', 'miss', a.label))
    for st in a.stress.split(','):
        for p in a.presents.split(','):
            cmd(ser, 'stress ' + st)
            cmd(ser, 'present ' + p)
            cmd(ser, 'perf reset')
            time.sleep(a.sec)
            r = perf(ser)
            res['%s/stress%s' % (p, st)] = r
            e, s, au = r.get('engine', {}), r.get('sections', {}), r.get('audio', {})
            avg = lambda k: s.get(k, {}).get('avg_us', 0) / 1000
            print('%-9s %-6s %5.1f %6s %6s | %6.1f %6.1f %6.1f %6.1f | %5s %5s %5s' % (
                p, st, int(e.get('fps_x10', 0)) / 10, e.get('slow33'), e.get('slow50'), avg('scene'), avg('compose'), avg('present'), avg('mix'),
                au.get('gaps'), au.get('music_underruns'), au.get('stream_misses')), flush=True)
    cmd(ser, 'stress 0')
    cmd(ser, 'present dbufdiff')
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
