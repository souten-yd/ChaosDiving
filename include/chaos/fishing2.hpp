#pragma once
// 釣りの芯（F1）: 落とす → 引き上げ → 水面で弾ける → 結果。画面・保存・時計に依存しない純粋な決まり（整数だけ）。
// 計画: design/docs/redesign/v3/FISHING_PLAN.md。1 投は約 45 秒以内。決まった種と同じ入力なら、結果は必ず同じ。
//  - 座標は画面の画素と同じ大きさ（横 0..319・深さは水面 0 から下へ）。CoreS3 と丸い画面は同じ決まりで、見せ方（src/fishing_view.h）だけが違う
//  - 1 コマ = 50ms（20Hz）。main.cpp は 50ms ごとに step() を呼ぶ
//  - 効果（掛かる数・針の大きさ・売値・コンボ）は effects() の 1 か所だけで決める。「道具の段」と「外から足される補正（Bonus。後でスキルから来る）」を合算する
//  - 1 投の経験の量は Result::xp（今は貯めない。スキルが来たら game が受け取る）
//  - F2: 海の残りの数（Env::seaLeft・総数は seaTotal）・天気と夜（Env::weather/night）・6 層（寄せ餌で 4〜6 層を開く）・宝箱の中身（素材 4 種と部品）・寄せ餌の枝（baitOf・makeEnv）
//  - F3: 星船の技術（Levels::star・枝 3）。泡の網（引き上げの範囲）・ウキの群れ（放置の釣果 awayCatch）・ソナーの寄せ・電磁の網/重力の井戸/牽引光（引き上げの始まりに層ごとまとめて掛ける fireBulk・描く魚は MaxFish まで・群れは数で数える）
//  - 口: Env（海の事情）と Bonus（スキルなど外からの補正・1 投の釣果の倍率）
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include "species.hpp"
#include "numfmt.hpp"
namespace chaos::fish2 {
constexpr int FieldW=320,LayerH=125,LayerCount=6,OpenLayers0=3,MaxDepth=LayerH*LayerCount+10,MaxFish=80,MaxCatch=64,AirTicks=24,TickMs=50;   // 6 層（各 125 画素）。寄せ餌なしは上の 3 層（OpenLayers0）だけ
constexpr int StartX=FieldW/2;
constexpr int DropLimit=400,ReelLimit=500;   // コマの上限（20 秒・25 秒）。これを過ぎたら次へ進む（止まらない）
enum class Phase:uint8_t{Ready,Drop,Reel,Splash,Done};
enum class Motion:uint8_t{School,Jumper,Urchin,Ray,Brute,Glow};   // 群れ・跳ねる・消えては出る結晶ウニ・針を避ける回路エイ・群れを散らす大物・光る魚
enum Event:uint8_t{EvCast=1,EvHook=2,EvPop=4,EvLand=8,EvDone=16,EvSweep=32};   // 音・振動の合図（takeEvents で 1 回ずつ読む）
// ---- 強化
struct Levels{uint8_t line=0,market=0,bait=0,star=0;};
constexpr int MaxLevel=6,Branches=4;   // 枝: 0 糸と針・1 市場・2 寄せ餌・3 星船の技術（F3）
// 外から足される補正。0 のままなら何も変わらない（F1 の既定）。後でスキル（WORLD_PLAN 6b）がここへ足す
struct Bonus{int radius=0,cap=0,depth=0,dropSpeed=0,reelSpeed=0,slip=0,comboStep=0,comboWindow=0;int sellPermille=0;int xpPermille=0;uint64_t yieldPermille=1000;int chestPermille=0,rarePermille=0;std::array<uint16_t,LayerCount> layer{};uint32_t herd=1;};   // herd: 画面の魚 1 匹を何匹と数えるか（スキルツリーの群れ倍率）。layer: 層ごとの魚の値への足し算（‰・スキルツリー「魚の解禁」）
// 天気（scenefx の W_CLEAR 0・W_FOG 1・W_RAIN 2・W_STORM 3 と同じ番号）。嵐=湧き ×2・深い層の魚が浅く上がる・霧=珍しい魚・風雨=群れが速い・夜=光る魚
enum Wx2:uint8_t{WxClear=0,WxHaze=1,WxRain=2,WxStorm=3};
// 海の側の事情。seaLeft=この海の残りの魚（0 で何も釣れない）・layers=開いている層（3〜6・寄せ餌）・schoolPermille=群れの大きさ・rarePermille=珍しい魚の出やすさ（足す分）
struct Env{uint64_t seaLeft=~uint64_t(0);int spawnPermille=1000,chestPermille=0;uint8_t weather=WxClear;bool night=false;int layers=OpenLayers0,schoolPermille=1000,rarePermille=0;};
struct Effects{int hookRadius,catchCap,depthCap,dropSpeed,reelSpeed,slip,comboStep,comboWindow,comboCap,kindsBonus;uint32_t sellPermille,xpPermille;uint64_t yieldPermille;int chestPermille=0,rarePermille=0;int reach=0,sonar=0,bulkLayers=0,swarmMul=0,starLevel=0;uint32_t herd=1;std::array<uint16_t,LayerCount> layerPermille{};};   // F3: reach=引き上げ中の網の広がり・sonar=魚が針へ寄る 1 コマの画素・bulkLayers=まとめて掛ける層の数・swarmMul=画面の魚 1 匹が表す匹数
// 道具の段（0..6）ごとの値。枝「糸と針」と「市場」
inline constexpr uint8_t kRadius[7]={6,9,9,9,9,11,13},kCap[7]={1,1,3,3,8,8,20},kDropSpd[7]={2,2,2,2,2,3,3},kReelSpd[7]={3,3,3,3,3,4,4},kSlip[7]={0,0,0,0,0,0,1};
inline constexpr uint16_t kDepth[7]={330,330,330,520,520,520,740};
inline constexpr uint16_t kSell[7]={1000,1500,1500,2500,2500,5000,5000},kComboStep[7]={100,100,200,200,200,200,300},kKinds[7]={0,0,0,0,500,500,500};
inline constexpr uint8_t kWindow[7]={14,14,14,14,14,14,22};
inline constexpr uint64_t kLineCost[6]={60,250,1000,5000,30000,200000},kMarketCost[6]={80,400,2500,20000,150000,1500000},kBaitCost[6]={150,800,6000,40000,300000,2500000};
// ---- 星船の技術（枝 3・F3）。段 1 泡の網・2 ウキの群れ（放置）・3 ソナーの寄せ・4 電磁の網（層ごと）・5 重力の井戸（3 層）・6 星船の牽引光（全層）。段を積むほど強い（前の段の効果は残る）
// お金に加えて素材（星船合金・データ結晶・冷却材・生体ゲル）と部品が要る（宝箱から集めた素材の使い道）
struct StarNeed{uint64_t gold;std::array<uint16_t,4> mats;uint16_t parts;};
inline constexpr StarNeed kStarNeed[6]={{20000,{2,1,0,0},0},{100000,{0,3,0,2},1},{300000,{4,3,2,0},1},{1000000,{6,4,6,0},2},{6000000,{10,8,8,4},4},{60000000,{18,14,14,10},8}};
inline constexpr uint8_t kReach[7]={0,14,14,14,14,14,14},kSonar[7]={0,0,0,2,2,3,4},kBulkLayers[7]={0,0,0,0,1,3,6},kStarCap[7]={0,6,6,6,6,6,6};
inline constexpr int kSwarmMul[7]={0,0,0,0,10,26,1500};   // 電磁の網は 1 層・重力の井戸は 3 層・牽引光は全層の魚（画面に出ている分）を、1 匹あたりこの数として数える
inline uint64_t upgradeCost(int branch,int level){return level<0||level>=MaxLevel?0:branch==3?kStarNeed[level].gold:branch==2?kBaitCost[level]:branch?kMarketCost[level]:kLineCost[level];}   // level=いまの段。次の段の値段
// ---- 寄せ餌（枝 2）。段 1 湧きの速さ・2 群れの大きさ・3 層 IV・V を開く・4 珍しい魚・5 宝箱・6 最深の層 VI（と湧き・宝箱の上乗せ）。段を積むほど強い（前の段の効果は残る）
struct Bait{int spawn=1000,school=1000,rare=0,chest=0,layers=OpenLayers0;};
inline constexpr int kBaseChestPermille=60;   // 寄せ餌なしでも 1 層あたり 6%
inline Bait baitOf(int lv){
 Bait b;lv=std::clamp(lv,0,MaxLevel);b.chest=kBaseChestPermille;
 if(lv>=1)b.spawn=1300;if(lv>=2)b.school=1400;if(lv>=3)b.layers=5;if(lv>=4)b.rare=250;if(lv>=5)b.chest+=100;
 if(lv>=6){b.layers=6;b.spawn=1500;b.chest+=40;}
 return b;
}
// 海の事情を 1 か所で決める（試験が同じ式で見る）。bait=寄せ餌の段・weather=Wx2・night=夜か・seaLeft=海の残り
inline Env makeEnv(int bait,int weather,bool night,uint64_t seaLeft){
 Bait b=baitOf(bait);Env e;e.seaLeft=seaLeft;e.weather=uint8_t(weather&3);e.night=night;e.layers=b.layers;
 e.spawnPermille=b.spawn*(e.weather==WxStorm?2:1);e.schoolPermille=b.school;e.rarePermille=b.rare+(e.weather==WxHaze?250:0);e.chestPermille=b.chest;return e;
}
// 天気の番号（scenefx::weatherOf と同じ式。day=1〜7・tide=0 晴れ 1 霧 2 風雨）と夜（日本時間の分 minute。scenefx の kTodStartMin: 夜は 19:00〜翌 5:00。時計が合っていない minute<0 は昼）
inline constexpr int weatherOfDay(int day,int tide){return day==7?int(WxStorm):tide==0?int(WxClear):tide==1?int(WxHaze):int(WxRain);}
inline constexpr bool nightOfMinute(int minute){return minute>=0&&(minute>=1140||minute<300);}
// ---- 海の魚の総数（1 つの海＝7 日間）。層 I〜IV の魚の数をバイオームの行（行 0〜4 の豊かさ）とシードの揺れ（90〜110%）で決める。約 76 万〜178 万匹
inline constexpr uint32_t kSeaLayerFish[4]={450000,350000,250000,150000};
inline constexpr uint16_t kRichness[5]={70,90,100,115,135};   // バイオームの行 %5 ごとの豊かさ（%）
inline uint32_t seaTotal(const uint8_t rows[4],uint64_t seaSeed){
 uint64_t t=0;for(int l=0;l<4;l++)t+=uint64_t(kSeaLayerFish[l])*kRichness[rows[l]%5]/100;
 return uint32_t(t*(90+(seaSeed>>24)%21)/100);
}
// 釣り尽くした報酬（その海で 1 回）。素材の大きな束＋部品＋称号。衣装・設計図の欠片は F3 以降でここへ足す（今は 0）
struct ClearReward{std::array<uint16_t,4> mats{};uint16_t parts=0;uint8_t title=1,costumeShard=0,blueprintShard=0;};
inline ClearReward clearReward(int nth){ClearReward r;r.mats={uint16_t(60+10*std::min(nth,4)),uint16_t(40+8*std::min(nth,4)),uint16_t(40+8*std::min(nth,4)),uint16_t(30+6*std::min(nth,4))};r.parts=30;return r;}
constexpr int MatMax=9999;   // 素材 1 種の持てる数
constexpr uint32_t SeaTotalMax=16000000;   // 保存で認める海の総数の上限
// 64bit の掛け算（permille 倍・飽和）。インフレ（スキル・星の記憶）の倍率で溢れさせない
inline uint64_t mulPermille(uint64_t v,uint64_t permille){const uint64_t hi=v/1000,lo=v%1000;const uint64_t M=~uint64_t(0);if(permille&&hi>M/permille)return M;const uint64_t a=hi*permille,b=lo*permille/1000;return a>M-b?M:a+b;}
inline Effects effects(Levels l,const Bonus&b=Bonus{}){
 int a=std::min<int>(l.line,MaxLevel),m=std::min<int>(l.market,MaxLevel),st=std::min<int>(l.star,MaxLevel);Effects e{};
 e.hookRadius=kRadius[a]+b.radius;e.catchCap=std::clamp(kCap[a]+kStarCap[st]+b.cap,1,MaxCatch);e.depthCap=std::clamp(kDepth[a]+b.depth,200,LayerH*LayerCount);
 e.dropSpeed=std::clamp(kDropSpd[a]+b.dropSpeed,1,12);e.reelSpeed=std::clamp(kReelSpd[a]+b.reelSpeed,2,18);e.slip=kSlip[a]+b.slip;
 e.comboStep=kComboStep[m]+b.comboStep;e.comboWindow=kWindow[m]+b.comboWindow;e.comboCap=40;e.kindsBonus=kKinds[m];
 e.reach=kReach[st];e.sonar=kSonar[st];e.bulkLayers=kBulkLayers[st];e.swarmMul=std::max<int>(kSwarmMul[st],b.herd>1?int(std::min<uint32_t>(b.herd,1000000u)):0);e.herd=std::max<uint32_t>(1,b.herd);e.starLevel=st;
 e.chestPermille=b.chestPermille;e.rarePermille=b.rarePermille;e.layerPermille=b.layer;
 e.sellPermille=uint32_t(std::max<int>(100,int(kSell[m])+b.sellPermille));e.yieldPermille=b.yieldPermille;e.xpPermille=uint32_t(std::max(0,1000+b.xpPermille));
 return e;
}
// ---- ウキの群れの放置の釣果（星船の技術 段 2〜）。機器の時計の差（無い時は潜水 1 回ぶん）を FloatPeriodSec ごとの小さな 1 投として数える。1 回の上限は AwayCapSec
constexpr uint64_t FloatPeriodSec=120,AwayCapSec=8*3600,DiveAwaySec=900;
inline constexpr uint16_t kFloatFish[7]={0,0,4,6,15,40,1500};   // 段ごとの 1 回（FloatPeriodSec）あたりの匹数
inline constexpr uint16_t kFloatValue=30;   // 放置で釣った 1 匹の値（売値の倍率は市場の段）
struct Away{uint64_t periods=0,fish=0,coins=0,usedSec=0;bool capped=false;};
// 経過秒 sec（時計の差・上限で切る前）から放置の釣果を数える。海の残り seaLeft を超えない。usedSec=使い切った秒（端数は次へ持ち越す）
inline Away awayCatch(int star,uint64_t sec,uint64_t seaLeft,uint32_t sellPermille,uint64_t yieldPermille=1000,uint32_t countPermille=1000){
 Away a;star=std::clamp(star,0,MaxLevel);if(star<2||kFloatFish[star]==0)return a;
 a.capped=sec>AwayCapSec;uint64_t use=std::min(sec,AwayCapSec);a.periods=use/FloatPeriodSec;a.usedSec=a.periods*FloatPeriodSec;
 a.fish=std::min<uint64_t>(mulPermille(a.periods*kFloatFish[star],countPermille),seaLeft);a.coins=mulPermille(a.fish*kFloatValue*sellPermille/1000,yieldPermille);return a;
}
// ---- 数の短い表し方は numfmt.hpp（全画面の共通・万 億 兆 京 垓）。ここは名前を引き込むだけ
using chaos::ShortNum;using chaos::shortNum;
// ---- 魚。6 層（浅い → 深い）。層ごとに群れる魚・跳ねる魚・珍しい魚（種は species.hpp の番号。絵は kind の 4 種）
inline constexpr uint8_t kSchool[LayerCount][4]={{0,16,10,22},{25,6,19,45},{1,32,29,46},{26,30,31,8},{12,34,35,24},{14,40,41,13}};
inline constexpr uint8_t species_kind(unsigned id){return id<SpeciesCount?chaos::species[id].kind:0;}
inline constexpr uint8_t kJumper[LayerCount][3]={{5,21,17},{18,44,2},{7,15,23},{39,27,33},{37,3,42},{38,43,11}};
inline constexpr uint8_t kRare[LayerCount]={PierExclusive,BuoyExclusive,20,9,28,47};   // 各層の珍しい魚（金のキス・輪のタイ・葉のドラゴン …）。跳ねる魚の 5 分の 1（霧・寄せ餌で増える）
inline constexpr uint8_t kUrchinSp[LayerCount]={24,24,24,24,34,40},kRaySp[LayerCount]={26,26,26,31,41,41},kBruteSp[LayerCount]={4,4,4,11,38,14},kGlowSp[LayerCount]={3,3,3,35,13,14};   // 結晶ウニ（層 IV〜）・回路エイ（層 III〜）・大物（層 II〜）・光る魚の種
inline constexpr uint16_t kLayerBase[LayerCount]={10,18,32,60,140,400};
inline constexpr uint8_t kKindMul[4]={2,3,4,8};   // /2
inline constexpr uint16_t kMotionPct[6]={100,200,300,250,500,300};   // 動きごとの値の倍率（%）。群れ 1・跳ねる 2・結晶ウニ 3・回路エイ 2.5・大物 5・光る 3
constexpr int ChestLootParts=4;   // 宝箱の中身の種類: 0〜3=素材（星船合金・データ結晶・冷却材・生体ゲル）・4=部品
struct SeaFish{
 int16_t x=0,y=0,baseY=0,home=0;int8_t vx=0;uint8_t species=0,kind=0,layer=0,motion=0,period=1,phase=0,scatter=0;bool hooked=false,chest=false,slipped=false,hidden=false,glow=false;
 uint16_t value=0;
};
struct Hooked{uint8_t species=0,kind=0,layer=0,motion=0;bool chest=false,glow=false;uint8_t lootKind=0,lootN=0;uint16_t value=0;uint32_t mulN=1;int16_t ox=0,oy=0;   // ox,oy: 針からのずれ（針に掛かっている間の見せ方）・lootKind/N: 宝箱の中身（ChestLootParts=部品）
 int16_t sx=0;uint8_t launch=0;uint8_t state=0;uint16_t at=0;uint32_t paid=0;};   // at: 弾けた・落ちたコマ（phaseTick）・paid: 弾いた魚の代金   // 水面: sx=跳ねる横位置・launch=打ち上げのコマ・state 0 待ち 1 空中 2 弾けた 3 落ちた
struct Result{uint32_t catches=0,popped=0,species=0,chests=0,deepest=0,bestCombo=0,fish=0,swarm=0,herd=0;uint64_t coins=0,xp=0,speciesMask=0;std::array<uint16_t,4> byKind{};std::array<uint16_t,4> mats{};uint16_t parts=0;bool any()const{return catches>0||swarm>0;}};   // F3: swarm=網でまとめて掛けた魚の数（fish に含む）   // fish=宝箱を除く魚の数（海の残りから引く）・mats/parts=宝箱の中身の合計
struct Session{
 Phase phase=Phase::Ready;uint32_t tick=0,phaseTick=0;Effects fx{};Env env{};uint64_t rng=0;
 int hx=StartX,hy=0,dir=0;int slipLeft=0;
 std::array<SeaFish,MaxFish> fish{};int fishCount=0;
 std::array<Hooked,MaxCatch> hooked{};int hookedCount=0;
 int fishHooked=0;int combo=0,lastPop=-1000,deepest=0,popIndex=0;uint64_t popped=0,coins=0;int bestCombo=0;
 Result result{};bool settled=false;uint8_t events=0;uint32_t castCount=0;
 // F3: 網でまとめて掛けた群れ。swarmN=匹数・swarmSwept=画面から消えた魚の数・sweepLo/Hi=痺れた層の画素（深さ）・sweepAt=痺れた tick・swarmPaid=売ったか
 uint64_t herdExtra=0,swarmN=0,swarmValue=0,swarmCoins=0,sweptMask=0;uint32_t sweepAt=0;int swarmSwept=0,sweepLo=0,sweepHi=0;bool swarmPaid=false;std::array<uint16_t,4> sweptKind{};
 static constexpr int SwarmAt=10,SwarmTicks=34;   // Splash の始まりから SwarmAt コマで群れが水面に上がり、SwarmTicks コマ数が勢いよく増える
 uint32_t next(){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;return uint32_t(rng>>16);}
 int range(int a,int b){return a+int(next()%uint32_t(b-a+1));}
 uint8_t takeEvents(){uint8_t e=events;events=0;return e;}
 void start(uint64_t seed,Levels lv,const Bonus&bonus=Bonus{},const Env&e=Env{}){
  fx=effects(lv,bonus);env=e;rng=seed*0x9E3779B97F4A7C15ULL+0x1234567ULL;if(!rng)rng=1;for(int i=0;i<4;i++)next();
  phase=Phase::Drop;tick=phaseTick=0;hx=StartX;hy=0;dir=0;slipLeft=fx.slip;hookedCount=0;fishHooked=0;herdExtra=swarmN=swarmValue=swarmCoins=sweptMask=0;sweepAt=0;swarmSwept=0;sweepLo=sweepHi=0;swarmPaid=false;sweptKind={};combo=0;lastPop=-1000;deepest=0;popIndex=0;popped=0;coins=0;bestCombo=0;result=Result{};settled=false;events=EvCast;
  spawn();
 }
int layerCount[LayerCount]{};
 // 1 匹置く。valueLayer=値の層（嵐で深い層の魚が浅く上がるとき、魚の層の値で売れる）。層ごとの数の上限 layerCap を超えたら置かない
 SeaFish* add(int layer,int motion,int species,int x,int y,int vx,int period=1,int phase=0,int valueLayer=-1,int layerCap=MaxFish){
  if(fishCount>=MaxFish||layerCount[layer]>=layerCap)return nullptr;if(valueLayer<0)valueLayer=layer;
  SeaFish f;f.x=int16_t(x);f.y=f.baseY=int16_t(y);f.home=int16_t(x);f.vx=int8_t(vx);f.species=uint8_t(species);f.kind=species_kind(species);f.layer=uint8_t(layer);f.motion=uint8_t(motion);f.period=uint8_t(period);f.phase=uint8_t(phase);
  f.glow=motion==int(Motion::Glow);f.value=uint16_t(std::min<int>(65535,int(int64_t(kLayerBase[valueLayer])*kKindMul[f.kind]/2*kMotionPct[motion]/100*(1000+fx.layerPermille[size_t(valueLayer)])/1000)));++layerCount[layer];fish[fishCount]=f;return &fish[fishCount++];
 }
 void spawn(){
  fishCount=0;fish={};for(int&c:layerCount)c=0;
  const int layers=std::clamp(env.layers,1,LayerCount),cap=std::max(8,MaxFish/layers),pm=env.spawnPermille;const bool storm=env.weather==WxStorm,rain=env.weather==WxRain;
  const int rare=std::clamp(200+env.rarePermille,0,900);
  for(int l=0;l<layers;l++){
   const int y0=l*LayerH+18,y1=l*LayerH+LayerH-14;
   auto pick=[&]{int sl=l;if(storm&&next()%100<45)sl=std::min(LayerCount-1,l+2);return sl;};   // 嵐: 深い層の魚が浅くへ上がる（値は魚の層のまま）
   // 宝箱（群れに混ざる）
   if(env.chestPermille>0&&int(next()%1000)<env.chestPermille){SeaFish*c=add(l,int(Motion::School),0,range(30,FieldW-30),range(y0,y1),0,40,0,l,cap);if(c){c->chest=true;c->vx=0;c->value=uint16_t(std::min<int>(65535,kLayerBase[l]*20));}}
   // 動きの癖のある魚（層ごと）
   if(l>=3){add(l,int(Motion::Urchin),kUrchinSp[l],range(30,FieldW-30),range(y0+10,y1-10),0,range(60,84),range(0,59),l,cap);if(l>=4&&pm>=1500)add(l,int(Motion::Urchin),kUrchinSp[l],range(30,FieldW-30),range(y0+10,y1-10),0,range(60,84),range(0,59),l,cap);}
   if(l>=2)add(l,int(Motion::Ray),kRaySp[l],range(30,FieldW-30),range(y0+8,y1-8),next()&1?1:-1,1,0,l,cap);
   if(l>=1&&(storm||int(next()%100)<20+5*l))add(l,int(Motion::Brute),kBruteSp[l],range(30,FieldW-30),range(y0+10,y1-10),next()&1?2:-2,1,0,l,cap);
   {int glows=(l>=4?1:0)+(env.night?1:0);for(int g=0;g<glows;g++)add(l,int(Motion::Glow),kGlowSp[l],range(30,FieldW-30),range(y0+8,y1-8),next()&1?1:-1,range(40,70),range(0,39),l,cap);}
   // 跳ねる魚
   const int jumpers=std::max(2,(3*pm+500)/1000);
   for(int j=0;j<jumpers;j++){int sl=pick();int sp=int(next()%1000)<rare?kRare[sl]:kJumper[sl][next()%3];add(l,int(Motion::Jumper),sp,range(20,FieldW-20),range(y0+(l==0?44:14),y1),next()&1?1:-1,range(26,45),range(0,44),sl,cap);}
   // 群れ
   const int groups=std::max(1,(pm+500)/1000);
   for(int g=0;g<groups;g++){
    int sl=pick();int sp=kSchool[sl][next()%4],n=(4+int(next()%4))*env.schoolPermille/1000,gy=range(y0,y1),gx=range(0,FieldW-1),spd=1+int(next()%2),v=(next()&1?1:-1)*spd*(rain?2:1);   // 風雨: 群れが横に速い
    for(int i=0;i<n;i++)add(l,0,sp,gx+(v>0?-i*20:i*20),gy+range(-8,8),v,std::abs(v),0,sl,cap);
   }
  }
  // 海の残りが画面の魚より少ないなら、画面の魚も減らす（残りが 0 なら海は空）
  if(env.seaLeft==0){fish={};fishCount=0;}
  else if(env.seaLeft<uint64_t(fishCount)){int keep=int(env.seaLeft),n=0,m=0;for(int i=0;i<fishCount;i++){if(fish[i].chest||m<keep){fish[n++]=fish[i];if(!fish[n-1].chest)++m;}}for(int i=n;i<fishCount;i++)fish[i]=SeaFish{};fishCount=n;}
 }
// 魚のいまの位置（動きの決まり）。群れ=横切る・跳ねる=ときどき跳ぶ・結晶ウニ=消えては別の所に出る・回路エイ=針を避ける・大物=横切って群れを散らす（scatterPass）・光る魚=ゆっくり漂う
 static uint32_t hash2(uint32_t a,uint32_t b){uint32_t h=a*2654435761u^(b+0x9e3779b9u)*40503u;h^=h>>15;h*=2246822519u;h^=h>>13;return h;}
 void moveFish(SeaFish&f){
  if(f.hooked)return;
  switch(Motion(f.motion)){
  case Motion::School:{if(f.scatter&&--f.scatter==0)f.vx=int8_t((f.vx<0?-1:1)*std::max<int>(1,f.period));
   f.x=int16_t(f.x+f.vx);if(f.x<-30)f.x=int16_t(FieldW+30);else if(f.x>FieldW+30)f.x=-30;break;}
  case Motion::Jumper:{int t=int((tick+f.phase)%f.period);if(t<14){f.y=int16_t(f.baseY-(t*(14-t))*40/49);f.x=int16_t(f.x+f.vx*2);if(f.x<10||f.x>FieldW-10)f.vx=int8_t(-f.vx);}else f.y=f.baseY;break;}
  case Motion::Urchin:{const uint32_t per=std::max<int>(8,f.period),t=(tick+f.phase)%per,cyc=(tick+f.phase)/per;
   f.hidden=t>=per*2/3;f.x=int16_t(30+hash2(cyc,uint32_t(f.home)+uint32_t(f.baseY))%(FieldW-60));f.y=int16_t(f.baseY+int((t%12)<6?(t%6):(6-t%6))-3);break;}
  case Motion::Ray:{
   bool avoid=(phase==Phase::Drop||phase==Phase::Reel)&&std::abs(f.y-hy)<70&&std::abs(f.x-hx)<80;
   if(avoid){int d=f.x>=hx?1:-1;f.x=int16_t(std::clamp(f.x+d*3,12,FieldW-12));}   // 針から横へ逃げる（壁際では逃げ場がなく掛かる）
   else{f.x=int16_t(f.x+f.vx);if(f.x<12||f.x>FieldW-12){f.vx=int8_t(-f.vx);f.x=int16_t(std::clamp<int>(f.x,12,FieldW-12));}}break;}
  case Motion::Brute:{f.x=int16_t(f.x+f.vx);if(f.x<14||f.x>FieldW-14){f.vx=int8_t(-f.vx);f.x=int16_t(std::clamp<int>(f.x,14,FieldW-14));}f.y=int16_t(f.baseY+int((tick/6+f.phase)%8<4?0:2));break;}
  case Motion::Glow:{if((tick&1)==0){f.x=int16_t(f.x+f.vx);if(f.x<20||f.x>FieldW-20){f.vx=int8_t(-f.vx);f.x=int16_t(std::clamp<int>(f.x,20,FieldW-20));}}
   int t=int((tick+f.phase)%std::max<int>(8,f.period))*16/std::max<int>(8,f.period);f.y=int16_t(f.baseY+(t<8?t:16-t)-4);break;}
  }
 }
 // 大物が通ると、近くの群れの魚は散る（向きを変えて速く逃げる）
 void scatterPass(){
  for(int b=0;b<fishCount;b++){const SeaFish&B=fish[b];if(B.hooked||B.motion!=int(Motion::Brute))continue;
   for(int i=0;i<fishCount;i++){SeaFish&f=fish[i];if(f.hooked||f.motion!=int(Motion::School)||f.scatter)continue;
    if(std::abs(f.x-B.x)<22&&std::abs(f.y-B.y)<18){f.vx=int8_t((f.x>=B.x?1:-1)*3);f.scatter=16;}}}
 }
 // ソナーの寄せ（引き上げの間）: 針の近く（横 140・縦 90 画素）の魚が針へ寄る（回路エイと結晶ウニは除く）
 void sonarPull(){
  for(int i=0;i<fishCount;i++){SeaFish&f=fish[i];if(f.hooked||f.hidden||f.motion==int(Motion::Ray)||f.motion==int(Motion::Urchin)||std::abs(f.y-hy)>90)continue;int dx=hx-f.x;if(dx==0||std::abs(dx)>140)continue;f.x=int16_t(f.x+(dx>0?1:-1)*std::min(fx.sonar,std::abs(dx)));}
 }
 void animate(){for(int i=0;i<fishCount;i++)moveFish(fish[i]);scatterPass();if(fx.sonar&&phase==Phase::Reel)sonarPull();}
 bool touches(const SeaFish&f)const{if(f.hidden)return false;const int big=f.motion==int(Motion::Brute)?8:0,r=fx.hookRadius+(phase==Phase::Reel?fx.reach:0);return std::abs(f.x-hx)<=r+16+big&&std::abs(f.y-hy)<=r+8+big;}   // 泡の網: 引き上げの間は掛かる範囲が広がる
// 針に掛ける。上限と海の残りまで（宝箱は海の魚に数えない）
 bool hookFish(SeaFish&f,bool force=false){
  const uint64_t used=uint64_t(fishHooked)+herdExtra+swarmN;
  if(hookedCount>=(force?MaxCatch:fx.catchCap)||(!f.chest&&used>=env.seaLeft))return false;
  Hooked c;c.species=f.species;c.kind=f.kind;c.layer=f.layer;c.motion=f.motion;c.chest=f.chest;c.glow=f.glow;c.value=f.value;int i=hookedCount;
  if(f.chest){uint32_t r=next()%1000;   // 宝箱の中身: 8 割は素材（星船合金 35・データ結晶 25・冷却材 25・生体ゲル 15）・2 割は部品
   if(r<800){uint32_t m=next()%100;c.lootKind=uint8_t(m<35?0:m<60?1:m<85?2:3);c.lootN=uint8_t(1+f.layer/2+int(next()%3));}
   else{c.lootKind=ChestLootParts;c.lootN=uint8_t(1+int(next()%2)+(f.layer>=3?1:0));}}
  else{const uint64_t n=std::min<uint64_t>(std::max<uint32_t>(1,fx.herd),env.seaLeft-used);c.mulN=uint32_t(n);++fishHooked;herdExtra+=n-1;}   // 画面の魚 1 匹を herd 匹と数える（海の残りまで）。網の群れの数え方と同じ数（二重に掛けない）
  c.ox=int16_t(((i%5)-2)*13);c.oy=int16_t(12+(i/5)*9+(i%2)*4);hooked[hookedCount++]=c;f.hooked=true;return true;
 }
 // 1 コマ。dir: -1 左・0 なし・1 右（タッチ・ボタン）
 void step(int d){
  dir=std::clamp(d,-1,1);++tick;++phaseTick;
  if(phase==Phase::Drop||phase==Phase::Reel)animate();
  if(phase==Phase::Drop){
   hx=std::clamp(hx+dir*5,8,FieldW-8);hy+=fx.dropSpeed;deepest=std::max(deepest,hy);
   bool hit=false;
   for(int i=0;i<fishCount;i++){SeaFish&f=fish[i];if(f.hooked||f.slipped||!touches(f))continue;
    if(slipLeft>0){--slipLeft;f.slipped=true;continue;}   // すべり針: 最初に触れた魚を 1 回だけすり抜ける
    if(hookFish(f))hit=true;}
   if(hit||hy>=fx.depthCap||int(phaseTick)>=DropLimit){if(hit)events|=EvHook;phase=Phase::Reel;phaseTick=0;hy=std::min(hy,MaxDepth);fireBulk();}
  }else if(phase==Phase::Reel){
   hx=std::clamp(hx+dir*5,8,FieldW-8);hy-=fx.reelSpeed;
   bool hit=false;for(int i=0;i<fishCount;i++){SeaFish&f=fish[i];if(f.hooked||f.slipped||!touches(f))continue;if(hookFish(f))hit=true;}
   if(hit)events|=EvHook;
   if(hy<=0||int(phaseTick)>=ReelLimit){hy=0;beginSplash();}
  }else if(phase==Phase::Splash){stepSplash();}
 }
 // 網でまとめて掛ける（電磁の網=針のいる層・重力の井戸=その上下 3 層・牽引光=全層）。引き上げの始まりに、その層にいる魚を全部痺れさせて 1 つの群れにする。
 // 画面の魚 1 匹が swarmMul 匹を表す（描く魚は MaxFish まで・それを超える分は群れの塊の絵と数字）。宝箱は上限を無視して針に掛かる。海の残りを超えない
 void fireBulk(){
  if(fx.bulkLayers<=0||fx.swarmMul<=0)return;
  const int layers=std::clamp(env.layers,1,LayerCount);const int hl=std::clamp(hy/LayerH,0,layers-1);int lo,hi;
  if(fx.bulkLayers>=layers){lo=0;hi=layers-1;}
  else if(fx.bulkLayers==1)lo=hi=hl;
  else{lo=hl-fx.bulkLayers/2;hi=lo+fx.bulkLayers-1;if(lo<0){hi-=lo;lo=0;}if(hi>layers-1){lo-=hi-(layers-1);hi=layers-1;}lo=std::max(lo,0);}
  const uint64_t room=env.seaLeft>uint64_t(fishHooked)+herdExtra?env.seaLeft-uint64_t(fishHooked)-herdExtra:0;
  for(int i=0;i<fishCount;i++){SeaFish&f=fish[i];if(f.hooked||f.layer<lo||f.layer>hi)continue;
   if(f.chest){hookFish(f,true);continue;}
   uint64_t n=std::min<uint64_t>(uint64_t(fx.swarmMul),room-swarmN);if(n==0)break;
   swarmN+=n;swarmValue+=uint64_t(f.value)*n;f.hooked=true;++swarmSwept;sweptMask|=uint64_t(1)<<f.species;++sweptKind[f.kind&3];}
  sweepLo=lo*LayerH;sweepHi=(hi+1)*LayerH;sweepAt=tick;if(swarmSwept)events|=EvSweep;
 }
 void beginSplash(){
  phase=Phase::Splash;phaseTick=0;combo=0;lastPop=-1000;popIndex=0;
  int n=hookedCount;if(!n&&!swarmN){finish();return;}
  int stagger=std::max(1,std::min(4,40/std::max(1,n)));
  for(int i=0;i<n;i++){Hooked&c=hooked[i];c.launch=uint8_t(std::min(250,i*stagger));c.state=0;int spread=std::min(150,n*9);c.sx=int16_t(std::clamp(hx+(n>1?(i*2*spread/(n-1)-spread):0),24,FieldW-24));}
 }
 int airborne()const{int best=-1;for(int i=0;i<hookedCount;i++)if(hooked[i].state==1){best=i;break;}return best;}   // 一番早く打ち上げた魚（着水が近い）
 uint64_t sellOf(const Hooked&c,int comboNow,bool tapped)const{
  uint64_t v=uint64_t(c.value)*c.mulN*fx.sellPermille/1000;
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
  if(swarmN>0){   // 群れの塊が水面に上がって売れる（タップ不要）。そのあと数が勢いよく増える
   if(!swarmPaid){if(int(phaseTick)>=SwarmAt){swarmPaid=true;swarmCoins=swarmValue*fx.sellPermille/1000;coins+=swarmCoins;events|=EvPop;}else open=true;}
   if(int(phaseTick)<SwarmAt+SwarmTicks)open=true;
  }
  for(int i=0;i<hookedCount;i++){Hooked&c=hooked[i];
   if(c.state==0){if(int(phaseTick)>=c.launch){c.state=1;}else{open=true;continue;}}
   if(c.state==1){if(int(phaseTick)>=c.launch+AirTicks){c.state=3;c.at=uint16_t(phaseTick);uint64_t v=sellOf(c,0,false);c.paid=uint32_t(std::min<uint64_t>(v,0xffffffffu));coins+=v;combo=0;events|=EvLand;}else open=true;}
  }
  if(!open)finish();
 }
 void finish(){
  Result r;r.catches=uint32_t(hookedCount);r.fish=uint32_t(fishHooked);r.herd=uint32_t(std::min<uint64_t>(herdExtra,0xffffffffu));r.popped=uint32_t(popped);r.deepest=uint32_t(deepest);r.bestCombo=uint32_t(bestCombo);
  for(int i=0;i<hookedCount;i++){const Hooked&c=hooked[i];if(c.chest){++r.chests;if(c.lootKind==ChestLootParts)r.parts=uint16_t(std::min<int>(65535,r.parts+c.lootN));else r.mats[c.lootKind&3]=uint16_t(std::min<int>(65535,r.mats[c.lootKind&3]+c.lootN));continue;}r.speciesMask|=uint64_t(1)<<c.species;++r.byKind[c.kind&3];}
  r.swarm=uint32_t(std::min<uint64_t>(swarmN,0xffffffffu));r.fish=uint32_t(std::min<uint64_t>(uint64_t(fishHooked)+herdExtra+swarmN,0xffffffffu));r.speciesMask|=sweptMask;for(int k=0;k<4;k++)r.byKind[k]=uint16_t(std::min<int>(65535,r.byKind[k]+sweptKind[k]));
  for(int s=0;s<50;s++)r.species+=uint32_t(r.speciesMask>>s&1);
  uint64_t total=coins;
  if(r.species>=3&&fx.kindsBonus)total+=total*uint64_t(fx.kindsBonus)/1000;   // 1 投で 3 種以上: 種類の上乗せ（市場の段 4〜）
  total=mulPermille(total,fx.yieldPermille);
  r.coins=total;
  r.xp=(uint64_t(r.catches)+uint64_t(r.swarm)/100+uint64_t(r.species)*2+uint64_t(r.deepest)/100+uint64_t(r.bestCombo)/2+uint64_t(r.chests)*5)*fx.xpPermille/1000;
  result=r;phase=Phase::Done;phaseTick=0;events|=EvDone;++castCount;
 }
 // 画面用: 魚の見える位置（跳ねる魚は動きの途中）。針に掛かった魚は針のまわり
 int hookTop()const{return hy;}
};
}
