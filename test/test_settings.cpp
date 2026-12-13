// 設定の画面（港の「設定」札から開く。音と画質）の試験。
// 目的 1: 画質の決まり（include/chaos/settings.hpp）。プリセットを押す→level と項目がそろう・項目を押す→そのビットだけ反転してカスタム・
//         中が保存されていても CoreS3 は高として見せる。根拠: 利用者の決定（12/13）と dive_v3.h の gfxPreset（0x00・0x20・0x27）。
// 目的 2: 押す場所。StopWatch は 48px 以上・円の内側・重ならない（丸い画面は四隅が押せない）。CoreS3 は画面の内側・重ならない・下の帯の戻るに重ならない。
// 目的 3: 絵（src/settings_v3.h）が描いた枠が当たり判定と同じ所にあり、選ばれている物だけ灯りの色（LT）になる。港の札は束が読めるとき「設定」に替わり、無いとき今までの「音」のまま。
//         pack（build/asset-pack）が無いときは 1・2 だけ。
#include <cassert>
#include <cstdio>
#include "engine_common.hpp"
#include "../src/settings_v3.h"
using namespace engine;
namespace gx=chaos::gfxset;
using chaos::HitBox;
static bool overlap(const HitBox&a,const HitBox&b){return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;}
static void logic(){
 assert(gx::preset(0)==0&&gx::preset(1)==0x20&&gx::preset(2)==0x27);   // dive_v3.h の gfxPreset と同じ（main.cpp の static_assert が項目のビットを突き合わせる）
 assert(gx::kHalf==0x20&&gx::kShafts==1&&gx::kWash==2&&gx::kFar==4&&gx::kDeco==8&&gx::kDrift==16);
 for(int k=0;k<3;k++){auto g=gx::pickPreset(k);assert(g.level==k&&g.custom==gx::preset(k)&&gx::opts(g)==gx::preset(k));}
 // 項目を押す: プリセットの項目から 1 ビットだけ反転・カスタムになる（プリセットを押さなくても、いまの見た目が基準）
 {auto g=gx::toggle(gx::pickPreset(0),gx::kFar);assert(g.level==gx::Custom&&g.custom==gx::kFar);
  g=gx::toggle(g,gx::kFar);assert(g.level==gx::Custom&&g.custom==0);   // もう一度で戻る（高と同じ項目のカスタム）
  g=gx::toggle(gx::pickPreset(2),gx::kShafts);assert(g.level==gx::Custom&&g.custom==(0x27^1));
  g=gx::toggle({gx::Mid,0},gx::kHalf);assert(g.custom==0);   // 中（0x20）から細かさを反転＝等倍。保存された custom の値でなく level のプリセットが基準
  g=gx::pickCustom(gx::pickPreset(2));assert(g.level==gx::Custom&&g.custom==0x27);   // CoreS3 の「カスタム」の札: いまの項目のままカスタムへ
  assert(gx::opts({gx::Custom,0xFF})==gx::kMask);}   // 上位ビットは捨てる
 assert(gx::drawn({gx::High,0},gx::kDeco)&&!gx::drawn(gx::pickPreset(2),gx::kFar)&&gx::drawn(gx::pickPreset(2),gx::kDeco)&&!gx::drawn(gx::pickPreset(1),gx::kHalf));
 // 見せ方: CoreS3 は中を高として見せる。StopWatch はそのまま。カスタムは -1
 assert(gx::shownPreset({gx::Mid,0},false)==0&&gx::shownPreset({gx::Mid,0},true)==1&&gx::shownPreset({gx::Lite,0},false)==2&&gx::shownPreset({gx::Custom,5},true)==-1);
 // 項目の並びに重複・抜けが無い（StopWatch 6・CoreS3 5。CoreS3 は細かさ以外）
 {uint8_t all=0;for(auto b:gx::kItemsRound){assert(!(all&b));all|=b;}assert(all==gx::kMask);all=0;for(auto b:gx::kItemsFlat){assert(!(all&b));all|=b;}assert(all==(gx::kMask&~gx::kHalf));}
 assert(gx::kFps[0]<gx::kFps[1]&&gx::kFps[1]<gx::kFps[2]);   // 値は実測で変わる（settings.hpp）。高＜中＜軽の順だけを見る
}
static void hits(){
 {namespace R=chaos::scrr;
  const HitBox base[]={R::kBack};
  for(int page=0;page<2;page++){
   std::vector<HitBox> h(base,base+1);
   if(page==0){for(int i=0;i<3;i++){h.push_back(R::setSnd(i));h.push_back(R::setGfx(i));}h.push_back(R::setCus);}else for(int i=0;i<6;i++)h.push_back(R::setTog(i));
   for(auto&a:h){assert(a.w>=48&&a.h>=48&&R::inSafe(a));for(auto&b:h)if(&a!=&b)assert(!overlap(a,b));}}
  assert(R::setSndAt(R::setSnd(2).x+5,R::setSnd(2).y+5)==2&&R::setGfxAt(R::setGfx(1).x+5,R::setGfx(1).y+5)==1&&R::setTogAt(R::setTog(5).x+5,R::setTog(5).y+5)==5&&R::setSndAt(0,0)==-1);}
 {namespace C=chaos::scr;
  std::vector<HitBox> h{C::kBack};for(int i=0;i<3;i++){h.push_back(C::setSnd(i));h.push_back(C::setGfx(i));}for(int i=0;i<5;i++)h.push_back(C::setTog(i));
  for(auto&a:h){assert(a.x>=0&&a.y>=0&&a.x+a.w<=320&&a.y+a.h<=240&&a.h>=24);for(auto&b:h)if(&a!=&b)assert(!overlap(a,b));}
  assert(C::setSndAt(C::setSnd(0).x+3,C::setSnd(0).y+3)==0&&C::setGfxAt(C::setGfx(2).x+3,C::setGfx(2).y+3)==2&&C::setTogAt(C::setTog(4).x+3,C::setTog(4).y+3)==4&&C::setTogAt(C::setTog(5).x+3,C::setTog(5).y+3)==-1);}
}
static std::vector<Blob> blobs;static SpriteSet plates,uiSet,gfxSet;static LayerView layers[s3::BG_N];static bool layerOk[s3::BG_N];
static const LayerView* bgOf(int id,void*){
 if(!layerOk[id]){std::string p=std::string(PACK_DIR)+"/"+s3::kBgFile[id];if(!exists(p))return nullptr;blobs.push_back(loadFile(p));layerOk[id]=layers[id].parse(blobs.back().data(),blobs.back().size());}
 return layerOk[id]?&layers[id]:nullptr;
}
static const SpriteSet* load(SpriteSet&s,const char*n){std::string p=std::string(PACK_DIR)+"/"+n;if(!exists(p))return nullptr;blobs.push_back(loadFile(p));return s.parse(blobs.back().data(),blobs.back().size())?&s:nullptr;}
static void rendered(){
 blobs.reserve(64);
 s3::Ctx C;C.pl=load(plates,"spr_scr.cds");static v3::View V;V.art.ui=load(uiSet,"spr_ui.cds");V.art.bind();C.nv=&V;C.bg=bgOf;
 if(!s3::ready(C)){printf("pack が無いので描画の試験は飛ばす\n");return;}
 C.gf=load(gfxSet,gx::kPack);assert(C.gf&&s3::setReady(C));   // 束が配られている（pack.json の spr_gfx.cds）
 const s3::Pal&P=s3::pal();
 // 札: 束の中の名前は、画面が引く名前と同じ（足りないと画面に文字が出ない）。全部の状態を描いて、札が 1 枚も欠けないことを確かめる
 for(int i=0;i<3;i++)for(int h=0;h<2;h++){assert(s3::pwG(C,s3::gs::snd(i,h))>0);}
 for(int i=0;i<4;i++)for(int h=0;h<2;h++){assert(s3::pwG(C,s3::gs::q(i,h))>0);}
 for(uint8_t b:gx::kItemsRound){assert(s3::pwG(C,s3::gs::item(b))>0);for(int d=0;d<2;d++)assert(s3::pwG(C,s3::gs::state(b,d))>0);}
 for(const char*n:{"g_set","g_title","g_snd","g_gfx","g_cusgo","g_cusgoh","g_cushd","g_back","g_about","g_fps","g_order","g_next"})assert(s3::pwG(C,n)>0);
 auto at=[](const std::vector<uint16_t>&b,int w,int x,int y){return b[size_t(y)*w+x];};
 auto frame=[&](const HitBox&b,const std::vector<uint16_t>&px,int w,uint16_t col){
  for(int x:{b.x,b.x+b.w-1})for(int y:{b.y,b.y+b.h-1})if(at(px,w,x,y)!=col){fprintf(stderr,"枠の色が違う box=(%d,%d,%d,%d) at (%d,%d) got %04x want %04x\n",b.x,b.y,b.w,b.h,x,y,at(px,w,x,y),col);assert(false);}
 };
 s3::Ui2 u;
 // StopWatch: 1 枚目（プリセット 中・音 小）→ 選ばれている物だけ LT。カスタムの状態は「カスタム ›」が LT でどのプリセットも LT でない
 {namespace R=chaos::scrr;std::vector<uint16_t> px(466*466,0);
  for(int lv=0;lv<4;lv++)for(int sd=0;sd<3;sd++){u.setLevel=uint8_t(lv);u.setCustom=0x2D;u.setSound=uint8_t(sd);u.setPage=0;px.assign(466*466,0);Surface s(px.data(),466,466,false);s3r::drawSettings(s,C,u);
   for(int i=0;i<3;i++){frame(R::setSnd(i),px,466,i==sd?P.LT:P.CR);frame(R::setGfx(i),px,466,i==lv?P.LT:P.CR);}
   frame(R::setCus,px,466,lv==3?P.LT:P.CR);frame(R::kBack,px,466,P.CR);}
  // 2 枚目: 入（描く）の項目が LT・切（ビットが立っている）が CR。カスタム 0x2D＝細かさ（半分）・遠景・飾りを切
  u.setLevel=3;u.setCustom=0x2D;u.setPage=1;px.assign(466*466,0);{Surface s(px.data(),466,466,false);s3r::drawSettings(s,C,u);}
  for(int i=0;i<6;i++)frame(R::setTog(i),px,466,gx::drawn({gx::Custom,0x2D},gx::kItemsRound[i])?P.LT:P.CR);
  frame(R::kBack,px,466,P.CR);}
 // CoreS3: 1 枚。中が保存されていたら高が LT（中は出さない）・カスタムは「カスタム」の札が LT
 {namespace S=chaos::scr;std::vector<uint16_t> px(320*240,0);
  for(int lv=0;lv<4;lv++){u.setLevel=uint8_t(lv);u.setCustom=0x0D;u.setSound=2;px.assign(320*240,0);Surface s(px.data(),320,240,false);s3::drawSettings(s,C,u);
   const int hot=lv==3?2:lv==2?1:0;for(int i=0;i<3;i++)frame(S::setGfx(i),px,320,i==hot?P.LT:P.CR);
   for(int i=0;i<3;i++)frame(S::setSnd(i),px,320,i==2?P.LT:P.CR);
   for(int i=0;i<5;i++)frame(S::setTog(i),px,320,gx::drawn({uint8_t(lv),0x0D},gx::kItemsFlat[i])?P.LT:P.CR);}}
 // 港の札: 束が読めれば「設定」（音の状態に関わらず同じ絵）・読めなければ今までの「音 小」「音 大」（状態で変わる）。両機種
 {chaos::Game gm;s3::UiState ui;
  auto harbor=[&](bool round,int snd,bool withGfx){s3::Ctx c2=C;if(!withGfx)c2.gf=nullptr;ui.sound=snd;ui.soundOK=true;const int w=round?466:320,h=round?466:240;std::vector<uint16_t> px(size_t(w)*h,0);Surface s(px.data(),w,h,false);if(round)s3r::drawHarbor(s,c2,gm,ui);else s3::drawHarbor(s,c2,gm,ui);return px;};
  for(bool round:{false,true}){
   auto a=harbor(round,1,true),b=harbor(round,2,true);assert(a==b);   // 設定の札は音の状態で変わらない
   auto c=harbor(round,1,false),d=harbor(round,2,false);assert(c!=d);   // 束が無ければ今までの「音 小／大」
   assert(a!=c);}}
 printf("設定の画面の描画: 合格\n");
}
int main(){logic();hits();rendered();printf("settings: 合格\n");return 0;}
