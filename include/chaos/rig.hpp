// 潜水の装備（工房のパーツ）と、その効果の計算。Arduino・M5 に依存しない（firmware・host の試験・見本で同じコード）。
// 効果は effects() の 1 か所で決める: 「装備の段 + 外からの補正（Bonus＝将来のスキル・スーツの改良）」を合算して、潜水の数値の倍率・足し算にする。
// 釣りの fish2::effects と同じ考え。決まり（dive3.hpp の Game）は、潜る時に 1 回 effects() を作って持つ。
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
namespace dive3 {
// 装備の種類（保存の順。Campaign::rig の添え字）
enum Rig:uint8_t{R_TANK=0,R_REG,R_LIGHT,R_POWER,R_REACH,R_THRIFT,R_FIN,R_BASKET,R_AUTO,R_COUNT};
using RigLevels=std::array<uint8_t,R_COUNT>;
// 段の上限: 空気筒・呼吸器・ライト・泡の力・泡の距離・泡の節約は 4 段、推進・かごは 3 段、自動帰還は 3 段（0 は無し）
constexpr int rigMax(int k){return k==R_FIN||k==R_BASKET||k==R_AUTO?3:4;}
// 次の段へ上げる値段（level=いまの段。上限なら 0）。お金と部品。自動帰還だけ高い
inline int rigCoins(int k,int level){
 if(k<0||k>=R_COUNT||level<0||level>=rigMax(k))return 0;
 static const int base[4]={60,140,260,420},autoC[3]={240,480,800};
 return k==R_AUTO?autoC[level]:base[level];
}
inline int rigParts(int k,int level){
 if(k<0||k>=R_COUNT||level<0||level>=rigMax(k))return 0;
 static const int base[4]={1,2,3,5},autoP[3]={2,4,7};
 return k==R_AUTO?autoP[level]:base[level];
}
// 外からの補正。lv[k] は装備 k の段への足し算（小数も可。将来のスキル・スーツの改良がここへ入る）。airAdd は空気の足し算
struct Bonus{std::array<float,R_COUNT> lv{};float airAdd=0,beaconAdd=0,areaAdd=0;};   // areaAdd: まとめ捕りの範囲の倍率への足し算（スキルツリー「1 発で捕まえる数」）   // beaconAdd: 空気の灯標 1 つで吸える空気の足し算（スキル「空気だまり」）
// バイオームの仕掛けへの備え（スーツの改良。0=備え無し・1=仕掛けを完全に消す。submarine.hpp の suitProt が作る。biomes.hpp の biomeFx が引く）
struct Prot{float rad=0,cool=0,ice=0,mag=0,grav=0,time=0,trench=0;};   // 放射の盾・冷却材の被膜（熱水）・氷のグリップ・磁石の遮り・重力の錨・時の錨・海溝の推進
// 仲間の艇（WORLD_PLAN 4c）。type は艇の種類（0 小舟・1 はくちょう・2 エビ型・3 マンタ型・4 深海の鐘・5 星船の脱出艇）。count 隻が潜水に出る
constexpr int AllyMax=7,AllyTypes=6;
struct AllyFx{
 int count=0;std::array<uint8_t,AllyMax> type{};   // 艇の数（スキルツリー「艇の数」の段）と、1 隻ずつの種類
 float speedMul=1,rangeMul=1;                       // 速さ（スキル「艇の速さ」×部品の推進）・探す範囲（スキル「捕まえる範囲」×部品のソナー）
 int amount=1;                                      // 1 回に捕まえる 1 匹ぶんの数 n（スキル「1 回に捕まえる数」＋部品の網）。かごの 1 枠が n 匹ぶん
 int lightTier=0;float lightR=0;                    // 灯り: 暗い所・夜でも艇が働く度合い（段 0..3）と、艇の小さな灯りの半径(px)
 float arm=0;bool chest=false;                      // 腕: 星のかけらを拾う距離(px)・宝箱を開けるか
};
// 爆発・爆雷（スキルツリー E_BLAST の arg 0..6 の段）。blast=泡の爆発の段・範囲・連鎖（爆発から次の群れへ）／mine=爆雷・数・誘爆・大爆雷
struct BlastFx{
 uint8_t blast=0,range=0,chain=0,mine=0,mines=0,link=0,big=0;
 bool on()const{return blast>0;}
};
// 潜水の数値（基準は装備の段 0）。表の値は dive3.hpp の Tune T が持つ基準に掛ける
struct Effects{
 float airMax=180;        // ボンベの容量（空気筒: 段 +30）
 float drainMul=1;        // 時間あたりの減りの倍率（呼吸器: 段 -8%・下限 0.45）
 float lightR=80,lightPow=.18f;   // ライトの照らす半径(px)と明るさ 0..1（ライト: 半径 +20・明るさ +0.095/段）
 float chargeMul=1;       // ためる時間の倍率（泡の力: 段 -7%・下限 0.6）
 float areaMul=1,assist=.2f,hitR=0;   // まとめ捕りの範囲の倍率・狙いの補助の角度(rad)・泡の当たりの半径の足し算（泡の力）
 float reachMul=1,shotMul=1,rangeMul=1;   // 泡の届く距離・飛ぶ速さ・自動で狙う距離の倍率（泡の距離: 段 +9%・+7%・+9%）
 float costMul=1;         // 泡 1 発の空気の消費の倍率（泡の節約: 段 -10%・下限 0.5）
 float swimMul=1;         // 泳ぐ速さの倍率（推進: 段 +5%）
 int cap=6;               // かごの枠（かご: 段 +2。潜水では +2 して使う＝dive_v3.h）
float beaconAir=40;      // 空気の灯標・星灯標 1 つで吸える空気（基準 40・スキルで増える）
 int autoLevel=0;         // 自動帰還の段（0 無し・1 半分・2 4 分の 3・3 全部を持ち帰る）
 // 潜水艇とスーツ（submarine.hpp。Game::diveEffects が足す。既定は「無し」で、従来の潜水と同じ）
 // 潜水艇は「潜水中に一緒に動いて魚を自動で集める仲間」（WORLD_PLAN 4c 改定・P4e）。旧い足の効果（区へ下ろす・帰りが速い・深場の空気・かご＋）は外した。艇は空気を使わず、帰還ラインにも関わらない
 AllyFx ally;             // 仲間の艇（艇の数・種類・速さ・範囲・1 回の数・部品の効き）
 BlastFx blast;           // 爆発・爆雷（スキルツリーの爆発・爆雷の枝）
 uint32_t herd=1;         // 群れ倍率（画面の魚 1 匹を何匹と数えるか）。決まりは掛けない。数の見せ方（塊の数字・取った数）だけが読む。売上へ掛かるのは 1 か所（Game::earn）
 int sonar=0;             // ソナーの段（海図にダンジョンの入口を出す）
 Prot prot;               // バイオームの仕掛けへの備え（スーツ）
 float dashSave=0;       // 星船の操縦士服（D4）: ダッシュの空気の節約（空気 −1 のぶん）
 bool lens=false;         // 結晶の照準器（D6）: 泡の反射の軌跡が見える
 bool shield=false,posture=false,resonator=false;   // スーツの鍵: 防衛の盾（D4）・姿勢制御（D7）・核の共鳴器（D8。星灯標の空気 +20）。D8 へ入るには盾と姿勢制御が要る
 float bounceLife=0;      // 結晶の衣（D6）: 泡が跳ね返るたびに飛ぶ時間を足す（秒）
 bool echo=false;         // 反響ソナーの兜（D2 の看板の報酬）: 暗がりの魚と、鳴き洞の反響の壁が見える
};
inline Effects effects(const RigLevels&g,const Bonus&b={}){
 auto L=[&](int k){return float(std::min<int>(g[size_t(k)],rigMax(k)))+b.lv[size_t(k)];};
 Effects e;
 e.airMax=180+30*L(R_TANK)+b.airAdd;
 e.drainMul=std::max(.45f,1-.08f*L(R_REG));
 e.lightR=80+22*L(R_LIGHT);e.lightPow=.18f+.07f*L(R_LIGHT);
 e.chargeMul=std::max(.6f,1-.07f*L(R_POWER));e.areaMul=1+.08f*L(R_POWER)+b.areaAdd;e.assist=.2f+.025f*L(R_POWER);e.hitR=.75f*L(R_POWER);
 e.reachMul=1+.09f*L(R_REACH);e.shotMul=1+.07f*L(R_REACH);e.rangeMul=1+.09f*L(R_REACH);
 e.costMul=std::max(.5f,1-.1f*L(R_THRIFT));
 e.swimMul=1+.05f*L(R_FIN);
 e.cap=6+2*int(L(R_BASKET));
 e.beaconAir=40+b.beaconAdd;
 e.autoLevel=std::min<int>(g[R_AUTO],3);
 return e;
}
// 工房の表示順（2 ページ: 1 ページ目は潜水・灯り＝空気筒・呼吸器・ライト・推進・自動帰還／2 ページ目は泡・かご＝泡の力・泡の距離・泡の節約・かご）。slot は 0..4。無ければ -1
inline int rigAt(int page,int slot){
 static const int P0[5]={R_TANK,R_REG,R_LIGHT,R_FIN,R_AUTO},P1[5]={R_POWER,R_REACH,R_THRIFT,R_BASKET,-1};
 return slot<0||slot>4?-1:page==0?P0[slot]:P1[slot];
}
inline int rigPageOf(int k){return k==R_POWER||k==R_REACH||k==R_THRIFT||k==R_BASKET?1:0;}
// 自動帰還で持ち帰る割合（段 1: 2 分の 1・段 2: 4 分の 3・段 3: 全部）。n 匹から持ち帰る数は四捨五入（半分は切り上げ）
inline int autoKeepCount(int level,int n){
 if(n<=0)return 0;
 if(level>=3)return n;if(level==2)return std::min(n,(n*3+2)/4);if(level==1)return std::min(n,(n+1)/2);return 0;
}
// 自動帰還の修理代（その潜水の売値の 15%。わざと使うほうが得にならないための代償。星の評価も 1 に下がる）
inline int autoRepairFee(int score){return score<=0?0:(score*15+99)/100;}
// 旧い保存の gear[4]（0 フィン・1 泡発生器・2 かご・3 耐圧殻・各 0..2 段）から新しい段へ換算する: フィン→推進・泡発生器→泡の節約・かご→かご・耐圧殻→呼吸器
inline RigLevels rigFromLegacy(const std::array<uint8_t,4>&gear){
 RigLevels r{};r[R_FIN]=std::min<uint8_t>(gear[0],3);r[R_THRIFT]=std::min<uint8_t>(gear[1],4);r[R_BASKET]=std::min<uint8_t>(gear[2],3);r[R_REG]=std::min<uint8_t>(gear[3],4);return r;
}
}
