"""画面の作り直し 2（目標・星船の記録・研究室・ウキ・釣り・名物・売上の見込み・結果の段・嵐の確認）の札。
名前: (文字, 大きさ, 色)。tools/make_screen_assets.py が札の PNG にし、tools/make_screens2.py（見本）と src/screens2_v3.h（本体）が同じ名前で引く。
英字の元の文（include/chaos/game.hpp・technology.hpp）の並びと同じ番号にする。名前は 15 字まで（cdpack）。"""
P2 = {}
def plate(name, text, size, col):
    assert name not in P2 and len(name) <= 15, name
    P2[name] = (text, size, col)

# ---- 共通
plate('b_book', '◀ 図鑑', 12, 'WH'); plate('b_ret', '◀ もどる', 12, 'WH')
plate('t_skip', 'タップで とばす', 12, 'LT'); plate('t_harbor', 'タップで 港へ', 12, 'LT')
plate('b_confirm', '決定する', 13, 'LT'); plate('b_claim', '受け取る', 13, 'LT'); plate('b_done', '済み', 13, 'C1'); plate('b_lock', 'まだ', 13, 'GY')
# ---- 目標（goals[] の並び）
GOALS = ['第 3 区へ とどく', '魚を 15 種 見つける', '魚を 50 種 見つける', '12 の海を めぐる', '星船の記録を 3 つ', '星船の遺物を 3 つ', '泡やの評判を 30 に', '研究を すべて終える']
plate('gl_title', '目標', 13, 'CR'); plate('gl_prog', '進み', 10, 'GY'); plate('gl_rew', '礼', 10, 'GY'); plate('gl_count', '達成', 12, 'LT')
for i, t in enumerate(GOALS): plate(f'gl{i}', t, 12, 'WH')
# ---- 星船の記録（recordTitles/recordLines の 0〜2・relicNames/relicLines の 3〜5）
ARCHIVE = [('落ちた星', ['あれは 隕石ではなかった。', 'ここに 船が落ちた。', 'その仕組みは 今も光っている。']),
           ('ウキの決まり', ['ウキは 星灯標を守っていた。', '灯りの網は 旅人を', '安全な所へ 導く。']),
           ('核の信号', ['星船の核から', '今も 信号が呼んでいる。', '海は 覚えている。']),
           ('北のない羅針盤', ['北を指さない 羅針盤。', '次の 生きた星を', '指している。']),
           ('記憶の種', ['結晶でできた 記録の種。', '船が落ちる前の 海を', '覚えている。']),
           ('星のレンズ', ['光を 折りたたんだレンズ。', '核はこれで 星の潮を', '読んでいた。'])]
plate('rs_title', '星船の記録', 13, 'CR'); plate('rs_kind0', '記録', 12, 'P3'); plate('rs_kind1', '遺物', 12, 'P3')
plate('rs_unk0', '？？？（暗号のまま）', 14, 'GY'); plate('rs_unk1', '？？？（未発見の遺物）', 14, 'GY'); plate('rs_dash', '― ― ― ―', 12, 'H3')
for i, (t, ls) in enumerate(ARCHIVE):
    plate(f'rs_t{i}', t, 14, 'C2')
    for j, l in enumerate(ls): plate(f'rs_l{i}_{j}', l, 12, 'WH')
for i, n in enumerate((2, 5, 8)): plate(f'rs_term{i}', f'第 {n} 区の端末で 読める', 10, 'GY')
plate('rs_cache', '保管庫をさがすと 見つかる', 10, 'GY'); plate('rs_map', '海図 ▶', 12, 'WH')
# ---- 研究室（technologies[] の並び。ページ = 潜水・店・引き上げ）
TECH = [('泡のレンズ', '捕まえる空気 −2'), ('耐圧の網', '危ない所の空気 −1'), ('献立のレンズ', '看板の皿の値 +10%'),
        ('注文のつなぎ', '求む の礼 +¥8'), ('引き上げ探知', '引き上げの部品 +1'), ('記録の解読', '保管庫の礼 +¥12')]
plate('lb_title', '研究室', 13, 'CR'); plate('lb_gear', '工房 ▶', 12, 'WH')
for i, t in enumerate(['潜水', '店', '引き上げ']): plate(f'lb_tab{i}', t, 12, 'WH'); plate(f'lb_tab{i}h', t, 12, 'LT')
for i, (n, e) in enumerate(TECH): plate(f'lb_n{i}', n, 12, 'WH'); plate(f'lb_n{i}h', n, 12, 'C2'); plate(f'lb_e{i}', e, 10, 'GY')
plate('lb_own', '研究済み', 11, 'C1'); plate('lb_need', '要る:', 10, 'WA'); plate('lb_rec', '記録', 10, 'WA'); plate('lb_star', '星もの', 10, 'WA'); plate('lb_prior', '前の研究', 10, 'WA')
plate('lb_go', '研究する', 13, 'LT')
# ---- ウキ（遠隔の調査）
MODS = ['灯り', 'カッター', '推進', '静音']
BIOMES = ['入り江', 'コンブの森', '沈没船', '光る海', '氷の海', '熱水の海', '骨の谷', '砂地', '磁石の岩場', '配管の海', '海溝', '星船の核']
plate('dr_title', 'ウキを送る', 13, 'CR'); plate('dr_hull', '強化', 12, 'WH')
plate('dr_w0', '先に 星灯標を灯そう', 11, 'WA'); plate('dr_w1', '時計が 合っていない', 11, 'WA'); plate('dr_w2', '先に 魚を見つけよう', 11, 'WA')
plate('dr_lmode', '目的', 10, 'GY'); plate('dr_ltime', '時間', 10, 'GY'); plate('dr_ldest', '行き先', 10, 'GY'); plate('dr_lomit', '外す道具', 10, 'GY')
plate('dr_m0', '魚をあつめる', 13, 'WH'); plate('dr_m1', '部品をさがす', 13, 'WH')
for i, t in enumerate(['5 分', '1 時間', '8 時間']): plate(f'dr_t{i}', t, 13, 'WH')
plate('dr_sec', '第', 13, 'WH'); plate('dr_ku', '区', 13, 'WH'); plate('dr_spare', '予備あり', 10, 'C1')
for i, t in enumerate(MODS): plate(f'dr_mod{i}', t, 13, 'WH'); plate(f'dr_md{i}', t, 11, 'LT')
for i, t in enumerate(BIOMES): plate(f'bm{i}', t, 11, 'WH')
plate('dr_tip', '外すなら', 11, 'GY'); plate('dr_send', '送り出す', 13, 'LT'); plate('dr_nodest', '行き先が まだない', 11, 'GY')
plate('dr_back', 'ウキが 帰ってきた', 13, 'CR'); plate('dr_rooms', '見つけた部屋', 12, 'WH'); plate('dr_needs', 'が無くて 引き返した', 11, 'WA'); plate('dr_safe', 'ぶじに 帰ってきた', 11, 'WH')
plate('dr_out', 'ウキ 調査中', 13, 'CR'); plate('dr_left', 'あと', 12, 'WH'); plate('dr_s', '秒', 12, 'WH')
plate('dr_utitle', 'ウキの強化', 13, 'CR'); plate('dr_nexttab', '次 ▶', 12, 'WH'); plate('dr_hlv', '船体 レベル', 13, 'LT'); plate('dr_dur', '耐久', 12, 'WH')
plate('dr_bk', 'の予備', 13, 'LT'); plate('dr_bk1', '道具が無い障害を', 11, 'WH'); plate('dr_bk2', '調査ごとに 1 回 しのげる', 11, 'WH'); plate('dr_inst', '取り付け済み', 13, 'C1')
# ---- 釣り（F1: 落とす → 引き上げ → 水面で弾く。強化の木は「糸と針」「市場」）。釣りの決まりは include/chaos/fishing2.hpp
plate('fs_pier', '桟橋の釣り', 13, 'CR'); plate('fs_cast', '投げる', 13, 'LT'); plate('fs_again', 'もう一度', 13, 'LT'); plate('fs_tree', '強化', 13, 'WH')
plate('fs_gold', '釣りのお金', 10, 'GY'); plate('fs_catch', '掛かり', 10, 'GY'); plate('fs_deep', '深さ', 10, 'GY')
plate('fs_h0', '魚をさけて 深く 落とそう', 10, 'GY'); plate('fs_h1', '左右を タッチして 寄せる', 10, 'GY'); plate('fs_h2', '触れた魚を まとめて 引き上げる', 10, 'GY'); plate('fs_h3', 'タップで 弾く!', 13, 'LT')
plate('fs_res', '釣果', 13, 'CR'); plate('fs_n', '匹', 12, 'WH'); plate('fs_kinds', '種類', 12, 'GY'); plate('fs_amt', '売上', 12, 'GY'); plate('fs_dep', '最深', 12, 'GY'); plate('fs_m', 'm', 12, 'WH'); plate('fs_combo', 'コンボ', 12, 'GY')
plate('fs_cnt', '釣った数', 12, 'GY'); plate('fs_none', '何も 掛からなかった', 12, 'GY'); plate('fs_sp', '種', 12, 'WH')
for _i, _t in enumerate(['万', '億', '兆', '京', '垓']): plate(f'fu_{_i + 1}', _t, 12, 'LT')   # 数の単位（shortNum の unit 1〜5。numfmt.hpp）
plate('ft_l', '糸と針', 13, 'CR'); plate('ft_m', '市場', 13, 'CR'); plate('ft_buy', '強化する', 13, 'LT'); plate('ft_own', '済み', 11, 'C1')
FLINE = [('大きな針', 'あたりの幅が 広がる'), ('掛かる数 3', '一度に 3 匹まで 掛かる'), ('深く 落ちる', '深い層へ 届く'),
         ('掛かる数 8', '一度に 8 匹まで 掛かる'), ('はやい糸', '落ちる・上がるが 速い'), ('すべり針', '最初の魚を すり抜け・20 匹')]
FMARKET = [('売りこみ', '売値 ×1.5'), ('コンボの勢い', 'コンボの伸び ×2'), ('店の看板', '売値 ×2.5'),
           ('品ぞろえ', '1 投で 3 種以上 +50%'), ('市場の顔', '売値 ×5'), ('名人の手', 'コンボ ×3・猶予が 長い')]
for _i, (_n, _e) in enumerate(FLINE): plate(f'ln{_i}', _n, 12, 'WH'); plate(f'le{_i}', _e, 10, 'GY')
# 釣り F2: 寄せ餌（枝 3）・海の残り・天気・素材・宝箱・釣り尽くし
plate('ft_b', '寄せ餌', 13, 'CR')
FBAIT = [('よく湧く餌', '魚の湧きが 速くなる'), ('群れの餌', '群れが 大きくなる'), ('深場の餌', '層 4・5 が 開く'),
         ('珍味の餌', '珍しい魚が 出やすい'), ('宝寄せの餌', '宝箱が 出やすい'), ('最深の餌', '層 6 が 開く・湧きが 増す')]
for _i, (_n, _e) in enumerate(FBAIT): plate(f'bn{_i}', _n, 12, 'WH'); plate(f'be{_i}', _e, 10, 'GY')
plate('fs_left', 'この海の残り', 10, 'GY'); plate('fs_empty', 'この海の魚は 釣り尽くした!', 12, 'LT'); plate('fs_cleared', '釣り尽くした 海!', 13, 'LT')
plate('fs_title', '称号 釣り尽くした海', 11, 'C2'); plate('fs_chest', '宝箱', 12, 'GY'); plate('fs_bundle', '素材の束と 部品', 11, 'C2')
plate('fw_storm', '嵐の日: 深い魚が 浅く 湧く', 10, 'WA'); plate('fw_haze', '霧の日: 珍しい魚が 出やすい', 10, 'C2'); plate('fw_rain', '風雨の日: 群れが 速い', 10, 'C2'); plate('fw_night', '夜: 光る魚が 泳ぐ', 10, 'C2')
for _i, _t in enumerate(['星船合金', 'データ結晶', '冷却材', '生体ゲル']): plate(f'mt{_i}', _t, 10, 'WH')
plate('h_left', '残り', 10, 'GY')
# 釣り F3: 星船の技術（枝 4）・留守の間の釣果（ウキの群れ）・網の演出。決まりは include/chaos/fishing2.hpp（kStarNeed・awayCatch）
plate('ft_s', '星船の技術', 13, 'CR')
FSTAR = [('泡の網', '引き上げの網が 広がる'), ('ウキの群れ', '留守の間も ウキが 釣る'), ('ソナーの寄せ', '魚が 針へ 寄ってくる'),
         ('電磁の網', '1 層の魚を まとめて 掛ける'), ('重力の井戸', '3 層の魚を まとめて 浮かせる'), ('星船の牽引光', '全層の魚を 光で 引き上げる')]
for _i, (_n, _e) in enumerate(FSTAR): plate(f'sn{_i}', _n, 12, 'WH'); plate(f'se{_i}', _e, 10, 'GY')
plate('fs_need', '必要', 10, 'GY'); plate('fs_away', '留守の間に ウキが 釣った!', 13, 'LT'); plate('fs_got', '受け取る', 13, 'LT'); plate('h_away', '留守の釣果', 10, 'GY')
plate('fx_net', '電磁の網!', 14, 'LT'); plate('fx_well', '重力の井戸!', 14, 'LT'); plate('fx_beam', '星船の牽引光!', 14, 'LT')
for _i, (_n, _e) in enumerate(FMARKET): plate(f'mn{_i}', _n, 12, 'WH'); plate(f'me{_i}', _e, 10, 'GY')
# ---- 店の名物・売上の見込み
plate('sp_title', '名 物', 16, 'CR'); plate('sp_sub', 'とっておきの 皿', 12, 'LT'); plate('sp_n0', 'マグロ握り', 12, 'WH'); plate('sp_n1', 'イカ姿づくり', 12, 'WH')
plate('sp_norm', '並', 11, 'WH'); plate('sp_high', '上', 11, 'LT'); plate('sp_auto1', '店で出す: 入', 12, 'C2'); plate('sp_auto0', '店で出す: 切', 12, 'GY')
plate('sp_sell', '売る', 13, 'LT'); plate('sp_sell0', '売る', 13, 'GY'); plate('sp_fc', '見込み ▶', 12, 'WH')
plate('fc_title', '売上の見込み', 16, 'CR'); plate('fc_sub', 'いまの在庫で 店を開けると', 12, 'LT'); plate('fc_total', '見込み', 14, 'LT')
plate('fc_note', '次の水揚げの前の 在庫で数える', 10, 'GY'); plate('fc_shop', '店 ▶', 12, 'WH')
# ---- 結果の段と、売上のまとめ
plate('rp_sales', '泡や 開店', 16, 'CR'); plate('rp_storm', '混沌の嵐', 16, 'WA'); plate('rp_disc', '新しい発見', 16, 'C2'); plate('rp_rescue', 'ウキが救助', 16, 'WA')
plate('rp_storm2', '海が 入れ替わる', 12, 'P3'); plate('rp_rescue2', 'かごの魚は 海へ帰った', 12, 'WH')
plate('rr_t0', '泡やの売上', 16, 'CR'); plate('rr_t2', '救助 ・ 新しい海へ', 16, 'WA')
for i, (t, c) in enumerate([('アジ', 'WH'), ('イカ', 'WH'), ('タコ', 'WH'), ('星もの', 'C2')]): plate(f'rk{i}', t, 12, c)
plate('rr_sp0', '名物 マグロ', 11, 'LT'); plate('rr_sp1', '名物 イカ', 11, 'LT'); plate('rr_total', '合計', 14, 'LT')
plate('rr_relic', '新しい 星船の遺物!', 12, 'C2'); plate('rr_record', '新しい 星船の記録!', 12, 'C2'); plate('rr_fish', '新しい魚', 12, 'C2'); plate('rr_kinds', '種', 12, 'C2')
plate('rr_star', '星ものの研究が 進んだ!', 12, 'C2'); plate('rr_req', '求む 達成', 12, 'LT')
plate('rr_beacon', '星灯標', 11, 'WH'); plate('rr_sec', '第', 11, 'WH'); plate('rr_ku', '区', 11, 'WH'); plate('rr_none', 'まだ 無い', 11, 'GY')
plate('rr_coast', '沿岸の引き上げ', 11, 'GY'); plate('rr_salv', '引き上げ', 11, 'GY'); plate('rr_part', '部品', 11, 'C2')
# ---- 嵐の確認（7 日目の最後の潜水）
plate('st_title', '嵐の海 ・ 7 日目 ・ 最後の潜水', 14, 'WA'); plate('st_l0', '魚が 大群で 押し寄せている', 12, 'WH'); plate('st_l1', '波に流される ・ 空気の減りが速い', 12, 'WH'); plate('st_l2', '帰ると 海が入れ替わる（装備・記録は残る）', 12, 'GY')
plate('st_go', '潜る（稼ぎ時）', 13, 'LT')
plate('st_no', 'やめる', 13, 'WH')
# ---- 遊び方の案内（include/chaos/guide.hpp の 7 ページと同じ並び）と、保存失敗の画面
GUIDE = [('もぐる', ['水を タップして 泳ぐ', '魚を タップで 泡を 当てる', '引いて離すと その向きへ 泡', 'ちょうどで 離すと 上の等級']),
         ('浮上', ['空気が 潜れる時間', '金の目印は 帰りに要る空気', '足りなくなる前に 浮上', '失った 魚は 売れない']),
         ('泡や', ['帰ると 握りを 売る', '品書きと 看板を 選ぶ', '求むに 合うと 礼が出る', '桟橋でも 釣りができる']),
         ('星灯標', ['3・6・9 区で 星灯標を灯す', '帰ると 灯りが 残る', '次の潜水は そこから', '港から ウキを 送れる']),
         ('育てる', ['星船の記録を 集める', '工房と 研究室で 強くする', 'コインと 部品を使う', '新しい魚は 図鑑へ']),
         ('嵐', ['7 日目の 潜水で 嵐が来る', '空気が尽きても 同じ', '装備と 研究は 残る', '新しい海で やり直す']),
         ('釣り', ['落とす間に 左右へ 寄せる', '魚に触れたら 引き上げ', '水面で タップして 弾く', 'つなげて 弾くと コンボ'])]
GUIDE_ICONS = ['ih_diver', 'ih_diver', 'is_aji', 'i_buoy', 'if_star1', 'i_uki2', 'if_aji']   # 各ページの小さな絵（既存の絵）
for i, (t, ls) in enumerate(GUIDE):
    plate(f'gd_t{i}', t, 13, 'CR')
    for j, l in enumerate(ls): plate(f'gd_l{i}_{j}', l, 12, 'WH')
plate('gd_skip', 'とばす', 13, 'WH'); plate('gd_prev', 'もどる', 13, 'WH'); plate('gd_next', 'つぎへ', 13, 'LT'); plate('gd_play', 'あそぶ', 13, 'LT')
plate('sf_t0', '記録を 読めません', 14, 'WA'); plate('sf_t1', '記録を 保存できません', 14, 'WA')
plate('sf_a0', 'データは 消していません', 12, 'WH'); plate('sf_a1', 'もう一度 読み込みます', 12, 'WH'); plate('sf_b0', '進み具合は メモリに残っています', 12, 'WH')
plate('sf_retry', 'もう一度', 13, 'LT'); plate('sf_exit', 'やめる', 13, 'WH'); plate('sf_save', 'もう一度保存', 13, 'LT')

# ---- スキル（include/chaos/skills.hpp の kDefs と同じ並び・33 個）。名前 28 文字まで。効果の文は 1 行（10 画素）
SKILLS = [   # (名前, 効果)  木: 潜水 0〜5・釣り 6〜11・商い 12〜17・探索 18〜23・星の感応 24〜29・星の記憶 30〜32
    ('息が長い', '空気が 段ごとに 増える'), ('ため泡が速い', '泡を 溜める時間が 短い'), ('泡の節約', '泡 1 発の空気が 減る'),
    ('かごが広い', 'かごの枠が 増える'), ('泳ぎが速い', '泳ぐ速さが 上がる'), ('奥義 時の泡', '泡と空気が 大きく伸びる'),
    ('釣果の腕', '釣果が 段ごとに ×倍'), ('大きな針', '針の あたりが 広がる'), ('掛かる数', '一度に 掛かる数 +1'),
    ('すべり針', '外れても 掛け直す'), ('コンボの勢い', 'コンボが 切れにくい'), ('奥義 層を寄せる', '深さ・宝箱・掛かる数'),
    ('売値', '売値が 段ごとに ×倍'), ('求むの礼金', '礼金が 段ごとに ×倍'), ('釣りの市場', '釣りの売値が 増える'),
    ('店の席', '一晩に 売れる皿 +1'), ('看板の皿', '皿の値が 段ごとに ×倍'), ('奥義 大商い', '売値が 2 倍'),
    ('見聞', '経験が 段ごとに ×倍'), ('灯りの円', 'ライトの半径が 広がる'), ('空気だまり', '灯標で吸える空気 増'),
    ('宝の勘', '宝の収入が 段ごとに ×倍'), ('深い呼吸', '空気の減りが 少ない'), ('奥義 星図', '灯りと宝が 大きく'),
    ('星の共鳴', '星ものの値が ×倍'), ('記憶の導き', '星の記憶の獲得 増'), ('星の手', '泡の距離が 伸びる'),
    ('結晶の共鳴', '珍しい魚が 出やすい'), ('星の導き', '経験が 段ごとに ×倍'), ('奥義 核の光', '経験と売値が 1.5 倍'),
    ('記憶の記憶', '星の記憶の効きが 増える'), ('無限の商い', '売値が 段ごとに ×倍'), ('自動の網', '留守の釣果が 増える')]
for _i, (_n, _e) in enumerate(SKILLS): plate(f'kn{_i}', _n, 12, 'WH'); plate(f'ke{_i}', _e, 10, 'GY')
for _i, _t in enumerate(['潜水', '釣り', '商い', '探索', '星の感応', '星の記憶']): plate(f'sk_t{_i}', _t, 14, 'LT')
plate('sk_title', 'スキル', 16, 'CR'); plate('sk_pt', '点', 12, 'WH'); plate('sk_dan', '段', 12, 'WH'); plate('sk_ptl', '残りの点', 11, 'GY')
plate('sk_up', '強くする', 13, 'LT'); plate('sk_upx', '点が足りない', 12, 'GY'); plate('sk_max', '上限', 12, 'C1'); plate('sk_lock', '開く条件', 12, 'GY')
plate('sk_root', '根元', 12, 'GY'); plate('sk_mem', '星の記憶', 12, 'GY'); plate('sk_open', 'で開く', 12, 'GY'); plate('sk_rs', '振り直し', 12, 'WH'); plate('sk_rsx', '振り直し', 12, 'GY')
plate('sk_perk', '段の恩恵', 11, 'GY'); plate('sk_on', '解放ずみ', 11, 'C2'); plate('sk_off', 'まだ', 11, 'GY'); plate('sk_sell', '売値', 11, 'GY'); plate('sk_xp', '経験', 11, 'GY')
# ---- 経験の結果（潜水・釣りのあと）・段の連続の上がり・星の記憶
plate('xp_title', '経験', 16, 'CR'); plate('xp_gain', '入った経験', 12, 'GY'); plate('xp_lvup', '段が 上がった!', 14, 'LT'); plate('xp_pts', '点 +', 12, 'C2')
plate('xp_next', '次の段まで', 11, 'GY'); plate('xp_perk', '売値と釣果 ×', 11, 'GY'); plate('xp_skill', 'スキルで 強くしよう', 12, 'LT')
plate('mm_title', '星の記憶', 14, 'C2'); plate('mm_get', '得る星の記憶', 12, 'C2'); plate('mm_hint', '稼ぎの対数で 増える ・ 経験 売値 釣果 +2%', 10, 'GY')
plate('mm_new', '星の記憶を 得た!', 14, 'C2'); plate('mm_sum', '星の記憶', 12, 'GY'); plate('mm_eff', '経験・売値・釣果', 10, 'GY'); plate('mm_now', 'いまの稼ぎで', 10, 'GY')
plate('h_dan', '段', 12, 'WH')
