#!/usr/bin/env python3
"""題・港・店・工房・海図・図鑑・新しい魚の画面（CoreS3 320x240）の素材を assets/v2 へ作る。
見本は design/docs/redesign/v3/（tools/make_screens.py・ART.md）。正本の絵と文字の描き方をそのまま使う。
  - bg/scr_*.png  : 文字・枠の無い下地（題・港は鍵絵／港の原寸、店は木目、他はディザの海）。題の潜水士は採用済みの青緑へ描き替える
  - scr/*.png     : 日本語の札（plates）と小さな絵（icons）。札の名前は src/screens_v3.h の P("...") が引く
  - scr/plates.json : 札の名前→文字・大きさ・色・寸法（試験 tools/test_screen_plates.py が C++ の参照と突き合わせる）
使い方: /data1tb/ControlDeck/runtime-lifecycle/.venv/bin/python tools/make_screen_assets.py [design の v3 の場所]   （PIL・numpy が要る）
出力は git に入れる（tools/gen_pack_json.py → pack.json の入力）。"""
import json, pathlib, sys
sys.dont_write_bytecode = True
import numpy as np
from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[1]
V3 = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT.parent / 'design/docs/redesign/v3'
DESIGN = V3.parents[2]                       # design/
for p in (V3 / 'tools', DESIGN / 'tools' / 'concept_art'):
    sys.path.insert(0, str(p))
import px  # noqa: E402  鍵絵と同じ道具
import sprites as S  # noqa: E402
import make_screens as M  # noqa: E402  見本の描き手（dither_bg・wood・label）
B = M.B
C = M.C
OUT = ROOT / 'assets/v2'
BG, SCR = OUT / 'bg', OUT / 'scr'
DV = DESIGN / 'docs/redesign/a-pixel/diver_pixel'

COL = {k: C[k] for k in ('WH', 'CR', 'LT', 'C1', 'C2', 'WA', 'P3', 'GY', 'H3', 'G1', 'P2')}


# ------------------------------------------------------------ 題の下地（潜水士は青緑へ）
def key_visual(tmp):
    """鍵絵 01 を、橙の潜水士のかわりに採用済みの青緑（a-pixel/diver_pixel の swim_2 を 1/2）で描き直す。"""
    px.OUT = str(tmp)
    im = Image.open(DV / 'swim_2.png').convert('RGBA'); a = np.asarray(im.crop(im.getbbox()))
    new = a[1::2, 1::2].copy()                              # 整数の縮小（ドットを崩さない）
    S.DIVER[0] = new
    orig_blit = px.Cv.blit
    def blit(self, s, x, y, flip=False, vflip=False):
        if s is new: x += -12; y += -2                      # 橙の潜水士の頭の位置へ合わせる
        return orig_blit(self, s, x, y, flip, vflip)
    px.Cv.blit = blit
    import s1_key
    s1_key.main()
    px.Cv.blit = orig_blit
    return Image.open(pathlib.Path(tmp) / '01_key_visual.png').convert('RGBA')


def title_bg(tmp):
    from PIL import ImageDraw
    im = M.dither_bg(320, 240, ('K0', 'K1', 'B1'), lambda x, y: (y - 170) / 200.0 * 0 + 0.2)
    im.alpha_composite(key_visual(tmp), (0, 0))
    d = ImageDraw.Draw(im)
    for y in range(180, 240):                               # 鍵絵の下を深い海で受ける
        for x in range(0, 320):
            if (x * 7 + y * 3) % 61 == 0: d.point((x, y), fill=C['P1'] + (255,))
    return im


def harbor_bg():
    from PIL import ImageDraw
    im = Image.new('RGBA', (320, 240), M.K0 + (255,)); im.alpha_composite(M.img(M.CON / '02_harbor_awaya.png'), (0, 0))
    d = ImageDraw.Draw(im); d.rectangle((0, 180, 319, 239), fill=M.K1 + (255,)); d.line((0, 180, 319, 180), fill=M.G1 + (255,))
    return im


def shop_bg():
    from PIL import ImageDraw
    im = M.wood(320, 240); d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 319, 30), fill=C['NV'] + (255,))     # のれん
    for x in range(8, 320, 64):
        d.line((x + 56, 0, x + 56, 30), fill=M.K1 + (255,)); d.ellipse((x + 18, 6, x + 36, 24), outline=M.CR + (255,))
    return im


def dither_bgs():
    return {
        'scr_gear': M.dither_bg(320, 240, ('K0', 'H0', 'H1'), lambda x, y: 0.55 - y / 500 + ((x // 40 + y // 40) % 2) * 0.08),
        'scr_chart': M.dither_bg(320, 240, ('K0', 'K1', 'B1'), lambda x, y: 0.35 + 0 * x),
        'scr_journal': M.dither_bg(320, 240, ('K0', 'K1', 'B1', 'B2'), lambda x, y: 0.5 - y / 420),
        'scr_newfish': M.dither_bg(320, 240, ('K0', 'P0', 'P1'), lambda x, y: 0.75 - np.hypot(x - 160, y - 100) / 190),
    }


# ------------------------------------------------------------ 札（日本語）。名前: (文字, 大きさ, 色)
P = {}
def plate(name, text, size, col): P[name] = (text, size, col)
# 題・港
plate('tl_sub', '落 星 の 海', 12, 'C2'); plate('tl_main', 'ChaosDiving', 24, 'CR'); plate('tl_tap', 'タップで はじめる', 12, 'LT')
plate('tl_ver', 'v3', 10, 'GY'); plate('tl_day', '日目', 10, 'GY')
plate('h_exit', '出る', 12, 'WH'); plate('h_book', '図鑑', 12, 'WH'); plate('h_gear', '工房', 12, 'WH')
# 港の潮の札（天気と遊び: docs/redesign/v3/scenefx/SCENEFX.md 11 章の案の「短い版」。枠は幅 112・左にひし形）。7 日目は潮でなく嵐（h_tstorm・赤）
plate('h_tclear', '澄み潮 ・ 凪', 12, 'WH'); plate('h_thaze', '星霞 ・ 珍魚', 12, 'WH'); plate('h_tcur', '逆流 ・ 流れ魚', 12, 'WH'); plate('h_tstorm', '嵐 ・ 大漁', 12, 'WA')   # 左に印（ひし形）があるので、枠が足りない時の短い版（「今日は」は枠の外の意味）
plate('h_shop', '店', 12, 'WH'); plate('h_dive', '潜る', 12, 'LT'); plate('h_fish', '釣り', 12, 'WH'); plate('h_uki', 'ウキ', 12, 'WH')
plate('h_snd0', '音 切', 12, 'WH'); plate('h_snd1', '音 小', 12, 'WH'); plate('h_snd2', '音 大', 12, 'WH'); plate('h_sndx', '音 なし', 12, 'WH')
# 店
DISH = ['アジ握り', 'イカ握り', 'タコ握り', '星もの']
plate('sh_title', '泡 や', 16, 'CR'); plate('sh_tonight', '今夜の 3 皿', 12, 'LT'); plate('sh_rep', '評判', 12, 'WH')
for i, n in enumerate(DISH): plate(f'sd{i}', n, 12, 'WH'); plate(f'sd{i}h', n, 12, 'C2')
plate('sh_sign', '看板', 11, 'LT'); plate('sh_req', '求む:', 12, 'WH'); plate('sh_rew', '礼:', 12, 'LT'); plate('sh_open', '店を開ける', 13, 'LT')
plate('sh_back', '◀ 港', 12, 'WH'); plate('sh_hint', '皿をタップで 看板を決める', 11, 'GY'); plate('sh_stock', '在庫', 12, 'WH'); plate('sh_dish', '皿', 12, 'WH')
plate('sh_spec', '名物', 12, 'WH'); plate('sh_empty', 'なし', 12, 'GY')
# 皿を外す（研究で 4 皿目が出てから）: 看板の皿をもう一度タップ → 外す? → もう一度タップで外す
plate('sh_hint3', 'タップで看板・もう一度で外す', 11, 'GY'); plate('sh_off', '外す?', 11, 'WA'); plate('sh_hint2', 'もう一度タップで 皿を外す', 11, 'WA')
# 工房（潜水の装備 9 種。順は include/chaos/rig.hpp の Rig: 空気筒・呼吸器・ライト・泡の力・泡の距離・泡の節約・推進・かご・自動帰還）。名前は 28 文字まで・効果は行の幅に収まる 13 文字ほど
GEAR = [('空気筒', 'ボンベが 大きくなる'), ('呼吸器', '空気の減りが 減る'), ('ライト', '照らす範囲と 明るさ'), ('泡の力', '大物・速い魚を 包む'), ('泡の距離', '泡の距離と 速さ'),
        ('泡の節約', '泡 1 発の 消費が減る'), ('推進', '泳ぐ速さが 上がる'), ('かご', 'かごの枠 +2'), ('自動帰還', '空気 0 で 自動帰還')]
plate('g_title', '工房・装備', 13, 'CR'); plate('g_parts', '部品', 12, 'C2')
for i, (n, e) in enumerate(GEAR): plate(f'gn{i}', n, 12, 'WH'); plate(f'gn{i}h', n, 12, 'LT'); plate(f'ge{i}', e, 10, 'GY')
plate('g_air', '空気', 11, 'C1'); plate('g_lr', 'ライト', 11, 'LT'); plate('g_cap', 'かご', 11, 'WH'); plate('g_slot', '枠', 11, 'WH'); plate('g_auto', '自動帰還', 11, 'C2')
plate('g_aut0', 'なし', 11, 'GY'); plate('g_aut1', '半分', 11, 'WH'); plate('g_aut2', '4 分の 3', 11, 'WH'); plate('g_aut3', '全部', 11, 'LT')
plate('g_pg0', '泡・かご ▶', 12, 'WH'); plate('g_pg1', '◀ 潜水・灯り', 12, 'WH')
plate('g_up', '強くする', 13, 'LT'); plate('g_mx2', '最大です', 13, 'GY'); plate('g_mx', '最大', 11, 'GY'); plate('g_short', '足りない', 13, 'GY')
plate('g_lab', '研究', 12, 'WH')
# 海図
plate('c_title', '海図', 13, 'CR')
plate('c_home', '泡やの沖', 11, 'LT'); plate('c_scan', '信号', 12, 'WH'); plate('c_map', '地図', 12, 'LT'); plate('c_lrec', '記録・遺物', 11, 'WH')
plate('c_sigt', '今日の 魚の信号', 12, 'LT'); plate('c_signew', '新しい種', 12, 'WH'); plate('c_sigstar', '星もの', 12, 'C2'); plate('c_sigrare', '珍しい枠', 11, 'LT'); plate('c_sigunk', '正体不明の魚', 12, 'GY')
plate('c_tclear', '澄み潮', 12, 'C1'); plate('c_thaze', '星霞', 12, 'C1'); plate('c_tcur', '逆流', 12, 'C1')
for k, t in {'in': '入口', 'beacon': '星灯標', 'flow': '潮の流れ', 'fog': '未踏'}.items(): plate('cl_' + k, t, 11, 'WH')
plate('c_seen', '見つけた魚', 11, 'WH'); plate('c_species', '種', 11, 'WH'); plate('c_beacons', '星灯標 2 ・ 潮の流れ 2', 11, 'WH')
plate('c_ttclear', '今日は 澄み潮（泡が見やすい）', 10, 'P3'); plate('c_tthaze', '今日は 星霞（星ものが出やすい）', 10, 'P3'); plate('c_ttcur', '今日は 逆流（流れに注意）', 10, 'P3')
plate('z_l0', '浅場', 12, 'C1'); plate('z_l1', '中層', 12, 'C1'); plate('z_l2', '深場', 12, 'C1'); plate('z_l3', '星船の域', 12, 'C1')
_bh = (ROOT / 'include/chaos/biomes.hpp').read_text(encoding='utf-8').split('//BIOME_NAMES_BEGIN\n')[1].split('//BIOME_NAMES_END')[0]
for _i, _n in enumerate(__import__('re').findall(r'"([^"]+)"', _bh)): plate('z_b%d' % _i, _n, 12, 'LT')   # 海図の区のバイオーム名（20 種）
plate('z_lamp', '星灯標', 11, 'WH'); plate('z_star', '星', 11, 'WH'); plate('z_unv', 'まだ 行っていない 区', 12, 'GY'); plate('z_nolamp', '灯標が ない', 10, 'GY')
plate('z_start', '出発点', 11, 'WH'); plate('z_nogo', 'ここからは 潜れない', 10, 'GY'); plate('z_kuno', '区', 11, 'WH')
plate('c_from', 'ここから', 12, 'LT'); plate('c_dive', '潜る', 14, 'LT'); plate('c_sector', '第 1 区', 12, 'LT'); plate('c_note', '入口から潜る', 10, 'GY')
# 図鑑
plate('j_title', '図鑑', 13, 'CR'); plate('j_species', '種', 12, 'LT'); plate('j_unk', '？？？', 11, 'H3')
plate('j_map', '海図', 12, 'WH'); plate('j_rec', '記録', 12, 'WH'); plate('j_help', '遊び方', 12, 'WH'); plate('j_goal', '目標', 12, 'WH')
plate('jx_find', 'ダンジョンの中で そっと見つける', 10, 'LT'); plate('j_prev', '◀', 12, 'LT'); plate('j_next', '▶', 12, 'LT'); plate('j_none', 'まだ 見つけていない', 12, 'GY')
KIND = ['アジの仲間', 'イカの仲間', 'タコの仲間', '星もの']
for i, n in enumerate(KIND): plate(f'jk{i}', n, 10, 'WH')
for i, n in enumerate(['小さい', 'ふつう', '大きい']): plate(f'jz{i}', '大きさ ' + n, 10, 'GY')
for i, n in enumerate(['すいすい', '群れる', 'こわがり', '底をはう', 'ただよう', '見まわる']): plate(f'jw{i}', n, 10, 'GY')   # swimStyle の並び（Cruise School Skittish Crawl Drift Patrol）
NAMES = ['アジ', 'イカ', 'タコ', 'アカリウオ', 'マグロ', 'ヤリイカ', 'コオリウオ', 'フンシュツエビ', 'スナウオ', 'ホネウオ',
         'コンブウオ', 'カイコウウオ', 'ジセキウオ', 'ホシエイ', 'コアウオ', 'ダクトガニ', 'イワシ', 'ヒラメ', 'サンゴベラ', 'コンブウナギ',
         'リーフドラゴン', 'ランタンイカ', 'ナンパハゼ', 'ギアエビ', 'プリズムクラゲ', 'ガラステトラ', 'コオリエイ', 'コオリガニ', 'フンシュツワーム', 'ほのおウオ',
         'カセキウナギ', 'ホネエイ', 'シタビラメ', 'スナエビ', 'フラックスクラゲ', 'コンパスウオ', 'ダクトエビ', 'サーキットウナギ', 'アビスアンコウ', 'ゴーストイカ',
         'コアクラゲ', 'ソーラーエイ', 'ツキウオ', 'スターオウムガイ', 'ハーバーエビ', 'サンゴダイ', 'ミラーコイ', 'ふかみの輪', '金のキス', '輪のタイ',
         'ゆりかごクラゲ', 'ねむりの深海魚', '核のおさな子', '信号のこ']   # 50〜53＝図鑑の特別枠（異星の生き物。D5 冬眠区画の 2 種・D8 核への回廊の 2 種）
assert len(NAMES) == 54
# 魚の種類（species.hpp の kind と同じ並び。表示の色と絵の選び）。C++ は species[].kind を読む。ここは名前の色だけに使う
KIND_OF = [0, 1, 2, 3, 0, 2, 0, 2, 1, 1, 0, 1, 3, 3, 3, 2, 0, 1, 1, 0, 1, 2, 0, 2, 3, 0, 1, 2, 2, 1, 0, 1, 1, 2, 3, 3, 2, 3, 1, 2, 3, 3, 1, 3, 2, 1, 0, 3, 0, 1, 3, 3, 3, 3]
assert len(KIND_OF) == len(NAMES)
for i, n in enumerate(NAMES):
    col = 'C2' if KIND_OF[i] == 3 else 'WH'
    plate(f'sn{i:02d}', n, 10 if i >= 50 and len(n) >= 7 else 11, col); plate(f'sb{i:02d}', n, 14, 'WH')   # 特別枠の 7 文字の名前は 10 で（札の幅 74 に収める。既存の 8 文字の名前は幅 78〜90 で札からはみ出す＝既知）
plate('nf_first', 'はじめての 魚!', 16, 'C2'); plate('nf_star', 'はじめての 星もの!', 16, 'C2'); plate('nf_reg', '図鑑に登録', 11, 'GY'); plate('nf_dot', '・', 12, 'LT')
for i, n in enumerate(KIND): plate(f'nk{i}', n, 12, 'LT')
for i, n in enumerate(['小さい', 'ふつう', '大きい']): plate(f'nz{i}', '大きさ ' + n, 12, 'LT')
plate('gain', '水揚げ', 11, 'LT'); plate('uki_rooms', '部屋', 10, 'GY')
# 画面の作り直し 2（目標・記録・研究室・ウキ・釣り・名物・見込み・結果の段・嵐の確認）。札の表は tools/screens2_defs.py（見本 tools/make_screens2.py と共用）
sys.path.insert(0, str(ROOT / 'tools'))
import screens2_defs  # noqa: E402
for _n, _v in screens2_defs.P2.items():
    assert _n not in P, _n
    P[_n] = _v


def fish_bg():
    """釣り: 夕方の空と海（水面 y=66）。桟橋・ブイ・魚影・ウキは本体が上に描く。"""
    from PIL import ImageDraw
    im = M.dither_bg(320, 240, ('B2', 'B3', 'B4', 'D0', 'D1', 'S4'), lambda x, y: np.clip(0.25 + y / 90.0, 0, 1) + 0 * x)
    sea = M.dither_bg(320, 174, ('K0', 'K1', 'B1', 'B2', 'B3'), lambda x, y: np.clip(0.98 - y / 210.0 + 0.04 * np.sin(x / 23.0 + y / 9.0), 0, 1))
    im.alpha_composite(sea, (0, 66)); d = ImageDraw.Draw(im)
    d.line((0, 66, 319, 66), fill=C['C1'] + (255,))
    for y in range(68, 84, 3):                              # 水面のきらめき
        for x in range(0, 320):
            if (x * 5 + y * 11) % 37 < 4: d.point((x, y), fill=C['C2' if (x + y) % 3 == 0 else 'B4'] + (255,))
    for x, y, w in ((30, 40, 26), (120, 34, 40), (230, 44, 30)):   # 雲
        d.rectangle((x, y, x + w, y + 3), fill=C['CR'] + (255,)); d.rectangle((x + 5, y - 3, x + w - 8, y), fill=C['CR'] + (255,))
    for x in range(0, 320, 7):                              # 海の底の岩
        h = 6 + (x * 13) % 9; d.rectangle((x, 206 - h, x + 6, 206), fill=C['K0'] + (255,))
    return im


def storm_bg():
    """嵐: 紫の雲と荒れた海。稲妻・雨は本体が動かして描く。"""
    from PIL import ImageDraw
    im = M.dither_bg(320, 240, ('K0', 'H0', 'P0', 'S0', 'P1'), lambda x, y: np.clip(0.42 + 0.30 * np.sin(y / 13.0 + 2.2 * np.sin(x / 47.0) + x / 90.0) + 0.10 * np.sin(x / 9.0 + y / 23.0) - y / 600.0, 0, 1))
    sea = M.dither_bg(320, 80, ('K0', 'K1', 'B1', 'B2'), lambda x, y: np.clip(0.75 - y / 90.0 + 0.22 * np.sin(x / 19.0 + y / 5.0), 0, 1))
    im.alpha_composite(sea, (0, 160)); d = ImageDraw.Draw(im)
    for x in range(0, 320):                                 # 波がしら
        y = 160 + int(4 * np.sin(x / 15.0) + 2 * np.sin(x / 6.0))
        d.line((x, y, x, 163), fill=C['K1'] + (255,)); d.point((x, y), fill=C['H3' if x % 5 else 'GY'] + (255,))
    return im


def pier_icon():
    """桟橋（左端から海へ）。板・杭・竿。左上が原点で、板の上面が y=20。"""
    from PIL import ImageDraw
    im = Image.new('RGBA', (92, 66), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    def c(k): return C[k] + (255,)
    for x in (10, 44, 78):                                  # 杭
        d.rectangle((x, 24, x + 5, 65), fill=c('WK')); d.line((x, 24, x, 65), fill=c('WD'))
    d.rectangle((0, 20, 88, 25), fill=c('WD')); d.line((0, 20, 88, 20), fill=c('WL')); d.line((0, 26, 88, 26), fill=c('WK'))
    for x in range(8, 88, 12): d.line((x, 21, x, 25), fill=c('WK'))
    d.line((62, 19, 90, 0), fill=c('G1')); d.line((62, 20, 64, 20), fill=c('K1'))   # 竿
    d.rectangle((50, 12, 60, 19), fill=c('NV')); d.rectangle((52, 6, 58, 11), fill=c('PK')); d.rectangle((50, 4, 60, 6), fill=c('LT'))   # 釣り人
    return im


def icons():
    """小さな絵（見本の put/small と同じ。bbox で切り、整数の縮小だけ）。origin は左上。"""
    out = {}
    def crop(im): return im.crop(im.getbbox())
    def half(s): return M.small(s, 2)
    for k in ('aji', 'ika', 'tako', 'star'):
        out['is_' + k] = crop(M.spr(f'sushi_{k}_0'))
        out['if_' + k] = crop(M.spr(f'{k}_0'))
        out['ig_' + k] = crop(M.sil(M.spr(f'{k}_0'), C['H1']))
    for k in ('maguro', 'ikasugata'):   # 名物の専用の絵（assets/v2/props。タコ・イカの握りの色替え＋手描き）
        out['is_' + k] = crop(Image.open(OUT / f'props/sushi_{k}_0.png').convert('RGBA'))
    out['ih_sushi'] = half(M.spr('sushi_aji_0')); out['ih_diver'] = half(M.diver('swim_2')); out['ih_aji'] = crop(M.spr('aji_0')); out['ih_uki'] = half(M.spr('uki_0'))
    out['if_star1'] = crop(M.spr('star_1'))
    for k, fr in (('aji', 'aji_0'), ('ika', 'ika_0'), ('tako', 'tako_0'), ('star', 'star_1')):   # 新しい魚の画面（2 倍）
        s = crop(M.spr(fr)); out['ix_' + k] = s.resize((s.width * 2, s.height * 2), Image.NEAREST)
    out['i_diver'] = crop(M.diver('idle_0'))
    for _k in range(len(COSTUME_TINT)): out[f'i_diver_c{_k}'] = costume_tint(out['i_diver'], _k)   # 衣装 0（白鳥丸の船長服）: 潜水の色替え（src/dive3_view.h の costumeT＝sw{1,2,0}・gain{26,17,16}）と同じ式
    out['i_uki2'] = crop(M.spr('uki_0')); out['i_buoy'] = half(M.spr('beacon_on_0')); out['i_pier'] = pier_icon()   # 画面の作り直し 2
    return out


TINT5 = ((2, 0, 1), (6, 12, 30), (0, 2, 6)); TINT6 = ((0, 1, 2), (14, 11, 10), (6, 5, 3)); TINT7 = ((2, 1, 0), (26, 8, 6), (2, 0, 0))   # 結晶の衣＝鮮やかな青・軌道の宇宙服＝くすんだ灰に橙・核の光＝橙の赤（既存の金・茶・淡青・紫・氷の白と見分けが付く）
COSTUME_TINT = [((1, 2, 0), (26, 17, 16), (0, 0, 0)), ((2, 1, 0), (16, 15, 13), (0, 0, 0)), ((0, 1, 2), (10, 11, 12), (10, 11, 11)), ((2, 0, 1), (14, 14, 18), (0, 0, 0)), ((0, 1, 2), (12, 15, 16), (12, 14, 16)), TINT5, TINT6, TINT7]   # 5 結晶の衣・6 軌道の宇宙服・7 核の光のスーツ（src/dive3_view.h の costumeT も同じ値にする）。3 星船の操縦士服（紫がかった赤）・4 氷の繭スーツ（霜の白）。src/dive3_view.h の costumeT と同じ
def costume_tint(im, i=0):
    """dive3::Tint と同じ式（5 ビット段・入れ替え・倍率・足し）で潜水士の絵に衣装の色を掛ける。"""
    a = np.asarray(im.convert('RGBA')).astype(int).copy(); sw, gain, add = COSTUME_TINT[i]
    q = [a[..., k] >> 3 for k in range(3)]
    for k in range(3):
        o = np.clip(q[sw[k]] * gain[k] // 16 + add[k], 0, 31); a[..., k] = (o << 3) | (o >> 2)
    return Image.fromarray(a.astype('uint8'), 'RGBA')


# ------------------------------------------------------------ 潜水の札（ui/l_*.png）。海の上に重ねるので、暗い縁を 1 画素つける
DIVE_LABELS = {'l_auto': ('自動帰還', 12, 'WA'), 'l_kanki': ('帰還', 10, 'LT'), 'l_repair': ('修理代 −', 10, 'WH')}
# スペシャルダンジョン D1 の報酬（結果の「発見」の画面）と港の小さな札
plate('dn_t0', '遺棄船「白鳥丸」', 12, 'LT'); plate('dn_first', '初踏破', 12, 'WA'); plate('dn_xc0', '白鳥丸の船長服', 12, 'WH'); plate('dn_xb0', '漁船改・はくちょうの設計図', 12, 'WH')
plate('dn_t1', '鳴き洞', 12, 'LT'); plate('dn_t2', '旧・海洋研究所', 12, 'LT'); plate('dn_xc1', '洞窟探検服', 12, 'WH'); plate('dn_xs1', '反響ソナーの兜', 12, 'WH'); plate('dn_xc2', '研究所の白衣スーツ', 12, 'WH'); plate('dn_xb1', 'エビ型探査艇の設計図', 12, 'WH')
plate('dn_t3', '星船の格納庫', 12, 'LT'); plate('dn_t4', '冬眠区画', 12, 'LT'); plate('dn_xc3', '星船の操縦士服', 12, 'WH'); plate('dn_xc4', '氷の繭スーツ', 12, 'WH')
plate('dn_xb3', '深海の鐘の設計図', 12, 'WH'); plate('dn_xb4', '星船の脱出艇の設計図', 12, 'WH'); plate('dn_xs2', '防衛の盾', 12, 'WH'); plate('dn_xs3', '冷却材の被膜', 12, 'WH')
plate('dn_xs0', '船長の手袋', 12, 'WH');
plate('dn_t5', '結晶の書庫', 12, 'LT'); plate('dn_t6', '落ちた軌道塔', 12, 'LT'); plate('dn_t7', '核への回廊', 12, 'LT')
plate('dn_xc5', '結晶の衣', 12, 'WH'); plate('dn_xc6', '軌道の宇宙服', 12, 'WH'); plate('dn_xc7', '核の光のスーツ', 12, 'WH'); plate('dn_xb2', 'マンタ型高速艇の設計図', 12, 'WH')
# スーツの改良部品（include/chaos/dungeon_loot.hpp の kSuitParts が正本。名前と短い効果文をそのまま読む）。工房の「スーツの改良」の頁（sx=名前・sf=効果・sw=手に入る場所）と結果の札（dn_xs）
_loot = (ROOT / 'include/chaos/dungeon_loot.hpp').read_text(encoding='utf-8')
SUIT_PARTS = __import__('re').findall(r'\{"([^"]+)","([^"]+)"\}', _loot.split('kSuitParts[]=')[1].split(';')[0])
assert len(SUIT_PARTS) == 8, SUIT_PARTS
SUIT_WHERE = {2: '星船の格納庫', 3: '冬眠区画', 4: '結晶の書庫', 5: '落ちた軌道塔', 6: '落ちた軌道塔', 7: '核への回廊'}   # 部品の番号 → 手に入るダンジョン（kDunLoot）。0・1 は工房のスーツの頁
for _i in range(4, 8): plate(f'dn_xs{_i}', SUIT_PARTS[_i][0], 12, 'WH')
for _i, _w in SUIT_WHERE.items():
    plate(f'sx{_i}', SUIT_PARTS[_i][0], 12, 'WH'); plate(f'sx{_i}h', SUIT_PARTS[_i][0], 12, 'LT'); plate(f'sf{_i}', SUIT_PARTS[_i][1], 10, 'GY'); plate(f'sw{_i}', _w + 'で 手に入る', 10, 'GY')
plate('hs_part', '改良部品', 10, 'C1'); plate('hs_partn', '持つだけで 効く', 10, 'GY'); plate('g_have', '持っています', 12, 'GY')
plate('dn_rep', '素材と お金', 12, 'WH'); plate('dn_side', '脇の宝箱: 素材', 12, 'WH'); plate('dn_h', '踏破', 10, 'LT')
# 工房の「潜水艇」「艇の部品」「スーツ」「衣装」の頁（P4b・include/chaos/submarine.hpp・workshop_rows.hpp）。名前は 28 文字まで・行の効果は 13 文字ほど
HULLS = [('小舟', '付いて来て 近くの 1 匹'), ('漁船改・はくちょう', '群れを 網で まとめる'), ('エビ型探査艇', '岩の隙間・穴と 宝箱'), ('マンタ型高速艇', '画面を 速く 往復'), ('深海の鐘', '止まって 光で 吸い寄せる'), ('星船の脱出艇', '光線で 群れを 吸い上げる')]
HULL_MOVE = [('付いて来て', '近くの 1 匹'), ('群れを 横切り', '網で まとめる'), ('岩の隙間・穴', '宝箱も 拾う'), ('画面を 往復', '速く 広く'), ('止まって 光で', '吸い寄せる'), ('光線で 群れを', '吸い上げる')]
PARTS = [('推進', '艇の速さが 上がる'), ('灯り', '艇の灯り・夜も働く'), ('腕', 'かけらと 宝箱を 拾う'), ('ソナー', '探す範囲・海図の入口'), ('倉', 'かごの枠が 増える'), ('網', '1 回に 捕まえる数')]
SUITS = [('兜', 'ライト・放射の盾'), ('空気筒', 'ボンベ・熱水の冷却'), ('足ひれ', '速さ・氷と海溝の備え'), ('手袋', '泡の力・磁石の遮り'), ('背負い', 'かご・重力と時の錨')]
SUIT_PERK = ['ライトが 明るい', '空気が 増える', '泳ぎが 速い', '泡の力が 増す', 'かごが 広がる']
SUIT_GUARD = ['放射の盾（墜落痕）', '冷却の被膜（熱水）', '氷のグリップ・海溝', '磁石の遮り', '重力の錨・時の錨']
COSTUMES = [('ふつうの潜水服', '特典は なし'), ('白鳥丸の船長服', '売値 +5%'), ('洞窟探検服', '空気 +12'), ('研究所の白衣スーツ', 'ライト +半段'), ('星船の操縦士服', 'ダッシュの空気 -1'), ('氷の繭スーツ', '氷と熱水に 強い'), ('結晶の衣', '泡の反射が 長持ち'), ('軌道の宇宙服', '重力の乱れに 強い'), ('核の光のスーツ', '売値 +8%')]
for _i, _t in enumerate(['工房・潜水艇', '工房・艇の部品', '工房・スーツ', '工房・衣装', '工房・衣装（続き）', '工房・スーツの改良']): plate(f'g_tp{_i + 2}', _t, 13, 'CR')
for _i, (_n, _e) in enumerate(HULLS): plate(f'hn{_i}', _n, 12, 'WH'); plate(f'hn{_i}h', _n, 12, 'LT'); plate(f'he{_i}', _e, 10, 'GY')
for _i, (_a, _b) in enumerate(HULL_MOVE): plate(f'hm{_i}a', _a, 10, 'C1'); plate(f'hm{_i}b', _b, 10, 'C1')
for _i, (_n, _e) in enumerate(PARTS): plate(f'pk{_i}', _n, 12, 'WH'); plate(f'pk{_i}h', _n, 12, 'LT'); plate(f'pe{_i}', _e, 10, 'GY')
for _i, (_n, _e) in enumerate(SUITS): plate(f'su{_i}', _n, 12, 'WH'); plate(f'su{_i}h', _n, 12, 'LT'); plate(f'ue{_i}', _e, 10, 'GY'); plate(f'sp{_i}', SUIT_PERK[_i], 10, 'WH'); plate(f'sg{_i}', SUIT_GUARD[_i], 10, 'C2')
for _i, (_n, _e) in enumerate(COSTUMES): plate(f'cw{_i}', _n, 12, 'WH'); plate(f'cw{_i}h', _n, 12, 'LT'); plate(f'ce{_i}', _e, 10, 'GY')
plate('hn_u', '？？？', 12, 'GY'); plate('he_u', '設計図を まだ 持っていない', 10, 'GY'); plate('cw_u', '？？？', 12, 'GY'); plate('ce_u', 'ダンジョンで 手に入る', 10, 'GY'); plate('pk_no', 'この艇には 枠が ない', 10, 'GY')
for _i, (_t, _c) in enumerate([('なし', 'GY'), ('普通', 'WH'), ('珍しい', 'C2'), ('星船製', 'LT')]): plate(f'pt{_i}', _t, 10, _c)
plate('hs_u1', '設計図が まだ ない', 10, 'GY'); plate('hs_u2', 'ダンジョンで 探す', 10, 'GY'); 
plate('hs_slot', '部品の枠', 10, 'C1'); plate('hs_cap2', '部品の段 〜', 10, 'C1'); plate('hs_now', 'いまの段', 10, 'C1'); plate('hs_guard', '備えの強さ', 10, 'C1')
plate('hs_cos', '衣装', 10, 'C1'); plate('hs_cosn', '見た目だけ・特典あり', 10, 'GY')
plate('ws_own', '建造済み', 10, 'C1'); plate('ws_ride', '乗船中', 10, 'LT'); plate('ws_worn', '着用中', 10, 'LT'); plate('ws_has', '持っている', 10, 'C1')
plate('g_build', 'つくる', 13, 'LT'); plate('g_ride', 'のる', 13, 'LT'); plate('g_riding', '乗っています', 12, 'GY'); plate('g_unk', 'まだ ない', 13, 'GY'); plate('g_noslot', '枠が ない', 13, 'GY'); plate('g_wear', '着る', 13, 'LT'); plate('g_worn', '着ています', 12, 'GY')
plate('z_sonar', '入口', 10, 'LT'); plate('z_sonar8', '入口・嵐の日だけ', 10, 'P3'); plate('h_sub', '潜水艇', 10, 'LT')
def dive_labels():
    from PIL import ImageFilter
    for name, (text, size, col) in DIVE_LABELS.items():
        g = B.label(text, size, COL[col]); w, h = g.size
        out = Image.new('RGBA', (w + 2, h + 2), (0, 0, 0, 0)); a = g.getchannel('A'); edge = Image.new('RGBA', out.size, M.K0 + (255,))
        halo = Image.new('L', out.size, 0)
        for dx in (0, 1, 2):
            for dy in (0, 1, 2): halo.paste(a, (dx, dy), a) if False else halo.paste(255, (dx, dy), a)
        out.paste(edge, (0, 0), halo); out.alpha_composite(g, (1, 1)); out.save(OUT / 'ui' / f'{name}.png', optimize=True)


def main():
    import tempfile
    BG.mkdir(parents=True, exist_ok=True); SCR.mkdir(parents=True, exist_ok=True)
    for f in SCR.glob('*.png'): f.unlink()
    with tempfile.TemporaryDirectory() as tmp:
        bgs = {'scr_title': title_bg(tmp), 'scr_harbor': harbor_bg(), 'scr_shop': shop_bg(), **dither_bgs(), 'scr_fish': fish_bg(), 'scr_storm': storm_bg()}
    for n, im in bgs.items():
        assert im.size == (320, 240); im.convert('RGB').save(BG / f'{n}.png', optimize=True)
    meta = {}
    for name, (text, size, col) in P.items():
        g = B.label(text, size, COL[col]); g.save(SCR / f'{name}.png', optimize=True)
        meta[name] = {'text': text, 'size': size, 'color': col, 'w': g.width, 'h': g.height}
    for name, im in icons().items():
        im.convert('RGBA').save(SCR / f'{name}.png', optimize=True); meta[name] = {'icon': True, 'w': im.width, 'h': im.height}
    dive_labels()
    (SCR / 'plates.json').write_text(json.dumps(meta, ensure_ascii=False, indent=0, sort_keys=True))
    print('backgrounds', len(bgs), 'plates', len(P), 'icons', sum(1 for v in meta.values() if v.get('icon')))


main()
