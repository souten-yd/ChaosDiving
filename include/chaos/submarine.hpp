// 潜水艇とスーツの改良（WORLD_PLAN 4c・4d・4e・8 の P4b）。Arduino・M5 に依存しない（firmware・host の試験・見本で同じコード）。
//  - 潜水艇 … 船体 6 種（小舟は最初から。ほかは設計図の欠片＋素材 4 種＋お金で建造）と、部品 6 枠（推進・灯り・腕・ソナー・倉・網）× 3 段（普通・珍しい・星船製）。
//             潜水中に一緒に動いて魚を自動で集める仲間（P4e。動きは dive3_ally.hpp）。部品は仲間の強さ（推進＝速さ・ソナー＝探す範囲・灯り＝暗い所と夜・腕＝かけらと宝箱・網＝1 回の数・倉＝かご）。
//             旧い足の効果（区へ下ろす・帰りが速い・深場の空気・かご＋）は外した。艇は空気を使わず、帰還ラインにも関わらない。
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
 Need need;            // 建造の値段（小舟は 0）
};
// 小舟は最初から。設計図は dungeon_loot.hpp の kBlueprints（添字 = 船体の番号 − 1）。D1 の看板の報酬は 1 番の漁船改。2〜5 番は後のダンジョン（D2〜）で手に入る
inline constexpr HullDef kHulls[HullCount]={
 {"小舟",             0b000011,1,{0,{0,0,0,0},0}},
 {"漁船改・はくちょう",0b010011,2,{400,{4,2,0,3},3}},
 {"エビ型探査艇",      0b001111,2,{800,{8,6,2,4},6}},
 {"マンタ型高速艇",    0b011011,3,{1500,{12,10,6,4},10}},
 {"深海の鐘",          0b110011,3,{2200,{10,6,14,8},14}},
 {"星船の脱出艇",      0b111111,3,{3200,{20,16,16,12},24}},
};
inline const HullDef& hullDef(int h){return kHulls[h<0||h>=HullCount?0:h];}
// ---- 部品 6 枠 x 3 段。名前は 枠×段で札を作る（tools/make_screen_assets.py）
inline constexpr const char* kPartKindJp[PartKinds]={"推進","灯り","腕","ソナー","倉","網"};
inline constexpr const char* kPartTierJp[PartTiers]={"普通","珍しい","星船製"};
// 段ごとの値（t=1..3・仲間の強さ）: 推進＝艇の速さの倍率・灯り＝艇の小さな灯りの半径(px)・腕＝かけらを拾う距離(px)・ソナー＝探す範囲の倍率（と海図の入口）・倉＝かごの枠（潜水士と艇で共有）・網＝1 回の数
inline constexpr float kPartFin[3]={1.15f,1.3f,1.5f},kPartLight[3]={22.f,32.f,44.f},kPartArm[3]={16.f,30.f,48.f},kPartSonar[3]={1.2f,1.4f,1.7f};
inline constexpr int kPartNet[3]={1,2,3};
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
struct Outfit{uint8_t hull=0;std::array<uint8_t,PartKinds> parts{};std::array<uint8_t,SuitSlots> suit{};bool captainGloves=false,echoHelm=false,defShield=false,coolant=false,lens=false,anchor=false,posture=false,resonator=false;uint8_t costume=255;};   // lens: 結晶の照準器（D6）・anchor: 重力の錨（D7）・posture: 姿勢制御（D7・D8 の鍵）・resonator: 核の共鳴器（D8）
   // defShield: 防衛の盾（D4。D8 の鍵の部品なので今は持つだけ）・coolant: 冷却材の被膜（D5）
   // echoHelm: 反響ソナーの兜（D2）・costume: 着ている衣装の番号（255=ふつう）
inline int partTierEff(const Outfit&o,int kind){   // 艇体が許す部品の段
 const HullDef&h=hullDef(o.hull);if(kind<0||kind>=PartKinds||!((h.slots>>kind)&1u))return 0;return std::min<int>(o.parts[size_t(kind)],h.tierCap);
}
inline int suitLevelEff(const Outfit&o,int slot){   // 船長の手袋を持っていれば、手袋は少なくとも 1 段
 int l=std::min<int>(o.suit[size_t(slot)],SuitLevels);if(slot==SS_GLOVE&&o.captainGloves)l=std::max(l,1);if(slot==SS_HELM&&o.echoHelm)l=std::max(l,1);return l;
}
// スーツの備え（Prot）。足ひれの 3 段は海溝の推進、背負いは 2 段で時の錨が半分・3 段で完全
inline dive3::Prot suitProt(const Outfit&o){
 dive3::Prot p;
 p.rad=kGuard[suitLevelEff(o,SS_HELM)];p.cool=kGuard[suitLevelEff(o,SS_TANK)];
 const int f=suitLevelEff(o,SS_FINS);p.ice=kGuard[f];p.trench=f>=3?1.f:f==2?.5f:0.f;
 p.mag=kGuard[suitLevelEff(o,SS_GLOVE)];
 if(o.coolant){p.ice=std::max(p.ice,kGuard[2]);p.cool=std::max(p.cool,kGuard[2]);}   // 冷却材の被膜（D5 の看板の報酬）: 氷原で滑りにくい・熱水で空気が減りにくい（スーツ 2 段ぶん。段が高ければそちら）
 if(o.costume==4){p.ice=std::min(1.f,p.ice+.25f);p.cool=std::min(1.f,p.cool+.25f);}   // 氷の繭スーツ（D5）: 氷と熱水の備えに 1/4 足す
 const int k=suitLevelEff(o,SS_PACK);p.grav=kGuard[k];p.time=k>=3?1.f:k==2?.5f:0.f;
 if(o.anchor)p.grav=std::max(p.grav,kGuard[2]);   // 重力の錨（D7 の看板の報酬）: 重力の乱れ（バイオームの泡の落ち・D7 の重力の部屋）に強い（スーツ 2 段ぶん。段が高ければそちら）
 if(o.costume==6)p.grav=std::min(1.f,p.grav+.25f);   // 軌道の宇宙服（D7）: 重力の備えに 1/4 足す
 return p;
}
// 装備の段への足し算（dive3::effects の前に呼ぶ）
inline void applyBonus(const Outfit&o,dive3::Bonus&b){
 auto t=[&](int k){return partTierEff(o,k);};
 // 艇の部品は仲間の強さへ（applyEffects）。潜水士の速さ・ライト・空気は変えない（空気は潜水士のものだけ）
 (void)t;
 auto s=[&](int k){return suitLevelEff(o,k);};
 if(s(SS_HELM))b.lv[dive3::R_LIGHT]+=kSuitLight[s(SS_HELM)-1];
 if(s(SS_TANK))b.airAdd+=kSuitAir[s(SS_TANK)-1];
 if(s(SS_FINS))b.lv[dive3::R_FIN]+=kSuitFin[s(SS_FINS)-1];
 if(s(SS_GLOVE))b.lv[dive3::R_POWER]+=kSuitPower[s(SS_GLOVE)-1];
 if(o.captainGloves)b.lv[dive3::R_POWER]+=1.f;   // 船長の手袋（D1 の看板の報酬）: 泡の力 +1 段
 if(o.costume==1)b.airAdd+=12.f;                // 洞窟探検服（D2）: 空気 +12
 if(o.costume==2)b.lv[dive3::R_LIGHT]+=.5f;     // 研究所の白衣スーツ（D3）: ライト +半段（反響ソナーの兜の 1 段とは別に足す）
}
// 艇・スーツ固有の項目（dive3::effects の後に呼ぶ）。部品は仲間（ally）の強さ。艇の種類（fleet）は Game::diveEffects が決める
inline void applyEffects(const Outfit&o,dive3::Effects&e){
 auto t=[&](int k){return partTierEff(o,k);};
 dive3::AllyFx&a=e.ally;
 if(t(PK_HOLD))e.cap+=kPartHold[t(PK_HOLD)-1];
 if(t(PK_FIN))a.speedMul*=kPartFin[t(PK_FIN)-1];
 if(t(PK_SONAR))a.rangeMul*=kPartSonar[t(PK_SONAR)-1];
 if(t(PK_LIGHT)){a.lightTier=t(PK_LIGHT);a.lightR=kPartLight[t(PK_LIGHT)-1];}
 if(t(PK_ARM)){a.arm=kPartArm[t(PK_ARM)-1];a.chest=true;}
 if(t(PK_SPECIAL))a.amount+=kPartNet[t(PK_SPECIAL)-1];
 e.sonar=t(PK_SONAR);e.echo=o.echoHelm;e.lens=o.lens;e.shield=o.defShield;e.posture=o.posture;e.resonator=o.resonator;if(o.resonator)e.beaconAir+=20.f;if(o.costume==5)e.bounceLife=.25f;if(o.costume==3)e.dashSave=1.f;   // 星船の操縦士服（D4）: ダッシュの空気 -1
 const int pk=suitLevelEff(o,SS_PACK);if(pk)e.cap+=kSuitPack[pk-1];
 e.prot=suitProt(o);
}
}
