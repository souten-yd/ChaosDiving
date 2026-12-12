// StopWatch の丸い画面の画質「中・軽」（2026-12-13 利用者の決定 A1）の試験。
// 方式: 世界を 233x233 の面（半分の面）へ描いて 2 倍に広げ、HUD は 466 の丸い面へ重ねる。決まりは VIEW_ROUND_HALF（画面の座標が半分）を見る。
// 実機の送り方（dive_v3.h）: 丸い面へは HUD の升（16x8）だけを広げて HUD を描き、ほかの升は送るときに半分の面から作る（v3::composeRow）。
// HUD の升は、HUD を書かずに印だけ取る道（Surface::dry・mark）で決める。
// 確かめること:
//  1. 送りで作った絵（composeRow）が、世界を丸い面へ全部広げてから HUD を描いた絵と、見える範囲（roundSpan）で 1 画素も違わない（全場面・中と軽）
//  2. 本物の HUD は印を付けた升の外へ書かない（印の取りこぼしがあると、送りの絵から HUD が欠ける）
//  3. 半分の視野の座標は VIEW_ROUND のちょうど半分（浮上の札・かご・売値の印）。潜水の途中で視野を替えても、カメラは潜水士の中央へ付き直す
#include "../src/dive3_view.h"
#include "../src/dive3_round.h"
#include "engine_common.hpp"
#include "render_v3.hpp"
#include <cstring>
using namespace dive3;using namespace engine;
static int fails=0,checks=0;
#define CHECK(c,m) do{checks++;if(!(c)){printf("NG: %s\n",m);fails++;}}while(0)
static std::string curName;static int scenes=0,badScenes=0,leakScenes=0;static uint64_t marked=0,tiles=0;
static void onScene(v3::View&V,Game&G,bool round){
 if(!round)return;
 using namespace v3;const uint32_t rs0=V.rs;const int16_t*sp=roundSpan();const uint16_t kFill=0x1234;
 // 世界を全部広げる道（基準）
 std::vector<uint16_t> a(size_t(RW)*RH,0),ha(size_t(HW)*HW,0);
 {V.rs=rs0;Surface o(a.data(),RW,RH,true);o.span=sp;Surface h(ha.data(),HW,HW,true);h.span=roundSpanHalf();drawDiveRound(o,V,G,&h);}
 // 送りで作る道: 丸い面は前のコマの絵（ここでは kFill）のまま、HUD の升だけ広げて HUD を描く
 std::vector<uint16_t> F(size_t(RW)*RH,kFill),hb(size_t(HW)*HW,0);HudMask M;
 {V.rs=rs0;Surface o(F.data(),RW,RH,true);o.span=sp;Surface h(hb.data(),HW,HW,true);h.span=roundSpanHalf();drawDiveRound(o,V,G,&h,&M);}
 uint64_t bad=0,leak=0;std::vector<uint16_t> row(RW);
 for(int y=0;y<RH;y++){const int x0=sp[2*y],x1=sp[2*y+1];if(x0>=x1)continue;composeRow(row.data(),y,x0,x1,F.data(),hb.data(),M);
  for(int x=x0;x<x1;x++){if(row[x-x0]!=a[size_t(y)*RW+x])bad++;
   if(!M.m[(y/Surface::kMarkH)*HudMask::NC+x/Surface::kMarkW]&&F[size_t(y)*RW+x]!=kFill)leak++;}}
 for(int i=0;i<HudMask::NR*HudMask::NC;i++){tiles++;marked+=M.m[i];}
 scenes++;
 if(bad){badScenes++;printf("NG: %s 中・軽: 送りで作った絵が %llu 画素違う\n",curName.c_str(),(unsigned long long)bad);fails++;}
 if(leak){leakScenes++;printf("NG: %s 中・軽: HUD が印の外の升へ %llu 画素書いた（印の取りこぼし）\n",curName.c_str(),(unsigned long long)leak);fails++;}
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);
 // 3. 座標: 半分の視野は VIEW_ROUND のちょうど半分
 {const ViewSpec&F=VIEW_ROUND,&H=VIEW_ROUND_HALF;
  CHECK(H.w*2==F.w+0&&H.h*2==F.h+0,"half view size");CHECK(H.bx*2==F.bx&&H.by*2==F.by&&H.bw*2==F.bw&&H.bh*2==F.bh,"half view button");
  CHECK(H.basketX*2==F.basketX&&H.basketY*2==F.basketY,"half view basket");CHECK(H.coinX*2==F.coinX&&H.coinY*2==F.coinY,"half view coin");
  CHECK(H.w==v3::HW&&H.h==v3::HW,"half view = HW");}
 // 視野を潜水の途中で替える: カメラは潜水士を中央に保ち、更新を続けても壊れない
 {Game G(7,8);G.setView(VIEW_ROUND);G.start();for(int i=0;i<60;i++)G.update(1.f/60);
  G.setView(VIEW_ROUND_HALF);CHECK(std::fabs(G.cam.x-(G.d.x-116.5f))<.01f&&std::fabs(G.cam.y-(G.d.y-116.5f))<.01f,"switch to half: camera centered");
  for(int i=0;i<120;i++){G.down(116,116);G.update(1.f/60);G.up(116,116);}
  CHECK(std::fabs(G.cam.x-(G.d.x-116.5f))<.01f,"half: camera follows diver");CHECK(G.inBtn(110,205)&&!G.inBtn(220,400),"half: button in half coords");
  G.setView(VIEW_ROUND);for(int i=0;i<30;i++)G.update(1.f/60);CHECK(std::fabs(G.cam.x-(G.d.x-233.f))<.01f,"back to full: camera centered");}
 // 1・2. 全場面（中・軽）
 std::vector<std::string> sc={"swim","aimB","charge","multi","fly","ika","lowair","star","tako","secret","beacon","current","result","surface",
  "sea3","sea7","sea12345","dv,seed=5,row=10","dv,seed=9,row=30,col=10","dv,seed=5,row=40,air=10","dv,seed=5,row=20,line=2",
  "zn,sea=5,home=0,lit=0,z=2,x=300","zn,sea=7,z=6,x=500,y=600","zn,sea=7,z=11,x=500,y=900","al,ty=1,n=3,amt=2,blast=1","tag","tagfull","zoo1","zoo2","zoo3"};
 for(int d=0;d<8;d++)for(int r=-1;r<4;r++){char b[64];if(r<0)snprintf(b,sizeof b,"dun,sea=5,dun=%d",d);else snprintf(b,sizeof b,"dun,sea=5,dun=%d,room=%d",d,r);sc.push_back(b);}
 g_render_hook=onScene;
 for(const auto&s:sc)for(int gfx=1;gfx<=2;gfx++){curName=s+(gfx==1?"（中）":"（軽）");const int rc=render_v3(PACK_DIR,"",s,true,gfx);if(rc){printf("NG: %s 場面が作れない rc=%d\n",curName.c_str(),rc);fails++;}}
 printf("場面 %d（中・軽）: 絵の不一致 %d・印の取りこぼし %d・HUD の升 %.1f%%\n",scenes,badScenes,leakScenes,tiles?100.0*double(marked)/double(tiles):0.0);
 printf("checks=%d fails=%d\n",checks,fails);return fails?1:0;
}
