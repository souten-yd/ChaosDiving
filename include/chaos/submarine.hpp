// 潜水艇とスーツの改良（WORLD_PLAN 4c・4d・4e・8 の P4b）。Arduino・M5 に依存しない（firmware・host の試験・見本で同じコード）。
//  - 潜水艇 … 船体 6 種（小舟は最初から。ほかは設計図の欠片＋素材 4 種＋お金で建造）と、部品 6 枠（推進・灯り・腕・ソナー・倉・特殊）× 3 段（普通・珍しい・星船製）。
//             足として働く: 港から「訪れた区」まで空気を使わずに下ろす（hullDef の drop）／帰りが速い＝帰還ラインが短い／深い層の空気の減りを軽くする。
//  - スーツ … 5 枠（兜・空気筒・足ひれ・手袋・背負い）× 3 段。性能（光・空気・速さ・泡の力・かご）と、バイオームの仕掛けへの備え（biomes.hpp の biomeFx が Prot を引く）。
//  - 衣装   … 見た目だけ（dungeon_loot.hpp の kCostumes）。着替えは Game::wear。
// 効果の合算は 1 か所: Game::diveEffects が applyBonus（装備の段への足し算）→ dive3::effects → applyEffects（艇・スーツ固有の項目）の順で呼ぶ。
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include "rig.hpp"
#include "dungeon_loot.hpp"
namespace chaos {
constexpr int HullCount=6,PartKinds=6,PartTiers=3,SuitSlots=5,SuitLevels=3,SeaZonesN=12;
enum PartKind:uint8_t{PK_FIN=0,PK_LIGHT,PK_ARM,PK_SONAR,PK_HOLD,PK_SPECIAL};
enum SuitSlot:uint8_t{SS_HELM=0,SS_TANK,SS_FINS,SS_GLOVE,SS_PACK};
// 作る・強くするのに要る物。お金は「段 12 のころの所持金」を 1 とした基準の値で、Game が段の膨らみ priceMul を掛ける（所持金も同じ速さで膨らむので、いつでも「所持金の何割か」の買い物になる。6c）。
// 重い関門はお金でなく素材（宝箱・ダンジョンで集める）と設計図（ダンジョンの初踏破）
struct Need{uint64_t coins=0;std::array<uint16_t,4> mats{};uint16_t parts=0;};
// ---- 船体
struct HullDef{
 const char*jp;
 uint8_t slots;        // 付けられる部品の種類（bit=PartKind）
 uint8_t tierCap;      // 部品の段の上限
 int8_t dropMax;       // 下ろせる最も深い区（訪れた区の中。-1=下ろせない＝星灯標の区だけ）
 uint8_t ahead;        // 訪れた最も深い区から、さらに先の区へ下ろせる数（出発の区が先になる）
 float homeSpeed;      // 帰りの速さの倍率（帰還ラインが 1/この倍率に短くなる）
 float deepMul;        // 深場・星船の域の空気の減りの倍率（耐圧）
 uint8_t capAdd;       // かごの枠（倉）
 Need need;            // 建造の値段（小舟は 0）
};
// 小舟は最初から。設計図は dungeon_loot.hpp の kBlueprints（添字 = 船体の番号 − 1）。D1 の看板の報酬は 1 番の漁船改。2〜5 番は後のダンジョン（D2〜）で手に入る
inline constexpr HullDef kHulls[HullCount]={
 {"小舟",             0b000011,1,-1,0,1.00f,1.00f,0,{0,{0,0,0,0},0}},
 {"漁船改・はくちょう",0b010011,2, 5,0,1.10f,1.00f,2,{400,{4,2,0,3},3}},
 {"エビ型探査艇",      0b001111,2, 8,0,1.18f,0.95f,0,{800,{8,6,2,4},6}},
 {"マンタ型高速艇",    0b011011,3,11,1,1.45f,0.95f,0,{1500,{12,10,6,4},10}},
 {"深海の鐘",          0b110011,3,11,0,1.15f,0.70f,1,{2200,{10,6,14,8},14}},
 {"星船の脱出艇",      0b111111,3,11,2,1.60f,0.80f,2,{3200,{20,16,16,12},24}},
};
inline const HullDef& hullDef(int h){return kHulls[h<0||h>=HullCount?0:h];}
// ---- 部品 6 枠 x 3 段。名前は 枠×段で札を作る（tools/make_screen_assets.py）
inline constexpr const char* kPartKindJp[PartKinds]={"推進","灯り","腕","ソナー","倉","特殊"};
inline constexpr const char* kPartTierJp[PartTiers]={"普通","珍しい","星船製"};
// 段ごとの値（t=1..3）: 推進＝泳ぐ速さの段・灯り＝ライトの段・腕＝かけらを拾う距離・ソナー＝段・倉＝かごの枠・特殊＝空気の足し算
inline constexpr float kPartFin[3]={1.f,2.f,3.f},kPartLight[3]={1.f,2.f,3.f},kPartArm[3]={16.f,30.f,48.f},kPartAir[3]={20.f,45.f,80.f};
inline constexpr int kPartHold[3]={1,2,3};
inline Need partNeed(int kind,int tier){   // tier=作る段（1..3）。無ければ空
 Need n;if(kind<0||kind>=PartKinds||tier<1||tier>PartTiers)return n;
 static const uint64_t coins[3]={100,300,900};static const uint16_t pri[3]={3,7,14},sec[3]={1,3,6},parts[3]={1,3,6};
 static const int8_t mainM[PartKinds]={0,1,0,1,2,3},secM[PartKinds]={3,0,3,2,0,0};   // 素材 0 星船合金・1 データ結晶・2 冷却材・3 生体ゲル
 n.coins=coins[tier-1];n.mats[size_t(mainM[kind])]=uint16_t(n.mats[size_t(mainM[kind])]+pri[tier-1]);n.mats[size_t(secM[kind])]=uint16_t(n.mats[size_t(secM[kind])]+sec[tier-1]);n.parts=parts[tier-1];
 if(kind==PK_SPECIAL)for(int i=0;i<4;i++)n.mats[size_t(i)]=uint16_t(n.mats[size_t(i)]+sec[tier-1]);   // 特殊は 4 種とも
 return n;
}
// ---- スーツ 5 枠 x 3 段。性能の足し算と、備え（0..1）。段 L=1..3
struct SuitDef{const char*jp;const char*perk;const char*guard;};   // 札用の名前（perk=性能・guard=備え）。数字は下の表
inline constexpr SuitDef kSuit[SuitSlots]={{"兜","ライトが 明るい","放射の盾（墜落痕）"},{"空気筒","空気が 増える","冷却材の被膜（熱水）"},{"足ひれ","泳ぎが 速い","氷のグリップ・海溝の推進"},
 {"手袋","泡の力が 増す","磁石の遮り"},{"背負い","かごが 広い","重力の錨・時の錨"}};
inline constexpr float kSuitLight[3]={.5f,1.f,1.5f},kSuitAir[3]={25.f,55.f,90.f},kSuitFin[3]={.5f,1.f,1.5f},kSuitPower[3]={.5f,1.f,1.5f};
inline constexpr int kSuitPack[3]={1,1,2};
inline constexpr float kGuard[4]={0.f,.4f,.7f,1.f};   // 段ごとの備えの強さ
inline Need suitNeed(int slot,int level){   // level=作る段（1..3）
 Need n;if(slot<0||slot>=SuitSlots||level<1||level>SuitLevels)return n;
 static const uint64_t coins[3]={100,300,900};static const uint16_t pri[3]={3,7,14},sec[3]={1,3,6},parts[3]={1,3,6};
 static const int8_t mainM[SuitSlots]={1,2,3,0,0},secM[SuitSlots]={0,0,2,3,1};
 n.coins=coins[level-1];n.mats[size_t(mainM[slot])]=pri[level-1];n.mats[size_t(secM[slot])]=uint16_t(n.mats[size_t(secM[slot])]+sec[level-1]);n.parts=parts[level-1];return n;
}
// ---- 着ている物（Campaign から取り出す）
struct Outfit{uint8_t hull=0;std::array<uint8_t,PartKinds> parts{};std::array<uint8_t,SuitSlots> suit{};bool captainGloves=false;};
inline int partTierEff(const Outfit&o,int kind){   // 艇体が許す部品の段
 const HullDef&h=hullDef(o.hull);if(kind<0||kind>=PartKinds||!((h.slots>>kind)&1u))return 0;return std::min<int>(o.parts[size_t(kind)],h.tierCap);
}
inline int suitLevelEff(const Outfit&o,int slot){   // 船長の手袋を持っていれば、手袋は少なくとも 1 段
 int l=std::min<int>(o.suit[size_t(slot)],SuitLevels);if(slot==SS_GLOVE&&o.captainGloves)l=std::max(l,1);return l;
}
// スーツの備え（Prot）。足ひれの 3 段は海溝の推進、背負いは 2 段で時の錨が半分・3 段で完全
inline dive3::Prot suitProt(const Outfit&o){
 dive3::Prot p;
 p.rad=kGuard[suitLevelEff(o,SS_HELM)];p.cool=kGuard[suitLevelEff(o,SS_TANK)];
 const int f=suitLevelEff(o,SS_FINS);p.ice=kGuard[f];p.trench=f>=3?1.f:f==2?.5f:0.f;
 p.mag=kGuard[suitLevelEff(o,SS_GLOVE)];
 const int k=suitLevelEff(o,SS_PACK);p.grav=kGuard[k];p.time=k>=3?1.f:k==2?.5f:0.f;
 return p;
}
// 装備の段への足し算（dive3::effects の前に呼ぶ）
inline void applyBonus(const Outfit&o,dive3::Bonus&b){
 auto t=[&](int k){return partTierEff(o,k);};
 if(t(PK_FIN))b.lv[dive3::R_FIN]+=kPartFin[t(PK_FIN)-1];
 if(t(PK_LIGHT))b.lv[dive3::R_LIGHT]+=kPartLight[t(PK_LIGHT)-1];
 if(t(PK_SPECIAL)){b.airAdd+=kPartAir[t(PK_SPECIAL)-1];if(t(PK_SPECIAL)>=3)b.beaconAdd+=20.f;}
 auto s=[&](int k){return suitLevelEff(o,k);};
 if(s(SS_HELM))b.lv[dive3::R_LIGHT]+=kSuitLight[s(SS_HELM)-1];
 if(s(SS_TANK))b.airAdd+=kSuitAir[s(SS_TANK)-1];
 if(s(SS_FINS))b.lv[dive3::R_FIN]+=kSuitFin[s(SS_FINS)-1];
 if(s(SS_GLOVE))b.lv[dive3::R_POWER]+=kSuitPower[s(SS_GLOVE)-1];
 if(o.captainGloves)b.lv[dive3::R_POWER]+=1.f;   // 船長の手袋（D1 の看板の報酬）: 泡の力 +1 段
}
// 艇・スーツ固有の項目（dive3::effects の後に呼ぶ）
inline void applyEffects(const Outfit&o,dive3::Effects&e){
 const HullDef&h=hullDef(o.hull);auto t=[&](int k){return partTierEff(o,k);};
 e.homeSpeed=h.homeSpeed;e.deepMul=h.deepMul;e.cap+=h.capAdd;
 if(t(PK_HOLD))e.cap+=kPartHold[t(PK_HOLD)-1];
 if(t(PK_ARM))e.armR=kPartArm[t(PK_ARM)-1];
 e.sonar=t(PK_SONAR);
 const int pk=suitLevelEff(o,SS_PACK);if(pk)e.cap+=kSuitPack[pk-1];
 e.prot=suitProt(o);
}
// ---- 区へ下ろす（潜水艇の足）。visited=訪れた区（12bit）。小舟は下ろせない（星灯標の区だけ＝従来）。zone 0 は港
inline int highestZone(uint32_t visited){int h=0;for(int z=0;z<SeaZonesN;z++)if((visited>>z)&1u)h=z;return h;}
inline bool dropOk(int hull,uint32_t visited,int zone){
 const HullDef&h=hullDef(hull);if(zone<=0||zone>=SeaZonesN||h.dropMax<0)return false;
 if(((visited>>zone)&1u)&&zone<=h.dropMax)return true;
 return h.ahead>0&&zone<=h.dropMax&&zone<=highestZone(visited)+int(h.ahead);   // 先の区（マンタ・脱出艇）
}
// 帰還ラインが何割短くなるか（見せる用・%）
inline int homeShortPct(int hull){return int((1.f-1.f/hullDef(hull).homeSpeed)*100.f+.5f);}
inline int deepEasePct(int hull){return int((1.f-hullDef(hull).deepMul)*100.f+.5f);}
}
