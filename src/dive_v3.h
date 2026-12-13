// 新しい潜水（include/chaos/dive3.hpp・src/dive3_view.h）の firmware 側の結線。CoreS3（320x240）と StopWatch（丸い 466x466。dive3_round.h・ボタン A/B）。
// dive_v2.h の後に main.cpp から include する（v2::C の canvas・Store・Mixer・Presenter を使う）。
// 流れ: 港で DIVE → game.start()（scene=Dive）→ enter() → 毎ループ frame()（触り→決まりの更新→描く→転送）→ 結果の画面で触れる → game へ移して finish() → 従来の売上の画面へ。
#pragma once
#include "dive3_view.h"
#include "dive3_round.h"
#include "chaos/dive_result.hpp"
#include <esp_heap_caps.h>
// 隣の区を裏で前もって作る係（Game::startPrep が渡す仕事を走らせる）。core 1・優先度 1（壁の絵・曲を裏で取る係と同じ）。タスクは消さず、1 度だけ作る
namespace nbw {
inline TaskHandle_t task=nullptr;inline bool failed=false;inline void(*fn)(void*)=nullptr;inline void*arg=nullptr;inline uint32_t hiWater=0;
inline void body(void*){for(;;){ulTaskNotifyTake(pdTRUE,portMAX_DELAY);auto f=__atomic_load_n(&fn,__ATOMIC_ACQUIRE);if(f)f(arg);
  const uint32_t hw=uxTaskGetStackHighWaterMark(nullptr);if(!hiWater||hw<hiWater){hiWater=hw;Serial.printf("[nbw] stack free min=%u\n",unsigned(hw));}}}
inline bool run(void(*f)(void*),void*a){
 if(!task&&!failed){const uint32_t ss=40960;   // 20KB では区 5 の境目で残り 356B（0.9.26 実測）。PSRAM なので倍に
 StaticTask_t*tcb=(StaticTask_t*)heap_caps_malloc(sizeof(StaticTask_t),MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);StackType_t*stk=(StackType_t*)heap_caps_malloc(ss,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(tcb&&stk)task=xTaskCreateStaticPinnedToCore(body,"cdnbprep",ss,nullptr,1,stk,tcb,1);
  if(!task){failed=true;if(tcb)heap_caps_free(tcb);if(stk)heap_caps_free(stk);}Serial.printf("[nbw] task=%d\n",task!=nullptr);}
 if(!task)return false;arg=a;__atomic_store_n(&fn,f,__ATOMIC_RELEASE);xTaskNotifyGive(task);return true;}
inline void wait(){vTaskDelay(1);}
}
namespace v3fw {
using namespace engine;
// 効果音（sfx_<名前>.cda）。決まりが ev() で出す名前のうち、素材があるもの。無ければ鳴らさない
// 名前の "." はファイル名で "_"（ジングル "jingle.catch" → sfx_jingle_catch.cda）。新しい音（bubble_pop 以降）の鳴らす時は include/chaos/dive3.hpp の ev()
static const char* const kSfx[]={"bubble_emit","bubble_grow","bubble_wrap","bubble_miss","basket_in","basket_star_leak","beacon_chime","beacon_ignite","beacon_air","fish_bite",
 "starbubble_first","starbubble_resonance","surface_start","surface_break","ui_tap","ui_back","ui_confirm","ui_page","warn_near","warn_limit","uki_rescue","air_zero",
 "bubble_pop","multi_catch","chain_1","chain_2","chain_3","chain_4","chain_5","chain_6","perfect","charge_step","charge_over","dash","wall_bump","squid_ink","octopus_out","fish_release","basket_full","shard_pick","secret_room",
 "jingle.catch","jingle.discovery","jingle.return"};
constexpr int kSfxN=int(sizeof(kSfx)/sizeof(kSfx[0]));
struct S{bool bothKeys=false;dive3::Game*g=nullptr;uint32_t dunSerial=~0u;v3::View*V=nullptr;bool on=false,down=false,done=false,keyA=false,keyB=false,roundCv=false,roundFail=false,bgmOn=false,low=false;uint32_t last=0;float lx=0,ly=0;ClipHandle clip[kSfxN];bool ok[kSfxN]{};uint32_t playedAt[kSfxN]{};int band=0,candBand=0;uint32_t candSince=0;};
static S D;
inline bool roundSpanUse=true;   // 丸い画面の四隅へ書かない（試し: t rspan 0/1）
inline bool roundSendSpan=true;   // 丸い画面の見えない四隅を送らない（試し: t rsend 0/1）
// 画質（2026-12-13 利用者の決定）: プリセット 3 種とカスタム。gfxLevel 0=高・1=中・2=軽・3=カスタム（gfxCustom の項目）。
// 項目（ビット）: 下の 5 ビットは省く見た目（v3::View::Lite）・GfxHalf は世界を 233 で描いて 2 倍（StopWatch だけ。CoreS3 は効かない）。
// プリセット: 高＝何も省かない等倍・中＝半分の細かさ・軽＝半分＋光の筋・水の色・遠景を省く（CoreS3 では細かさの項目が無いので、中＝高）。
// NVS chaosdiving の gfx（プリセット）と gfxc（カスタムの項目）。機器ごとの設定なのでセーブの同期から外す（app.json の save.exclude）。潜水の始め（enter）に効く
constexpr uint8_t GfxHalf=0x20;
inline uint8_t gfxLevel=1,gfxCustom=GfxHalf;
inline uint8_t gfxPreset(int k){return k==0?0:k==1?GfxHalf:uint8_t(GfxHalf|v3::View::LiteShafts|v3::View::LiteWash|v3::View::LiteFar);}
inline uint8_t gfxOpts(){return gfxLevel<=2?gfxPreset(gfxLevel):gfxCustom;}
inline bool gfxCompose=true;   // 中・軽の送り方: HUD の升だけを丸い面へ広げ、ほかは送るときに半分の面から作る（試し: t gfxsend 0/1。0 は世界を丸い面へ全部広げる）
// 半分の面（233x233・PSRAM 約 106KB）と HUD の升の印を 2 組。core 0 が 1 組を読んで送る間に、core 1 がもう 1 組へ次のコマを描く。中・軽の潜水の間だけ持つ
struct ComposeCtx{const uint16_t*H=nullptr;const v3::HudMask*M=nullptr;bool c3=false,smooth=false;};
inline bool gfxC3=true;   // 中・軽の世界の描き方: true=CoreS3 相当（311 で描いて 1.5 倍・2026-12-13 利用者の決定）、false=1 画素おきに 233（見える範囲は高と同じ。試し: t gfxc3 0/1）
struct HalfSet{uint16_t*buf[2]{};v3::HudMask*mask[2]{};ComposeCtx ctx[2];int cur=0;bool compose=false,c3=false;};
inline HalfSet HS;
inline void composeCb(void*c,const uint16_t*F,uint16_t*out,int y,int x0,int x1){const auto*k=static_cast<const ComposeCtx*>(c);v3::composeRow(out,y,x0,x1,F,k->H,*k->M,k->c3,k->smooth);}
inline bool halfOn(){return board::round&&D.roundCv&&HS.buf[0];}
inline void freeHalf(){
 if(!HS.buf[0]&&!HS.buf[1]&&!HS.mask[0]&&!HS.mask[1])return;
 v2::C.pres.settle();   // core 0 が読んでいる最中に手放さない
 for(int i=0;i<2;i++){if(HS.buf[i])heap_caps_free(HS.buf[i]);if(HS.mask[i])heap_caps_free(HS.mask[i]);HS.buf[i]=nullptr;HS.mask[i]=nullptr;}
 HS.compose=false;HS.cur=0;v2::C.pres.sendBuffersFree();
}
// 今の画質を潜水へ当てる（enter・試しの t gfx）。作業場が取れなければ、その潜水は高で遊ぶ
inline void applyGfx(){
 if(!D.g||!D.V)return;
 const uint8_t o=gfxOpts();D.V->lite=uint8_t(o&0x1F);
 if(!board::round)return;
 const bool want=((o&GfxHalf)||(gfxLevel==0&&gfxC3))&&D.roundCv;   // 高も CoreS3 相当（なめらかに 1.5 倍・2026-12-13 利用者）
 v3::c3Smooth=gfxLevel==0&&gfxC3;
 freeHalf();
 if(want){bool ok=true;
  for(int i=0;i<2&&ok;i++){HS.buf[i]=(uint16_t*)heap_caps_malloc(gfxC3?size_t(v3::CW)*v3::CW*2:size_t(v3::HW)*v3::HW*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);HS.mask[i]=(v3::HudMask*)heap_caps_malloc(sizeof(v3::HudMask),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);ok=HS.buf[i]&&HS.mask[i];}
  if(!ok){freeHalf();Serial.println("[dive3] half canvas failed -> gfx high");}
  else{HS.c3=gfxC3;HS.compose=gfxCompose&&v2::C.pres.asyncSend&&v2::C.pres.startAsync()&&v2::C.pres.composeReady();}}
 D.g->setView(halfOn()&&HS.c3?dive3::VIEW_ROUND_C3:dive3::VIEW_ROUND);   // 中・軽は CoreS3 相当の見える範囲（2026-12-13 利用者）。高と 1 画素おきの形は 466 の画面
}
inline bool wanted(){return v2::active()&&!D.roundFail;}   // 丸い画面の面が取れなかったときは、その潜水だけ従来の絵で遊ぶ
inline bool active(){return D.on;}
// 丸い画面: 面を 466x466（PSRAM）に取り直す。leave で従来の面（384x342）へ戻す
inline bool roundBegin(bool flip=false){   // flip: 潜水だけ（2 枚の面を交互に描く。港・タイトルの画面は canvas へ描くので Dbuf のまま）
 auto&C=v2::C;C.pres.settle();C.canvas.deleteSprite();C.canvas.setColorDepth(16);C.canvas.setPsram(true);
 if(!C.canvas.createSprite(v3::RW,v3::RH))return false;C.canvasInternal=false;
 C.pres.attach(C.canvas,v3::RW,v3::RH,(M5.Display.width()-v3::RW)/2,(M5.Display.height()-v3::RH)/2);
 C.pres.asyncSend=flip;C.pres.sendSpan=flip&&roundSendSpan?v3::roundSpan():nullptr; if(!(flip&&C.pres.setMode(edev::PresentMode::Flip))&&!C.pres.setMode(edev::PresentMode::Dbuf))C.pres.setMode(edev::PresentMode::Full);   // Flip: 2 枚の面を交互に描いて送る（写しなし）。取れなければ Dbuf: 描き終えた面を転送用の写しへ移して DMA。次のコマを描く間に転送が進む（perf の present で実機の最良を確かめる）
 D.roundCv=true;return true;
}
inline void roundEnd(){
 v2::C.pres.settle();v2::C.pres.sendSpan=nullptr;
 if(D.roundCv){D.roundCv=false;v2::makeCanvas(false);if(!v2::C.pres.setMode(edev::PresentMode::DbufDiff))v2::C.pres.setMode(edev::PresentMode::Full);}
}
inline void leave(){freeHalf();if(D.g){delete D.g;D.g=nullptr;}D.on=false;D.bgmOn=D.low=false;D.down=false;D.keyA=D.keyB=false;D.roundFail=false;roundEnd();v3::releaseArcCaches();v2::abandonFetch(v2::TF);}   // 壁の絵を裏で取る入れ物も手放す（港の札の空きを作る）
inline void enter(const chaos::Game&gm){
 auto&C=v2::C;C.pres.settle();leave();
 if(board::round){   // StopWatch: 素材は Wi-Fi で取る（数 MB・数秒）ので、取る前に読み込みの表示を出す。決まりは 346x346 の画面を見る
  M5.Display.fillScreen(0);M5.Display.setTextColor(0xFFFF,0);M5.Display.setTextDatum(middle_center);M5.Display.drawString("LOADING...",M5.Display.width()/2,M5.Display.height()/2);
  if(!roundBegin(true)){roundEnd();D.roundFail=true;Serial.println("[dive3] round canvas failed -> v2");return;}
 }
 if(!D.V)D.V=new v3::View();v3::Art&A=D.V->art;
 // 読む順: 無いと遊べない物（地形・潜水士・魚・UI・海の背景）を先に、空きの下限を下げて読む。飾り（spr_deco 1.6MB）などは後で、足りなければ無しで動く
 {const size_t keep=C.store.keepFreeAll;C.store.keepFreeAll=size_t(64)*1024;
  A.terrain=C.store.layer("terrain.cdl");A.diver=C.store.sprites("spr_diver.cds");A.ui=C.store.sprites("spr_ui.cds");A.fish=C.store.sprites("spr_fish.cds");A.main=C.store.sprites("spr_main.cds");
  A.sea=C.store.layer(board::round?"bg_sea_r.cdl":"bg_sea.cdl");C.store.keepFreeAll=keep;}
 A.props=C.store.sprites("spr_props.cds");A.fx=C.store.sprites("spr_bub.cds");A.deco=nullptr;   // 飾りは効果音の後（下）
 for(int k=0;k<dive3::DUN_BANDS;k++)A.dunT[k]=nullptr;D.dunSerial=~0u;   // ダンジョンの壁の絵は syncDunTiles が区ごとに読む（いまの区と隣の区に入口があるもの・入っているもの。PSRAM の予算）
 A.bind();   // View::init は drawScene が新しい Game の海底で呼ぶ（ここで呼ぶと前の潜水の解放済みの海底を world が指している）
 uint32_t seed=uint32_t(millis())^uint32_t(gm.permanent.serial*2654435761u)^uint32_t(gm.permanent.epoch*40503u);
 // 海底は海のシード（campaign.seed と epoch）から作る。同じ海（同じ epoch）の 7 日間は同じ海底で、7 日目の帰港か死で epoch が進むと変わる。魚の置き場所は日ごとに変わる。seed（時刻）は動きの乱数だけ
 // 海は 12 区が横につながる。出発の区は港（0）か、灯した星灯標（区 3・6・9）。潜水の中で区の出入りに合わせて、いまの区と隣の区だけを作る
 const dive3::SeaSpec sea{chaos::seaSeedOf(gm.permanent),chaos::startZone(gm.permanent),chaos::litZones(gm.permanent),uint16_t(gm.permanent.dunLooted),gm.permanent.costumeWorn};
 {const auto td=chaos::tide(gm.permanent);const dive3::Wx wx=gm.permanent.day==7?dive3::Wx::Storm:td==chaos::Tide::Clear?dive3::Wx::Clear:td==chaos::Tide::Haze?dive3::Wx::Haze:dive3::Wx::Rain;   // 天気（潮と日から。一枚絵と同じ決まり）
  const dive3::Effects fx=gm.diveEffects();   // 装備の効果（rig.hpp。外からの補正はここで足す）
  D.g=new dive3::Game(seed?seed:1,fx.cap+2,nullptr,int(gm.permanent.day),1.f,1.f,nullptr,wx,&fx,&sea);}if(board::round)D.g->setView(dive3::VIEW_ROUND);applyGfx();D.g->prepRun=nbw::run;D.g->prepWait=nbw::wait;D.g->start();   // かごは道具の「かご」の段階で広がる（6/8/10 + 2）
 // 効果音は潜水の本体（Game）を作った後に読む（PSRAM が足りなければ読まずに鳴らさない。store の keepFreeSfx）
 for(int i=0;i<kSfxN;i++){char p[48];snprintf(p,sizeof p,"sfx_%s",kSfx[i]);for(char*q=p;*q;q++)if(*q=='.')*q='_';strncat(p,".cda",sizeof p-strlen(p)-1);   /* 拡張子の "." は残す（前は sfx_jingle_return_cda を探して失敗していた） */D.ok[i]=C.store.clip(p,D.clip[i]);D.playedAt[i]=0;}
 // 飾り（spr_deco 1.6MB）は最後に、曲の分（約 1MB）を残せるときだけ読む。足りなければ飾りなしで動く（StopWatch の ELF: 効果音と曲を先に）
 {const size_t keep=C.store.keepFreeAll;C.store.keepFreeAll=size_t(1024)*1024;A.deco=C.store.sprites("spr_deco.cds");C.store.keepFreeAll=keep;if(A.deco)A.bind();}
 D.last=millis();D.on=true;D.down=false;D.done=false;C.inDive=true;D.bgmOn=false;D.low=false;D.band=D.candBand=D.g->bandNow();D.candSince=D.last;
 if(auto*b=(uint16_t*)C.canvas.getBuffer()){int w=board::round?v3::RW:v2::cw,h=board::round?v3::RH:v2::ch;Surface s(b,w,h,true);fillRect(s,s.bounds(),0);}
 C.pres.invalidate();
 Serial.printf("[dive3] enter cap=%d terrain=%d sea=%d diver=%d ui=%d heap=%lu psram=%lu\n",D.g->cap,A.terrain!=nullptr,A.sea!=nullptr,A.diver!=nullptr,A.ui!=nullptr,(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getFreePsram());
}
// 潜水の素材を手放す（潜水から出て画面へ戻るとき・予算 6MB のため）。持ち手（絵の参照 Art・従来の潜水の組）を先に忘れてから Store へ返す。
// 効果音（D.clip）は手放さない（小さく、Mixer が鳴らしている最中かもしれない）。spr_ui は画面と共通なので残る
inline void unload(){
 leave();if(D.V){delete D.V;D.V=nullptr;}   // Art ごと捨てる（次の enter が作り直す）
 v2::forgetLegacy();
 residency::releaseDive(v2::C.store);
 // 潜水の効果音も手放す（画面の素材の PSRAM を空ける。ELF は PSRAM が約 1MB 少ない）。鳴っている物だけ残し、次の enter が読み直す
 for(int i=0;i<kSfxN;i++){if(!D.ok[i])continue;char p[48];snprintf(p,sizeof p,"sfx_%s",kSfx[i]);for(char*q=p;*q;q++)if(*q=='.')*q='_';strncat(p,".cda",sizeof p-strlen(p)-1);
  const auto*bp=v2::C.store.blocksOf(p);if(bp&&v2::C.mixer.uses(bp))continue;v2::C.store.release(p);D.ok[i]=false;}
}
// 触り（画面の座標へ）。押した・動いた・離した を決まりへ渡す。押した同じループで波紋が出る
inline void pollTouch(){
 auto d=M5.Touch.getDetail();int tdx,tdy;board::touchPt(d,tdx,tdy);   // タッチの補正をかけた座標
 // 画面の座標（決まりの画面）へ。丸い画面は 466 の画素のまま（1 倍）。指の最初の置き場は円の内側（半径 217）だけ
 float fx,fy;bool inside;
 if(board::round){float px_=float(tdx-(M5.Display.width()-v3::RW)/2),py_=float(tdy-(M5.Display.height()-v3::RH)/2);fx=px_;fy=py_;
  float dx=px_-v3::RC,dy=py_-v3::RC;inside=dx*dx+dy*dy<=217.f*217.f;
  if(halfOn()&&HS.c3){fx/=1.5f;fy/=1.5f;}}   // CoreS3 相当: 決まりの画面は 311（丸い面の 2/3）
 else{int x=tdx-board::ox(),y=tdy-board::oy();fx=float(x);fy=float(y);inside=x>=0&&x<dive3::SW&&y>=0&&y<dive3::SH;}
 const float VW=float(D.g->vs.w),VH=float(D.g->vs.h);
 if(d.wasPressed()){if(inside){D.down=true;D.lx=fx;D.ly=fy;D.g->down(D.lx,D.ly);}}
 else if(D.down&&d.isPressed()){if(inside||board::round){D.lx=dive3::clampf(fx,0,VW);D.ly=dive3::clampf(fy,0,VH);}D.g->move(D.lx,D.ly);}
 if(D.down&&!d.isPressed()&&!d.wasPressed()){D.g->up(D.lx,D.ly);D.down=false;}
 if(board::round){   // 実機のボタン（A 黄・B 青）。押した・離した の変わり目だけ決まりへ
  bool a=M5.BtnA.isPressed(),b=M5.BtnB.isPressed();
  // 2 つ同時（設定を開く長押し）: 遊びのキーを取り消し、両方を離すまで遊びへ渡さない（B の長押しの浮上が始まらない）
  if(a&&b){if(!D.bothKeys){D.bothKeys=true;D.g->keyCancel();}D.keyA=a;D.keyB=b;return;}
  if(D.bothKeys){if(!a&&!b)D.bothKeys=false;D.keyA=a;D.keyB=b;return;}
  if(a&&!D.keyA)D.g->keyDown(false);if(!a&&D.keyA)D.g->keyUp(false);
  if(b&&!D.keyB)D.g->keyDown(true);if(!b&&D.keyB)D.g->keyUp(true);
  D.keyA=a;D.keyB=b;
 }
}
// 効果音。声は 6 本（Mixer::kSfx）。連打で濁らないよう、同じ音は 70ms 以内に重ねない（連鎖の chain_N とジングルは別の名前・長い音なので別）。
// 声が 5 本以上埋まっているときは、小さい音（gain 0.5 未満）は鳴らさない。警告（warn_*）とジングルは priority 1＝鳴る間は曲が下がり、先に声を奪われない
inline void playEvents(uint32_t now){
 bool snd=soundMode&&speakerOK;
 for(auto&e:D.g->events){
  if(e.t==dive3::Ev::Restart){D.done=true;continue;}
  if(e.t==dive3::Ev::Bgm){D.bgmOn=e.on;continue;}
  if(e.t==dive3::Ev::Low){D.low=e.on;continue;}
  if(e.t!=dive3::Ev::Sfx||!snd)continue;
  for(int i=0;i<kSfxN;i++)if(D.ok[i]&&!std::strcmp(kSfx[i],e.n)){
   float gain=std::min(1.f,e.v);bool loud=!std::strncmp(kSfx[i],"warn_",5)||!std::strncmp(kSfx[i],"jingle.",7);
   if(!loud&&now-D.playedAt[i]<70)break;
   if(!loud&&gain<.5f&&v2::C.mixer.activeSfx()>=5)break;
   D.playedAt[i]=now;v2::C.mixer.playSfx(D.clip[i].info,D.clip[i].blocks,gain,loud?1:0);break;
  }
 }
 D.g->events.clear();
}
// 潜水の音楽の名前。空気が少ないとき（決まりの Ev::Low＝prototype の setLow と同じ「帰りの空気が足りない」判定）は低空気の曲へ差し替える（Mixer は曲を 2 本重ねられないのでクロスフェード）。
// 帯（dive3::bgmBand）は境で行き来しても曲が揺れないよう、1.5 秒そこに居てから替える。結果へ上がった後（Ev::Bgm false）は nullptr＝曲を止める（ジングルだけ）
inline const char* bgm(uint32_t now){
 if(!D.on||!D.g||!D.bgmOn)return nullptr;
 static const char* const N[4]={"bgm_shallows","bgm_reef","bgm_deep","bgm_starship"};
 int b=D.g->bandNow();
 if(b!=D.candBand){D.candBand=b;D.candSince=now;}else if(b!=D.band&&now-D.candSince>=1500)D.band=b;
 return D.low?"bgm_lowair_layer":N[D.band];
}
inline void finishInto(chaos::Game&gm){chaos::finishDive3(gm,*D.g);}   // 結果の移し方は include/chaos/dive_result.hpp（host の試験と同じ道）
// 1 ループ分。戻りは「潜水が終わり、game を Result へ進めた」とき true
// ダンジョンの壁の絵（terrain_dN.cdl・1 つ約 360KB）を、要る物だけ持つ: いまの区・隣の区に入口があるダンジョンと、入っているダンジョン。区が替わったら見直す
inline void syncDunTiles(){
 if(!D.g||!D.V)return;dive3::Game&G=*D.g;auto&C=v2::C;auto&T=v2::TF;
 static uint32_t retryAt=0;const uint32_t nowMs=millis();   // 取れなかった壁（予算・空きが足りない）は 1 秒ごとに取り直す（区が替わったときだけ見ると、曲を取り終えて空いても取らない）
 if(uint32_t(G.zoneSerial)==D.dunSerial&&!T.st&&!(retryAt&&int32_t(nowMs-retryAt)>=0))return;D.dunSerial=uint32_t(G.zoneSerial);retryAt=0;
 bool need[dive3::DUN_BANDS]{};if(G.dun>=0&&G.dun<dive3::DUN_BANDS)need[G.dun]=true;
 if(G.dun<0){const dive3::Seabed*zs[2]={&G.sb,G.nbOn?&G.nb:nullptr};for(const dive3::Seabed*z:zs){if(!z)continue;for(auto&it:z->items)if(it.kind==dive3::ObjKind::Entrance&&it.tag>0&&it.tag<=dive3::DUN_BANDS)need[it.tag-1]=true;}}
 v3::Art&A=D.V->art;char fn[dive3::DUN_BANDS][24];for(int k=0;k<dive3::DUN_BANDS;k++)snprintf(fn[k],sizeof fn[k],"terrain_d%d.cdl",k+1);
 // 裏で取り終えた物: 要るなら登録して使う。要らなくなっていれば手放す（2026-12-14: 入口のある区が隣に来たとき、1 コマの中で 360KB を読んで CoreS3 320ms・StopWatch 482ms と音の途切れが出ていた）
 if(T.st>=2){__asm__ __volatile__("memw":::"memory");int k=-1;for(int q=0;q<dive3::DUN_BANDS;q++)if(!std::strcmp(T.path,fn[q]))k=q;
  if(T.st==2&&k>=0&&need[k]&&!A.dunT[k]&&C.store.adopt(T.path,engine::Kind::Layer,T.buf,T.n)){A.dunT[k]=C.store.layer(fn[k]);Serial.printf("[dun] %s %luB %lums（裏）\n",T.path,(unsigned long)T.n,(unsigned long)T.ms);}
  else if(T.st==3||!(k>=0&&need[k]&&!A.dunT[k]))C.store.releaseRaw(T.buf);   // adopt の失敗は adopt が手放す
  T.buf=nullptr;T.st=0;}
 for(int k=0;k<dive3::DUN_BANDS;k++)if(!need[k]&&A.dunT[k]){A.dunT[k]=nullptr;C.store.release(fn[k]);}
 for(int k=0;k<dive3::DUN_BANDS;k++){if(!need[k]||A.dunT[k])continue;
  if(k==G.dun){   // 入っているダンジョンの壁は今要る: 裏で取っていれば待って使い、無ければその場で読む（空きの下限を下げて）
   if(T.st==1&&!std::strcmp(T.path,fn[k])){while(T.st==1)vTaskDelay(pdMS_TO_TICKS(2));D.dunSerial=~0u;syncDunTiles();return;}
   v2::abandonFetch(T);const size_t keep=C.store.keepFreeAll;C.store.keepFreeAll=size_t(64)*1024;A.dunT[k]=C.store.layer(fn[k]);C.store.keepFreeAll=keep;continue;}
  if(C.store.holds(fn[k])){A.dunT[k]=C.store.layer(fn[k]);continue;}   // もう持っている（前の潜水から残っている）: 読まずに使う
  if(T.st)continue;   // 1 つずつ裏で取る（取り終えたら次のコマで続き）
  {const size_t keep=C.store.keepFreeAll;C.store.keepFreeAll=size_t(64)*1024;v2::beginFetch(T,"cddun",fn[k],engine::Kind::Layer);C.store.keepFreeAll=keep;}}   // 入口の先の壁は裏でだけ取る（残す空きは、入ったときにその場で読むのと同じ 64KB。256KB では StopWatch が 2KB、128KB では CoreS3 が足りず取れなかった）。
   // 取れないとき（予算・空きが足りない）は 1 秒ごとに取り直し、入ったときに要ればその場で読む（その場で読むと 1 コマ 320〜480ms 止まる）
 if(T.st)D.dunSerial=~0u;   // 取っている間は毎コマ見る
 else for(int k=0;k<dive3::DUN_BANDS;k++)if(need[k]&&!A.dunT[k]){retryAt=nowMs+1000u;if(!retryAt)retryAt=1;break;}
}
// ---- core 0 で帯を描くタスク（2026-12-12）。core 1 が beginDiveFrame の後に帯を渡し（タスク通知）、描き終えたら知らせ返す。
// 描く間は V・G を誰も書かない。描き手ごとに別の BandCtx（core 0 は W.bc）。SD・画面には触らない（描く関数は触らないと点検済み）
// 1 コマに 1 回、core 0 の担当の帯（奇数の帯）をまとめて渡す。1 本描くたびに done の印を立てる（core 1 が見て、送り出しが空いていれば送る）
struct DrawWorker{TaskHandle_t task=nullptr,main=nullptr;v3::BandCtx*bc=nullptr;uint16_t*buf=nullptr;int n=0;bool failed=false;volatile uint8_t done[32]{};volatile int next=0;volatile bool finished=false;portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;uint64_t workUs=0,waitUs=0;uint32_t jobs=0,c1jobs=0;};
static DrawWorker DW;
// 1 コマの時間の流れ（t tl）。core 1 の時刻: 入口・計算の後・区切りを閉じた後・各帯の描き終わり（core 0）・各帯の送り始め・出口。合計して平均を出す
struct TlStat{uint64_t upd=0,settle=0,done[32]{},push[32]{},end=0,iv=0;uint32_t n=0,last=0;int nb=0;};
inline TlStat TL;
inline uint32_t tlDone[32];
// 次に描く帯を早い者勝ちで取る（2 コアの短い錠）。無ければ -1
inline int bandY(int k,int n,int H){   // 帯 k の上端（k=n は H）。最初の帯だけ bandHead 行（送り始めを早める）・最後の帯だけ bandTail 行（送りの尻を短くする）。間は等分
 if(k<=0)return 0;if(k>=n)return H;const int h=v2::C.bandHead,t=v2::C.bandTail;
 const int a=(h>0&&n>=3)?1:0,b=(t>0&&n>=2+a)?1:0;const int y0=a?std::min(h,H/2):0,y1=b?H-std::min(t,H/2):H;
 if(a&&k==1)return y0;const int m=n-a-b;return y0+(y1-y0)*(k-a)/m;}
inline int takeBand(){int k;portENTER_CRITICAL(&DW.mux);k=DW.next<DW.n?DW.next++:-1;portEXIT_CRITICAL(&DW.mux);return k;}
inline void drawWorkerBody(void*){
 for(;;){ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
  const int n=DW.n,H=v2::ch;
  for(int k;(k=takeBand())>=0;){uint32_t t0=micros();const int y0=bandY(k,n,H),y1=bandY(k+1,n,H);
   {Surface b(DW.buf+size_t(y0)*v2::cw,v2::cw,H,true);v3::drawDiveBand(b,*D.V,*D.g,y0,y1,*DW.bc);}
   tlDone[k]=micros();DW.workUs+=micros()-t0;++DW.jobs;__asm__ __volatile__("memw":::"memory");DW.done[k]=1;}   // 画素を書き終えてから印（memw で書き込みの順を揃える。OS は __atomic_* を見せていない）
  __asm__ __volatile__("memw":::"memory");DW.finished=true;xTaskNotifyGive(DW.main);}
}
inline bool startDrawWorker(){
 if(DW.task)return true;if(DW.failed)return false;
 DW.main=xTaskGetCurrentTaskHandle();DW.bc=new(std::nothrow) v3::BandCtx();
 // スタックは PSRAM（内蔵 RAM は空きが細切れで 12KB の塊が取れない・2026-12-12 実測）。
 // タスクの管理の部分（StaticTask_t・約 350 バイト）は内蔵 RAM から取る。ELF のアプリは static の変数も PSRAM に載り、FreeRTOS が assert で止める（xPortCheckValidTCBMem）
 static StaticTask_t*tcb=nullptr;static StackType_t*stk=nullptr;
 if(!tcb)tcb=(StaticTask_t*)heap_caps_malloc(sizeof(StaticTask_t),MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
 if(!stk)stk=(StackType_t*)heap_caps_malloc(v2::C.drawStack,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 if(DW.bc&&tcb&&stk)DW.task=xTaskCreateStaticPinnedToCore(drawWorkerBody,"cddraw",v2::C.drawStack,nullptr,3,stk,tcb,0);
 if(!DW.task){DW.failed=true;delete DW.bc;DW.bc=nullptr;}
 Serial.printf("[engine] draw worker core0=%d stack=%u\n",DW.task!=nullptr,unsigned(v2::C.drawStack));return DW.task!=nullptr;
}
inline void printTl(){const double n=TL.n?TL.n:1;Serial.printf("T TL n=%u iv=%.0f upd=%.0f settle=%.0f end=%.0f\n",unsigned(TL.n),TL.iv/n,TL.upd/n,TL.settle/n,TL.end/n);
 for(int k=0;k<TL.nb;k++)Serial.printf("T TL band%d done=%.0f push=%.0f\n",k,TL.done[k]/n,TL.push[k]/n);TL=TlStat{};}
inline bool frame(uint32_t now,chaos::Game&gm){
 if(!D.on||!D.g)return false;
 pollTouch();
 if(now-D.last<uint32_t(v2::kFrameMs))return false;
 auto&C=v2::C;float dt=std::min(.05f,float(now-D.last)/1000.f);D.last=now;
 const uint32_t tf0=micros();if(TL.last)TL.iv+=tf0-TL.last;TL.last=tf0;
 uint32_t tq0=micros();{int n=std::max(1,int(std::ceil(dt*60.f)));for(int i=0;i<n;i++)D.g->update(dt/n);}uint32_t tq1=micros();syncDunTiles();
 playEvents(now);uint32_t tq2=micros();if(auto*pf=C.pres.perf){pf->stats[chaos::Simulation].add(tq1-tq0);pf->stats[chaos::Stream].add(tq2-tq1);}
 if(D.done){finishInto(gm);leave();return true;}
 {uint32_t ts=micros();if(!C.pres.overlaps()||(C.bands>1&&!D.roundCv))C.pres.settle();if(C.bands>1&&C.canvasInternal)C.store.pump(6);if(auto*pf=C.pres.perf)pf->stats[chaos::Compose].add(micros()-ts);TL.upd+=tq1-tf0;TL.settle+=micros()-tf0;}   // 帯の形はコマの始めに送り出しの区切りを閉じる（開いたまま SD を読むと、次の pushImageDMA が DMA でなく送り終わるまで待つ形になる・2026-12-12 実測）
 auto*buf=D.roundCv?C.pres.drawBuffer():(uint16_t*)C.canvas.getBuffer();if(!buf)return false;   // 丸い画面は Flip の送っていない方の面へ描く
 v2::audioUnlock();   // 描く・送る間は core 0 が音を混ぜる（dive_v2.h の音の錠）
 if(board::round){Surface out(buf,v3::RW,v3::RH,true);if(roundSpanUse)out.span=v3::roundSpan();
  if(halfOn()){const int c=HS.cur;Surface h=HS.c3?v3::c3Surface(HS.buf[c],true,roundSpanUse):v3::subSurface(HS.buf[c],true,roundSpanUse);
   if(HS.compose){v3::drawDiveRound(out,*D.V,*D.g,&h,HS.mask[c]);HS.ctx[c]={HS.buf[c],HS.mask[c],HS.c3,HS.c3&&v3::c3Smooth};C.pres.setCompose(composeCb,&HS.ctx[c]);}   // 送りが HUD の升以外を半分の面から作る
   else v3::drawDiveRound(out,*D.V,*D.g,&h);
   HS.cur^=1;}
  else v3::drawDiveRound(out,*D.V,*D.g);C.pres.push();v2::audioLock();return false;}
 if(C.bands>1&&C.canvasInternal&&C.dual&&startDrawWorker()){   // 2 つのコアで帯を描き分ける: 両方のコアが次の帯を早い者勝ちで取る（takeBand）。画面への命令は core 1 だけ
  // core 1 は自分の帯を 1 本描くたびに、送り出しが空いていれば、できている帯を上から順に送る（空いていなければ待たずに描き進める）。描き終えたら残りを順に送る
  v3::beginDiveFrame(*D.V,*D.g,v2::cw,v2::ch);const int n=std::min(32,(C.bands+1)&~1),H=v2::ch;auto&W=DW;
  W.buf=buf;W.n=n;for(int k=0;k<n;k++)W.done[k]=0;W.next=0;W.finished=false;__asm__ __volatile__("memw":::"memory");xTaskNotifyGive(W.task);
  int next=0;
  auto ready=[&](int k){if(!W.done[k])return false;__asm__ __volatile__("memw":::"memory");return true;};
  auto pushReady=[&](bool block){while(next<n&&ready(next)&&(block||!M5.Display.dmaBusy())){const int y0=bandY(next,n,H),y1=bandY(next+1,n,H);TL.push[next]+=micros()-tf0;C.pres.bandPush(buf+size_t(y0)*v2::cw,y0,y1-y0);++next;}};
  if(C.dual==2){while(next<n){if(ready(next))pushReady(true);else taskYIELD();}}   // dual 2（既定）: core 1 は描かない。core 0 で描く方が速い（core 1 は割り込み・他のタスクを抱え、両方で描くと PSRAM を取り合う。2026-12-12 実測）
  for(int k;C.dual!=2&&(k=takeBand())>=0;){const int y0=bandY(k,n,H),y1=bandY(k+1,n,H);   // core 1 も次の帯を取って描く。描くたびに、送り出しが空いていればできた帯を送る
   {Surface b(buf+size_t(y0)*v2::cw,v2::cw,H,true);v3::drawDiveBand(b,*D.V,*D.g,y0,y1,D.V->bc0);}
   W.done[k]=1;++W.c1jobs;pushReady(false);}
  uint32_t tw=micros();
  while(next<n){if(ready(next))pushReady(true);else taskYIELD();}   // 残りは core 0 の帯を待ちながら順に送る
  while(!W.finished)ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(5));__asm__ __volatile__("memw":::"memory");W.waitUs+=micros()-tw;   // 描き終わりは印で確かめる（ほかの通知で早く起きても進まない）     // core 0 の 1 コマの終わり（全部描いた後に必ず来る）
  for(int k=0;k<n;k++)TL.done[k]+=tlDone[k]-tf0;TL.end+=micros()-tf0;++TL.n;TL.nb=n;
  if(v3::d3clock){v3::mergeProf(D.V->bc0);v3::mergeProf(*W.bc);}
  v2::audioLock();return false;
 }
 if(C.bands>1&&C.canvasInternal){   // 帯ごとに描いて、描けた帯から DMA で送る（送る間に次の帯を描く。docs: perf-checklist の 9 章）
  v3::beginDiveFrame(*D.V,*D.g,v2::cw,v2::ch);const int n=C.bands,H=v2::ch;
  const int tail=(C.bandTail>0&&n>1)?C.bandTail:0,body=H-tail,nb=tail?n-1:n;
  for(int k=0;k<n;k++){const int y0=k<nb?body*k/nb:body,y1=k<nb?body*(k+1)/nb:H;Surface b(buf+size_t(y0)*v2::cw,v2::cw,H,true);v3::drawDiveBand(b,*D.V,*D.g,y0,y1);C.pres.bandPush(buf+size_t(y0)*v2::cw,y0,y1-y0);}
  v2::audioLock();return false;
 }
 Surface full(buf,v2::cw,v2::ch,true);v3::drawDive(full,*D.V,*D.g);
 C.pres.push();v2::audioLock();return false;
}
}
#include "screens_fw.h"
