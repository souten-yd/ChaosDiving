// 20 のバイオーム（落星の海。design/docs/redesign/v3/WORLD_PLAN.md の 3 節）の定義。seabed.hpp の BiomeParams の後で読む（単独では読まない）。
// 決まりの側（地形の形・仕掛け・魚）は整数と表だけ。見た目の側（色替え・水の色・暗さの色）も表だけ（描く処理は src/dive3_view.h・dive3_decor.h）。
//  - kBiomeDef[20]   … 名前・層・仕掛け・色替え・水の色・暗さの色・魚の表
//  - fillBiomeTable  … 地形の形の引数（BiomeParams）。層の基準に、バイオームごとの差を重ねる
//  - zoneBiome       … 1 つの海の 12 区へのバイオームの割り当て（層ごとに 5 種からシードで 3 種。同じ層の中で重ならない）
//  - biomeFx         … 仕掛けの効き（泳ぐ速さ・滑り・空気の減り・灯りの広さ・魚の時間・泡の曲がり・跳ね返り・落下・光の筋）。Game が毎コマ引く
// 名前の並び（//BIOME_NAMES_BEGIN〜END の中の引用符つきの文字列）は tools/make_screen_assets.py が読んで海図の札（z_b0〜z_b19）を作る。
#pragma once
#include <array>
#include <cstdint>
#include "rig.hpp"
namespace dive3 {
enum Gim:uint8_t{G_None,G_Kelp,G_Treasure,G_Sway,G_Dim,G_Magnet,G_Flow,G_Ice,G_Vent,G_Ambush,G_Bounce,G_Gravity,G_Sticky,G_Trench,G_Radiation,G_Beam,G_Time,G_Pulse,G_COUNT};
// 色替え（地形の絵・魚の絵）。出力の R・G・B は、入力の sw[0]・sw[1]・sw[2] 番目の色（0=R・1=G・2=B）に、gain/16 を掛けて add を足したもの（5 ビットの段で。0..31 に切る）。
// 表の 5 ビット段の LUT を作って 1 画素 3 回の引きで変える（Bayer の絵に合う・浮動小数を使わない）
struct TintSpec{uint8_t sw[3];int8_t gain[3];int8_t add[3];};   // gain は 1/16 単位（16=等倍）・add は 5 ビット段（-8..8）
struct Tint{
 uint16_t lut[3][32];uint8_t sw[3];bool ident=true;
 void build(const TintSpec&s){
  ident=s.sw[0]==0&&s.sw[1]==1&&s.sw[2]==2&&s.gain[0]==16&&s.gain[1]==16&&s.gain[2]==16&&!s.add[0]&&!s.add[1]&&!s.add[2];
  for(int k=0;k<3;k++){sw[k]=s.sw[k];for(int v=0;v<32;v++){int o=(v*s.gain[k])/16+s.add[k];o=o<0?0:o>31?31:o;
    lut[k][v]=k==0?uint16_t(o<<11):k==1?uint16_t((o*2+(o>>4))<<5):uint16_t(o);}}   // 緑は 6 ビット
 }
 uint16_t operator()(uint16_t c)const{const unsigned in[3]={unsigned(c>>11),unsigned((c>>6)&31),unsigned(c&31)};return uint16_t(lut[0][in[sw[0]]]|lut[1][in[sw[1]]]|lut[2][in[sw[2]]]);}
};
struct BiomeDef{
 const char*en;const char*jp;uint8_t layer;Gim gim;
 TintSpec tint;                 // 地形の色替え
 uint8_t washRgb[3];uint8_t wash;   // 奥の海に重ねる色（Bayer の網目。wash=0..16 の段）
 int8_t darkAdd[3];             // 暗がりの色への足し（-8..16）
 uint8_t sp[4][2];              // 魚（kind 0〜3 ごとに 2 種。[1] は珍しい）。species.hpp の番号
 uint8_t floorPct;              // 床の飾りの出やすさ（%。従来は 62）
};
inline constexpr int BIOMES=20;
//BIOME_NAMES_BEGIN
inline constexpr const char* kBiomeNames[BIOMES]={"入り江の砂地","コンブの森","珊瑚の礁","沈んだ港町","潮だまりの棚","沈没船の墓場","光る海","磁石の岩場","配管の海","冷却材の氷原",
 "熱水の海","骨の谷","結晶の森","重力の乱れ","機械の珊瑚","海溝","墜落痕","星船の外殻","時の淀み","星船の核"};
//BIOME_NAMES_END
#define TS(a,b,c,ga,gb,gc,aa,ab,ac) TintSpec{{a,b,c},{ga,gb,gc},{aa,ab,ac}}
// 色替えの考え方: 層ごとの tileset（0 灰青の岩＋砂・1 青い岩＋藻・2 暗い玄武岩・3 金属板）に、5 種ずつ違う色味を掛ける。水の色は Bayer の網目で奥の海・遠景・光の筋にだけ重ねる。
inline const std::array<BiomeDef,BIOMES>& biomeDefs(){
 static const std::array<BiomeDef,BIOMES> t={{
  // ---- 層 I 浅場（明るい）
  {"cove","入り江の砂地",0,G_None,   TS(0,1,2,16,16,16, 0,0,0),   {0xE8,0xD8,0x90},0,  {0,0,0},      {{0,16},{8,32},{2,44},{3,13}},70},
  {"kelp","コンブの森",  0,G_Kelp,   TS(0,1,2,11,19,10, -1,0,-1), {0x18,0x9A,0x58},4,  {-2,4,-2},    {{10,19},{20,1},{5,2},{24,13}},72},
  {"coral","珊瑚の礁",   0,G_None,   TS(0,1,2,19,12,17, 3,0,2),   {0x30,0xD8,0xC8},3,  {2,0,2},      {{46,16},{18,45},{21,44},{13,3}},82},
  {"harbor","沈んだ港町", 0,G_Treasure,TS(0,1,2,18,15,10, 1,0,-1), {0x58,0x68,0x58},5,  {2,2,-2},     {{22,0},{17,1},{44,5},{3,12}},56},
  {"tidal","潮だまりの棚",0,G_Sway,  TS(0,1,2,15,19,20, 4,4,5),   {0x70,0xF0,0xFF},4,  {0,3,4},      {{25,22},{18,17},{33,44},{34,24}},60},
  // ---- 層 II 中層（青い）
  {"wreck","沈没船の墓場",1,G_None,  TS(0,1,2,23,15,8, 0,0,0),    {0x20,0x68,0x68},5,  {0,3,2},     {{22,4},{1,42},{23,5},{3,12}},64},
  {"glow","光る海",      1,G_Dim,    TS(0,2,1,13,18,23, 0,2,3),   {0x50,0x20,0xC8},6,  {2,-2,8},     {{25,46},{42,38},{21,39},{24,34}},56},
  {"magnet","磁石の岩場",1,G_Magnet, TS(0,1,2,17,16,15, 2,2,2),  {0x60,0x70,0xA0},3,  {2,2,4},     {{4,16},{11,31},{23,15},{12,35}},50},
  {"pipes","配管の海",   1,G_Flow,   TS(0,1,2,22,21,6, 1,2,-1),   {0xC8,0x98,0x20},5,  {4,3,-4},     {{25,4},{29,8},{15,36},{37,14}},54},
  {"ice","冷却材の氷原", 1,G_Ice,    TS(1,2,2,13,22,30, 4,6,8),   {0xA0,0xE8,0xFF},7,  {2,6,10},     {{6,25},{26,42},{27,39},{24,43}},46},
  // ---- 層 III 深場（暗い）
  {"vent","熱水の海",    2,G_Vent,   TS(0,1,2,38,17,6, 0,0,0),    {0xE8,0x68,0x10},5,  {10,3,-4},    {{30,4},{29,11},{7,28},{41,14}},60},
  {"bones","骨の谷",     2,G_Ambush, TS(0,1,2,40,34,22, 2,2,1),   {0xB0,0xA0,0x70},4,  {6,5,0},      {{30,4},{9,31},{39,33},{47,3}},58},
  {"crystal","結晶の森", 2,G_Bounce, TS(2,1,0,26,12,30, 0,0,4),   {0xC0,0x38,0xE0},5,  {5,-2,10},    {{25,46},{42,26},{21,36},{24,37}},62},
  {"gravity","重力の乱れ",2,G_Gravity,TS(2,1,0,24,22,10, 0,0,0),  {0xA8,0xD8,0x30},4,  {2,6,-4},     {{4,46},{38,31},{39,28},{34,43}},52},
  {"nano","機械の珊瑚",  2,G_Sticky, TS(1,1,2,8,34,20, 0,0,0),    {0x30,0xE0,0x70},4,  {-4,8,2},     {{25,16},{18,29},{23,36},{37,35}},66},
  // ---- 層 IV 星船の域（最も暗い）
  {"trench","海溝",      3,G_Trench, TS(0,1,2,11,13,22, 0,0,0),   {0x38,0x20,0xB0},3,  {-2,-4,6},    {{30,4},{11,38},{39,28},{47,40}},40},
  {"crater","墜落痕",    3,G_Radiation,TS(0,1,2,30,8,21, 1,0,0),  {0xE0,0x38,0x90},4,  {8,-4,4},     {{4,30},{29,31},{7,23},{41,14}},48},
  {"hull","星船の外殻",  3,G_Beam,   TS(0,1,2,16,21,19, 0,2,2),   {0x38,0xB0,0xE8},3,  {0,5,8},      {{25,46},{42,26},{23,36},{35,37}},50},
  {"stasis","時の淀み",  3,G_Time,   TS(0,1,2,26,22,8, 2,1,-1),   {0xE8,0xC0,0x38},3,  {8,5,-6},     {{46,30},{42,38},{39,21},{43,34}},48},
  {"core","星船の核",    3,G_Pulse,  TS(2,1,0,10,26,28, 2,4,6),   {0x90,0xFF,0xE8},5,  {2,10,12},    {{25,46},{38,42},{39,36},{14,40}},42},
 }};
 return t;
}
#undef TS
// 魚の色違い（species の番号ごと）。絵は kind の 4 種だけなので、足りない魚は色違いで代用する（0〜3 は元の絵のまま）。12 通り
inline const std::array<TintSpec,12>& fishTints(){
 static const std::array<TintSpec,12> t={{
  {{0,1,2},{16,16,16},{0,0,0}},      // 0 元
  {{0,1,2},{22,15,9},{0,0,0}},       // 1 橙
  {{0,1,2},{11,20,12},{0,0,0}},      // 2 緑
  {{0,1,2},{16,11,21},{0,1,2}},      // 3 紫
  {{0,1,2},{21,12,16},{2,0,1}},      // 4 桃
  {{2,1,0},{16,16,16},{0,0,0}},      // 5 赤と青を入れ替え
  {{0,1,2},{23,19,8},{0,0,0}},       // 6 金
  {{0,1,2},{9,20,22},{0,0,0}},       // 7 青緑
  {{0,1,2},{24,10,10},{0,0,0}},      // 8 赤
  {{0,1,2},{16,16,16},{5,5,5}},      // 9 淡い
  {{0,1,2},{10,13,20},{0,0,2}},      // 10 紺
  {{1,2,0},{16,16,16},{0,0,0}},      // 11 色相をずらす
 }};
 return t;
}
inline constexpr int fishTintIndex(int species){return species<4?0:1+((species*7+2)%11);}
// ---- 区へのバイオームの割り当て。層ごとに 5 種の並びをシードで決め、その先頭 3 つを層の 3 区へ（同じ層の中で重ならない）。先頭は biomeRow（釣りの海の豊かさが引く）と同じ
inline uint64_t biomeMix(uint64_t v){v+=0x9e3779b97f4a7c15ULL;v=(v^(v>>30))*0xbf58476d1ce4e5b9ULL;v=(v^(v>>27))*0x94d049bb133111ebULL;return v^(v>>31);}
inline int biomeRow(uint64_t seaSeed,int layer){return layer*5+int(biomeMix(seaSeed^biomeMix(uint64_t(layer)+0xb10eULL))%5);}
inline int zoneBiome(uint64_t seaSeed,int zone){
 const int layer=zone<0?0:zone>=12?3:zone/3,k=zone<0?0:zone%3;
 int perm[5]={0,1,2,3,4};const int first=biomeRow(seaSeed,layer)-layer*5;perm[0]=first;perm[first]=0;   // 先頭は biomeRow の 1 種
 uint64_t h=biomeMix(seaSeed^biomeMix(uint64_t(layer)*0x5151ULL+0xb10fULL));
 for(int i=4;i>=2;i--){const int j=1+int(h%uint64_t(i));h=biomeMix(h);const int tmp=perm[i];perm[i]=perm[j];perm[j]=tmp;}   // 先頭以外を並べ替える
 return layer*5+perm[k];
}
// ---- 魚の選び方。kind（0 AJI・1 TAI・2 TAKO・3 星）ごとに 2 種。珍しい 1 種（[1]）は 1/5（星は 1/3）。h は置き場所から決まる値
inline int speciesFor(int bio,int kind,uint32_t h){
 if(bio<0||bio>=BIOMES||kind<0||kind>3)return kind<0?0:kind>3?3:kind;
 const int mod=kind==3?3:5;return biomeDefs()[size_t(bio)].sp[kind][(h>>5)%uint32_t(mod)==0?1:0];
}
// どのバイオームで出るか（種ごとのビット。図鑑）
inline uint32_t speciesBiomes(int species){uint32_t m=0;for(int b=0;b<BIOMES;b++)for(int k=0;k<4;k++)for(int j=0;j<2;j++)if(biomeDefs()[size_t(b)].sp[k][j]==species)m|=1u<<b;return m;}
// ---- 仕掛けの効き。Game が毎コマ（いまの区のバイオームから）引く。1 か所に数字を集める
struct BiomeFx{
 float swim=1,accel=1,dashDecay=1,drain=1,light=1,sense=1,fishTime=1,shardMul=1;
 float swayY=0,pushX=0;          // 潮の上下の揺れ（px/s）・核の脈動の左右の流れ（px/s）
 float shotSpeed=1,shotPull=0,shotGravity=0;   // 泡: 速さ・金属への引き寄せ（px/s²）・落ちる（px/s²）
 int bounces=0;                  // 泡の跳ね返り回数
 bool beam=false,compass=false,sticky=false;  // 星船の外殻の見張りの光・磁石の羅針の狂い
 float depthValue=0;             // 深いほど高い魚（海溝。最下部で +この割合）
 float down=1;                   // 海溝の下降流の強さの倍率（スーツの推進で弱まる）
};
// 仕掛けの効き。p はスーツの備え（rig.hpp の Prot。0=備え無し＝従来どおり・1=その仕掛けを消す）。備えは「仕掛けの強さ」だけを弱め、バイオームの魚や地形は変えない
inline BiomeFx biomeFx(int bio,const Prot&p=Prot{}){
 BiomeFx f;if(bio<0||bio>=BIOMES)return f;
 switch(biomeDefs()[size_t(bio)].gim){
  case G_Kelp:f.swim=.86f;f.shotSpeed=.9f;break;                       // 海藻に絡まる
  case G_Treasure:f.shardMul=2.f;break;                                 // 看板の陰の宝
  case G_Sway:f.swayY=22.f;break;                                       // 波で上下に揺すられる
  case G_Dim:f.light=.8f;break;                                         // 視界が狭い
  case G_Magnet:f.shotPull=230.f*(1.f-p.mag);f.compass=p.mag<.6f;break;                  // 泡が金属に引かれて曲がる・羅針が狂う
  case G_Ice:f.accel=.33f+(1.f-.33f)*p.ice;f.dashDecay=.4f+(1.f-.4f)*p.ice;break;                        // 滑る
  case G_Vent:break;                                                    // 噴出の上昇流（地形の Current）と、そこで空気が減る（Game）
  case G_Ambush:f.sense=1.35f;break;                                    // 暗がりから飛び出す魚
  case G_Bounce:f.bounces=2;break;                                      // 泡が跳ね返る
  case G_Gravity:f.shotGravity=300.f*(1.f-p.grav);break;                             // 泡が下へ落ちる
  case G_Sticky:f.swim=.9f;f.sticky=true;break;                                       // ナノマシンの粘り（岩の近くでさらに遅い。Game）
  case G_Trench:f.depthValue=.6f;f.down=1.f-.7f*p.trench;break;                                 // 深いほど高い魚（下へ落ちる流れは地形の Current）
  case G_Radiation:f.drain=1.f+.3f*(1.f-p.rad);f.shardMul=3.f;break;                   // 放射で空気が減る・溶けた金属の宝
  case G_Beam:f.beam=true;break;                                        // 見張りの光が魚を逃がす
  case G_Time:f.fishTime=.55f;f.swim=.8f+.2f*p.time;break;                         // 時間が遅い
  case G_Pulse:f.pushX=70.f;break;                                      // 核の脈動で流れが周期的に変わる
  default:break;
 }
 return f;
}
}
