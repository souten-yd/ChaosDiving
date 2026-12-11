#!/usr/bin/env python3
"""scenes.json と参照描画（sfx.py）が使う表を、本体用のヘッダ include/chaos/scenefx_data.hpp へ書き出す。
本体はこのヘッダだけを読めば、参照描画と同じ領域・色・動きの数字が手に入る（JSON を実機で読まない）。
使い方: /data1tb/ControlDeck/runtime-lifecycle/.venv/bin/python tools/scenefx/export_header.py [--check]
--check は書き出さず、いまのヘッダと一致するかだけを見る（試験用）"""
import pathlib, sys
sys.dont_write_bytecode = True
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import sfx
OUT = sfx.ROOT / 'include/chaos/scenefx_data.hpp'
D = sfx.DEF; REGS, TODS, WXS = D['regions'], D['tod'], D['weather']
# 動きの種類と引数の並び（a[0..]）。rect は x0,y0,x1,y1
FXK = {'shimmer': ('rect', 'amp', 'speed'), 'wobble': ('rect', 'amp', 'speed', 'lean'), 'nudge': ('rect', 'dx', 'dy', 'period', 'dur', 'phase'), 'drift': ('rect', 'amp', 'band'),
       'heave': ('rect', 'amp'), 'anim': ('at', 'n', 'mode', 'region'), 'stars': ('rect', 'n'), 'moon': ('at',), 'clouds': ('y',), 'gulls': ('y', 'near'), 'pool': ('at', 'r', 'ry', 'lv', 'flicker'),
       'beam': ('at', 'len'), 'walker': ('y', 'x', 'speed', 'period'), 'bubbles': ('at', 'n'), 'divebubbles': ('at', 'top', 'n'), 'wcap': ('rect', 'n'), 'boat': ('at', 'drift'), 'neon': ('period',), 'splash': ()}
def rgb(h): return '0x' + h.upper()
def flat(e, k):
    out = []
    for f in FXK[k]:
        v = e.get(f, e.get('r') if f == 'ry' else 0)
        if f == 'mode': v = ('flag', 'dry').index(v)
        elif f == 'region': v = REGS.index(v)
        elif f == 'flicker': v = int(bool(v))
        out += v if isinstance(v, list) else [v]
    return out
def build():
    L = ['// 自動生成: tools/scenefx/export_header.py（元は tools/scenefx/scenes.json）。手で直さない。',
         '// 一枚絵の動き・天気・時間帯の表。式は tools/scenefx/sfx.py（参照描画）と docs/redesign/v3/scenefx/SCENEFX.md。',
         '#pragma once', '#include <cstdint>', 'namespace chaos{', 'namespace scenefx{',
         'enum Region:uint8_t{' + ','.join('R_' + r.upper() for r in REGS) + ',R_COUNT};',
         'enum Tod:uint8_t{' + ','.join('T_' + r.upper() for r in TODS) + ',T_COUNT};',
         'enum Weather:uint8_t{' + ','.join('W_' + r.upper() for r in WXS) + ',W_COUNT};',
         'enum FxKind:uint8_t{' + ','.join('FX_' + k.upper() for k in FXK) + '};',
         '// 引数の並び: ' + ' / '.join(f"{k}({','.join(v)})" for k, v in FXK.items()),
         'inline constexpr int8_t kSin8[256]={' + ','.join(map(str, sfx.SIN8)) + '};',
         'inline constexpr uint8_t kBayer4[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};']
    H = D['tod_hours']; L.append(f"inline constexpr int kTodStartMin[4]={{{H['dawn'] * 60},{H['day'] * 60},{H['dusk'] * 60},{H['night'] * 60}}},kTodBlendMin={H['blend_minutes']};")
    L.append('inline constexpr int kTodLamp[4]={' + ','.join(str(D['tod_lamp'][t]) for t in TODS) + '};')
    L.append('struct Wx{uint8_t wind,rain,clouds,gulls,lamp,fog,kSky,kOther,mul;uint32_t mix[4];};')
    L.append('inline constexpr Wx kWx[4]={' + ','.join('{' + ','.join(str(D['wx'][w][k]) for k in ('wind', 'rain', 'clouds', 'gulls', 'lamp', 'fog', 'k_sky', 'k_other', 'mul')) + ',{' + ','.join(rgb(D['wx'][w]['mix'][t]) for t in TODS) + '}}' for w in WXS) + '};')
    F = D['flash']; L.append(f"inline constexpr uint32_t kFlashColor={rgb(F['color'])};inline constexpr int kFlashKSky={F['k_sky']},kFlashKOther={F['k_other']},kFlashWindowMs={F['window_ms']},kFlashStepMs={F['step_ms']};")
    L.append('inline constexpr int kFlashLevels[]={' + ','.join(map(str, F['levels'])) + '};')
    L.append('inline constexpr uint32_t kRainColor[4]={' + ','.join(rgb(D['rain_color'][t]) for t in TODS) + '},kStarColor[2]={' + ','.join(rgb(c) for c in D['star_color']) + '};')
    L.append('inline constexpr uint8_t kFogK[R_COUNT]={' + ','.join(str(D['fog_k'][r]) for r in REGS) + '};inline constexpr uint32_t kMistColor=' + rgb(D['mist_color']) + ';   // 霧・朝靄へ寄せる強さ（領域ごと・段 8 のとき）')
    L.append('// 色の変換 [時間帯][領域][掛ける R,G,B（64=1 倍）・足す R,G,B]。kGradeDefault は小さな絵にも使う')
    def gtab(get): return '{' + ','.join('{' + ','.join('{' + ','.join(map(str, get(t, r))) + '}' for r in REGS) + '}' for t in TODS) + '}'
    L.append('inline constexpr int16_t kGradeDefault[4][R_COUNT][6]=' + gtab(lambda t, r: D['grades'][t][r]) + ';')
    L += ['struct Remap{uint8_t region;uint16_t src565;uint8_t has;uint32_t dst[4];};   // has の bit t が立つ時間帯だけ dst[t] へ置き換える（変換より先）',
          'struct Pt{int16_t x,y;uint16_t c565;};   // 下地へ先に打つ点（旗・干物を消す）',
          'struct Fx{uint8_t kind;int16_t a[10];};', 'struct Row{int16_t x0,x1,y;};', 'struct Prof{int16_t y,dens;};',
          'struct Scene{const char*bg;uint8_t defaultTod;int16_t ox,oy,clipY;int32_t below;bool hasTop;uint32_t top[4];int8_t forceWeather;bool weatherTint,indoor;',
          ' const int16_t(*grade)[R_COUNT][6];const Remap*remap;int nRemap;const Pt*patch;int nPatch;const uint8_t*regionRle;int nRle;const Fx*fx;int nFx;',
          ' const Row*splash;int nSplash;const Prof*fog;int nFog;const Prof*mist;int nMist;};',
          '// regionRle: 行を上から順に (領域, 続く画素数-1) の 2 バイトの組。1 行は 320 画素で必ず切る（patch を打った後の絵に対する領域）']
    names = []
    for name, d in D['scenes'].items():
        sc = sfx.scene(name); n = name
        L.append(f'// ---- {name}（{d["bg"]}.png）組（色×領域）{len(sc.classes)} 個')
        L.append(f'inline constexpr int16_t k_{n}_grade[4][R_COUNT][6]=' + gtab(lambda t, r: sc.grade_of(t, r)) + ';')
        rm = [(REGS.index(r), sfx.p565(sfx.hx(s)), m) for r, mp in d.get('remap', {}).items() for s, m in mp.items()]
        L.append(f'inline constexpr Remap k_{n}_remap[]={{' + ','.join(f"{{{r},0x{s:04X},{sum(1 << i for i, t in enumerate(TODS) if t in m)},{{{','.join(rgb(m.get(t, '000000')) for t in TODS)}}}}}" for r, s, m in rm) + ('{0,0,0,{0,0,0,0}}' if not rm else '') + '};')
        pt = d.get('patch', []); L.append(f'inline constexpr Pt k_{n}_patch[]={{' + ','.join(f'{{{x},{y},0x{sfx.p565(sfx.hx(c)):04X}}}' for x, y, c in pt) + ('{0,0,0}' if not pt else '') + '};')
        rle = []
        for y in range(240):
            row = sc.reg[y].tolist(); x = 0
            while x < 320:
                e = x
                while e + 1 < 320 and row[e + 1] == row[x] and e - x < 255: e += 1
                rle += [row[x], e - x]; x = e + 1
        L.append(f'inline constexpr uint8_t k_{n}_rle[]={{' + ','.join(map(str, rle)) + '};')
        fx = [(k, flat(e, k)) for e in d['fx'] for k in [e['fx']] if k != 'splash']
        L.append(f'inline constexpr Fx k_{n}_fx[]={{' + ','.join(f"{{FX_{k.upper()},{{{','.join(map(str, a))}}}}}" for k, a in fx) + '};')
        rows = next((e['rows'] for e in d['fx'] if e['fx'] == 'splash'), [])
        L.append(f'inline constexpr Row k_{n}_splash[]={{' + ','.join(f'{{{a},{b},{c}}}' for a, b, c in rows) + ('{0,0,0}' if not rows else '') + '};')
        for key in ('fog', 'mist'):
            pr = d.get(key + '_profile', []); L.append(f'inline constexpr Prof k_{n}_{key}[]={{' + ','.join(f'{{{a},{b}}}' for a, b in pr) + ('{0,0}' if not pr else '') + '};')
        rd = d['round']; top = rd.get('top')
        names.append((n, f'{{"{d["bg"]}",T_{d["default_tod"].upper()},{rd["ox"]},{rd["oy"]},{d.get("clip_y", 240)},{rgb(rd["below"]) if "below" in rd else -1},{"true" if top else "false"},'
                      f'{{{",".join(rgb(top[t]) for t in TODS) if top else "0,0,0,0"}}},{WXS.index(d["force_weather"]) if "force_weather" in d else -1},{"false" if d.get("weather_tint") is False else "true"},{"true" if d.get("indoor") else "false"},'
                      f'k_{n}_grade,k_{n}_remap,{len(rm)},k_{n}_patch,{len(pt)},k_{n}_rle,{len(rle)},k_{n}_fx,{len(fx)},k_{n}_splash,{len(rows)},k_{n}_fog,{len(d.get("fog_profile", []))},k_{n}_mist,{len(d.get("mist_profile", []))}}}'))
    L.append('enum SceneId:uint8_t{' + ','.join('S_' + n.upper() for n, _ in names) + ',S_COUNT};')
    L.append('inline constexpr Scene kScenes[S_COUNT]={\n ' + ',\n '.join(s for _, s in names) + '};')
    L += ['}', '}', '']
    return '\n'.join(L)
if __name__ == '__main__':
    t = build()
    if '--check' in sys.argv: sys.exit(0 if OUT.exists() and OUT.read_text() == t else 1)
    OUT.write_text(t); print(OUT, len(t), 'bytes')
