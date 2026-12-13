import json,glob,os
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','assets','v2'))
def fr(d,n): return sorted(glob.glob(f'{d}/{n}_[0-9].png'))
def sp(name,d,n,ms,origin=None,loop='loop',step=1):
    s={'name':name,'frames':fr(d,n)[::step],'ms':ms*step,'trim':True}
    if origin: s['origin']=origin
    if loop!='loop': s['loop']=loop
    return s
sfx_rate=16000
items=[
 {'out':'spr_main.cds','type':'sprites','builtin':True,'sprites':[
   sp('diver_swim','diver','swim',100,[48,24],step=2),sp('diver_idle','diver','idle',167,[48,24],step=2),sp('fish_aji','props','aji',150,step=2)]},
 {'out':'spr_diver.cds','type':'sprites','sprites':[
   sp('diver_swim','diver','swim',100,[48,24]),sp('diver_idle','diver','idle',167,[48,24]),
   sp('diver_bubble','diver','bubble',100,[48,24]),sp('diver_tired','diver','tired',167,[48,24]),
   sp('diver_ascend','diver','ascend',100,[32,47]),sp('diver_hit','diver','hit',100,[45,29],'once'),
   sp('diver_charge','fx','dv_charge',150,[48,24]),sp('diver_dash','fx','dv_dash',80,[48,24])]},   # ため（手先に泡を付ける）・ダッシュ（tools/make_v3_sprites.py。手先の位置は fx/anchors.json）
 {'out':'spr_fish.cds','type':'sprites','sprites':[sp('fish_aji','props','aji',150),sp('fish_tako','props','tako',150),sp('fish_ika','props','ika',150),sp('fish_star','props','star',150)]+
   [sp(n,'fx',f,150) for n,f in (('f_aji_sur','f_aji_sur'),('f_aji_wrap','f_aji_wrap'),('f_ika_sur','f_ika_sur'),('f_ika_tir','f_ika_tir'),('f_ika_jet','f_ika_jet'),('f_ika_wrap','f_ika_wrap'),
     ('f_tako_wrap','f_tako_wrap'),('f_star_fade','f_star_fade'),('f_star_wrap','f_star_wrap'),('f_tako_hole','f_tako_hole'))]},   # 驚く・疲れる・包まれる・噴射・タコの穴・星ものの消えかけ（新しい潜水）
 {'out':'spr_bub.cds','type':'sprites','sprites':[sp(n,'fx',n,100) for s_ in 'sml' for n in (f'b_shot_{s_}',f'b_pop_{s_}',f'b_wrap_{s_}')]+[sp('ink','fx','ink',100)]},   # 泡の弾・弾ける・包む輪・イカの墨（外の素材。取れないときは円で描く）
 {'out':'spr_props.cds','type':'sprites','sprites':[
   sp('uki','props','uki',150),sp('beacon_off','props','beacon_off',1000,[39,72]),sp('beacon_on','props','beacon_on',150,[39,72]),
   sp('bubble_ring','props','bubble_ring',120),sp('sbub_ring','props','starbubble_ring',120),sp('sbub_core','props','starbubble_core',120),
   sp('holo_sign','props','holo_sign',200),sp('wanted_card','props','wanted_card',1000),
   sp('sushi_aji','props','sushi_aji',1000),sp('sushi_ika','props','sushi_ika',1000),sp('sushi_tako','props','sushi_tako',1000),sp('sushi_star','props','sushi_star',1000)]},
 {'out':'spr_hazard.cds','type':'sprites','sprites':[sp('hz_'+n,'props','hz_'+n,300) for n in ['kelp','debris','crystal','ice','vent','crack','urchin','magnet','duct','depth','core','current1','current2']]},   # tools/make_hazard_sprites.py の出力
 {'out':'bg_wide.cdl','type':'layer','image':'bg/dive_clear_c.png','mode':'opaque','parallax':[0,0],'wrap':[False,False]},   # CoreS3 の視野 320x160 に合わせて切り出し済み
 {'out':'tiles.cdl','type':'tilemap','tileset':'bg/rock_tiles.png','tileSize':[48,48],'map':[[0]],'mode':'key'},   # tools/make_rock_tiles.py の出力（32 枚: 変種 x 16 通りの隣接）
 {'out':'bg_wide_r.cdl','type':'layer','image':'bg/dive_clear_r.png','mode':'opaque','parallax':[0,0],'wrap':[False,False]},   # StopWatch の視野 384x192
]
# 新しい潜水（v3）: 文字の札・数字（本体に入れる）と、地形・背景（外の素材）。tools/make_v3_assets.py が assets/v2/ui・bg を作る
def ui_sprites():
    out=[]
    for f in sorted(glob.glob('ui/l_*.png')):
        n=os.path.basename(f)[:-4]; out.append({'name':n,'frames':[f],'ms':1000,'origin':[0,0]})
    for k in ('w','g','r','big'):
        out.append({'name':'n_'+k,'frames':sorted(glob.glob(f'ui/n_{k}_[0-9][0-9].png')),'ms':1000,'origin':[0,0]})
    for f in sorted(glob.glob('fx/bk_*_0.png')):   # かごの札・チップ・埋まる光（tools/make_v3_sprites.py）。左上が原点・切り詰めない
        n=os.path.basename(f)[:-6]; out.append({'name':n,'frames':fr('fx',n),'ms':1000,'origin':[0,0]})
    return out
_tm=json.load(open('bg/terrain_map.json'))
items+=[
 {'out':'spr_ui.cds','type':'sprites','sprites':ui_sprites()},   # 本体の予備は 100KB まで（test_cdpack）。札が取れないときは 5x7 の英字で描く（dive3_view.h）
 {'out':'bg_sea.cdl','type':'layer','image':'bg/bg_sea.png','mode':'opaque','parallax':[0,0],'wrap':[False,False]},
 {'out':'bg_sea_r.cdl','type':'layer','image':'bg/bg_sea_r.png','mode':'opaque','parallax':[0,0],'wrap':[False,False]},   # StopWatch 用（480 幅）
 {'out':'terrain.cdl','type':'tilemap','tileset':'bg/terrain_tiles.png','tileSize':[_tm['tile'],_tm['tile']],'count':_tm['tiles'],'map':_tm['map'],'mode':'key','parallax':[256/256,256/256],'wrap':[False,False]},
# 潜水の景色（床と天井の飾り・遠景の影。tools/make_dive_deco.py が assets/v2/deco/ を作る）。外の素材（取れないときは飾りなしで動く）
 *[{'out':f'terrain_d{k}.cdl','type':'tilemap','tileset':f'bg/terrain_d{k}.png','tileSize':[_tm['tile'],_tm['tile']],'count':78,'map':[[-1]*_tm['cols'] for _ in range(_tm['rows'])],'mode':'key','parallax':[1,1],'wrap':[False,False]} for k in range(1,9)],   # ダンジョンの壁の帯（D1〜D8）。入口のある海でだけ読む
 {'out':'spr_deco.cds','type':'sprites','sprites':[{'name':n,'frames':fr('deco',n),'ms':m['ms'],'origin':m['origin'],'trim':True} for n,m in json.load(open('deco/deco.json')).items()]},
]
# 潜水以外の画面（題・港・店・工房・海図・図鑑・新しい魚。tools/make_screen_assets.py が assets/v2/scr・bg を作る）。全部外の素材。
# 取れないときは従来の英字の画面へ戻る（src/screens_fw.h）ので、本体の予備には入れない
def scr_sprites():
    out=[]
    for f in sorted(glob.glob('scr/*.png')):
        n=os.path.basename(f)[:-4]; out.append({'name':n,'frames':[f],'ms':1000,'origin':[0,0]})
    return out
items.append({'out':'spr_scr.cds','type':'sprites','mode':'key','sprites':scr_sprites()})
# 題の画面の札だけの小さな束（約 13KB。spr_scr.cds と同じ札の写し・spr_scr はバイト不変）。StopWatch の Wi-Fi の道で、先にこれだけ読んで題を出し、
# spr_scr（2.3MB・約 4 秒）は裏で読む（2026-12-13）。名前は scr_ で始める（潜水の前に releaseScreens が一緒に手放す）
TITLE_PLATES=('tl_day','tl_main','tl_sub','tl_tap','tl_ver')
items.append({'out':'scr_ttl.cds','type':'sprites','mode':'key','sprites':[x for x in scr_sprites() if x['name'] in TITLE_PLATES]})
# 設定の画面（港の「設定」札から開く。音と画質）の札。tools/make_gfx_plates.py が assets/v2/gfx を作る。spr_scr.cds は作り直さない（配り直しを避ける）ため別の束。外の素材（取れないときは港の札が「音」のまま）
def gfx_sprites():
    return [{'name':os.path.basename(f)[:-4],'frames':[f],'ms':1000,'origin':[0,0]} for f in sorted(glob.glob('gfx/*.png'))]
items.append({'out':'spr_gfx.cds','type':'sprites','mode':'key','sprites':gfx_sprites()})
for n in ('title','harbor','shop','gear','chart','journal','newfish','fish','storm'):   # fish・storm は画面の作り直し 2（釣り・嵐）
    items.append({'out':f'scr_{n}.cdl','type':'layer','image':f'bg/scr_{n}.png','mode':'opaque','parallax':[0,0],'wrap':[False,False]})
# 一枚絵の動き・天気・時間帯の小さな絵（35 枚・雲・かもめ・歩く人・旗など。tools/scenefx/make_fx_assets.py が assets/v2/fx/sx_*.png を作る）。
# scr_ で始まる名前にして、潜水へ入るとき releaseScreens が画面の素材と一緒に手放す。左上が原点・切り詰めない（描く位置が参照描画と同じになる）。外の素材（取れないときは小さな絵だけ描かない）
def fx_sprites():
    return [{'name':os.path.basename(f)[:-4],'frames':[f],'ms':1000,'origin':[0,0]} for f in sorted(glob.glob('fx/sx_*.png'))]
items.append({'out':'scr_fx.cds','type':'sprites','mode':'key','sprites':fx_sprites()})
builtin={'basket_in','beacon_chime','bubble_wrap','bubble_miss','warn_near'}
# 音: bgm_* は音楽（ストリーム・曲まるごとループ）。16000Hz: 小さな振動板では 8kHz より上はほぼ聞こえず、StopWatch は Wi-Fi で曲ごとに丸ごと取る（22050Hz より 27% 小さい）。
# jingle_* は一回鳴らしの効果音（sfx）。音楽の枠（1 曲だけ）を使わず、鳴らしている間は曲が下がる（Mixer の priority）。それ以外は効果音。selection.json は素材の選び方の記録で pack に入れない
music_rate=16000
for f in sorted(glob.glob('snd/*.wav')):
    n=os.path.basename(f)[:-4]
    if n.startswith('bgm_'): it={'out':f'{n}.cda','type':'music','wav':f,'rate':music_rate,'stream':True,'loopWhole':True}
    else:
        it={'out':f'sfx_{n}.cda','type':'sfx','wav':f,'rate':sfx_rate}
        if n in builtin: it['builtin']=True
    items.append(it)
json.dump({'packVersion':3,'items':items},open('pack.json','w'),indent=1,ensure_ascii=False)
