// 丸い画面（StopWatch 466x466）の新しい画面の試験。
// 目的 1: 押す場所が指で押せる大きさ（48px 以上）で、円の内側（半径 217）に収まり、同じ画面の中で重ならないこと。
//         根拠: 丸い画面は四隅が見えない・押せない。CoreS3 の 320x240 の表（18px の札）をそのまま使うと押せないので、表を作り直した（include/chaos/screen_hits_round.hpp）。
// 目的 2: 絵（src/screens_round.h）が描いた枠が、当たり判定と同じ所にあること（見た目と触りがずれない）。pack が無いときは 1 だけ。
// 目的 3: CoreS3 の表（chaos::scr）と同じ名前・同じ数の場所があること（main.cpp の触りは 1 つの本体が両方の表を使う。名前が欠けると firmware がビルドできない）。
#include <cassert>
#include <cstdio>
#include "engine_common.hpp"
#include "tree_util.hpp"
#include "../src/screens_round.h"
using namespace chaos;using namespace chaos::scrr;using engine::SpriteSet;using engine::LayerView;using engine::Surface;
static bool overlap(const HitBox&a,const HitBox&b){return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;}
template<size_t N> static void screen(const char*name,const HitBox(&h)[N]){   // 1 画面の押す場所: 大きさ・円の内側・重なり
 for(auto&a:h){
  if(a.w<48||a.h<48||!inSafe(a)){fprintf(stderr,"%s: 押す場所 (%d,%d,%d,%d) が小さい／円の外\n",name,a.x,a.y,a.w,a.h);assert(false);}
  for(auto&b:h)if(&a!=&b&&overlap(a,b)){fprintf(stderr,"%s: 押す場所が重なる (%d,%d,%d,%d) (%d,%d,%d,%d)\n",name,a.x,a.y,a.w,a.h,b.x,b.y,b.w,b.h);assert(false);}
 }
}
static void layout(){
 {const HitBox h[]={hShop,hDive,hFish,hUki,hGear,hBook,hSound,hExit};screen("港",h);}
 {const HitBox h[]={kBack,sSpec,sCard(0),sCard(1),sCard(2),sOpen};screen("店",h);}
 {const HitBox h[]={kBack,kFootR,spTog(0),spSell(0),spTog(1),spSell(1)};screen("名物",h);}
 {const HitBox h[]={kBack,kFootR};screen("見込み",h);}
 {const HitBox h[]={kBack,gLab,jPrev,jNext,gUp};screen("工房",h);}
 {const HitBox h[]={kBack,gLab,jPrev,jNext,gUp};screen("工房の艇・スーツ",h);
  // 6 行の一覧は丸い画面に 6 つ縦に並べるので 48px には届かない（39px・幅 296）。根拠: 行は選ぶだけで、実行は 48px 以上の gUp で行う。円の内側・重なりなしは守る
  for(int i=0;i<6;i++){const HitBox r=gRow6(i);assert(r.h>=39&&r.w>=200&&inSafe(r));for(auto&o:h)assert(!overlap(r,o));for(int j=i+1;j<6;j++)assert(!overlap(r,gRow6(j)));}}
 {const HitBox h[]={kBack,cScan,cGo,jPrev,jNext};screen("海図",h);}
 {const HitBox h[]={kBack,jGoal,jPrev,jNext,jMap,jRec,jHelp,jCard(0),jCard(1),jCard(2),jCard(3),jCard(4),jCard(5),jCard(6),jCard(7)};screen("図鑑",h);}
 {const HitBox h[]={kBack,jPrev,jNext,rBtn(0),rBtn(1)};screen("目標",h);}
 {const HitBox h[]={kBack,kFootR,jPrev,jNext};screen("星船の記録",h);}
 {const HitBox h[]={kBack,kFootR,lTab(0),lTab(1),lTab(2),rRow(0),rRow(1)};screen("研究室",h);}
 {const HitBox h[]={kBack,dHull,dSend,dOpt(0),dOpt(1),dOpt(2),dOpt(3)};screen("ウキ",h);}
 {const HitBox h[]={fBack,fTree,fCast};screen("釣り（投げる前・結果）",h);}
 {const HitBox h[]={fBack,fTree,fCast,fAway};screen("釣り（留守の釣果）",h);}
 {const HitBox h[]={fBack,fPrev,fNext,fBuy};screen("釣り（強化の木）",h);}
 {const HitBox h[]={stGo,stNo};screen("嵐の確認",h);}
 {const HitBox h[]={gdPrev,gdSkip,gdNext};screen("案内",h);}
 {const HitBox h[]={sfRetry,sfExit};screen("保存失敗（読めない）",h);}
 {const HitBox h[]={sfSave};screen("保存失敗（保存できない）",h);}
 for(int i=0;i<2;i++){auto r=rRow(i),b=rBtn(i);assert(b.x>=r.x&&b.x+b.w<=r.x+r.w&&b.y>=r.y&&b.y+b.h<=r.y+r.h);auto s=spRow(i);for(auto t:{spTog(i),spSell(i)})assert(t.x>=s.x&&t.x+t.w<=s.x+s.w&&t.y>=s.y&&t.y+t.h<=s.y+s.h);}   // ボタンは行の中
 // 表の引き方（間は当たらない）
 assert(harborAt(107,338)==Harbor::Shop&&harborAt(191,362)==Harbor::Dive&&harborAt(275,362)==Harbor::Fish&&harborAt(359,338)==Harbor::Uki);
 assert(harborAt(49,209)==Harbor::Gear&&harborAt(49,261)==Harbor::Book&&harborAt(417,209)==Harbor::Sound&&harborAt(417,261)==Harbor::Exit&&harborAt(233,200)==Harbor::None&&harborAt(149,330)==Harbor::None);
 assert(shopCard(131,144)==0&&shopCard(233,144)==1&&shopCard(335,144)==2&&shopCard(180,144)==-1);
 assert(gearRow(233,100)==0&&gearRow(233,300)==4&&gearRow(233,129)==-1&&gearRow(233,240)==3);
 assert(journalCard(80,95)==0&&journalCard(380,95)==3&&journalCard(80,160)==4&&journalCard(380,200)==7&&journalCard(152,95)==-1);
 assert(rowAt(233,150)==0&&rowAt(233,240)==1&&rowAt(233,197)==-1&&rowButton(330,150)==0&&rowButton(330,240)==1&&rowButton(100,150)==-1);
 assert(labTab(140,80)==0&&labTab(230,80)==1&&labTab(320,80)==2&&labTab(190,80)==-1);
 assert(droneOpt(100,100)==0&&droneOpt(300,100)==1&&droneOpt(100,160)==2&&droneOpt(300,160)==3&&droneOpt(233,100)==-1);
 assert(kJournalPerPage==chaos::scr::kJournalPerPage);   // 図鑑の 1 ページの枚数は CoreS3 と同じ（同じ ◀▶ で同じ種が出る）
}
// ---- 描いた面の枠（pack があるとき）
static std::vector<Blob> blobs;static SpriteSet plates,uiSet;static LayerView layers[s3::BG_N];static bool layerOk[s3::BG_N];
static const LayerView* bgOf(int id,void*){
 if(!layerOk[id]){std::string p=std::string(PACK_DIR)+"/"+s3::kBgFile[id];if(!exists(p))return nullptr;blobs.push_back(loadFile(p));layerOk[id]=layers[id].parse(blobs.back().data(),blobs.back().size());}
 return layerOk[id]?&layers[id]:nullptr;
}
static const SpriteSet* load(SpriteSet&s,const char*n){std::string p=std::string(PACK_DIR)+"/"+n;if(!exists(p))return nullptr;blobs.push_back(loadFile(p));return s.parse(blobs.back().data(),blobs.back().size())?&s:nullptr;}
static uint16_t at(const std::vector<uint16_t>&b,int x,int y){return b[size_t(y)*466+x];}
static void rendered(){
 s3::Ctx C;C.pl=load(plates,"spr_scr.cds");static v3::View V;V.art.ui=load(uiSet,"spr_ui.cds");V.art.bind();C.nv=&V;C.bg=bgOf;
 if(!s3::ready(C)){printf("pack が無いので描画の枠の試験は飛ばす\n");return;}
 assert(s3::ready2(C));const s3::Pal&P=s3::pal();
 auto frame=[&](const HitBox&b,const std::vector<uint16_t>&px,uint16_t col){
  for(int x:{b.x,b.x+b.w-1})for(int y:{b.y,b.y+b.h-1})if(at(px,x,y)!=col){fprintf(stderr,"枠の色が違う box=(%d,%d,%d,%d) at (%d,%d) got %04x want %04x\n",b.x,b.y,b.w,b.h,x,y,at(px,x,y),col);assert(false);}
  assert(at(px,b.x+b.w/2,b.y)==col&&at(px,b.x+b.w/2,b.y+b.h-1)==col&&at(px,b.x,b.y+b.h/2)==col&&at(px,b.x+b.w-1,b.y+b.h/2)==col);
 };
 auto surf=[&](std::vector<uint16_t>&b){b.assign(466*466,0);return Surface(b.data(),466,466,false);};
 chaos::Game gm;gm.permanent.coins=1280;gm.permanent.day=2;gm.permanent.stock[0]=3;s3::UiState u;u.gearSel=1;std::vector<uint16_t> px;
 {Surface s=surf(px);s3r::drawTitle(s,C,gm);frame({169,318,128,48},px,P.LT);}
 {static SpriteSet ttl;s3::Ctx T=C;T.pl=load(ttl,"scr_ttl.cds");   // 題の札だけの束（scr_ttl.cds・起動で先に読む）で描いた題が、spr_scr で描いた題とバイト一致（2026-12-13）
  if(T.pl){std::vector<uint16_t> a,b;{Surface x=surf(a);s3r::drawTitle(x,C,gm);}{Surface y=surf(b);s3r::drawTitle(y,T,gm);}assert(a==b);
   std::vector<uint16_t> c(320*240,0),d(320*240,0);{Surface x(c.data(),320,240,false);s3::drawTitle(x,C,gm);}{Surface y(d.data(),320,240,false);s3::drawTitle(y,T,gm);}assert(c==d);
   printf("題の札だけの束 %d 枚: 丸・CoreS3 の題が spr_scr と一致\n",int(ttl.spriteCount()));}
  else printf("scr_ttl.cds が無いので題の束の試験は飛ばす\n");}
 {Surface s=surf(px);s3r::drawHarbor(s,C,gm,u);frame(hShop,px,P.CR);frame(hDive,px,P.LT);frame(hFish,px,P.CR);frame(hUki,px,P.CR);frame(hExit,px,P.CR);frame(hGear,px,P.CR);frame(hBook,px,P.CR);frame(hSound,px,P.CR);frame(hCoins,px,P.G1);
  for(int x=0;x<466;x++)assert(at(px,x,0)!=0&&at(px,x,465)!=0);}   // 下地は外へ伸びる（黒い帯が残らない）。上下の端は空の濃淡・暗い寄せ（53bef4f）で x ごとに違うので、一様さではなく「黒でない」を見る
 {gm.permanent.signature=1;Surface s=surf(px);s3r::drawShop(s,C,gm);for(int i=0;i<3;i++)frame(sCard(i),px,i==1?P.LT:P.CR);frame(sOpen,px,P.LT);frame(sSpec,px,P.CR);frame(kBack,px,P.CR);
  auto g2=gm;g2.permanent.research=true;Surface s2=surf(px);s3r::drawShop(s2,C,g2,1);frame(sCard(1),px,P.WA);}   // 「外す?」の確認中は赤い枠（CoreS3 と同じ 2 段）

 {s3::UiState uc;gm.permanent.seaVisited=0xFFF;gm.permanent.seaLamps=7;uc.chartIdx=5;Surface s=surf(px);s3r::drawChart(s,C,gm,uc);frame(cGo,px,P.LT);frame(jPrev,px,P.CR);frame(jNext,px,P.CR);
  {uc.chartIdx=4;Surface s2=surf(px);s3r::drawChart(s2,C,gm,uc);frame(cGo,px,P.H2);}
  std::vector<uint16_t> a,b;uc.chartIdx=0;{Surface x=surf(a);s3r::drawChart(x,C,gm,uc);}uc.chartIdx=7;{Surface y=surf(b);s3r::drawChart(y,C,gm,uc);}assert(a!=b);}
 {gm.permanent.speciesSeen=0xB;u.jSel=3;Surface s=surf(px);s3r::drawJournal(s,C,gm,u);for(int i=0;i<8;i++)frame(jCard(i),px,i==3?P.LT:s3::seen(gm,i)?P.CR:P.H2);
  frame(jMap,px,P.CR);frame(jRec,px,P.CR);frame(jHelp,px,P.CR);frame(jGoal,px,P.CR);frame(jPrev,px,P.CR);frame(jNext,px,P.CR);
  u.jPage=s3r::journalPages()-1;Surface s2=surf(px);s3r::drawJournal(s2,C,gm,u);}   // 最後のページ（札が 8 枚に満たない）も描ける
 for(int id:{0,3,49}){Surface s=surf(px);s3r::drawNewFish(s,C,id);frame({133,296,200,44},px,P.P2);}
 {chaos::Game g2;auto&p=g2.permanent;s3::Ui2 u2;p.best=3;p.speciesSeen=0x1FF;Surface s=surf(px);s3r::drawGoals(s,C,g2,u2);
  frame(rRow(0),px,P.LT);frame(rBtn(0),px,P.LT);frame(rRow(1),px,P.CR);frame(rBtn(1),px,P.CR);frame(kBack,px,P.CR);
  p.goalsClaimed=1;Surface s2=surf(px);s3r::drawGoals(s2,C,g2,u2);frame(rBtn(0),px,P.H2);
  for(int pg=0;pg<int(GoalCount/2);pg++){u2.goalPage=pg;Surface s3_=surf(px);s3r::drawGoals(s3_,C,g2,u2);}}
 {chaos::Game g2;s3::Ui2 u2;for(int pg=0;pg<6;pg++){u2.recordPage=pg;g2.permanent.records=pg%2?7:0;g2.permanent.relics=pg%2?0:7;Surface s=surf(px);s3r::drawArchive(s,C,g2,u2);frame({79,88,308,204},px,P.P2);frame(kFootR,px,P.CR);}}
 {chaos::Game g2;auto&p=g2.permanent;s3::Ui2 u2;p.records=7;p.research=true;p.coins=500;p.parts=9;p.tech=1;
  for(int pg=0;pg<3;pg++){u2.techPage=pg;Surface s=surf(px);s3r::drawLab(s,C,g2,u2);for(int i=0;i<3;i++)frame(lTab(i),px,i==pg?P.LT:P.CR);
   frame(rRow(0),px,pg==0?P.C1:P.CR);frame(rRow(1),px,P.CR);if(pg)frame(rBtn(0),px,P.LT);}
  u2.techPage=0;u2.techConfirm=1;Surface s=surf(px);s3r::drawLab(s,C,g2,u2);frame(rBtn(1),px,P.LT);}
 {chaos::Game g2;auto&p=g2.permanent;s3::Ui2 u2;p.beacon=3;g2.now=chaos::ClockMin+100;u2.droneDest=3;Surface s=surf(px);s3r::drawDrone(s,C,g2,u2);
  for(int i=0;i<4;i++)frame(dOpt(i),px,P.CR);frame(dSend,px,P.LT);frame(dHull,px,P.CR);
  u2.droneDest=0;p.beacon=0;Surface s1=surf(px);s3r::drawDrone(s1,C,g2,u2);frame(dSend,px,P.CR);
  u2.droneUpgrade=true;for(unsigned t=0;t<5;t++){u2.droneTab=t;Surface s2=surf(px);s3r::drawDrone(s2,C,g2,u2);frame(dSend,px,P.CR);frame(dHull,px,P.CR);}
  p.rewardReady=true;p.pending.rooms=8;Surface s3_=surf(px);s3r::drawDrone(s3_,C,g2,u2);frame(dSend,px,P.LT);
  p.rewardReady=false;p.mission.active=true;p.mission.duration=1;p.mission.region=3;Surface s4=surf(px);s3r::drawDrone(s4,C,g2,u2);}
 {chaos::Game g2;g2.scene=chaos::Scene::Fishing;s3::Ui2 u2;g2.permanent.coins=500;   // 釣り: 投げる前は強化を買えると強化が光る（500 ≥ 60）
  Surface s=surf(px);s3r::drawFishing(s,C,g2,u2);frame(fBack,px,P.CR);frame(fTree,px,P.LT);frame(fCast,px,P.LT);
  g2.permanent.coins=0;Surface s0=surf(px);s3r::drawFishing(s0,C,g2,u2);frame(fTree,px,P.CR);
  g2.permanent.coins=500;tt::setFishLv(g2,6,6,-1,-1);g2.castLine();   // 投げた後は全コマが描ける（水の中・引き上げ・水面・弾けた輪）
  for(int t=0;t<3000&&!g2.fishIdle();t++){g2.fishTick(t%40<20?-1:1);g2.fishTap();if(t%8==0){u2.frame=unsigned(t/8);Surface sx=surf(px);s3r::drawFishing(sx,C,g2,u2);}}
  assert(g2.fishIdle());Surface s2=surf(px);s3r::drawFishing(s2,C,g2,u2);frame(fCast,px,P.LT);frame({100,80,266,224},px,P.G1);   // 結果の札
  // スキルツリー（釣りの「強化」から飛ぶ先）: 買えるマスの札と覚えるボタン・もどる・全体・地図の枠が当たり判定と合う。買えない・条件がまだ・極めた札も全コマ描ける
  {using namespace chaos::scrr;g2.permanent.coins=100000;g2.scene=Scene::Skills;u2.treeSel=chaos::sk::N_HUBD;u2.treeX=0;u2.treeY=0;
   {Surface st=surf(px);s3r::drawSkills(st,C,g2,u2);frame(tBuy,px,P.LT);frame(tBack,px,P.CR);frame(tAll,px,P.CR);frame(tCard,px,P.G1);u2.treeSel=-1;{Surface s0=surf(px);s3r::drawSkills(s0,C,g2,u2);frame(tMap,px,P.H2);}u2.treeSel=chaos::sk::N_HUBD;}
   g2.permanent.coins=0;{Surface st=surf(px);s3r::drawSkills(st,C,g2,u2);frame(tBuy,px,P.CR);}
   u2.treeSel=chaos::sk::N_TANK;{Surface st=surf(px);s3r::drawSkills(st,C,g2,u2);}   // 親を買っていない（現れていない）マスを選んでも壊れない
   g2.permanent.coins=~uint64_t(0);tt::own(g2,chaos::sk::N_M_CORE);u2.treeSel=chaos::sk::N_M_CORE;u2.treeAll=true;u2.treeBuyMs=300;g2.lastBuy=chaos::sk::N_M_CORE;{Surface st=surf(px);s3r::drawSkills(st,C,g2,u2);frame(tBuy,px,P.CR);}   // 全体の縮小・買った光・極めたマス
   for(int i=0;i<chaos::sk::NodeCount;i++){u2.treeSel=i;u2.treeAll=i%2;u2.treeX=chaos::sk::def(i).x;u2.treeY=chaos::sk::def(i).y;Surface st=surf(px);s3r::drawSkills(st,C,g2,u2);}
   g2.scene=Scene::Fishing;g2.permanent.mats={0,0,0,0};u2.treeAll=false;u2.treeBuyMs=-1;u2.treeSel=-1;}
  tt::setFishLv(g2,-1,-1,-1,3);g2.permanent.fishAwayFish=13440;g2.permanent.fishAwayCoins=2150400;g2.fs=chaos::fish2::Session{};{Surface sc=surf(px);s3r::drawFishing(sc,C,g2,u2);frame(fAway,px,P.LT);}
  g2.permanent.fishAwayFish=0;g2.permanent.fishAwayCoins=0;tt::setFishLv(g2,6,-1,6,6);g2.permanent.coins=0;g2.castLine();
  for(int t=0;t<3000&&!g2.fishIdle();t++){g2.fishTick(t%40<20?-1:1);g2.fishTap();if(t%2==0){u2.frame=unsigned(t/2);Surface sx=surf(px);s3r::drawFishing(sx,C,g2,u2);}}   // 網の帯・群れの塊・数が増える・結果の札
  assert(g2.fishIdle()&&g2.lastFish.swarm>0);{Surface sd=surf(px);s3r::drawFishing(sd,C,g2,u2);}}

 {chaos::Game g2;auto&p=g2.permanent;p.specialtyStock={3,0};p.specialtyEnabled=1;Surface s=surf(px);s3r::drawSpecialty(s,C,g2);
  for(int i=0;i<2;i++)frame(spRow(i),px,P.CR);frame(spTog(0),px,P.C1);frame(spTog(1),px,P.H3);frame(spSell(0),px,P.LT);frame(spSell(1),px,P.CR);frame(kFootR,px,P.CR);
  Surface s1=surf(px);s3r::drawForecast(s1,C,g2);frame({85,210,296,52},px,P.LT);frame(kFootR,px,P.CR);}
 {chaos::Game g2;s3::Ui2 u2;g2.sold={9,9,9,9};g2.newSpecies=~uint64_t(0);g2.newRecords=1;g2.newRelics=1;   // 段はどれも描ける（多い数でも面からはみ出さない＝落ちない）
  for(int ph:{s3::PH_SALES,s3::PH_STORM,s3::PH_RESCUE,s3::PH_DISC})for(uint32_t ms:{0u,600u,3000u}){u2.phase=ph;u2.resultMs=ms;Surface s=surf(px);s3r::drawResultPhase(s,C,g2,u2);frame({169,328,128,42},px,P.LT);}
  for(auto e:{chaos::End::Returned,chaos::End::Storm,chaos::End::Lost}){g2.outcome=e;g2.lastValue=99999;g2.permanent.beacon=99;g2.recoveredCount=3;g2.facilityParts=9;g2.facilityCoins=999;Surface s=surf(px);s3r::drawSummary(s,C,g2);frame({169,316,128,42},px,P.LT);}}
 {Surface s=surf(px);s3r::drawStormConfirm(s,C,chaos::Game());frame(stGo,px,P.LT);frame(stNo,px,P.CR);frame({93,84,280,120},px,P.WA);}
 // 案内は 7 ページ全部が描け、ボタンの枠が当たり判定と同じ所にある。保存失敗は 2 通り（目的は CoreS3 の試験と同じ）
 {s3::Ui2 u2;
  for(int pg=0;pg<7;pg++){u2.guidePage=pg;Surface s=surf(px);s3r::drawGuide(s,C,u2);frame(gdSkip,px,P.CR);frame(gdNext,px,P.LT);frame({79,158,308,112},px,P.CR);if(pg)frame(gdPrev,px,P.CR);}
  u2.saveBlocked=true;{Surface s=surf(px);s3r::drawSaveFail(s,C,u2);frame(sfRetry,px,P.LT);frame(sfExit,px,P.CR);frame({93,130,280,120},px,P.WA);}
  u2.saveBlocked=false;{Surface s=surf(px);s3r::drawSaveFail(s,C,u2);frame(sfSave,px,P.LT);}}
 // 下地が取れないとき（その画面の下地だけ欠けた）も単色で描ける
 {s3::Ctx nobg=C;nobg.bg=nullptr;Surface s=surf(px);s3r::drawHarbor(s,nobg,gm,u);frame(hDive,px,P.LT);}
}
int main(){layout();rendered();printf("screens round ok\n");}
