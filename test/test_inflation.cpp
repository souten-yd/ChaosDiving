// インフレ感（スキルツリー・WORLD_PLAN 6c 改定）の釣り合い: 10 の海（70 日）を「ツリーの買い方のボット」で通し、海ごとの推移の表を出す。
// 目的: 最初の海で 20〜30 マス・10 の海で大半・1 回の潜水と 1 投の取れ高が桁で伸びる・序盤 30 分の手触りが今と近い、を数字で確かめ続ける（定数を変えて外れたら落ちる）。
// ボットは実際の tick/売上/釣り/ツリーの決まりを動かす（潜水は従来の決まりの理想的な操り手・v3 の潜水の結果は代表値を足す）。人間の基準ではない。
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
struct Cast{uint64_t coins=0,fish=0;};
static Cast castOnce(Game&g){
 g.openFishing();if(!g.castLine()){g.next();return {};}
 for(int t=0;t<4000&&g.fs.phase!=fish2::Phase::Done;t++){
  int d=g.fs.phase==fish2::Phase::Drop?fbot(g.fs,true):g.fs.phase==fish2::Phase::Reel?fbot(g.fs,false):0;
  g.fishTick(d);if(g.fs.phase==fish2::Phase::Splash&&g.fs.tick%3==0)g.fishTap();
 }
 Cast c{g.lastFish.coins,g.lastFish.fish};g.next();return c;
}
// ツリーの買い方（ボット）: 買えるマスの中で「値段 ÷ 重み」が最小のものを買う。重みは「稼ぎを伸ばすマス」が大きく、行き止まりの口（仲間・爆発・設計図）は小さい。
// 人間のように根元の稼ぎを先に厚くし、奥へ広げる。星船の技術は素材と部品が要るので、釣りの宝箱で集めた分で買えるときだけ。
static double weight(int i){
 switch(sk::def(i).eff){
  case sk::E_HERD:return 12;
  case sk::E_SELL:case sk::E_SELL2:case sk::E_SELL3:case sk::E_YIELD:case sk::E_CORE:case sk::E_SELLPOW:return 8;
  case sk::E_TREASURE:case sk::E_PREMIUM:case sk::E_REQUEST:case sk::E_FSELL:case sk::E_STARPRICE:case sk::E_BIOME:case sk::E_LAYER:return 4;
  case sk::E_FLINE:case sk::E_FMARKET:case sk::E_FBAIT:case sk::E_FSTAR:case sk::E_CATCH:case sk::E_HOOK:return 3;
  case sk::E_NONE:return 2;
  case sk::E_SUB:case sk::E_BLAST:case sk::E_HULL:return .6;
  default:return 1.5;
 }
}
static int spendTree(Game&g){
 g.openSkills();int n=0;
 for(int k=0;k<4000;k++){
  int best=-1;double bs=1e300;
  for(int i=1;i<sk::NodeCount;i++){if(!g.canBuyNode(i))continue;const double sc=double(g.nodePrice(i))/weight(i);if(sc<bs){bs=sc;best=i;}}
  if(best<0||!g.buyNode(best))break;++n;
 }
 g.next();return n;
}
// 潜水艇とスーツ（P4b）: 設計図は全部持ち、素材は毎日ほどほどに足りるものとして、買える物から順に買う（お金の重さだけを見る。素材が足りない関門は別の試験）
static void spendSub(Game&g){
 const auto keepMats=g.permanent.mats;const uint16_t keepParts=g.permanent.parts;   // 素材と部品は借りて、終わったら元へ戻す（星船の技術と取り合わない。ここで見るのはお金だけ）
 g.permanent.blueprints=31;for(auto&m:g.permanent.mats)m=999;g.permanent.parts=999;
 g.openWorkshop();
 for(int h=1;h<HullCount;h++)if(g.buildHull(h)){}
 for(int round=0;round<3;round++){for(int s=0;s<SuitSlots;s++)g.upgradeSuit(s);for(int k=0;k<PartKinds;k++)g.upgradePart(k);}
 g.permanent.mats=keepMats;g.permanent.parts=keepParts;g.next();
}
struct Sea{uint64_t earnedSum=0,coinsEnd=0,earned=0,diveLast=0,castLast=0,fishLast=0,diveFish=0,diveFishMax=0,castFishMax=0,diveFirst=0,castFirst=0;int owned=0,levels=0;uint32_t memGain=0,memories=0;double sellMul=0;uint64_t dayIncome[7]{};};
int main(int argc,char**argv){
 const bool quiet=argc>1&&!std::strcmp(argv[1],"quiet");
 if(getenv("QD"))sk::QuadDiv=atof(getenv("QD"));if(getenv("BASE"))sk::BaseCost=atoi(getenv("BASE"));if(getenv("TIER"))sk::TierPm=atoi(getenv("TIER"));if(getenv("LEVEL"))sk::LevelPm=atoi(getenv("LEVEL"));   // TUNE
 Campaign c;c.seed=7;c.blueprints=31;c.dunCleared=1;c.biomesSeen=0xfff;Game g(c);uint64_t clock=1800000000;Sea seas[10];int firstDay[3]{};uint64_t firstDive=0,firstCast=0;
 const int CASTS=4;
 for(int sea=0;sea<10;sea++){
  int cells0=sk::ownedCount(g.permanent.tree);(void)cells0;
  for(int day=0;day<7;day++){
   g.observeClock(clock);clock+=1200;
   spendTree(g);spendSub(g);
   uint64_t castCoins=0,castFish=0;
   for(int n=0;n<CASTS;n++){auto k=castOnce(g);castCoins+=k.coins;castFish+=k.fish;}
   spendTree(g);
   const uint64_t before=g.permanent.coins;
   // 潜水（v3 の潜水の代表値: かけらの直接の収入 120）
   g.start();g.facilityCoins=uint16_t(120);
   unsigned ticks=0;while(g.cargo<g.capacity()&&captureNearest(g,ticks)){}
   g.goHome();for(unsigned i=0;i<3000&&g.scene==Scene::Dive;i++)g.tick();
   assert(g.scene==Scene::Result);
   seas[sea].dayIncome[day]=g.permanent.coins-before;seas[sea].earnedSum+=g.permanent.coins-before+castCoins;
   if(day==0){seas[sea].diveFirst=g.permanent.coins-before;seas[sea].castFirst=castCoins/CASTS;}
   if(sea==0&&day==0){firstDive=g.lastCatch;firstCast=castFish/CASTS;}
   seas[sea].diveFish=g.lastCatch;seas[sea].diveFishMax=std::max(seas[sea].diveFishMax,g.lastCatch);seas[sea].castFishMax=std::max(seas[sea].castFishMax,castFish/CASTS);
   if(day==6||g.outcome==End::Storm){seas[sea].coinsEnd=g.permanent.coins;seas[sea].earned=g.permanent.seaEarned;seas[sea].diveLast=g.permanent.coins-before;seas[sea].castLast=castCoins/CASTS;seas[sea].fishLast=castFish/CASTS;}
   if(sea==0&&day<3)firstDay[day]=sk::ownedCount(g.permanent.tree);
   g.next();
  }
  seas[sea].owned=sk::ownedCount(g.permanent.tree);seas[sea].levels=sk::levelSum(g.permanent.tree);seas[sea].memGain=g.lastMemGain;seas[sea].memories=g.permanent.memories;seas[sea].sellMul=g.sellMul();
 }
 static const char*u[]={"","万","億","兆","京","垓"};
 auto sn=[&](uint64_t v,char*o){auto s=shortNum(v);std::snprintf(o,24,"%s%s",s.text,u[s.unit]);};
 std::printf("海  マス  段合計  この海の稼ぎ  所持金      最後の日の潜水の売上  1 投の売上  1 投の匹数  1 潜水の匹数  星の記憶(得)  売値の倍率\n");
 for(int i=0;i<10;i++){char a[24],b[24],d[24],e[24],f[24];sn(seas[i].earnedSum,a);sn(seas[i].coinsEnd,b);sn(seas[i].diveLast,d);sn(seas[i].castLast,e);sn(seas[i].fishLast,f);
  std::printf("%2d  %3d  %5d  %-11s  %-10s  %-20s  %-10s  %-9s  %-11llu  %u(+%u)  x%.1f\n",i+1,seas[i].owned,seas[i].levels,a,b,d,e,f,(unsigned long long)seas[i].diveFish,seas[i].memories,seas[i].memGain,seas[i].sellMul);}
 {char a[24],b[24];sn(seas[0].diveFirst,a);sn(seas[0].castFirst,b);std::printf("最初の海の 1 日目: 潜水の売上 %s・1 投の売上 %s・買ったマス %d（2 日目 %d・3 日目 %d）\n",a,b,firstDay[0],firstDay[1],firstDay[2]);}
 if(quiet)return 0;
 // ---- 釣り合いの確かめ（定数を変えて外れたら落ちる）
 CHECK(seas[0].owned>=20&&seas[0].owned<=32,"最初の海の終わりで 20〜30 マス前後");
 CHECK(seas[9].owned*10>sk::NodeCount*8,"10 の海で大半（8 割以上）");
 for(int i=0;i<10;i++){CHECK(seas[i].coinsEnd<~uint64_t(0)/100&&seas[i].earnedSum<~uint64_t(0)/100,"所持金・稼ぎが 64bit の上限に当たらない（上限の 100 分の 1 以下）");}
 CHECK(seas[9].coinsEnd<=10000000000000000ULL&&seas[9].earnedSum<=10000000000000000ULL,"10 の海の所持金・稼ぎは 1 京（1e16）以下");
 for(int i=1;i<10;i++){const double r=double(seas[i].earnedSum)/double(std::max<uint64_t>(1,seas[i-1].earnedSum));std::printf("  海 %d → %d の伸び x%.1f\n",i,i+1,r);CHECK(r>=2&&r<=15,"各海の伸びが 2〜15 倍");}
 for(int i=1;i<10;i++){CHECK(seas[i].owned>=seas[i-1].owned,"マスは減らない");CHECK(seas[i].memories>seas[i-1].memories,"星の記憶は海ごとに増える");}
 CHECK(firstCast>=1&&firstCast<=9&&firstDive>=1&&firstDive<=9,"第 1 の海の最初の日の 1 投・1 潜水の匹数は 1〜数匹");
 {uint64_t dm=0,cm=0;for(int i=0;i<10;i++){dm=std::max(dm,seas[i].diveFishMax);cm=std::max(cm,seas[i].castFishMax);}CHECK(dm>=1000&&cm>=1000,"10 の海までに 1 回の潜水・1 投の匹数が 1000 匹以上に届く");}
 CHECK(seas[0].memGain>=3,"最初の海のリセットでも星の記憶が入る");
 CHECK(firstDay[0]>=4&&firstDay[0]<=14,"1 日目で数マス（旧い工房の最初の買い物と近い）");
 std::printf("inflation ok\n");return 0;
}
