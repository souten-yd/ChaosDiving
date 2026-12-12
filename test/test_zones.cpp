// 12 区の海（区の連なり・星灯標・出発点・海図の記録・保存 V16）の試験。
// 目的: ①区の境目が両側で通じる ②12 区すべてが出口から届く ③星灯標が床の上にある ④出発点を変えても帰還ラインが正しい
//       ⑤海のリセットで灯標と訪れた区が消える ⑥区を出入りしても持つ物が増え続けない ⑦保存 V16 と V15 からの移行
// 根拠: 世界の計画 design/docs/redesign/v3/WORLD_PLAN.md 2・3・8 章（P2）。整数だけで作るので、どの機種でも同じ海になる。
#include <cassert>
#include <cstdio>
#include <malloc.h>
#include "chaos/dive3.hpp"
#include "chaos/game.hpp"
#include "chaos/save.hpp"
#include "chaos/save_journal.hpp"
using namespace dive3;
#define CHECK(c,msg) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);return 1;}}while(0)
static Game mk(uint64_t sea,int home,uint16_t lit,uint64_t seed=7){SeaSpec sp;sp.seed=sea;sp.home=home;sp.lit=lit;return Game(seed,8,nullptr,1,1,1,nullptr,Wx::Clear,nullptr,&sp);}
int main(){
 // ①②③ 100 の海 × 12 区
 for(uint64_t k=1;k<=100;k++){const uint64_t sea=mix64(k*7919);
  for(int z=0;z<ZONES;z++){auto sb=generateSeaZone(sea,z);
   std::vector<uint8_t> seen;int n=reachFill(sb,seen);CHECK(n==sb.openCount(),"区の中の水はひとつながり");
   if(z+1<ZONES){auto nx=generateSeaZone(sea,z+1);int rows=0;
    for(int r=0;r<ROWS;r++){const bool a=!sb.solid(COLS-1,r),b=!nx.solid(0,r);CHECK(a==b||(!a&&!b),"境目の通路が両側で揃う");if(a&&b)rows++;}
    CHECK(rows>=2,"境目に通路が 2 行以上");}
   if(sb.lamp){CHECK(z%3==2&&z<11,"星灯標は区 3・6・9");const int c=int(sb.lampPos.x/TILE),r=int(sb.lampPos.y/TILE);
    CHECK(sb.solid(c,r)&&!sb.solid(c,r-1),"星灯標は床の上（y は床の上端）");CHECK(c>=29,"星灯標は右端の近く");
    {bool shaftOk=sb.shaftCol>=1;for(int rr=1;rr<r&&shaftOk;rr++)if(sb.solid(sb.shaftCol-1,rr)||sb.solid(sb.shaftCol,rr))shaftOk=false;CHECK(shaftOk,"浮上口（2 マス幅）は灯標の上から水面まで");}}
   else CHECK(z%3!=2||z==11,"灯標の区以外には置かない");
   CHECK(sb.hasStar==(z==11),"星の核は区 12 だけ");}
 }
 // 出口から 12 区すべてへ（帰還ラインの長さが区ごとに増える・有限）
 {Game G=mk(mix64(5),0,0);G.start();float prev=0;
  for(int z=0;z<ZONES;z++){G.d.x=z*WW+WW-300;G.d.y=300;G.d.hasTgt=false;G.d.path.clear();for(int i=0;i<5;i++)G.update(1.f/60);
   CHECK(G.sb.zone==z||G.sb.zone==z+1,"いまの区が切り替わる");CHECK(G.homeDist>prev&&G.homeDist<1e5f,"出口までの道のりは有限で区ごとに伸びる");prev=G.homeDist;
   auto path=findPath(G.d.x,G.d.y,G.homeExit.x,G.homeExit.y);CHECK(!path.empty(),"出口までの道が見つかる");}
 }
 // ④ 出発点を変える（灯標 3 つ）。出発の区にだけ出口（浮上口）があり、そこへ帰れる
 for(int home:{0,2,5,8}){Game G=mk(mix64(9),home,uint16_t((1u<<2)|(1u<<5)|(1u<<8)));
  CHECK(G.sb.zone==home,"出発の区から始まる");G.start();for(int i=0;i<30;i++)G.update(1.f/60);
  CHECK(G.homeExit.y<60&&int(G.homeExit.x/WW)==home,"出口は出発の区の水面");
  if(home){CHECK(std::fabs(G.homeExit.x-(float(home)*WW+G.sb.shaftCol*TILE))<2.f,"出発点の出口は灯標の浮上口");}
  CHECK(G.d.y>30,"出発点は水の中");CHECK(G.need>=0&&G.need<40,"出発点の帰還ラインは短い");
  // 隣の区へ出て戻る: 道のりは区をまたいで足され、出口に着ける
  G.d.x=(home+1)*WW+100;G.d.y=300;G.d.hasTgt=false;for(int i=0;i<5;i++)G.update(1.f/60);
  if(!(G.homeDist>150.f&&G.need>0))std::printf("home %d dist %.0f need %.1f zone %d d=(%.0f,%.0f)\n",home,G.homeDist,G.need,G.sb.zone,G.d.x,G.d.y);
  CHECK(G.homeDist>150.f&&G.need>0,"区をまたいだ帰還ライン");
  G.air=200;G.toggleReturn();bool up=false;for(int i=0;i<60*120&&G.state==State::Dive;i++){G.update(1.f/60);}
  up=G.state==State::Surface||G.state==State::Result;CHECK(up,"自動で出口まで戻れる（区をまたぐ）");
  bool other=false;for(auto&b:G.beacons)(void)b;(void)other;}
 // 星灯標を灯す: 近づくと灯り、区の印が記録され、空気が足される
 {Game G=mk(mix64(11),0,0);G.start();G.d.x=2*WW+1000;G.d.y=300;for(int i=0;i<5;i++)G.update(1.f/60);
  CHECK(G.lamps.size()==1&&!G.lamps[0].on&&G.litNow==0,"灯す前");
  G.air=20;G.d.x=G.lamps[0].x;G.d.y=G.lamps[0].y-30;G.update(1.f/60);
  CHECK(G.lamps[0].on&&G.litNow==(1u<<2)&&G.air>20,"近づくと灯り、区 3 に記録される");
  const float t=G.air;G.update(1.f/60);CHECK(G.litNow==(1u<<2),"二度は数えない");(void)t;}
 // ⑤ 海のリセット（epoch++）で灯標・訪れた区が消える。灯標の記録は区の記録に含まれる
 {chaos::Game gm;auto&p=gm.permanent;p.seaVisited=0xFFF;p.seaStars=0x800;p.seaLamps=7;p.seaStart=8;p.day=7;
  CHECK(chaos::startZone(p)==8&&chaos::deepestLamp(p)==8,"出発点の既定は灯した最も深い所");p.seaStart=3;CHECK(chaos::startZone(p)==8,"灯標の無い区は出発点にできない");
  p.seaLamps=1;p.seaStart=0;CHECK(chaos::startZone(p)==0&&chaos::deepestLamp(p)==2,"選んだ出発点（港）を保つ");
  const uint32_t e=p.epoch;gm.start();gm.goHome();gm.tick();gm.next();CHECK(p.epoch==e+1&&p.seaVisited==0&&p.seaStars==0&&p.seaLamps==0&&p.seaStart==0,"海のリセットで灯標・訪れた区・星が消える");}
 // ⑥ 区の出入りでメモリが増えない（持つのは 2 区まで・魚の数が限り内・malloc の使用量が戻る）
 {Game G=mk(mix64(3),0,0);G.start();size_t maxFish=0;
  auto sweep=[&](int rounds){for(int k=0;k<rounds;k++)for(int z=0;z<ZONES-1;z++){for(int dir=0;dir<2;dir++){G.d.x=(z+(dir?0:1))*WW+(dir?WW-60:60);G.d.y=330;G.d.hasTgt=false;G.d.path.clear();G.air=G.fx.airMax;for(int i=0;i<8;i++)G.update(1.f/60);
     G.events.clear();maxFish=std::max(maxFish,G.fish.size());CHECK(G.nbOn?G.nb.zone!=G.sb.zone:true,"隣は別の区");}}return 0;};
  if(sweep(1))return 1;const size_t base=size_t(mallinfo2().uordblks);const size_t fishBase=maxFish;
  if(sweep(6))return 1;const size_t after=size_t(mallinfo2().uordblks);
  CHECK(maxFish<=fishBase+8,"魚の数が増え続けない");CHECK(after<=base+base/5+65536,"出入りを繰り返しても使用量が増えない");
  std::printf("zones: heap %zu -> %zu bytes, fish peak %zu\n",base,after,maxFish);}
 // ⑦ 保存 V16 と V15 からの移行（V16 の形は encodeV16。今の保存は V17＝釣り F2 を足した形で、海の記録はそのまま持つ）
 {chaos::Campaign c;c.coins=77;c.seaVisited=0x0A7;c.seaStars=0x021;c.seaLamps=1;c.seaStart=2;chaos::Campaign d;uint32_t n=0;
  auto r=chaos::encodeV16(c,901);CHECK(r.size()==259,"V16 は 259 バイト");CHECK(chaos::decode(r,d,n)&&n==901&&d.seaVisited==c.seaVisited&&d.seaStars==c.seaStars&&d.seaLamps==1&&d.seaStart==2&&d.coins==77,"V16 の往復");
  auto v15=chaos::encodeV15(c,555);chaos::Campaign e;CHECK(chaos::decode(v15,e,n)&&n==555&&e.coins==77&&e.seaVisited==0&&e.seaLamps==0&&e.seaStart==0,"V15 は海を未踏として読む");
  auto bad=r;bad[253]=8;chaos::put(bad,255,chaos::checksum(bad.data(),255),4);CHECK(!chaos::decode(bad,d,n),"灯標の範囲外は拒否");
  bad=r;bad[254]=3;chaos::put(bad,255,chaos::checksum(bad.data(),255),4);CHECK(!chaos::decode(bad,d,n),"灯していない区の出発点は拒否");
  bad=r;chaos::put(bad,251,0xFFF,2);chaos::put(bad,255,chaos::checksum(bad.data(),255),4);CHECK(!chaos::decode(bad,d,n),"訪れていない区の星は拒否");
  bad=r;chaos::put(bad,249,0x001,2);chaos::put(bad,255,chaos::checksum(bad.data(),255),4);CHECK(!chaos::decode(bad,d,n),"訪れていない区の灯標は拒否");
  auto j=chaos::encodeJournal(c,902);auto s=chaos::inspectSlot(true,j.data(),j.size());CHECK(j.size()==296&&s.valid&&s.campaign.seaLamps==1&&s.campaign.seaVisited==c.seaVisited,"journal V6（V17 の記録も海の記録を保つ）");
  chaos::JournalV4 j4{};chaos::put(j4,0,chaos::JournalMagicV4,4);std::copy(v15.begin(),v15.end(),j4.begin()+4);chaos::put(j4,253,chaos::checksum(j4.data(),253),4);
  auto s4=chaos::inspectSlot(true,j4.data(),j4.size());CHECK(s4.valid&&s4.campaign.coins==77&&s4.campaign.seaVisited==0&&s4.generation==555,"旧い journal V4（V15 の中身）を海は未踏で読む");}
 std::puts("zones ok");return 0;
}
