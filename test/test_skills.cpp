// スキルツリー（お金で買う 1 枚の地図・WORLD_PLAN 6c 改定・P4d）。
// 目的: ツリーのつながり（根から全マスに届く・隣が現れる決まり）、値段と効果の単調さ、V21 からの移行（9 部品・釣りの木・点→お金）、
//       Bonus への流れ（潜水と釣りの効果が前と同じ段で同じ値）、保存 V22 の往復と不正値、星の記憶の式、短い数の表し方が、数字を変えたときに黙って崩れないようにする。
#include "chaos/game.hpp"
#include "chaos/save.hpp"
#include "chaos/save_journal.hpp"
#include "tree_util.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
using namespace chaos;
#define CHECK(c,msg) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);return 1;}}while(0)
template<class T> static bool same(const T&a,const T&b){return std::memcmp(&a,&b,sizeof a)==0;}
static bool effEq(const dive3::Effects&a,const dive3::Effects&b){
 return a.airMax==b.airMax&&a.drainMul==b.drainMul&&a.lightR==b.lightR&&a.lightPow==b.lightPow&&a.chargeMul==b.chargeMul&&a.areaMul==b.areaMul&&a.assist==b.assist&&a.hitR==b.hitR&&a.reachMul==b.reachMul&&a.shotMul==b.shotMul&&a.rangeMul==b.rangeMul&&a.costMul==b.costMul&&a.swimMul==b.swimMul&&a.cap==b.cap&&a.beaconAir==b.beaconAir&&a.autoLevel==b.autoLevel;
}
static bool fishEq(const fish2::Effects&a,const fish2::Effects&b){
 return a.hookRadius==b.hookRadius&&a.catchCap==b.catchCap&&a.depthCap==b.depthCap&&a.dropSpeed==b.dropSpeed&&a.reelSpeed==b.reelSpeed&&a.slip==b.slip&&a.comboStep==b.comboStep&&a.comboWindow==b.comboWindow&&a.comboCap==b.comboCap&&a.kindsBonus==b.kindsBonus&&a.sellPermille==b.sellPermille&&a.xpPermille==b.xpPermille&&a.yieldPermille==b.yieldPermille&&a.chestPermille==b.chestPermille&&a.rarePermille==b.rarePermille&&a.reach==b.reach&&a.sonar==b.sonar&&a.bulkLayers==b.bulkLayers&&a.swarmMul==b.swarmMul&&a.starLevel==b.starLevel;
}
int main(){
 using namespace sk;
 // ---- 1. ツリーのつながり
 CHECK(NodeCount>=80&&NodeCount<=130,"マスは約 80〜120");
 CHECK(def(0).parent==255&&def(0).branch==BR_ROOT,"0 番は根");
 {std::set<std::pair<int,int>> seen;int minD2=1<<30;
  for(int i=0;i<NodeCount;i++){
   const auto&d=def(i);
   if(i){CHECK(d.parent<i,"親は前に出てくる（保存の並びで親が先）");
    int a=i,hops=0;while(a!=0&&hops<100){a=def(a).parent;++hops;}CHECK(a==0,"根からすべてのマスに届く");
    CHECK(d.maxLv>=1&&d.maxLv<=30,"段の上限は 1〜30");CHECK(d.desc<DescCount&&d.icon<IconCount,"効果の文・絵の番号が範囲内");}
   CHECK(seen.insert({d.x,d.y}).second,"同じ場所に 2 つのマスは置かない");
   for(int j=i+1;j<NodeCount;j++){int dx=d.x-def(j).x,dy=d.y-def(j).y;minD2=std::min(minD2,dx*dx+dy*dy);}
  }
  CHECK(minD2>=20*20,"マスどうしは 20 画素以上離れる（絵が重ならない）");
  int branches[BranchCount]{};for(int i=1;i<NodeCount;i++)++branches[def(i).branch];
  for(int b=1;b<BranchCount;b++)CHECK(branches[b]>=5,"どの枝にも 5 マス以上");
  CHECK(branches[BR_FISH]>=24&&branches[BR_DIVER]>=14,"釣りの 4 本の木（24）・潜水士の枝が入っている");}
 // 隣が現れる決まり: 買ったマスの子だけが現れる。設計図のマスは設計図を持つまで現れない
 {Levels l{};Ctx c;
  CHECK(visible(l,c,N_HUBD)&&visible(l,c,N_HUBF)&&visible(l,c,N_HUBS)&&!visible(l,c,N_TANK)&&!visible(l,c,N_F0_0),"最初は根の子（枝の入り口）だけが現れる");
  l[N_HUBD]=1;CHECK(visible(l,c,N_TANK)&&visible(l,c,N_JD1)&&!visible(l,c,N_REG)&&!visible(l,c,N_AIR2),"買うと隣（子）が現れる");
  l[N_TANK]=1;CHECK(visible(l,c,N_AIR2),"子の子は買ってから");
  l[N_HUBC]=1;l[N_SUB0]=1;CHECK(visible(l,c,N_SUB1)&&!visible(l,c,N_HULL0),"設計図のマスは設計図が無いと現れない");c.blueprints=1;CHECK(visible(l,c,N_HULL0)&&gateOk(c,N_HULL0),"設計図を持つと現れる");
  l[N_HUBU]=1;c.biomesSeen=0;CHECK(visible(l,c,N_BGLOW)&&!gateOk(c,N_BGLOW),"バイオームのマスは現れるが、行ってみるまで開かない（暗く）");c.biomesSeen=1u<<3;CHECK(gateOk(c,N_BGLOW),"行ったバイオームのマスは開く");
  CHECK(!canBuy(l,Ctx{},N_BGLOW,~uint64_t(0))&&canBuy(l,c,N_BGLOW,~uint64_t(0)),"開く条件を満たさないと買えない");
  Levels all{};for(int i=1;i<NodeCount;i++)all[size_t(i)]=1;Ctx rich{100000,0xffffu,0xffffu};for(int i=1;i<NodeCount;i++)CHECK(visible(all,rich,i),"全部買えば全部現れる");
  CHECK(validLevels(all,rich),"全部買った形は正しい");}
 // ---- 2. 値段と効果の単調さ
 {for(int i=1;i<NodeCount;i++){
   for(int lv=0;lv+1<def(i).maxLv;lv++)CHECK(priceOf(i,lv+1)>priceOf(i,lv),"同じマスの次の段は高い");
   CHECK(priceOf(i,0)>=1,"値段は 1 以上");
   if(def(i).cm>=100){for(int a=def(i).parent;a>0;a=def(a).parent)if(def(a).cm>=100&&def(a).eff!=E_NONE)CHECK(def(i).tier>=def(a).tier,"効果のある親より後の層（値段）");}
  }
  // 1 段ごとに効果が伸びる: そのマスの効果の入れ先の値が、段が上がるほど増える（無効果のマスは段が保存の口に入る）
  auto metric=[&](const Fx&f,int eff,int arg)->double{
   switch(eff){case E_TANK:return f.dive.lv[dive3::R_TANK];case E_REG:return f.dive.lv[dive3::R_REG];case E_LIGHT:case E_LIGHT2:return f.dive.lv[dive3::R_LIGHT];case E_POWER:return f.dive.lv[dive3::R_POWER];
    case E_REACH:case E_REACH2:return f.dive.lv[dive3::R_REACH];case E_THRIFT:return f.dive.lv[dive3::R_THRIFT];case E_FIN:case E_FIN2:return f.dive.lv[dive3::R_FIN];case E_BASKET:return f.dive.lv[dive3::R_BASKET];
    case E_AUTO:return f.rig[dive3::R_AUTO];case E_AIRADD:return f.dive.airAdd;case E_BEACON:return f.dive.beaconAdd;case E_AREA:return f.dive.areaAdd;case E_LAYER:return f.fish.layer[size_t(arg)];case E_BIOME:return f.biomeMul;
    case E_SUB:return f.sub[size_t(arg&3)];case E_BLAST:return f.blast[size_t(arg&7)];case E_HULL:return f.hulls;case E_FLINE:return f.fishLv.line;case E_FMARKET:return f.fishLv.market;case E_FBAIT:return f.fishLv.bait;case E_FSTAR:return f.fishLv.star;
    case E_HOOK:return f.fish.radius;case E_CATCH:return f.fish.cap;case E_COMBOW:return f.fish.comboWindow;case E_YIELD:return f.yieldMul;case E_CHEST:return f.fish.chestPermille;case E_RARE:return f.fish.rarePermille;
    case E_SELL:case E_SELL2:case E_SELL3:case E_PREMIUM:case E_SELLPOW:case E_CORE:return f.sellMul;case E_REQUEST:return f.requestMul;case E_SEATS:return f.seats;case E_TREASURE:return f.treasureMul;case E_STARPRICE:return f.starPriceMul;
    case E_FSELL:return f.fish.sellPermille;case E_HERD:return f.herd;case E_MEMGAIN:return f.memGain;case E_MEMMUL:return f.memPer;case E_AWAY:return f.awayMul;default:return 0;}
  };
  for(int i=1;i<NodeCount;i++){const auto&d=def(i);if(d.eff==E_NONE)continue;double prev=-1;
   for(int lv=0;lv<=d.maxLv;lv++){Levels l{};l[size_t(i)]=uint8_t(lv);double v=metric(computeFx(l),d.eff,d.arg);if(d.eff==E_HERD||d.eff==E_BIOME||d.eff==E_SELL||d.eff==E_SELL2||d.eff==E_SELL3||d.eff==E_PREMIUM||d.eff==E_SELLPOW||d.eff==E_CORE||d.eff==E_REQUEST||d.eff==E_TREASURE||d.eff==E_STARPRICE||d.eff==E_YIELD||d.eff==E_MEMGAIN||d.eff==E_MEMMUL||d.eff==E_AWAY){CHECK(lv==0?v==(d.eff==E_MEMMUL?.02:1.0):v>prev,"掛け算の効果は段ごとに伸びる");}
    else if(d.eff==E_HULL){CHECK(lv==0?v==0:v>0,"設計図のマスは買うと艇の種類が開く");}
    else CHECK(lv==0?v==0:v>prev,"足し算の効果は段ごとに伸びる");prev=v;}}
 }
 // ---- 3. V21 からの移行: 9 部品・釣りの木は同じ効果のマス・点はお金へ
 {// 祖先は効果の無いマスだけ（移行で付くので、効果が増えない）
  for(int k=0;k<dive3::R_COUNT;k++){static const uint8_t node[dive3::R_COUNT]={N_TANK,N_REG,N_LIGHT,N_POWER,N_REACH,N_THRIFT,N_FIN,N_BASKET,N_AUTO};for(int a=def(node[k]).parent;a>0;a=def(a).parent)CHECK(def(a).eff==E_NONE,"装備のマスの祖先は効果の無い分かれ道");CHECK(def(node[k]).maxLv>=dive3::rigMax(k),"装備のマスの上限は旧い 9 部品の上限以上");}
  for(int b=0;b<4;b++)for(int i=0;i<fish2::MaxLevel;i++){const int n=(b==0?N_F0_0:b==1?N_F1_0:b==2?N_F2_0:N_F3_0)+i;CHECK(def(n).maxLv==1,"鎖のマスは 1 段");for(int a=def(n).parent;a>0;a=def(a).parent)CHECK(def(a).eff==E_NONE||(def(a).eff==def(n).eff&&def(a).arg<def(n).arg),"鎖の祖先は分かれ道か前の段だけ");}
  // 全部の組み合わせの一部（網羅に近い）: 旧い (rig, 釣り 4 本の段) → 同じ潜水・釣りの効果
  int tried=0;uint32_t rs=12345;auto rnd=[&](int n){rs=rs*1664525u+1013904223u;return int((rs>>8)%uint32_t(n));};
  for(int t=0;t<400;t++){
   Campaign c;for(int k=0;k<dive3::R_COUNT;k++)c.rig[size_t(k)]=uint8_t(t<9&&k==t?dive3::rigMax(k):t<18?(k==t-9?1:0):rnd(dive3::rigMax(k)+1));
   c.fishLine=uint8_t(t<12?(t%7):rnd(7));c.fishMarket=uint8_t(t<12?((t+3)%7):rnd(7));c.fishBait=uint8_t(rnd(7));c.fishStar=uint8_t(rnd(7));c.coins=1000;
   Campaign m=c;migrateToTree(m);
   CHECK(validLevels(m.tree,Ctx{}),"移行した形は正しい（親を買っている）");
   const Fx f=computeFx(m.tree);
   CHECK(effEq(dive3::effects(c.rig),dive3::effects(f.rig,f.dive)),"潜水の効果が前と同じ段で同じ値（Bonus への流れ）");
   CHECK(fishEq(fish2::effects({c.fishLine,c.fishMarket,c.fishBait,c.fishStar}),fish2::effects(f.fishLv,f.fish)),"釣りの効果が前と同じ段で同じ値（Bonus への流れ）");
   CHECK(m.rig==dive3::RigLevels{}&&m.fishLine==0&&m.fishMarket==0&&m.fishBait==0&&m.fishStar==0&&m.xp==0&&m.skill==sk::legacy::Levels{},"旧い項目は 0 へ");
   ++tried;
  }
  CHECK(tried==400,"移行の組み合わせを試した");
  // 点 → お金
  {Campaign c;c.coins=500;c.xp=legacy::xpToReach(12)+7;c.skill[12]=3;c.skill[13]=2;c.skill[5]=1;   // 点: 3×1 + 2×2 + 1×8 = 15（根元 1・奥 2・奥義 8）
   CHECK(legacy::spent(c.skill)==15,"使った点 = 段 × 点の重さ");CHECK(legacy::levelOf(c.xp)==12,"旧い段 12");
   const uint64_t want=sk::legacy::refundCoins(15,12);CHECK(want>=3000&&want<=4000,"15 点・段 12 は約 3,400 コイン（1 点 = 100×1.075^(段−1)）");
   c.fishGold=700;Campaign m=c;migrateToTree(m);CHECK(m.coins==500+700+want&&m.fishGold==0&&m.skill[12]==0&&m.xp==0&&m.respecs==0,"点は相当のお金・釣りのお金は所持金へ・経験は捨てる");
   Campaign z;z.coins=~uint64_t(0)-5;z.xp=legacy::xpMax();z.skill[12]=60000;Campaign mz=z;migrateToTree(mz);CHECK(mz.coins==~uint64_t(0),"お金は 64bit で飽和（溢れない）");
   CHECK(legacy::refundCoins(0,200)==0&&legacy::refundCoins(144,132)>100000000ULL&&legacy::refundCoins(144,132)<~uint64_t(0),"段 132・144 点で億の桁（序盤のお金と比べて釣り合う）");}
  // 星の記憶・海の稼ぎは残る
  {Campaign c;c.memories=42;c.seasDone=5;c.seaEarned=999;c.xp=legacy::xpToReach(30);Campaign m=c;migrateToTree(m);CHECK(m.memories==42&&m.seasDone==5&&m.seaEarned==999,"星の記憶・海の数・稼ぎは移行で消えない");}
 }
 // ---- 4. 買い方: お金・親・上限・素材
 {Campaign c;c.coins=10000;Game g(c);CHECK(!g.buyNode(N_HUBD),"スキルの画面でなければ買えない");}
 {Game g;g.permanent.coins=100000;g.openSkills();CHECK(g.scene==Scene::Skills&&g.skillsFrom==Scene::Harbor,"港からスキルツリーの画面");
  CHECK(!g.canBuyNode(N_TANK)&&!g.buyNode(N_TANK),"親を買っていないマスは買えない");
  const uint64_t p0=g.nodePrice(N_HUBD);CHECK(p0<60&&g.buyNode(N_HUBD)&&g.permanent.coins==100000-p0&&g.nodeLevel(N_HUBD)==1,"入り口を買うと所持金が減る");
  const uint64_t p1=g.nodePrice(N_TANK);CHECK(g.buyNode(N_TANK)&&g.nodePrice(N_TANK)>p1&&g.nodeLevel(N_TANK)==1&&g.lastBuy==N_TANK,"次の段は高くなる");
  while(g.permanent.coins<g.nodePrice(N_TANK))g.permanent.coins=g.nodePrice(N_TANK);
  for(int k=0;k<10&&g.canBuyNode(N_TANK);k++){g.permanent.coins=~uint64_t(0);g.buyNode(N_TANK);}CHECK(g.nodeLevel(N_TANK)==def(N_TANK).maxLv&&!g.buyNode(N_TANK),"上限で止まる");
  g.permanent.coins=1;CHECK(!g.canBuyNode(N_JD1),"お金が足りなければ買えない");
  const auto&fx=g.skillFx();CHECK(fx.dive.lv[dive3::R_TANK]==float(def(N_TANK).maxLv),"買った段が潜水の効果へ");
  g.next();CHECK(g.scene==Scene::Harbor,"港へ戻れる");}
 {Game g;g.permanent.coins=~uint64_t(0);tt::own(g,N_F3_0);g.permanent.tree[N_F3_1]=0;g.permanent.tree[N_F3_0]=0;tt::own(g,N_F2_0,0);
  g.scene=Scene::Skills;CHECK(!g.canBuyNode(N_F3_0),"星船の技術は素材と部品も要る");
  g.permanent.mats={2,1,0,0};CHECK(g.canBuyNode(N_F3_0)&&g.buyNode(N_F3_0)&&g.permanent.mats[0]==0&&g.permanent.mats[1]==0&&g.skillFx().fishLv.star==1,"星船の技術 1: お金と素材を払う");
  g.permanent.mats={0,3,0,1};g.permanent.parts=5;CHECK(!g.canBuyNode(N_F3_1),"星船の技術 2 はゲルが足りない");g.permanent.mats[3]=2;g.now=chaos::ClockMin+86400;CHECK(g.buyNode(N_F3_1)&&g.permanent.parts==4&&g.permanent.fishSeenAt==g.now&&g.skillFx().fishLv.star==2,"星船の技術 2: 部品も払い、ウキの群れは買った時刻から数える");}
 // 釣りの「強化」はツリーの釣りの枝へ飛ぶ（釣りへ戻れる）
 {Game g;g.openFishing();g.openSkills(N_HUBF);CHECK(g.scene==Scene::Skills&&g.treeFocus==N_HUBF&&g.skillsFrom==Scene::Fishing,"釣りの強化はツリーの釣りの枝");g.next();CHECK(g.scene==Scene::Fishing,"戻ると釣りの画面");}
 // ---- 5. 効果の見せ方
 {char want[16];auto e=effText(N_S_SELL,3);snprintf(want,sizeof want,"x%.2f",std::pow(1+.25*GrowthK,3));CHECK(!std::strcmp(e.t,want)&&e.unit==0,"掛け算の見せ方は pw と同じ");e=effText(N_HERD0+3,1);CHECK(!std::strcmp(e.t,"x20.0"),"群れ倍率は N をそのまま見せる");
  e=effText(N_M_POW,20);CHECK(e.unit==0||e.unit==1,"掛け算は大きくなると万を使う");e=effText(N_TANK,2);CHECK(!std::strcmp(e.t,"+60"),"空気 +30 × 2 段");e=effText(N_REG,3);CHECK(!std::strcmp(e.t,"+24"),"呼吸器 8 × 3");e=effText(N_LIGHT,2);CHECK(!std::strcmp(e.t,"2"),"段だけのマス");}
 // ---- 6. 保存 V22
 Campaign c;c.coins=6000000000ULL;c.seaEarned=123456789012ULL;c.memories=42;c.seasDone=5;c.biomesSeen=0xfff;c.blueprints=3;c.dunCleared=1;
 {Game g(c);tt::own(g,N_S_SELL,7);tt::own(g,N_TANK,3);tt::own(g,N_BGLOW,1);tt::own(g,N_F1_2,1);tt::own(g,N_M_POW,5);tt::own(g,N_HULL0,1);tt::own(g,N_SUB2,2);tt::own(g,N_BL1,3);c=g.permanent;
  auto r=encode(c,9);Campaign d;uint32_t n=0;CHECK(r.size()==566&&decode(r,d,n)&&n==9,"V23 を往復できる");
  CHECK(d.coins==c.coins&&d.seaEarned==c.seaEarned&&d.memories==42&&d.seasDone==5&&d.tree==c.tree&&d.fishLine==0&&d.xp==0,"V22 の中身が全部戻る");
  auto j=encodeJournal(c,3);Campaign e;uint32_t gg=0;CHECK(j.size()==574&&decodeStored(j.data(),j.size(),e,gg)&&e.tree==c.tree&&e.coins==c.coins&&gg==3,"journal V11 を往復できる");
  CHECK(decodeStored(r.data(),r.size(),e,gg)&&e.tree==c.tree,"V22 の素の記録も読める");
  for(unsigned i=0;i<j.size();i+=5){auto x=j;x[i]^=1;CHECK(!inspectSlot(true,x.data(),x.size()).valid,"journal の 1 ビットの壊れを断る");}
  CHECK(!decodeStored(r.data(),r.size()-1,e,gg),"短い記録は断る");}
 {   // V21（旧い journal V10・素の 449）からの移行
  Campaign o;o.coins=777;o.xp=legacy::xpToReach(20);o.skill[12]=4;o.skill[13]=2;o.rig[dive3::R_TANK]=4;o.rig[dive3::R_REG]=2;o.fishLine=3;o.fishMarket=2;o.fishGold=900;o.fishEarned=900;o.fishStar=3;o.memories=7;o.seasDone=2;o.seaEarned=5000;
  auto r21=encodeV21(o,50);Campaign d;uint32_t n=0;CHECK(r21.size()==449&&decodeStored(r21.data(),r21.size(),d,n)&&n==50,"V21 の素の記録を読める");
  CHECK(d.tree[N_TANK]==4&&d.tree[N_REG]==2&&d.tree[N_F0_2]==1&&d.tree[N_F0_3]==0&&d.tree[N_F1_1]==1&&d.tree[N_F3_2]==1&&d.tree[N_HUBD]==1&&d.tree[N_JD1]==1&&d.tree[N_JF3]==1,"V21 の 9 部品・釣りの木は同じ効果のマス（親の分かれ道も付く）");
  CHECK(d.coins==777+900+legacy::refundCoins(legacy::spent(o.skill),20)&&d.xp==0&&d.skill==legacy::Levels{}&&d.fishGold==0&&d.memories==7&&d.seasDone==2&&d.seaEarned==5000,"点はお金へ・釣りのお金は所持金へ・経験は捨て・星の記憶は残る");
  JournalV10 j10{};put(j10,0,JournalMagicV10,4);std::copy(r21.begin(),r21.end(),j10.begin()+4);put(j10,453,checksum(j10.data(),453),4);Campaign e;
  CHECK(j10.size()==457&&decodeStored(j10.data(),j10.size(),e,n)&&e.tree==d.tree&&e.coins==d.coins,"journal V10 も同じ形で読む");
  // 移行したあとの再保存は V22 で、同じ中身に戻る（二重に払い戻さない）
  auto r22=encode(d,51);Campaign f;CHECK(decode(r22,f,n)&&f.tree==d.tree&&f.coins==d.coins,"移行後に保存し直しても二重に払い戻さない");
  Game gm(d);CHECK(gm.skillFx().fishLv.star==3&&gm.skillFx().fishLv.line==3&&gm.skillFx().fishLv.market==2,"移行したゲームの釣りの段はツリーから");
  auto& df=gm.skillFx().dive;CHECK(df.lv[dive3::R_TANK]==4&&df.lv[dive3::R_REG]==2,"移行したゲームの潜水の段はツリーから");}
 // 不正値を断る
 auto bad=[&](auto mut,const char*why)->int{auto r=encode(c,9);mut(r);put(r,TreeEnd,checksum(r.data(),TreeEnd),4);Campaign d;uint32_t n=0;if(decode(r,d,n)){std::printf("FAIL 不正値を通した: %s\n",why);return 1;}return 0;};
 if(bad([](Record&r){r[TreeOff+N_S_SELL]=40;},"段が上限を超える"))return 1;
 if(bad([](Record&r){r[TreeOff+N_JD1]=0;r[TreeOff+N_REG]=1;},"親を買っていないマスを持つ"))return 1;
 if(bad([](Record&r){r[TreeOff+0]=1;},"根に段がある"))return 1;
 if(bad([](Record&r){r[TreeOff+N_M_CORE]=1;},"星の記憶が足りないのに奥のマスを持つ"))return 1;
 if(bad([](Record&r){r[TreeOff+N_HULL4]=1;r[TreeOff+N_SUB2]=1;},"設計図が無いのに艇のマスを持つ"))return 1;
 if(bad([](Record&r){put(r,321,5,8);},"V22 なのに旧い経験が残っている"))return 1;
 if(bad([](Record&r){put(r,349+2*12,1,2);},"V22 なのに旧い点が残っている"))return 1;
 if(bad([](Record&r){r[236+dive3::R_TANK]=1;},"V22 なのに旧い装備の段が残っている"))return 1;
 if(bad([](Record&r){r[206]=2;},"釣りの段の写しがツリーと食い違う"))return 1;
 if(bad([](Record&r){put(r,337,2000000,4);},"星の記憶が天井を超える"))return 1;
 if(bad([](Record&r){put(r,313,5,8);},"4 バイトの写しと 64bit のお金が食い違う"))return 1;
 {auto r=encode(c,9);r[330]^=1;Campaign d;uint32_t n=0;CHECK(!decode(r,d,n),"チェックサムが合わない記録は断る");}
 // ---- 7. 星の記憶の式（対数）・売値への効き・リセット
 CHECK(memoryGain(0,false)==0&&memoryGain(1000,false)==4&&memoryGain(100000,false)==12&&memoryGain(100000000ULL,false)==24,"星の記憶は稼ぎの対数");
 CHECK(memoryGain(100000,true)==6&&memoryGain(100000,false,1.5)==18,"Lost は半分・獲得で増える");
 CHECK(memoryGain(~uint64_t(0),false)<100,"稼ぎが 64bit の最大でも星の記憶は暴れない");
 CHECK(std::fabs(memoryMul(10,.02)-std::pow(1.02,10))<1e-12,"星の記憶 1 つで +2%（掛け算）");
 {Campaign a;a.memories=10;Game g(a);Campaign b;Game h(b);CHECK(g.sellMul()>h.sellMul()*1.2&&std::fabs(g.sellMul()/h.sellMul()-std::pow(1.02,10))<1e-9,"星の記憶 10 で売値 +21.9%");
  g.permanent.tree[N_M_MUL]=0;tt::own(g,N_M_MUL,5);g.permanent.memories=20;CHECK(g.skillFx().memPer>.0219&&g.skillFx().memPer<.0221,"記憶の記憶: 効きが +2%/段（5 段で ×1.1）");
  CHECK(g.sellMul()>std::pow(1.022,20)*.999,"星の記憶の効きがそのまま売値に掛かる");
  // 取れ高（釣果）にも掛かる
  Game f(a);const auto bonus=f.fishBonusNow();CHECK(bonus.yieldPermille>=uint64_t(1000*std::pow(1.02,10))-2,"取れ高にも星の記憶が掛かる");}
 {Campaign d;d.day=7;d.seaEarned=100000;Game g(d);g.start();g.haul={3,1,0,0};g.cargo=4;g.finish(false);
  CHECK(g.outcome==End::Storm&&g.lastReset,"7 日目の帰還で海がリセットされる");CHECK(g.lastMemGain>=12&&g.permanent.memories==g.lastMemGain,"星の記憶を得る（稼ぎ 10 万で 12 以上）");
  CHECK(g.permanent.seaEarned==0&&g.permanent.seasDone==1&&g.permanent.epoch==1,"稼ぎは 0 へ・海の数が進む");
  Campaign l;l.day=3;l.seaEarned=100000;Game gl(l);gl.start();gl.finish(true);CHECK(gl.outcome==End::Lost&&gl.lastMemGain==6,"Lost でも星の記憶（半分）");}
 {Campaign m;m.tree={};Game g(m);tt::own(g,N_S_SELL,3);const double a=g.sellMul();CHECK(std::fabs(a-std::pow(1+.25*GrowthK,3))<1e-9,"売りの腕 3 段（効きは GrowthK で縮めた x1.075^3）");
  g.permanent.stock[0]=1;g.openMenu();const uint64_t before=g.permanent.coins;g.market(0);const uint64_t got=g.permanent.coins-before;CHECK(got>=uint64_t(price(0)*a)-1&&got<=uint64_t(price(0)*a)+1,"店の売上に倍率が掛かる");CHECK(g.permanent.seaEarned==got,"この海の稼ぎに数える");}
 // 序盤（何も買っていない・星の記憶なし）の売値は基準のまま
 {Campaign d;d.stock[0]=3;Game g(d);g.openMenu();CHECK(g.sellMul()==1.0,"最初の売値の倍率は 1");g.market(0);CHECK(g.permanent.coins==uint64_t(price(0)),"序盤の売値は基準のまま");}
 // 釣りで稼いだお金は 1 つの財布へ（スキルツリーを買うお金）
 {Game g;g.openFishing();g.castLine();for(int j=0;j<4000&&!g.fishIdle();j++){g.fishTick(j%50<25?-1:1);g.fishTap();}CHECK(g.fishIdle()&&g.permanent.coins==g.lastFish.coins&&g.permanent.fishEarned==g.lastFish.coins,"釣りのお金は所持金へ入る");}
 // ---- 群れ倍率: 画面の魚 1 匹を N 匹と数える（潜水も釣りも。最大の N だけが効き、掛け合わせない）
 {Game g;CHECK(g.skillFx().herd==1,"何も買わなければ 1 匹は 1 匹");tt::own(g,N_HERD3);CHECK(g.skillFx().herd==20,"群れ ×20（途中のマスの 2・5・10 は掛け合わせない）");
  CHECK(g.fishBonusNow().herd==20&&fish2::effects(g.fishLevels(),g.fishBonusNow()).herd==20,"釣りの Bonus へ流れる");
  g.permanent.coins=0;const uint64_t e1=g.earn(100000);const uint64_t e0=uint64_t(100000*g.sellMul()+1e-6);CHECK(e1==e0*20||e1==uint64_t(100000*g.sellMul()*20+1e-6),"潜水の売上は皿 1 つが 20 匹ぶん");
  fish2::Session s;fish2::Env env=fish2::makeEnv(0,0,false,~uint64_t(0));fish2::Bonus b;b.herd=10;s.start(5,fish2::Levels{6,0,0,0},b,env);
  for(int i=0;i<4000&&s.phase!=fish2::Phase::Done;i++){s.step(i%60<30?-1:1);if(s.phase==fish2::Phase::Splash&&i%3==0)s.tap();}
  CHECK(s.phase==fish2::Phase::Done&&s.result.fish==uint32_t(s.fishHooked)*10&&s.result.herd==uint32_t(s.fishHooked)*9,"釣り: 掛けた魚 1 匹が 10 匹（匹数・取れ高が 10 倍）");
  fish2::Session t;fish2::Env small=fish2::makeEnv(0,0,false,7);t.start(5,fish2::Levels{6,0,0,0},b,small);
  for(int i=0;i<4000&&t.phase!=fish2::Phase::Done;i++){t.step(i%60<30?-1:1);if(t.phase==fish2::Phase::Splash&&i%3==0)t.tap();}
  CHECK(t.result.fish<=7,"海の残りを超えて数えない");}
 // ---- 8. 短い数・64bit のお金
 {auto s=shortNum(9999);CHECK(!std::strcmp(s.text,"9999")&&s.unit==0,"10000 未満はそのまま");
  s=shortNum(12345);CHECK(!std::strcmp(s.text,"1.2")&&s.unit==1,"1.2 万");s=shortNum(350000);CHECK(!std::strcmp(s.text,"35")&&s.unit==1,"35 万");
  s=shortNum(140000000);CHECK(!std::strcmp(s.text,"1.4")&&s.unit==2,"1.4 億");s=shortNum(~uint64_t(0));CHECK(s.unit==4,"64bit の最大は京");}
 {Campaign d;d.coins=5000000000ULL;Game g(d);g.credit(1);CHECK(g.permanent.coins==5000000001ULL,"お金は 32bit を超える");g.credit(~uint64_t(0));CHECK(g.permanent.coins==~uint64_t(0),"お金は 64bit で飽和");}
 {const uint64_t big=priceOf(N_M_CORE,def(N_M_CORE).maxLv-1);CHECK(big<~uint64_t(0)/4&&big>1000000000ULL,"一番高いマスは億の桁で、64bit に収まる");CHECK(priceOf(N_HUBD,0)<60&&priceOf(N_TANK,0)>=60&&priceOf(N_TANK,0)<=150,"最初の値段は旧い工房（60）と近い");}
 std::printf("skills ok\n");return 0;
}
