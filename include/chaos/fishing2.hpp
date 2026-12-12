#pragma once
// 釣りの芯（F1）: 落とす → 引き上げ → 水面で弾ける → 結果。画面・保存・時計に依存しない純粋な決まり（整数だけ）。
// 計画: design/docs/redesign/v3/FISHING_PLAN.md。1 投は約 45 秒以内。決まった種と同じ入力なら、結果は必ず同じ。
//  - 座標は画面の画素と同じ大きさ（横 0..319・深さは水面 0 から下へ）。CoreS3 と丸い画面は同じ決まりで、見せ方（src/fishing_view.h）だけが違う
//  - 1 コマ = 50ms（20Hz）。main.cpp は 50ms ごとに step() を呼ぶ
//  - 効果（掛かる数・針の大きさ・売値・コンボ）は effects() の 1 か所だけで決める。「道具の段」と「外から足される補正（Bonus。後でスキルから来る）」を合算する
//  - 1 投の経験の量は Result::xp（今は貯めない。スキルが来たら game が受け取る）
//  - F2 以降の口: Env（海の残りの数・湧きの量・宝箱の出やすさ）と Bonus（1 投の釣果の倍率）
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include "species.hpp"
namespace chaos::fish2 {
constexpr int FieldW=320,LayerH=250,LayerCount=3,MaxDepth=LayerH*LayerCount+10,MaxFish=64,MaxCatch=64,AirTicks=24,TickMs=50;
constexpr int StartX=FieldW/2;
constexpr int DropLimit=400,ReelLimit=500;   // コマの上限（20 秒・25 秒）。これを過ぎたら次へ進む（止まらない）
enum class Phase:uint8_t{Ready,Drop,Reel,Splash,Done};
enum class Motion:uint8_t{School,Jumper};
enum Event:uint8_t{EvCast=1,EvHook=2,EvPop=4,EvLand=8,EvDone=16};   // 音・振動の合図（takeEvents で 1 回ずつ読む）
// ---- 強化
struct Levels{uint8_t line=0,market=0;};
constexpr int MaxLevel=6;
// 外から足される補正。0 のままなら何も変わらない（F1 の既定）。後でスキル（WORLD_PLAN 6b）がここへ足す
struct Bonus{int radius=0,cap=0,depth=0,dropSpeed=0,reelSpeed=0,slip=0,comboStep=0,comboWindow=0;int sellPermille=0;int xpPermille=0;uint32_t yieldPermille=1000;};
// 海の側の事情（F2 で海の残りの数・嵐の湧き・宝箱を入れる口）
struct Env{uint64_t seaLeft=~uint64_t(0);int spawnPermille=1000,chestPermille=0;};
struct Effects{int hookRadius,catchCap,depthCap,dropSpeed,reelSpeed,slip,comboStep,comboWindow,comboCap,kindsBonus;uint32_t sellPermille,yieldPermille,xpPermille;};
// 道具の段（0..6）ごとの値。枝「糸と針」と「市場」
inline constexpr uint8_t kRadius[7]={6,9,9,9,9,11,13},kCap[7]={1,1,3,3,8,8,20},kDropSpd[7]={2,2,2,2,2,3,3},kReelSpd[7]={3,3,3,3,3,4,4},kSlip[7]={0,0,0,0,0,0,1};
inline constexpr uint16_t kDepth[7]={330,330,330,520,520,520,740};
inline constexpr uint16_t kSell[7]={1000,1500,1500,2500,2500,5000,5000},kComboStep[7]={100,100,200,200,200,200,300},kKinds[7]={0,0,0,0,500,500,500};
inline constexpr uint8_t kWindow[7]={14,14,14,14,14,14,22};
inline constexpr uint64_t kLineCost[6]={60,250,1000,5000,30000,200000},kMarketCost[6]={80,400,2500,20000,150000,1500000};
inline uint64_t upgradeCost(int branch,int level){return level<0||level>=MaxLevel?0:branch?kMarketCost[level]:kLineCost[level];}   // level=いまの段。次の段の値段
inline Effects effects(Levels l,const Bonus&b=Bonus{}){
 int a=std::min<int>(l.line,MaxLevel),m=std::min<int>(l.market,MaxLevel);Effects e{};
 e.hookRadius=kRadius[a]+b.radius;e.catchCap=std::clamp(kCap[a]+b.cap,1,MaxCatch);e.depthCap=std::clamp(kDepth[a]+b.depth,200,LayerH*LayerCount);
 e.dropSpeed=std::clamp(kDropSpd[a]+b.dropSpeed,1,12);e.reelSpeed=std::clamp(kReelSpd[a]+b.reelSpeed,2,18);e.slip=kSlip[a]+b.slip;
 e.comboStep=kComboStep[m]+b.comboStep;e.comboWindow=kWindow[m]+b.comboWindow;e.comboCap=40;e.kindsBonus=kKinds[m];
 e.sellPermille=uint32_t(std::max<int>(100,int(kSell[m])+b.sellPermille));e.yieldPermille=b.yieldPermille;e.xpPermille=uint32_t(std::max(0,1000+b.xpPermille));
 return e;
}
// ---- 数の短い表し方（64bit）。10000 未満はそのまま・万 億 兆 京。最初の 2 桁を見せる（1.2万・35万・1.4億）
struct ShortNum{char text[12]{};uint8_t unit=0;};   // unit: 0 なし・1 万・2 億・3 兆・4 京
inline ShortNum shortNum(uint64_t v){
 ShortNum s;if(v<10000){snprintf(s.text,sizeof s.text,"%u",unsigned(v));return s;}
 uint64_t div=10000;int unit=1;while(unit<4&&v>=div*10000){div*=10000;++unit;}
 uint64_t q=v/div;s.unit=uint8_t(unit);
 if(q<10){unsigned d=unsigned(v/(div/10)%10);snprintf(s.text,sizeof s.text,"%u.%u",unsigned(q),d);}else snprintf(s.text,sizeof s.text,"%u",unsigned(q));
 return s;
}
// ---- 魚。層ごとに群れる魚と跳ねる魚（種は species.hpp の番号。絵は kind の 4 種）
inline constexpr uint8_t kSchool[LayerCount][4]={{0,16,10,22},{25,6,19,26},{45,30,12,34}};
inline constexpr uint8_t species_kind(unsigned id){return id<SpeciesCount?chaos::species[id].kind:0;}
inline constexpr uint8_t kJumper[LayerCount][3]={{5,21,17},{18,29,44},{38,3,42}};
inline constexpr uint8_t kRare[LayerCount]={PierExclusive,BuoyExclusive,47};   // 各層の珍しい魚（金のキス・輪のタイ・ふかみの輪）。跳ねる魚の 5 分の 1
inline constexpr uint16_t kLayerBase[LayerCount]={10,60,400};
inline constexpr uint8_t kKindMul[4]={2,3,4,8};   // /2
struct SeaFish{
 int16_t x=0,y=0,baseY=0;int8_t vx=0;uint8_t species=0,kind=0,layer=0,motion=0,period=1,phase=0;bool hooked=false,chest=false,slipped=false;
 uint16_t value=0;
};
struct Hooked{uint8_t species=0,kind=0,layer=0;bool chest=false;uint16_t value=0;int16_t ox=0,oy=0;   // ox,oy: 針からのずれ（針に掛かっている間の見せ方）
 int16_t sx=0;uint8_t launch=0;uint8_t state=0;uint16_t at=0;uint32_t paid=0;};   // at: 弾けた・落ちたコマ（phaseTick）・paid: 弾いた魚の代金   // 水面: sx=跳ねる横位置・launch=打ち上げのコマ・state 0 待ち 1 空中 2 弾けた 3 落ちた
struct Result{uint32_t catches=0,popped=0,species=0,chests=0,deepest=0,bestCombo=0;uint64_t coins=0,xp=0,speciesMask=0;std::array<uint16_t,4> byKind{};bool any()const{return catches>0;}};
struct Session{
 Phase phase=Phase::Ready;uint32_t tick=0,phaseTick=0;Effects fx{};Env env{};uint64_t rng=0;
 int hx=StartX,hy=0,dir=0;int slipLeft=0;
 std::array<SeaFish,MaxFish> fish{};int fishCount=0;
 std::array<Hooked,MaxCatch> hooked{};int hookedCount=0;
 int combo=0,lastPop=-1000,deepest=0,popIndex=0;uint64_t popped=0,coins=0;int bestCombo=0;
 Result result{};bool settled=false;uint8_t events=0;uint32_t castCount=0;
 uint32_t next(){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;return uint32_t(rng>>16);}
 int range(int a,int b){return a+int(next()%uint32_t(b-a+1));}
 uint8_t takeEvents(){uint8_t e=events;events=0;return e;}
 void start(uint64_t seed,Levels lv,const Bonus&bonus=Bonus{},const Env&e=Env{}){
  fx=effects(lv,bonus);env=e;rng=seed*0x9E3779B97F4A7C15ULL+0x1234567ULL;if(!rng)rng=1;for(int i=0;i<4;i++)next();
  phase=Phase::Drop;tick=phaseTick=0;hx=StartX;hy=0;dir=0;slipLeft=fx.slip;hookedCount=0;combo=0;lastPop=-1000;deepest=0;popIndex=0;popped=0;coins=0;bestCombo=0;result=Result{};settled=false;events=EvCast;
  spawn();
 }
 void add(int layer,int motion,int species,int x,int y,int vx,int period=1,int phase=0){
  if(fishCount>=MaxFish)return;SeaFish f;f.x=int16_t(x);f.y=f.baseY=int16_t(y);f.vx=int8_t(vx);f.species=uint8_t(species);f.kind=species_kind(species);f.layer=uint8_t(layer);f.motion=uint8_t(motion);f.period=uint8_t(period);f.phase=uint8_t(phase);
  f.value=uint16_t(std::min<int>(65535,kLayerBase[layer]*kKindMul[f.kind]/2*(motion==int(Motion::Jumper)?2:1)));fish[fishCount++]=f;
 }
 void spawn(){
  fishCount=0;fish={};
  for(int l=0;l<LayerCount;l++){
   const int y0=l*LayerH+36,y1=l*LayerH+LayerH-30;
   int groups=std::max(1,2*env.spawnPermille/1000);
   for(int g=0;g<groups;g++){
    int sp=kSchool[l][next()%4],n=4+int(next()%4),gy=range(y0,y1),gx=range(0,FieldW-1),v=(next()&1?1:-1)*(1+int(next()%2));
    for(int i=0;i<n;i++)add(l,0,sp,gx+(v>0?-i*20:i*20),gy+range(-10,10),v);
   }
   int jumpers=std::max(2,3*env.spawnPermille/1000);
   for(int j=0;j<jumpers;j++)add(l,1,next()%5==0?kRare[l]:kJumper[l][next()%3],range(20,FieldW-20),range(y0+30,y1),next()&1?1:-1,range(26,45),range(0,44));
   if(env.chestPermille>0&&int(next()%1000)<env.chestPermille){add(l,1,0,range(30,FieldW-30),range(y0+20,y1),0,40,0);SeaFish&c=fish[fishCount-1];c.chest=true;c.motion=0;c.vx=0;c.value=uint16_t(std::min<int>(65535,kLayerBase[l]*20));}
  }
 }
 // 魚のいまの位置（動きの決まり。群れ=横切る・跳ねる=ときどき跳ぶ）
 void moveFish(SeaFish&f){
  if(f.hooked)return;
  if(f.motion==int(Motion::School)){f.x=int16_t(f.x+f.vx);if(f.x<-30)f.x=int16_t(FieldW+30);else if(f.x>FieldW+30)f.x=-30;}
  else{int t=int((tick+f.phase)%f.period);if(t<14){f.y=int16_t(f.baseY-(t*(14-t))*40/49);f.x=int16_t(f.x+f.vx*2);if(f.x<10||f.x>FieldW-10)f.vx=int8_t(-f.vx);}else f.y=f.baseY;}
 }
 bool touches(const SeaFish&f)const{return std::abs(f.x-hx)<=fx.hookRadius+16&&std::abs(f.y-hy)<=fx.hookRadius+8;}
 // 針に掛ける。上限と海の残りまで
 bool hookFish(SeaFish&f){
  if(hookedCount>=fx.catchCap||uint64_t(hookedCount)>=env.seaLeft)return false;
  Hooked c;c.species=f.species;c.kind=f.kind;c.layer=f.layer;c.chest=f.chest;c.value=f.value;int i=hookedCount;
  c.ox=int16_t(((i%5)-2)*13);c.oy=int16_t(12+(i/5)*9+(i%2)*4);hooked[hookedCount++]=c;f.hooked=true;return true;
 }
 // 1 コマ。dir: -1 左・0 なし・1 右（タッチ・ボタン）
 void step(int d){
  dir=std::clamp(d,-1,1);++tick;++phaseTick;
  if(phase==Phase::Drop||phase==Phase::Reel){for(int i=0;i<fishCount;i++)moveFish(fish[i]);}
  if(phase==Phase::Drop){
   hx=std::clamp(hx+dir*5,8,FieldW-8);hy+=fx.dropSpeed;deepest=std::max(deepest,hy);
   bool hit=false;
   for(int i=0;i<fishCount;i++){SeaFish&f=fish[i];if(f.hooked||f.slipped||!touches(f))continue;
    if(slipLeft>0){--slipLeft;f.slipped=true;continue;}   // すべり針: 最初に触れた魚を 1 回だけすり抜ける
    if(hookFish(f))hit=true;}
   if(hit||hy>=fx.depthCap||int(phaseTick)>=DropLimit){if(hit)events|=EvHook;phase=Phase::Reel;phaseTick=0;hy=std::min(hy,MaxDepth);}
  }else if(phase==Phase::Reel){
   hx=std::clamp(hx+dir*5,8,FieldW-8);hy-=fx.reelSpeed;
   bool hit=false;for(int i=0;i<fishCount;i++){SeaFish&f=fish[i];if(f.hooked||f.slipped||!touches(f))continue;if(hookFish(f))hit=true;}
   if(hit)events|=EvHook;
   if(hy<=0||int(phaseTick)>=ReelLimit){hy=0;beginSplash();}
  }else if(phase==Phase::Splash){stepSplash();}
 }
 void beginSplash(){
  phase=Phase::Splash;phaseTick=0;combo=0;lastPop=-1000;popIndex=0;
  int n=hookedCount;if(!n){finish();return;}
  int stagger=std::max(1,std::min(4,40/n));
  for(int i=0;i<n;i++){Hooked&c=hooked[i];c.launch=uint8_t(std::min(250,i*stagger));c.state=0;int spread=std::min(150,n*9);c.sx=int16_t(std::clamp(hx+(n>1?(i*2*spread/(n-1)-spread):0),24,FieldW-24));}
 }
 int airborne()const{int best=-1;for(int i=0;i<hookedCount;i++)if(hooked[i].state==1){best=i;break;}return best;}   // 一番早く打ち上げた魚（着水が近い）
 uint64_t sellOf(const Hooked&c,int comboNow,bool tapped)const{
  uint64_t v=uint64_t(c.value)*fx.sellPermille/1000;
  if(tapped)v=v*uint64_t(1000+fx.comboStep*std::min(comboNow,fx.comboCap))/1000;
  return v;
 }
 // 水面でのタップ。一番早い空中の魚が弾ける。コンボは間隔が窓の内なら続く
 bool tap(){
  if(phase!=Phase::Splash)return false;int i=airborne();if(i<0)return false;
  Hooked&c=hooked[i];combo=(int(tick)-lastPop<=fx.comboWindow&&combo>0)?combo+1:1;lastPop=int(tick);bestCombo=std::max(bestCombo,combo);
  c.state=2;c.at=uint16_t(phaseTick);uint64_t v=sellOf(c,combo,true);c.paid=uint32_t(std::min<uint64_t>(v,0xffffffffu));++popped;coins+=v;events|=EvPop;return true;
 }
 void stepSplash(){
  bool open=false;
  for(int i=0;i<hookedCount;i++){Hooked&c=hooked[i];
   if(c.state==0){if(int(phaseTick)>=c.launch){c.state=1;}else{open=true;continue;}}
   if(c.state==1){if(int(phaseTick)>=c.launch+AirTicks){c.state=3;c.at=uint16_t(phaseTick);uint64_t v=sellOf(c,0,false);c.paid=uint32_t(std::min<uint64_t>(v,0xffffffffu));coins+=v;combo=0;events|=EvLand;}else open=true;}
  }
  if(!open)finish();
 }
 void finish(){
  Result r;r.catches=uint32_t(hookedCount);r.popped=uint32_t(popped);r.deepest=uint32_t(deepest);r.bestCombo=uint32_t(bestCombo);
  for(int i=0;i<hookedCount;i++){const Hooked&c=hooked[i];if(c.chest){++r.chests;continue;}r.speciesMask|=uint64_t(1)<<c.species;++r.byKind[c.kind&3];}
  for(int s=0;s<50;s++)r.species+=uint32_t(r.speciesMask>>s&1);
  uint64_t total=coins;
  if(r.species>=3&&fx.kindsBonus)total+=total*uint64_t(fx.kindsBonus)/1000;   // 1 投で 3 種以上: 種類の上乗せ（市場の段 4〜）
  total=total*fx.yieldPermille/1000;
  r.coins=total;
  r.xp=(uint64_t(r.catches)+uint64_t(r.species)*2+uint64_t(r.deepest)/100+uint64_t(r.bestCombo)/2+uint64_t(r.chests)*5)*fx.xpPermille/1000;
  result=r;phase=Phase::Done;phaseTick=0;events|=EvDone;++castCount;
 }
 // 画面用: 魚の見える位置（跳ねる魚は動きの途中）。針に掛かった魚は針のまわり
 int hookTop()const{return hy;}
};
}
