// 新しい潜水（include/chaos/dive3.hpp・src/dive3_view.h）の firmware 側の結線。CoreS3（320x240）だけ。丸い画面（StopWatch）は従来の潜水のまま。
// dive_v2.h の後に main.cpp から include する（v2::C の canvas・Store・Mixer・Presenter を使う）。
// 流れ: 港で DIVE → game.start()（scene=Dive）→ enter() → 毎ループ frame()（触り→決まりの更新→描く→転送）→ 結果の画面で触れる → game へ移して finish() → 従来の売上の画面へ。
#pragma once
#include "dive3_view.h"
namespace v3fw {
using namespace engine;
// 効果音（sfx_<名前>.cda）。決まりが ev() で出す名前のうち、素材があるもの。無ければ鳴らさない
static const char* const kSfx[]={"bubble_emit","bubble_grow","bubble_wrap","bubble_miss","basket_in","basket_star_leak","beacon_chime","beacon_ignite","beacon_air","coin","fish_bite","reel_tick",
 "starbubble_first","starbubble_resonance","surface_start","surface_break","ui_tap","ui_back","ui_confirm","ui_page","warn_near","warn_limit","uki_rescue","air_zero"};
constexpr int kSfxN=int(sizeof(kSfx)/sizeof(kSfx[0]));
struct S{dive3::Game*g=nullptr;v3::View*V=nullptr;bool on=false,down=false,done=false;uint32_t last=0;float lx=0,ly=0;ClipHandle clip[kSfxN];bool ok[kSfxN]{};};
static S D;
inline bool wanted(){return !board::round&&v2::active();}
inline bool active(){return D.on;}
inline void leave(){if(D.g){delete D.g;D.g=nullptr;}D.on=false;D.down=false;}
inline void enter(const chaos::Game&gm){
 auto&C=v2::C;C.pres.settle();leave();
 if(!D.V)D.V=new v3::View();v3::Art&A=D.V->art;
 A.ui=C.store.sprites("spr_ui.cds");A.diver=C.store.sprites("spr_diver.cds");A.fish=C.store.sprites("spr_fish.cds");A.props=C.store.sprites("spr_props.cds");A.main=C.store.sprites("spr_main.cds");
 A.terrain=C.store.layer("terrain.cdl");A.sea=C.store.layer("bg_sea.cdl");A.bind();D.V->init();
 for(int i=0;i<kSfxN;i++){char p[48];snprintf(p,sizeof p,"sfx_%s.cda",kSfx[i]);D.ok[i]=C.store.clip(p,D.clip[i]);}
 uint32_t seed=uint32_t(millis())^uint32_t(gm.permanent.serial*2654435761u)^uint32_t(gm.permanent.epoch*40503u);
 D.g=new dive3::Game(seed?seed:1,gm.capacity()+2);D.g->start();   // かごは道具の「かご」の段階で広がる（6/8/10 + 2）
 D.last=millis();D.on=true;D.down=false;D.done=false;C.inDive=true;
 if(auto*b=(uint16_t*)C.canvas.getBuffer()){Surface s(b,v2::cw,v2::ch,true);fillRect(s,s.bounds(),0);}
 C.pres.invalidate();
 Serial.printf("[dive3] enter cap=%d terrain=%d sea=%d diver=%d ui=%d heap=%lu psram=%lu\n",D.g->cap,A.terrain!=nullptr,A.sea!=nullptr,A.diver!=nullptr,A.ui!=nullptr,(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getFreePsram());
}
// 触り（画面の座標へ）。押した・動いた・離した を決まりへ渡す。押した同じループで波紋が出る
inline void pollTouch(){
 auto d=M5.Touch.getDetail();int x=d.x-board::ox(),y=d.y-board::oy();
 if(d.wasPressed()){if(y<dive3::SH&&x>=0&&x<dive3::SW){D.down=true;D.lx=float(x);D.ly=float(y);D.g->down(D.lx,D.ly);}}
 else if(D.down&&d.isPressed()){if(y>=0&&y<dive3::SH&&x>=0&&x<dive3::SW){D.lx=float(x);D.ly=float(y);}D.g->move(D.lx,D.ly);}
 if(D.down&&!d.isPressed()&&!d.wasPressed()){D.g->up(D.lx,D.ly);D.down=false;}
}
inline void playEvents(){
 bool snd=soundMode&&speakerOK;
 for(auto&e:D.g->events){
  if(e.t==dive3::Ev::Restart){D.done=true;continue;}
  if(e.t!=dive3::Ev::Sfx||!snd)continue;
  for(int i=0;i<kSfxN;i++)if(D.ok[i]&&!std::strcmp(kSfx[i],e.n)){v2::C.mixer.playSfx(D.clip[i].info,D.clip[i].blocks,std::min(1.f,e.v),i>=20&&i<=21?1:0);break;}
 }
 D.g->events.clear();
}
// 潜水の結果を従来の game へ移し、売上へ（finish）。戻りは game.scene==Result
inline void finishInto(chaos::Game&gm){
 using namespace chaos;const dive3::Game&g=*D.g;
 gm.cargo=0;gm.stars=0;gm.value=0;gm.haul.fill(0);gm.premiumHaul.fill(0);gm.speciesHaul=0;
 for(auto&c:g.cargo){int k=int(c.kind);if(gm.haul[k]<255)gm.haul[k]++;if(c.perfect&&gm.premiumHaul[k]<255)gm.premiumHaul[k]++;gm.cargo++;gm.stars+=(k==3);gm.value+=price(k);gm.speciesHaul|=speciesBit(unsigned(k));}   // 魚の kind は 0 AJI・1 TAI（絵は ika）・2 TAKO・3 STAR（species の 0..3）
 gm.facilityCoins=uint16_t(std::min(60000,g.shardCount*10+(g.secretFound?50:0)));   // 星のかけらと隠し部屋は直接の収入
 gm.farthest=0;gm.finish(false);
}
// 1 ループ分。戻りは「潜水が終わり、game を Result へ進めた」とき true
inline bool frame(uint32_t now,chaos::Game&gm){
 if(!D.on||!D.g)return false;
 pollTouch();
 if(now-D.last<uint32_t(v2::kFrameMs))return false;
 auto&C=v2::C;float dt=std::min(.05f,float(now-D.last)/1000.f);D.last=now;
 {int n=std::max(1,int(std::ceil(dt*60.f)));for(int i=0;i<n;i++)D.g->update(dt/n);}
 playEvents();
 if(D.done){finishInto(gm);leave();return true;}
 if(!C.pres.overlaps())C.pres.settle();
 auto*buf=(uint16_t*)C.canvas.getBuffer();if(!buf)return false;
 Surface full(buf,v2::cw,v2::ch,true);v3::drawDive(full,*D.V,*D.g);
 C.pres.push();return false;
}
}
#include "screens_fw.h"
