#!/usr/bin/env python3
"""お金で買う 1 枚のスキルツリーの定義（WORLD_PLAN 6c・P4d）。正本はこのファイル。
  - python3 tools/skilltree_def.py  → include/chaos/skilltree_data.hpp（マスの表）を書く
  - tools/screens2_defs.py が NODES / DESCS を読んで札（tn%d・td%d）を作る
マスの並びが保存の番号になる（保存 V22 の段の配列）。後ろへ足すのは良いが、途中へ挟むと保存がずれる。
各マス: key, 名前(28 文字まで), 効果の文, 親の key, 効果 E_*, 1 段あたりの値 v, 段の上限, 表示 D_*, 絵, 開く条件, 値段の層の足し, 効果の引数
"""
import math, pathlib, sys
sys.dont_write_bytecode = True
ROOT = pathlib.Path(__file__).resolve().parents[1]

# 枝（branch）
BR = ['root', 'diver', 'unlock', 'crew', 'blast', 'fish', 'sell', 'star']
BR_JP = ['はじまり', '潜水士', '魚の解禁', '仲間', '爆発・爆雷', '釣り', '売値', '星の記憶']
# 表示の種類（いま → 次 の見せ方）
D_LV, D_ADD, D_MUL, D_PCT = 0, 1, 2, 3
# 開く条件
G_NONE, G_BLUEPRINT, G_BIOME, G_MEMORY = 0, 1, 2, 3

NODES = []   # dict
_idx = {}

def node(key, name, desc, parent, branch, eff='E_NONE', v=0.0, mx=1, disp=D_LV, icon='dot', gate=(G_NONE, 0), tier_add=0, arg=0, growth=0, cm=100, dv=None):
    assert key not in _idx, key
    assert len(name) <= 28, name
    n = dict(key=key, name=name, desc=desc, parent=parent, branch=branch, eff=eff, v=v, mx=mx, disp=disp, icon=icon, gate=gate, tier_add=tier_add, arg=arg, growth=growth, cm=cm, dv=(v if dv is None else dv))
    _idx[key] = len(NODES); NODES.append(n)

def junction(key, parent, branch, cm=30):   # 分かれ道（効果なし・安い）
    node(key, '分かれ道', '先へ 進む道', parent, branch, icon='path', cm=cm)

# ---------------------------------------------------------------- 根
node('root', 'ここから', '星船の海の はじまり', None, 0, icon='root')

# ---------------------------------------------------------------- 潜水士
node('hubD', '潜水士', '潜る力を 伸ばす', 'root', 1, icon='diver', cm=40)
node('tank', '空気筒', '空気が +30 増える', 'hubD', 1, 'E_TANK', 1, 4, D_ADD, 'air', dv=30)
junction('jd1', 'hubD', 1)
node('reg', '呼吸器', '空気の減りが 8% ずつ減る', 'jd1', 1, 'E_REG', 1, 4, D_PCT, 'lung', dv=8)
node('light', '灯りの円', '照らす範囲と 明るさ', 'jd1', 1, 'E_LIGHT', 1, 4, D_LV, 'light')
junction('jd2', 'jd1', 1)
node('fin', '泳ぐ速さ', '泳ぎが 5% ずつ速い', 'jd2', 1, 'E_FIN', 1, 3, D_PCT, 'fin', dv=5)
node('power', '泡の大きさ', '大物・速い魚を 包む', 'jd2', 1, 'E_POWER', 1, 4, D_LV, 'bubble')
junction('jd3', 'jd2', 1)
node('reach', '泡の距離', '泡の距離と 速さ', 'jd3', 1, 'E_REACH', 1, 4, D_LV, 'reach')
node('thrift', '泡の節約', '泡 1 発の 消費が減る', 'jd3', 1, 'E_THRIFT', 1, 4, D_LV, 'save')
junction('jd4', 'jd3', 1)
node('basket', 'かご', 'かごの枠 +2', 'jd4', 1, 'E_BASKET', 1, 3, D_ADD, 'basket', dv=2)
node('auto', '自動帰還', '空気 0 で 荷を持ち帰る', 'jd4', 1, 'E_AUTO', 1, 3, D_LV, 'auto')
node('air2', '深い息', '空気が +25 増える', 'tank', 1, 'E_AIRADD', 25, 6, D_ADD, 'air', tier_add=1)
node('beacon', '空気だまり', '灯標で吸える空気 +6', 'light', 1, 'E_BEACON', 6, 5, D_ADD, 'beacon', tier_add=1)
node('light2', '灯りの先', '灯りの円が さらに広がる', 'beacon', 1, 'E_LIGHT2', 1, 4, D_LV, 'light', tier_add=1)
node('fin2', '水をけり抜く', '泳ぎが 5% ずつ速い', 'fin', 1, 'E_FIN2', 1, 4, D_PCT, 'fin', tier_add=1, dv=5)
node('area', '1 発で 捕まえる数', 'まとめ捕りの範囲 +12%', 'power', 1, 'E_AREA', 0.12, 8, D_PCT, 'multi', tier_add=1, dv=12)
node('reach2', '星の手', '泡の距離が さらに伸びる', 'reach', 1, 'E_REACH2', 1, 4, D_LV, 'reach', tier_add=1)

# ---------------------------------------------------------------- 魚の解禁（層・バイオームの魚）
node('hubU', '魚の解禁', '深い層・遠い海の魚', 'root', 2, icon='fishu', cm=40)
LAYERS = ['層 I の魚', '層 II の魚', '層 III の魚', '層 IV の魚', '層 V の魚', '層 VI の魚']
prev = 'hubU'
for i, nm in enumerate(LAYERS):
    k = f'lyr{i}'
    node(k, nm, f'層 {i + 1} の魚が +30% の値で売れる', prev, 2, 'E_LAYER', 0.3, 3, D_PCT, 'layer', tier_add=0, arg=i, dv=30)
    prev = k
junction('ju1', 'hubU', 2); junction('ju2', 'ju1', 2)
BIOMES = [('GLOW', '光る海', 3, 'hubU'), ('WRECK', '沈没船', 2, None), ('ICE', '氷の海', 4, 'ju1'), ('VENT', '熱水の海', 5, None),
          ('BONES', '骨の谷', 6, 'ju2'), ('MAGNET', '磁石の岩場', 8, None), ('TRENCH', '海溝', 10, 'ju2'), ('CORE', '星船の核', 11, None)]
# 鎖: GLOW→WRECK、ICE→VENT、BONES→MAGNET、TRENCH→CORE（前の鎖の先頭は junction か hub）
_par = {'GLOW': 'hubU', 'WRECK': 'bGLOW', 'ICE': 'ju1', 'VENT': 'bICE', 'BONES': 'ju2', 'MAGNET': 'bBONES', 'TRENCH': 'bMAGNET', 'CORE': 'bTRENCH'}
for j, (code, jp, bi, _) in enumerate(BIOMES):
    node('b' + code, jp + 'の恵み', f'{jp}を 知ると 売値 +15%', _par[code], 2, 'E_BIOME', 1.15, 3, D_MUL, 'biome', gate=(G_BIOME, bi), tier_add=1 + j // 3, arg=bi)

# ---------------------------------------------------------------- 仲間（潜水艇・P4e）。潜水中に一緒に動いて魚を自動で集める。空気は使わず、帰還ラインにも関わらない
node('hubC', '仲間', '艇が 魚を 自動で 集める', 'root', 3, icon='crew', cm=40)
node('sub0', '艇の数', '艇が 1 隻 増える（最大 6）', 'hubC', 3, 'E_SUB', 1, 6, D_LV, 'sub', arg=0, tier_add=1)
node('sub1', '艇の速さ', '艇が 12% 速く 動く', 'sub0', 3, 'E_SUB', 1, 6, D_LV, 'sub', arg=1, tier_add=1)
node('sub2', '捕まえる範囲', '探す範囲が 10% 広がる', 'sub1', 3, 'E_SUB', 1, 6, D_LV, 'sub', arg=2, tier_add=2)
node('sub3', '1 回に 捕まえる数', '2 段ごとに 1 匹ぶん 増える', 'sub2', 3, 'E_SUB', 1, 6, D_LV, 'sub', arg=3, tier_add=2)
HULLS = [('はくちょう', '群れを 網でまとめる艇'), ('エビ型探査艇', '岩の隙間・穴と 宝箱の艇'), ('マンタ型高速艇', '画面を 速く 往復する艇'),
         ('深海の鐘', '止まって 光で 吸い寄せる'), ('星船の脱出艇', '光線で 群れを 吸い上げる')]
for i, (nm, ds) in enumerate(HULLS):
    node(f'hull{i}', nm, ds, ['sub0', 'sub1', 'sub2', 'sub2', 'sub3'][i], 3, 'E_HULL', 1, 1, D_LV, 'hull', gate=(G_BLUEPRINT, i), tier_add=2 + i, arg=i)

# ---------------------------------------------------------------- 爆発・爆雷（P4e）。泡の一撃の爆発と、艇が撒く爆雷の誘爆の連鎖
node('hubB', '爆発・爆雷', '泡で 魚群を 吹き飛ばす', 'root', 4, icon='blast', cm=40)
node('bl0', '泡の爆発', '溜めた泡が 爆ぜて まとめ取り', 'hubB', 4, 'E_BLAST', 1, 5, D_LV, 'blast', arg=0, tier_add=1)
node('bl1', '爆発の範囲', '爆発が 広がる', 'bl0', 4, 'E_BLAST', 1, 6, D_LV, 'blast', arg=1, tier_add=2)
node('bl2', '連鎖の爆発', '爆発が 次の魚群へ 移る', 'bl1', 4, 'E_BLAST', 1, 6, D_LV, 'blast', arg=2, tier_add=3)
node('bl3', '爆雷', '艇が 爆雷を まく（泡で 爆発）', 'bl0', 4, 'E_BLAST', 1, 5, D_LV, 'mine', arg=3, tier_add=2)
node('bl4', '爆雷の数', '同時に 2 つ 多く まける', 'bl3', 4, 'E_BLAST', 1, 6, D_LV, 'mine', arg=4, tier_add=3)
node('bl5', '誘爆', '爆雷が 隣の爆雷へ 連鎖', 'bl4', 4, 'E_BLAST', 1, 6, D_LV, 'mine', arg=5, tier_add=4)
node('bl6', '大爆雷', '爆雷が 大きく 強くなる', 'bl5', 4, 'E_BLAST', 1, 4, D_LV, 'mine', arg=6, tier_add=5)

# ---------------------------------------------------------------- 釣り（糸と針・市場・寄せ餌・星船の技術）
node('hubF', '釣り', '桟橋の 釣りを 伸ばす', 'root', 5, icon='rod', cm=40)
FLINE = [('大きな針', 'あたりの幅が 広がる'), ('掛かる数 3', '一度に 3 匹まで 掛かる'), ('深く 落ちる', '深い層へ 届く'),
         ('掛かる数 8', '一度に 8 匹まで 掛かる'), ('はやい糸', '落ちる・上がるが 速い'), ('すべり針', '最初の魚を すり抜け・20 匹')]
FMARKET = [('売りこみ', '売値 ×1.5'), ('コンボの勢い', 'コンボの伸び ×2'), ('店の看板', '売値 ×2.5'),
           ('品ぞろえ', '1 投で 3 種以上 +50%'), ('市場の顔', '売値 ×5'), ('名人の手', 'コンボ ×3・猶予が 長い')]
FBAIT = [('よく湧く餌', '魚の湧きが 速くなる'), ('群れの餌', '群れが 大きくなる'), ('深場の餌', '層 4・5 が 開く'),
         ('珍味の餌', '珍しい魚が 出やすい'), ('宝寄せの餌', '宝箱が 出やすい'), ('最深の餌', '層 6 が 開く・湧きが 増す')]
FSTAR = [('泡の網', '引き上げの網が 広がる'), ('ウキの群れ', '留守の間も ウキが 釣る'), ('ソナーの寄せ', '魚が 針へ 寄ってくる'),
         ('電磁の網', '1 層の魚を まとめて 掛ける'), ('重力の井戸', '3 層の魚を まとめて 浮かせる'), ('星船の牽引光', '全層の魚を 光で 引き上げる')]
junction('jf1', 'hubF', 5); junction('jf2', 'jf1', 5); junction('jf3', 'jf2', 5)
for chain, (lst, eff, par, icon) in enumerate([(FLINE, 'E_FLINE', 'hubF', 'hook'), (FMARKET, 'E_FMARKET', 'jf1', 'market'), (FBAIT, 'E_FBAIT', 'jf2', 'bait'), (FSTAR, 'E_FSTAR', 'jf3', 'star')]):
    prev = par
    for i, (nm, ds) in enumerate(lst):
        k = f'f{chain}_{i}'
        node(k, nm, ds, prev, 5, eff, 1, 1, D_LV, icon, tier_add=(2 if chain == 3 else 0), arg=i + 1, cm=140 if chain == 3 else 100)
        prev = k
node('fx_hook', 'するどい針', 'あたりの幅 +1', 'f0_1', 5, 'E_HOOK', 1, 5, D_ADD, 'hook', tier_add=1)
node('fx_cap', '網の目', '掛かる数 +1', 'f0_3', 5, 'E_CATCH', 1, 5, D_ADD, 'multi', tier_add=1)
node('fx_comb', 'コンボの余裕', 'コンボの猶予 +2 コマ', 'f1_1', 5, 'E_COMBOW', 2, 5, D_ADD, 'market', tier_add=1)
node('fx_yield', '釣果の腕', '釣果が 段ごとに ×1.3', 'f1_0', 5, 'E_YIELD', 1.3, 10, D_MUL, 'yield', tier_add=1)
node('fx_chest', '宝の気配', '宝箱が 出やすい +3%', 'f2_2', 5, 'E_CHEST', 30, 5, D_PCT, 'chest', tier_add=1, dv=3)
node('fx_rare', '珍しい魚の目', '珍しい魚が 出やすい +4%', 'f2_3', 5, 'E_RARE', 40, 5, D_PCT, 'rare', tier_add=1, dv=4)

# ---------------------------------------------------------------- 売値
node('hubS', '売値', '売り方の 腕を 磨く', 'root', 6, icon='coin', cm=40)
node('s_sell', '売りの腕', '売値が 段ごとに ×1.25', 'hubS', 6, 'E_SELL', 1.25, 12, D_MUL, 'coin')
node('s_req', '求むの礼金', '礼金が 段ごとに ×1.25', 's_sell', 6, 'E_REQUEST', 1.25, 8, D_MUL, 'coin', tier_add=1)
node('s_seat', '店の席', '一晩に 売れる皿 +1', 's_sell', 6, 'E_SEATS', 1, 6, D_ADD, 'seat', tier_add=1)
node('s_sign', '看板の皿', '皿の値が 段ごとに ×1.15', 's_seat', 6, 'E_PREMIUM', 1.15, 8, D_MUL, 'coin', tier_add=2)
node('s_trea', '宝の勘', '宝の収入が 段ごとに ×1.3', 's_req', 6, 'E_TREASURE', 1.3, 8, D_MUL, 'chest', tier_add=2)
node('s_star', '星の共鳴', '星ものの値が 段ごとに ×1.3', 's_sign', 6, 'E_STARPRICE', 1.3, 8, D_MUL, 'star', tier_add=3)
node('s_fmk', '釣りの市場', '釣りの売値 +8%', 's_trea', 6, 'E_FSELL', 80, 10, D_PCT, 'market', tier_add=3, dv=8)
node('s_big', '大商い', '売値が 段ごとに ×1.6', 's_fmk', 6, 'E_SELL2', 1.6, 4, D_MUL, 'coin', tier_add=4)
node('s_top', '売値の極み', '売値が 段ごとに ×1.4', 's_big', 6, 'E_SELL3', 1.4, 10, D_MUL, 'coin', tier_add=5)

# ---------------------------------------------------------------- 星の記憶で開く奥のマス（売値の極みの先）
node('hubM', '星の間', '星の記憶が 開く 奥の間', 's_top', 7, icon='memory', gate=(G_MEMORY, 5), tier_add=6)
node('m_gain', '記憶の導き', '星の記憶の獲得 +5%', 'hubM', 7, 'E_MEMGAIN', 5, 10, D_PCT, 'memory', gate=(G_MEMORY, 8), tier_add=6)
node('m_mul', '記憶の記憶', '星の記憶 1 つの効き +2%', 'hubM', 7, 'E_MEMMUL', 2, 10, D_PCT, 'memory', gate=(G_MEMORY, 12), tier_add=7)
node('m_pow', '無限の商い', '売値が 段ごとに ×1.25', 'm_mul', 7, 'E_SELLPOW', 1.25, 13, D_MUL, 'coin', gate=(G_MEMORY, 40), tier_add=8)
node('m_away', '自動の網', '留守の釣果 +50%', 'm_gain', 7, 'E_AWAY', 50, 10, D_PCT, 'star', gate=(G_MEMORY, 150), tier_add=8)
node('m_core', '核の光', '売値と釣果が 段ごとに ×1.5', 'm_pow', 7, 'E_CORE', 1.5, 10, D_MUL, 'memory', gate=(G_MEMORY, 300), tier_add=10)

# 群れ倍率: 捕まえた画面の魚 1 匹を N 匹と数える（潜水も釣りも・取れ高の匹数・海の残りの減り・売上に効く）。1 マス 1 段・最大の N が効く（掛け合わせない）
_HT = [0, 2, 4, 6, 8, 10, 12, 13, 14, 15]   # 群れ倍率の値段の層の足し（TUNE）
_prev = 's_sell'
for _i, _n in enumerate([2, 5, 10, 20, 50, 100, 250, 500, 1000, 2000]):
    node(f'herd{_i}', f'群れ ×{_n}', f'魚 1 匹を {_n} 匹と 数える', _prev, 6, 'E_HERD', float(_n), 1, D_MUL, 'multi', tier_add=_HT[_i], arg=_i, growth=0, cm=140)
    _prev = f'herd{_i}'

# ---------------------------------------------------------------- 値の検査・親の番号
for n in NODES:
    n['pi'] = _idx[n['parent']] if n['parent'] else 255
    n['depth'] = 0
# depth は親が先に来る前提
for n in NODES:
    if n['parent'] is not None:
        assert n['pi'] < _idx[n['key']], n['key']
        n['depth'] = NODES[n['pi']]['depth'] + 1
assert len(NODES) < 255

# ---------------------------------------------------------------- 層の決め方: 値段の層 = 深さ（junction は浅く）+ tier_add。C++ の skilltree.hpp が値段へ
for n in NODES:
    n['tier'] = max(0, n['depth'] - 1) + n['tier_add'] // 2

# ---------------------------------------------------------------- 配置（放射状）。根が中心。深さ × STEP が半径。葉の数に応じて角度を割る
STEP = 44.0
SX, SY = 1.3, 0.82   # 横長の画面へ合わせて楕円にひろげる（全体を見たとき小さくなりすぎない）
children = {i: [] for i in range(len(NODES))}
for i, n in enumerate(NODES):
    if n['pi'] != 255: children[n['pi']].append(i)
leaves = {}
def count(i):
    leaves[i] = 1 if not children[i] else sum(count(c) for c in children[i])
    return leaves[i]
count(0)
ang = {}
def place(i, a0, a1):
    ang[i] = (a0 + a1) / 2
    if not children[i]: return
    tot = sum(leaves[c] for c in children[i]); a = a0
    for c in children[i]:
        w = (a1 - a0) * leaves[c] / tot; place(c, a, a + w); a += w
# 枝ごとの角度の重みは葉の数。枝が混み合う所は半径を少し足して逃がす
place(0, -math.pi / 2, -math.pi / 2 + 2 * math.pi)
POS = []
for i, n in enumerate(NODES):
    r = n['depth'] * STEP
    POS.append((round(math.cos(ang[i]) * r * SX), round(math.sin(ang[i]) * r * SY)))

def min_dist():
    best = 1e9
    for i in range(len(NODES)):
        for j in range(i + 1, len(NODES)):
            best = min(best, math.hypot(POS[i][0] - POS[j][0], POS[i][1] - POS[j][1]))
    return best

# ---------------------------------------------------------------- 札用の効果の文（重ならない文）
DESCS = []
for n in NODES:
    if n['desc'] not in DESCS: DESCS.append(n['desc'])

ICONS = []
for n in NODES:
    if n['icon'] not in ICONS: ICONS.append(n['icon'])
EFFS = []
for n in NODES:
    if n['eff'] not in EFFS: EFFS.append(n['eff'])

def emit():
    L = ['// 自動生成（tools/skilltree_def.py）。直接は編集しない。マスの表（保存 V22 の番号）。',
         '#pragma once', '#include <cstdint>', 'namespace chaos::sk {',
         f'constexpr int NodeCount={len(NODES)},DescCount={len(DESCS)},IconCount={len(ICONS)};']
    L.append('enum NodeId:uint8_t{' + ','.join('N_' + n['key'].upper() + ('=0' if i == 0 else '') for i, n in enumerate(NODES)) + '};   // マスの番号（保存の並び）')
    L.append('enum Eff:uint8_t{' + ','.join(EFFS) + '};')
    L.append('enum Icon:uint8_t{' + ','.join('I_' + c.upper() for c in ICONS) + '};')
    L.append('enum Branch:uint8_t{' + ','.join('BR_' + b.upper() for b in BR) + ',BranchCount};')
    L.append('// x,y=地図の座標（根が 0,0）・parent・branch・eff・arg・maxLv・disp・icon・gate・gateArg・tier・cm(値段 %)・desc・v(1 段の値)・dv(表示の 1 段の値)')
    L.append('struct NodeDef{int16_t x,y;uint8_t parent,branch,eff,arg,maxLv,disp,icon,gate;uint16_t gateArg;uint8_t tier;uint16_t cm;uint8_t desc;double v,dv;};')
    L.append('inline constexpr NodeDef kNodes[NodeCount]={')
    for i, n in enumerate(NODES):
        L.append(f' {{{POS[i][0]},{POS[i][1]},{n["pi"]},BR_{BR[n["branch"]].upper()},{n["eff"]},{n["arg"]},{n["mx"]},{n["disp"]},I_{n["icon"].upper()},{n["gate"][0]},{n["gate"][1]},{n["tier"]},{n["cm"]},{DESCS.index(n["desc"])},{n["v"]},{n["dv"]}}},   // {i} {n["key"]} {n["name"]}')
    L.append('};')
    L.append('}')
    p = ROOT / 'include/chaos/skilltree_data.hpp'
    p.write_text('\n'.join(L) + '\n', encoding='utf-8')

if __name__ == '__main__':
    emit()
    print('nodes', len(NODES), 'descs', len(DESCS), 'icons', len(ICONS), 'min distance', round(min_dist(), 1))
    xs = [p[0] for p in POS]; ys = [p[1] for p in POS]
    print('extent x', min(xs), max(xs), 'y', min(ys), max(ys))
    for b in range(len(BR)): print(BR_JP[b], sum(1 for n in NODES if n['branch'] == b))
