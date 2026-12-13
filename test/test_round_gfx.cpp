// StopWatch の丸い画面の画質「中・軽」（2026-12-13 利用者の決定 A1）の試験。
// 方式（2026-12-13 改め・利用者「世界を広く・潜水士もその分小さく」）: 見える範囲・決まりの視野は「高」と同じ VIEW_ROUND のまま、世界を 1 画素おきに
// 233x233 の入れ物へ描き（Surface::sub）、2 倍に広げる。HUD は 466 の丸い面へ重ねる。
// 実機の送り方（dive_v3.h）: 丸い面へは HUD の升（16x8）だけを広げて HUD を描き、ほかの升は送るときに半分の面から作る（v3::composeRow）。
// HUD の升は、HUD を書かずに印だけ取る道（Surface::dry・mark）で決める。
// 確かめること:
//  1. 送りで作った絵（composeRow）が、世界を丸い面へ全部広げてから HUD を描いた絵と、見える範囲（roundSpan）で 1 画素も違わない（全場面・中と軽）
//  2. 本物の HUD は印を付けた升の外へ書かない（印の取りこぼしがあると、送りの絵から HUD が欠ける）
//  4. CoreS3 相当（2026-12-13 利用者の決定・311 を 1.5 倍）でも 1・2 が成り立つ（render_v3 の既定。GFX_SUB で 1 画素おきの形）
//  3. 1 画素おきの世界は、等倍（高と同じ見た目の項目・網目だけ 2x2 の粗い網目＝coarseBay）で描いた世界の偶数の画素とバイト一致（全場面）。1 画素おきの面へ古い書き方（row）で書いた物が無い（subStray 0）
#include "../src/dive3_view.h"
#include "../src/dive3_round.h"
#include "engine_common.hpp"
#include "render_v3.hpp"
#include <cstring>
using namespace dive3;using namespace engine;
static int fails=0,checks=0;
#define CHECK(c,m) do{checks++;if(!(c)){printf("NG: %s\n",m);fails++;}}while(0)
static std::string curName;static int scenes=0,badScenes=0,leakScenes=0,decScenes=0;static uint64_t marked=0,tiles=0;
static void onScene(v3::View&V,Game&G,bool round){
 if(!round)return;
 using namespace v3;const uint32_t rs0=V.rs;const bool c3=G.vs.w==CW;auto mk=[&](uint16_t*b){return c3?c3Surface(b,true):subSurface(b,true);};const size_t hn=c3?size_t(CW)*CW:size_t(HW)*HW;const int16_t*sp=roundSpan();const uint16_t kFill=0x1234;
 // 世界を全部広げる道（基準）
 std::vector<uint16_t> a(size_t(RW)*RH,0),ha(hn,0);
 {V.rs=rs0;Surface o(a.data(),RW,RH,true);o.span=sp;Surface h=mk(ha.data());drawDiveRound(o,V,G,&h);}
 // 送りで作る道: 丸い面は前のコマの絵（ここでは kFill）のまま、HUD の升だけ広げて HUD を描く
 std::vector<uint16_t> F(size_t(RW)*RH,kFill),hb(hn,0);HudMask M;
 {V.rs=rs0;Surface o(F.data(),RW,RH,true);o.span=sp;Surface h=mk(hb.data());drawDiveRound(o,V,G,&h,&M);}
 // 5. 描いていない画素を読まない（2026-12-13 レビュー）: 世界の面を 0 と 0xA5A5 で埋めて描き、送りの絵が見える範囲で同じ
 if(c3){std::vector<uint16_t> g0(hn,0),g1(hn,0xA5A5),F0(size_t(RW)*RH,kFill),F1(size_t(RW)*RH,kFill);HudMask M0,M1;
  {V.rs=rs0;Surface o(F0.data(),RW,RH,true);o.span=sp;Surface h=mk(g0.data());drawDiveRound(o,V,G,&h,&M0);}
  {V.rs=rs0;Surface o(F1.data(),RW,RH,true);o.span=sp;Surface h=mk(g1.data());drawDiveRound(o,V,G,&h,&M1);}
  uint64_t gb=0;std::vector<uint16_t> r0(RW),r1(RW);
  for(int y=0;y<RH;y++){const int x0=sp[2*y],x1=sp[2*y+1];if(x0>=x1)continue;composeRow(r0.data(),y,x0,x1,F0.data(),g0.data(),M0,true,c3Smooth);composeRow(r1.data(),y,x0,x1,F1.data(),g1.data(),M1,true,c3Smooth);
   for(int x=0;x<x1-x0;x++)if(r0[x]!=r1[x])gb++;}
  if(gb){printf("NG: %s 描いていない画素を %llu 画素読んだ\n",curName.c_str(),(unsigned long long)gb);fails++;}}
 uint64_t bad=0,leak=0;std::vector<uint16_t> row(RW);
 for(int y=0;y<RH;y++){const int x0=sp[2*y],x1=sp[2*y+1];if(x0>=x1)continue;composeRow(row.data(),y,x0,x1,F.data(),hb.data(),M,c3,c3&&c3Smooth);
  for(int x=x0;x<x1;x++){if(row[x-x0]!=a[size_t(y)*RW+x])bad++;
   if(!M.m[(y/Surface::kMarkH)*HudMask::NC+x/Surface::kMarkW]&&F[size_t(y)*RW+x]!=kFill)leak++;}}
 for(int i=0;i<HudMask::NR*HudMask::NC;i++){tiles++;marked+=M.m[i];}
 // 3. 1 画素おき＝等倍の偶数の画素
 if(!c3){std::vector<uint16_t> full(size_t(RW)*RH,0),sb(size_t(HW)*HW,0);const uint32_t s0=Surface::subStrayCount();
  {V.rs=rs0;Surface o(full.data(),RW,RH,true);o.span=sp;o.coarseBay=true;drawScene(o,V,G,false);}
  {V.rs=rs0;Surface h=subSurface(sb.data(),true);drawScene(h,V,G,false);}
  uint64_t dif=0;for(int y=0;y<RH;y+=2)for(int x=std::max(0,int(sp[2*y]))&~1;x<sp[2*y+1];x+=2)if(sb[size_t(y/2)*HW+x/2]!=full[size_t(y)*RW+x])dif++;
  const uint32_t st=Surface::subStrayCount()-s0;
  if(dif||st){decScenes++;printf("NG: %s 1 画素おきの世界が等倍の偶数の画素と %llu 画素違う・古い書き方 %u 行\n",curName.c_str(),(unsigned long long)dif,st);fails++;}}
 scenes++;
 if(bad){badScenes++;printf("NG: %s 中・軽: 送りで作った絵が %llu 画素違う\n",curName.c_str(),(unsigned long long)bad);fails++;}
 if(leak){leakScenes++;printf("NG: %s 中・軽: HUD が印の外の升へ %llu 画素書いた（印の取りこぼし）\n",curName.c_str(),(unsigned long long)leak);fails++;}
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);
 // 1・2. 全場面（中・軽）
 std::vector<std::string> sc={"swim","aimB","charge","multi","fly","ika","lowair","star","tako","secret","beacon","current","result","surface",
  "sea3","sea7","sea12345","dv,seed=5,row=10","dv,seed=9,row=30,col=10","dv,seed=5,row=40,air=10","dv,seed=5,row=20,line=2",
  "zn,sea=5,home=0,lit=0,z=2,x=300","zn,sea=7,z=6,x=500,y=600","zn,sea=7,z=11,x=500,y=900","al,ty=1,n=3,amt=2,blast=1","tag","tagfull","zoo1","zoo2","zoo3"};
 for(int d=0;d<8;d++)for(int r=-1;r<4;r++){char b[64];if(r<0)snprintf(b,sizeof b,"dun,sea=5,dun=%d",d);else snprintf(b,sizeof b,"dun,sea=5,dun=%d,room=%d",d,r);sc.push_back(b);}
 g_render_hook=onScene;
 for(int form=0;form<2;form++){if(form)setenv("GFX_SUB","1",1);else unsetenv("GFX_SUB");
 for(const auto&s:sc)for(int gfx=form?1:0;gfx<=2;gfx++){curName=s+(gfx==0?"（高）":gfx==1?"（中）":"（軽）")+(form?"・1 画素おき":"・CoreS3 相当");const int rc=render_v3(PACK_DIR,"",s,true,gfx);if(rc){printf("NG: %s 場面が作れない rc=%d\n",curName.c_str(),rc);fails++;}}}
 printf("場面 %d（中・軽）: 絵の不一致 %d・印の取りこぼし %d・1 画素おきの不一致 %d・HUD の升 %.1f%%\n",scenes,badScenes,leakScenes,decScenes,tiles?100.0*double(marked)/double(tiles):0.0);
 printf("checks=%d fails=%d\n",checks,fails);return fails?1:0;
}
