// インフレ感（スキル採用・WORLD_PLAN 6c）の釣り合い: 10 の海（70 日）をボットで通し、海ごとの推移の表を出す。
// 目的: 最初の海で段 10〜15・3 つ目の海で売上が最初の 10 倍・10 の海で「億」が普通に見える、を数字で確かめ続ける（定数を変えて外れたら落ちる）。
// ボットは実際の tick/売上/釣り/スキルの決まりを動かす（潜水は従来の決まりの理想的な操り手・v3 の潜水の結果は代表値を足す）。人間の基準ではない。
#include "chaos/game.hpp"
#include "chaos/save.hpp"
#include "bot_dive.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace chaos;
#define CHECK(c,msg) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);return 1;}}while(0)
static int fbot(const fish2::Session&s,bool down){
 int best=-1,bd=1<<30;
 for(int i=0;i<s.fishCount;i++){const auto&f=s.fish[i];if(f.hooked)continue;
  if(down){int dy=f.y-s.hy,dx=std::abs(f.x-s.hx);if(dy<-10||dy>70||dx>60)continue;if(dx<bd){bd=dx;best=i;}}
  else{int dy=s.hy-f.y;if(dy<-5||dy>110)continue;int d=dy+std::abs(f.x-s.hx);if(d<bd){bd=d;best=i;}}}
 if(best<0)return 0;int dx=s.fish[best].x-s.hx;
 if(down)return dx>=0?-1:1;return dx>6?1:dx<-6?-1:0;
}
static void castOnce(Game&g){
 g.openFishing();if(!g.castLine()){g.next();return;}
 for(int t=0;t<4000&&g.fs.phase!=fish2::Phase::Done;t++){
  int d=g.fs.phase==fish2::Phase::Drop?fbot(g.fs,true):g.fs.phase==fish2::Phase::Reel?fbot(g.fs,false):0;
  g.fishTick(d);if(g.fs.phase==fish2::Phase::Splash&&g.fs.tick%3==0)g.fishTap();
 }
 g.next();
}
// スキルの点の振り方: 根元（売値・経験・釣果）を厚く、奥は少しずつ（上げられるものの中で 段/重み が最小のもの）
static double weight(int i){switch(i){case 12:return 6;case 18:return 4;case 6:return 3;case 24:return 2;case 30:case 31:case 32:return 5;default:return 1;}}
static void spendSkills(Game&g){
 g.openSkills();
 for(int n=0;n<2000;n++){
  int best=-1;double bs=1e30;
  for(int i=0;i<sk::SkillCount;i++){if(!sk::canRaise(g.permanent.skill,g.permanent.memories,g.playerLevel(),i))continue;double sc=g.permanent.skill[size_t(i)]/weight(i);if(sc<bs){bs=sc;best=i;}}
  if(best<0||!g.raiseSkill(best))break;
 }
 g.next();
}
// 潜水艇とスーツ（P4b）: 設計図は全部持ち、素材は毎日ほどほどに足りるものとして、買える物から順に買う（お金の重さだけを見る。素材が足りない関門は別の試験）
static void spendSub(Game&g){
 const auto keepMats=g.permanent.mats;const uint16_t keepParts=g.permanent.parts;   // 素材と部品は借りて、終わったら元へ戻す（釣りの強化と取り合わない。ここで見るのはお金だけ）
 g.permanent.blueprints=31;for(auto&m:g.permanent.mats)m=999;g.permanent.parts=999;
 g.openWorkshop();
 for(int h=1;h<HullCount;h++)if(g.buildHull(h)){}
 for(int round=0;round<3;round++){for(int s=0;s<SuitSlots;s++)g.upgradeSuit(s);for(int k=0;k<PartKinds;k++)g.upgradePart(k);}
 g.permanent.mats=keepMats;g.permanent.parts=keepParts;g.next();
}
static void spendGear(Game&g){
 g.openWorkshop();for(int round=0;round<12;round++)for(int k:{0,2,1,3,4,5,6,7,8})g.upgradeRig(k);g.next();
 g.openFishing();for(int round=0;round<8;round++)for(int b:{0,1,2,3})g.upgradeFish(b);g.next();
}
struct Sea{uint64_t earnedSum=0;int level=0;uint64_t coinsEnd=0,earned=0,xp=0;uint32_t memGain=0,memories=0;double sellMul=0;uint64_t dayIncome[7]{};};
static void dive(Game&g,Sea&sea){
 g.start();unsigned ticks=0;
 while(g.cargo<g.capacity()&&captureNearest(g,ticks)){}
 g.goHome();for(unsigned i=0;i<3000&&g.scene==Scene::Dive;i++)g.tick();
 assert(g.scene==Scene::Result);(void)sea;
}
int main(int argc,char**argv){
 const bool quiet=argc>1&&!std::strcmp(argv[1],"quiet");(void)quiet;
 Campaign c;c.seed=7;Game g(c);uint64_t clock=1800000000;Sea seas[10];int dayNo=0;
 const int CASTS=4;
 for(int sea=0;sea<10;sea++){
  uint64_t seaStart=g.permanent.coins;(void)seaStart;
  for(int day=0;day<7;day++){
   g.observeClock(clock);clock+=1200;
   spendSkills(g);spendGear(g);spendSub(g);
   for(int n=0;n<CASTS;n++)castOnce(g);
   spendSkills(g);
   const uint64_t before=g.permanent.coins;
   // 潜水（v3 の潜水の代表値: 星のかけら 12・コンボ 4・ちょうど 3・かけらの直接の収入 120）
   g.start();g.xpShards=12;g.xpChain=4;g.xpPerfects=3;g.facilityCoins=uint16_t(120);
   unsigned ticks=0;while(g.cargo<g.capacity()&&captureNearest(g,ticks)){}
   g.goHome();for(unsigned i=0;i<3000&&g.scene==Scene::Dive;i++)g.tick();
   assert(g.scene==Scene::Result);
   seas[sea].dayIncome[day]=g.permanent.coins-before;seas[sea].earnedSum+=g.permanent.coins-before;
   if(day==6||g.outcome==End::Storm){seas[sea].coinsEnd=g.permanent.coins;seas[sea].earned=g.permanent.seaEarned;}
   g.next();++dayNo;
  }
  seas[sea].level=g.playerLevel();seas[sea].xp=g.permanent.xp;seas[sea].memGain=g.lastMemGain;seas[sea].memories=g.permanent.memories;seas[sea].sellMul=g.sellMul();
 }
 std::printf("海  段  経験         この海の稼ぎ   所持金         星の記憶(得)  売値の倍率  最後の日の潜水の売上\n");
 for(int i=0;i<10;i++){auto a=shortNum(seas[i].xp),b=shortNum(seas[i].earnedSum),d=shortNum(seas[i].coinsEnd),e=shortNum(seas[i].dayIncome[6]);
  static const char*u[]={"","万","億","兆","京","垓"};
  std::printf("%2d  %3d  %s%s  %s%s  %s%s  %u(+%u)  x%.1f  %s%s\n",i+1,seas[i].level,a.text,u[a.unit],b.text,u[b.unit],d.text,u[d.unit],seas[i].memories,seas[i].memGain,seas[i].sellMul,e.text,u[e.unit]);}

 // ---- 釣り合いの確かめ（定数を変えて外れたら落ちる）
 CHECK(seas[0].level>=10&&seas[0].level<=15,"最初の海の終わりで段 10〜15");
 CHECK(seas[2].earnedSum>=seas[0].earnedSum*8&&seas[2].dayIncome[6]>=seas[0].dayIncome[6]*8,"3 つ目の海で売上が最初の約 10 倍（8 倍以上）");
 CHECK(seas[2].earnedSum<=seas[0].earnedSum*30,"3 つ目の海で桁が飛びすぎない（30 倍以下）");
 CHECK(seas[9].coinsEnd>=100000000ULL,"10 の海で所持金が億に届く");
 CHECK(seas[9].level<sk::LevelMax,"10 の海でも段の天井に着かない");
 for(int i=1;i<10;i++){CHECK(seas[i].level>seas[i-1].level,"段は海ごとに上がる");CHECK(seas[i].earnedSum>seas[i-1].earnedSum,"稼ぎは海ごとに増える");CHECK(seas[i].memories>seas[i-1].memories,"星の記憶は海ごとに増える");}
 CHECK((g.permanent.subBuilt>>5)&1u,"10 の海のうちに最後の船体まで建てられる（お金が桁で伸びても買える値段）");
 CHECK(g.permanent.suit[0]==3&&g.permanent.suit[4]==3,"スーツも 3 段まで揃う");
 CHECK(seas[0].memGain>=3,"最初の海のリセットでも星の記憶が入る");
 std::printf("inflation ok\n");return 0;
}
