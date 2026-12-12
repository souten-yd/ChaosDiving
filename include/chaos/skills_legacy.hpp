#pragma once
// 旧いスキル（V19〜V21 の経験・段・点・5 本の木）。保存の読み出しと、スキルツリー（skilltree.hpp）への移行（点→お金）だけに残す。ゲームの決まりには使わない。
// 経験と段は捨て、使っていた点は相当のお金へ戻す（refundCoins）。
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace chaos::sk::legacy {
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

// 点（段 1 つで 1・10 段ごとに追加で 1）
inline int pointsTotal(int level){level=std::max(1,level);return (level-1)+level/10;}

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
constexpr uint16_t LevelCap=65000;   // 上限なしのスキルの保存上の天井（uint16）
inline int capOf(int i){const Def&d=def(i);return d.cap?d.cap:LevelCap;}
inline int spent(const Levels&l){int s=0;for(int i=0;i<SkillCount;i++)s+=int(l[size_t(i)])*def(i).cost;return s;}
inline bool unlocked(const Levels&l,uint32_t memories,int i){const Def&d=def(i);if(d.kind==K_MEMORY)return memories>=d.needMem;return d.kind==K_ROOT||l[size_t(rootOf(d.tree))]>=d.needRoot;}
// 保存の検査: 段が上限以内・使った点が持てる点以内・開いていないスキルは 0
inline bool validLevels(const Levels&l,uint32_t memories,int playerLevel){
 for(int i=0;i<SkillCount;i++){if(l[size_t(i)]>capOf(i))return false;if(l[size_t(i)]&&!unlocked(l,memories,i))return false;}
 return spent(l)<=pointsTotal(playerLevel);
}

// 点 → お金（移行）。1 点 = 100 コイン × 1.075^(旧い段 − 1)（段 12 で 約 220・段 60 で 約 8,500・段 132 で 約 130 万 / 点）。使っていた点の合計 spent に掛ける
inline uint64_t refundCoins(int spentPoints,int oldLevel){
 const double v=100.0*double(std::max(0,spentPoints))*std::pow(1.075,double(std::max(1,oldLevel)-1));return v>=1.8e19?~uint64_t(0):uint64_t(v);
}
}
