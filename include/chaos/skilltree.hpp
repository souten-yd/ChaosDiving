#pragma once
// お金で買う 1 枚のスキルツリー・星の記憶（WORLD_PLAN 6c 改定・P4d）。画面・保存・時計に依存しない純粋な決まり。
// 参考作『海の魚、ぜんぶ釣る』に合わせ、経験・段・点・転生は無い。釣りで稼いだお金でマスを買い、覚えるほど隣のマスが現れてツリーが広がる。
//  - マスの表は skilltree_data.hpp（正本は tools/skilltree_def.py。位置・親・効果・段の上限・開く条件）。保存 V22 は買った段の配列（マスの番号順）
//  - 値段は「マスの層 tier（根からの深さ）」で桁が上がり、同じマスの次の段も ×LevelPm で上がる。効果も桁で伸びる（売値・釣果の ×）
//  - 工房の 9 部品と釣りの 4 本の木の効果はこのツリーのマスへ移した。効果は Fx に合算して dive3::Bonus / fish2::Bonus へ流す
//  - 星の記憶: 海のリセット（7 日目の帰還・Lost）でその海の稼ぎの対数に応じて得る。1 つで売値と取れ高 +2%（掛け算）
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include "rig.hpp"
#include "fishing2.hpp"
#include "skilltree_data.hpp"
namespace chaos::sk {
inline uint64_t satU64(double v){return !(v>0)?0:v>=1.8446744073709552e19?~uint64_t(0):uint64_t(v);}
inline uint64_t addSat(uint64_t a,uint64_t b){return a>~b?~uint64_t(0):a+b;}
inline uint64_t mulSat(uint64_t a,uint64_t b){return a&&b>~uint64_t(0)/a?~uint64_t(0):a*b;}
using Levels=std::array<uint8_t,NodeCount>;   // マスごとに買った段（0 = 未購入）。根（0 番）は買わない（常に開いている）
// 開く条件に使う、持ち物の見え方（星の記憶の数・訪れたバイオーム・設計図の欠片）
struct Ctx{uint32_t memories=0;uint16_t biomesSeen=0,blueprints=0;};
constexpr int MemoryNeedMax=1000;
inline const NodeDef& def(int i){return kNodes[std::clamp(i,0,NodeCount-1)];}
inline bool owned(const Levels&l,int i){return i==0||(i>0&&i<NodeCount&&l[size_t(i)]>0);}
inline int level(const Levels&l,int i){return i<=0||i>=NodeCount?0:int(l[size_t(i)]);}
inline int ownedCount(const Levels&l){int n=0;for(int i=1;i<NodeCount;i++)n+=l[size_t(i)]>0;return n;}
inline int levelSum(const Levels&l){int n=0;for(int i=1;i<NodeCount;i++)n+=l[size_t(i)];return n;}
// 開く条件が満たされているか（G_NONE 0・G_BLUEPRINT 1・G_BIOME 2・G_MEMORY 3）
inline bool gateOk(const Ctx&c,int i){
 const NodeDef&d=def(i);
 switch(d.gate){case 1:return (c.blueprints>>d.gateArg)&1u;case 2:return (c.biomesSeen>>d.gateArg)&1u;case 3:return c.memories>=d.gateArg;default:return true;}
}
// 地図に現れているか: 親を覚えた（買った）マス。設計図のマスは設計図を持っていないと現れない。根はいつでも
inline bool visible(const Levels&l,const Ctx&c,int i){
 if(i==0)return true;if(i<0||i>=NodeCount)return false;
 if(!owned(l,def(i).parent))return false;
 if(def(i).gate==1&&!gateOk(c,i))return false;
 return true;
}
// ---- 値段（お金）。tier の層で ×TierPm/1000・同じマスの段ごとに ×LevelPm/1000（整数だけ・飽和）。cm=マスの値段の割合（%）
inline uint64_t BaseCost=45,TierPm=2500,LevelPm=3400;   // TUNE
inline double QuadDiv=26;   // TUNE
inline uint64_t priceOf(int i,int lv){   // lv=いまの段。次の段（lv+1 段目）の値段
 const NodeDef&d=def(i);uint64_t v=BaseCost;
 for(int t=0;t<d.tier;t++)v=mulSat(v,TierPm)/1000;
 if(QuadDiv>0&&d.tier>3){const double e=double(d.tier-3)*double(d.tier-3)/QuadDiv;v=satU64(double(v)*std::pow(double(TierPm)/1000.0,e));}   // 上の層ほど急に高く（所持金も桁で伸びるので、全部が早く揃わないように）
 v=mulSat(v,d.cm)/100;
 for(int k=0;k<lv;k++)v=mulSat(v,LevelPm)/1000;
 return std::max<uint64_t>(1,v);
}
// 星船の技術の鎖（釣り 4 本目）は、お金に加えて素材と部品が要る（kStarNeed の素材と部品の列）。鎖の i 番目（0..5）
inline int starStepOf(int i){const NodeDef&d=def(i);return d.eff==E_FSTAR?int(d.arg)-1:-1;}
inline bool canBuy(const Levels&l,const Ctx&c,int i,uint64_t coins){
 if(i<=0||i>=NodeCount||!visible(l,c,i)||!gateOk(c,i))return false;const int lv=int(l[size_t(i)]);
 return lv<def(i).maxLv&&coins>=priceOf(i,lv);
}
// 保存の検査: 段が上限以内・買ったマスは親も買っている・開く条件を満たしている
inline bool validLevels(const Levels&l,const Ctx&c){
 if(l[0])return false;
 for(int i=1;i<NodeCount;i++){if(!l[size_t(i)])continue;if(l[size_t(i)]>def(i).maxLv)return false;if(!owned(l,def(i).parent))return false;if(!gateOk(c,i))return false;}
 return true;
}
// 親の「分かれ道」を買った扱いにする（効果の無いマスだけが祖先に来る形なので、効果は変わらない）。V21 からの移行と試験の組み立てに使う
inline void grantAncestors(Levels&t){for(int i=NodeCount-1;i>0;i--)if(t[size_t(i)])for(int a=def(i).parent;a>0;a=def(a).parent)if(!t[size_t(a)])t[size_t(a)]=1;}
// 釣りの 4 本の鎖（糸と針・市場・寄せ餌・星船の技術）を n 段ぶん買った扱いにする（V21 の fishLine・fishMarket・fishBait・fishStar の移行）。先に鎖を空にする
inline void setFishChains(Levels&t,int line,int market,int bait,int star){
 const int first[4]={N_F0_0,N_F1_0,N_F2_0,N_F3_0},lv[4]={line,market,bait,star};
 for(int b=0;b<4;b++)for(int i=0;i<fish2::MaxLevel;i++)t[size_t(first[b]+i)]=uint8_t(i<std::min(lv[b],fish2::MaxLevel)?1:0);
}
// 工房の 9 部品（V21 の rig）を、同じ効果のマスの段にする（マスの上限を超える段は上限へ）
inline void setRigLevels(Levels&t,const dive3::RigLevels&r){
 static const uint8_t node[dive3::R_COUNT]={N_TANK,N_REG,N_LIGHT,N_POWER,N_REACH,N_THRIFT,N_FIN,N_BASKET,N_AUTO};
 for(int k=0;k<dive3::R_COUNT;k++)t[node[k]]=uint8_t(std::min<int>(r[size_t(k)],def(node[k]).maxLv));
}
// ---- 効果の合算。dive3::Bonus（lv=装備の段への足し算・airAdd・beaconAdd・areaAdd）と fish2::Levels / fish2::Bonus へ流す
struct Fx{
 double sellMul=1,starPriceMul=1,requestMul=1,treasureMul=1,yieldMul=1,memGain=1,awayMul=1,memPer=.02,biomeMul=1;   // memPer: 星の記憶 1 つの効き（基準 +2%）
 int seats=0,basket=0;uint32_t herd=1;   // herd: 画面の魚 1 匹を何匹と数えるか（群れ倍率のマスの最大。潜水も釣りも）
 dive3::Bonus dive;dive3::RigLevels rig{};   // rig は自動帰還の段だけ（ほかは dive.lv の足し算で入れる）
 fish2::Levels fishLv{};fish2::Bonus fish;
 std::array<uint8_t,4> sub{};std::array<uint8_t,8> blast{};uint8_t hulls=0;   // 仲間（潜水艇）・爆発・爆雷の段（効果は P4e で足す。いまは保存の口だけ）
};
inline double GrowthK=0.3;   // 掛け算の効きの縮め具合（1 段の伸び (v−1) にかける）。匹数の群れ倍率が桁を受け持つので、1 匹あたりの売値の伸びは緩める
inline double pw(double b,int n){return std::pow(1+(b-1)*GrowthK,double(n));}
inline Fx computeFx(const Levels&l){
 Fx f;
 for(int i=1;i<NodeCount;i++){
  const int lv=int(l[size_t(i)]);if(!lv)continue;const NodeDef&d=def(i);const double v=d.v;
  switch(d.eff){
   case E_TANK:f.dive.lv[dive3::R_TANK]+=float(lv);break;
   case E_REG:f.dive.lv[dive3::R_REG]+=float(lv);break;
   case E_LIGHT:case E_LIGHT2:f.dive.lv[dive3::R_LIGHT]+=float(lv);break;
   case E_POWER:f.dive.lv[dive3::R_POWER]+=float(lv);break;
   case E_REACH:case E_REACH2:f.dive.lv[dive3::R_REACH]+=float(lv);break;
   case E_THRIFT:f.dive.lv[dive3::R_THRIFT]+=float(lv);break;
   case E_FIN:case E_FIN2:f.dive.lv[dive3::R_FIN]+=float(lv);break;
   case E_BASKET:f.dive.lv[dive3::R_BASKET]+=float(lv);f.basket+=lv;break;
   case E_AUTO:f.rig[dive3::R_AUTO]=uint8_t(std::min(lv,3));break;
   case E_AIRADD:f.dive.airAdd+=float(v*lv);break;
   case E_BEACON:f.dive.beaconAdd+=float(v*lv);break;
   case E_AREA:f.dive.areaAdd+=float(v*lv);break;
   case E_LAYER:f.fish.layer[size_t(d.arg)]=uint16_t(f.fish.layer[size_t(d.arg)]+int(v*1000*lv+.5));break;
   case E_BIOME:f.biomeMul*=pw(v,lv);break;
   case E_SUB:f.sub[size_t(d.arg&3)]=uint8_t(lv);break;
   case E_HULL:f.hulls=uint8_t(f.hulls|(1u<<d.arg));break;
   case E_BLAST:f.blast[size_t(d.arg&7)]=uint8_t(lv);break;
   case E_FLINE:f.fishLv.line=std::max<uint8_t>(f.fishLv.line,d.arg);break;
   case E_FMARKET:f.fishLv.market=std::max<uint8_t>(f.fishLv.market,d.arg);break;
   case E_FBAIT:f.fishLv.bait=std::max<uint8_t>(f.fishLv.bait,d.arg);break;
   case E_FSTAR:f.fishLv.star=std::max<uint8_t>(f.fishLv.star,d.arg);break;
   case E_HOOK:f.fish.radius+=int(v*lv);break;
   case E_CATCH:f.fish.cap+=int(v*lv);break;
   case E_COMBOW:f.fish.comboWindow+=int(v*lv);break;
   case E_HERD:if(lv>0)f.herd=std::max<uint32_t>(f.herd,uint32_t(v));break;
   case E_YIELD:f.yieldMul*=pw(v,lv);break;
   case E_CHEST:f.fish.chestPermille+=int(v*lv);break;
   case E_RARE:f.fish.rarePermille+=int(v*lv);break;
   case E_SELL:case E_SELL2:case E_SELL3:case E_PREMIUM:case E_SELLPOW:f.sellMul*=pw(v,lv);break;
   case E_REQUEST:f.requestMul*=pw(v,lv);break;
   case E_SEATS:f.seats+=lv;break;
   case E_TREASURE:f.treasureMul*=pw(v,lv);break;
   case E_STARPRICE:f.starPriceMul*=pw(v,lv);break;
   case E_FSELL:f.fish.sellPermille+=int(v*lv);break;
   case E_MEMGAIN:f.memGain*=1+v*lv/100;break;
   case E_MEMMUL:f.memPer*=1+v*lv/100;break;
   case E_AWAY:f.awayMul*=1+v*lv/100;break;
   case E_CORE:f.sellMul*=pw(v,lv);f.yieldMul*=pw(v,lv);break;
   default:break;
  }
 }
 return f;
}
// 星の記憶 n 個の倍率 = (1+memPer)^n（売値と取れ高に掛かる）
inline double memoryMul(uint32_t n,double per){return std::pow(1+per,double(n));}
inline double memMulOf(const Fx&f,uint32_t memories){return memoryMul(memories,f.memPer);}
inline double sellMulOf(const Fx&f,uint32_t memories){return f.sellMul*memMulOf(f,memories);}   // 売値の倍率 = マス × 星の記憶
inline double yieldMulOf(const Fx&f,uint32_t memories){return f.yieldMul*f.sellMul*memMulOf(f,memories);}   // 釣果（1 投の取れ高）の倍率
// ---- 星の記憶の獲得（転生）。その海の稼ぎ earned に対し 4×log10(1+earned/100)（切り捨て・稼ぎ 1,000 で 4・10 万で 12・1 億で 24・1 兆で 36）。Lost は半分
inline uint32_t memoryGain(uint64_t earned,bool lost,double gainMul=1){
 double g=4*std::log10(1+double(earned)/100.0)*gainMul*(lost?.5:1);return uint32_t(std::min(1e6,std::floor(g)));
}
constexpr uint32_t MemoryMax=1000000;
// 工房（潜水艇・スーツ）の値段の膨らみ: 海を終えるごとに ×WsPm/1000（所持金も桁で伸びるので、いつでも「所持金の何割か」の買い物になる）
constexpr uint64_t WsPm=1900;
inline uint64_t workshopMul(uint32_t seasDone){double m=1;for(uint32_t k=0;k<std::min<uint32_t>(seasDone,30);k++)m*=double(WsPm)/1000;return satU64(m*1000);}   // 千分率
inline uint64_t scaleWorkshop(uint64_t base,uint32_t seasDone){return mulSat(base,workshopMul(seasDone))/1000;}
// ---- 見せ方の数（効果の いま → 次）。kind は NodeDef.disp: 0 段だけ・1 足し算・2 掛け算・3 パーセント（数だけ「+12」。% は文に書く）
struct EffText{char t[16]{};int unit=0;bool plain=true;};   // unit: numfmt の単位（0 なし・1 万 …）。plain: 数だけ（Lv）
inline EffText effText(int i,int lv){
 const NodeDef&d=def(i);EffText e;
 switch(d.disp){
  case 1:{const double v=d.dv*lv;if(std::fabs(v-std::round(v))<1e-6)snprintf(e.t,sizeof e.t,"+%.0f",v);else snprintf(e.t,sizeof e.t,"+%.1f",v);break;}
  case 2:{const double m=d.eff==E_HERD?(lv?d.v:1.0):pw(d.v,lv);
   if(m<10)snprintf(e.t,sizeof e.t,"x%.2f",m);else if(m<100)snprintf(e.t,sizeof e.t,"x%.1f",m);else if(m<10000)snprintf(e.t,sizeof e.t,"x%.0f",m);
   else{const double q=m;uint64_t u=satU64(q);uint64_t div=10000;int unit=1;while(unit<4&&u/div>=10000){div*=10000;++unit;}uint64_t qq=u/div;e.unit=unit;
    if(qq<10)snprintf(e.t,sizeof e.t,"x%u.%u",unsigned(qq),unsigned(u/(div/10)%10));else snprintf(e.t,sizeof e.t,"x%u",unsigned(qq));}
   break;}
  case 3:{const double v=d.dv*lv;if(std::fabs(v-std::round(v))<1e-6)snprintf(e.t,sizeof e.t,"+%.0f",v);else snprintf(e.t,sizeof e.t,"+%.1f",v);break;}
  default:snprintf(e.t,sizeof e.t,"%d",lv);break;
 }
 return e;
}
}
