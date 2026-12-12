// 深さの暗さとライトの明るさ（計算だけ。描くのは src/dive3_view.h の drawDarkness）。Arduino・M5 に依存しない。
// 考え方: 画面の各画素の「暗さ」を 0..16 の段で決め、Bayer の網目（4x4）で「暗い色」に置き換える（点描）。半透明の合成も、画素を読む処理も要らない（書き込みだけ）。
//  周りの明るさ  ambient16(世界の y)  … 浅場は 16（明るい）→ 中層は青く暗く（約 10→5）→ 海底の深場はほぼ真っ暗（約 2→1）。行ごとに 1 回引く
//  ライトの明るさ lightTable        … ライトの中心からの距離の 2 乗（半径の 2 乗で割った値を 32 段）→ 明るさ 0..256。ライトの強さ（lightPow）を掛けて 1 度だけ作る
//  暗さ = 16 - (周り + (16 - 周り) × ライトの明るさ)  を、画素ごとに「4x4 の閾値 < 暗さ」で判定
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "seabed.hpp"
namespace dive3 {
constexpr int DARK_STEPS=64;   // ライトの距離の段数
// 周りの明るさ（0..16）。r は世界の行（y/TILE。小数）
// dark: 層の暗さの補正（0..16。区の連なりで、深い層ほど大きい）。水面の近く（行 5 まで）は変えず、行 13 から先で全部効く
inline int ambient16(float wy,float dark=0.f){
 const float r=wy/float(TILE);float b;
 if(r<=5)b=1.f;
 else if(r<=13)b=1.f-(r-5)/8.f*.12f;                 // 水の上半分: 明るい→青く少し暗く（0.88）
 else if(r<=float(SEA_OFF+3))b=.88f-(r-13)/5.f*.26f;   // 水の下・海底の手前（0.62。地形の形が薄く分かる）
 else if(r<=float(SEA_OFF+9))b=.62f-(r-float(SEA_OFF+3))/6.f*.40f;   // 岩礁（0.22）
 else b=.22f-std::min(1.f,(r-float(SEA_OFF+9))/4.f)*.14f;   // 深場: ほぼ真っ暗（0.08）
 if(dark>0.f){b-=dark/16.f*std::min(1.f,std::max(0.f,(r-5.f)/8.f));if(b<0.f)b=0.f;}
 return int(std::lround(b*16.f));
}
// 暗い色（RGB。深いほど黒に近い）。点描で置き換える色
struct Rgb{uint8_t r,g,b;};
inline Rgb darkColor(float wy){
 const float r=wy/float(TILE),t=std::min(1.f,std::max(0.f,(r-5.f)/float(SEA_OFF+9-5)));
 return {uint8_t(std::lround(8-6*t)),uint8_t(std::lround(22-18*t)),uint8_t(std::lround(48-36*t))};
}
// ライトの明るさの表（0..256）。懐中電灯: 半径 R の 0.7 倍までは元の明るさ（256）→ R まで 2 次の曲線でなめらかに薄明かりへ → 1.5R まで漏れ（薄明かり）が 0 へ。
// power=漏れの強さ 0..1（段が上がるほど外へ広く漏れる）。i=0 が中心・i=DARK_STEPS が 1.5R（段は距離の 2 乗に比例）
struct LightTable{
 int v[DARK_STEPS+1];uint32_t k=0;   // k: (距離の 2 乗) × k >> 16 が段の番号（整数だけ。半径の 2 乗で割る代わり）
 void build(float radius,float power){
  const float rr=std::max(8.f,radius)*1.5f;k=uint32_t(float(DARK_STEPS)*65536.f/(rr*rr));
  const float leak=std::min(1.f,std::max(0.f,power));
  for(int i=0;i<=DARK_STEPS;i++){float u=std::sqrt(float(i)/DARK_STEPS)*1.5f,f;   // 段は距離の 2 乗に比例
   if(u<=.7f)f=1.f;else if(u<=1.f){float s=(u-.7f)/.3f;f=leak+(1.f-leak)*(1.f-s)*(1.f-s);}else f=leak*std::max(0.f,1.f-(u-1.f)/.5f);
   v[i]=int(std::lround(256.f*f));}
 }
 int at(int d2)const{uint32_t i=(uint32_t(d2)*k)>>16;return i>=uint32_t(DARK_STEPS)?0:v[i];}
};
// 1 点の暗さ（0..16）。amb=周りの明るさ（0..16）・lit=ライトの明るさ（0..256）
inline int darkLevel(int amb,int lit){int b=amb+(((16-amb)*lit)>>8);return b>=16?0:16-b;}
// Bayer 4x4（0..15）
inline constexpr uint8_t kBayer4[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
}
