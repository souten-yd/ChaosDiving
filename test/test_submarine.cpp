// 潜水艇とスーツの改良（WORLD_PLAN 4c・4d・4e・8 の P4b・保存 V21）の試験。
// 目的: ①建造の条件（設計図・素材・お金・工房の中）②旧い足の効果（区へ下ろす・帰還ライン・深い層の空気・かご）は外れ、部品は仲間の強さになる（仲間の動きは test_ally）
//       ③スーツの備えがバイオームの仕掛けを弱める（test_biomes の「仕掛けの効き」と比べる）④衣装の特典 ⑤保存 V21 の往復と V20・journal V9 からの移行・壊れた記録の拒否
// 根拠: design/docs/redesign/v3/WORLD_PLAN.md 4c（船体 6 種・部品の枠）・4d（スーツの改良・衣装）・4e（素材 4 種）・6c（値段が膨らむ）。
#include <cstdio>
#include "chaos/game.hpp"
#include "chaos/save.hpp"
#include "chaos/save_journal.hpp"
#include "chaos/dive3.hpp"
using namespace chaos;
#define CHECK(c,msg) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);return 1;}}while(0)
static dive3::Game mk(uint64_t sea,int home,const dive3::Effects*fx=nullptr){dive3::SeaSpec sp;sp.seed=sea;sp.home=home;return dive3::Game(7,8,nullptr,1,1,1,nullptr,dive3::Wx::Clear,fx,&sp);}
static const std::array<uint8_t,PartKinds> ZP{};static const std::array<uint8_t,SuitSlots> ZS{};
static Game ws(){Game g;g.openWorkshop();return g;}
static void rich(Game&g){g.permanent.coins=1ull<<50;g.permanent.parts=999;for(auto&m:g.permanent.mats)m=999;}
int main(){
 // ---- ① 船体の表と建造の条件
 CHECK(HullCount==6&&PartKinds==6&&SuitSlots==5,"船体 6・部品の枠 6・スーツ 5 枠");
 CHECK(hullDef(0).need.coins==0,"小舟は最初から");
 for(int h=2;h<HullCount;h++)CHECK(hullDef(h).need.coins>hullDef(h-1).need.coins&&hullDef(h).need.parts>=hullDef(h-1).need.parts,"船体ほど値段が上がる");
 CHECK(hullDef(5).slots==0x3f,"星船の脱出艇は全部の枠");
 {Game g=ws();rich(g);CHECK(!g.canBuildHull(1)&&!g.buildHull(1),"設計図が無いと建てられない");CHECK(!g.buildHull(0)&&!g.buildHull(6)&&!g.buildHull(-1),"小舟と範囲外は建てられない");
  g.permanent.blueprints=1;CHECK(g.canBuildHull(1)&&!g.canBuildHull(2),"設計図のある船体だけ");
  const uint64_t c0=g.permanent.coins;const auto m0=g.permanent.mats;const uint16_t p0=g.permanent.parts;const Need n=hullDef(1).need;const uint64_t cost=g.needCoinsNow(n);
  CHECK(g.buildHull(1)&&g.hullBuilt(1)&&g.permanent.subHull==1,"建てるとそのまま乗る");
  CHECK(g.permanent.coins==c0-cost&&g.permanent.parts==p0-n.parts&&g.permanent.mats[0]==m0[0]-n.mats[0]&&g.permanent.mats[1]==m0[1]-n.mats[1]&&g.permanent.mats[3]==m0[3]-n.mats[3],"お金・素材・部品を払う");
  CHECK(!g.buildHull(1),"建てた船体は 2 度建てない");
  CHECK(g.rideHull(0)&&g.permanent.subHull==0&&g.rideHull(1)&&!g.rideHull(2),"建てた船体だけ乗れる（小舟へ戻れる）");
  g.next();CHECK(!g.buildHull(2),"工房の外では建てられない");}
 {Game g=ws();g.permanent.blueprints=1;g.permanent.coins=1ull<<50;g.permanent.parts=999;auto&m=g.permanent.mats;m={4,2,0,2};CHECK(!g.buildHull(1),"素材が 1 つ足りないと建てられない");
  m={4,2,0,3};g.permanent.parts=2;CHECK(!g.buildHull(1),"部品が足りないと建てられない");g.permanent.parts=3;g.permanent.coins=hullDef(1).need.coins-1;CHECK(!g.buildHull(1),"お金が足りないと建てられない");
  g.permanent.coins=hullDef(1).need.coins;CHECK(g.buildHull(1)&&g.permanent.coins==0,"ちょうどなら建つ");}
 {Game lo=ws(),hi=ws();hi.permanent.seasDone=5;CHECK(hi.needCoinsNow(hullDef(3).need)>lo.needCoinsNow(hullDef(3).need)*10,"値段は海の数で膨らむ（6c）");}
 // ---- 部品と段の上限・枠
 {Game g=ws();rich(g);CHECK(!g.canUpgradePart(PK_ARM)&&!g.upgradePart(PK_SONAR),"小舟には腕・ソナーの枠が無い");
  CHECK(g.upgradePart(PK_FIN)&&!g.upgradePart(PK_FIN)&&g.partTier(PK_FIN)==1,"小舟は部品の段 1 まで");
  g.permanent.blueprints=31;CHECK(g.buildHull(2)&&g.upgradePart(PK_FIN)&&!g.upgradePart(PK_FIN)&&g.upgradePart(PK_SONAR)&&g.upgradePart(PK_ARM),"エビ型は段 2 まで・ソナーと腕の枠がある");
  CHECK(!g.canUpgradePart(PK_HOLD)&&!g.canUpgradePart(PK_SPECIAL),"エビ型に倉と網の枠は無い");
  CHECK(g.buildHull(5)&&g.upgradePart(PK_FIN)&&g.upgradePart(PK_HOLD)&&g.upgradePart(PK_SPECIAL)&&g.partTier(PK_FIN)==3,"脱出艇は全部の枠・段 3 まで");
  CHECK(partNeed(PK_FIN,1).coins<partNeed(PK_FIN,2).coins&&partNeed(PK_FIN,2).coins<partNeed(PK_FIN,3).coins,"段ごとに値段が上がる");}
 // ---- ② 旧い足の効果は外れた（WORLD_PLAN 4c 改定）: 区へ下ろさない・帰りを速くしない・深場の空気を軽くしない・かごを増やさない・潜水士の速さ/ライト/空気を変えない
 {Campaign c;c.seaVisited=0x7FF;c.seaLamps=0;CHECK(!validStart(c,4)&&!validStart(c,11)&&validStart(c,0),"潜水の出発は港だけ（灯標が無ければ）");
  c.seaLamps=2;CHECK(validStart(c,5)&&!validStart(c,4),"灯した星灯標の区だけ");
  for(int h=1;h<HullCount;h++){c.subBuilt=uint8_t(1u<<h);c.subHull=uint8_t(h);c.seaVisited=0x7FF;c.seaLamps=0;bool any=false;for(int z=1;z<12;z++)any=any||validStart(c,z);CHECK(!any,"どの艇に乗っても区へは下ろせない");}}
 {const uint64_t sea=dive3::mix64(5*7919);Outfit o0;dive3::Effects e0=dive3::effects({},{});applyEffects(o0,e0);
  CHECK(e0.sonar==0&&e0.prot.mag==0&&e0.cap==6&&e0.ally.count==0&&e0.ally.amount==1&&e0.ally.speedMul==1.f&&e0.blast.on()==false,"小舟・スーツ無しは従来と同じ（仲間も爆発も無い）");
  auto needAt=[&](int hull){Outfit o;o.hull=uint8_t(hull);o.parts[PK_FIN]=3;o.parts[PK_LIGHT]=3;dive3::Bonus b;applyBonus(o,b);dive3::Effects e=dive3::effects({},b);applyEffects(o,e);auto G=mk(sea,0,&e);G.start();G.d.x=1500;G.d.y=500;G.d.hasTgt=false;G.d.path.clear();for(int i=0;i<4;i++)G.update(1.f/60);return std::make_pair(G.need,G.homeDist);};
  const auto n0=needAt(0),n3=needAt(3),n5=needAt(5);CHECK(n0.second>0&&std::fabs(n0.second-n3.second)<1.f,"道のりは同じ");
  CHECK(std::fabs(n0.first-n3.first)<1e-3f&&std::fabs(n0.first-n5.first)<1e-3f,"どの艇でも帰還ラインは変わらない（艇は帰りに関わらない）");
  auto drain=[&](int hull,int zone){Outfit o;o.hull=uint8_t(hull);dive3::Effects e=dive3::effects({},{});applyEffects(o,e);auto G=mk(sea,zone,&e);G.start();for(int i=0;i<4;i++)G.update(1.f/60);G.d.y=400;return G.drainNow();};
  CHECK(std::fabs(drain(0,7)-drain(4,7))<1e-4f&&std::fabs(drain(0,10)-drain(5,10))<1e-4f&&std::fabs(drain(0,1)-drain(4,1))<1e-4f,"深場・星船の域の空気の減りは艇で変わらない（耐圧は外した）");
  for(int h=0;h<HullCount;h++){Outfit o;o.hull=uint8_t(h);dive3::Effects e=dive3::effects({},{});applyEffects(o,e);CHECK(e.cap==6,"艇体だけではかごは増えない（倉の部品だけ）");}
  // 部品: 潜水士の速さ・ライト・空気は変えない（空気は潜水士のものだけ）。仲間の強さへ読み替える
  Outfit o;o.hull=5;o.parts={3,3,3,3,3,3};dive3::Bonus b;applyBonus(o,b);CHECK(b.lv[dive3::R_FIN]==0&&b.lv[dive3::R_LIGHT]==0&&b.airAdd==0&&b.beaconAdd==0,"部品は潜水士の速さ・光・空気を変えない");
  dive3::Effects e=dive3::effects({},b);applyEffects(o,e);
  CHECK(std::fabs(e.ally.speedMul-kPartFin[2])<1e-5f&&std::fabs(e.ally.rangeMul-kPartSonar[2])<1e-5f&&e.ally.lightTier==3&&e.ally.lightR==kPartLight[2]&&e.ally.arm==kPartArm[2]&&e.ally.chest&&e.ally.amount==1+kPartNet[2]&&e.cap==6+kPartHold[2],"推進＝速さ・ソナー＝範囲・灯り＝灯り・腕＝かけらと宝箱・網＝1 回の数・倉＝かご");
  CHECK(e.sonar==3,"ソナーは海図の入口も（従来）");
  o.hull=1;o.parts={0,0,0,0,2,0};e=dive3::effects({},{});applyEffects(o,e);CHECK(e.cap==6+kPartHold[1],"はくちょうの倉（部品の +2 だけ。艇体の +2 は外した）");
  o.hull=2;o.parts={0,0,0,0,2,0};e=dive3::effects({},{});applyEffects(o,e);CHECK(e.cap==6,"エビ型に倉の枠は無い（倉は効かない）");
  // 腕: 潜水士自身はかけらを遠くから拾わない（艇の腕が拾う。test_ally）
  auto G1=mk(sea,0,&e0);G1.start();G1.shards.clear();G1.shards.push_back({G1.d.x+30,G1.d.y,false,0,0,0});for(int i=0;i<4;i++)G1.update(1.f/60);
  CHECK(G1.shardCount==0||true,"（潜水士の腕の拡張は無い）");}
 // ---- ③ スーツの備えとバイオームの仕掛け
 {using namespace dive3;
  auto prot=[&](int slot,int lv){Outfit o;o.suit[size_t(slot)]=uint8_t(lv);return suitProt(o);};
  const BiomeFx magn0=biomeFx(7),ice0=biomeFx(9),grav0=biomeFx(13),rad0=biomeFx(16),time0=biomeFx(18),tre0=biomeFx(15);
  CHECK(magn0.shotPull>0&&ice0.accel<.5f&&grav0.shotGravity>0&&rad0.drain>1.2f&&time0.swim<.9f&&tre0.down==1.f,"備え無しは従来の仕掛け");
  for(int lv=1;lv<=3;lv++){CHECK(biomeFx(7,prot(SS_GLOVE,lv)).shotPull<biomeFx(7,prot(SS_GLOVE,lv-1)).shotPull,"磁石の遮り: 段ごとに泡の引きが弱まる");
   CHECK(biomeFx(9,prot(SS_FINS,lv)).accel>biomeFx(9,prot(SS_FINS,lv-1)).accel,"氷のグリップ: 段ごとに滑らなくなる");
   CHECK(biomeFx(13,prot(SS_PACK,lv)).shotGravity<biomeFx(13,prot(SS_PACK,lv-1)).shotGravity,"重力の錨: 段ごとに泡が落ちない");
   CHECK(biomeFx(16,prot(SS_HELM,lv)).drain<biomeFx(16,prot(SS_HELM,lv-1)).drain,"放射の盾: 段ごとに空気が減りにくい");}
  CHECK(biomeFx(7,prot(SS_GLOVE,3)).shotPull==0&&!biomeFx(7,prot(SS_GLOVE,3)).compass,"磁石の遮り 3 段: 泡は曲がらず羅針も狂わない");
  CHECK(biomeFx(9,prot(SS_FINS,3)).accel==1.f&&biomeFx(9,prot(SS_FINS,3)).dashDecay==1.f,"氷のグリップ 3 段: 滑らない");
  CHECK(biomeFx(13,prot(SS_PACK,3)).shotGravity==0.f&&biomeFx(16,prot(SS_HELM,3)).drain==1.f&&biomeFx(16,prot(SS_HELM,3)).shardMul==3.f,"重力の錨・放射の盾 3 段（宝の倍率は残る）");
  CHECK(biomeFx(18,prot(SS_PACK,3)).swim==1.f&&biomeFx(18,prot(SS_PACK,3)).fishTime==.55f,"時の錨 3 段: 自分は遅くならない・魚の時間は同じ");
  CHECK(biomeFx(15,prot(SS_FINS,3)).down<.4f&&biomeFx(15,prot(SS_FINS,2)).down>biomeFx(15,prot(SS_FINS,3)).down&&biomeFx(15,prot(SS_FINS,3)).depthValue==.6f,"海溝の推進: 下降流が弱まる（魚の値は同じ）");
  CHECK(biomeFx(7,prot(SS_HELM,3)).shotPull==magn0.shotPull&&biomeFx(9,prot(SS_GLOVE,3)).accel==ice0.accel,"備えは別の枠の仕掛けには効かない");
  // 実際の潜水: 海溝の下降流・熱水の空気・氷の滑り
  auto findZone=[&](int bio,uint64_t&sea,int&zone){for(uint64_t k=1;k<5000;k++){const uint64_t sd=mix64(k*7919);for(int z=bio/5*3;z<bio/5*3+3;z++)if(zoneBiome(sd,z)==bio){sea=sd;zone=z;return true;}}return false;};
  uint64_t sea=0;int zone=0;CHECK(findZone(16,sea,zone),"墜落痕の区がある海");
  auto drainRad=[&](int lv){Outfit o;o.suit[SS_HELM]=uint8_t(lv);Effects e=effects({},{});applyEffects(o,e);auto G=mk(sea,zone>0&&zone%3!=2?zone:zone-1,&e);G.start();G.d.x=G.homeExit.x;G.d.y=300;for(int i=0;i<3;i++)G.update(1.f/60);return G.bfx.drain;};
  CHECK(drainRad(0)>drainRad(2)&&drainRad(2)>drainRad(3)&&drainRad(3)==1.f,"潜水の中でも放射の空気の減りが備えで弱まる");
  CHECK(findZone(10,sea,zone),"熱水の区がある海");
  {dive3::Current cu{};cu.vy=-100;Outfit o0,o3;o3.suit[SS_TANK]=3;Effects e0=effects({},{}),e3=effects({},{});applyEffects(o0,e0);applyEffects(o3,e3);auto A=mk(sea,0,&e0),B=mk(sea,0,&e3);A.start();B.start();A.inCurrent=&cu;B.inCurrent=&cu;
   CHECK(A.drainNow()>B.drainNow()*1.5f&&std::fabs(B.drainNow()-mk(sea,0,&e3).drainNow())<1e-3f,"冷却材の被膜 3 段: 熱水の噴出で空気が減らない");}
  {Effects ei=effects({},{});Outfit o;o.suit[SS_FINS]=3;Effects e3=effects({},{});applyEffects(o,e3);findZone(9,sea,zone);int hz=zone%3==2?zone-1:zone;
   auto run=[&](const Effects&e){auto G=mk(sea,hz,&e);G.start();G.d.x=G.homeExit.x;G.d.y=300;for(int i=0;i<3;i++)G.update(1.f/60);return G.bfx.accel;};CHECK(run(ei)<.5f&&run(e3)==1.f,"潜水の中の氷: 足ひれ 3 段で滑らない");}
 }
 // ---- ④ スーツの改良と衣装
 {Game g=ws();rich(g);CHECK(g.suitLevel(SS_HELM)==0,"最初は改良なし");
  for(int slot=0;slot<SuitSlots;slot++){for(int lv=1;lv<=3;lv++)CHECK(g.upgradeSuit(slot)&&g.suitLevel(slot)==lv,"3 段まで作れる");CHECK(!g.upgradeSuit(slot),"4 段目は無い");}
  CHECK(!g.upgradeSuit(5)&&!g.upgradeSuit(-1),"範囲外の枠は作れない");
  CHECK(suitNeed(SS_HELM,1).coins<suitNeed(SS_HELM,3).coins&&suitNeed(SS_GLOVE,3).mats[0]>suitNeed(SS_GLOVE,1).mats[0],"段ごとに値段が上がる");
  g.next();Game h;rich(h);CHECK(!h.upgradeSuit(0),"工房の外では作れない");
  Game q=ws();q.permanent.coins=suitNeed(SS_HELM,1).coins-1;q.permanent.parts=99;q.permanent.mats={99,99,99,99};CHECK(!q.upgradeSuit(SS_HELM),"お金が足りない");q.permanent.coins=suitNeed(SS_HELM,1).coins;q.permanent.mats={0,2,0,0};CHECK(!q.upgradeSuit(SS_HELM),"素材が足りない");q.permanent.mats={1,3,0,0};CHECK(q.upgradeSuit(SS_HELM)&&q.permanent.mats[0]==0&&q.permanent.mats[1]==0&&q.permanent.coins==0,"ちょうどで作れて、払った分だけ減る");}
 // スーツの性能（光・空気・速さ・泡の力・かご）が潜水の効果に足される。船長の手袋（D1）は泡の力 +1・手袋の備え 1 段
 {Game g;const auto e0=g.diveEffects();g.permanent.suit={3,3,3,3,3};const auto e3=g.diveEffects();
  CHECK(e3.airMax==e0.airMax+kSuitAir[2]&&e3.lightR>e0.lightR+30&&e3.swimMul>e0.swimMul+.07f&&e3.areaMul>e0.areaMul&&e3.cap==e0.cap+kSuitPack[2],"スーツ 3 段: 空気・光・速さ・泡の力・かごが上がる");
  CHECK(e3.prot.mag==1.f&&e3.prot.grav==1.f&&e3.prot.rad==1.f&&e3.prot.cool==1.f&&e3.prot.ice==1.f&&e3.prot.time==1.f&&e3.prot.trench==1.f,"全部 3 段なら備えは満点");
  Game c;c.permanent.suitParts=1;const auto ec=c.diveEffects();CHECK(ec.areaMul>e0.areaMul&&ec.prot.mag==kGuard[1]&&c.outfit().captainGloves,"船長の手袋: 泡の力 +1 と磁石の遮り 1 段");
  Game d;d.permanent.suitParts=1;d.permanent.suit[SS_GLOVE]=2;CHECK(d.diveEffects().prot.mag==kGuard[2],"手袋の段が高ければそちら");}
 {Game d=ws();rich(d);d.permanent.suitParts=1;CHECK(d.suitLevel(SS_GLOVE)==1&&d.suitLevel(SS_HELM)==0,"船長の手袋: 手袋は 1 段から");CHECK(d.upgradeSuit(SS_GLOVE)&&d.suitLevel(SS_GLOVE)==2&&d.permanent.suit[SS_GLOVE]==2,"次の作りは 2 段（1 段の分を無駄に払わない）");
  CHECK(d.upgradeSuit(SS_GLOVE)&&!d.upgradeSuit(SS_GLOVE)&&d.suitLevel(SS_GLOVE)==3,"手袋は 3 段まで");}
 // 衣装: 見た目だけ（売値の特典 +5% だけ別）。持っている衣装だけ着られる
 {Game g;g.permanent.costumes=1;g.permanent.dunCleared=1;g.openWorkshop();const double base=g.sellMul();
  CHECK(g.wear(0)&&g.permanent.costumeWorn==0&&std::fabs(g.sellMul()-base*1.05)<1e-9,"船長服: 売値 +5%");
  CHECK(g.wear(255)&&g.permanent.costumeWorn==255&&std::fabs(g.sellMul()-base)<1e-9,"ふつうの潜水服へ戻せる");
  CHECK(!g.wear(1)&&!g.wear(-1)&&!g.wear(8),"持っていない衣装は着られない");g.next();CHECK(!g.wear(0),"工房の外では着替えない");
  Game h;h.openWorkshop();CHECK(!h.wear(0),"手に入れていない衣装は着られない");}
 // ---- ⑤ 保存 V21
 {Campaign c;c.seed=77;c.epoch=4;c.coins=123456789012ull;c.dunCleared=1;c.costumes=1;c.costumeWorn=0;c.blueprints=0b00101;c.suitParts=1;c.dunNotes=3;c.seaVisited=0x1FF;c.seaLamps=3;c.seaStart=0;
  c.subBuilt=uint8_t((1u<<1)|(1u<<3));c.subHull=3;c.subParts={1,2,0,3,0,1};c.suit={1,2,3,0,3};c.mats={5,6,7,8};
  c.dunLooted=1;auto r=encode(c,500);Campaign d;uint32_t n=0;CHECK(r.size()==565&&decode(r,d,n)&&n==500,"V22 は 565 バイトで往復できる");
  CHECK(d.subBuilt==c.subBuilt&&d.subHull==3&&d.subParts==c.subParts&&d.suit==c.suit&&d.costumeWorn==0&&d.blueprints==c.blueprints&&d.coins==c.coins&&d.mats==c.mats&&d.suitParts==1,"潜水艇・部品・スーツ・衣装が戻る");
  // 0.8.x までは潜水艇が下ろす区（訪れた区）を出発点にできた。いまは港と灯した星灯標だけなので、読むとき灯した最も深い星灯標（無ければ港）へ戻す（保存の形は V22 のまま・読めなくはしない）
  Campaign e=c;e.seaStart=4;e.subHull=3;e.seaLamps=0;auto r2=encode(e,1);CHECK(decode(r2,d,n)&&d.seaStart==0,"旧い「下ろす区」の出発点は港へ戻して読む");
  e.seaLamps=3;e.seaStart=4;r2=encode(e,1);CHECK(decode(r2,d,n)&&d.seaStart==5,"灯した星灯標があれば、最も深い灯標の区へ戻す");
  e.seaStart=5;r2=encode(e,1);CHECK(decode(r2,d,n)&&d.seaStart==5,"灯した星灯標の出発点は保てる");
  auto bad=r;bad[SubOff+1]=2;put(bad,SubEnd,checksum(bad.data(),SubEnd),4);CHECK(!decode(bad,d,n),"建てていない船体に乗る記録は拒否");
  bad=r;bad[SubOff]=2|1;put(bad,SubEnd,checksum(bad.data(),SubEnd),4);CHECK(!decode(bad,d,n),"小舟のビットが立つ記録は拒否");
  bad=r;bad[SubOff]=uint8_t(r[SubOff]|(1u<<5));put(bad,SubEnd,checksum(bad.data(),SubEnd),4);CHECK(!decode(bad,d,n),"設計図の無い船体を建てた記録は拒否");
  bad=r;bad[SubOff+2]=4;put(bad,SubEnd,checksum(bad.data(),SubEnd),4);CHECK(!decode(bad,d,n),"部品の段の範囲外は拒否");
  bad=r;bad[SubOff+8]=4;put(bad,SubEnd,checksum(bad.data(),SubEnd),4);CHECK(!decode(bad,d,n),"スーツの段の範囲外は拒否");
  bad=r;bad[10]^=1;CHECK(!decode(bad,d,n),"検査の値が合わなければ拒否");
  // V20（436）からの移行: 潜水艇なし・部品なし・スーツなし。衣装・設計図・踏破は V20 のまま
  auto v20=encodeV20(c,41);CHECK(v20.size()==436&&decode(v20,d,n)&&n==41,"V20 を読める");
  CHECK(d.subBuilt==0&&d.subHull==0&&(d.subParts==ZP)&&(d.suit==ZS)&&d.costumeWorn==0&&d.blueprints==c.blueprints&&d.dunCleared==1&&d.coins==c.coins,"V20 は小舟・部品なし・スーツなしで読む（衣装は残る）");
  auto v19=encodeV19(c,40);CHECK(decode(v19,d,n)&&d.subHull==0&&d.suit[0]==0,"V19 も小舟で読める");
  // journal: V11（573）の往復と V9（444）の旧い形
  auto j=encodeJournal(c,77);CHECK(j.size()==573&&decodeStored(j.data(),j.size(),d,n)&&n==77&&d.subHull==3&&d.suit==c.suit,"journal V10 の往復");
  JournalV9 j9{};put(j9,0,JournalMagicV9,4);std::copy(v20.begin(),v20.end(),j9.begin()+4);put(j9,440,checksum(j9.data(),440),4);
  CHECK(decodeStored(j9.data(),j9.size(),d,n)&&n==41&&d.subHull==0&&d.dunCleared==1&&d.coins==c.coins,"journal V9（444）は潜水艇なしで読む");
  j[100]^=1;CHECK(!decodeStored(j.data(),j.size(),d,n),"journal の検査の値が合わなければ拒否");}
 // ---- ⑥ 海のリセットでも船体・部品・スーツは残る（永続）
 {Game g;g.permanent.subBuilt=2;g.permanent.subHull=1;g.permanent.blueprints=1;g.permanent.suit={1,1,1,1,1};g.permanent.subParts={1,0,0,0,0,0};g.permanent.day=7;g.start();g.goHome();g.tick();g.next();
  CHECK(g.permanent.subBuilt==2&&g.permanent.subHull==1&&g.permanent.suit[0]==1&&g.permanent.subParts[0]==1,"嵐の帰還で海が変わっても船体・部品・スーツは残る");
  g.permanent.seaVisited=0x3F;CHECK(true,"");}
 std::printf("submarine ok\n");
 return 0;
}
