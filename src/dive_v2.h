// 潜水画面を engine v2 で描く最小の結線。ゲームの仕組み（game.hpp）には触れず、game の状態を読むだけ。
// main.cpp の static（game・pal・performance・viewport・PerfScope・hudImpl）の後に include する。見た目は仮素材。
// 素材が 1 つも取れなくても、手続きの形（矩形）で動く（予備の道）。
#pragma once
#include "engine_dev.h"
#include "engine/ease.hpp"
#include "engine/anim.hpp"
#include "engine/layers.hpp"
#include "engine/particles.hpp"
#include "engine/transition.hpp"
#include "generated_engine.h"
namespace v2 {
using namespace engine;
constexpr int kFrameMs=33; // 30fps
// 面（canvas）= 潜水画面の UI が占める範囲。UI 座標（320x240 の中央が基準）の左上と大きさ
constexpr int cx0=board::round?-32:0,cy0=board::round?-74:0,cw=board::round?384:320,ch=board::round?342:240;
struct Biome{uint16_t top,bottom;};
// 群ごとの水の色（仮）
static const Biome kBiomes[12]={
 {rgb565(40,130,190),rgb565(10,50,110)},{rgb565(30,120,120),rgb565(8,50,60)},{rgb565(50,80,110),rgb565(14,24,44)},{rgb565(30,50,120),rgb565(8,12,44)},
 {rgb565(150,200,230),rgb565(50,100,150)},{rgb565(120,60,40),rgb565(40,16,16)},{rgb565(90,90,80),rgb565(28,26,24)},{rgb565(190,170,110),rgb565(90,80,50)},
 {rgb565(70,60,120),rgb565(20,16,50)},{rgb565(60,90,90),rgb565(16,28,30)},{rgb565(16,30,70),rgb565(2,6,20)},{rgb565(90,50,110),rgb565(24,10,40)}};
// Cue（Capture,Beacon,Record,Warning,FishCaught,FishMissed,Reward,Unlock）に対応する効果音
// 素材が無い名前は playCue が false を返し、従来のトーンが鳴る（予備に入れていない音は外の道が使えるときだけ鳴る）
static const char* const kSfxNames[8]={"sfx_basket_in.cda","sfx_beacon_chime.cda","sfx_starbubble_resonance.cda","sfx_warn_near.cda","sfx_bubble_wrap.cda","sfx_bubble_miss.cda","sfx_starbubble_first.cda","sfx_beacon_ignite.cda"};
// 潜水士の動き。場面の状態からの結線は diverMove()
enum class Move:uint8_t{Swim,Idle,Bubble,Tired,Ascend,Hit,Count};
static const char* const kMoveNames[int(Move::Count)]={"diver_swim","diver_idle","diver_bubble","diver_tired","diver_ascend","diver_hit"};
struct Ref{const SpriteSet*set=nullptr;int id=-1;bool ok()const{return set&&id>=0;}};
struct Ctx{
 edev::LauncherReader reader;MemReader builtinMem;Store store;Mixer mixer;edev::AudioOut out;M5Canvas canvas{&M5.Display};edev::Presenter pres;
 bool enabled=true,ready=false,audioReady=false,inDive=false,canvasInternal=false;
 const SpriteSet *main=nullptr,*fx=nullptr,*dv=nullptr,*fh=nullptr,*pr=nullptr;   // main=予備の小さな組・dv=潜水士の全部・fh=魚・pr=小物
 const LayerView *far=nullptr,*mid=nullptr,*tiles=nullptr,*wide=nullptr;   // nullptr = 取れなかった
 Ref move[int(Move::Count)],fish[4],uki,beaconOff,beaconOn,bubbleRing,holo;int idGlow=-1;Move curMove=Move::Idle;uint32_t hitUntil=0;int lastRow=-1;bool movingUp=false;
 ClipHandle sfx[8];bool sfxOk[8]{};ClipHandle music;bool musicOk=false;const char* musicName=nullptr;
 Animator diver;Animator fishAnim[chaos::FishCount];Tween tx,ty;float dx=0,dy=0;int lastPos=-1,camX=0,camY=0,vx=0,vy=0,vw=0,vh=0;uint32_t lastRegion=0xFFFFFFFFu,lastAnchor=0xFFFFFFFFu;
 bool left=false;CameraFollow cam;ParticlePool<128> pool;uint32_t nextBubble=0,nextGlow=0,last=0;Transition tr;int stress=0;
 uint32_t frames=0;
};
static Ctx C;
// ---- 起動
inline bool makeCanvas(bool internal){
 C.pres.settle();C.canvas.deleteSprite();C.canvas.setColorDepth(16);C.canvas.setPsram(!internal);
 void*p=C.canvas.createSprite(cw,ch);if(!p&&internal){C.canvas.setPsram(true);p=C.canvas.createSprite(cw,ch);internal=false;}
 if(!p)return false;C.canvasInternal=internal;
 C.pres.attach(C.canvas,cw,ch,board::ox()+cx0,board::oy()+cy0);return true;
}
inline void init(chaos::Performance*perf){
 C.pres.perf=perf;
 static_assert(sizeof(EngineFile)==sizeof(BuiltinFile),"layout");
 C.builtinMem=MemReader(reinterpret_cast<const BuiltinFile*>(kEngineFiles),kEngineFileCount);
 C.store.init(&C.reader,&C.builtinMem,edev::psramAllocator(),size_t(3)*1024*1024);C.store.begin();
 C.audioReady=C.out.begin();M5.Speaker.setChannelVolume(edev::AudioOut::kChannel,255);C.mixer.outRate=edev::AudioOut::kRate;
 for(int i=0;i<8;i++)C.sfxOk[i]=C.store.clip(kSfxNames[i],C.sfx[i]);
 size_t need=size_t(cw)*ch*2;bool internal=!board::round&&heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)>=need+90*1024;
 C.ready=makeCanvas(internal);
 if(C.ready&&!C.pres.setMode(edev::PresentMode::DbufDiff))C.pres.setMode(edev::PresentMode::Full);
 Serial.printf("[engine] canvas=%s %dx%d ready=%d present=%s store=%s pack=v%lu sfx=%d%d%d%d\n",C.canvasInternal?"internal":"psram",cw,ch,C.ready,edev::presentName(C.pres.mode()),C.store.externalManifest()?"external":"builtin",(unsigned long)C.store.packVersion(),C.sfxOk[0],C.sfxOk[1],C.sfxOk[3],C.sfxOk[5]);
}
bool active(){return C.enabled&&C.ready;}
// 名前から絵を探す。全部入りの組（潜水士・魚・小物）を先に、予備の小さな組（main）は最後
inline Ref findSprite(const char*name){
 const SpriteSet*sets[4]={C.dv,C.fh,C.pr,C.main};
 for(auto*s:sets)if(s){int id=s->find(name);if(id>=0)return Ref{s,id};}
 return Ref{};
}
inline bool blitRef(Surface&dst,const Ref&r,uint32_t index,int x,int y,bool flip=false,unsigned alpha=16){
 SpriteInfo si;if(!r.ok()||!r.set->sprite(unsigned(r.id),si)||!si.count)return false;
 Frame f;if(!r.set->frame(si.first+index%si.count,f))return false;blitFrame(dst,f,r.set->key(),x,y,flip,alpha);return true;
}
// ---- 場面の始まり・終わり
inline void enter(const chaos::Game&g,const chaos::Viewport&vp){
 C.pres.settle();
 C.main=C.store.sprites("spr_main.cds");C.fx=C.store.sprites("spr_fx.cds");C.far=C.store.layer("bg_far.cdl");C.mid=C.store.layer("bg_mid.cdl");C.tiles=C.store.layer("tiles.cdl");
 C.wide=C.store.layer("bg_wide.cdl");
 C.dv=C.store.sprites("spr_diver.cds");C.fh=C.store.sprites("spr_fish.cds");C.pr=C.store.sprites("spr_props.cds");
 for(auto&r:C.move)r=Ref{};for(auto&r:C.fish)r=Ref{};C.idGlow=-1;C.curMove=Move::Idle;C.hitUntil=0;C.lastRow=-1;C.movingUp=false;
 for(int i=0;i<int(Move::Count);i++)C.move[i]=findSprite(kMoveNames[i]);
 // 魚の種類 0..3 = AJI・TAI・TAKO・STAR。TAI の絵は無いので ika で代用
 const char*fn[4]={"fish_aji","fish_ika","fish_tako","fish_star"};for(int i=0;i<4;i++)C.fish[i]=findSprite(fn[i]);
 C.uki=findSprite("uki");C.beaconOff=findSprite("beacon_off");C.beaconOn=findSprite("beacon_on");C.bubbleRing=findSprite("bubble_ring");C.holo=findSprite("holo_sign");
 if(C.fx)C.idGlow=C.fx->find("glow");
 C.vx=vp.x-cx0;C.vy=vp.y-cy0;C.vw=vp.cols*32;C.vh=vp.rows*32;
 C.cam.minX=0;C.cam.minY=0;C.cam.maxX=float(chaos::W*32-C.vw);C.cam.maxY=float(chaos::H*32-C.vh);C.cam.smoothTime=0.16f;C.cam.lookahead=10.f;
 C.lastPos=-1;C.lastRegion=0xFFFFFFFFu;C.lastAnchor=0xFFFFFFFFu;C.pool.clear();C.pool.rng=Rng(uint32_t(g.region)*2654435761u+1);
 C.inDive=true;C.last=millis();
 if(auto*b=(uint16_t*)C.canvas.getBuffer()){Surface s(b,cw,ch,true);fillRect(s,s.bounds(),pal[11]);}
 C.pres.invalidate();C.tr.start(Wipe::Fade,0,350,0);
}
inline void leave(){C.inDive=false;C.pres.settle();}
// ---- 小さな図形（素材が無いときの手続きの形・目印）
inline void outline(Surface&s,int x,int y,int w,int h,uint16_t c){fillRect(s,{x,y,w,1},c);fillRect(s,{x,y+h-1,w,1},c);fillRect(s,{x,y,1,h},c);fillRect(s,{x+w-1,y,1,h},c);}
inline Move diverMove(const chaos::Game&g,uint32_t now,bool moving){
 // 優先: 当たる > 浮上（上へ動く）> 泡を出す > 空気が少ない > 進む > 止まる
 if(now<C.hitUntil)return Move::Hit;
 if(moving&&C.movingUp)return Move::Ascend;
 if(g.selectedFish>=0||g.bubble>=0)return Move::Bubble;
 if(g.air*4<=chaos::AirMax)return Move::Tired;   // 空気が 1/4 以下
 return moving?Move::Swim:Move::Idle;
}
inline void glowAt(Surface&s,int x,int y,unsigned a=16,bool add=true){
 if(C.fx&&C.idGlow>=0){SpriteInfo si;C.fx->sprite(unsigned(C.idGlow),si);Frame f;if(C.fx->frame(si.first+(C.frames/4)%si.count,f)){blitFrame(s,f,C.fx->key(),x,y,false,a,add);return;}}
 fillRect(s,{x-2,y-2,4,4},rgb565(170,235,255));
}
inline int tileIndex(const chaos::Region&r,int c,int row){
 int p=row*chaos::W+c;if(!(row>0&&r.solid[p-chaos::W]))return 1;
 if(!(row+1<chaos::H&&r.solid[p+chaos::W]))return 2;
 bool ol=c>0&&!r.solid[p-1],orr=c+1<chaos::W&&!r.solid[p+1];return ol||orr?3:0;
}
// ---- 1 フレーム: 状態 → 描画 → 転送
inline void frame(uint32_t now,const chaos::Game&g,bool&facingLeft,unsigned visual){
 using namespace chaos;
 PerfScope total(Draw);
 uint32_t dtMs=std::min<uint32_t>(100,now-C.last);C.last=now;float dt=dtMs/1000.f;++C.frames;
 // 1. 状態（ゲームの 1 歩 = 200ms ごとの離散の位置を、滑らかな動きへ）
 int p=g.pos;float tgx=float(p%W*32+16),tgy=float(p/W*32+16);
 if(C.lastPos<0||g.region!=C.lastRegion||g.anchor!=C.lastAnchor){
  C.dx=tgx;C.dy=tgy;C.tx.start(tgx,tgx,0);C.ty.start(tgy,tgy,0);
  C.cam.snap(tgx-C.vw/2,tgy-C.vh/2);C.pool.clear();C.lastRegion=g.region;C.lastAnchor=g.anchor;
  if(C.lastPos>=0)C.tr.start(Wipe::Fade,0,300,0);
  for(auto&a:C.fishAnim)a=Animator{};
 }else if(p!=C.lastPos){
  if(tgx!=C.dx)C.left=tgx<C.dx;C.tx.start(C.dx,tgx,190,Ease::OutQuad);C.ty.start(C.dy,tgy,190,Ease::OutQuad);
  C.movingUp=tgy<C.dy;if(hazard(g.map,p)>0&&!g.returning)C.hitUntil=now+330;   // 危険なマスへ入った（3 コマ x 100ms）
 }
 C.lastPos=p;facingLeft=C.left;
 C.dx=C.tx.update(dtMs);C.dy=C.ty.update(dtMs);
 C.cam.update(C.dx-C.vw/2,C.dy-C.vh/2,dt,C.left?-1.f:1.f,0);
 C.camX=int(std::lround(C.cam.x));C.camY=int(std::lround(C.cam.y));
 if(!C.pres.overlaps())C.pres.settle();
 auto*buf=(uint16_t*)C.canvas.getBuffer();if(!buf)return;
 Surface full(buf,cw,ch,true);Surface view(buf+size_t(C.vy)*cw+C.vx,C.vw,C.vh,true,cw);
 // 2. 粒子の発生と更新（世界座標）
 {PerfScope t(Particles);
  if(now>=C.nextBubble){C.nextBubble=now+(C.tx.done()?320:140);EmitSpec e;e.kind=PKind::Bubble;e.sizeMin=1.6f;e.sizeMax=3.4f;e.wobble=6;e.color=rgb565(210,245,255);C.pool.spawn(C.dx+(C.left?-6:6),C.dy-8,e);}
  if(!C.tx.done()&&(C.frames&1)){EmitSpec e;e.kind=PKind::Dust;e.speedMin=4;e.speedMax=12;e.angleMin=170;e.angleMax=190;e.ay=0;e.drag=2.f;e.lifeMin=.3f;e.lifeMax=.6f;e.sizeMin=1.5f;e.sizeMax=2.5f;e.color=rgb565(200,210,200);C.pool.spawn(C.dx,C.dy+8,e);}
  if(now>=C.nextGlow){C.nextGlow=now+450;EmitSpec e;e.kind=PKind::Glow;e.speedMin=3;e.speedMax=8;e.angleMin=-110;e.angleMax=-70;e.ay=-2;e.lifeMin=1.f;e.lifeMax=2.f;e.sizeMin=2;e.sizeMax=3.5f;e.color=rgb565(120,200,255);
   if(hasBeacon(g.region))C.pool.spawn(float(BeaconCell%W*32+16),float(BeaconCell/W*32+4),e);
   if(g.map.facilityCell>=0)C.pool.spawn(float(g.map.facilityCell%W*32+16),float(g.map.facilityCell/W*32+8),e);
   if(g.recordAvailable())C.pool.spawn(float(RecordCell%W*32+16),float(RecordCell/W*32+8),e);}
  for(int i=0;i<C.stress;i++){EmitSpec e;e.kind=(i%3==0)?PKind::Glow:PKind::Bubble;e.sizeMin=1.5f;e.sizeMax=4.f;e.wobble=8;e.color=rgb565(200,240,255);C.pool.spawn(C.camX+C.pool.rng.range(0,float(C.vw)),C.camY+C.vh,e);}
  C.pool.update(dt);}
 // 3. 合成
 {PerfScope t(Compose);
  const auto&biome=kBiomes[std::min<unsigned>(BiomeCount-1,localBiome(g.map,p))];
  vGradient(view,view.bounds(),biome.top,biome.bottom);
  if(C.wide)drawLayer(view,*C.wide,float(C.camX),float(C.camY));
  if(C.far)drawLayer(view,*C.far,float(C.camX),float(C.camY));
  if(C.mid)drawLayer(view,*C.mid,float(C.camX),float(C.camY));
  int c0=C.camX/32,r0=C.camY/32;const uint16_t rockColor=rgb565(60,66,84);
  for(int r=r0;r<=r0+C.vh/32&&r<H;r++)for(int c=c0;c<=c0+C.vw/32&&c<W;c++){
   int cell=r*W+c,sx=c*32-C.camX,sy=r*32-C.camY;
   if(g.map.solid[cell]){
    if(C.tiles){Src ts=tileSrc(*C.tiles,unsigned(tileIndex(g.map,c,r))%C.tiles->tileCount);blitRegion(view,ts,0,0,32,32,sx,sy);}
    else fillRect(view,{sx,sy,32,32},rockColor);
    continue;
   }
   if(hazard(g.map,cell)>0)for(int k=0;k<32;k+=8)fillRect(view,{sx+k+2,sy+28,3,2},rgb565(250,120,60));
   if(tideDrag(g.map,cell,tide(g.permanent))>0)for(int k=0;k<3;k++)fillRect(view,{sx+4+((visual*3+k*9)%24),sy+6+k*8,6,1},rgb565(200,255,255));
   if(cell==EXIT||(cell==ENTRY&&g.region>g.anchor)){ // 出入口の矢印
    for(int k=0;k<8;k++){int w=std::min(k,7-k)+1;fillRect(view,{sx+(cell==EXIT?12+k:20-k-w+1),sy+10+k,w,1},rgb565(255,230,120));}
   }
   if(hasBeacon(g.region)&&cell==BeaconCell){
    bool lit=g.region<=g.anchor;   // 星灯標: 一度着いた群（anchor 以前）は点灯
    if(!blitRef(view,lit?C.beaconOn:C.beaconOff,now/150,sx+16,sy+32)){fillRect(view,{sx+14,sy+10,4,22},rgb565(150,150,170));glowAt(view,sx+16,sy+8,lit?16:12);}}
   if(cell==g.map.facilityCell){bool on=g.facilityAvailable();
    if(!blitRef(view,C.holo,now/200,sx+16,sy+16,false,on?16:6)){fillRect(view,{sx+6,sy+14,20,14},on?rgb565(230,200,90):rgb565(70,70,90));glowAt(view,sx+16,sy+12,on?16:4);}}
   if(cell==RecordCell&&g.recordAvailable())glowAt(view,sx+16,sy+16);
  }
  // 魚
  for(int i=0;i<FishCount;i++){
   if(!g.present(i))continue;const auto&f=g.map.fish[i];int fc=f.cell;int sx=fc%W*32+16-C.camX,sy=fc/W*32+16-C.camY+int(std::sin(now/380.f+i*1.7f)*3.f);
   if(sx<-24||sy<-24||sx>C.vw+24||sy>C.vh+24)continue;
   const Ref&fr=C.fish[std::min<int>(3,f.kind)];Animator&a=C.fishAnim[i];
   if(fr.ok()){a.play(*fr.set,fr.id);a.update(dtMs);a.draw(view,sx,sy,(i&1)!=0);}
   else fillRect(view,{sx-8,sy-4,16,8},rgb565(240,150,90));
   if(i==g.riskyFish)outline(view,sx-14,sy-12,28,24,rgb565(255,70,70));
   if(i==g.selectedFish){int lv=g.chargeLevel;outline(view,sx-16,sy-14,32,28,rgb565(255,240,120));fillRect(view,{sx-14,sy+16,std::min(28,lv*9),3},rgb565(120,255,180));}
  }
  if(g.target>=0){int sx=g.target%W*32+16-C.camX,sy=g.target/W*32+16-C.camY,k=int(2+std::sin(now/150.f)*2);outline(view,sx-10-k,sy-10-k,20+2*k,20+2*k,rgb565(120,255,255));}
  if(g.bubble>=0){int sx=g.bubble%W*32+16-C.camX,sy=g.bubble/W*32+16-C.camY-int(std::fabs(std::sin(now/300.f))*4);
   if(!blitRef(view,C.bubbleRing,now/120,sx,sy))outline(view,sx-5,sy-5,10,10,rgb565(210,245,255));}
  // ダイバー
  {int sx=int(C.dx)-C.camX,sy=int(C.dy)-C.camY+int(std::sin(now/260.f)*1.5f);
   Move mv=diverMove(g,now,!C.tx.done());const Ref*mr=&C.move[int(mv)];
   if(!mr->ok())mr=&C.move[int(mv==Move::Idle?Move::Swim:Move::Idle)];   // その動きの絵が無ければ予備の泳ぐ・止まる
   if(mr->ok()){bool restart=mv==Move::Hit&&C.curMove!=Move::Hit;C.curMove=mv;C.diver.play(*mr->set,mr->id,restart);C.diver.update(dtMs);C.diver.draw(view,sx,sy,C.left);}
   else fillRect(view,{sx-6,sy-6,12,12},rgb565(240,200,60));}
  C.pool.draw(view,float(C.camX),float(C.camY));
 }
 // 4. HUD は画面の外側（上下の帯）。変わったときだけ描き直す（main の hudImpl が前回の値を覚えている）。canvas は残るので、世界が重ならない帯は保たれる
 hudToCanvas();
 C.tr.update(dtMs);C.tr.draw(view);
 C.pres.push();
}
// タッチ: 画面の (x,y)（UI 座標）→ 世界のセル。円滑なカメラの今の位置で当てる
inline int cellAt(int x,int y){
 int lx=x-(C.vx+cx0),ly=y-(C.vy+cy0);if(lx<0||ly<0||lx>=C.vw||ly>=C.vh)return -1;
 int wx=lx+C.camX,wy=ly+C.camY;int c=wx/32,r=wy/32;if(c<0||r<0||c>=chaos::W||r>=chaos::H)return -1;return r*chaos::W+c;
}
// ---- 音
bool playCue(chaos::Cue c){
 unsigned i=unsigned(c);if(i>=8||!C.audioReady||!C.sfxOk[i])return false;
 C.mixer.playSfx(C.sfx[i].info,C.sfx[i].blocks,1.f,c==chaos::Cue::Warning?1:0);return true;
}
// 場面ごとの音楽。engine が担当するなら true（古い音のシーケンサーは黙る）
bool musicTick(bool wanted){
 if(!C.audioReady)return false;
 if(wanted){
  const char*name=C.store.externalManifest()?"bgm_long.cda":"bgm_dive.cda";
  if(C.musicName!=name){ // 外に長い曲があればそれ、無ければ本体の短い曲
   ClipHandle h;if(!C.store.clip(name,h)){name="bgm_dive.cda";if(!C.store.clip(name,h))return false;}
   C.music=h;C.musicName=name;C.mixer.playMusic(h.info,h.blocks,600,600);C.musicOk=true;
  }
 }else if(C.musicName){C.mixer.stopMusic(500);C.musicName=nullptr;}
 return C.musicName!=nullptr||C.mixer.musicPlaying();
}
void audioTick(bool soundOn){
 if(!soundOn){if(C.mixer.musicPlaying()||C.mixer.activeSfx()){C.mixer.stopMusic(60);}return;}
 C.store.pump(6);C.out.pump(C.mixer,C.pres.perf);
}

// ---- 計測と操作（シリアル。docs/ENGINE_V2.md の「実機で測る」）
void printStats(){
 const auto&p=*C.pres.perf;auto&m=C.mixer.stats;auto&st=C.store.stats;
 Serial.printf("ENGINE on=%d ready=%d canvas=%s %dx%d present=%s fps_x10=%lu frames=%lu slow33=%lu slow50=%lu stress=%d\n",C.enabled,C.ready,C.canvasInternal?"internal":"psram",cw,ch,edev::presentName(C.pres.mode()),(unsigned long)p.fpsX10(),(unsigned long)p.frames,(unsigned long)p.slow33,(unsigned long)p.slow50,C.stress);
 Serial.printf("ENGINE_PRESENT full=%lu diff=%lu rects=%lu skipped=%lu dirty_tiles=%lu bytes=%llu\n",(unsigned long)p.presentFull,(unsigned long)p.presentDiff,(unsigned long)p.presentRects,(unsigned long)p.presentSkipped,(unsigned long)p.dirtyTiles,(unsigned long long)p.presentBytes);
 Serial.printf("ENGINE_AUDIO blocks=%lu gaps=%lu music_underruns=%lu stream_misses=%u clipped=%lu peak=%d sfx_started=%lu stolen=%lu dropped=%lu music=%s\n",(unsigned long)C.out.blocks,(unsigned long)C.out.gaps,(unsigned long)m.musicUnderruns,C.store.streamMisses(),(unsigned long)m.clipped,m.peak,(unsigned long)m.sfxStarted,(unsigned long)m.sfxStolen,(unsigned long)m.sfxDropped,C.musicName?C.musicName:"-");
 Serial.printf("ENGINE_STORE pack=v%lu external=%d ext_ok=%lu builtin=%lu failed=%lu crc_bad=%lu size_bad=%lu over_budget=%lu streams=%lu used=%lu last_fail=%s route=%d\n",(unsigned long)C.store.packVersion(),C.store.externalManifest(),(unsigned long)st.externalOk,(unsigned long)st.builtinUsed,(unsigned long)st.failed,(unsigned long)st.crcMismatch,(unsigned long)st.sizeMismatch,(unsigned long)st.overBudget,(unsigned long)st.streams,(unsigned long)st.used,st.lastFail,launcher::assets::lastRoute());
 Serial.printf("ENGINE_MEM heap=%lu largest=%lu psram=%lu particles=%u\n",(unsigned long)ESP.getFreeHeap(),(unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned long)ESP.getFreePsram(),C.pool.live);
}
void resetStats(){C.mixer.stats=MixerStats{};C.out.blocks=C.out.gaps=0;}
// present full|diff|dma|dbuf|dbufdiff / engine on|off / canvas psram|internal / stress N / music dive|long|off / sfx N
void command(const char*c){
 char a[16]{};int n=0;
 if(sscanf(c,"present %15s",a)==1){edev::PresentMode m=!strcmp(a,"diff")?edev::PresentMode::Diff:!strcmp(a,"dma")?edev::PresentMode::Dma:!strcmp(a,"dbuf")?edev::PresentMode::Dbuf:!strcmp(a,"dbufdiff")?edev::PresentMode::DbufDiff:edev::PresentMode::Full;
  Serial.println(C.pres.setMode(m)?"OK present":"ERR present (alloc)");}
 else if(sscanf(c,"engine %15s",a)==1){C.enabled=!strcmp(a,"on");Serial.println(C.enabled?"OK engine on":"OK engine off");if(!C.enabled)C.inDive=false; }
 else if(sscanf(c,"canvas %15s",a)==1){bool ok=makeCanvas(!strcmp(a,"internal"));C.pres.setMode(C.pres.mode());Serial.println(ok?"OK canvas":"ERR canvas");}
 else if(sscanf(c,"stress %d",&n)==1){C.stress=std::clamp(n,0,64);Serial.println("OK stress");}
 else if(sscanf(c,"music %15s",a)==1){C.mixer.stopMusic(100);C.musicName=nullptr;if(strcmp(a,"off")){const char*nm=!strcmp(a,"long")?"bgm_long.cda":"bgm_dive.cda";ClipHandle h;if(C.store.clip(nm,h)){C.music=h;C.musicName=nm;C.mixer.playMusic(h.info,h.blocks,300,300);Serial.println("OK music");}else Serial.println("ERR music");}else Serial.println("OK music off");}
 else if(sscanf(c,"sfx %d",&n)==1){Serial.println(playCue(chaos::Cue(std::clamp(n,0,7)))?"OK sfx":"ERR sfx");}
 else if(!strcmp(c,"help"))Serial.println("commands: perf | perf reset | present full|diff|dma|dbuf|dbufdiff | engine on|off | canvas psram|internal | stress N | music dive|long|off | sfx 0..7");
}
}
