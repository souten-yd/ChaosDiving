// 潜水の帯を「2 つのスレッドが別々の帯を同時に」描いても壊れないことの試験（core 1 と core 0 で帯を分けて描く段階の土台）。
// 目的: CoreS3 は描画 31ms と DMA 送り出し 31ms が直列で、帯を 3 本に分けて送りながら描くことでようやく 15fps。次の段階は core 0 の描画タスクが core 1 と別の帯を同時に描いて 2 倍に近づける。
//       そのとき drawDiveBand が共有の物（View の遅延計算・関数内 static・捨て場 bandScratch・計測 d3prof・船内の光の作業場 Scenery::sl など）を書くと、描く帯が揺れて絵が壊れる。
// 根拠: 描く間は G（ゲームの状態）も V（View）も誰も書かない約束。drawDiveBand は beginDiveFrame が先に作った物を読み、描く途中の書き込みは BandCtx（描き手ごとに別）だけにする。
//       この試験は test_band.cpp と同じ全場面（78 場面）を、全画面 1 回の描画（基準）と、2 本のスレッドが別々の帯を同時に描いた結果とで、1 バイトも違わないことを確かめる。
//       帯の外の書き込み（番兵・捨て場の回数）が 0 であること、各場面を繰り返しても揺れないこと、計測（d3prof）を足し合わせても数が合うこと（描き手ごとに数えて mergeProf）も見る。
//       -fsanitize=thread でビルドして走らせると、データ競合の報告が 0 であることも確かめられる（cmake -S test -B <置き場> -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_FLAGS="-fsanitize=thread -O1 -g" で別の置き場に作り、test_band_mt を走らせる）。
// 使い方: test_band_mt [繰り返し回数=20]
#include "../src/dive3_view.h"
#include "../src/dive3_round.h"
#include "engine_common.hpp"
#include "render_v3.hpp"
#include <atomic>
#include <cstring>
#include <cstdlib>
#include <thread>
using namespace dive3;using namespace engine;
static int fails=0,checks=0;
#define CHECK(c,m) do{checks++;if(!(c)){printf("NG: %s\n",m);fails++;}}while(0)
static const uint16_t kGuard=0xA5C3;
static const int GW=24;
struct BandBuf{
 std::vector<uint16_t> mem;int w,rows;
 BandBuf(int w_,int rows_):mem(size_t(w_)*size_t(rows_)+2*GW,kGuard),w(w_),rows(rows_){}
 uint16_t* px(){return mem.data()+GW;}
 bool guardOk()const{for(int i=0;i<GW;i++)if(mem[size_t(i)]!=kGuard||mem[mem.size()-1-size_t(i)]!=kGuard)return false;return true;}
};
static int REPS=20;
static std::atomic<uint32_t> g_clock{0};
static uint32_t fakeClock(){return g_clock.fetch_add(3,std::memory_order_relaxed);}   // 計測の経路も 2 つのスレッドから通す（値は使わない）
struct Stat{int scenes=0,runs=0,mismatch=0,stray=0,guard=0,profBad=0,globalStray=0;uint64_t badPx=0;};
static Stat R;
static std::string curName;
static v3::BandCtx* ctxs[2]={nullptr,nullptr};
// 1 本のスレッドが担当の帯を順に描く。start が立つまで待つ（2 本の描き始めをそろえて、重なりを作る）
struct Job{int y0,y1;BandBuf*bb;};
static void worker(v3::View&V,const Game&G,int W,int H,bool swapped,v3::BandCtx&bc,const std::vector<Job>&jobs,std::atomic<int>&ready,std::atomic<bool>&go){
 ready.fetch_add(1);while(!go.load())std::this_thread::yield();
 for(const Job&j:jobs){Surface band(j.bb->px(),W,H,swapped);v3::drawDiveBand(band,V,G,j.y0,j.y1,bc);}
}
static void onScene(v3::View&V,Game&G,bool round){
 if(round)return;
 R.scenes++;const int W=SW,H=SH;const uint32_t rs0=V.rs;
 for(int sw=0;sw<2;sw++){
  const bool swapped=sw!=0;
  std::vector<uint16_t> full(size_t(W)*H,0);V.rs=rs0;{Surface sf(full.data(),W,H,swapped);v3::drawDive(sf,V,G);}
  struct Cfg{int rowsPer;bool altOwner;};
  // 4 本（60 行）: スレッド A が 0・2、B が 1・3／3 本（80 行）: A が 0・2、B が 1／8 本（30 行）: 交互／7 本（35 行・割り切れない）
  const Cfg cfgs[]={{60,false},{80,false},{30,false},{35,false},{120,false},{60,true}};
  for(const Cfg&cf:cfgs){
   std::vector<int> ys;for(int y=0;y<H;y+=cf.rowsPer)ys.push_back(y);
   for(int rep=0;rep<REPS;rep++){
    std::vector<uint16_t> asm_(size_t(W)*H,0);std::vector<BandBuf> bufs;bufs.reserve(ys.size());
    for(size_t i=0;i<ys.size();i++)bufs.emplace_back(W,std::min(H,ys[i]+cf.rowsPer)-ys[i]);
    std::vector<Job> ja,jb;
    for(size_t i=0;i<ys.size();i++){const bool toB=cf.altOwner?(i%3==1):(i&1);Job j{ys[i],std::min(H,ys[i]+cf.rowsPer),&bufs[i]};(toB?jb:ja).push_back(j);}
    ctxs[0]->scratch.stray=0;ctxs[1]->scratch.stray=0;bandStray=0;ctxs[0]->prof.clear();ctxs[1]->prof.clear();v3::d3prof.clear();g_clock=0;
    V.rs=rs0;v3::beginDiveFrame(V,G);   // 1 コマに 1 回（1 本のスレッド）。描く間は V・G を誰も書かない
    std::atomic<int> ready{0};std::atomic<bool> go{false};
    std::thread tb([&]{worker(V,G,W,H,swapped,*ctxs[1],jb,ready,go);});
    std::thread ta([&]{worker(V,G,W,H,swapped,*ctxs[0],ja,ready,go);});
    while(ready.load()<2)std::this_thread::yield();go.store(true);
    ta.join();tb.join();
    for(size_t i=0;i<ys.size();i++){
     if(!bufs[i].guardOk()){R.guard++;printf("NG: %s sw=%d 帯 %d 行 rep%d: 帯の外のメモリへ書いた\n",curName.c_str(),sw,cf.rowsPer,rep);fails++;}
     std::memcpy(asm_.data()+size_t(ys[i])*W,bufs[i].px(),size_t(W)*size_t(bufs[i].rows)*2);}
    R.runs++;
    uint64_t bad=0;for(size_t i=0;i<full.size();i++)if(full[i]!=asm_[i])bad++;
    if(bad){R.mismatch++;R.badPx+=bad;printf("NG: %s sw=%d 帯 %d 行%s rep%d: 全画面と %llu 画素違う\n",curName.c_str(),sw,cf.rowsPer,cf.altOwner?"(担当入れ替え)":"",rep,(unsigned long long)bad);fails++;}
    if(ctxs[0]->scratch.stray||ctxs[1]->scratch.stray){R.stray++;printf("NG: %s sw=%d 帯 %d 行: 帯の外の行を読み書き A=%u B=%u\n",curName.c_str(),sw,cf.rowsPer,ctxs[0]->scratch.stray,ctxs[1]->scratch.stray);fails++;}
    if(bandStray){R.globalStray++;printf("NG: %s 共有の捨て場 bandStray に書いた %u\n",curName.c_str(),bandStray);fails++;}
    // 計測: 描き手ごとに数え、足し合わせると、コマ数（最初の帯 y0==0 だけが数える）が 1。d3prof（共有）は mergeProf まで 0 のまま
    if(v3::d3prof.n!=0){R.profBad++;printf("NG: %s 描く間に d3prof（共有）が書かれた\n",curName.c_str());fails++;}
    v3::mergeProf(*ctxs[0]);v3::mergeProf(*ctxs[1]);
    if(v3::d3prof.n!=1){R.profBad++;printf("NG: %s 計測のコマ数 %u（1 のはず）\n",curName.c_str(),v3::d3prof.n);fails++;}
   }
  }
 }
}
int main(int argc,char**argv){
 setvbuf(stdout,nullptr,_IONBF,0);if(argc>1)REPS=std::max(1,atoi(argv[1]));
 v3::BandCtx a,b;ctxs[0]=&a;ctxs[1]=&b;v3::d3clock=fakeClock;
 std::vector<std::string> scenes={"swim","aimB","charge","multi","fly","ika","lowair","star","tako","secret","beacon","current","result","surface",
  "sea3","sea7","sea12345",
  "dv,seed=5,row=10","dv,seed=9,row=30,col=10","dv,seed=5,row=40,air=10","dv,seed=5,row=20,line=2",
  "zn,sea=5,home=0,lit=0,z=2,x=300","zn,sea=7,z=6,x=500,y=600","zn,sea=7,z=11,x=500,y=900","zn,sea=3,z=1,x=500,y=1000","zn,sea=7,z=4,x=1800,y=300",
  "al,ty=1,n=3,amt=2,blast=1","tag","tagfull","zoo1","zoo2","zoo3"};
 for(int d=0;d<8;d++)for(int r=-1;r<4;r++){char bf[64];if(r<0)snprintf(bf,sizeof bf,"dun,sea=5,dun=%d",d);else snprintf(bf,sizeof bf,"dun,sea=5,dun=%d,room=%d",d,r);scenes.push_back(bf);}
 scenes.push_back("dun,sea=5,dun=1,room=1,dark=0");scenes.push_back("dun,sea=5,dun=3,room=2,lit=40");
 g_render_hook=onScene;
 for(const std::string&sc:scenes){curName=sc;const int rc=render_v3(PACK_DIR,"",sc,false);if(rc!=0){printf("NG: %s 場面が作れない rc=%d\n",sc.c_str(),rc);fails++;}}
 // 揺れ（G.shake）があっても、帯をどのスレッドが描いても同じ絵（乱数は beginDiveFrame の 1 回だけ）
 {struct Shk{static void f(v3::View&V,Game&G,bool round){if(round)return;G.shake=6.f;onScene(V,G,round);}};
  g_render_hook=Shk::f;curName="swim+shake";render_v3(PACK_DIR,"","swim",false);curName="sea7+shake";render_v3(PACK_DIR,"","sea7",false);}
 printf("場面 %d × swapped 2 × 帯の構成 6 × %d 回 = 2 スレッドで描いた回数 %d: 画素の不一致 %d 回（計 %llu 画素）・帯の外の読み書き %d 回・番兵の破壊 %d 回・共有の捨て場 %d 回・計測の不整合 %d 回\n",
  R.scenes,REPS,R.runs,R.mismatch,(unsigned long long)R.badPx,R.stray,R.guard,R.globalStray,R.profBad);
 CHECK(R.runs>0,"2 スレッドの描画を実行した");
 CHECK(R.mismatch==0,"2 スレッドが別々の帯を同時に描いた絵が、全画面 1 回の描画と 1 バイトも違わない");
 CHECK(R.stray==0,"帯の外の行を読み書きしない（帯ごとの捨て場）");
 CHECK(R.guard==0,"帯の外のメモリを壊さない");
 CHECK(R.globalStray==0,"共有の捨て場（bandStray）に触れない");
 CHECK(R.profBad==0,"計測は描き手ごとに数え、足し合わせるとコマ数が合う");
 printf("%s (%d 件の確認)\n",fails?"失敗":"合格",checks);
 return fails?1:0;
}
