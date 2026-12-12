#pragma once
// スキル・経験と段・星の記憶（転生）・桁で伸びるお金（WORLD_PLAN 6b・6c「スキルの採用とインフレ感」）。
// 画面・保存・時計に依存しない純粋な決まり。効果は dive3::Bonus と fish2::Bonus に足して、潜水 effects()・釣り effects() の 1 か所から効かせる。
//
// 経験と段
//  - 段 1 から。段 L → L+1 に要る経験 need(L) = 3000 を 1.15 倍ずつ（整数・切り捨て）。段の上限は無し（64bit の天井で LevelMax=240）。経験は 64bit（積み上げ）。
//  - 入る経験 = 生の量（獲物の値・深さ・コンボ・区の番号）× growth(段) × 倍率 / XpDiv。growth(L) = 3000 × 1.15^(0.85×(L-1))。段が上がるほど 1 回で入る量も桁で増える。
// スキル: 5 本の木 × 根元（段を重ねられる・上限なし）・奥（上限あり）・奥義（1 段）＋ 星の記憶で開く上位 3 つ。点 = 段 1 つで 1・10 段ごとに追加で 1。
// 星の記憶: 海のリセット（7 日目の帰還・Lost）で、その海の稼ぎの対数に応じて得る。1 つにつき 経験・売値・釣果 +2%（掛け算）。
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "rig.hpp"
#include "fishing2.hpp"
namespace chaos::sk {
// ---- 経験と段
constexpr int LevelMax=240;               // 64bit の積み上げ経験に収まる段の天井（1.15 倍の列で約 6.4e18）
constexpr uint64_t NeedBase=3000;          // 段 1 → 2 に要る経験
constexpr double XpDiv=50.0,GrowthExp=0.78;
struct XpTable{std::array<uint64_t,LevelMax+2> need{},cum{};std::array<double,LevelMax+2> growth{};};
inline const XpTable& xpTable(){
 static const XpTable t=[]{XpTable x;x.need[1]=NeedBase;for(int l=2;l<=LevelMax;l++)x.need[size_t(l)]=x.need[size_t(l-1)]*115/100;
  x.cum[1]=0;for(int l=1;l<=LevelMax;l++)x.cum[size_t(l+1)]=x.cum[size_t(l)]+x.need[size_t(l)];
  for(int l=1;l<=LevelMax;l++)x.growth[size_t(l)]=double(NeedBase)*std::pow(1.15,GrowthExp*(l-1));return x;}();
 return t;
}
inline uint64_t needXp(int level){level=std::clamp(level,1,LevelMax);return xpTable().need[size_t(level)];}   // 段 level → level+1 に要る経験
inline uint64_t xpToReach(int level){level=std::clamp(level,1,LevelMax+1);return xpTable().cum[size_t(level)];}      // 段 level に着くまでの積み上げ経験
inline int levelOf(uint64_t xp){const auto&t=xpTable();int lo=1,hi=LevelMax;while(lo<hi){int mid=(lo+hi+1)/2;if(t.cum[size_t(mid)]<=xp)lo=mid;else hi=mid-1;}return lo;}
inline uint64_t xpMax(){return xpToReach(LevelMax+1)-1;}   // 持てる経験の上限（段 LevelMax の上端）
struct Progress{int level=1;uint64_t into=0,need=0;};   // 段・その段の中の経験・次の段までの量
inline Progress progressOf(uint64_t xp){Progress p;p.level=levelOf(xp);p.into=xp-xpToReach(p.level);p.need=needXp(p.level);return p;}
inline double ratioIn(uint64_t xp){auto p=progressOf(xp);return p.need?double(p.into)/double(p.need):0;}
inline uint64_t satU64(double v){return !(v>0)?0:v>=1.8446744073709552e19?~uint64_t(0):uint64_t(v);}
inline uint64_t addSat(uint64_t a,uint64_t b){return a>~b?~uint64_t(0):a+b;}
inline uint64_t addXp(uint64_t xp,uint64_t add){return std::min(xpMax(),addSat(xp,add));}
// 点（段 1 つで 1・10 段ごとに追加で 1）
inline int pointsTotal(int level){level=std::max(1,level);return (level-1)+level/10;}
// 潜水 1 回の生の経験量。獲物の値（dive3 の値 30/90/120/400）・星のかけら・隠し部屋・深さ（区の番号 0..11）・コンボ・ちょうど
struct DiveIn{uint64_t value=0;uint32_t shards=0,secrets=0,deepest=0,bestChain=0,perfects=0;};
inline double diveRaw(const DiveIn&d){
 double base=(double(d.value)+d.shards*10.0+d.secrets*50.0)/10.0;
 return base*(1+0.15*std::min<double>(d.deepest,40))*(1+0.04*std::min<double>(d.bestChain,10))*(1+0.02*std::min<double>(d.perfects,20));
}
// 入る経験（生の量 → 積み上げ）。倍率 mul はスキル・星の記憶（Fx::xpMul）
inline uint64_t xpGain(double raw,int level,double mul){
 level=std::clamp(level,1,LevelMax);return satU64(raw*xpTable().growth[size_t(level)]*mul/XpDiv);
}
// 段の恩恵: 段 1 つにつき売値・釣果が ×1.06（段 12 で ×1.9・段 35 で ×7・段 126 で ×約 1,500）。スキルや星の記憶とは別に、遊ぶほど桁が上がる土台
inline double levelSellMul(int level){return std::pow(1.06,std::max(0,level-1));}
// ---- 値段の膨らみ。段 12 まではそのまま（序盤の値段は変えない）・それ以降 1 段ごとに ×1.12
inline double priceMul(int level){return level<=12?1.0:std::pow(1.12,level-12);}
inline uint64_t scalePrice(uint64_t base,int level){return satU64(double(base)*priceMul(level));}
// 振り直しの値段（回数に応じて指数・段の膨らみも掛かる）
inline uint64_t respecCost(uint32_t respecs,int level){return satU64(500.0*std::pow(2.0,std::min<uint32_t>(respecs,50))*priceMul(level));}
// ---- スキル
enum Tree:uint8_t{T_DIVE=0,T_FISH,T_TRADE,T_EXPLORE,T_STAR,TreeCount};
enum Kind:uint8_t{K_ROOT=0,K_MID,K_OUGI,K_MEMORY};
// 効果の種類（Fx の入れ先）
enum Eff:uint8_t{
 E_AIR,E_POWER,E_THRIFT,E_BASKET,E_FIN,E_DIVE_OUGI,
 E_YIELD,E_HOOK,E_CATCH,E_SLIP,E_COMBO,E_FISH_OUGI,
 E_SELL,E_REQUEST,E_MARKET,E_SEATS,E_PREMIUM,E_TRADE_OUGI,
 E_XP,E_LIGHT,E_BEACON,E_TREASURE,E_BREATH,E_EXPLORE_OUGI,
 E_STARPRICE,E_MEMGAIN,E_REACH,E_RARE,E_XPSTAR,E_STAR_OUGI,
 E_MEMMUL,E_SELLPOW,E_AUTO};
// mulBase>0: 段ごとに ×mulBase（掛け算・「×1.10 → ×1.21」）。0: 段ごとに per ずつ足す（disp 倍して「+n」と見せる）
struct Def{uint8_t tree,kind;uint16_t cap;uint8_t cost,needRoot;uint16_t needMem;uint8_t eff;double mulBase,per,disp;};
constexpr uint16_t Inf=0;   // cap 0 = 上限なし
inline constexpr Def kDefs[]={
 // ---- 潜水
 {T_DIVE,K_ROOT,Inf,1,0,0,E_AIR,0,9,1},          // 息が長い: 空気 +9/段
 {T_DIVE,K_MID,10,2,3,0,E_POWER,0,.3,100},        // ため泡が速い: 泡の力 +0.3 段/段（表示は 30%）
 {T_DIVE,K_MID,10,2,6,0,E_THRIFT,0,.2,100},       // 泡の節約
 {T_DIVE,K_MID,5,3,10,0,E_BASKET,0,.4,100},       // かごの枠（0.4 段/段・2 段で +0.8）
 {T_DIVE,K_MID,8,2,8,0,E_FIN,0,.5,100},           // 泳ぎが速い
 {T_DIVE,K_OUGI,1,8,20,0,E_DIVE_OUGI,0,1,1},      // 奥義: 時の泡
 // ---- 釣り
 {T_FISH,K_ROOT,Inf,1,0,0,E_YIELD,1.08,0,1},      // 釣果の腕: 釣果 ×1.08/段
 {T_FISH,K_MID,10,2,3,0,E_HOOK,0,.5,1},           // 針が大きい: あたり +0.5 画素/段
 {T_FISH,K_MID,10,2,6,0,E_CATCH,0,1,1},           // 掛かる数 +1/段
 {T_FISH,K_MID,3,3,10,0,E_SLIP,0,1,1},            // すべり針: 外れても 1 回ずつ掛け直す
 {T_FISH,K_MID,10,2,8,0,E_COMBO,0,15,1},          // コンボが切れにくい: 伸び +15‰/段
 {T_FISH,K_OUGI,1,8,20,0,E_FISH_OUGI,0,1,1},      // 奥義: 層を寄せる
 // ---- 商い
 {T_TRADE,K_ROOT,Inf,1,0,0,E_SELL,1.10,0,1},      // 売値 ×1.10/段
 {T_TRADE,K_MID,10,2,3,0,E_REQUEST,1.25,0,1},     // 求むの礼金 ×1.25/段
 {T_TRADE,K_MID,10,2,6,0,E_MARKET,0,80,1},        // 釣りの市場 売値 +80‰/段
 {T_TRADE,K_MID,6,2,8,0,E_SEATS,0,1,1},           // 店の席 +1/段
 {T_TRADE,K_MID,10,2,8,0,E_PREMIUM,1.05,0,1},     // 看板の皿 ×1.05/段
 {T_TRADE,K_OUGI,1,8,20,0,E_TRADE_OUGI,0,1,1},    // 奥義: 大商い（売値 ×2）
 // ---- 探索
 {T_EXPLORE,K_ROOT,Inf,1,0,0,E_XP,1.06,0,1},     // 見聞: 経験 ×1.06/段
 {T_EXPLORE,K_MID,10,2,3,0,E_LIGHT,0,.3,100},     // 灯りの円
 {T_EXPLORE,K_MID,5,2,6,0,E_BEACON,0,6,1},        // 空気だまり +6/段
 {T_EXPLORE,K_MID,10,2,8,0,E_TREASURE,1.15,0,1},  // 宝の勘: 宝 ×1.15/段
 {T_EXPLORE,K_MID,6,3,10,0,E_BREATH,0,.4,100},    // 呼吸が深い
 {T_EXPLORE,K_OUGI,1,8,20,0,E_EXPLORE_OUGI,0,1,1},// 奥義: 構造物の地図
 // ---- 星の感応
 {T_STAR,K_ROOT,Inf,1,0,0,E_STARPRICE,1.12,0,1},  // 星の共鳴: 星ものの値 ×1.12/段
 {T_STAR,K_MID,10,2,3,0,E_MEMGAIN,0,5,1},         // 記憶の導き: 星の記憶の獲得 +5%/段
 {T_STAR,K_MID,6,2,6,0,E_REACH,0,.4,100},         // 星の手: 泡の距離
 {T_STAR,K_MID,5,3,8,0,E_RARE,0,60,1},            // 結晶の共鳴: 珍しい魚 +6%/段
 {T_STAR,K_MID,10,2,8,0,E_XPSTAR,1.05,0,1},       // 星の導き: 経験 ×1.05/段
 {T_STAR,K_OUGI,1,8,20,0,E_STAR_OUGI,0,1,1},      // 奥義: 核の光（経験 ×1.5・売値 ×1.5）
 // ---- 星の記憶で開く上位（倍率の倍率・自動化）。cost 3・星の記憶の数で開く
 {T_STAR,K_MEMORY,10,3,0,10,E_MEMMUL,0,.2,100},  // 記憶の記憶: 星の記憶 1 つの効きが +20%/段
 {T_STAR,K_MEMORY,20,3,0,40,E_SELLPOW,1.25,0,1}, // 無限の商い: 売値 ×1.25/段
 {T_STAR,K_MEMORY,10,3,0,150,E_AUTO,0,.5,100},   // 自動の網: 留守の釣果 +50%/段
};
constexpr int SkillCount=int(sizeof(kDefs)/sizeof(kDefs[0]));
using Levels=std::array<uint16_t,SkillCount>;
inline const Def& def(int i){return kDefs[std::clamp(i,0,SkillCount-1)];}
inline int rootOf(int tree){for(int i=0;i<SkillCount;i++)if(kDefs[i].tree==tree&&kDefs[i].kind==K_ROOT)return i;return 0;}
// 画面の頁（◀▶）: 0〜4 = 木（潜水・釣り・商い・探索・星の感応。奥義まで 6 つ）・5 = 星の記憶で開く上位（3 つ）。slot は頁の中の並び
constexpr int PageCount=6;
inline int pageAt(int page,int slot){int n=0;for(int i=0;i<SkillCount;i++){const bool mem=kDefs[i].kind==K_MEMORY;if(page==5?mem:(!mem&&kDefs[i].tree==page)){if(n==slot)return i;++n;}}return -1;}
inline int pageSize(int page){int n=0;while(pageAt(page,n)>=0)++n;return n;}
constexpr uint16_t LevelCap=65000;   // 上限なしのスキルの保存上の天井（uint16）
inline int capOf(int i){const Def&d=def(i);return d.cap?d.cap:LevelCap;}
inline int spent(const Levels&l){int s=0;for(int i=0;i<SkillCount;i++)s+=int(l[size_t(i)])*def(i).cost;return s;}
inline bool unlocked(const Levels&l,uint32_t memories,int i){const Def&d=def(i);if(d.kind==K_MEMORY)return memories>=d.needMem;return d.kind==K_ROOT||l[size_t(rootOf(d.tree))]>=d.needRoot;}
// 1 段上げられるか（点・上限・開いているか）
inline bool canRaise(const Levels&l,uint32_t memories,int playerLevel,int i){
 if(i<0||i>=SkillCount)return false;return l[size_t(i)]<capOf(i)&&unlocked(l,memories,i)&&spent(l)+def(i).cost<=pointsTotal(playerLevel);
}
inline int pointsLeft(const Levels&l,int playerLevel){return pointsTotal(playerLevel)-spent(l);}
// 保存の検査: 段が上限以内・使った点が持てる点以内・開いていないスキルは 0
inline bool validLevels(const Levels&l,uint32_t memories,int playerLevel){
 for(int i=0;i<SkillCount;i++){if(l[size_t(i)]>capOf(i))return false;if(l[size_t(i)]&&!unlocked(l,memories,i))return false;}
 return spent(l)<=pointsTotal(playerLevel);
}
// ---- 効果の合算
struct Fx{
 double sellMul=1,starPriceMul=1,xpMul=1,requestMul=1,treasureMul=1,yieldMul=1,memGain=1,awayMul=1,memPer=.02;   // memPer: 星の記憶 1 つの効き（基準 +2%）
 int seats=0;
 dive3::Bonus dive;fish2::Bonus fish;
 bool diveOugi=false,fishOugi=false,tradeOugi=false,exploreOugi=false,starOugi=false;
};
inline double effectOf(int i,int level){const Def&d=def(i);return d.mulBase>0?std::pow(d.mulBase,level):d.per*level;}   // 掛け算なら ×、足し算なら足す量
// 星の記憶 n 個の倍率 = (1+memPer)^n
inline double memoryMul(uint32_t n,double per){return std::pow(1+per,double(n));}
inline Fx computeFx(const Levels&l,uint32_t memories){
 Fx f;auto L=[&](int i){return int(l[size_t(i)]);};
 for(int i=0;i<SkillCount;i++){
  const int lv=L(i);if(!lv)continue;const Def&d=def(i);const double v=effectOf(i,lv);
  switch(d.eff){
   case E_AIR:f.dive.airAdd+=float(v);break;
   case E_POWER:f.dive.lv[dive3::R_POWER]+=float(v);break;
   case E_THRIFT:f.dive.lv[dive3::R_THRIFT]+=float(v);break;
   case E_BASKET:f.dive.lv[dive3::R_BASKET]+=float(v);break;
   case E_FIN:f.dive.lv[dive3::R_FIN]+=float(v);break;
   case E_DIVE_OUGI:f.diveOugi=true;f.dive.lv[dive3::R_POWER]+=1.5f;f.dive.lv[dive3::R_REACH]+=1.f;f.dive.airAdd+=60;break;
   case E_YIELD:f.yieldMul*=v;break;
   case E_HOOK:f.fish.radius+=int(v);break;
   case E_CATCH:f.fish.cap+=int(v);break;
   case E_SLIP:f.fish.slip+=int(v);break;
   case E_COMBO:f.fish.comboStep+=int(v);f.fish.comboWindow+=lv/3;break;
   case E_FISH_OUGI:f.fishOugi=true;f.fish.depth+=150;f.fish.chestPermille+=100;f.fish.cap+=4;break;
   case E_SELL:f.sellMul*=v;break;
   case E_REQUEST:f.requestMul*=v;break;
   case E_MARKET:f.fish.sellPermille+=int(v);break;
   case E_SEATS:f.seats+=lv;break;
   case E_PREMIUM:f.sellMul*=v;break;
   case E_TRADE_OUGI:f.tradeOugi=true;f.sellMul*=2;break;
   case E_XP:f.xpMul*=v;break;
   case E_LIGHT:f.dive.lv[dive3::R_LIGHT]+=float(v);break;
   case E_BEACON:f.dive.beaconAdd+=float(v);break;
   case E_TREASURE:f.treasureMul*=v;break;
   case E_BREATH:f.dive.lv[dive3::R_REG]+=float(v);break;
   case E_EXPLORE_OUGI:f.exploreOugi=true;f.dive.lv[dive3::R_LIGHT]+=1.5f;f.treasureMul*=2;break;
   case E_STARPRICE:f.starPriceMul*=v;break;
   case E_MEMGAIN:f.memGain*=1+v/100;break;
   case E_REACH:f.dive.lv[dive3::R_REACH]+=float(v);break;
   case E_RARE:f.fish.rarePermille+=int(v);break;
   case E_XPSTAR:f.xpMul*=v;break;
   case E_STAR_OUGI:f.starOugi=true;f.xpMul*=1.5;f.sellMul*=1.5;break;
   case E_MEMMUL:f.memPer*=1+v;break;
   case E_SELLPOW:f.sellMul*=v;break;
   case E_AUTO:f.awayMul*=1+v;break;
  }
 }
 (void)memories;return f;
}
// 星の記憶（転生）の効き: 経験・売値・釣果 に掛かる倍率
inline double memMulOf(const Fx&f,uint32_t memories){return memoryMul(memories,f.memPer);}
// 売値の倍率（お金に掛ける）= スキル × 星の記憶。段の恩恵は含まない
inline double sellMulOf(const Fx&f,uint32_t memories){return f.sellMul*memMulOf(f,memories);}
inline double xpMulOf(const Fx&f,uint32_t memories){return f.xpMul*memMulOf(f,memories);}
inline double yieldMulOf(const Fx&f,uint32_t memories){return f.yieldMul*f.sellMul*memMulOf(f,memories);}
// ---- 星の記憶の獲得（転生）。その海の稼ぎ earned に対し 4×log10(1+earned/100)（切り捨て・稼ぎ 1,000 で 4・10 万で 12・1 億で 24・1 兆で 36）。Lost は半分。獲得スキルの倍率つき
inline uint32_t memoryGain(uint64_t earned,bool lost,double gainMul=1){
 double g=4*std::log10(1+double(earned)/100.0)*gainMul*(lost?.5:1);return uint32_t(std::min(1e6,std::floor(g)));
}
constexpr uint32_t MemoryMax=1000000;
// 経験の入口（潜水・釣り）が 1 回で何段上がったか、の表示用。xpBefore → xpAfter
struct LevelUp{int from=1,to=1;uint32_t points=0;bool any()const{return to>from;}};
inline LevelUp levelUp(uint64_t before,uint64_t after){LevelUp u;u.from=levelOf(before);u.to=levelOf(after);u.points=uint32_t(pointsTotal(u.to)-pointsTotal(u.from));return u;}
}
