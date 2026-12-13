#pragma once
// 場面の切り替えで素材を手放す決まり（Store の予算 6MB に収める）。firmware（src/）と host 試験が同じ表を使う。
//  - 画面（港・店など）の下地 scr_*.cdl と札 spr_scr.cds（約 2.3MB）は、潜水へ入るとき手放す
//  - 潜水の絵（terrain.cdl など約 3.4MB・従来の潜水の分も）は、潜水から出るとき手放す
//  - 曲は替わったら古い曲を手放す。ただし Mixer が読んでいる間は手放さず、鳴り終えてから（Retirer）
//  - 効果音（約 0.55MB）・spr_ui.cds（画面と潜水の共通）・本体内蔵の物は手放さない
#include <cstdio>
#include <cstring>
#include "store.hpp"
namespace engine{
namespace residency{
static const char* const kDiveFiles[]={"terrain.cdl","terrain_d1.cdl","terrain_d2.cdl","terrain_d3.cdl","terrain_d4.cdl","terrain_d5.cdl","terrain_d6.cdl","terrain_d7.cdl","terrain_d8.cdl","bg_sea.cdl","bg_sea_r.cdl","spr_diver.cds","spr_fish.cds","spr_props.cds","spr_main.cds","spr_bub.cds","spr_deco.cds",
 "spr_fx.cds","spr_hazard.cds","bg_far.cdl","bg_mid.cdl","tiles.cdl","bg_wide.cdl","bg_wide_r.cdl"};   // 後半 7 つは従来の潜水（v2）の分
// 潜水へ入る前: 画面の素材を手放す。持ち手側（札・下地のポインタ）は先に忘れておくこと
inline int releaseScreens(Store&s){int n=s.releasePrefix("scr_");if(s.release("spr_scr.cds"))++n;if(s.release("spr_gfx.cds"))++n;return n;}   // spr_gfx.cds＝設定の札（小さい。札と一緒に手放す）
// 潜水から出た後: 潜水の素材を手放す。持ち手側（Art・v2::C の組・層）は先に忘れておくこと
inline int releaseDive(Store&s){int n=0;for(auto f:kDiveFiles)if(s.release(f))++n;return n;}
// 曲の入れ替え待ち。曲が替わったら retire(file)。鳴り終えた物から sweep が手放す
class Retirer{
 struct R{char name[32];const BlockProvider*bp;};
 R r_[8];int n_=0;
 public:
 int pending()const{return n_;}
 void retire(Store&s,const char*file){
  for(int i=0;i<n_;i++)if(!std::strncmp(r_[i].name,file,31))return;
  const BlockProvider*bp=s.blocksOf(file);if(!bp||n_>=8)return;   // 溢れたら手放さない（残るだけで危険はない）
  std::strncpy(r_[n_].name,file,31);r_[n_].name[31]=0;r_[n_].bp=bp;++n_;
 }
 // また使うことにした曲は手放し待ちから外す
 void cancel(const char*file){for(int i=0;i<n_;i++)if(!std::strncmp(r_[i].name,file,31)){r_[i]=r_[--n_];return;}}
 void sweep(Store&s,const Mixer&m){for(int i=0;i<n_;){if(m.uses(r_[i].bp)){++i;continue;}s.release(r_[i].name);r_[i]=r_[--n_];}}
};
}
}
