// 釣りの芯（include/chaos/fishing2.hpp）の試験。
// 目的: 決まった種で同じ結果になる・掛かる数に上限がある・コンボが数える・強化が効く・短い単位の表示・保存の移行（古い保存が読める）・F2 の口（外の補正・海の残り・宝箱・経験）が働く。
// 根拠: 画面・時計に頼らない純粋な決まりなので、host で 1 投ずつ再現できる。
#include "chaos/save_journal.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace chaos;using namespace chaos::fish2;
#define CHECK(c,msg) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);return 1;}}while(0)
// 魚を狙う小さな操り手（落とす間は避け、引き上げは寄せる）。弾くのは毎回 3 コマおき
static int bot(const Session&s,bool down){
 int best=-1,bd=1<<30;
 for(int i=0;i<s.fishCount;i++){const SeaFish&f=s.fish[i];if(f.hooked)continue;
  if(down){int dy=f.y-s.hy,dx=std::abs(f.x-s.hx);if(dy<-10||dy>70||dx>60)continue;if(dx<bd){bd=dx;best=i;}}
  else{int dy=s.hy-f.y;if(dy<-5||dy>110)continue;int d=dy+std::abs(f.x-s.hx);if(d<bd){bd=d;best=i;}}}
 if(best<0)return 0;int dx=s.fish[best].x-s.hx;
 if(down)return dx>=0?-1:1;return dx>6?1:dx<-6?-1:0;
}
static Result play(uint64_t seed,Levels lv,int tapEvery=3,const Bonus&b=Bonus{},const Env&e=Env{},int*ticks=nullptr){
 Session s;s.start(seed,lv,b,e);int t=0;
 while(s.phase!=Phase::Done&&t<4000){int d=s.phase==Phase::Drop?bot(s,true):s.phase==Phase::Reel?bot(s,false):0;s.step(d);if(s.phase==Phase::Splash&&tapEvery&&s.tick%tapEvery==0)s.tap();++t;}
 assert(s.phase==Phase::Done);if(ticks)*ticks=t;return s.result;
}
int main(){
 // ---- 決まった種で同じ結果
 for(uint64_t k=0;k<20;k++){auto a=play(k,{3,2}),b=play(k,{3,2});CHECK(a.coins==b.coins&&a.catches==b.catches&&a.deepest==b.deepest&&a.speciesMask==b.speciesMask,"same seed same result");}
 {auto a=play(1,{0,0}),b=play(2,{0,0}),c=play(3,{0,0});CHECK(!(a.coins==b.coins&&b.coins==c.coins&&a.deepest==b.deepest&&b.deepest==c.deepest),"seeds differ");}
 // ---- 魚の置き方: 6 層のうち 3 層・数の上限・画面の外に出ない・種と kind が species.hpp と同じ
 {Session s;s.start(7,{0,0});CHECK(s.fishCount>0&&s.fishCount<=MaxFish,"fish count");int perLayer[3]{};
  for(int i=0;i<s.fishCount;i++){const SeaFish&f=s.fish[i];CHECK(f.species<SpeciesCount&&f.kind==species[f.species].kind&&f.layer<3,"fish fields");CHECK(f.y>=0&&f.y<=MaxDepth,"fish y");++perLayer[f.layer];CHECK(f.value>0,"fish value");}
  for(int l=0;l<3;l++)CHECK(perLayer[l]>=6,"each layer has fish");
  for(int t=0;t<400;t++){s.tick++;for(int i=0;i<s.fishCount;i++){s.moveFish(s.fish[i]);const SeaFish&f=s.fish[i];CHECK(f.x>=-40&&f.x<=FieldW+40&&f.y>=0&&f.y<=MaxDepth,"fish stays in sea");}}}
 // ---- 掛かる数の上限（段ごと）。針は触れた魚を全部は掛けられない
 for(int lv=0;lv<=6;lv++){int cap=effects({uint8_t(lv),0}).catchCap;CHECK(cap==kCap[lv],"cap table");
  for(uint64_t k=0;k<30;k++){auto r=play(100+k,{uint8_t(lv),0});CHECK(int(r.catches)<=cap,"catches within cap");}}
 {int m1=0;for(uint64_t k=0;k<60;k++){m1=std::max<int>(m1,int(play(k,{0,0}).catches));}CHECK(m1==1,"level 0 hooks exactly one");}
 {int m=0;for(uint64_t k=0;k<80;k++)m=std::max<int>(m,int(play(k,{6,0}).catches));CHECK(m>3,"max line hooks several");}
 // 針の周りの全部に触れても、上限で止まる（試験用に魚を針の周りへ並べる）
 {Session s;s.start(5,{2,0});s.hy=100;s.hx=160;s.phase=Phase::Reel;for(int i=0;i<s.fishCount;i++){s.fish[i].motion=0;s.fish[i].vx=0;s.fish[i].x=160;s.fish[i].y=100;}
  s.step(0);CHECK(s.hookedCount==3,"cap 3 holds");int h=0;for(int i=0;i<s.fishCount;i++)h+=s.fish[i].hooked;CHECK(h==3,"only cap hooked");}
 // ---- コンボ: 窓の内で続け、空けると 1 に戻る・落ちた魚は 0 に戻す
 {Session s;s.start(9,{6,0});s.phase=Phase::Splash;s.phaseTick=0;s.hookedCount=6;for(int i=0;i<6;i++){auto&c=s.hooked[i];c=Hooked{};c.value=100;c.launch=0;c.state=1;c.species=0;c.kind=0;}
  s.tick=100;CHECK(s.tap()&&s.combo==1,"first pop");s.tick=104;CHECK(s.tap()&&s.combo==2,"combo continues");s.tick=106;CHECK(s.tap()&&s.combo==3,"combo 3");
  s.tick=200;CHECK(s.tap()&&s.combo==1,"combo resets after gap");CHECK(s.bestCombo==3,"best combo");
  uint64_t before=s.coins;s.tick=201;s.tap();CHECK(s.coins-before>100,"combo pays more");}
 {Levels lv{0,0};Session a;a.start(11,lv);a.phase=Phase::Splash;a.hookedCount=2;for(int i=0;i<2;i++){auto&c=a.hooked[i];c=Hooked{};c.value=100;c.state=1;}
  a.tick=10;a.tap();uint64_t first=a.coins;a.tick=12;a.tap();CHECK(a.coins-first>first,"second pop worth more than first (combo 2)");}
 // 弾かなければ落ちて、そのまま入る（コンボなし）
 {auto t=play(21,{4,0},3),n=play(21,{4,0},0);CHECK(t.catches==n.catches,"same catches");if(t.catches>1)CHECK(t.coins>n.coins,"tapping beats waiting");CHECK(n.popped==0,"no taps no pops");CHECK(n.coins>0||n.catches==0,"landed fish still pay");}
 // ---- 強化の効果
 {auto e0=effects({0,0}),e6=effects({6,6});CHECK(e6.catchCap>e0.catchCap&&e6.hookRadius>e0.hookRadius&&e6.depthCap>e0.depthCap&&e6.slip==1&&e0.slip==0&&e6.sellPermille>e0.sellPermille&&e6.comboStep>e0.comboStep&&e6.comboWindow>e0.comboWindow,"upgrades strengthen");
  for(int l=0;l<6;l++){CHECK(upgradeCost(0,l)<upgradeCost(0,l+1<6?l+1:l)||l==5,"line costs rise");CHECK(upgradeCost(1,l)>0,"market cost");}
  CHECK(upgradeCost(0,6)==0,"no cost past max");
  double avg0=0,avg6=0;for(uint64_t k=0;k<80;k++){avg0+=double(play(k,{0,0}).coins);avg6+=double(play(k,{6,6}).coins);}CHECK(avg6>avg0*20,"max tree earns at least 20x");
  double m0=0,m3=0;for(uint64_t k=0;k<80;k++){m0+=double(play(k,{2,0}).coins);m3+=double(play(k,{2,5}).coins);}CHECK(m3>m0*2.5,"market multiplies pay");}
 // ---- 1 投の長さ（ボットで 45 秒以内）
 {int worst=0;for(uint64_t k=0;k<200;k++)for(int lv:{0,3,6}){int t=0;play(k,{uint8_t(lv),uint8_t(lv)},3,Bonus{},Env{},&t);worst=std::max(worst,t);}CHECK(worst*TickMs<=45000,"a cast is within 45 s");std::printf("  longest cast %.1f s\n",worst*TickMs/1000.0);}
 // ---- すべり針: 最初に触れた魚を 1 回すり抜ける
 {Session s;s.start(3,{6,0});s.hx=160;s.hy=100;for(int i=0;i<s.fishCount;i++){s.fish[i].x=-500;}s.fish[0].x=160;s.fish[0].y=100;s.fish[0].motion=0;s.fish[0].vx=0;s.slipLeft=1;s.step(0);CHECK(s.phase==Phase::Drop&&s.hookedCount==0&&s.fish[0].slipped,"slip hook passes first fish");}
 // ---- 外からの補正（Bonus）と海の事情（Env）。F2・スキルの口
 {Levels lv{2,2};auto base=effects(lv);Bonus b;b.cap=5;b.radius=3;b.sellPermille=500;b.comboStep=50;b.xpPermille=500;auto e=effects(lv,b);
  CHECK(e.catchCap==base.catchCap+5&&e.hookRadius==base.hookRadius+3&&e.sellPermille==base.sellPermille+500&&e.comboStep==base.comboStep+50&&e.xpPermille==1500,"bonus is summed in effects()");
  Bonus y;y.yieldPermille=2000;uint64_t c1=0,c2=0;for(uint64_t k=0;k<30;k++){c1+=play(k,lv).coins;c2+=play(k,lv,3,y).coins;}CHECK(c2==c1*2,"yield multiplier scales a cast");
  Env none;none.seaLeft=0;for(uint64_t k=0;k<30;k++)CHECK(play(k,{6,6},3,Bonus{},none).catches==0,"empty sea catches nothing");
  Env two;two.seaLeft=2;int mx=0;for(uint64_t k=0;k<30;k++)mx=std::max<int>(mx,int(play(k,{6,6},3,Bonus{},two).catches));CHECK(mx<=2,"sea limit caps catches");
  Env rich;rich.spawnPermille=3000;Session a,b2;a.start(4,{0,0});b2.start(4,{0,0},Bonus{},rich);CHECK(b2.fishCount>a.fishCount,"spawn permille adds fish");
  Env chest;chest.chestPermille=1000;Session cs;cs.start(4,{0,0},Bonus{},chest);int chests=0;for(int i=0;i<cs.fishCount;i++)chests+=cs.fish[i].chest;CHECK(chests==3,"a chest per layer");
  uint32_t seen=0;for(uint64_t k=0;k<200&&!seen;k++){auto r=play(k,{6,0},3,Bonus{},chest);seen+=r.chests;}CHECK(seen>0,"chests can be caught");}
 // ---- 経験（1 投ごと）
 {auto r=play(5,{6,6});CHECK(r.xp>=r.catches,"xp counts");auto q=play(5,{0,0});CHECK(r.xp>=q.xp,"stronger cast yields at least as much xp");Bonus x;x.xpPermille=1000;CHECK(play(5,{6,6},3,x).xp==r.xp*2||r.xp<2,"xp bonus");}
 // ---- 短い単位
 {struct C{uint64_t v;const char*t;int u;}cs[]={{0,"0",0},{9999,"9999",0},{10000,"1.0",1},{12345,"1.2",1},{99999,"9.9",1},{100000,"10",1},{350000,"35",1},{99990000,"9999",1},{100000000,"1.0",2},{140000000,"1.4",2},{12345678901,"123",2},{1000000000000ULL,"1.0",3},{20000000000000000ULL,"2.0",4},{~uint64_t(0),"1844",4}};
  for(auto&c:cs){auto s=shortNum(c.v);if(std::strcmp(s.text,c.t)||s.unit!=c.u){std::printf("FAIL shortNum(%llu)=%s/%d want %s/%d\n",(unsigned long long)c.v,s.text,s.unit,c.t,c.u);return 1;}}}
 // ---- ゲームとの結び付き: 結果は 1 回だけお金・図鑑・在庫へ入る。強化を買える
 {Game g;g.openFishing();CHECK(g.scene==Scene::Fishing&&g.fishIdle(),"opened");CHECK(!g.upgradeFish(0),"cannot afford");
  g.permanent.fishGold=100;CHECK(g.upgradeFish(0)&&g.permanent.fishLine==1&&g.permanent.fishGold==40,"buy line 1");CHECK(!g.upgradeFish(1),"market 1 costs 80");
  uint64_t gold=g.permanent.fishGold;
  CHECK(g.castLine()&&!g.fishIdle()&&!g.castLine()&&!g.upgradeFish(0),"cannot cast twice or buy mid-cast");
  for(int j=0;j<4000&&!g.fishIdle();j++){g.fishTick(j%50<25?-1:1);g.fishTap();}CHECK(g.fishIdle()&&g.fs.settled,"cast finished");
  uint64_t after=g.permanent.fishGold;CHECK(after==gold+g.lastFish.coins&&g.permanent.fishEarned==g.lastFish.coins&&g.permanent.fishCaught==g.lastFish.catches,"gold added once");
  for(int j=0;j<10;j++)g.fishTick(0);CHECK(g.permanent.fishGold==after,"settle only once");CHECK(g.lastFishXp==g.lastFish.xp,"xp exposed");
  g.permanent.fishLine=6;g.permanent.fishMarket=6;CHECK(!g.upgradeFish(0)&&!g.upgradeFish(1),"max level stops");
  Game h;h.openFishing();h.permanent.fishGold=~uint64_t(0);h.castLine();for(int j=0;j<4000&&!h.fishIdle();j++){h.fishTick(j%50<25?-1:1);h.fishTap();}CHECK(h.permanent.fishGold==~uint64_t(0),"gold saturates");
  g.next();CHECK(g.scene==Scene::Harbor,"back to harbor");}
 // ---- 保存の移行
 {Campaign c;c.fishLine=4;c.fishMarket=3;c.fishGold=1234567890123ULL;c.fishEarned=9999999999999ULL;c.fishCaught=424242;c.coins=77;
  auto r=encode(c,500);Campaign d;uint32_t n=0;CHECK(decode(r,d,n)&&n==500&&d.fishLine==4&&d.fishMarket==3&&d.fishGold==c.fishGold&&d.fishEarned==c.fishEarned&&d.fishCaught==424242&&d.coins==77,"V14 round trip");
  // V15: 潜水の装備 rig。古い保存（V14・journal V3）の gear[4] を rigFromLegacy で換算して読む
 {Campaign c;c.coins=77;c.gear={2,2,1,2};c.rig=dive3::rigFromLegacy(c.gear);c.rig[dive3::R_TANK]=4;c.rig[dive3::R_AUTO]=2;
  auto r=encode(c,600);Campaign d;uint32_t n=0;
  CHECK(decode(r,d,n)&&n==600&&d.rig==c.rig&&d.rig[dive3::R_TANK]==4&&d.rig[dive3::R_AUTO]==2&&d.coins==77,"V15 round trip（装備の段）");
  auto bad=r;bad[236+dive3::R_FIN]=dive3::rigMax(dive3::R_FIN)+1;put(bad,245,checksum(bad.data(),245),4);CHECK(!decode(bad,d,n),"V15: 上限を超えた装備の段は断る");
  // 旧い V14（装備なし・gear だけ）: フィン 2→推進 2・泡発生器 2→泡の節約 2・かご 1→かご 1・耐圧殻 2→呼吸器 2。新しい段（空気筒・ライト・泡の力・距離・自動帰還）は 0
  Campaign o;o.coins=55;o.gear={2,2,1,2};auto r14=encodeV14(o,599);Campaign e;
  CHECK(decode(r14,e,n)&&n==599&&e.gear==o.gear&&e.coins==55,"V14 の保存が読める");
  CHECK(e.rig[dive3::R_FIN]==2&&e.rig[dive3::R_THRIFT]==2&&e.rig[dive3::R_BASKET]==1&&e.rig[dive3::R_REG]==2&&e.rig[dive3::R_TANK]==0&&e.rig[dive3::R_LIGHT]==0&&e.rig[dive3::R_POWER]==0&&e.rig[dive3::R_REACH]==0&&e.rig[dive3::R_AUTO]==0,"V14 の旧い gear[4] は装備の段へ換算（新しい装備は 0）");
  // 旧い journal V3（244 バイト・V14 の中身）を保存の読み出し口から読める
  JournalV3 j3{};put(j3,0,JournalMagicV3,4);std::copy(r14.begin(),r14.end(),j3.begin()+4);put(j3,240,checksum(j3.data(),240),4);
  auto sl=inspectSlot(true,j3.data(),j3.size());CHECK(sl.valid&&sl.campaign.coins==55&&sl.campaign.rig[dive3::R_FIN]==2&&sl.campaign.rig[dive3::R_REG]==2&&sl.generation==599,"journal V3 の旧い保存を装備へ換算して読む");
  auto j4=encodeJournal(c,601);auto s4=inspectSlot(true,j4.data(),j4.size());CHECK(s4.valid&&s4.campaign.rig==c.rig&&s4.generation==601,"journal V5 は装備の段を保つ");
  {auto m=dive3::rigFromLegacy({9,9,9,9});bool ok=true;for(int k=0;k<dive3::R_COUNT;k++)if(m[size_t(k)]>dive3::rigMax(k))ok=false;CHECK(ok,"壊れた旧い gear も新しい上限に収まる");}
 }
 auto old=encodeV13(c,499);CHECK(decode(old,d,n)&&n==499&&d.fishLine==0&&d.fishMarket==0&&d.fishGold==0&&d.coins==77,"V13 (old) save reads with level 0");
  auto bad=r;bad[206]=7;put(bad,232,checksum(bad.data(),232),4);CHECK(!decode(bad,d,n),"level out of range rejected");
  bad=r;put(bad,208,~uint64_t(0),8);put(bad,232,checksum(bad.data(),232),4);CHECK(!decode(bad,d,n),"gold above earned rejected");
  bad=r;bad[100]^=1;CHECK(!decode(bad,d,n),"checksum");
  auto j=encodeJournal(c,501);CHECK(j.size()==267,"journal size");auto sl=inspectSlot(true,j.data(),j.size());CHECK(sl.valid&&sl.campaign.fishGold==c.fishGold&&sl.generation==501,"journal V5（V16 の記録）");
  JournalV2 j2{};put(j2,0,JournalMagicV2,4);std::copy(old.begin(),old.end(),j2.begin()+4);put(j2,210,checksum(j2.data(),210),4);auto s2=inspectSlot(true,j2.data(),j2.size());CHECK(s2.valid&&s2.campaign.fishLine==0&&s2.campaign.coins==77,"old journal (V2 envelope) reads");
  for(unsigned i=0;i<j.size();i+=7){auto x=j;x[i]^=1;CHECK(!inspectSlot(true,x.data(),x.size()).valid,"journal corruption");}
  JournalV1 j1{};auto v12=encodeV12(c,498);put(j1,0,JournalMagicV1,4);std::copy(v12.begin(),v12.end(),j1.begin()+4);put(j1,203,checksum(j1.data(),203),4);CHECK(inspectSlot(true,j1.data(),j1.size()).valid,"older journal reads");}
 std::puts("fishing2 ok");return 0;
}
