// スキル・経験と段・星の記憶・桁で伸びるお金・保存 V19（WORLD_PLAN 6c）。
// 目的: 経験と段の式（1.15 倍・上限なし・64bit）、スキルの効き（掛け算・上限・点・開く条件）、星の記憶の式（対数）、短い数の表し方、
//       お金の 64bit 化、保存 V19（V18 からの移行・不正値を断る）が、数字を変えたときに黙って崩れないようにする。
#include "chaos/game.hpp"
#include "chaos/save.hpp"
#include "chaos/save_journal.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace chaos;
#define CHECK(c,msg) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);return 1;}}while(0)
static Game diveGame(Campaign c){Game g(c);g.start();return g;}
int main(){
 // ---- 経験と段
 CHECK(sk::needXp(1)==3000,"段 1 → 2 は 3000");
 for(int l=2;l<=sk::LevelMax;l++){uint64_t a=sk::needXp(l-1),b=sk::needXp(l);CHECK(b>=a*114/100&&b<=a*116/100,"必要経験は 1.15 倍ずつ");}
 CHECK(sk::levelOf(0)==1&&sk::levelOf(2999)==1&&sk::levelOf(3000)==2,"段の境");
 CHECK(sk::levelOf(sk::xpToReach(10))==10&&sk::levelOf(sk::xpToReach(10)-1)==9,"段 10 の境");
 CHECK(sk::levelOf(sk::xpMax())==sk::LevelMax,"64bit の天井でも段が決まる");
 CHECK(sk::xpToReach(sk::LevelMax+1)>sk::xpToReach(sk::LevelMax)&&sk::xpToReach(sk::LevelMax+1)<~uint64_t(0),"積み上げは 64bit に収まる（溢れない）");
 CHECK(sk::needXp(10)>=5000&&sk::needXp(10)<20000&&sk::needXp(30)>100000&&sk::needXp(30)<1000000&&sk::needXp(60)>5000000,"段 10 で万・段 30 で十万・段 60 で千万の桁");
 CHECK(sk::addXp(sk::xpMax(),1000)==sk::xpMax()&&sk::addXp(~uint64_t(0)-1,100)==sk::xpMax(),"経験は天井で止まる（溢れて 0 に戻らない）");
 {auto p=sk::progressOf(sk::xpToReach(7)+123);CHECK(p.level==7&&p.into==123&&p.need==sk::needXp(7),"段の中の経験");}
 // 段が上がるほど 1 回で入る量も桁で増える（同じ生の量でも段 40 は段 1 の 50 倍以上）
 CHECK(sk::xpGain(100,40,1)>sk::xpGain(100,1,1)*50,"段が上がると入る経験も桁で増える");
 CHECK(sk::xpGain(1e30,40,1)==~uint64_t(0),"経験の増分は飽和する");
 CHECK(sk::pointsTotal(1)==0&&sk::pointsTotal(2)==1&&sk::pointsTotal(10)==10&&sk::pointsTotal(20)==21,"点は段 1 つで 1・10 段ごとに追加で 1");
 // 値段の膨らみ: 段 12 まで基準のまま
 CHECK(sk::scalePrice(420,12)==420&&sk::scalePrice(420,1)==420&&sk::scalePrice(420,40)>420*20,"値段は段 12 まで基準・以降指数");
 CHECK(sk::respecCost(0,1)==500&&sk::respecCost(3,1)==4000&&sk::respecCost(60,1)>sk::respecCost(20,1),"振り直しの値段は回数で指数");
 // ---- スキル
 CHECK(sk::SkillCount==33,"スキルは 33（5 本 × 6 ＋ 星の記憶 3）");
 for(int t=0;t<sk::TreeCount;t++){int roots=0,ougi=0;for(int i=0;i<sk::SkillCount;i++){const auto&d=sk::def(i);if(d.tree!=t)continue;roots+=d.kind==sk::K_ROOT;ougi+=d.kind==sk::K_OUGI;if(d.kind==sk::K_ROOT)CHECK(d.cap==sk::Inf,"根元は上限なし");else CHECK(d.cap>0,"奥・奥義は上限あり");if(d.kind==sk::K_OUGI)CHECK(d.cap==1,"奥義は 1 段");}CHECK(roots==1&&ougi==1,"木ごとに根元 1・奥義 1");}
 {sk::Levels l{};CHECK(sk::canRaise(l,0,2,12)&&!sk::canRaise(l,0,1,12),"点が無ければ上げられない（段 2 で 1 点）");
  CHECK(!sk::canRaise(l,0,50,13),"奥は根元の段が足りないと開かない");
  l[12]=3;CHECK(sk::canRaise(l,0,50,13),"根元 3 段で奥が開く");
  CHECK(!sk::canRaise(l,0,50,30),"星の記憶のスキルは記憶が足りないと開かない");CHECK(sk::canRaise(l,10,50,30),"星の記憶 10 で最初の上位が開く");
  l[13]=10;CHECK(!sk::canRaise(l,0,200,13),"奥は上限で止まる");
  l[12]=65000;CHECK(sk::canRaise(l,0,240,12)==true||sk::spent(l)>sk::pointsTotal(240),"根元は段を重ねられる（天井は保存の uint16）");}
 {sk::Levels a{},b{};b[12]=1;double e1=sk::computeFx(b,0).sellMul;b[12]=2;double e2=sk::computeFx(b,0).sellMul;
  CHECK(std::fabs(e1-1.10)<1e-9&&std::fabs(e2-1.21)<1e-9,"売値 ×1.10 → ×1.21（掛け算）");
  b[12]=60;CHECK(sk::computeFx(b,0).sellMul>300,"根元は段を重ねると桁で伸びる（×1.10^60）");
  CHECK(sk::computeFx(a,0).sellMul==1&&sk::computeFx(a,0).dive.airAdd==0&&sk::computeFx(a,0).fish.cap==0,"スキル無しは何も変えない");
  a[0]=10;CHECK(std::fabs(sk::computeFx(a,0).dive.airAdd-90)<1e-4,"息が長い: 空気 +9/段");
  auto e=dive3::effects(dive3::RigLevels{},sk::computeFx(a,0).dive);CHECK(e.airMax>=269.9f&&e.airMax<=270.1f,"空気は dive3::effects の Bonus に足されて効く");
  sk::Levels f{};f[8]=7;auto fe=fish2::effects(fish2::Levels{},fish2::Bonus{}),fe2=fish2::effects(fish2::Levels{},sk::computeFx(f,0).fish);CHECK(fe2.catchCap==fe.catchCap+7,"掛かる数は fish2::effects の Bonus に足されて効く");
  sk::Levels m{};m[30]=5;CHECK(std::fabs(sk::computeFx(m,10).memPer-.04)<1e-9,"倍率の倍率: 星の記憶の効きが +20%/段");}
 // ---- 星の記憶の式（対数）
 CHECK(sk::memoryGain(0,false)==0&&sk::memoryGain(1000,false)==4&&sk::memoryGain(100000,false)==12&&sk::memoryGain(100000000ULL,false)==24,"星の記憶は稼ぎの対数");
 CHECK(sk::memoryGain(100000,true)==6&&sk::memoryGain(100000,false,1.5)==18,"Lost は半分・獲得スキルで増える");
 CHECK(sk::memoryGain(~uint64_t(0),false)<100,"稼ぎが 64bit の最大でも星の記憶は暴れない");
 CHECK(std::fabs(sk::memoryMul(10,.02)-std::pow(1.02,10))<1e-12,"星の記憶 1 つで +2%（掛け算）");
 // ---- 短い数
 {auto s=shortNum(9999);CHECK(!std::strcmp(s.text,"9999")&&s.unit==0,"10000 未満はそのまま");
  s=shortNum(12345);CHECK(!std::strcmp(s.text,"1.2")&&s.unit==1,"1.2 万");s=shortNum(350000);CHECK(!std::strcmp(s.text,"35")&&s.unit==1,"35 万");
  s=shortNum(140000000);CHECK(!std::strcmp(s.text,"1.4")&&s.unit==2,"1.4 億");s=shortNum(~uint64_t(0));CHECK(s.unit==4,"64bit の最大は京");
  s=shortNum128((unsigned __int128)100000000000000000000.0L*3);CHECK(s.unit==5,"垓");}
 // ---- お金は 64bit
 {Campaign c;c.coins=5000000000ULL;Game g(c);g.credit(1);CHECK(g.permanent.coins==5000000001ULL,"お金は 32bit を超える");g.credit(~uint64_t(0));CHECK(g.permanent.coins==~uint64_t(0),"お金は 64bit で飽和");}
 // ---- 潜水の経験・売値・星の記憶・リセット
 {Campaign c;auto g=diveGame(c);g.haul={4,2,1,1};g.cargo=8;g.xpShards=10;g.xpDeepest=3;g.xpDeepestSet=true;g.finish(false);
  CHECK(g.diveXp.gain>0&&g.permanent.xp==g.diveXp.after&&g.diveXp.before==0,"潜水で経験が入る");
  CHECK(g.diveLevelUp().from==1,"結果の段の記録");
  Campaign c2;auto g2=diveGame(c2);g2.haul={4,2,1,1};g2.cargo=8;g2.xpShards=10;g2.xpDeepest=11;g2.xpDeepestSet=true;g2.finish(false);
  CHECK(g2.diveXp.gain>g.diveXp.gain,"深いほど経験が多い");
  Campaign c3;auto g3=diveGame(c3);g3.haul={4,2,1,1};g3.cargo=8;g3.xpDeepest=3;g3.xpDeepestSet=true;g3.xpChain=8;g3.finish(false);
  Campaign c4;auto g4=diveGame(c4);g4.haul={4,2,1,1};g4.cargo=8;g4.xpDeepest=3;g4.xpDeepestSet=true;g4.finish(false);
  CHECK(g3.diveXp.gain>g4.diveXp.gain,"コンボが長いほど経験が多い");
  Campaign c5;auto g5=diveGame(c5);g5.haul={4,2,1,1};g5.cargo=8;g5.finish(true);CHECK(g5.diveXp.gain>0&&g5.diveXp.gain<g4.diveXp.gain,"Lost の経験は 3 割");}
 {Campaign c;c.skill[12]=10;c.xp=sk::xpToReach(12);Game a(c);Campaign d=c;d.skill[12]=0;Game b(d);
  CHECK(a.sellMul()>b.sellMul()*2.5,"売値の倍率はスキルで掛かる");
  a.permanent.stock[0]=1;a.openMenu();uint64_t before=a.permanent.coins;a.market(0);uint64_t got=a.permanent.coins-before;CHECK(got>uint64_t(price(0)*a.sellMul()*0.99)&&got>price(0)*2,"店の売上に倍率が掛かる");
  CHECK(a.permanent.seaEarned==got,"この海の稼ぎに数える");}
 {Campaign c;c.day=7;c.xp=sk::xpToReach(20);c.seaEarned=100000;auto g=diveGame(c);g.haul={3,1,0,0};g.cargo=4;g.finish(false);
  CHECK(g.outcome==End::Storm&&g.lastReset,"7 日目の帰還で海がリセットされる");CHECK(g.lastMemGain>=12&&g.permanent.memories==g.lastMemGain,"星の記憶を得る（稼ぎ 10 万で 12 以上）");
  CHECK(g.permanent.seaEarned==0&&g.permanent.seasDone==1&&g.permanent.epoch==1,"稼ぎは 0 へ・海の数が進む");
  CHECK(g.permanent.xp>=sk::xpToReach(20)&&g.permanent.coins>0,"経験・お金はリセットで消えない");
  Campaign m=g.permanent;Game h(m);CHECK(h.sellMul()>1.0&&h.xpMul()>1.0,"星の記憶で売値・経験が上がる");
  Campaign l;l.day=3;l.seaEarned=100000;auto gl=diveGame(l);gl.finish(true);CHECK(gl.outcome==End::Lost&&gl.lastMemGain==6,"Lost でも星の記憶（半分）");}
 // 序盤（段 1・スキル無し・星の記憶無し）の売値は今のまま（最初の 30 分の手触りを変えない）
 {Campaign c;c.stock[0]=3;Game g(c);g.openMenu();CHECK(g.sellMul()==1.0,"段 1 の売値の倍率は 1");g.market(0);CHECK(g.permanent.coins==uint64_t(price(0)),"序盤の売値は基準のまま");
  Campaign d;d.xp=sk::xpToReach(6);Game h(d);CHECK(h.sellMul()<1.4,"段 6（最初の 30 分の終わり）でも売値は 1.4 倍未満");CHECK(h.rigCoinsNow(0,0)==uint64_t(dive3::rigCoins(0,0)),"序盤の工房の値段は変わらない");}
 // ---- スキルの買い方・振り直し
 {Campaign c;c.xp=sk::xpToReach(11);Game g(c);g.openSkills();CHECK(g.scene==Scene::Skills,"港からスキルの画面");
  int pts=sk::pointsLeft(g.permanent.skill,g.playerLevel());CHECK(pts==11,"段 11 は点 11（10 + 10 段の追加 1）");
  for(int i=0;i<11;i++)CHECK(g.raiseSkill(12),"根元を重ねる");CHECK(!g.raiseSkill(12),"点が尽きたら上げられない");CHECK(g.permanent.skill[12]==11,"段が積まれる");
  g.permanent.coins=10000;uint64_t cost=g.respecCost();CHECK(cost==500,"最初の振り直しは 500");CHECK(g.respec()&&g.permanent.skill[12]==0&&g.permanent.coins==10000-500&&g.permanent.respecs==1,"振り直し");
  CHECK(g.respecCost()==1000,"2 回目は倍");g.next();CHECK(g.scene==Scene::Harbor,"港へ戻れる");}
 // ---- 保存 V19
 Campaign c;c.coins=6000000000ULL;c.xp=sk::xpToReach(40)+5;c.seaEarned=123456789012ULL;c.memories=42;c.seasDone=5;c.respecs=2;c.skill[12]=20;c.skill[13]=4;c.skill[30]=3;
 {auto r=encode(c,9);Campaign d;uint32_t n=0;CHECK(r.size()==419&&decode(r,d,n)&&n==9,"V19 を往復できる");
  CHECK(d.coins==c.coins&&d.xp==c.xp&&d.seaEarned==c.seaEarned&&d.memories==42&&d.seasDone==5&&d.respecs==2&&d.skill==c.skill,"V19 の中身が全部戻る");
  auto j=encodeJournal(c,3);Campaign e;uint32_t g=0;CHECK(decodeStored(j.data(),j.size(),e,g)&&e.xp==c.xp&&e.coins==c.coins,"journal V8 を往復できる");}
 {Campaign old;old.coins=777;old.best=4;auto r18=encodeV18(old,5);Campaign d;uint32_t n=0;CHECK(decode(r18,d,n)&&d.coins==777&&d.xp==0&&d.skill[12]==0&&d.memories==0,"V18 の保存は経験 0・スキル 0・星の記憶 0 で読む");
  Campaign big=old;big.coins=6000000000ULL;auto r18b=encodeV18(big,5);Campaign d2;CHECK(decode(r18b,d2,n)&&d2.coins==0xffffffffULL,"V18 の 4 バイトは頭打ちの写し");
  JournalV7 j7{};put(j7,0,JournalMagicV7,4);std::copy(r18.begin(),r18.end(),j7.begin()+4);put(j7,317,checksum(j7.data(),317),4);Campaign e;uint32_t g=0;
  CHECK(decodeStored(j7.data(),j7.size(),e,g)&&e.coins==777,"journal V7（旧い）を読める");
  Campaign v19=old;auto r19=encode(v19,6);CHECK(decodeStored(r19.data(),r19.size(),e,g)&&e.coins==777,"V19 の素の記録も journal 経由で読める");}
 // 不正値を断る
 auto bad=[&](auto mut,const char*why)->int{auto r=encode(c,9);mut(r);put(r,sk::SkillCount*2+349,checksum(r.data(),sk::SkillCount*2+349),4);Campaign d;uint32_t n=0;if(decode(r,d,n)){std::printf("FAIL 不正値を通した: %s\n",why);return 1;}return 0;};
 if(bad([](Record&r){put(r,321,~uint64_t(0),8);},"経験が天井を超える"))return 1;
 if(bad([](Record&r){put(r,349+2*12,2000,2);},"点を使いすぎ"))return 1;
 if(bad([](Record&r){put(r,349+2*13,11,2);},"奥の上限を超える"))return 1;
 if(bad([](Record&r){put(r,349+2*32,1,2);},"星の記憶が足りないのに上位を持つ"))return 1;
 if(bad([](Record&r){put(r,337,2000000,4);},"星の記憶が天井を超える"))return 1;
 if(bad([](Record&r){put(r,341,0,4);},"海を 1 つも終えていないのに星の記憶"))return 1;
 if(bad([](Record&r){put(r,313,5,8);},"4 バイトの写しと 64bit のお金が食い違う"))return 1;
 {auto r=encode(c,9);r[330]^=1;Campaign d;uint32_t n=0;CHECK(!decode(r,d,n),"チェックサムが合わない記録は断る");}
 {auto r=encode(c,9);Campaign d;uint32_t n=0;CHECK(!decodeStored(r.data(),r.size()-1,d,n),"短い記録は断る");}
 std::printf("skills ok\n");return 0;
}
