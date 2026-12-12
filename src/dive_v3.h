// 新しい潜水（include/chaos/dive3.hpp・src/dive3_view.h）の firmware 側の結線。CoreS3（320x240）と StopWatch（丸い 466x466。dive3_round.h・ボタン A/B）。
// dive_v2.h の後に main.cpp から include する（v2::C の canvas・Store・Mixer・Presenter を使う）。
// 流れ: 港で DIVE → game.start()（scene=Dive）→ enter() → 毎ループ frame()（触り→決まりの更新→描く→転送）→ 結果の画面で触れる → game へ移して finish() → 従来の売上の画面へ。
#pragma once
#include "dive3_view.h"
#include "dive3_round.h"
#include <esp_heap_caps.h>
namespace v3fw {
using namespace engine;
// 効果音（sfx_<名前>.cda）。決まりが ev() で出す名前のうち、素材があるもの。無ければ鳴らさない
// 名前の "." はファイル名で "_"（ジングル "jingle.catch" → sfx_jingle_catch.cda）。新しい音（bubble_pop 以降）の鳴らす時は include/chaos/dive3.hpp の ev()
static const char* const kSfx[]={"bubble_emit","bubble_grow","bubble_wrap","bubble_miss","basket_in","basket_star_leak","beacon_chime","beacon_ignite","beacon_air","fish_bite",
 "starbubble_first","starbubble_resonance","surface_start","surface_break","ui_tap","ui_back","ui_confirm","ui_page","warn_near","warn_limit","uki_rescue","air_zero",
 "bubble_pop","multi_catch","chain_1","chain_2","chain_3","chain_4","chain_5","chain_6","perfect","charge_step","charge_over","dash","wall_bump","squid_ink","octopus_out","fish_release","basket_full","shard_pick","secret_room",
 "jingle.catch","jingle.discovery","jingle.return"};
constexpr int kSfxN=int(sizeof(kSfx)/sizeof(kSfx[0]));
struct S{dive3::Game*g=nullptr;v3::View*V=nullptr;bool on=false,down=false,done=false,keyA=false,keyB=false,roundCv=false,roundFail=false,bgmOn=false,low=false;uint32_t last=0;float lx=0,ly=0;ClipHandle clip[kSfxN];bool ok[kSfxN]{};uint32_t playedAt[kSfxN]{};int band=0,candBand=0;uint32_t candSince=0;};
static S D;
inline bool wanted(){return v2::active()&&!D.roundFail;}   // 丸い画面の面が取れなかったときは、その潜水だけ従来の絵で遊ぶ
inline bool active(){return D.on;}
// 丸い画面: 面を 466x466（PSRAM）に取り直す。leave で従来の面（384x342）へ戻す
inline bool roundBegin(){
 auto&C=v2::C;C.pres.settle();C.canvas.deleteSprite();C.canvas.setColorDepth(16);C.canvas.setPsram(true);
 if(!C.canvas.createSprite(v3::RW,v3::RH))return false;C.canvasInternal=false;
 C.pres.attach(C.canvas,v3::RW,v3::RH,(M5.Display.width()-v3::RW)/2,(M5.Display.height()-v3::RH)/2);
 if(!C.pres.setMode(edev::PresentMode::Dbuf))C.pres.setMode(edev::PresentMode::Full);   // Dbuf: 描き終えた面を転送用の写しへ移して DMA。次のコマを描く間に転送が進む（perf の present で実機の最良を確かめる）
 D.roundCv=true;return true;
}
inline void roundEnd(){
 if(D.roundCv){D.roundCv=false;v2::makeCanvas(false);if(!v2::C.pres.setMode(edev::PresentMode::DbufDiff))v2::C.pres.setMode(edev::PresentMode::Full);}
}
inline void leave(){if(D.g){delete D.g;D.g=nullptr;}D.on=false;D.bgmOn=D.low=false;D.down=false;D.keyA=D.keyB=false;D.roundFail=false;roundEnd();}
inline void enter(const chaos::Game&gm){
 auto&C=v2::C;C.pres.settle();leave();
 if(board::round){   // StopWatch: 素材は Wi-Fi で取る（数 MB・数秒）ので、取る前に読み込みの表示を出す。決まりは 346x346 の画面を見る
  M5.Display.fillScreen(0);M5.Display.setTextColor(0xFFFF,0);M5.Display.setTextDatum(middle_center);M5.Display.drawString("LOADING...",M5.Display.width()/2,M5.Display.height()/2);
  if(!roundBegin()){roundEnd();D.roundFail=true;Serial.println("[dive3] round canvas failed -> v2");return;}
 }
 if(!D.V)D.V=new v3::View();v3::Art&A=D.V->art;
 A.ui=C.store.sprites("spr_ui.cds");A.diver=C.store.sprites("spr_diver.cds");A.fish=C.store.sprites("spr_fish.cds");A.props=C.store.sprites("spr_props.cds");A.main=C.store.sprites("spr_main.cds");A.fx=C.store.sprites("spr_bub.cds");A.deco=C.store.sprites("spr_deco.cds");
 A.terrain=C.store.layer("terrain.cdl");A.sea=C.store.layer(board::round?"bg_sea_r.cdl":"bg_sea.cdl");A.bind();D.V->init();
 for(int i=0;i<kSfxN;i++){char p[48];snprintf(p,sizeof p,"sfx_%s.cda",kSfx[i]);for(char*q=p;*q;q++)if(*q=='.')*q='_';D.ok[i]=C.store.clip(p,D.clip[i]);D.playedAt[i]=0;}
 uint32_t seed=uint32_t(millis())^uint32_t(gm.permanent.serial*2654435761u)^uint32_t(gm.permanent.epoch*40503u);
 // 海底は海のシード（campaign.seed と epoch）から作る。同じ海（同じ epoch）の 7 日間は同じ海底で、7 日目の帰港か死で epoch が進むと変わる。魚の置き場所は日ごとに変わる。seed（時刻）は動きの乱数だけ
 // 海は 12 区が横につながる。出発の区は港（0）か、灯した星灯標（区 3・6・9）。潜水の中で区の出入りに合わせて、いまの区と隣の区だけを作る
 const dive3::SeaSpec sea{chaos::seaSeedOf(gm.permanent),chaos::startZone(gm.permanent),chaos::litZones(gm.permanent),uint8_t(gm.permanent.dunLooted&0xffu),gm.permanent.costumeWorn,gm.outfit().hull};
 {const auto td=chaos::tide(gm.permanent);const dive3::Wx wx=gm.permanent.day==7?dive3::Wx::Storm:td==chaos::Tide::Clear?dive3::Wx::Clear:td==chaos::Tide::Haze?dive3::Wx::Haze:dive3::Wx::Rain;   // 天気（潮と日から。一枚絵と同じ決まり）
  const dive3::Effects fx=gm.diveEffects();   // 装備の効果（rig.hpp。外からの補正はここで足す）
  D.g=new dive3::Game(seed?seed:1,fx.cap+2,nullptr,int(gm.permanent.day),1.f,1.f,nullptr,wx,&fx,&sea);}if(board::round)D.g->setView(dive3::VIEW_ROUND);D.g->start();   // かごは道具の「かご」の段階で広がる（6/8/10 + 2）
 {namespace sk=chaos::sk;sk::DiveIn di;di.value=1000;di.shards=12;di.bestChain=4;di.perfects=3;di.deepest=3;const double per=double(sk::xpGain(sk::diveRaw(di),gm.playerLevel(),gm.xpMul()))/1000.0;   // 値 1 あたりの経験（代表の値で）
  const double need=double(sk::needXp(gm.playerLevel()));D.g->xpPct=need>0?per/need*100.0:0;}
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
}
// 触り（画面の座標へ）。押した・動いた・離した を決まりへ渡す。押した同じループで波紋が出る
inline void pollTouch(){
 auto d=M5.Touch.getDetail();
 // 画面の座標（決まりの画面）へ。丸い画面は 466 の画素のまま（1 倍）。指の最初の置き場は円の内側（半径 217）だけ
 float fx,fy;bool inside;
 if(board::round){float px_=float(d.x-(M5.Display.width()-v3::RW)/2),py_=float(d.y-(M5.Display.height()-v3::RH)/2);fx=px_;fy=py_;
  float dx=px_-v3::RC,dy=py_-v3::RC;inside=dx*dx+dy*dy<=217.f*217.f;}
 else{int x=d.x-board::ox(),y=d.y-board::oy();fx=float(x);fy=float(y);inside=x>=0&&x<dive3::SW&&y>=0&&y<dive3::SH;}
 const float VW=float(D.g->vs.w),VH=float(D.g->vs.h);
 if(d.wasPressed()){if(inside){D.down=true;D.lx=fx;D.ly=fy;D.g->down(D.lx,D.ly);}}
 else if(D.down&&d.isPressed()){if(inside||board::round){D.lx=dive3::clampf(fx,0,VW);D.ly=dive3::clampf(fy,0,VH);}D.g->move(D.lx,D.ly);}
 if(D.down&&!d.isPressed()&&!d.wasPressed()){D.g->up(D.lx,D.ly);D.down=false;}
 if(board::round){   // 実機のボタン（A 黄・B 青）。押した・離した の変わり目だけ決まりへ
  bool a=M5.BtnA.isPressed(),b=M5.BtnB.isPressed();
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
// 潜水の結果を従来の game へ移し、売上へ（finish）。戻りは game.scene==Result
inline void finishInto(chaos::Game&gm){
 using namespace chaos;const dive3::Game&g=*D.g;
 gm.cargo=0;gm.stars=0;gm.value=0;gm.haul.fill(0);gm.premiumHaul.fill(0);gm.speciesHaul=0;
 for(auto&c:g.cargo){int k=int(c.kind);if(gm.haul[k]<255)gm.haul[k]++;if(c.perfect&&gm.premiumHaul[k]<255)gm.premiumHaul[k]++;gm.cargo++;gm.stars+=(k==3);gm.value+=price(k);gm.speciesHaul|=speciesBit(unsigned(c.sp<chaos::DiveSpeciesCount&&chaos::species[c.sp].kind==k?c.sp:k));}   // 連なりの海では、バイオームの表で決まった種（biomes.hpp）。種の kind が魚の kind と違うとき（単独の地図）は kind の番号   // 魚の kind は 0 AJI・1 TAI（絵は ika）・2 TAKO・3 STAR（species の 0..3）
 gm.facilityCoins=uint16_t(std::min(60000,g.shardCount*10+g.secrets*50));   // 星のかけらと隠し部屋（区ごとに 1 つ）は直接の収入
 {auto&p=gm.permanent;   // 海の記録（訪れた区・星を捕った区・灯した星灯標）。海のリセット（嵐の帰還）では finish が全部消す
  p.seaVisited|=g.visitedMask;p.seaStars|=uint16_t(g.starMask&g.visitedMask);
  for(int k=0;k<3;k++)if(g.litNow&(1u<<chaos::lampZoneOf(k)))p.seaLamps|=uint8_t(1u<<k);
  p.seaStart=uint8_t(chaos::startZone(p));}
 gm.xpShards=uint32_t(g.shardCount);gm.xpSecrets=uint32_t(g.secrets);gm.xpChain=uint32_t(g.bestChain);gm.xpPerfects=uint32_t(g.perfects);gm.xpDeepest=uint32_t(g.deepest);gm.xpDeepestSet=true;   // 経験の元（獲物の値は haul から・深さ・コンボ・ちょうど・星のかけら・隠し部屋）
 {auto&p=gm.permanent;p.dunEntered|=g.dunEnteredNow;gm.dunGrant=chaos::DunGrant{};gm.dunGrantId=-1;   // スペシャルダンジョン: 入った記録は常に・宝と記録は無事に帰ったときだけ（Lost は中の獲物を失う）
  for(int k=0;k<dive3::DUN_COUNT;k++){const auto&r=g.runs[size_t(k)];if(!g.rescued&&(r.lootNow||r.notes)){auto gr=chaos::grantDungeon(p,k,r.lootNow,r.notes);if(gr.chests||gr.first){gm.dunGrant=gr;gm.dunGrantId=k;}}}}
 gm.farthest=uint32_t(g.deepest);gm.finish(false);
 if(g.autoReturned){auto&coins=gm.permanent.coins;coins-=std::min<uint64_t>(coins,std::max<uint64_t>(uint64_t(dive3::autoRepairFee(g.score)),gm.lastValue*15/100));}   // 修理代は売上の 15%（売値が桁で伸びても代償が軽くならない。下限は従来の点数の 15%）   // 自動帰還の修理代（海のリセットはしない＝finish(false)）
}
// 1 ループ分。戻りは「潜水が終わり、game を Result へ進めた」とき true
inline bool frame(uint32_t now,chaos::Game&gm){
 if(!D.on||!D.g)return false;
 pollTouch();
 if(now-D.last<uint32_t(v2::kFrameMs))return false;
 auto&C=v2::C;float dt=std::min(.05f,float(now-D.last)/1000.f);D.last=now;
 {int n=std::max(1,int(std::ceil(dt*60.f)));for(int i=0;i<n;i++)D.g->update(dt/n);}
 playEvents(now);
 if(D.done){finishInto(gm);leave();return true;}
 if(!C.pres.overlaps())C.pres.settle();
 auto*buf=(uint16_t*)C.canvas.getBuffer();if(!buf)return false;
 if(board::round){Surface out(buf,v3::RW,v3::RH,true);v3::drawDiveRound(out,*D.V,*D.g);C.pres.push();return false;}
 Surface full(buf,v2::cw,v2::ch,true);v3::drawDive(full,*D.V,*D.g);
 C.pres.push();return false;
}
}
#include "screens_fw.h"
