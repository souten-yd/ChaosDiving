// 新しい潜水（dive3）の海底。海ごとのシード（海のシード）から、40x13 マスの地図と置き物を整数だけで作る。
// 浮動小数を決まりに使わない（機種ごとに違う地図になるのを防ぐ）。生成は Arduino・M5 に依存しない（firmware と host の試験・見本で同じコード）。
// 構成:
//   BiomeParams   … 地形の性格（開け具合・洞窟の多さ・縦穴・流れの数・魚の数ほか）。既定値＝手描きの地図に近い海。将来 20 種の表になる。
//   generateZone(seaSeed, zoneIndex, params) … 1 区＝1 枚の地図。海は将来「区」の連なり（右へ進むと次の区。3・6・9 区に星灯標＝lamp）。
//   Prefab / stampPrefab … 手で設計した部屋（'#'/'.' の型＋出入口）を地図へ押し込む口。遺棄船・洞窟・遺棄ビルなどの入口や中の繋ぎに使う。
//   Placed        … 置き物（魚・流れ・隠し場所・星・入口・灯標）は「種類＋座標」の一覧。地形が決めるもの（Seabed::items）と、日ごとのもの（spawn）。
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>
namespace dive3 {
// 縦: 水面から海底までの 1 区。上の SEA_OFF 行は開けた広い水、下の CORE_ROWS 行が海底の地形（従来の 13 行の海をそのまま下へ置く）
constexpr int TILE=48,COLS=40,CORE_ROWS=13,SEA_OFF=15,ROWS=CORE_ROWS+SEA_OFF;
struct Pt{float x=0,y=0;};
inline Pt P(float c,float r){return {c*TILE,r*TILE};}
struct Current{float x0,x1,y0,y1,vx,vy;uint8_t mode=0;float per=0,ph=0;bool grav=false;};   // grav: 重力の乱れの部屋（D7。Placed の tag 9）。スーツの重力の備えで弱まる
//   // mode: 0 一定の流れ・1 昇降機（vy が周期 per・位相 ph で上下に入れ替わる）・2 重力の切れた区画（vx の大きさで、向きが周期 per でゆっくり回る）
// その時刻の流れ（mode 0 は一定）。決まり（dive3.hpp）と見た目（dive3_view.h）が同じ式を引く
inline void curNow(const Current&C,float t,float&vx,float&vy){
 if(C.mode==1&&C.per>0.f){const float s=std::sin(6.2832f*t/C.per+C.ph);const float k=s>.6f?1.f:s<-.6f?-1.f:s/.6f;vx=C.vx;vy=C.vy*k;return;}
 if(C.mode==2&&C.per>0.f){const float a=6.2832f*t/C.per+C.ph;vx=C.vx*std::cos(a);vy=C.vx*std::sin(a);return;}
 vx=C.vx;vy=C.vy;}
template<int R> struct FieldT{std::array<float,COLS*R> d;};
using Field=FieldT<ROWS>;
// ---- 整数の乱数（決まった種で決まった並び）
inline uint64_t mix64(uint64_t v){v+=0x9e3779b97f4a7c15ULL;v=(v^(v>>30))*0xbf58476d1ce4e5b9ULL;v=(v^(v>>27))*0x94d049bb133111ebULL;return v^(v>>31);}
struct IRng{
 uint64_t s;explicit IRng(uint64_t x=1):s(x?x:1){}
 uint64_t next(){s+=0x9E3779B97F4A7C15ULL;uint64_t z=s;z=(z^(z>>30))*0xBF58476D1CE4E5B9ULL;z=(z^(z>>27))*0x94D049BB133111EBULL;return z^(z>>31);}
 int below(int n){return n<=1?0:int((next()>>11)%uint64_t(n));}
 int range(int a,int b){return a+below(b-a+1);}   // a..b
 bool pct(int p){return below(100)<p;}
};
// ---- 置き物
enum class ObjKind:uint8_t{School,Ika,Tako,Star,Shard,Beacon,Secret,Current,Entrance,Lamp,Key,Switch,Chest,Note,DunExit,Guard,Door,DunGate,Turret,Crystal};   // Crystal: 泡で灯す結晶（D6。tag=結晶の番号）
//   // Key〜DunGate はスペシャルダンジョン（dungeon.hpp）: 鍵・電源の盤・宝箱・記録の端末・出口の扉・番人（巡回する作業ロボ）・扉（閉じている間は岩）・入口の船体（その四角の岩を鉄板の帯で描く）   // Lamp: 星灯標（区 3・6・9 の右端の近く。灯すと次の潜水の出発点になる）。Beacon は空気の足し（各区に 2 つ）
// 座標は「マス」の単位（1 マス＝48px）。School: n 匹・ax,ay は泳ぐ幅(px)。Secret/Current: (c,r) 左上・w,h マス数。Current: vx,vy は流れ(px/s)。Entrance: tag は入口の種類
struct Placed{ObjKind kind=ObjKind::School;float c=0,r=0;int n=0;float ax=0,ay=0,w=0,h=0,vx=0,vy=0;int tag=0;};
// ---- 地形の性格。既定値は手描きの地図に近い海
struct BiomeParams{
 int shallowRows=3;      // 浅場の開いた行（1..N）
 int shallowEnd=32;      // 浅場が終わる列（±2）。この右は岩
 int ceilBumpPct=35;     // 天井のでこぼこ（岩が垂れる）の出やすさ
 int rockReef=46,rockDeep=54;   // 岩礁・深場の初めの岩の％（洞窟の多さ・狭さ）
 int caSteps=2;          // なめらかにする回数
 int pillarPct=3;        // 開けた所の 1 マスの柱の％
 int shafts=2;           // 余分な縦穴の数
 int passage=1;          // 通路の幅（1 か 2）
 int currents=2;         // 流れの数（0..2）
 int corridorMin=14;     // 流れの通路の最小の長さ（マス）
 int hazards=0;          // 危険の数（今回は未使用。将来の置き場）
 int schools=4,ika=5,tako=5,shards=52;   // 魚・かけらの数（日ごとの倍率は spawn へ）
 int wSchools=6,wIka=5,wShards=40,wMigrate=2;   // 開けた水（上の SEA_OFF 行）の群れ・イカ・かけら・回遊の群れの数（海底の数 schools・ika・shards とは別）
 int spires=5;           // 海底から水の中へ伸びる岩の柱の数
 int fishSet=0,palette=0;   // 魚の組み合わせの番号・色の変え方の番号（今回は 0 だけ）
 // ---- 海の連なり（12 区）。generateZone を単独で使うときは全部の既定どおり（端は閉じ・星あり・灯標なし）
 bool linkL=false,linkR=false;   // 左・右の隣の区へ通じる（端の列を開ける。開ける行は seamRow が両側で同じに決める）
 uint64_t seaSeed=0;int zoneNo=0;   // linkL/linkR のとき、海のシードと区の番号（境目の行を決める）
 bool starCore=true;     // 星船の核の星（右下の奥）を置く。連なりでは区 12 だけ
 bool lampItem=false;    // 星灯標（Lamp）を右端の近くに置く。連なりでは区 3・6・9
 bool weatherStar=true;  // 霧・嵐の日に足す星をこの区に置く（連なりでは層ごとに 1 区）
 int layer=0;            // 層 0..3（浅場・中層・深場・星船の域）
 int dark=0;             // 層の暗さ（周りの明るさを 0..16 の段で下げる量。水面の近くは変えない）
 // ---- 20 のバイオーム（biomes.hpp）。bio=-1 は単独の地図。以下は水の中の地形の部品（0 なら従来どおり）
 int bio=-1;             // バイオームの番号 0..19
 uint8_t gim=0;          // 仕掛け（biomes.hpp の Gim）
 int spireW=2,spireH=6;  // 海底から伸びる岩の柱の太さ（1..spireW）・高さ（2..spireH）
 int shelves=0,shelfW0=5,shelfW1=9,shelfR0=8,shelfR1=SEA_OFF,shelfGap=0;   // 棚・氷の天井・外殻の板（水の中の横長の板。行 shelfR0..R1・長さ W0..W1・隙間 shelfGap か所）
 int floaters=0;         // 浮く岩（2x2〜3x2）の数
 int ruins=0,arches=0,hulls=0,pipes=0;   // 港町の家・骨のアーチ・斜めの船体・配管の数
 int vents=0,drafts=0;   // 熱水の噴出（上へ流す）・海溝の下降流（下へ流す）の数
 int curMul=100;         // 流れの通路の強さ（%）
};
// 境目（区 b と b+1 の間）の通り道の行。核の 4..7 行（2 行分）。両側の区が同じ値を引く
inline int seamRow(uint64_t seaSeed,int boundary){return 4+int(mix64(seaSeed^mix64(uint64_t(boundary)*0x9e37ULL+0x5ea1ULL))%4);}
inline const BiomeParams& defaultBiome(){static const BiomeParams p;return p;}
// ---- 海の連なり（12 区）の層とバイオーム。層 I 浅場（区 1〜3）・II 中層（4〜6）・III 深場（7〜9）・IV 星船の域（10〜12）。
// バイオームは 20 種（層ごとに 5 種。WORLD_PLAN.md の 3 節）。表は下の fillBiomeTable。層の 3 区には、その層の 5 種からシードで 3 種を並べる（biomes.hpp の zoneBiome）。
constexpr int ZONES=12,LAYERS=4,BIOME_ROWS=20;
inline int layerOfZone(int zone){return zone<0?0:zone>=ZONES?LAYERS-1:zone/3;}
}
#include "biomes.hpp"
namespace dive3 {
// 20 種の地形の形（BiomeParams）。層の基準（先頭の行の作り）に、バイオームごとの差を重ねる
inline void fillBiomeTable(std::array<BiomeParams,BIOME_ROWS>&a){
 for(int i=0;i<BIOME_ROWS;i++){BiomeParams&p=a[size_t(i)];p=BiomeParams{};p.layer=i/5;p.fishSet=i;p.bio=i;p.gim=uint8_t(biomeDefs()[size_t(i)].gim);}
 auto base=[&](int L,BiomeParams&p){
  switch(L){
   case 0:p.rockReef=44;p.rockDeep=52;p.pillarPct=2;p.shafts=2;p.spires=4;p.schools=4;p.ika=4;p.tako=4;p.wSchools=8;p.wIka=4;p.wMigrate=3;p.dark=0;break;                                   // 浅場: 開けて明るい・群れが多い
   case 1:p.rockReef=50;p.rockDeep=56;p.pillarPct=4;p.shafts=3;p.spires=6;p.schools=3;p.ika=6;p.tako=5;p.wSchools=6;p.wIka=6;p.wMigrate=2;p.dark=3;break;                                 // 中層: 洞と柱が増える・イカが多い・少し暗い
   case 2:p.rockReef=52;p.rockDeep=60;p.pillarPct=5;p.shafts=4;p.spires=7;p.schools=2;p.ika=6;p.tako=7;p.wSchools=4;p.wIka=5;p.wMigrate=1;p.currents=1;p.dark=6;break;                  // 深場: 狭い・タコが多い・暗い
   default:p.rockReef=48;p.rockDeep=58;p.pillarPct=6;p.shafts=3;p.spires=8;p.schools=3;p.ika=7;p.tako=6;p.shards=60;p.wShards=44;p.wSchools=3;p.wIka=6;p.wMigrate=1;p.dark=8;break;   // 星船の域: 柱が多い・かけらが多い・一番暗い
  }};
 for(int i=0;i<BIOME_ROWS;i++)base(i/5,a[size_t(i)]);
 {auto&p=a[0];p.rockReef=40;p.spires=3;p.shafts=1;p.schools=5;p.wSchools=10;p.wMigrate=4;}                                                                    // 入り江の砂地: 基準・群れが多い
 {auto&p=a[1];p.spires=10;p.spireW=1;p.spireH=8;p.pillarPct=1;p.wSchools=6;p.ika=3;p.tako=3;p.dark=1;}                                                         // コンブの森: 縦に伸びる海藻の柱
 {auto&p=a[2];p.rockReef=54;p.rockDeep=58;p.caSteps=1;p.pillarPct=5;p.shafts=4;p.spires=7;p.spireW=1;p.tako=7;p.ika=6;p.wSchools=7;}                              // 珊瑚の礁: 細かい凹凸・小さな洞・タコとイカ
 {auto&p=a[3];p.rockReef=42;p.ruins=3;p.spires=2;p.pillarPct=1;p.shards=60;p.wShards=52;p.shafts=2;p.ika=4;p.tako=3;p.dark=1;}                                  // 沈んだ港町: 家の残骸・宝
 {auto&p=a[4];p.rockReef=38;p.shallowRows=4;p.ceilBumpPct=20;p.spires=2;p.shelves=6;p.shelfW0=5;p.shelfW1=9;p.shelfR0=8;p.shelfR1=SEA_OFF;p.wSchools=7;}        // 潮だまりの棚: 段々の棚
 {auto&p=a[5];p.hulls=4;p.spires=4;p.pillarPct=4;p.shafts=3;p.rockReef=50;p.ika=7;p.wSchools=5;}                                                                // 沈没船の墓場: 斜めの船体
 {auto&p=a[6];p.dark=8;p.rockReef=44;p.caSteps=3;p.spires=3;p.pillarPct=2;p.wSchools=8;p.wIka=8;}                                                                // 光る海: 暗い・開けた水
 {auto&p=a[7];p.pillarPct=7;p.floaters=7;p.spires=6;p.rockReef=52;}                                                                                             // 磁石の岩場: 金属の岩が浮く
 {auto&p=a[8];p.pipes=5;p.currents=2;p.curMul=175;p.corridorMin=18;p.spires=3;p.pillarPct=3;p.rockReef=46;}                                                    // 配管の海: 管の迷路・強い流れ
 {auto&p=a[9];p.shelves=5;p.shelfW0=7;p.shelfW1=12;p.shelfR0=3;p.shelfR1=7;p.shelfGap=2;p.spires=9;p.spireW=1;p.spireH=7;p.shafts=2;p.rockReef=48;p.caSteps=3;} // 冷却材の氷原: 氷の柱・薄い氷の天井
 {auto&p=a[10];p.vents=5;p.spires=8;p.spireH=7;p.tako=8;p.ika=4;p.rockDeep=62;p.currents=1;}                                                                   // 熱水の海: 噴出孔の煙突
 {auto&p=a[11];p.arches=4;p.spires=5;p.rockDeep=58;p.tako=5;p.ika=8;p.wSchools=3;p.dark=7;}                                                                      // 骨の谷: 巨大な肋骨のアーチ
 {auto&p=a[12];p.spires=11;p.spireW=1;p.spireH=7;p.pillarPct=8;p.shafts=5;p.rockDeep=56;p.ika=5;p.dark=5;}                                                      // 結晶の森: 結晶の柱
 {auto&p=a[13];p.floaters=10;p.pillarPct=9;p.spires=3;p.caSteps=1;p.shafts=4;p.dark=6;}                                                                          // 重力の乱れ: 浮く岩
 {auto&p=a[14];p.spires=9;p.pillarPct=5;p.shafts=5;p.floaters=3;p.rockReef=54;p.dark=6;}                                                                          // 機械の珊瑚: 密な珊瑚
 {auto&p=a[15];p.shafts=7;p.drafts=3;p.rockDeep=64;p.spires=3;p.dark=10;p.tako=5;}                                                                                // 海溝: 深い縦穴・下へ落ちる流れ
 {auto&p=a[16];p.pillarPct=3;p.spires=3;p.caSteps=3;p.shards=78;p.wShards=56;p.rockReef=44;p.dark=8;}                                                            // 墜落痕: 焼けたクレーター・溶けた金属
 {auto&p=a[17];p.shelves=4;p.shelfW0=8;p.shelfW1=14;p.shelfR0=8;p.shelfR1=SEA_OFF;p.shelfGap=1;p.spires=6;p.rockReef=46;}                                         // 星船の外殻: 船体の板・継ぎ目
 {auto&p=a[18];p.floaters=5;p.spires=5;p.caSteps=3;p.dark=8;}                                                                                                     // 時の淀み: 歪んだ泡の球
 {auto&p=a[19];p.arches=3;p.spires=10;p.shafts=5;p.pillarPct=7;p.shards=64;p.wShards=48;p.dark=9;}                                                                // 星船の核: 回路の床・光の柱
}
inline const std::array<BiomeParams,BIOME_ROWS>& biomeTable(){
 static const std::array<BiomeParams,BIOME_ROWS> t=[]{std::array<BiomeParams,BIOME_ROWS> a;fillBiomeTable(a);return a;}();
 return t;
}
// その海のその区のバイオームの行（層の 3 区に 5 種から 3 種。biomes.hpp の zoneBiome）
inline BiomeParams zoneParams(uint64_t seaSeed,int zone){
 BiomeParams p=biomeTable()[size_t(zoneBiome(seaSeed,zone))];
 p.seaSeed=seaSeed;p.zoneNo=zone;p.linkL=zone>0;p.linkR=zone<ZONES-1;p.starCore=zone==ZONES-1;p.lampItem=zone%3==2&&zone<ZONES-1;p.weatherStar=zone%3==1;
 return p;
}
// ---- 自動で並べる絵（autotile）の決まり。tools/terrain_autotile.py と同じ（試験で突き合わせる）
// 岩のマスごとに、水（開き）の向き 4 つ（北1・東2・南4・西8）と、斜めの角の水 4 つ（左上16・右上32・右下64・左下128。両隣が岩のときだけ）で 47 通り。
// 帯は 7 つ（0 浅場: 砂と珊瑚の岩・1 中層: 青い岩と藻・2 深場: 玄武岩と光る苔・3 星船の域: 金属板と回路・4 遺棄船・ダンジョンの船体: 錆びた鉄板と窓と配管・5 鳴き洞: 湿った岩と鍾乳石・鉱脈と坑木・6 旧・海洋研究所: タイル張りの壁とガラスと配管）。0〜3 は区の層（BiomeParams::layer）で決まり、4〜6 はダンジョンの部屋と入口（DunGate）だけ。
// 1 帯 78 枚: 素の岩 8 変種・まっすぐな縁（北・東・南・西）は 4 変種ずつ・薄い板（北と南）と細い柱（東と西）は 3 変種ずつ・外の角（2 辺）と内の角（斜め 1 つ）は 2 変種ずつ・残りは 1 つ。計 546 枚（7 帯）
constexpr int BANK_SLOT=78,BANK_BANDS=12,BANK_TILES=BANK_SLOT*BANK_BANDS,BANK_PLAIN=8;
inline const std::array<uint8_t,256>& clsTable(){
 static std::array<uint8_t,256> t=[]{std::array<uint8_t,256> a;a.fill(255);int n=0;
  for(int code=0;code<256;code++){int o=code&15,d=code>>4;bool ok=true;
   if((d&1)&&(o&9))ok=false;if((d&2)&&(o&3))ok=false;if((d&4)&&(o&6))ok=false;if((d&8)&&(o&12))ok=false;
   if(ok)a[code]=uint8_t(n++);}
  return a;}();
 return t;
}
// その型（code）の変種の数
inline int autotileVariants(int code){
 if(code==0)return BANK_PLAIN;
 if(code==1||code==2||code==4||code==8)return 4;
 if(code==5||code==10)return 3;
 if(code==3||code==6||code==12||code==9||code==16||code==32||code==64||code==128)return 2;
 return 1;
}
// 型（code）の最初の番号（帯の中）。型の順（clsTable）に変種の数だけ並ぶ
inline const std::array<uint8_t,256>& slotBaseTable(){
 static std::array<uint8_t,256> t=[]{std::array<uint8_t,256> a;a.fill(255);int n=0;
  for(int ord=0;ord<47;ord++)for(int code=0;code<256;code++)if(clsTable()[size_t(code)]==ord){a[size_t(code)]=uint8_t(n);n+=autotileVariants(code);break;}
  return a;}();
 return t;
}
constexpr int DUN_BANDS=8;   // ダンジョンの壁の帯の数（帯 4〜8。ダンジョンの番号＋4）
inline int bandOfLayer(int layer){return layer<0?0:layer>=BANK_BANDS?BANK_BANDS-1:layer;}
// 鳴き洞・研究所（帯 5・6）の素の壁の変種の選び方: 0〜3（面の質感）がほとんどで、4〜7（水晶・鉱脈・札・窓などの目立つ物）はまれ（洞は 1/32 ずつ・研究所は 2/32 ずつ）。
// 目立つ物が壁じゅうに並ぶと雑然とするので、まれにだけ出す（tools/terrain_autotile.py の plain_variant と同じ）
inline int autotilePlainVariant(uint32_t k,int band=5){k%=32u;if(band>=6)return k<24u?int(k%4u):4+int((k-24u)/2u);return k<28u?int(k%4u):4+int(k-28u);}
inline uint16_t autotileIndex(int code,int c,int r,uint64_t seed,int layer=0){
 uint32_t h=uint32_t(c)*73856093u^uint32_t(r)*19349663u^(uint32_t(seed)*2654435761u);h^=h>>13;h*=0x5bd1e995u;h^=h>>15;
 const int band=bandOfLayer(layer);
 const int slot=int(slotBaseTable()[size_t(code)])+(code==0&&band>=5?autotilePlainVariant(h>>7,band):int((h>>7)%uint32_t(autotileVariants(code))));
 return uint16_t(band*BANK_SLOT+slot);
}
// ---- 海底
template<int R> struct SeabedT{
 std::array<char,COLS*R> m;uint64_t seed=0;int zone=0,layer=0,bio=-1;bool hand=false,lamp=false;   // layer: 層 0..3（地形の絵の帯・飾りの組み合わせ）
 int exitCol=3;Pt exit,start;int exitRow=0;float exitCost=0;int dark=-1;   // exitRow・exitCost: 帰還の場の種の行と初めの道のり（ダンジョンの出口の扉。普通の区は行 0・0）／dark: ダンジョンの部屋の暗さ（-1=層から）

 std::vector<Placed> items;       // 地形が決める置き物（Current・Secret・Beacon・Star・Entrance）
 std::vector<Current> currents;   // items の Current から（決まりが引く）
 bool hasSecret=false;float secX0=0,secX1=0,secY0=0,secY1=0;   // 隠し場所の長方形(px)
 Pt beacon[2],star,lampPos,shaft;bool hasStar=false;int shaftCol=-1;int gateC=-1,gateR=-1;   // 隠し場所の入口のマス（海藻の幕を掛ける）
 std::array<uint8_t,COLS*R> lock;   // 1: 掘ってはいけない岩（星の窪み・隠し場所の囲い）／2: 空きのまま残す（隠し場所。小さくても埋めず、つなぐ）
 std::array<uint16_t,COLS*R> tiles;   // 見た目の地図（tileset の番号。0xFFFF=水）
 mutable FieldT<R> exitF;mutable bool exitOk=false;
 // 帰還の場（exitF）の種: homeHere=この区に出口（港の出口か、出発した灯標の浮上口）がある。edgeCol>=0 のときは、その列（0 か COLS-1）の各行を edgeCost（出口までの道のり。負は届かない）から始める
 bool homeHere=true;int edgeCol=-1;std::array<float,R> edgeCost;
 SeabedT(){m.fill('#');lock.fill(0);tiles.fill(0xFFFF);edgeCost.fill(-1.f);}
 bool solid(int c,int r)const{return c<0||r<0||c>=COLS||r>=R||m[size_t(r)*COLS+c]=='#';}
 char& at(int c,int r){return m[size_t(r)*COLS+c];}
 // 出口と周りの寸法から、items・currents・隠し場所・星・灯標・見た目の地図を引き直す
 void finalize(){
  currents.clear();hasSecret=false;Pt noP;beacon[0]=beacon[1]=star=lampPos=noP;hasStar=false;int nb=0;
  for(auto&o:items){
   if(o.kind==ObjKind::Current){Current cu{o.c*TILE,(o.c+o.w)*TILE,o.r*TILE,(o.r+o.h)*TILE,o.vx,o.vy};cu.mode=uint8_t(o.n);cu.per=o.ax;cu.ph=o.ay;cu.grav=o.tag==9;currents.push_back(cu);}
   else if(o.kind==ObjKind::Secret){hasSecret=true;secX0=o.c*TILE;secX1=(o.c+o.w)*TILE;secY0=o.r*TILE;secY1=(o.r+o.h)*TILE;}
   else if(o.kind==ObjKind::Beacon&&nb<2)beacon[nb++]=P(o.c,o.r);
   else if(o.kind==ObjKind::Star){star=P(o.c,o.r);hasStar=true;}
   else if(o.kind==ObjKind::Lamp)lampPos=P(o.c,o.r);
  }
  exitOk=false;
  for(int r=0;r<R;r++)for(int c=0;c<COLS;c++){
   if(!solid(c,r)){tiles[size_t(r)*COLS+c]=0xFFFF;continue;}
   int code=0;if(!solid(c,r-1))code|=1;if(!solid(c+1,r))code|=2;if(!solid(c,r+1))code|=4;if(!solid(c-1,r))code|=8;
   if(!(code&9)&&!solid(c-1,r-1))code|=16;if(!(code&3)&&!solid(c+1,r-1))code|=32;if(!(code&6)&&!solid(c+1,r+1))code|=64;if(!(code&12)&&!solid(c-1,r+1))code|=128;
   tiles[size_t(r)*COLS+c]=autotileIndex(code,c,r,seed,layer);
  }
  for(auto&o:items)if(o.kind==ObjKind::DunGate)for(int r=int(o.r);r<int(o.r+o.h)&&r<R;r++)for(int c=int(o.c);c<int(o.c+o.w)&&c<COLS;c++){uint16_t&t=tiles[size_t(r)*COLS+c];if(t!=0xFFFF)t=uint16_t((3+(o.tag<1?1:o.tag>DUN_BANDS?DUN_BANDS:o.tag))*BANK_SLOT+t%BANK_SLOT);}   // 入口: 岩を、そのダンジョンの帯（4 船体・5 洞・6 研究所・7 格納庫・8 冬眠区画）で描く
 }
 int openCount()const{int n=0;for(char ch:m)n+=ch=='.';return n;}
};
using Seabed=SeabedT<ROWS>;using CoreSeabed=SeabedT<CORE_ROWS>;
// 出口の場所（ここから 4 方向で繋がる空きが「届く所」）。斜めの抜けは、両隣が空きのときだけ（決まりの distField と同じ）
template<int R> inline int reachFill(const SeabedT<R>&sb,std::vector<uint8_t>&seen){
 seen.assign(COLS*R,0);int sc=sb.exitCol,sr=1;if(sb.solid(sc,sr))return 0;
 std::vector<int> q;q.push_back(sr*COLS+sc);seen[sr*COLS+sc]=1;
 for(size_t h=0;h<q.size();h++){int c=q[h]%COLS,r=q[h]/COLS;
  static const int DC[4]={1,-1,0,0},DR[4]={0,0,1,-1};
  for(int k=0;k<4;k++){int nc=c+DC[k],nr=r+DR[k];if(sb.solid(nc,nr)||seen[nr*COLS+nc])continue;seen[nr*COLS+nc]=1;q.push_back(nr*COLS+nc);}}
 return int(q.size());
}
// つながりの手当て: 出口から届かない空きは、小さければ岩で埋め、大きければ最短で掘ってつなぐ（塞がった空洞を作らない）
template<int R> inline void repairConnectivity(SeabedT<R>&sb){
 std::vector<uint8_t> seen;
 for(int iter=0;iter<80;iter++){
  reachFill(sb,seen);
  std::vector<int> label(COLS*R,-1);int nl=0;std::vector<int> size;std::vector<int> first;
  for(int i=0;i<COLS*R;i++){
   if(sb.m[i]!='.'||seen[i]||label[i]>=0)continue;
   std::vector<int> q{i};label[i]=nl;
   for(size_t h=0;h<q.size();h++){int c=q[h]%COLS,r=q[h]/COLS;static const int DC[4]={1,-1,0,0},DR[4]={0,0,1,-1};
    for(int k=0;k<4;k++){int nc=c+DC[k],nr=r+DR[k];if(sb.solid(nc,nr))continue;int j=nr*COLS+nc;if(seen[j]||label[j]>=0)continue;label[j]=nl;q.push_back(j);}}
   size.push_back(int(q.size()));first.push_back(i);nl++;
  }
  if(!nl)return;
  int big=-1;
  for(int L=0;L<nl;L++){
   bool keep=false;for(int i=0;i<COLS*R;i++)if(label[i]==L&&sb.lock[size_t(i)]==2)keep=true;
   if(size[L]<8&&!keep){for(int i=0;i<COLS*R;i++)if(label[i]==L)sb.m[i]='#';}
   else if(big<0)big=L;   // 大きい空洞（または残す空洞）を 1 つずつつなぐ
  }
  if(big<0)continue;
  // 届く所の全部から、中の岩も通って最短で大きい空洞へ
  std::vector<int> prev(COLS*R,-2),q;
  for(int i=0;i<COLS*R;i++)if(seen[i]){prev[i]=-1;q.push_back(i);}
  int hit=-1;
  for(size_t h=0;h<q.size()&&hit<0;h++){int c=q[h]%COLS,r=q[h]/COLS;static const int DC[4]={1,-1,0,0},DR[4]={0,0,1,-1};
   for(int k=0;k<4;k++){int nc=c+DC[k],nr=r+DR[k];if(nc<1||nr<1||nc>COLS-2||nr>R-2)continue;int j=nr*COLS+nc;if(prev[j]!=-2||(sb.lock[size_t(j)]&&label[j]!=big))continue;prev[j]=q[h];
    if(label[j]==big){hit=j;break;}q.push_back(j);}}
  if(hit<0){for(int i=0;i<COLS*R;i++)if(label[i]==big)sb.m[i]='#';continue;}
  for(int j=prev[hit];j>=0&&!seen[j];j=prev[j])sb.m[j]='.';
 }
}
// ---- 手で設計した部屋（プレハブ）。rows は '#'/'.'。doors は部屋の中の座標（外の水へ繋がる出入口。必ず空きにする）。ex,ey は入口の目印（無ければ -1）
struct Door{int x,y;};
struct Prefab{int w=0,h=0;std::vector<std::string> rows;std::vector<Door> doors;int ex=-1,ey=-1,tag=0;};
// (c0,r0) へ押し込む。外の枠（0 行・12 行・0 列・39 列）には出ない。押し込んだ後に出入口が出口から届くよう手当てする。戻りは押し込めたか
inline bool stampPrefab(Seabed&sb,const Prefab&pf,int c0,int r0){
 if(pf.w<=0||pf.h<=0||int(pf.rows.size())!=pf.h)return false;
 if(c0<1||r0<1||c0+pf.w>COLS-1||r0+pf.h>ROWS-1)return false;
 for(auto&row:pf.rows)if(int(row.size())!=pf.w)return false;
 for(int y=0;y<pf.h;y++)for(int x=0;x<pf.w;x++)sb.at(c0+x,r0+y)=pf.rows[y][x]=='#'?'#':'.';
 for(auto&d:pf.doors)if(d.x>=0&&d.y>=0&&d.x<pf.w&&d.y<pf.h)sb.at(c0+d.x,r0+d.y)='.';
 repairConnectivity(sb);
 if(pf.ex>=0&&pf.ey>=0){Placed e;e.kind=ObjKind::Entrance;e.c=float(c0+pf.ex)+.5f;e.r=float(r0+pf.ey)+.5f;e.tag=pf.tag;sb.items.push_back(e);}
 sb.finalize();return true;
}
// ---- 手描きの地図（v3 の最初の固定の海。試験・見本・素材の既定の地図として残す）。従来の 13 行を、開けた水（SEA_OFF 行）の下へ置く（行 0〜2 はそのまま・行 3 以降を SEA_OFF 行下げる）
inline const Seabed& handmade(){
 static const Seabed sb=[]{
  static const char* const MAP[CORE_ROWS]={
   "##..####################################","#.......####......########......########","#..........#.........####.........######","#.................................######",
   "###...####....###......######...########","#......######################....#######","#..#..........................#...######","####......####..#####.....##......######",
   "######....######....###...#####..#######","#######..########.....................##","####.......####...######....###.......##","####...........................##.....##",
   "########################################"};
  Seabed s;s.hand=true;s.gateC=3;s.gateR=5+SEA_OFF;s.exitCol=3;s.exit=P(3,.45f);s.start=P(3.3f,1.9f);
  for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++){
   const int cr=r<3?r:r<3+SEA_OFF?-1:r-SEA_OFF;   // 開けた水の行は枠だけ岩
   s.m[size_t(r)*COLS+c]=cr>=0?MAP[cr][c]:(c==0||c==COLS-1?'#':'.');}
  auto sh=[](Placed a){if(a.r>=3)a.r+=SEA_OFF;return a;};
  Placed a;a.kind=ObjKind::Current;a.c=10;a.r=6;a.w=19;a.h=1;a.vx=-62;s.items.push_back(sh(a));
  a=Placed{};a.kind=ObjKind::Current;a.c=11;a.r=11;a.w=19;a.h=1;a.vx=62;s.items.push_back(sh(a));
  a=Placed{};a.kind=ObjKind::Secret;a.c=0;a.r=5;a.w=3;a.h=2;s.items.push_back(sh(a));
  a=Placed{};a.kind=ObjKind::Beacon;a.c=19.5f;a.r=5;s.items.push_back(sh(a));
  a=Placed{};a.kind=ObjKind::Beacon;a.c=36.6f;a.r=12;s.items.push_back(sh(a));
  a=Placed{};a.kind=ObjKind::Star;a.c=34.2f;a.r=9.95f;s.items.push_back(sh(a));
  s.finalize();return s;}();
 return sb;
}
// ---- 生成
inline bool seabedSane(const Seabed&sb);
// 海底の核（従来の 13 行の海。行番号はこの中の座標）。generateZone がこれを下に置き、上へ開けた水を足す
inline CoreSeabed generateCore(uint64_t seaSeed,int zoneIndex,const BiomeParams&p){
 CoreSeabed sb;sb.seed=mix64(seaSeed^mix64(uint64_t(zoneIndex)+0x5eabedULL));sb.zone=zoneIndex;sb.lamp=zoneIndex>0&&(zoneIndex+1)%3==0;
 IRng R(sb.seed);
 auto carve=[&](int c,int r){if(c>=1&&c<=COLS-2&&r>=1&&r<=CORE_ROWS-2&&sb.lock[size_t(r)*COLS+size_t(c)]!=1)sb.at(c,r)='.';};
 auto fill=[&](int c,int r){if(c>=1&&c<=COLS-2&&r>=1&&r<=CORE_ROWS-2&&sb.lock[size_t(r)*COLS+size_t(c)]!=2)sb.at(c,r)='#';};
 auto sgn=[](int v){return v>0?1:v<0?-1:0;};
 const int E=R.range(2,6);sb.exitCol=E;sb.exit=P(float(E),.45f);sb.start=P(float(E)+.3f,1.9f);
 // 1) 岩礁・深場の洞窟（乱数で埋めて、なめらかにする）
 for(int r=4;r<=CORE_ROWS-2;r++)for(int c=1;c<=COLS-2;c++){int pc=r<9?p.rockReef:p.rockDeep+(c>20?4:0);if(r==4)pc+=14;sb.at(c,r)=R.pct(pc)?'#':'.';}
 for(int it=0;it<p.caSteps;it++){
  CoreSeabed cp=sb;
  for(int r=4;r<=CORE_ROWS-2;r++)for(int c=1;c<=COLS-2;c++){int n=0;for(int dr=-1;dr<=1;dr++)for(int dc=-1;dc<=1;dc++)if((dr||dc)&&sb.solid(c+dc,r+dr))n++;
   cp.at(c,r)=n>=5?'#':n<=3?'.':sb.at(c,r);}
  sb.m=cp.m;
 }
 // 2) 浅場（開けている。右ほど終わる）＋天井のでこぼこ
 int end=std::min(COLS-3,std::max(14,p.shallowEnd+R.range(-2,2)));
 for(int c=1;c<=COLS-2;c++)for(int r=1;r<=3;r++){if(c<=end&&r<=p.shallowRows)sb.at(c,r)='.';else sb.at(c,r)='#';}
 for(int c=10;c<=end;){if(R.pct(p.ceilBumpPct)){int len=R.range(2,5);for(int k=0;k<len&&c+k<=end;k++)fill(c+k,1);
   if(len>=3&&p.shallowRows>=2&&R.pct(30))for(int k=1;k<len-1&&c+k<=end;k++)fill(c+k,2);c+=len+R.range(1,3);}else c++;}
 for(int r=1;r<=3;r++)for(int c=1;c<=9;c++)carve(c,r);   // 出口の周り（港）は必ず開ける
 // 2b) 隠し場所（行き止まりの奥）を先に決める: 入口の 1 マスから横へ 3 マス掘る。まわりの岩は掘らせず、空きは埋めさせない
 {
  int dir=R.below(2)?1:-1,gc=dir>0?R.range(3,COLS-9):R.range(8,COLS-3),gr=R.range(5,8);
  for(int k=0;k<=4;k++){
   int cc=gc+dir*k;
   if(k<=3){sb.at(cc,gr)='.';sb.lock[size_t(gr)*COLS+size_t(cc)]=2;}
   if(k>=1&&k<=3){for(int dr=-1;dr<=1;dr+=2){sb.at(cc,gr+dr)='#';sb.lock[size_t(gr+dr)*COLS+size_t(cc)]=1;}}
   if(k==4){sb.at(cc,gr)='#';sb.lock[size_t(gr)*COLS+size_t(cc)]=1;}
  }
  sb.at(gc-dir,gr)='.';
  Placed sc;sc.kind=ObjKind::Secret;sc.c=float(std::min(gc+dir*2,gc+dir*3));sc.r=float(gr);sc.w=2;sc.h=1;sb.items.push_back(sc);sb.gateC=gc;sb.gateR=gr;
 }
 // 3) 通り道（出口から深場の星の窪みまで必ず通じる）。幅は p.passage
 auto walk=[&](int c,int r,int tc,int tr){
  int guard=500;
  while((c!=tc||r!=tr)&&guard-->0){
   carve(c,r);if(p.passage>1)carve(c,r+1);
   int dx=tc-c,dy=tr-r,k=R.below(100);
   if(k<62){if(std::abs(dx)>=std::abs(dy)&&dx)c+=sgn(dx);else if(dy)r+=sgn(dy);else c+=sgn(dx);}
   else if(k<82){if(std::abs(dx)>=std::abs(dy)&&dy)r+=sgn(dy);else if(dx)c+=sgn(dx);else r+=sgn(dy);}
   else{if(R.below(2))c+=R.below(2)?1:-1;else r+=R.below(2)?1:-1;}
   c=std::min(COLS-2,std::max(1,c));r=std::min(CORE_ROWS-2,std::max(1,r));
  }
  while(c!=tc){carve(c,r);c+=sgn(tc-c);}while(r!=tr){carve(c,r);r+=sgn(tr-r);}carve(tc,tr);
 };
 const int nc0=R.range(34,36),nr0=10;   // 星の窪みの中心（右下の奥）
 {int dc=std::max(8,end-R.range(1,5));walk(dc,3,std::min(COLS-3,dc+R.range(-3,2)),9);}
 walk(R.range(24,30),9,nc0-4,nr0);
 for(int c=nc0-4;c<=nc0-1;c++){carve(c,nr0);}
 {int lc=R.range(1,4);walk(lc,3,R.range(8,14),R.range(6,7));walk(R.range(8,14),R.range(6,7),R.range(18,24),R.range(9,10));walk(R.range(18,24),R.range(9,10),R.range(24,30),9);}
 {int a=R.range(4,10),b=R.range(14,20);walk(a,8,a+R.range(-1,4),10);walk(a+2,10,b,10);walk(b,10,R.range(10,22),9);}   // 深場の左（星船より手前）にも通路を通す
 for(int i=0;i<p.shafts;i++){int c=R.range(6,std::max(7,end-2)),rb=R.range(7,10);for(int r=4;r<=rb;r++)carve(c,r);}
 // 5) 柱（開けた水の中の 1 マスの岩）
 if(p.pillarPct>0){CoreSeabed cp=sb;for(int r=5;r<=CORE_ROWS-3;r++)for(int c=2;c<=COLS-3;c++){bool all=true;for(int dr=-1;dr<=1&&all;dr++)for(int dc=-1;dc<=1;dc++)if(sb.solid(c+dc,r+dr)){all=false;break;}
   if(all&&R.pct(p.pillarPct)&&!(std::abs(c-nc0)<=3&&r>=nr0-1))cp.at(c,r)='#';}sb.m=cp.m;}
 // 6) 外の枠・出口の縦穴
 for(int c=0;c<COLS;c++){sb.at(c,0)='#';sb.at(c,CORE_ROWS-1)='#';}for(int r=0;r<CORE_ROWS;r++){sb.at(0,r)='#';sb.at(COLS-1,r)='#';}
 sb.at(E-1,0)='.';sb.at(E,0)='.';
 // 6b) 区の境目の通り道（連なりのとき）: 核の seamRow の 2 行を、端から 2 マス開けて残す（lock=2）。上の開けた水は generateZone が端まで開ける
 if(p.linkL||p.linkR)for(int side=0;side<2;side++){
  if(!(side==0?p.linkL:p.linkR))continue;const int gr=seamRow(p.seaSeed,side==0?p.zoneNo-1:p.zoneNo);
  for(int dr=0;dr<2;dr++)for(int k=0;k<2;k++){const int c=side==0?k:COLS-1-k;sb.at(c,gr+dr)='.';sb.lock[size_t(gr+dr)*COLS+size_t(c)]=2;}
 }
 // 7) 流れの通路（長い横の通り道。足りなければ掘って延ばす）
 auto corridor=[&](int rlo,int rhi,int vx,int cmax){
  int br=rlo,bc0=1,blen=0;
  for(int r=rlo;r<=rhi;r++){int c=1;while(c<=cmax){if(sb.solid(c,r)){c++;continue;}int s=c;while(c<=cmax&&!sb.solid(c,r))c++;int len=c-s;int lo=s,hi=c-1;while(lo>1&&sb.lock[size_t(r)*COLS+size_t(lo-1)]!=1)lo--;while(hi<cmax&&sb.lock[size_t(r)*COLS+size_t(hi+1)]!=1)hi++;
    if(hi-lo+1<p.corridorMin)continue;   // 岩の囲いに阻まれて延ばせない行は選ばない
    if(len>blen||(len==blen&&R.below(2))){blen=len;br=r;bc0=s;}}}
  if(!blen){bc0=R.range(10,20);blen=1;carve(bc0,br);}
  int c0=bc0,c1=bc0+blen-1;
  bool right=R.below(2);
  bool rOk=true,lOk=true;auto locked=[&](int c){return sb.lock[size_t(br)*COLS+size_t(c)]==1;};
  while(c1-c0+1<p.corridorMin&&((c0>1&&lOk)||(c1<cmax&&rOk))){if(((right&&rOk)||!lOk||c0<=1)&&c1<cmax&&rOk){if(locked(c1+1)){rOk=false;}else{c1++;carve(c1,br);}}else if(lOk&&c0>1){if(locked(c0-1)){lOk=false;}else{c0--;carve(c0,br);}}else break;right=!right;}
  if(c1-c0+1>22){int cut=c1-c0+1-22;c0+=cut/2;c1=c0+21;}
  Placed cu;cu.kind=ObjKind::Current;cu.c=float(c0);cu.r=float(br);cu.w=float(c1-c0+1);cu.h=1;cu.vx=float(vx);sb.items.push_back(cu);
 };
 if(p.currents>=1)corridor(5,8,-62*p.curMul/100,COLS-2);
 if(p.currents>=2)corridor(10,11,62*p.curMul/100,nc0-3);   // 深い流れは星の窪みの手前まで（窪みを塞がない）
 // 4) 星の窪み（左だけ開いた 3x2。上・右・下は岩）。流れの通路ができた後に岩で囲む
 for(int c=nc0-1;c<=nc0+2;c++)for(int r=nr0-1;r<=nr0+2;r++)if(c>=nc0-1&&r>=nr0-1){fill(c,r);sb.lock[size_t(r)*COLS+size_t(c)]=1;}
 for(int c=nc0-1;c<=nc0+1;c++)for(int r=nr0;r<=nr0+1;r++){sb.lock[size_t(r)*COLS+size_t(c)]=0;carve(c,r);}
 carve(nc0-2,nr0);
 // 8) 手当て（塞がった空洞を埋める／つなぐ）
 sb.at(E-1,1)='.';sb.at(E,1)='.';
 repairConnectivity(sb);
 for(auto&o:sb.items)if(o.kind==ObjKind::Current)for(int k=0;k<int(o.w);k++)carve(int(o.c)+k,int(o.r));   // 流れの通路は必ず開いている
 repairConnectivity(sb);
 // 10) 灯標（空気の足し）: 1 つは中ほど（19 列ごろ・浅場〜岩礁の床）、もう 1 つは星の近くの深場の床
 {
  auto floorNear=[&](int tc,int rlo,int rhi,int cmin,int cmax,int avoidC,int avoidR)->Placed{
   int bd=1<<30,bc=-1,br=-1;
   for(int r=rlo;r<=rhi;r++)for(int c=cmin;c<=cmax;c++)if(!sb.solid(c,r)&&sb.solid(c,r+1)){
    if(avoidC>=0&&std::abs(c-avoidC)<=1&&std::abs(r-avoidR)<=1)continue;
    int d=std::abs(c-tc)*4+R.below(3);if(d<bd){bd=d;bc=c;br=r;}}
   Placed b;b.kind=ObjKind::Beacon;if(bc<0){bc=E;br=3;}b.c=float(bc)+.5f;b.r=float(br+1);return b;};
  sb.items.push_back(floorNear(19,3,8,6,32,-1,-1));
  sb.items.push_back(floorNear(nc0-3,9,11,26,COLS-3,nc0,nr0));
 }
 // 11) 星
 if(p.starCore){Placed st;st.kind=ObjKind::Star;st.c=float(nc0)+.5f;st.r=float(nr0)+.5f;sb.items.push_back(st);}
 sb.finalize();
 return sb;
}
// 星灯標: 右端の近く（30〜36 列）の床の上に置く。灯標の真上は水面まで 2 マス幅の縦穴（浮上口）にする（出発点にしたとき、ここから上がって帰る）。
// 床が浅く、空気の灯標・星の窪みと離れた所を選ぶ。置けなければ水の底の高さへ岩の足場を作る。浮上口の穴（行 0）は開けない（出口にする区だけ Game が開ける）
inline void placeLamp(Seabed&sb){
 IRng R(mix64(sb.seed^0x1a3bULL));
 auto floorRow=[&](int c){for(int r=SEA_OFF+3;r<ROWS-1;r++)if(sb.solid(c,r))return r;return -1;};
 int bc=-1,bs=1<<30;
 for(int c=31;c<=36;c++){
  const int f1=floorRow(c-1),f2=floorRow(c);if(f1<0||f2<0)continue;const int fr=std::max(f1,f2);if(fr>SEA_OFF+10)continue;
  bool ok=true;for(int r=1;r<fr&&ok;r++)for(int dc=-1;dc<=0;dc++)if(sb.lock[size_t(r)*COLS+size_t(c+dc)]==1)ok=false;
  for(int dc=-1;dc<=0;dc++)if(sb.lock[size_t(fr)*COLS+size_t(c+dc)]==1&&!sb.solid(c+dc,fr))ok=false;
  if(!ok)continue;
  int sc=fr*4+R.below(5);
  for(auto&o:sb.items)if(o.kind==ObjKind::Beacon&&std::abs(int(o.c)-c)<=2)sc+=30;
  if(sc<bs){bs=sc;bc=c;}
 }
 if(bc<0)bc=33;
 int fr=std::max(floorRow(bc-1),floorRow(bc));if(fr<0||fr>SEA_OFF+10)fr=SEA_OFF+8;
 for(int dc=-1;dc<=0;dc++){for(int r=1;r<fr;r++)if(sb.lock[size_t(r)*COLS+size_t(bc+dc)]!=1)sb.at(bc+dc,r)='.';sb.at(bc+dc,fr)='#';sb.lock[size_t(fr)*COLS+size_t(bc+dc)]=1;}
 sb.shaftCol=bc;sb.shaft=P(float(bc),.45f);
 Placed l;l.kind=ObjKind::Lamp;l.c=float(bc);l.r=float(fr);sb.items.push_back(l);
 repairConnectivity(sb);
}
// 1 区の海底: 上の SEA_OFF 行は開けた広い水（群れ・回遊魚・大物が泳ぐ。岩はほとんど無い）、下の 13 行が海底の地形（generateCore＝従来の生成の性格）。
// 海底の核の 3 行目（ここでは SEA_OFF+3 行目）から下を核の行そのままに置く。核の 1・2 行目（浅場の天井）は開けた水になる。海底から数本の岩の柱が水の中へ伸びる。
inline Seabed generateZone(uint64_t seaSeed,int zoneIndex,const BiomeParams&p=defaultBiome()){
 const CoreSeabed cs=generateCore(seaSeed,zoneIndex,p);
 Seabed sb;sb.seed=cs.seed;sb.zone=cs.zone;sb.layer=p.layer;sb.bio=p.bio;sb.lamp=cs.lamp;sb.exitCol=cs.exitCol;sb.exit=cs.exit;sb.start=cs.start;sb.gateC=cs.gateC;sb.gateR=cs.gateR>=0?cs.gateR+SEA_OFF:-1;
 for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++){
  const int cr=r<=0?r:r<3+SEA_OFF?-1:r-SEA_OFF;   // 行 0 は水面の枠・行 1〜2+SEA_OFF は開けた水
  const size_t i=size_t(r)*COLS+size_t(c);
  if(cr>=0){sb.m[i]=cs.m[size_t(cr)*COLS+size_t(c)];sb.lock[i]=cs.lock[size_t(cr)*COLS+size_t(c)];}
  else sb.m[i]=((c==0&&!p.linkL)||(c==COLS-1&&!p.linkR))?'#':'.';   // 連なりのとき、上の開けた水は隣の区の水へそのまま続く
 }
 sb.items=cs.items;for(auto&o:sb.items)o.r+=float(SEA_OFF);
 // 岩の柱（海底から水の中へ。左端の港の近くには立てない）
 IRng R(mix64(sb.seed^0x5b1e5ULL));
 const auto beforeSpires=sb.m;
 for(int k=0,n=0;k<40&&n<p.spires;k++){
  const int c=R.range(9,COLS-4),w=R.range(1,p.spireW),h=R.range(2,p.spireH);int top=-1;
  for(int r=SEA_OFF-3;r<ROWS-1;r++)if(sb.solid(c,r)){top=r;break;}
  if(top<SEA_OFF||top-h<SEA_OFF-6)continue;   // 水の深い所の底だけ（海底の面が近くにある所）
  bool ok=true;for(int dc=0;dc<w&&ok;dc++)for(int r=top-h;r<top;r++)if(sb.solid(c+dc,r)||c+dc>COLS-2)ok=false;
  for(auto&o:sb.items){   // 置き物（灯標・星・隠し場所・流れ・入口）の 1 マス内側には立てない
   int c0,c1,r0,r1;
   if(o.kind==ObjKind::Beacon){c0=c1=int(o.c);r0=r1=int(o.r-.5f);}
   else if(o.kind==ObjKind::Current||o.kind==ObjKind::Secret){c0=int(o.c);c1=int(o.c+o.w)-1;r0=int(o.r);r1=int(o.r+o.h)-1;}
   else{c0=c1=int(o.c);r0=r1=int(o.r);}
   if(c+w-1>=c0-1&&c<=c1+1&&top-1>=r0-1&&top-h<=r1+1)ok=false;}
  if(!ok)continue;
  for(int dc=0;dc<w;dc++)for(int r=top-h;r<top;r++)sb.at(c+dc,r)='#';n++;
 }
 // ---- バイオームの部品（棚・浮く岩・家・肋骨のアーチ・斜めの船体・配管）。水の中だけ・置き物と岩を避ける。0 なら何もしない（乱数も使わない）
 if(p.shelves||p.floaters||p.ruins||p.arches||p.hulls||p.pipes){
  IRng FR(mix64(sb.seed^0xfea7ULL));
  auto nearItem=[&](int c,int r){   // 置き物（灯標・星・隠し場所・流れ・入口）の 1 マス内側には作らない
   for(auto&o:sb.items){int c0,c1,r0,r1;
    if(o.kind==ObjKind::Beacon){c0=c1=int(o.c);r0=r1=int(o.r-.5f);}
    else if(o.kind==ObjKind::Current||o.kind==ObjKind::Secret){c0=int(o.c);c1=int(o.c+o.w)-1;r0=int(o.r);r1=int(o.r+o.h)-1;}
    else{c0=c1=int(o.c);r0=r1=int(o.r);}
    if(c>=c0-1&&c<=c1+1&&r>=r0-1&&r<=r1+1)return true;}
   return false;};
  std::vector<std::array<int,2>> cells;
  auto put=[&](int c,int r){cells.push_back({c,r});};
  auto commit=[&](){   // 全部が水の中の空き（外の枠・左右の端・水面の近くを除く）なら岩にする。1 つでも置けない所があれば、全部やめる
   bool ok=!cells.empty();for(auto&q:cells){if(q[0]<5||q[0]>COLS-6||q[1]<3||q[1]>ROWS-3||sb.lock[size_t(q[1])*COLS+size_t(q[0])]||nearItem(q[0],q[1]))ok=false;}
   if(ok)for(auto&q:cells)sb.at(q[0],q[1])='#';cells.clear();};
  auto floorOf=[&](int c){for(int r=SEA_OFF-3;r<ROWS-1;r++)if(sb.solid(c,r))return r;return -1;};
  auto openRun=[&](int c0,int c1,int r){for(int c=c0;c<=c1;c++)if(sb.solid(c,r))return false;return true;};
  for(int k=0;k<p.shelves;k++){   // 横長の板（行 shelfR0..R1。隙間 shelfGap か所は通れる）
   const int w=FR.range(p.shelfW0,p.shelfW1),r=FR.range(p.shelfR0,p.shelfR1),c0=FR.range(6,COLS-7-w);if(!openRun(c0,c0+w-1,r))continue;
   int g0=-9,gn=0;if(p.shelfGap>0){g0=c0+FR.range(1,std::max(1,w-3));gn=2;}
   for(int c=c0;c<c0+w;c++)if(!(c>=g0&&c<g0+gn))put(c,r);
   commit();}
  for(int k=0;k<p.floaters;k++){   // 浮く岩（2x2〜3x2）
   const int w=FR.range(2,3),r=FR.range(5,SEA_OFF+1),c0=FR.range(6,COLS-7-w);if(!openRun(c0,c0+w-1,r)||!openRun(c0,c0+w-1,r+1))continue;
   for(int c=c0;c<c0+w;c++){put(c,r);put(c,r+1);}commit();}
  for(int k=0;k<p.ruins;k++){   // 港町の家: 左右の壁（床まで）・屋根・戸口。壁の中は空き
   const int w=FR.range(5,7),h=FR.range(4,5),c0=FR.range(6,COLS-7-w);int top=1<<20;bool ok=true;
   for(int c=c0;c<c0+w;c++){const int f=floorOf(c);if(f<0){ok=false;break;}top=std::min(top,f);}
   if(!ok||top-h<4)continue;
   for(int c=c0;c<c0+w;c++)if(!openRun(c,c,top-h)||!openRun(c,c,top-1)){ok=false;break;}
   if(!ok)continue;
   const bool doorR=FR.below(2)==1;
   for(int c=c0;c<c0+w;c++)if((c-c0)%3!=1||c==c0||c==c0+w-1)put(c,top-h);   // 屋根（窓の穴を所々に）
   for(int side=0;side<2;side++){const int c=side?c0+w-1:c0;for(int r=top-h+1;r<ROWS-2&&!sb.solid(c,r);r++){if((side==1)==doorR&&r>=top-2&&r<=top-1)continue;put(c,r);}}   // 壁（戸口は 2 マス）
   commit();}
  for(int k=0;k<p.arches;k++){   // 肋骨のアーチ: 2 本の柱（床まで）と、隙間のある梁
   const int w=FR.range(6,9),h=FR.range(5,7),c0=FR.range(6,COLS-7-w);int top=1<<20;bool ok=true;
   for(int c:{c0,c0+w-1}){const int f=floorOf(c);if(f<0){ok=false;break;}top=std::min(top,f);}
   if(!ok||top-h<4)continue;
   for(int c=c0;c<c0+w;c++)if(!openRun(c,c,top-h)||!openRun(c,c,top-1)){ok=false;break;}
   if(!ok)continue;
   const int gap=c0+FR.range(2,w-3);
   for(int c=c0+1;c<c0+w-1;c++)if(c!=gap&&c!=gap+1)put(c,top-h);
   put(c0+1,top-h+1);put(c0+w-2,top-h+1);
   for(int c:{c0,c0+w-1})for(int r=top-h+1;r<ROWS-2&&!sb.solid(c,r);r++)put(c,r);
   commit();}
  for(int k=0;k<p.hulls;k++){   // 斜めの船体（床から斜めに立ち上がる 2 マス厚の板）
   const int L=FR.range(8,12),c0=FR.range(6,COLS-7-L),dir=FR.below(2)?1:-1;const int f=floorOf(dir>0?c0:c0+L-1);if(f<0)continue;
   for(int i=0;i<L;i++){const int c=dir>0?c0+i:c0+L-1-i,r=f-1-i/2;put(c,r);put(c,r+1);}
   commit();}
  for(int k=0;k<p.pipes;k++){   // 配管: 横に長い 1 マスの管（通れる隙間が 2 か所）と、そこから床へ下りる枝
   const int w=FR.range(12,20),r=FR.range(9,SEA_OFF+1),c0=FR.range(6,COLS-7-w);if(!openRun(c0,c0+w-1,r))continue;
   const int g1=c0+FR.range(2,w/2-1),g2=c0+FR.range(w/2+1,w-3);
   for(int c=c0;c<c0+w;c++)if(!(c>=g1&&c<g1+2)&&!(c>=g2&&c<g2+2))put(c,r);
   if(FR.below(2)){const int bc=FR.below(2)?c0:c0+w-1,f=floorOf(bc);if(f>r+3)for(int rr=r+1;rr<f-2;rr++)put(bc,rr);}
   commit();}
 }
 repairConnectivity(sb);
 {   // 柱が出入口の道をふさいで、隠し場所などが岩で埋められたら、柱は立てずに元へ戻す
  bool lost=false;
  for(auto&o:sb.items){if(o.kind==ObjKind::Secret){for(int c=int(o.c);c<int(o.c+o.w);c++)if(sb.solid(c,int(o.r)))lost=true;}
   else if(o.kind==ObjKind::Current){for(int c=int(o.c);c<int(o.c+o.w);c++)if(sb.solid(c,int(o.r)))lost=true;}
   else if(o.kind==ObjKind::Beacon){if(sb.solid(int(o.c),int(o.r-.5f)))lost=true;}
   else if(o.kind==ObjKind::Star){if(sb.solid(int(o.c),int(o.r)))lost=true;}}
  if(lost)sb.m=beforeSpires;
 }

 // 熱水の噴出（上へ）・海溝の下降流（下へ）。流れの置き物（Current）として足す。灯標・星・隠し場所の近くには置かない
 if(p.vents||p.drafts){
  IRng V(mix64(sb.seed^0x7e47ULL));std::vector<int> used;
  auto farFromItems=[&](int c){for(auto&o:sb.items)if(o.kind==ObjKind::Beacon||o.kind==ObjKind::Lamp||o.kind==ObjKind::Star||o.kind==ObjKind::Secret){if(std::abs(int(o.c)-c)<=3)return false;}return true;};
  auto spaced=[&](int c){for(int u:used)if(std::abs(u-c)<6)return false;return true;};
  for(int k=0;k<p.vents;k++)for(int tries=0;tries<30;tries++){   // 床の上の空きから、上へ 5 マス開いている所
   const int c=V.range(7,COLS-8);int fl=-1;for(int r=SEA_OFF+3;r<ROWS-1;r++)if(sb.solid(c,r)){fl=r;break;}
   if(fl<SEA_OFF+7||!spaced(c)||!farFromItems(c))continue;bool ok=true;for(int r=fl-5;r<fl&&ok;r++)if(sb.solid(c,r)||sb.lock[size_t(r)*COLS+size_t(c)]==1)ok=false;
   if(!ok)continue;Placed o;o.kind=ObjKind::Current;o.c=float(c);o.r=float(fl-5);o.w=1;o.h=5;o.vx=0;o.vy=-150;sb.items.push_back(o);used.push_back(c);break;}
  for(int k=0;k<p.drafts;k++)for(int tries=0;tries<40;tries++){   // 縦に 8 マス開いている 2 列幅の所（泳いで外へ出られる弱い流れ）
   const int c=V.range(7,COLS-9),r0=V.range(SEA_OFF-2,SEA_OFF+5);if(!spaced(c)||!farFromItems(c)||!farFromItems(c+1))continue;
   bool ok=true;for(int r=r0;r<r0+8&&ok;r++)if(sb.solid(c,r)||sb.solid(c+1,r)||sb.lock[size_t(r)*COLS+size_t(c)]==1||sb.lock[size_t(r)*COLS+size_t(c+1)]==1)ok=false;
   if(!ok)continue;Placed o;o.kind=ObjKind::Current;o.c=float(c);o.r=float(r0);o.w=2;o.h=8;o.vx=0;o.vy=60;sb.items.push_back(o);used.push_back(c);break;}
 }
 if(p.lampItem)placeLamp(sb);
 if(p.linkL||p.linkR)sb.lamp=p.lampItem;   // 連なりでは星灯標は 3・6・9 区だけ（核の 12 区の印は付けない）
 sb.finalize();
 return sb;
}
// その海の 1 区（海のシードと区の番号 0..11 から。層のバイオーム・端の通り道・星の核・星灯標を決める）
inline void placeDungeonEntrance(Seabed&sb,uint64_t seaSeed,int zone);   // dungeon.hpp
inline Seabed generateSeaZone(uint64_t seaSeed,int zone){Seabed sb=generateZone(seaSeed,zone,zoneParams(seaSeed,zone));placeDungeonEntrance(sb,seaSeed,zone);return sb;}
// 地図が約束を守っているか（試験・生成のあとの確認）。守れていなければ false
inline bool seabedSane(const Seabed&sb){
 std::vector<uint8_t> seen;int n=reachFill(sb,seen);if(!n||n!=sb.openCount())return false;
 if(sb.solid(int(sb.start.x/TILE),int(sb.start.y/TILE)))return false;
 return true;
}
// ---- 天気（一枚絵の天気 scenefx と同じ番号。潜水への効き方は docs/redesign/v3/scenefx/SCENEFX.md の 11 章）
enum class Wx:uint8_t{Clear,Haze,Rain,Storm};
// 風雨の日に足す「流れの筋」。浅い所（上から 8 行まで）の、長く開いた 1 マスの通路を、地形の流れとは別の行から選ぶ（日ごとに決まる）。無ければ false
inline bool weatherCurrent(const Seabed&sb,int day,Current&out){
 IRng R(mix64(sb.seed^mix64(uint64_t(day)*0x9E37ULL+0x57)));
 std::vector<std::array<int,3>> cand;   // 行・始まりの列・長さ
 for(int r=1;r<=8;r++){
  bool used=false;for(auto&o:sb.items)if(o.kind==ObjKind::Current&&int(o.r)==r)used=true;if(used)continue;
  int c=1;while(c<=COLS-2){if(sb.solid(c,r)){c++;continue;}int s=c;while(c<=COLS-2&&!sb.solid(c,r))c++;if(c-s>=12)cand.push_back({r,s,c-s});}
 }
 if(cand.empty())return false;
 auto&k=cand[size_t(R.below(int(cand.size())))];int len=std::min(k[2],22),c0=k[1]+(k[2]-len)/2;
 out={float(c0*TILE),float((c0+len)*TILE),float(k[0]*TILE),float((k[0]+1)*TILE),R.below(2)?-58.f:58.f,0};return true;
}
// ---- 日ごとの置き物（魚・かけら）。terrain は海のシードで決まり、こちらは day を混ぜて日ごとに変える。count/size は魚の数・群れの大きさの倍率（天気で変える）。
// wx: 嵐＝群れを 1 つ・イカを 2 匹・星の魚を 1 匹足す（群れの大きさ ×1.6 は size で）／霧＝星の魚を 1 匹足す／風雨＝流れに乗る群れを 1 つ足す（tag=1・vx=流れる速さ・ax=流れる幅）。
// 足した星は tag=1（Placed::kind==Star）。霧・嵐の星は隠し場所の中（無ければ星灯標の上）
inline std::vector<Placed> spawn(const Seabed&sb,const BiomeParams&p,int day,float count=1,float size=1,Wx wx=Wx::Clear){
 std::vector<Placed> out;const bool storm=wx==Wx::Storm,rain=wx==Wx::Rain,fog=wx==Wx::Haze;
 auto rn=[&](float v,float mul){int k=int(v*mul+.5f);return k<1?1:k;};
 if(sb.hand){
  auto H=[](float r){return r>=3?r+SEA_OFF:r;};   // 従来の座標（13 行の海）を、開けた水の下へ下げる
  struct S{float c,r;int n;float ax,ay;};
  static const S sc[]={{6.6f,2.3f,6,70,16},{15.2f,2.2f,5,60,18},{29,2.2f,6,70,18},{24,9.5f,5,150,5}};
  static const float ik[][2]={{12.2f,4.5f},{6.8f,7.2f},{23.2f,7.5f},{32.4f,6.6f},{25.6f,10.5f}};
  static const float tk[][2]={{1.6f,6.72f},{8.3f,8.72f},{16.5f,8.72f},{6.4f,11.72f},{35,11.72f}};
  static const float S_[][2]={{4.2f,1.5f},{5.4f,2.6f},{8.6f,3.4f},{10.2f,3.5f},{11,4.5f},{13.3f,4.5f},{13.2f,1.6f},{16.8f,1.5f},{20.2f,3.6f},{22.5f,3.5f},{24.5f,3.5f},{27,1.6f},{30.5f,1.5f},{32.5f,2.6f},{30,4.5f},{31,5.5f},
   {1.4f,5.5f},{2.2f,5.4f},{1.5f,6.3f},{2.4f,6.4f},{4.6f,5.5f},{5.2f,7.5f},{9.2f,7.6f},{14.6f,7.4f},{15.4f,7.5f},{12,6.5f},{16,6.5f},{20,6.5f},{24,6.5f},{28,6.5f},{22,7.5f},{24.5f,8.4f},{32.5f,7.5f},{31.6f,8.5f},
   {17.4f,8.4f},{18.6f,8.5f},{7.5f,9.5f},{5,10.5f},{9.5f,10.5f},{8,11.5f},{14,11.5f},{18,11.5f},{22,11.5f},{26,11.5f},{16,10.4f},{25,10.4f},{27,10.5f},{20,9.5f},{28,9.5f},{36.5f,9.5f},{37,10.6f},{33.5f,11.5f}};
  int ns=std::min(4,rn(4,count)),ni=std::min(5,rn(5,count)),nt=std::min(5,rn(5,count));
  for(int i=0;i<ns;i++){Placed o;o.kind=ObjKind::School;o.c=sc[i].c;o.r=H(sc[i].r);o.n=std::max(1,rn(float(sc[i].n),size));o.ax=sc[i].ax;o.ay=sc[i].ay;out.push_back(o);}
  for(int i=0;i<ni;i++){Placed o;o.kind=ObjKind::Ika;o.c=ik[i][0];o.r=H(ik[i][1]);out.push_back(o);}
  for(int i=0;i<nt;i++){Placed o;o.kind=ObjKind::Tako;o.c=tk[i][0];o.r=H(tk[i][1]);out.push_back(o);}
  for(auto&s:S_){Placed o;o.kind=ObjKind::Shard;o.c=s[0];o.r=H(s[1]);out.push_back(o);}
  return out;
 }
 IRng R(mix64(sb.seed^mix64(uint64_t(day)*0x2545F491ULL+77)));
 auto open=[&](int c,int r){return !sb.solid(c,r);};
 auto win=[&](int c,int r,int hw,int hh){for(int dr=-hh;dr<=hh;dr++)for(int dc=-hw;dc<=hw;dc++)if(!open(c+dc,r+dr))return false;return true;};
 auto cheb=[](float c1,float r1,float c2,float r2){return std::max(std::abs(c1-c2),std::abs(r1-r2));};
 const float sc0=sb.start.x/TILE,sr0=sb.start.y/TILE;
 // 候補の中から、すでに置いたものと離れた所を選ぶ（離れた所が無ければ、間隔を縮める）
 auto pick=[&](std::vector<std::array<int,2>>&cand,const std::vector<Placed>&placed,float gap,float startGap)->int{
  if(cand.empty())return -1;
  for(float g=gap;g>=0;g-=2){
   std::vector<int> ok;
   for(int i=0;i<int(cand.size());i++){float c=cand[i][0]+.5f,r=cand[i][1]+.5f;if(cheb(c,r,sc0,sr0)<startGap&&g>0)continue;bool fine=true;for(auto&o:placed)if(cheb(c,r,o.c,o.r)<g){fine=false;break;}if(fine)ok.push_back(i);}
   if(!ok.empty())return ok[size_t(R.below(int(ok.size())))];
   if(g<=0)break;
  }
  return R.below(int(cand.size()));
 };
 auto runLen=[&](int c,int r,int dc,int dr){int n=0;while(open(c+dc*(n+1),r+dr*(n+1))&&n<8)n++;return n;};
 // 開けた水（上の SEA_OFF+3 行）と海底（その下）で分けて置く。ROWS が深くなった分、水の中に群れ・イカ・回遊の群れが広く泳ぐ
 const int WR0=1,WR1=SEA_OFF+2,DR0=SEA_OFF+8;   // 水の行の範囲・深場の初めの行
 // 群れ: 水の中に wSchools・海底の浅い所（岩礁）と深場に schools（3/4 と 1/4）
 {
  int nWater=rn(float(p.wSchools),count),total=rn(float(p.schools),count)+(storm?1:0),nShallow=std::max(total>=2?1:0,int(total*3/4.f+.5f)),nDeep=total-nShallow;
  static const int base[4]={6,5,6,5};
  std::vector<Placed> placed;
  for(int i=0;i<nWater+total;i++){
   int kind=i<nWater?0:(i-nWater)<nShallow?1:2;   // 0 水・1 岩礁・2 深場
   bool deep=kind==2;std::vector<std::array<int,2>> cand;
   const int rlo=kind==0?WR0+1:kind==1?SEA_OFF+4:DR0,rhi=kind==0?WR1-1:kind==1?SEA_OFF+7:ROWS-2;
   for(int pass=0;pass<3&&cand.empty();pass++)
    for(int r=rlo;r<=rhi;r++)for(int c=2;c<=COLS-3;c++){bool okw=pass==0?win(c,r,deep?1:2,1):pass==1?win(c,r,1,0):open(c,r);if(okw)cand.push_back({c,r});}
   int k=pick(cand,placed,kind==0?7:6,7);if(k<0)continue;
   int c=cand[size_t(k)][0],r=cand[size_t(k)][1];
   Placed o;o.kind=ObjKind::School;o.c=c+.5f;o.r=r+.5f;o.n=std::max(2,rn(float(base[i%4]),size));
   int hl=runLen(c,r,-1,0)+runLen(c,r,1,0)+1,vl=runLen(c,r,0,-1)+runLen(c,r,0,1)+1;
   o.ax=float(std::min(deep?150:kind==0?130:70,std::max(40,hl*20-20)));o.ay=deep?5.f:float(std::min(kind==0?26:18,std::max(10,vl*8)));
   placed.push_back(o);out.push_back(o);
  }
  // 回遊の群れ: 水の中を横に長く流れて端で折り返す（tag=1・vx=流れる速さ・ax=流れる幅）
  for(int i=0;i<rn(float(p.wMigrate),count);i++){
   Placed o;o.kind=ObjKind::School;o.tag=1;o.n=std::max(3,rn(7,size));o.ay=10;o.ax=float(R.range(300,560));
   o.c=float(R.range(14,COLS-14))+.5f;o.r=float(R.range(3,8))+.5f;o.ax=std::min(o.ax,std::min(o.c*TILE,COLS*TILE-o.c*TILE)-70.f);o.vx=(R.below(2)?1.f:-1.f)*float(R.range(30,44));out.push_back(o);}
  (void)nDeep;
 }
 // イカ: 開けた所（3x3 が空き）。水の中 wIka 匹と、海底 ika 匹
 {
  std::vector<Placed> placed;int nW=rn(float(p.wIka),count),n=nW+rn(float(p.ika),count)+(storm?2:0);
  for(int i=0;i<n;i++){bool inWater=i<nW;std::vector<std::array<int,2>> cand;const int rlo=inWater?WR0+2:SEA_OFF+4,rhi=inWater?WR1-1:ROWS-2;
   for(int pass=0;pass<2&&cand.empty();pass++)for(int r=rlo;r<=rhi;r++)for(int c=2;c<=COLS-3;c++)if(pass==0?win(c,r,1,1):open(c,r))cand.push_back({c,r});
   int k=pick(cand,placed,5,8);if(k<0)continue;Placed o;o.kind=ObjKind::Ika;o.c=cand[size_t(k)][0]+.5f;o.r=cand[size_t(k)][1]+.5f;placed.push_back(o);out.push_back(o);}
 }
 // タコ: 岩の窪み（床があり、左か右が岩）
 {
  std::vector<Placed> placed;int n=rn(float(p.tako),count);
  for(int i=0;i<n;i++){std::vector<std::array<int,2>> cand;for(int pass=0;pass<2&&cand.empty();pass++)for(int r=SEA_OFF+4;r<=ROWS-2;r++)for(int c=1;c<=COLS-2;c++)
    if(open(c,r)&&sb.solid(c,r+1)&&(pass==1||sb.solid(c-1,r)||sb.solid(c+1,r)))cand.push_back({c,r});
   int k=pick(cand,placed,4,6);if(k<0)continue;Placed o;o.kind=ObjKind::Tako;o.c=cand[size_t(k)][0]+.3f+float(R.below(5))*.1f;o.r=cand[size_t(k)][1]+.72f;placed.push_back(o);out.push_back(o);}
 }
 // かけら: 帯ごとの数（水の中・岩礁・深場）。空きのマスへ、互いに離して。水の中は wShards・海底は shards（16:18:18 の割合のうち岩礁と深場）
 {
  int tot=p.shards;int q[3]={p.wShards,tot*18/36,0};q[2]=tot-tot*18/36;
  std::vector<Placed> placed;
  for(int band=0;band<3;band++){
   std::vector<std::array<int,2>> cand;
   for(int r=1;r<=ROWS-2;r++)for(int c=1;c<=COLS-2;c++){int b=r<SEA_OFF+5?0:r<SEA_OFF+9?1:2;if(b==band&&open(c,r))cand.push_back({c,r});}
   if(cand.empty())continue;
   for(int i=0;i<q[band];i++){
    for(int tries=0;tries<12;tries++){
     auto&cc=cand[size_t(R.below(int(cand.size())))];float c=cc[0]+.2f+float(R.below(7))*.1f,r=cc[1]+.2f+float(R.below(7))*.1f;
     bool fine=true;for(auto&o:placed)if(std::abs(o.c-c)<1.2f&&std::abs(o.r-r)<1.2f){fine=false;break;}
     if(!fine&&tries<11)continue;Placed o;o.kind=ObjKind::Shard;o.c=c;o.r=r;placed.push_back(o);out.push_back(o);break;}
   }
  }
 }
 // 天気で足す物（ここまでの乱数の並びは変えない＝晴れの日の置き場所は今まで通り）
 if(rain){Current cu;if(weatherCurrent(sb,day,cu)){Placed o;o.kind=ObjKind::School;o.c=(cu.x0+cu.x1)*.5f/TILE;o.r=(cu.y0+cu.y1)*.5f/TILE;o.n=std::max(2,rn(5,size));o.ax=(cu.x1-cu.x0)*.5f-26;o.ay=3;o.vx=cu.vx*.9f;o.tag=1;out.push_back(o);}}
 if((fog||storm)&&p.weatherStar){Placed o;o.kind=ObjKind::Star;o.tag=1;
  if(sb.hasSecret){o.c=(sb.secX0+sb.secX1)*.5f/TILE;o.r=(sb.secY0+sb.secY1)*.5f/TILE;}else{o.c=sb.beacon[0].x/TILE;o.r=std::max(1.5f,sb.beacon[0].y/TILE-2.f);}
  out.push_back(o);}
 return out;
}
}
#include "dungeon.hpp"
