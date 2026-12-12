// 釣りの芯（include/chaos/fishing2.hpp）の試験。
// 目的: 決まった種で同じ結果になる・掛かる数に上限がある・コンボが数える・強化が効く・短い単位の表示・保存の移行（古い保存が読める）・F2 の口（外の補正・海の残り・宝箱・経験）が働く。
//   F2: 海の残りが減って 0 で止まり海の入れ替えで戻る・釣り尽くしの報酬が 1 回・天気と夜で湧きが変わる・6 層の動き・宝箱の中身の割合・寄せ餌の効果・保存 V17（V16 からの移行）・釣り尽くしまでの投数の見積もり。
//   F3: 星船の技術（枝 3）: 段ごとの効果・網でまとめて掛ける群れ（海の残りを超えない・1 回だけ売れる）・ウキの群れの放置の釣果（上限・端数の持ち越し・時計が無い時）・買うのに素材と部品が要る・保存 V18。
//       釣り合い: 段ごとの 1 投の匹数と、海を釣り尽くすまでの時間（1 投 30 秒・1 日 1 時間・放置込み）。全段で 7 日以内に届き、途中の段では届かない。
// 根拠: 画面・時計に頼らない純粋な決まりなので、host で 1 投ずつ再現できる。
#include "chaos/save_journal.hpp"
#include "tree_util.hpp"
#include "chaos/scenefx.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
using namespace chaos;using namespace chaos::fish2;
static dive3::RigLevels rigOf(const Campaign&d){const auto f=sk::computeFx(d.tree);dive3::RigLevels r{};for(int k=0;k<dive3::R_COUNT;k++)r[size_t(k)]=uint8_t(f.dive.lv[k]);r[dive3::R_AUTO]=f.rig[dive3::R_AUTO];return r;}   // 移行後の装備の段（ツリーから）
template<class R> static bool decM(const R&r,Campaign&c,uint32_t&n){const bool ok=decode(r,c,n);if(ok&&!std::is_same<R,Record>::value)migrateToTree(c);return ok;}   // 旧い記録は読んだあとスキルツリーへ移す（decodeStored と同じ）
namespace sk=chaos::sk;using chaos::sk::N_F0_0;using chaos::sk::N_F1_0;using chaos::sk::N_F2_0;using chaos::sk::N_F3_0;using chaos::sk::N_F0_1;using chaos::sk::N_F3_1;using chaos::sk::N_F0_5;using chaos::sk::N_F1_5;using chaos::sk::N_F2_5;using chaos::sk::N_F3_5;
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

 // =========================== F2 ===========================
 // ---- 海の魚の総数: 海のシードとバイオームの行で決まる。数十万〜数百万。同じ海は同じ数
 {uint32_t lo=~0u,hi=0;for(uint64_t k=0;k<2000;k++){uint8_t rows[4];for(int l=0;l<4;l++)rows[l]=uint8_t(dive3::biomeRow(mix(k),l)%5);uint32_t t=seaTotal(rows,mix(k));CHECK(t==seaTotal(rows,mix(k)),"sea total deterministic");lo=std::min(lo,t);hi=std::max(hi,t);}
  CHECK(lo>=500000&&hi<=3000000&&hi>lo+300000,"sea total spans hundreds of thousands to millions");std::printf("  sea total %u .. %u\n",lo,hi);
  uint8_t poor[4]{0,0,0,0},rich[4]{4,4,4,4};CHECK(seaTotal(rich,7)>seaTotal(poor,7),"richer biome rows hold more fish");}
 // ---- 残りが減り、0 で止まり、海の入れ替えで戻る・釣り尽くしの報酬は 1 回
 {Game g;g.openFishing();CHECK(g.permanent.fishSeaEpoch==g.permanent.epoch&&g.permanent.fishSeaTotal>0&&g.fishSeaLeft()==g.fishSeaTotal(),"opening fishing draws the sea's total");
  uint32_t total=g.fishSeaTotal();tt::setFishLv(g,6,3,-1,-1);
  uint32_t before=g.fishSeaLeft();auto cast=[&](Game&q){q.castLine();for(int j=0;j<4000&&!q.fishIdle();j++){q.fishTick(j%50<25?-1:1);q.fishTap();}};
  cast(g);CHECK(g.fishSeaLeft()==before-g.lastFish.fish&&g.lastFish.fish>0,"a cast takes its fish out of the sea");CHECK(g.fishSeaLeft()<total,"remaining drops");
  // 残りを 25 匹にして釣り続ける: 0 で止まり、それ以上は釣れない
  g.permanent.fishSeaLeft=25;auto mats0=g.permanent.mats;uint16_t parts0=g.permanent.parts;uint64_t seen=0;bool cleared=false;int casts=0;
  for(;casts<200&&g.fishSeaLeft()>0;casts++){cast(g);seen+=g.lastFish.fish;if(g.lastFishCleared)cleared=true;}
  CHECK(g.fishSeaLeft()==0&&seen==25,"the sea empties exactly");CHECK(cleared&&g.permanent.fishSeaCleared==1&&g.permanent.fishSeasCleared==1&&(g.permanent.fishTitles&1),"clearing records the title");
  uint32_t bundle=0;for(int k=0;k<4;k++)bundle+=g.permanent.mats[size_t(k)]-mats0[size_t(k)];CHECK(bundle>=150&&g.permanent.parts>parts0,"clearing pays a big bundle");
  auto matsAfter=g.permanent.mats;cast(g);CHECK(g.lastFish.fish==0&&g.lastFish.catches==0&&g.fishSeaLeft()==0&&!g.lastFishCleared,"an empty sea catches nothing and pays the bundle once");
  uint32_t sumAfter=0,sumBefore=0;for(int k=0;k<4;k++){sumAfter+=g.permanent.mats[size_t(k)];sumBefore+=matsAfter[size_t(k)];}CHECK(sumAfter==sumBefore,"no second reward");
  Session e;auto env0=makeEnv(6,0,false,0);e.start(1,{6,6,6},Bonus{},env0);CHECK(e.fishCount==0,"an empty sea has no fish on screen");
  // 海の入れ替え（epoch が進む）で新しい総数・清算の印も戻る
  g.next();g.permanent.epoch++;g.permanent.day=1;g.openFishing();CHECK(g.permanent.fishSeaCleared==0&&g.fishSeaLeft()==g.fishSeaTotal()&&g.fishSeaLeft()>25&&g.permanent.fishSeasCleared==1&&g.permanent.fishSeaEpoch==g.permanent.epoch,"a new sea refills the count (the record stays)");
  CHECK(g.fishSeaTotal()!=total||g.permanent.epoch>0,"new sea total drawn");}
 // 画面の魚も、残りが少ないと減る
 {for(uint64_t left=1;left<=5;left++){Session s;s.start(3,{6,0},Bonus{},makeEnv(6,0,false,left));int n=0;for(int i=0;i<s.fishCount;i++)n+=!s.fish[i].chest;CHECK(n<=int(left),"fish on screen never exceed the remainder");}}
 // ---- 天気と夜
 {for(int d=1;d<=7;d++)for(int t=0;t<3;t++)CHECK(weatherOfDay(d,t)==int(chaos::scenefx::weatherOf(d,t)),"weatherOfDay matches scenefx");
  for(int m=0;m<1440;m++){int a,b,k;chaos::scenefx::todState(m,a,b,k);CHECK(nightOfMinute(m)==(b==chaos::scenefx::T_NIGHT),"night matches scenefx tod");}CHECK(!nightOfMinute(-1),"invalid clock is day");
  auto stats=[&](int bait,int wx,bool night,int&count,int&maxV0,int&rare,int&glows,int&speed){count=maxV0=rare=glows=speed=0;int jump=0,sch=0;
   for(uint64_t k=0;k<60;k++){Session s;s.start(k+11,{6,0},Bonus{},makeEnv(bait,wx,night,~uint64_t(0)));count+=s.fishCount;
    for(int i=0;i<s.fishCount;i++){const SeaFish&f=s.fish[i];if(f.layer==0&&!f.chest)maxV0=std::max(maxV0,int(f.value));glows+=f.glow;if(f.motion==int(Motion::Jumper)){++jump;rare+=f.species==kRare[f.layer]||f.species==kRare[f.layer];}if(f.motion==int(Motion::School)){++sch;speed+=std::abs(f.vx);}}}
   speed=sch?speed*100/sch:0;rare=jump?rare*1000/jump:0;};
  int cC,vC,rC,gC,sC,cS,vS,rS,gS,sS,cH,vH,rH,gH,sH,cR,vR,rR,gR,sR,cN,vN,rN,gN,sN;
  stats(0,WxClear,false,cC,vC,rC,gC,sC);stats(0,WxStorm,false,cS,vS,rS,gS,sS);stats(0,WxHaze,false,cH,vH,rH,gH,sH);stats(0,WxRain,false,cR,vR,rR,gR,sR);stats(0,WxClear,true,cN,vN,rN,gN,sN);
  std::printf("  fish on screen: clear %d storm %d | rare permille clear %d haze %d | school speed x100 clear %d rain %d | glow night %d day %d\n",cC/60,cS/60,rC,rH,sC,sR,gN,gC);
  CHECK(cS*10>=cC*15,"storm spawns at least 1.5x as many fish");CHECK(vS>vC,"storm lifts higher-value (deeper) fish into the shallows");
  CHECK(rH>rC*1.5,"haze makes rare fish likelier");CHECK(sR>sC*1.6,"rain makes schools faster");CHECK(gN>gC&&gN>=60*3,"night adds glowing fish on every layer");CHECK(gC==0,"no glowing fish by day in the shallow three layers");
  // 嵐でも値は魚の層のまま（浅く上がった魚は高く売れる）: 層 0 に値が 100 を超える魚がいる
  CHECK(vS>=50,"a lifted deep fish keeps its deep value");}
 // ---- 6 層と動きの癖
 {Session a;a.start(5,{6,0});for(int i=0;i<a.fishCount;i++)CHECK(a.fish[i].layer<3,"three layers without bait");
  uint32_t layerSeen=0,motions=0;int cap=0;for(uint64_t k=0;k<30;k++){Session s;s.start(k,{6,0},Bonus{},makeEnv(6,WxStorm,true,~uint64_t(0)));CHECK(s.fishCount<=MaxFish,"fish count within draw budget");cap=std::max(cap,s.fishCount);
   for(int i=0;i<s.fishCount;i++){layerSeen|=1u<<s.fish[i].layer;motions|=1u<<s.fish[i].motion;CHECK(s.fish[i].layer<6&&s.fish[i].y>=0&&s.fish[i].y<=MaxDepth,"layer fields");}}
  CHECK(layerSeen==63&&motions==63,"all six layers and all six motions appear");std::printf("  most fish on screen (storm+night, 6 layers) %d of %d\n",cap,MaxFish);
  // 結晶ウニ: 消えて別の所へ出る・消えている間は掛からない
  {Session s;s.start(9,{6,0},Bonus{},makeEnv(6,WxClear,false,~uint64_t(0)));int u=-1;for(int i=0;i<s.fishCount;i++)if(s.fish[i].motion==int(Motion::Urchin)){u=i;break;}CHECK(u>=0,"urchin exists");
   std::set<int> xs;bool hid=false,vis=false;for(int t=0;t<600;t++){s.tick++;s.moveFish(s.fish[u]);SeaFish&f=s.fish[u];if(f.hidden)hid=true;else{vis=true;xs.insert(f.x/20);}
    if(f.hidden){s.hx=f.x;s.hy=f.y;CHECK(!s.touches(f),"a vanished urchin cannot be hooked");}}
   CHECK(hid&&vis&&xs.size()>=4,"urchin vanishes and reappears elsewhere");}
  // 回路エイ: 針が寄ると横へ逃げる。壁際では逃げ場がなく掛かる
  {Session s;s.start(9,{6,0},Bonus{},makeEnv(6,WxClear,false,~uint64_t(0)));int r=-1;for(int i=0;i<s.fishCount;i++)if(s.fish[i].motion==int(Motion::Ray)){r=i;break;}CHECK(r>=0,"ray exists");
   SeaFish&f=s.fish[r];f.x=160;f.vx=0;s.phase=Phase::Drop;s.hx=150;s.hy=f.y;for(int t=0;t<20;t++)s.moveFish(f);CHECK(f.x>200,"ray flees the hook");
   f.x=FieldW-12;s.hx=FieldW-40;for(int t=0;t<10;t++)s.moveFish(f);CHECK(f.x==FieldW-12&&s.touches(f)==(std::abs(f.x-s.hx)<=s.fx.hookRadius+16),"cornered ray stays where the hook can reach it");
   f.x=100;s.phase=Phase::Ready;s.hx=100;f.vx=2;int x0=f.x;s.moveFish(f);CHECK(f.x==x0+2,"ray cruises when no line is down");}
  // 大物: 通った群れの魚は散る（向きを変えて速く）。しばらくして元の速さへ
  {Session s;s.start(9,{6,0},Bonus{},makeEnv(6,WxStorm,false,~uint64_t(0)));int b=-1,f=-1;for(int i=0;i<s.fishCount;i++){if(b<0&&s.fish[i].motion==int(Motion::Brute))b=i;}for(int i=0;i<s.fishCount;i++)if(s.fish[i].motion==int(Motion::School)){f=i;break;}CHECK(b>=0&&f>=0,"brute and school exist");
   SeaFish&B=s.fish[b];SeaFish&F=s.fish[f];B.x=160;B.y=F.y=100;B.baseY=100;B.vx=0;F.x=165;F.vx=-1;F.period=1;s.scatterPass();CHECK(F.scatter>0&&F.vx==3,"school fish scatter from a brute");
   B.x=-500;for(int t=0;t<20;t++)s.moveFish(F);CHECK(F.scatter==0&&std::abs(F.vx)==1,"the school calms down after the brute passes");}
  // 光る魚: 深い層に常にいる・夜は浅い層にも
  {int deepGlow=0;Session s;s.start(2,{6,0},Bonus{},makeEnv(6,WxClear,false,~uint64_t(0)));for(int i=0;i<s.fishCount;i++)if(s.fish[i].glow){CHECK(s.fish[i].layer>=4,"daytime glow fish live in the deep layers");++deepGlow;}CHECK(deepGlow>=2,"glow fish in the deep layers");}}
 // ---- 宝箱の中身の割合（素材 8 割・部品 2 割・素材は星船合金 35・データ結晶 25・冷却材 25・生体ゲル 15）
 {int kinds[5]{};int n=0;for(uint64_t k=0;k<400;k++){Env en=makeEnv(0,WxClear,false,~uint64_t(0));en.chestPermille=1000;Session s;s.start(k,{6,0},Bonus{},en);s.fx.catchCap=64;
   for(int i=0;i<s.fishCount;i++)if(s.fish[i].chest){SeaFish c=s.fish[i];c.hooked=false;s.hookedCount=0;s.hookFish(c);const Hooked&h=s.hooked[0];CHECK(h.chest&&h.lootN>=1&&h.lootKind<=ChestLootParts,"chest loot is set when hooked");++kinds[h.lootKind];++n;}}
  CHECK(n>=1000,"enough chests sampled");int mats=kinds[0]+kinds[1]+kinds[2]+kinds[3];
  std::printf("  chest loot (n=%d): mats %.1f%% parts %.1f%% | alloy %.0f%% data %.0f%% coolant %.0f%% gel %.0f%%\n",n,100.0*mats/n,100.0*kinds[4]/n,100.0*kinds[0]/mats,100.0*kinds[1]/mats,100.0*kinds[2]/mats,100.0*kinds[3]/mats);
  CHECK(std::abs(mats*100/n-80)<=4&&std::abs(kinds[0]*100/mats-35)<=5&&std::abs(kinds[1]*100/mats-25)<=5&&std::abs(kinds[2]*100/mats-25)<=5&&std::abs(kinds[3]*100/mats-15)<=5,"chest loot split");
  // 釣り上げた宝箱の中身は結果に合計される
  uint32_t chestsSeen=0;for(uint64_t k=0;k<300&&chestsSeen<5;k++){Env en=makeEnv(0,WxClear,false,~uint64_t(0));en.chestPermille=1000;auto r=play(k,{6,0},3,Bonus{},en);if(r.chests){chestsSeen+=r.chests;uint32_t m=r.mats[0]+r.mats[1]+r.mats[2]+r.mats[3]+r.parts;CHECK(m>=r.chests,"every chest yields something");}}
  CHECK(chestsSeen>0,"chests are caught and counted in the result");}
 // ---- 寄せ餌（枝 3）
 {CHECK(Branches==4&&upgradeCost(2,0)==150&&upgradeCost(2,5)==2500000&&upgradeCost(2,6)==0,"bait costs");
  for(int l=1;l<=6;l++){Bait a=baitOf(l-1),b=baitOf(l);CHECK(b.spawn>=a.spawn&&b.school>=a.school&&b.rare>=a.rare&&b.chest>=a.chest&&b.layers>=a.layers,"bait only ever helps");}
  CHECK(baitOf(0).layers==3&&baitOf(2).layers==3&&baitOf(3).layers==5&&baitOf(6).layers==6,"layers open at bait 3 and 6");CHECK(baitOf(1).spawn>baitOf(0).spawn&&baitOf(2).school>baitOf(1).school&&baitOf(4).rare>baitOf(3).rare&&baitOf(5).chest>baitOf(4).chest,"bait steps 1/2/4/5");
  auto avg=[&](int bait,auto f){double t=0;for(uint64_t k=0;k<80;k++){Session s;s.start(k+40,{6,0,uint8_t(bait)},Bonus{},makeEnv(bait,WxClear,false,~uint64_t(0)));t+=f(s);}return t/80;};
  double n0=avg(0,[](const Session&s){return double(s.fishCount);}),n1=avg(1,[](const Session&s){return double(s.fishCount);}),n2=avg(2,[](const Session&s){return double(s.fishCount);});
  CHECK(n1>n0&&n2>n1,"spawn and school size add fish");
  double c0=avg(4,[](const Session&s){int c=0;for(int i=0;i<s.fishCount;i++)c+=s.fish[i].chest;return double(c);}),c5=avg(5,[](const Session&s){int c=0;for(int i=0;i<s.fishCount;i++)c+=s.fish[i].chest;return double(c);});CHECK(c5>c0*1.4,"bait 5 raises chests");
  double r3=avg(3,[](const Session&s){int r=0,j=0;for(int i=0;i<s.fishCount;i++)if(s.fish[i].motion==int(Motion::Jumper)){++j;r+=s.fish[i].species==kRare[s.fish[i].layer];}return j?100.0*r/j:0;}),r4=avg(4,[](const Session&s){int r=0,j=0;for(int i=0;i<s.fishCount;i++)if(s.fish[i].motion==int(Motion::Jumper)){++j;r+=s.fish[i].species==kRare[s.fish[i].layer];}return j?100.0*r/j:0;});CHECK(r4>r3*1.5,"bait 4 raises rare fish");
  {Session s;s.start(1,{6,0,2},Bonus{},makeEnv(2,0,false,~uint64_t(0)));for(int i=0;i<s.fishCount;i++)CHECK(s.fish[i].layer<3,"bait 2 keeps three layers");Session t;t.start(1,{6,0,3},Bonus{},makeEnv(3,0,false,~uint64_t(0)));int deep=0;for(int i=0;i<t.fishCount;i++)deep+=t.fish[i].layer>=3;CHECK(deep>0,"bait 3 opens new layers");}
  // 買う: お金・段・上限
  Game g;g.openFishing();const uint64_t pb=sk::priceOf(N_F2_0,0);tt::own(g,N_F2_0,0);g.permanent.coins=pb-1;CHECK(!tt::buy(g,N_F2_0)&&g.skillFx().fishLv.bait==0,"cannot afford bait");g.permanent.coins=pb+150;CHECK(tt::buy(g,N_F2_0)&&g.skillFx().fishLv.bait==1&&g.permanent.coins==150,"buy bait 1");
  tt::setFishLv(g,-1,-1,6,-1);g.permanent.coins=~uint64_t(0);CHECK(!tt::buy(g,N_F2_5+1),"bait maxes out (no seventh cell)");
  tt::setFishLv(g,-1,-1,6,-1);g.castLine();CHECK(g.fishEnv.layers==6&&g.fishEnv.chestPermille==baitOf(6).chest,"castLine builds the env from the bait");
  Game w;w.permanent.day=7;w.openFishing();w.castLine();CHECK(w.fishEnv.weather==WxStorm&&w.fishEnv.spawnPermille==2000,"day 7 is a storm in the env");
  Game nt;nt.now=chaos::ClockMin+((20*60-9*60)*60);nt.permanent.day=1;nt.openFishing();nt.castLine();CHECK(nt.fishEnv.night==(chaos::validClock(nt.now)&&nightOfMinute(int(((nt.now+9*3600)/60)%1440))),"night follows the device clock");
  Game dn;dn.now=0;dn.openFishing();dn.castLine();CHECK(!dn.fishEnv.night,"no valid clock means day");}
 // ---- 保存 V17: 往復・V16（古い保存）からの移行・不正な値は断る
 {Campaign c;c.coins=77;c.fishSeaEpoch=3;c.epoch=3;c.fishSeaTotal=1234567;c.fishSeaLeft=999999;c.fishBait=4;c.mats={1,22,333,4444};c.fishSeasCleared=2;c.fishTitles=1;c.fishSeaCleared=0;c.fishLine=5;
  auto r=encodeV17(c,700);Campaign d;uint32_t n=0;CHECK(r.size()==288&&decM(r,d,n)&&n==700&&d.fishSeaEpoch==3&&d.fishSeaTotal==1234567&&d.fishSeaLeft==999999&&sk::computeFx(d.tree).fishLv.bait==4&&d.mats==c.mats&&d.fishSeasCleared==2&&d.fishTitles==1&&d.fishSeaCleared==0&&sk::computeFx(d.tree).fishLv.line==5&&d.coins==77,"V17 round trip");
  Campaign z;z.fishSeaEpoch=3;z.fishSeaTotal=10;z.fishSeaLeft=0;z.fishSeaCleared=1;z.fishSeasCleared=1;z.fishTitles=1;auto rz=encodeV17(z,1);CHECK(decM(rz,d,n)&&d.fishSeaCleared==1&&d.fishSeaLeft==0,"cleared sea round trip");
  auto old=encodeV16(c,699);Campaign e;CHECK(decM(old,e,n)&&n==699&&e.coins==77&&sk::computeFx(e.tree).fishLv.line==5,"V16 reads");
  CHECK(e.fishSeaEpoch==0xffffffffu&&e.fishSeaTotal==0&&e.fishSeaLeft==0&&sk::computeFx(e.tree).fishLv.bait==0&&(e.mats[0]|e.mats[1]|e.mats[2]|e.mats[3])==0&&e.fishTitles==0&&e.fishSeasCleared==0,"V16: the sea is redrawn later, materials and bait start at 0");
  {Game g;g.permanent=e;g.permanent.epoch=3;g.openFishing();CHECK(g.permanent.fishSeaEpoch==3&&g.fishSeaLeft()==g.fishSeaTotal()&&g.fishSeaTotal()>400000,"a V16 save draws its sea on first use");}
  auto bad=r;bad[283]=7;put(bad,284,checksum(bad.data(),284),4);CHECK(!decM(bad,d,n),"V17: bait out of range rejected");
  bad=r;put(bad,267,2000000,4);put(bad,284,checksum(bad.data(),284),4);CHECK(!decM(bad,d,n),"V17: remainder above total rejected");
  bad=r;put(bad,275,10000,2);put(bad,284,checksum(bad.data(),284),4);CHECK(!decM(bad,d,n),"V17: too many materials rejected");
  bad=r;bad[271]=1;put(bad,284,checksum(bad.data(),284),4);CHECK(!decM(bad,d,n),"V17: cleared with fish left rejected");
  bad=r;put(bad,263,17000000,4);put(bad,267,0,4);put(bad,284,checksum(bad.data(),284),4);CHECK(!decM(bad,d,n),"V17: absurd total rejected");
  bad=r;bad[260]^=1;CHECK(!decM(bad,d,n),"V17: checksum");
  Campaign cj=c;cj.fishBait=cj.fishLine=0;sk::setFishChains(cj.tree,5,0,4,0);sk::grantAncestors(cj.tree);auto jn=encodeJournal(cj,702);auto sn=inspectSlot(true,jn.data(),jn.size());CHECK(sn.valid&&sn.campaign.mats==c.mats&&sk::computeFx(sn.campaign.tree).fishLv.bait==4&&sn.generation==702,"journal V6 keeps the F2 fields");
  JournalV5 j5{};put(j5,0,JournalMagicV5,4);std::copy(old.begin(),old.end(),j5.begin()+4);put(j5,263,checksum(j5.data(),263),4);auto s5=inspectSlot(true,j5.data(),j5.size());CHECK(s5.valid&&s5.campaign.coins==77&&sk::computeFx(s5.campaign.tree).fishLv.bait==0&&s5.generation==699,"journal V5（V16 の記録）が読める");
  for(unsigned i=0;i<jn.size();i+=7){auto x=jn;x[i]^=1;CHECK(!inspectSlot(true,x.data(),x.size()).valid,"journal V6 corruption");}
  CHECK(decodeStored(old.data(),old.size(),e,n)&&decodeStored(r.data(),r.size(),e,n),"bare records of both sizes are read");}
 // ---- 釣り尽くすのにかかる投数の見積もり（試験の出力。強化の段ごと・ボットの平均）。海の総数は平均 約 120 万匹。F2 の木だけでは釣り尽くせない（1 投の上限は 20 匹）。F3 の星船の技術で 1 投 数千〜数十万匹へ
 {const double total=1200000.0;std::printf("  casts to empty a 1.2M sea (bot, clear weather; line level / bait):\n");
  for(int bait:{0,6})for(int lv=0;lv<=6;lv+=(lv==0?3:lv==3?3:1)){double fish=0,secs=0;int N=120;for(uint64_t k=0;k<uint64_t(N);k++){int t=0;auto r=play(k,{uint8_t(lv),0,uint8_t(bait)},3,Bonus{},makeEnv(bait,WxClear,false,~uint64_t(0)),&t);fish+=r.fish;secs+=t*TickMs/1000.0;}fish/=N;secs/=N;
    std::printf("    line %d bait %d: %.2f fish/cast, %.1f s/cast -> %.0f casts = %.0f hours\n",lv,bait,fish,secs,fish>0?total/fish:0,fish>0?total/fish*secs/3600:0);CHECK(fish>0,"some fish each cast");}
  std::printf("    ceiling at the catch cap (20/cast, 25 s): %.0f casts = %.0f hours; to clear in 7 days at 1 h/day (~%.0f casts) a cast must take ~%.0f fish\n",total/20,total/20*25/3600,7*3600/25.0,total/(7*3600/25.0));}
 // ---- 短い単位
 {struct C{uint64_t v;const char*t;int u;}cs[]={{0,"0",0},{9999,"9999",0},{10000,"1.0",1},{12345,"1.2",1},{99999,"9.9",1},{100000,"10",1},{350000,"35",1},{99990000,"9999",1},{100000000,"1.0",2},{140000000,"1.4",2},{12345678901,"123",2},{1000000000000ULL,"1.0",3},{20000000000000000ULL,"2.0",4},{~uint64_t(0),"1844",4}};
  for(auto&c:cs){auto s=shortNum(c.v);if(std::strcmp(s.text,c.t)||s.unit!=c.u){std::printf("FAIL shortNum(%llu)=%s/%d want %s/%d\n",(unsigned long long)c.v,s.text,s.unit,c.t,c.u);return 1;}}}
 // ---- ゲームとの結び付き: 結果は 1 回だけお金・図鑑・在庫へ入る。強化を買える
 {Game g;g.openFishing();CHECK(g.scene==Scene::Fishing&&g.fishIdle(),"opened");const uint64_t p0=sk::priceOf(N_F0_0,0);tt::own(g,N_F0_0,0);CHECK(!tt::buy(g,N_F0_0),"cannot afford");
  g.permanent.coins=p0+60;CHECK(tt::buy(g,N_F0_0)&&g.skillFx().fishLv.line==1&&g.permanent.coins==60,"buy line 1");CHECK(!tt::buy(g,N_F1_0),"market 1 costs more");
  uint64_t gold=g.permanent.coins;
  CHECK(g.castLine()&&!g.fishIdle()&&!g.castLine()&&!tt::buy(g,N_F0_1),"cannot cast twice or buy mid-cast");
  for(int j=0;j<4000&&!g.fishIdle();j++){g.fishTick(j%50<25?-1:1);g.fishTap();}CHECK(g.fishIdle()&&g.fs.settled,"cast finished");
  uint64_t after=g.permanent.coins;CHECK(after==gold+g.lastFish.coins&&g.permanent.fishEarned==g.lastFish.coins&&g.permanent.fishCaught==g.lastFish.catches,"gold added once");
  for(int j=0;j<10;j++)g.fishTick(0);CHECK(g.permanent.coins==after,"settle only once");
  tt::setFishLv(g,6,6,-1,-1);g.permanent.coins=~uint64_t(0);CHECK(!tt::buy(g,N_F0_5+1)&&!tt::buy(g,N_F1_5+1),"max level stops");
  Game h;h.openFishing();h.permanent.coins=~uint64_t(0);h.castLine();for(int j=0;j<4000&&!h.fishIdle();j++){h.fishTick(j%50<25?-1:1);h.fishTap();}CHECK(h.permanent.coins==~uint64_t(0),"gold saturates");
  g.next();CHECK(g.scene==Scene::Harbor,"back to harbor");}
 // ---- 保存の移行
 {Campaign c;c.fishLine=4;c.fishMarket=3;c.fishGold=1234567890123ULL;c.fishEarned=9999999999999ULL;c.fishCaught=424242;c.coins=77;
  auto r=encodeV21(c,500);Campaign d;uint32_t n=0;CHECK(decM(r,d,n)&&n==500&&sk::computeFx(d.tree).fishLv.line==4&&sk::computeFx(d.tree).fishLv.market==3&&d.coins==77+c.fishGold&&d.fishEarned==c.fishEarned&&d.fishCaught==424242,"V14 round trip");
  // V15: 潜水の装備 rig。古い保存（V14・journal V3）の gear[4] を rigFromLegacy で換算して読む
 {Campaign c;c.coins=77;c.gear={2,2,1,2};c.rig=dive3::rigFromLegacy(c.gear);c.rig[dive3::R_TANK]=4;c.rig[dive3::R_AUTO]=2;
  auto r=encodeV21(c,600);Campaign d;uint32_t n=0;
  CHECK(decM(r,d,n)&&n==600&&rigOf(d)==c.rig&&rigOf(d)[dive3::R_TANK]==4&&rigOf(d)[dive3::R_AUTO]==2&&d.coins==77,"V15 round trip（装備の段）");
  auto bad=r;bad[236+dive3::R_FIN]=dive3::rigMax(dive3::R_FIN)+1;put(bad,245,checksum(bad.data(),245),4);CHECK(!decM(bad,d,n),"V15: 上限を超えた装備の段は断る");
  // 旧い V14（装備なし・gear だけ）: フィン 2→推進 2・泡発生器 2→泡の節約 2・かご 1→かご 1・耐圧殻 2→呼吸器 2。新しい段（空気筒・ライト・泡の力・距離・自動帰還）は 0
  Campaign o;o.coins=55;o.gear={2,2,1,2};auto r14=encodeV14(o,599);Campaign e;
  CHECK(decM(r14,e,n)&&n==599&&e.gear==o.gear&&e.coins==55,"V14 の保存が読める");
  CHECK(rigOf(e)[dive3::R_FIN]==2&&rigOf(e)[dive3::R_THRIFT]==2&&rigOf(e)[dive3::R_BASKET]==1&&rigOf(e)[dive3::R_REG]==2&&rigOf(e)[dive3::R_TANK]==0&&rigOf(e)[dive3::R_LIGHT]==0&&rigOf(e)[dive3::R_POWER]==0&&rigOf(e)[dive3::R_REACH]==0&&rigOf(e)[dive3::R_AUTO]==0,"V14 の旧い gear[4] は装備の段へ換算（新しい装備は 0）");
  // 旧い journal V3（244 バイト・V14 の中身）を保存の読み出し口から読める
  JournalV3 j3{};put(j3,0,JournalMagicV3,4);std::copy(r14.begin(),r14.end(),j3.begin()+4);put(j3,240,checksum(j3.data(),240),4);
  auto sl=inspectSlot(true,j3.data(),j3.size());CHECK(sl.valid&&sl.campaign.coins==55&&rigOf(sl.campaign)[dive3::R_FIN]==2&&rigOf(sl.campaign)[dive3::R_REG]==2&&sl.generation==599,"journal V3 の旧い保存を装備へ換算して読む");
  Campaign cj4=c;cj4.rig={};sk::setRigLevels(cj4.tree,c.rig);sk::grantAncestors(cj4.tree);auto j4=encodeJournal(cj4,601);auto s4=inspectSlot(true,j4.data(),j4.size());CHECK(s4.valid&&rigOf(s4.campaign)==c.rig&&s4.generation==601,"journal V5 は装備の段を保つ");
  {auto m=dive3::rigFromLegacy({9,9,9,9});bool ok=true;for(int k=0;k<dive3::R_COUNT;k++)if(m[size_t(k)]>dive3::rigMax(k))ok=false;CHECK(ok,"壊れた旧い gear も新しい上限に収まる");}
 }
 auto old=encodeV13(c,499);CHECK(decM(old,d,n)&&n==499&&d.fishLine==0&&d.fishMarket==0&&d.fishGold==0&&d.coins==77,"V13 (old) save reads with level 0");
  auto bad=r;bad[206]=7;put(bad,232,checksum(bad.data(),232),4);CHECK(!decM(bad,d,n),"level out of range rejected");
  bad=r;put(bad,208,~uint64_t(0),8);put(bad,232,checksum(bad.data(),232),4);CHECK(!decM(bad,d,n),"gold above earned rejected");
  bad=r;bad[100]^=1;CHECK(!decM(bad,d,n),"checksum");
  Campaign cj=c;cj.fishLine=cj.fishMarket=0;cj.fishGold=0;auto j=encodeJournal(cj,501);CHECK(j.size()==563,"journal size");auto sl=inspectSlot(true,j.data(),j.size());CHECK(sl.valid&&sl.campaign.coins==77&&sl.generation==501,"journal V8（V19 の記録）");
  JournalV2 j2{};put(j2,0,JournalMagicV2,4);std::copy(old.begin(),old.end(),j2.begin()+4);put(j2,210,checksum(j2.data(),210),4);auto s2=inspectSlot(true,j2.data(),j2.size());CHECK(s2.valid&&s2.campaign.fishLine==0&&s2.campaign.coins==77,"old journal (V2 envelope) reads");
  for(unsigned i=0;i<j.size();i+=7){auto x=j;x[i]^=1;CHECK(!inspectSlot(true,x.data(),x.size()).valid,"journal corruption");}
  JournalV1 j1{};auto v12=encodeV12(c,498);put(j1,0,JournalMagicV1,4);std::copy(v12.begin(),v12.end(),j1.begin()+4);put(j1,203,checksum(j1.data(),203),4);CHECK(inspectSlot(true,j1.data(),j1.size()).valid,"older journal reads");}

 // ================= F3: 星船の技術 =================
 // ---- 段ごとの効果は積み上がる（前の段の効果は残る）・段 0 は F2 のまま
 {Effects e0=effects({6,6,6,0});CHECK(e0.reach==0&&e0.sonar==0&&e0.bulkLayers==0&&e0.swarmMul==0&&e0.catchCap==20,"star 0 changes nothing");
  for(int l=1;l<=6;l++){Effects a=effects({6,6,6,uint8_t(l-1)}),b=effects({6,6,6,uint8_t(l)});CHECK(b.reach>=a.reach&&b.sonar>=a.sonar&&b.bulkLayers>=a.bulkLayers&&b.swarmMul>=a.swarmMul&&b.catchCap>=a.catchCap,"stars only ever help");}
  CHECK(effects({6,6,6,1}).reach>0&&effects({6,6,6,3}).sonar>0&&effects({6,6,6,4}).bulkLayers==1&&effects({6,6,6,5}).bulkLayers==3&&effects({6,6,6,6}).bulkLayers==6,"bubble net / sonar / 1 layer / 3 layers / all layers");
  CHECK(effects({6,6,6,1}).catchCap>20&&effects({0,0,0,1}).catchCap==1+kStarCap[1]&&effects({6,6,6,6}).starLevel==6,"bubble net widens the catch");
  for(int l=1;l<6;l++)CHECK(upgradeCost(3,l)>upgradeCost(3,l-1)&&kStarNeed[l].gold==upgradeCost(3,l),"star costs rise");CHECK(upgradeCost(3,6)==0,"no seventh star");
  for(int l=0;l<6;l++){const auto&n=kStarNeed[l];CHECK(n.mats[0]+n.mats[1]+n.mats[2]+n.mats[3]>0||l==0||n.parts>0,"stars cost materials");}}
 // ---- 泡の網: 引き上げの間だけ掛かる範囲が広がる
 {Session s;s.start(5,{6,6,6,1},Bonus{},makeEnv(6,0,false,~uint64_t(0)));SeaFish f;f.x=s.hx+s.fx.hookRadius+16+8;f.y=s.hy;s.phase=Phase::Drop;CHECK(!s.touches(f),"outside the hook in the drop");s.phase=Phase::Reel;CHECK(s.touches(f),"inside the bubble net in the reel");
  Session t;t.start(5,{6,6,6,0},Bonus{},makeEnv(6,0,false,~uint64_t(0)));t.phase=Phase::Reel;CHECK(!t.touches(f),"no net without the star");}
 // ---- ソナーの寄せ: 引き上げの間に針の近くの魚が針へ寄る（遠い魚と回路エイは寄らない）
 {Session s;s.start(8,{6,6,6,3},Bonus{},makeEnv(6,0,false,~uint64_t(0)));s.phase=Phase::Reel;s.hx=160;s.hy=200;int a=-1,b=-1;for(int i=0;i<s.fishCount;i++)if(s.fish[i].motion==int(Motion::School)){if(a<0)a=i;else if(b<0)b=i;}CHECK(a>=0&&b>=0,"two school fish");
  SeaFish&A=s.fish[a];SeaFish&B=s.fish[b];A.x=60;A.y=210;A.vx=0;A.period=0;B.x=60;B.y=700;B.vx=0;B.period=0;int bx=B.x;s.sonarPull();CHECK(A.x==60+s.fx.sonar&&B.x==bx,"near fish drift to the hook, far ones stay");
  Session u;u.start(8,{6,6,6,0},Bonus{},makeEnv(6,0,false,~uint64_t(0)));u.phase=Phase::Reel;u.hx=160;u.hy=200;int x0=u.fish[0].x;u.animate();CHECK(u.fish[0].motion!=int(Motion::School)||std::abs(u.fish[0].x-x0)<=3,"no sonar without the star");}
 // ---- まとめて掛ける: 引き上げの始まりに層ごとの魚が群れになる。海の残りを超えない・1 回だけ売れる・画面の魚は MaxFish まで
 {for(int st=4;st<=6;st++){uint64_t fishTotal=0,coinsTotal=0;int swept=0;
   for(uint64_t k=0;k<12;k++){Env en=makeEnv(6,WxClear,false,~uint64_t(0));Session s;s.start(k+100,{6,6,6,uint8_t(st)},Bonus{},en);CHECK(s.fishCount<=MaxFish,"on-screen fish capped");int t=0;
    while(s.phase!=Phase::Done&&t<4000){int d=s.phase==Phase::Drop?bot(s,true):s.phase==Phase::Reel?bot(s,false):0;bool wasPaid=s.swarmPaid;uint64_t before=s.coins;s.step(d);if(s.phase==Phase::Splash&&s.tick%3==0)s.tap();if(wasPaid&&s.swarmPaid)CHECK(s.coins>=before,"coins never go down");++t;}
    CHECK(s.phase==Phase::Done&&s.swarmN>0&&s.swarmPaid&&s.swarmSwept>0,"the net sweeps a swarm and it sells");
    const Result&r=s.result;CHECK(r.swarm==s.swarmN&&r.fish==uint64_t(s.fishHooked)+s.swarmN&&r.any(),"result counts the swarm");
    uint64_t perFish=s.swarmCoins;CHECK(perFish==s.swarmValue*s.fx.sellPermille/1000&&s.coins>=s.swarmCoins,"the swarm sold once at the market price");
    int hookedLeft=0;for(int i=0;i<s.fishCount;i++)hookedLeft+=s.fish[i].hooked;CHECK(hookedLeft>=s.swarmSwept,"swept fish leave the water");
    CHECK(s.sweepHi>s.sweepLo&&s.sweepLo%LayerH==0&&s.sweepHi%LayerH==0,"a band of layers goes numb");
    fishTotal+=r.fish;coinsTotal+=r.coins;swept+=s.swarmSwept;}
   std::printf("  star %d: %.0f fish/cast (swept %.1f on-screen fish each)\n",st,fishTotal/12.0,swept/12.0);CHECK(fishTotal/12>=(st==4?50:st==5?500:20000),"swarm size by star");}
  // 数: 牽引光は全層・重力の井戸は針の層の上下 3 層・電磁の網は針の層だけ
  for(int st=4;st<=6;st++){Session s;s.start(21,{6,6,6,uint8_t(st)},Bonus{},makeEnv(6,0,false,~uint64_t(0)));s.hx=160;s.hy=int(LayerH*2+40);s.phase=Phase::Drop;s.step(0);s.hy=LayerH*2+40;s.phase=Phase::Reel;s.fireBulk();
   bool in=false,outside=false;for(int i=0;i<s.fishCount;i++)if(s.fish[i].hooked&&!s.fish[i].chest){if(st==4)CHECK(s.fish[i].layer==2,"net layer");if(st==5)CHECK(s.fish[i].layer>=1&&s.fish[i].layer<=3,"well layers");in=true;}else if(!s.fish[i].hooked)outside=true;
   CHECK(in,"swept something");if(st<6)CHECK(outside,"other layers stay full");else CHECK(!outside,"the tractor beam takes every layer");}
  // 海の残りが少ないと群れも減る。0 なら何も掛からない
  {Env en=makeEnv(6,WxClear,false,300);Session s;s.start(31,{6,6,6,6},Bonus{},en);int t=0;while(s.phase!=Phase::Done&&t<4000){s.step(s.phase==Phase::Drop?bot(s,true):bot(s,false));if(s.phase==Phase::Splash&&s.tick%3==0)s.tap();++t;}
   CHECK(s.result.fish<=300&&s.result.fish>=200,"the swarm stops at what the sea has left");}
  {Env en=makeEnv(6,WxClear,false,0);Session s;s.start(31,{6,6,6,6},Bonus{},en);int t=0;while(s.phase!=Phase::Done&&t<4000){s.step(0);++t;}CHECK(s.result.fish==0&&s.swarmN==0&&!s.result.any(),"an empty sea gives no swarm");}
  // 掛かっていない（魚がいない）投でも群れだけで結果になる・同じ種で同じ結果
  {auto a=play(7,{6,6,6,6},3,Bonus{},makeEnv(6,0,false,~uint64_t(0))),b=play(7,{6,6,6,6},3,Bonus{},makeEnv(6,0,false,~uint64_t(0)));CHECK(a.fish==b.fish&&a.coins==b.coins&&a.swarm==b.swarm,"swarm is deterministic");}}
 // ---- ウキの群れの放置の釣果
 {CHECK(awayCatch(0,100000,1000,1000).fish==0&&awayCatch(1,100000,1000,1000).fish==0,"no floats below star 2");
  auto a=awayCatch(2,1000,~uint64_t(0),1000);CHECK(a.periods==1000/FloatPeriodSec&&a.fish==a.periods*kFloatFish[2]&&a.usedSec==a.periods*FloatPeriodSec&&!a.capped&&a.coins==a.fish*kFloatValue,"away catch by periods");
  auto c=awayCatch(2,AwayCapSec*3,~uint64_t(0),1000);CHECK(c.capped&&c.periods==AwayCapSec/FloatPeriodSec,"the away time is capped at 8 hours");
  auto d=awayCatch(6,AwayCapSec,50,1000);CHECK(d.fish==50,"away catch never exceeds the sea left");
  CHECK(awayCatch(4,1000,~uint64_t(0),5000).coins==awayCatch(4,1000,~uint64_t(0),1000).coins*5,"away coins follow the market");
  const uint64_t t0=chaos::ClockMin+86400*10;
  {Game g;g.now=t0;tt::setFishLv(g,-1,-1,-1,2);g.permanent.fishSeenAt=t0-3600-30;g.openFishing();CHECK(g.awayPending()&&g.permanent.fishAwayFish==30*kFloatFish[2]&&g.permanent.fishSeenAt==t0-30,"one hour away: 30 periods and the leftover 30 s carries over");
   uint32_t left=g.fishSeaLeft();CHECK(left==g.fishSeaTotal()-g.permanent.fishAwayFish,"the sea shrinks when the floats fish");
   uint64_t gold=g.permanent.coins;CHECK(g.collectAway()&&g.permanent.coins==gold+g.lastAwayCoins&&g.lastAwayFish==30*kFloatFish[2]&&!g.awayPending()&&g.permanent.fishCaught==g.lastAwayFish&&!g.collectAway(),"collect once");
   }
  {Game g;g.now=t0;tt::setFishLv(g,-1,-1,-1,3);g.permanent.fishSeenAt=t0-3*86400;g.openFishing();CHECK(g.permanent.fishAwayFish==uint32_t(AwayCapSec/FloatPeriodSec*kFloatFish[3])&&g.permanent.fishSeenAt==t0,"three days away counts only 8 hours");}
  {Game g;g.now=t0;tt::setFishLv(g,-1,-1,-1,2);g.permanent.fishSeenAt=t0+500;g.openFishing();CHECK(!g.awayPending()&&g.permanent.fishSeenAt==t0,"a clock that went back never pays");}
  {Game g;g.now=t0;tt::setFishLv(g,-1,-1,-1,2);g.permanent.fishSeenAt=0;g.openFishing();CHECK(!g.awayPending()&&g.permanent.fishSeenAt==t0,"first sight only starts the clock");}
  {Game g;g.now=0;tt::setFishLv(g,-1,-1,-1,2);g.openFishing();CHECK(!g.awayPending(),"without a clock, opening the pier pays nothing");g.next();
   g.fishAwayAccrue(true);CHECK(g.permanent.fishAwayFish==uint32_t(DiveAwaySec/FloatPeriodSec*kFloatFish[2]),"without a clock, one dive return pays 15 minutes");}
  {Game g;g.now=t0;tt::setFishLv(g,-1,-1,-1,0);g.permanent.fishSeenAt=t0-9999;g.openFishing();CHECK(!g.awayPending()&&g.permanent.fishSeenAt==t0,"no floats, no catch (the clock just follows)");}
  // 釣り尽くした海は報酬が 1 回だけ。ウキが釣り尽くしてもよい
  {Game g;g.now=t0;tt::setFishLv(g,-1,-1,-1,6);g.ensureSea();g.permanent.fishSeaLeft=1000;g.permanent.fishSeenAt=t0-AwayCapSec;g.openFishing();CHECK(g.permanent.fishSeaLeft==0&&g.permanent.fishSeaCleared==1&&g.permanent.fishSeasCleared==1&&g.lastFishCleared&&g.permanent.fishAwayFish==1000,"floats can empty the sea once");
   g.permanent.fishSeenAt=t0-3600;g.fishAwayAccrue(false);CHECK(g.permanent.fishSeasCleared==1&&g.permanent.fishAwayFish==1000,"an empty sea pays nothing more and rewards once");}
  // 潜水から戻る（finish）でも数える: 時計があれば差・海が替わる前の海から引く
  {Game g;g.now=t0;tt::setFishLv(g,-1,-1,-1,2);g.permanent.fishSeenAt=t0-1200;g.ensureSea();g.start();g.finish(false);CHECK(g.permanent.fishAwayFish==10*kFloatFish[2],"returning from a dive counts the time away");}}
 // ---- 星船の技術を買う: お金に加えて素材と部品
 {Game g;g.openFishing();auto&p=g.permanent;tt::own(g,N_F3_0,0);const uint64_t s1=sk::priceOf(N_F3_0,0);p.coins=s1+1000000;CHECK(!g.canBuyNode(N_F3_0)&&!tt::buy(g,N_F3_0),"star 1 needs materials too");
  p.mats={2,1,0,0};p.coins=s1-1;CHECK(!g.canBuyNode(N_F3_0),"star 1 needs the gold");p.coins=s1+5000;CHECK(g.canBuyNode(N_F3_0)&&tt::buy(g,N_F3_0)&&g.skillFx().fishLv.star==1&&p.coins==5000&&p.mats[0]==0&&p.mats[1]==0,"star 1 spends gold and materials");
  p.coins=~uint64_t(0);p.mats={0,3,0,1};p.parts=5;CHECK(!tt::buy(g,N_F3_1)&&g.skillFx().fishLv.star==1,"star 2 needs gel");p.mats[3]=2;p.parts=0;CHECK(!g.canBuyNode(N_F3_1),"star 2 needs a part");p.parts=3;g.now=chaos::ClockMin+86400;CHECK(tt::buy(g,N_F3_1)&&g.skillFx().fishLv.star==2&&p.parts==2&&p.mats[1]==0&&p.mats[3]==0&&p.fishSeenAt==g.now,"star 2 spends a part and the floats start counting");
  tt::setFishLv(g,-1,-1,-1,6);p.coins=~uint64_t(0);p.mats={999,999,999,999};p.parts=999;CHECK(!tt::buy(g,N_F3_5+1),"star 6 is the last");
  g.castLine();CHECK(!tt::buy(g,N_F3_0),"no buying mid-cast");}
 {Game g;tt::setFishLv(g,-1,-1,-1,5);CHECK(g.fishLevelOf(3)==5&&g.fishLevels().star==5&&g.fishEffects().bulkLayers==3,"game feeds the star level to the effects");}
 // ---- 釣り合い: 段ごとの 1 投の匹数と、海を釣り尽くすまでの時間（全段そろえた時: 糸 6・市場 6・寄せ餌 6。1 投 30 秒・1 日 1 時間 = 120 投・放置は 1 日 1 回受け取り 8 時間ぶん）
 {const struct{const char*name;double total;}seas[3]={{"smallest",764400},{"median",1200000},{"largest",1782000}};
  double perCast[7],coinsCast[7];std::printf("  balance (line 6 / market 6 / bait 6, clear weather, bot): fish per cast and coins per cast\n");
  for(int st=0;st<=6;st++){double fish=0,coins=0;const int N=40;for(uint64_t k=0;k<uint64_t(N);k++){auto r=play(k+500,{6,6,6,uint8_t(st)},3,Bonus{},makeEnv(6,WxClear,false,~uint64_t(0)));fish+=r.fish;coins+=double(r.coins);}perCast[st]=fish/N;coinsCast[st]=coins/N;
   std::printf("    star %d: %9.0f fish/cast  %14.0f coins/cast\n",st,perCast[st],coinsCast[st]);}
  CHECK(perCast[4]>=perCast[3]*5&&perCast[5]>=perCast[4]*5&&perCast[6]>=perCast[5]*30,"each net stage is a big step");CHECK(perCast[5]>=800&&perCast[6]>=30000,"gravity well ~1000 per cast, the tractor beam tens of thousands");
  std::printf("  days to empty a sea (1 h/day = 120 casts, floats claimed once a day, cap 8 h):\n");
  bool reach[7][3];
  for(int st=0;st<=6;st++){std::printf("    star %d:",st);
   for(int z=0;z<3;z++){double left=seas[z].total,activeMin=0;int day=0;double idle=(st>=2?double(AwayCapSec/FloatPeriodSec)*kFloatFish[st]:0);bool done=false;
    for(day=1;day<=7&&!done;day++){for(int c=0;c<120;c++){left-=perCast[st];activeMin+=0.5;if(left<=0){done=true;break;}}if(done)break;left-=idle;if(left<=0){done=true;break;}}
    reach[st][z]=done;if(done)std::printf("  %s: day %d (%.0f min of play)",seas[z].name,std::min(day,7),activeMin);else std::printf("  %s: not in 7 days (%.0f%% left)",seas[z].name,100*left/seas[z].total);}
   std::printf("\n");}
  CHECK(reach[6][0]&&reach[6][1]&&reach[6][2],"with every stage the sea is emptied in 7 days at 1 hour a day");
  for(int st=0;st<=4;st++)CHECK(!reach[st][0]&&!reach[st][1]&&!reach[st][2],"stages up to the electromagnetic net cannot empty any sea in 7 days");
  CHECK(!reach[5][1]&&!reach[5][2],"the gravity well alone cannot empty a median or large sea in 7 days");
  // 買う順の見積もり（段 n+1 のお金を前の段の 1 投の売上で貯める投数）
  std::printf("  casts at stage n to pay for stage n+1 (gold only, bot income):\n");for(int st=0;st<6;st++)std::printf("    star %d -> %d: %.0f gold / %.0f per cast = %.0f casts\n",st,st+1,double(kStarNeed[st].gold),coinsCast[st],kStarNeed[st].gold/std::max(1.0,coinsCast[st]));}
 // ---- 保存 V18: 往復・V17 からの移行・不正な値は断る
 {Campaign c;c.coins=88;c.fishLine=3;c.fishBait=2;c.mats={5,6,7,8};c.fishStar=4;c.fishSeenAt=chaos::ClockMin+777;c.fishAwayFish=123456;c.fishAwayCoins=9876543210ULL;
  auto r=encodeV18(c,900);Campaign d;uint32_t n=0;CHECK(decM(r,d,n)&&n==900&&sk::computeFx(d.tree).fishLv.star==4&&d.fishSeenAt==c.fishSeenAt&&d.fishAwayFish==123456&&d.fishAwayCoins==9876543210ULL&&d.mats==c.mats&&d.coins==88&&sk::computeFx(d.tree).fishLv.bait==2,"V18 round trip");
  auto v17=encodeV17(c,899);Campaign e;CHECK(decM(v17,e,n)&&n==899&&e.coins==88&&sk::computeFx(e.tree).fishLv.bait==2&&sk::computeFx(e.tree).fishLv.star==0&&e.fishSeenAt==0&&e.fishAwayFish==0&&e.fishAwayCoins==0,"V17 reads: star 0, no clock, no catch");
  auto bad=r;bad[288]=7;put(bad,309,checksum(bad.data(),309),4);CHECK(!decM(bad,d,n),"V18: star out of range rejected");
  bad=r;bad[288]=1;put(bad,309,checksum(bad.data(),309),4);CHECK(!decM(bad,d,n),"V18: a waiting catch without the floats rejected");
  bad=r;put(bad,289,5,8);put(bad,309,checksum(bad.data(),309),4);CHECK(!decM(bad,d,n),"V18: a time that is not a real clock rejected");
  bad=r;bad[300]^=1;CHECK(!decM(bad,d,n),"V18: checksum");
  Campaign z;z.fishStar=1;auto rz=encodeV18(z,1);CHECK(decM(rz,d,n)&&sk::computeFx(d.tree).fishLv.star==1&&d.fishSeenAt==0,"star 1 without a clock round trip");
  Campaign cj=c;cj.fishLine=cj.fishBait=cj.fishStar=0;sk::setFishChains(cj.tree,3,0,2,4);sk::grantAncestors(cj.tree);auto jn=encodeJournal(cj,902);auto sn=inspectSlot(true,jn.data(),jn.size());CHECK(jn.size()==563&&sn.valid&&sk::computeFx(sn.campaign.tree).fishLv.star==4&&sn.campaign.fishAwayFish==123456&&sn.generation==902,"journal V8 keeps the F3 fields");
  JournalV6 j6{};put(j6,0,JournalMagicV6,4);std::copy(v17.begin(),v17.end(),j6.begin()+4);put(j6,292,checksum(j6.data(),292),4);auto s6=inspectSlot(true,j6.data(),j6.size());CHECK(s6.valid&&s6.campaign.coins==88&&sk::computeFx(s6.campaign.tree).fishLv.star==0&&s6.generation==899,"journal V6（V17 の記録）が読める");
  for(unsigned i=0;i<jn.size();i+=7){auto x=jn;x[i]^=1;CHECK(!inspectSlot(true,x.data(),x.size()).valid,"journal V7 corruption");}
  CHECK(decodeStored(r.data(),r.size(),e,n)&&sk::computeFx(e.tree).fishLv.star==4&&decodeStored(v17.data(),v17.size(),e,n)&&sk::computeFx(e.tree).fishLv.star==0,"bare V18 and V17 records are read");}
 std::puts("fishing2 ok");return 0;
}
