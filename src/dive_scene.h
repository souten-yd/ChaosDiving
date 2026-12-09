// 潜水画面の「世界の描画」（純粋な部分）。Arduino・M5 に依存せず、firmware（dive_v2.h）と host の PNG 書き出し（test/render_dive.cpp）で同じコードが動く。
// 状態（ゲームの歩 → 滑らかな動き・カメラ・粒子）と合成（背景→岩→目印→魚→潜水士→粒子）。転送・HUD・音は dive_v2.h。
#pragma once
#include "engine/ease.hpp"
#include "engine/anim.hpp"
#include "engine/layers.hpp"
#include "engine/particles.hpp"
#include "engine/transition.hpp"
#include "engine/store.hpp"
#include "chaos/game.hpp"
#ifndef SCENE_PERF
#define SCENE_PERF(name)
#endif
namespace v2 {
using namespace engine;
constexpr int kFrameMs=33; // 30fps
// 描画のマスの大きさ（px）。ゲームの歩・chaos::W/H は変えず、世界の座標だけをこの大きさへ拡大する（利用者の決定 2026-12-09: 48）。
constexpr int kCell=48;
constexpr int kVpTile=32;   // chaos::Viewport の cols/rows の単位（art.hpp。視野の画素数 = cols*32 は HUD の帯の都合で変えない）
constexpr int S(int v){return v*kCell/32;}   // 32px マスで決めた小さな寸法（矢印・縁など）を kCell へ比例させる
struct Biome{uint16_t top,bottom;};
// 群ごとの水の色（仮）
static const Biome kBiomes[12]={
 {rgb565(40,130,190),rgb565(10,50,110)},{rgb565(30,120,120),rgb565(8,50,60)},{rgb565(50,80,110),rgb565(14,24,44)},{rgb565(30,50,120),rgb565(8,12,44)},
 {rgb565(150,200,230),rgb565(50,100,150)},{rgb565(120,60,40),rgb565(40,16,16)},{rgb565(90,90,80),rgb565(28,26,24)},{rgb565(190,170,110),rgb565(90,80,50)},
 {rgb565(70,60,120),rgb565(20,16,50)},{rgb565(60,90,90),rgb565(16,28,30)},{rgb565(16,30,70),rgb565(2,6,20)},{rgb565(90,50,110),rgb565(24,10,40)}};
// 潜水士の動き。場面の状態からの結線は diverMove()
enum class Move:uint8_t{Swim,Idle,Bubble,Tired,Ascend,Hit,Count};
static const char* const kMoveNames[int(Move::Count)]={"diver_swim","diver_idle","diver_bubble","diver_tired","diver_ascend","diver_hit"};
struct Ref{const SpriteSet*set=nullptr;int id=-1;bool ok()const{return set&&id>=0;}};
struct Scene{
 const SpriteSet *main=nullptr,*fx=nullptr,*dv=nullptr,*fh=nullptr,*pr=nullptr,*hz=nullptr;   // main=予備の小さな組・dv=潜水士の全部・fh=魚・pr=小物
 const LayerView *far=nullptr,*mid=nullptr,*tiles=nullptr,*wide=nullptr;   // nullptr = 取れなかった
 Ref hzBiome[12],hzCur[2],move[int(Move::Count)],fish[4],uki,beaconOff,beaconOn,bubbleRing,holo;int idGlow=-1;Move curMove=Move::Idle;uint32_t hitUntil=0;int lastRow=-1;bool movingUp=false;
 Animator diver;Animator fishAnim[chaos::FishCount];Tween tx,ty;float dx=0,dy=0;int lastPos=-1,camX=0,camY=0,vx=0,vy=0,vw=0,vh=0;uint32_t lastRegion=0xFFFFFFFFu,lastAnchor=0xFFFFFFFFu;
 bool left=false;CameraFollow cam;ParticlePool<128> pool;uint32_t nextBubble=0,nextGlow=0,last=0;Transition tr;int stress=0;
 uint32_t frames=0;
};
// 名前から絵を探す。全部入りの組（潜水士・魚・小物）を先に、予備の小さな組（main）は最後
inline Ref findSprite(const Scene&C,const char*name){
 const SpriteSet*sets[5]={C.dv,C.fh,C.pr,C.hz,C.main};
 for(auto*s:sets)if(s){int id=s->find(name);if(id>=0)return Ref{s,id};}
 return Ref{};
}
inline bool blitRef(Surface&dst,const Ref&r,uint32_t index,int x,int y,bool flip=false,unsigned alpha=16){
 SpriteInfo si;if(!r.ok()||!r.set->sprite(unsigned(r.id),si)||!si.count)return false;
 Frame f;if(!r.set->frame(si.first+index%si.count,f))return false;blitFrame(dst,f,r.set->key(),x,y,flip,alpha);return true;
}
// ---- 小さな図形（素材が無いときの手続きの形・目印）
inline void outline(Surface&s,int x,int y,int w,int h,uint16_t c){fillRect(s,{x,y,w,1},c);fillRect(s,{x,y+h-1,w,1},c);fillRect(s,{x,y,1,h},c);fillRect(s,{x+w-1,y,1,h},c);}
inline Move diverMove(const Scene&C,const chaos::Game&g,uint32_t now,bool moving){
 // 優先: 当たる > 浮上（上へ動く）> 泡を出す > 空気が少ない > 進む > 止まる
 if(now<C.hitUntil)return Move::Hit;
 if(moving&&C.movingUp)return Move::Ascend;
 if(g.selectedFish>=0||g.bubble>=0)return Move::Bubble;
 if(g.air*4<=chaos::AirMax)return Move::Tired;   // 空気が 1/4 以下
 return moving?Move::Swim:Move::Idle;
}
inline void glowAt(const Scene&C,Surface&s,int x,int y,unsigned a=16,bool add=true){
 if(C.fx&&C.idGlow>=0){SpriteInfo si;C.fx->sprite(unsigned(C.idGlow),si);Frame f;if(C.fx->frame(si.first+(C.frames/4)%si.count,f)){blitFrame(s,f,C.fx->key(),x,y,false,a,add);return;}}
 fillRect(s,{x-2,y-2,4,4},rgb565(170,235,255));
}
// 岩のタイルの番号（tools/make_rock_tiles.py と同じ約束）: mask = 隣が岩なら立つビット（上 1・下 2・左 4・右 8。マップの外は岩）。変種は位置で決める
inline int rockMask(const chaos::Region&r,int c,int row){
 auto rock=[&](int cc,int rr){return cc<0||rr<0||cc>=chaos::W||rr>=chaos::H||r.solid[rr*chaos::W+cc];};
 return (rock(c,row-1)?1:0)|(rock(c,row+1)?2:0)|(rock(c-1,row)?4:0)|(rock(c+1,row)?8:0);
}
inline uint32_t sceneFrame(Scene&C,Surface&full,uint32_t now,const chaos::Game&g,bool&facingLeft,unsigned visual){
 using namespace chaos;
 uint32_t dtMs=std::min<uint32_t>(100,now-C.last);C.last=now;float dt=dtMs/1000.f;++C.frames;
 // 1. 状態（ゲームの 1 歩 = 200ms ごとの離散の位置を、滑らかな動きへ）
 int p=g.pos;float tgx=float(p%W*kCell+kCell/2),tgy=float(p/W*kCell+kCell/2);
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
 Surface view(full.px+size_t(C.vy)*full.stride+C.vx,C.vw,C.vh,full.swapped,full.stride);
 // 2. 粒子の発生と更新（世界座標）
 {SCENE_PERF(Particles)
  if(now>=C.nextBubble){C.nextBubble=now+(C.tx.done()?320:140);EmitSpec e;e.kind=PKind::Bubble;e.sizeMin=1.6f;e.sizeMax=3.4f;e.wobble=6;e.color=rgb565(210,245,255);C.pool.spawn(C.dx+(C.left?-6:6),C.dy-8,e);}
  if(!C.tx.done()&&(C.frames&1)){EmitSpec e;e.kind=PKind::Dust;e.speedMin=4;e.speedMax=12;e.angleMin=170;e.angleMax=190;e.ay=0;e.drag=2.f;e.lifeMin=.3f;e.lifeMax=.6f;e.sizeMin=1.5f;e.sizeMax=2.5f;e.color=rgb565(200,210,200);C.pool.spawn(C.dx,C.dy+8,e);}
  if(now>=C.nextGlow){C.nextGlow=now+450;EmitSpec e;e.kind=PKind::Glow;e.speedMin=3;e.speedMax=8;e.angleMin=-110;e.angleMax=-70;e.ay=-2;e.lifeMin=1.f;e.lifeMax=2.f;e.sizeMin=2;e.sizeMax=3.5f;e.color=rgb565(120,200,255);
   if(hasBeacon(g.region))C.pool.spawn(float(BeaconCell%W*kCell+kCell/2),float(BeaconCell/W*kCell+S(4)),e);
   if(g.map.facilityCell>=0)C.pool.spawn(float(g.map.facilityCell%W*kCell+kCell/2),float(g.map.facilityCell/W*kCell+S(8)),e);
   if(g.recordAvailable())C.pool.spawn(float(RecordCell%W*kCell+kCell/2),float(RecordCell/W*kCell+S(8)),e);}
  for(int i=0;i<C.stress;i++){EmitSpec e;e.kind=(i%3==0)?PKind::Glow:PKind::Bubble;e.sizeMin=1.5f;e.sizeMax=4.f;e.wobble=8;e.color=rgb565(200,240,255);C.pool.spawn(C.camX+C.pool.rng.range(0,float(C.vw)),C.camY+C.vh,e);}
  C.pool.update(dt);}
 // 3. 合成
 {SCENE_PERF(Compose)
  const auto&biome=kBiomes[std::min<unsigned>(BiomeCount-1,localBiome(g.map,p))];
  vGradient(view,view.bounds(),biome.top,biome.bottom);
  if(C.wide)drawLayer(view,*C.wide,float(C.camX),float(C.camY));
  if(C.far)drawLayer(view,*C.far,float(C.camX),float(C.camY));
  if(C.mid)drawLayer(view,*C.mid,float(C.camX),float(C.camY));
  int c0=C.camX/kCell,r0=C.camY/kCell;const uint16_t rockColor=rgb565(60,66,84);
  for(int r=r0;r<=r0+C.vh/kCell&&r<H;r++)for(int c=c0;c<=c0+C.vw/kCell&&c<W;c++){
   int cell=r*W+c,sx=c*kCell-C.camX,sy=r*kCell-C.camY;
   if(g.map.solid[cell]){
    int rm=rockMask(g.map,c,r);
    if(C.tiles&&C.tiles->w==kCell&&C.tiles->h==kCell&&C.tiles->tileCount>=16){
     unsigned vr=C.tiles->tileCount>=32?(unsigned((c*7+r*13)>>1)&1u):0u;   // 変種 0/1（飾りが違う）
     Src ts=tileSrc(*C.tiles,vr*16u+unsigned(rm));blitRegion(view,ts,0,0,kCell,kCell,sx,sy);}
    else{ // タイルが無いときの手続きの岩: 面＋上辺の明るい縁＋下辺の暗い縁
     fillRect(view,{sx,sy,kCell,kCell},rockColor);
     if(!(rm&1))fillRect(view,{sx,sy,kCell,S(3)},rgb565(110,118,140));if(!(rm&2))fillRect(view,{sx,sy+kCell-S(3),kCell,S(3)},rgb565(34,38,52));}
    continue;
   }
   // 危険なマス: 群ごとの絵（三角の数 = 空気の消費 1〜3）。絵が無いときは従来の橙の点線
   if(int hzv=hazard(g.map,cell);hzv>0){
    const Ref&hr=C.hzBiome[std::min<int>(11,localBiome(g.map,cell))];
    if(!blitRef(view,hr,now/300,sx+kCell/2,sy+kCell/2,false,15))for(int k=0;k<kCell;k+=S(8))fillRect(view,{sx+k+S(2),sy+S(28),S(3),S(2)},rgb565(250,120,60));}
   if(int td=tideDrag(g.map,cell,tide(g.permanent));td>0){   // 逆流: 白い流れの線 3 本
    if(!blitRef(view,C.hzCur[td>1?1:0],now/300,sx+kCell/2,sy+kCell/2,false,td>1?11:4))for(int k=0;k<3;k++)fillRect(view,{sx+S(4)+((visual*3+k*9)%S(24)),sy+S(6)+k*S(8),S(6),S(1)},rgb565(200,255,255));}
   if(cell==EXIT||(cell==ENTRY&&g.region>g.anchor)){ // 出入口の矢印
    for(int k=0;k<8*kCell/32;k++){int kk=k*32/kCell;int w=(std::min(kk,7-kk)+1)*kCell/32;fillRect(view,{sx+S(cell==EXIT?12:20)+(cell==EXIT?k:-k-w+1),sy+S(10)+k,w,1},rgb565(255,230,120));}
   }
   if(hasBeacon(g.region)&&cell==BeaconCell){
    bool lit=g.region<=g.anchor;   // 星灯標: 一度着いた群（anchor 以前）は点灯
    if(!blitRef(view,lit?C.beaconOn:C.beaconOff,now/150,sx+kCell/2,sy+kCell)){fillRect(view,{sx+S(14),sy+S(10),S(4),S(22)},rgb565(150,150,170));glowAt(C,view,sx+kCell/2,sy+S(8),lit?16:12);}}
   if(cell==g.map.facilityCell){bool on=g.facilityAvailable();
    if(!blitRef(view,C.holo,now/200,sx+kCell/2,sy+kCell/2,false,on?16:6)){fillRect(view,{sx+S(6),sy+S(14),S(20),S(14)},on?rgb565(230,200,90):rgb565(70,70,90));glowAt(C,view,sx+kCell/2,sy+S(12),on?16:4);}}
   if(cell==RecordCell&&g.recordAvailable())glowAt(C,view,sx+kCell/2,sy+kCell/2);
  }
  // 魚
  for(int i=0;i<FishCount;i++){
   if(!g.present(i))continue;const auto&f=g.map.fish[i];int fc=f.cell;int sx=fc%W*kCell+kCell/2-C.camX,sy=fc/W*kCell+kCell/2-C.camY+int(std::sin(now/380.f+i*1.7f)*S(3));
   if(sx<-kCell||sy<-kCell||sx>C.vw+kCell||sy>C.vh+kCell)continue;
   const Ref&fr=C.fish[std::min<int>(3,f.kind)];Animator&a=C.fishAnim[i];
   if(fr.ok()){a.play(*fr.set,fr.id);a.update(dtMs);a.draw(view,sx,sy,(i&1)!=0);}
   else fillRect(view,{sx-S(8),sy-S(4),S(16),S(8)},rgb565(240,150,90));
   if(i==g.riskyFish)outline(view,sx-S(14),sy-S(12),S(28),S(24),rgb565(255,70,70));
   if(i==g.selectedFish){int lv=g.chargeLevel;outline(view,sx-kCell/2,sy-S(14),kCell,S(28),rgb565(255,240,120));fillRect(view,{sx-S(14),sy+kCell/2,std::min(S(28),lv*S(9)),3},rgb565(120,255,180));}
  }
  if(g.target>=0){int sx=g.target%W*kCell+kCell/2-C.camX,sy=g.target/W*kCell+kCell/2-C.camY,k=int(S(2)+std::sin(now/150.f)*S(2)),h=S(10);outline(view,sx-h-k,sy-h-k,2*h+2*k,2*h+2*k,rgb565(120,255,255));}
  if(g.bubble>=0){int sx=g.bubble%W*kCell+kCell/2-C.camX,sy=g.bubble/W*kCell+kCell/2-C.camY-int(std::fabs(std::sin(now/300.f))*S(4));
   if(!blitRef(view,C.bubbleRing,now/120,sx,sy))outline(view,sx-5,sy-5,10,10,rgb565(210,245,255));}
  // ダイバー
  {int sx=int(C.dx)-C.camX,sy=int(C.dy)-C.camY+int(std::sin(now/260.f)*1.5f);
   Move mv=diverMove(C,g,now,!C.tx.done());const Ref*mr=&C.move[int(mv)];
   if(!mr->ok())mr=&C.move[int(mv==Move::Idle?Move::Swim:Move::Idle)];   // その動きの絵が無ければ予備の泳ぐ・止まる
   if(mr->ok()){bool restart=mv==Move::Hit&&C.curMove!=Move::Hit;C.curMove=mv;C.diver.play(*mr->set,mr->id,restart);C.diver.update(dtMs);C.diver.draw(view,sx,sy,C.left);}
   else fillRect(view,{sx-6,sy-6,12,12},rgb565(240,200,60));}
  C.pool.draw(view,float(C.camX),float(C.camY));
 }
 return dtMs;
}
}
