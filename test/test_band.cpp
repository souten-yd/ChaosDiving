// 潜水の描画を「横長の帯」ごとに描ける仕組み（Surface の y0..y1・beginDiveFrame・drawDiveBand）の試験。
// 目的: CoreS3 では画面への送り出し（SPI 約 31ms）と描画（約 31ms）が直列で 25fps に届かない。帯ごとに描けば、1 本を DMA で送りながら次の帯を描ける。
//       その土台として「帯で描いた絵が、全画面で一度に描いた絵と 1 画素も違わない」ことと「帯の外へ書かない（読みもしない）」ことを見張る。
// 根拠: 全画面の drawDive は beginDiveFrame + 画面全体を 1 本の帯として描く物と同じ。帯に分けて描くと、乱数（揺れ）・非常灯の画素の取り置き・窓の網目の位相・
//       グラデーション・暗さの計算などが帯ごとにずれて絵が変わりうる。場面は test/render_v3.hpp の全部（泳ぎ・狙い・ため・まとめ・飛ぶ・イカ・空気切れ・星・タコ・
//       隠し・灯標・流れ・結果・水面・海のシード・ダンジョンの各部屋・生成した海・区の連なり・仲間・かごの札）。帯の数は 2・4・8・3（80 行）・7（割り切れない 35 行）。
//       Surface::row() は帯の外の行へ呼ばれると捨て場の 1 行を返し bandStray を増やす。帯の外を読み書きしていないこと（bandStray==0）と、帯の外のメモリが無傷なことを確かめる。
//       丸い画面（drawDiveRound）も、全画面で描いた絵と drawDiveRoundBand で帯ごとに描いた絵が同じことを確かめる（StopWatch の内蔵 RAM の帯・2026-12-13）。
#include "../src/dive3_view.h"
#include "../src/dive3_round.h"
#include "engine_common.hpp"
#include "render_v3.hpp"
#include <cstring>
using namespace dive3;using namespace engine;
static int fails=0,checks=0;
#define CHECK(c,m) do{checks++;if(!(c)){printf("NG: %s\n",m);fails++;}}while(0)
// 帯の外のメモリの見張り（帯の前後に置く番兵の語）
static const uint16_t kGuard=0xA5C3;
static const int GW=24;
struct BandBuf{
 std::vector<uint16_t> mem;int w,rows;
 BandBuf(int w_,int rows_):mem(size_t(w_)*size_t(rows_)+2*GW,kGuard),w(w_),rows(rows_){}
 uint16_t* px(){return mem.data()+GW;}
 bool guardOk()const{for(int i=0;i<GW;i++)if(mem[size_t(i)]!=kGuard||mem[mem.size()-1-size_t(i)]!=kGuard)return false;return true;}
};
struct BandStats{int scenes=0,bandRuns=0,mismatch=0,stray=0,guard=0,roundBad=0;uint64_t badPx=0;};
static BandStats R;
static int curScene=0;static std::string curName;
// 1 場面ぶん: 全画面 → 帯ごと（swapped の有無）→ 丸い画面
static void onScene(v3::View&V,Game&G,bool round){
 const uint32_t rs0=V.rs;
 if(round){
  const int W=v3::RW,H=v3::RH;std::vector<uint16_t> a(size_t(W)*H,0),b(size_t(W)*H,0);
  bandStray=0;V.rs=rs0;Surface s1(a.data(),W,H,true);v3::drawDiveRound(s1,V,G);V.rs=rs0;Surface s2(b.data(),W,H,true);v3::drawDiveRound(s2,V,G);
  if(a!=b||bandStray){R.roundBad++;printf("NG: 丸い画面 %s: 同じ状態で絵が違う/面の外を読み書き stray=%u\n",curName.c_str(),bandStray);fails++;}
  // 帯（StopWatch の内蔵 RAM の帯・2026-12-13）: 32 行・33 行（割り切れない）・逆順。全画面と 1 画素も違わない・帯の外を読み書きしない
  struct RCfg{int rowsPer;bool reverse;};const RCfg rc[]={{32,false},{33,false},{32,true},{466,false}};
  for(const RCfg&cf:rc){
   std::vector<uint16_t> asm_(size_t(W)*H,0);bool guards=true;bandStray=0;V.rs=rs0;
   std::vector<int> ys;for(int y=0;y<H;y+=cf.rowsPer)ys.push_back(y);
   if(G.state!=State::Result)v3::beginDiveFrame(V,G,W,H);
   for(size_t k=0;k<ys.size();k++){
    const size_t i=cf.reverse?ys.size()-1-k:k;const int y0=ys[i],y1=std::min(H,y0+cf.rowsPer);
    BandBuf bb(W,y1-y0);Surface band(bb.px(),W,H,true);band.y0=y0;band.y1=y1;
    v3::drawDiveRoundBand(band,V,G);
    if(!bb.guardOk())guards=false;
    std::memcpy(asm_.data()+size_t(y0)*W,bb.px(),size_t(W)*size_t(y1-y0)*2);
   }
   R.bandRuns++;uint64_t bad=0;int fx=-1,fy=-1;for(size_t i=0;i<a.size();i++)if(a[i]!=asm_[i]){if(!bad){fx=int(i%W);fy=int(i/W);}bad++;}
   if(bad||bandStray||!guards){R.roundBad++;printf("NG: 丸い画面 %s 帯 %d 行%s: 全画面と %llu 画素違う（最初 %d,%d） stray=%u guard=%d\n",curName.c_str(),cf.rowsPer,cf.reverse?"(逆順)":"",(unsigned long long)bad,fx,fy,bandStray,int(guards));fails++;}
  }
  return;
 }
 R.scenes++;
 const int W=SW,H=SH;
 for(int sw=0;sw<2;sw++){
  std::vector<uint16_t> full(size_t(W)*H,0);bandStray=0;V.rs=rs0;Surface sf(full.data(),W,H,sw!=0);v3::drawDive(sf,V,G);
  if(bandStray){R.stray++;printf("NG: %s 全画面で面の外の行を読み書きした stray=%u\n",curName.c_str(),bandStray);fails++;}
  struct Cfg{int rowsPer;bool reverse;};
  const Cfg cfgs[]={{120,false},{60,false},{30,false},{80,false},{35,false},{60,true},{37,true}};   // 2・4・8・3 本・35 行（7 本。最後は 30 行）・逆順・37 行（7 本。最後は 18 行）
  for(const Cfg&cf:cfgs){
   std::vector<uint16_t> asm_(size_t(W)*H,0);bool guards=true;bandStray=0;V.rs=rs0;
   std::vector<int> ys;for(int y=0;y<H;y+=cf.rowsPer)ys.push_back(y);
   v3::beginDiveFrame(V,G);
   for(size_t k=0;k<ys.size();k++){
    const size_t i=cf.reverse?ys.size()-1-k:k;const int y0=ys[i],y1=std::min(H,y0+cf.rowsPer);
    BandBuf bb(W,y1-y0);Surface band(bb.px(),W,H,sw!=0);   // h=画面全体・px は帯の先頭
    v3::drawDiveBand(band,V,G,y0,y1);
    if(!bb.guardOk())guards=false;
    std::memcpy(asm_.data()+size_t(y0)*W,bb.px(),size_t(W)*size_t(y1-y0)*2);
   }
   R.bandRuns++;
   uint64_t bad=0;for(size_t i=0;i<full.size();i++)if(full[i]!=asm_[i])bad++;
   if(bad){R.mismatch++;R.badPx+=bad;printf("NG: %s swapped=%d 帯 %d 行%s: 全画面と %llu 画素違う\n",curName.c_str(),sw,cf.rowsPer,cf.reverse?"(逆順)":"",(unsigned long long)bad);fails++;}
   if(bandStray){R.stray++;printf("NG: %s swapped=%d 帯 %d 行: 帯の外の行を読み書きした（捨て場の行）%u 回\n",curName.c_str(),sw,cf.rowsPer,bandStray);fails++;}
   if(!guards){R.guard++;printf("NG: %s swapped=%d 帯 %d 行: 帯の外のメモリへ書いた\n",curName.c_str(),sw,cf.rowsPer);fails++;}
  }
 }
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);
 std::vector<std::string> scenes={"swim","aimB","charge","multi","fly","ika","lowair","star","tako","secret","beacon","current","result","surface",
  "sea3","sea7","sea12345",
  "dv,seed=5,row=10","dv,seed=9,row=30,col=10","dv,seed=5,row=40,air=10","dv,seed=5,row=20,line=2",
  "zn,sea=5,home=0,lit=0,z=2,x=300","zn,sea=7,z=6,x=500,y=600","zn,sea=7,z=11,x=500,y=900","zn,sea=3,z=1,x=500,y=1000","zn,sea=7,z=4,x=1800,y=300",
  "al,ty=1,n=3,amt=2,blast=1","tag","tagfull","zoo1","zoo2","zoo3"};
 for(int d=0;d<8;d++)for(int r=-1;r<4;r++){char b[64];if(r<0)snprintf(b,sizeof b,"dun,sea=5,dun=%d",d);else snprintf(b,sizeof b,"dun,sea=5,dun=%d,room=%d",d,r);scenes.push_back(b);}
 scenes.push_back("dun,sea=5,dun=1,room=1,dark=0");scenes.push_back("dun,sea=5,dun=3,room=2,lit=40");
 g_render_hook=onScene;
 for(const std::string&sc:scenes){
  curName=sc;
  for(int round=0;round<2;round++){
   const int rc=render_v3(PACK_DIR,"",sc,round!=0);
   if(rc!=0){printf("NG: %s 場面が作れない rc=%d\n",sc.c_str(),rc);fails++;}
  }
 }
 // 帯の準備: 揺れ（G.shake）があるときも、帯の数に関係なく同じ絵（乱数は 1 コマに 1 回）。shake を足した場面で確かめる
 {struct Shk{static void f(v3::View&V,Game&G,bool round){if(round)return;G.shake=6.f;onScene(V,G,round);}};
  g_render_hook=Shk::f;curName="swim+shake";render_v3(PACK_DIR,"","swim",false);curName="sea7+shake";render_v3(PACK_DIR,"","sea7",false);}
 printf("場面 %d（CoreS3）× 帯の構成 7 × swapped 2 = 帯の比較 %d 回: 画素の不一致 %d 回（計 %llu 画素）・面の外の読み書き %d 回・番兵の破壊 %d 回・丸い画面の不一致 %d 回\n",
  R.scenes+2,R.bandRuns,R.mismatch,(unsigned long long)R.badPx,R.stray,R.guard,R.roundBad);
 CHECK(R.mismatch==0,"帯ごとに描いた絵が全画面と 1 画素も違わない");
 CHECK(R.stray==0,"帯の外の行を読み書きしない（捨て場の行に触れない）");
 CHECK(R.guard==0,"帯の外のメモリを壊さない");
 CHECK(R.roundBad==0,"丸い画面は今までどおり全画面で描け、面の外へ書かない");
 // Surface の基本: 帯の外の row() は捨て場・put/get は帯の中だけ
 {uint16_t mem[10*4];std::memset(mem,0,sizeof mem);Surface b(mem,10,40,false);b.y0=8;b.y1=12;
  bandStray=0;b.put(3,7,1);b.put(3,12,1);b.put(3,8,5);b.put(3,11,6);
  CHECK(bandStray==0&&mem[3]==5&&mem[33]==6,"put は帯の中の行だけ書く（帯の外は無視）");
  b.row(20);CHECK(bandStray==1,"帯の外の row() は捨て場を返して数える");
  CHECK(b.bounds().y==8&&b.bounds().h==4&&b.full().h==40,"bounds は帯・full は画面全体");}
 printf("%s (%d 件の確認)\n",fails?"失敗":"合格",checks);
 return fails?1:0;
}
