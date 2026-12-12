// 新しい画面（題・港・店・工房・海図・図鑑・新しい魚）の触る場所が、見本の枠の位置と合っていることの試験。
// 数字は見本 design/docs/redesign/v3/tools/make_screens.py の panel/chip/menu_button の座標（コメントにその行の形を書く）。
// 絵（src/screens_v3.h）が描いた枠の画素も同じ表から出ているかを、描いた面で確かめる（pack が無いときは当たり判定だけ）。
#include <cassert>
#include <cstdio>
#include "engine_common.hpp"
#include "../src/screens2_v3.h"
#include "chaos/guide.hpp"
using namespace chaos;using namespace chaos::scr;using engine::SpriteSet;using engine::LayerView;using engine::Surface;
static void inside(const HitBox&b,int x,int y,int w,int h){   // 見本の矩形 (x,y,w,h) と同じ範囲か。外 1px は当たらない
 assert(b.x==x&&b.y==y&&b.w==w&&b.h==h);
 assert(b.contains(x,y)&&b.contains(x+w-1,y+h-1)&&!b.contains(x-1,y)&&!b.contains(x,y-1)&&!b.contains(x+w,y)&&!b.contains(x,y+h));
}
static void layout(){
 // 港: menu_button(im, 4/82/160/238, 186, 74/74/74/78, 50)・chip(...,y=4)・chip(268,26,48)
 inside(hShop,4,186,74,50);inside(hDive,82,186,74,50);inside(hFish,160,186,74,50);inside(hUki,238,186,78,50);
 inside(hCoins,4,4,62,18);inside(hTide,104,4,112,18);inside(hBook,268,4,48,18);
 assert(harborAt(41,211)==Harbor::Shop&&harborAt(119,211)==Harbor::Dive&&harborAt(197,211)==Harbor::Fish&&harborAt(277,211)==Harbor::Uki);
 assert(harborAt(80,200)==Harbor::None&&harborAt(158,200)==Harbor::None&&harborAt(236,200)==Harbor::None);   // ボタンの間
 assert(harborAt(280,12)==Harbor::Book&&harborAt(86,12)==Harbor::Exit&&harborAt(240,12)==Harbor::Gear&&harborAt(290,34)==Harbor::Sound&&harborAt(150,12)==Harbor::None);
 // 店: panel((12+i*102, 62, 12+i*102+92, 150))・panel((212,156,308,200))・chip(4,36,62)・chip(252,36,64)
 for(int i=0;i<3;i++)inside(sCard(i),12+i*102,62,92,88);
 inside(sOpen,212,156,96,44);inside(sCoins,4,36,62,18);inside(sRep,252,36,64,18);
 assert(shopCard(58,100)==0&&shopCard(160,100)==1&&shopCard(262,100)==2&&shopCard(106,100)==-1&&shopCard(100,151)==-1);
 // 工房: panel((126, 30+i*34, 314, 30+i*34+30))・panel((8,160,118,196))
 for(int i=0;i<5;i++)inside(gRow(i),126,26+i*35,188,31);
 inside(gUp,8,160,110,36);for(int i=0;i<6;i++)inside(gRow6(i),126,26+i*28,188,27);
 assert(gearRow(200,40)==0&&gearRow(200,75)==1&&gearRow(200,110)==2&&gearRow(200,145)==3&&gearRow(200,180)==4&&gearRow(125,40)==-1);   // 5 行（35px 刻み・各 31px）
 // 海図: panel((208,152,302,200))
 inside(cGo,208,152,94,48);
 // 図鑑: panel((6+(i%4)*78, 30+(i//4)*62, +74, +58))
 for(int i=0;i<8;i++)inside(jCard(i),6+(i%4)*78,30+(i/4)*62,74,58);
 assert(journalCard(10,35)==0&&journalCard(240,35)==3&&journalCard(10,95)==4&&journalCard(240,95)==7&&journalCard(81,35)==-1&&journalCard(10,153)==-1);
 // 下の帯（◀ 港）は y=206〜239 の左端
 assert(kBack.contains(8,214)&&kBack.contains(60,235)&&!kBack.contains(8,205));
 // 重なり（誤爆）がない: 同じ画面の当たり判定どうしは交わらない
 const HitBox hb[]={hExit,hGear,hBook,hSound,hShop,hDive,hFish,hUki,hCoins,hTide};
 for(auto&a:hb)for(auto&b:hb)if(&a!=&b)assert(!(a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h));
}
static bool overlap(const HitBox&a,const HitBox&b){return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;}
template<size_t N> static void disjoint(const HitBox(&h)[N]){for(auto&a:h)for(auto&b:h)if(&a!=&b)assert(!overlap(a,b));}
// 画面の作り直し 2: 数字は見本 tools/make_screens2.py の rRow・rBtn・lTabs・dOpt・dSend・fShadow・fAct・spRow・spTog・spSell・stGo・stNo
static void layout2(){
 for(int i=0;i<2;i++){inside(rRow(i),6,30+i*88,308,82);inside(rBtn(i),222,50+i*88,86,42);}
 assert(rowAt(100,60)==0&&rowAt(100,150)==1&&rowAt(100,114)==-1&&rowButton(260,70)==0&&rowButton(260,160)==1&&rowButton(100,70)==-1);
 for(int i=0;i<2;i++){auto r=rRow(i),b=rBtn(i);assert(b.x>=r.x&&b.x+b.w<=r.x+r.w&&b.y>=r.y&&b.y+b.h<=r.y+r.h);}   // ボタンは行の中
 inside(lTab(0),66,3,46,18);inside(lTab(1),116,3,34,18);inside(lTab(2),154,3,62,18);assert(labTab(80,10)==0&&labTab(130,10)==1&&labTab(180,10)==2&&labTab(113,10)==-1&&labTab(80,24)==-1);
 for(int i=0;i<4;i++)inside(dOpt(i),6+(i%2)*157,30+(i/2)*58,151,54);
 inside(dSend,212,148,102,52);inside(dHull,268,3,48,18);assert(droneOpt(50,50)==0&&droneOpt(200,50)==1&&droneOpt(50,100)==2&&droneOpt(200,100)==3&&droneOpt(159,50)==-1&&droneOpt(50,86)==-1);
 inside(fBack,4,192,72,44);inside(fTree,80,192,84,44);inside(fCast,168,192,148,44);inside(fPrev,4,4,44,26);inside(fNext,272,4,44,26);inside(fBuy,212,192,104,44);inside(fAway,72,138,176,40);   // 釣り（F1）・F3 の受け取り
 for(int i=0;i<2;i++){inside(spRow(i),12,58+i*74,296,68);inside(spTog(i),96,94+i*74,112,26);inside(spSell(i),216,70+i*74,84,44);}
 inside(stGo,40,152,112,48);inside(stNo,168,152,112,48);inside(kFootR,240,206,80,34);
 // 同じ画面の中で、押す場所どうしは重ならない（下の帯の ◀・ページ送り・右の行き先も含む）
 {const HitBox h[]={kBack,jPrev,jNext,rBtn(0),rBtn(1)};disjoint(h);}                                     // 目標
 {const HitBox h[]={kBack,jPrev,jNext,kFootR};disjoint(h);}                                              // 星船の記録
 {const HitBox h[]={kBack,kFootR,lTab(0),lTab(1),lTab(2),rRow(0),rRow(1)};disjoint(h);}                  // 研究室
 {const HitBox h[]={kBack,dHull,dSend,dOpt(0),dOpt(1),dOpt(2),dOpt(3)};disjoint(h);}                     // ウキ
 {const HitBox h[]={fBack,fTree,fCast};disjoint(h);}                                                       // 釣り（投げる前・結果）
 {const HitBox h[]={fBack,fTree,fCast,fAway};disjoint(h);}                                                         // 釣り F3: 留守の釣果の札の受け取り
 {const HitBox h[]={fBack,fPrev,fNext,fBuy};disjoint(h);}                                                   // 釣り（強化の木）
 {const HitBox h[]={kBack,kFootR,spTog(0),spSell(0),spTog(1),spSell(1)};disjoint(h);}                    // 名物
 {const HitBox h[]={stGo,stNo};disjoint(h);}
 // 遊び方の案内・保存失敗: 数字は見本 tools/make_screens2.py の gdPrev・gdSkip・gdNext・sfRetry・sfExit・sfSave
 inside(gdPrev,8,172,96,52);inside(gdSkip,112,172,96,52);inside(gdNext,216,172,96,52);inside(sfRetry,40,152,112,48);inside(sfExit,168,152,112,48);inside(sfSave,40,152,240,48);
 {const HitBox h[]={gdPrev,gdSkip,gdNext};disjoint(h);}
 {const HitBox h[]={sfRetry,sfExit};disjoint(h);}
}
// ---- 描いた面の枠（pack があるとき）
static std::vector<Blob> blobs;static SpriteSet plates,uiSet;static LayerView layers[s3::BG_N];static bool layerOk[s3::BG_N];
static const LayerView* bgOf(int id,void*){
 if(!layerOk[id]){std::string p=std::string(PACK_DIR)+"/"+s3::kBgFile[id];if(!exists(p))return nullptr;blobs.push_back(loadFile(p));layerOk[id]=layers[id].parse(blobs.back().data(),blobs.back().size());}
 return layerOk[id]?&layers[id]:nullptr;
}
static const SpriteSet* load(SpriteSet&s,const char*n){std::string p=std::string(PACK_DIR)+"/"+n;if(!exists(p))return nullptr;blobs.push_back(loadFile(p));return s.parse(blobs.back().data(),blobs.back().size())?&s:nullptr;}
static uint16_t at(const std::vector<uint16_t>&b,int x,int y){return b[size_t(y)*320+x];}
static void rendered(){
 s3::Ctx C;C.pl=load(plates,"spr_scr.cds");static v3::View V;V.art.ui=load(uiSet,"spr_ui.cds");V.art.bind();C.nv=&V;C.bg=bgOf;
 if(!s3::ready(C)){printf("pack が無いので描画の枠の試験は飛ばす\n");return;}
 const s3::Pal&P=s3::pal();
 auto frame=[&](const HitBox&b,const std::vector<uint16_t>&px,uint16_t col){   // 当たり判定の四隅と辺の中ほどに、枠の色の画素がある
  for(int x:{b.x,b.x+b.w-1})for(int y:{b.y,b.y+b.h-1})if(at(px,x,y)!=col){fprintf(stderr,"枠の色が違う box=(%d,%d,%d,%d) at (%d,%d) got %04x want %04x\n",b.x,b.y,b.w,b.h,x,y,at(px,x,y),col);assert(false);}
  assert(at(px,b.x+b.w/2,b.y)==col&&at(px,b.x+b.w/2,b.y+b.h-1)==col&&at(px,b.x,b.y+b.h/2)==col&&at(px,b.x+b.w-1,b.y+b.h/2)==col);
 };
 auto surf=[&](std::vector<uint16_t>&b){b.assign(320*240,0);return Surface(b.data(),320,240,false);};
 chaos::Game gm;gm.permanent.coins=1280;gm.permanent.day=2;gm.permanent.stock[0]=3;s3::UiState u;u.gearSel=1;std::vector<uint16_t> px;
 {Surface s=surf(px);s3::drawHarbor(s,C,gm,u);frame(hShop,px,P.CR);frame(hDive,px,P.LT);frame(hFish,px,P.CR);frame(hUki,px,P.CR);frame(hExit,px,P.CR);frame(hGear,px,P.CR);frame(hBook,px,P.CR);frame(hSound,px,P.CR);frame(hCoins,px,P.G1);}
 {gm.permanent.signature=1;Surface s=surf(px);s3::drawShop(s,C,gm);for(int i=0;i<3;i++)frame(sCard(i),px,i==1?P.LT:P.CR);frame(sOpen,px,P.LT);frame(sSpec,px,P.CR);}
 // 皿を外す（店）: 「外す?」の確認中の皿の枠が WA（赤）になる。研究で 4 皿目が出る前は確認に入れない（chooseExcluded が許さない）ので枠は変わらない。目的: 古い英字の店にあった「皿を外す」操作を新しい店から行けるようにした退行の再発防止
 {auto g2=gm;g2.permanent.research=true;g2.permanent.signature=1;Surface s=surf(px);s3::drawShop(s,C,g2,1);frame(sCard(0),px,P.CR);frame(sCard(1),px,P.WA);frame(sCard(2),px,P.CR);
  Surface s2=surf(px);s3::drawShop(s2,C,gm,1);frame(sCard(1),px,P.LT);}   // gm は研究なし: arm を渡しても外す?にならない
 {Surface s=surf(px);s3::drawGear(s,C,gm,u);for(int i=0;i<5;i++)frame(gRow(i),px,i==1?P.LT:P.CR);frame(gUp,px,P.CR);frame(gLab,px,P.CR);}   // 買えない間の「強くする」は CR の枠
 {gm.permanent.coins=1000;gm.permanent.parts=9;Surface s=surf(px);s3::drawGear(s,C,gm,u);frame(gUp,px,P.LT);}
 {Surface s=surf(px);s3::drawChart(s,C,gm);frame(cGo,px,P.LT);}
 // 海図: 「信号」の枠（cScan）と前・次の区（jPrev・jNext）が当たり判定と同じ所にある。目的: 新しい海図で消えていた前後の切り替えと SCAN を戻した退行の再発防止
 {s3::UiState uc;gm.permanent.seaVisited=0xFFF;gm.permanent.seaLamps=7;uc.chartIdx=5;Surface s=surf(px);s3::drawChart(s,C,gm,uc);frame(cScan,px,P.CR);frame(cGo,px,P.LT);   // 灯した星灯標の区（5）は潜れる
  {uc.chartIdx=4;Surface s2=surf(px);s3::drawChart(s2,C,gm,uc);frame(cGo,px,P.H2);}   // 灯標の無い区からは潜れない（H2 の枠）
  std::vector<uint16_t> a,b;uc.chartIdx=0;{Surface x=surf(a);s3::drawChart(x,C,gm,uc);}uc.chartIdx=7;{Surface y=surf(b);s3::drawChart(y,C,gm,uc);}assert(a!=b);   // 区が変われば地形も変わる
  assert(s3::chartClamp(gm,99)==11);}   // 範囲外は最後の区（12 区目）へ

 {gm.permanent.speciesSeen=0xB;u.jSel=3;Surface s=surf(px);s3::drawJournal(s,C,gm,u);for(int i=0;i<8;i++)frame(jCard(i),px,i==3?P.LT:s3::seen(gm,i)?P.CR:P.H2);frame(jMap,px,P.CR);frame(jRec,px,P.CR);frame(jHelp,px,P.CR);}
 {Surface s=surf(px);s3::drawTitle(s,C,gm);frame({96,213,128,22},px,P.LT);}
 {Surface s=surf(px);s3::drawNewFish(s,C,3);}
 // ---- 画面の作り直し 2: 描いた枠が当たり判定と同じ所にある（色は状態ごと）
 assert(s3::ready2(C));
 {chaos::Game g2;auto&p=g2.permanent;s3::Ui2 u2;p.best=3;p.speciesSeen=0x1FF;Surface s=surf(px);s3::drawGoals(s,C,g2,u2);   // 上は受け取れる・下はまだ
  frame(rRow(0),px,P.LT);frame(rBtn(0),px,P.LT);frame(rRow(1),px,P.CR);frame(rBtn(1),px,P.CR);
  p.goalsClaimed=1;Surface s2=surf(px);s3::drawGoals(s2,C,g2,u2);frame(rRow(0),px,P.CR);frame(rBtn(0),px,P.H2);}
 {chaos::Game g2;s3::Ui2 u2;for(int pg=0;pg<6;pg++){u2.recordPage=pg;g2.permanent.records=pg%2?7:0;g2.permanent.relics=pg%2?0:7;Surface s=surf(px);s3::drawArchive(s,C,g2,u2);frame({6,30,308,170},px,P.P2);}}
 {chaos::Game g2;auto&p=g2.permanent;s3::Ui2 u2;p.records=7;p.research=true;p.coins=500;p.parts=9;p.tech=1;
  for(int pg=0;pg<3;pg++){u2.techPage=pg;Surface s=surf(px);s3::drawLab(s,C,g2,u2);for(int i=0;i<3;i++)frame(lTab(i),px,i==pg?P.LT:P.CR);
   frame(rRow(0),px,pg==0?P.C1:P.CR);frame(rRow(1),px,P.CR);if(pg)frame(rBtn(0),px,P.LT);}   // 研究済みの行は C1 でボタンなし・研究できる行のボタンは LT
  u2.techPage=0;u2.techConfirm=1;Surface s=surf(px);s3::drawLab(s,C,g2,u2);frame(rBtn(1),px,P.LT);}
 {chaos::Game g2;auto&p=g2.permanent;s3::Ui2 u2;p.beacon=3;g2.now=chaos::ClockMin+100;u2.droneDest=3;Surface s=surf(px);s3::drawDrone(s,C,g2,u2);
  for(int i=0;i<4;i++)frame(dOpt(i),px,P.CR);frame(dSend,px,P.LT);frame(dHull,px,P.CR);
  u2.droneDest=0;p.beacon=0;Surface s1=surf(px);s3::drawDrone(s1,C,g2,u2);frame(dSend,px,P.CR);                       // 行き先が無いと送り出せない
  u2.droneUpgrade=true;for(unsigned t=0;t<5;t++){u2.droneTab=t;Surface s2=surf(px);s3::drawDrone(s2,C,g2,u2);frame(dSend,px,P.CR);frame(dHull,px,P.CR);}
  p.rewardReady=true;p.pending.rooms=8;Surface s3_=surf(px);s3::drawDrone(s3_,C,g2,u2);frame(dSend,px,P.LT);           // 帰ってきた: 受け取る
  p.rewardReady=false;p.mission.active=true;p.mission.duration=1;p.mission.region=3;Surface s4=surf(px);s3::drawDrone(s4,C,g2,u2);}
 {chaos::Game g2;g2.scene=chaos::Scene::Fishing;s3::Ui2 u2;g2.permanent.fishGold=500;   // 釣り: 投げる前は強化を買えると強化が光る（500 ≥ 60）
  Surface s=surf(px);s3::drawFishing(s,C,g2,u2);frame(fBack,px,P.CR);frame(fTree,px,P.LT);frame(fCast,px,P.LT);
  g2.permanent.fishGold=0;Surface s0=surf(px);s3::drawFishing(s0,C,g2,u2);frame(fTree,px,P.CR);
  g2.permanent.fishGold=500;g2.permanent.fishLine=6;g2.permanent.fishMarket=6;g2.castLine();   // 投げた後は全コマが描ける（水の中・引き上げ・水面・弾けた輪）
  for(int t=0;t<3000&&!g2.fishIdle();t++){g2.fishTick(t%40<20?-1:1);g2.fishTap();if(t%8==0){u2.frame=unsigned(t/8);Surface sx=surf(px);s3::drawFishing(sx,C,g2,u2);}}
  assert(g2.fishIdle());Surface s2=surf(px);s3::drawFishing(s2,C,g2,u2);frame(fCast,px,P.LT);frame({36,8,248,176},px,P.G1);   // 結果の札
  g2.fishTree=true;g2.permanent.fishLine=0;g2.permanent.fishMarket=0;   // 強化の木: 買える・最大では買えない
  for(int br=0;br<3;br++){g2.fishBranch=uint8_t(br);Surface s3_=surf(px);s3::drawFishing(s3_,C,g2,u2);frame(fBuy,px,P.LT);frame(fBack,px,P.CR);frame(fPrev,px,P.CR);frame(fNext,px,P.CR);}
  g2.permanent.fishLine=6;g2.fishBranch=0;Surface s4=surf(px);s3::drawFishing(s4,C,g2,u2);frame(fBuy,px,P.CR);
  g2.permanent.fishLine=0;g2.permanent.fishGold=10;Surface s5=surf(px);s3::drawFishing(s5,C,g2,u2);frame(fBuy,px,P.CR);
  // 釣り F3: 星船の技術の木は素材が足りないと買えない（赤）・足りると買える。留守の釣果の札は受け取る箱が出る。網の群れは全コマ描ける
  g2.fishBranch=3;g2.permanent.fishStar=0;g2.permanent.fishGold=100000;g2.permanent.mats={0,0,0,0};{Surface sa=surf(px);s3::drawFishing(sa,C,g2,u2);frame(fBuy,px,P.CR);}
  g2.permanent.mats={2,1,0,0};{Surface sb=surf(px);s3::drawFishing(sb,C,g2,u2);frame(fBuy,px,P.LT);}
  g2.fishTree=false;g2.permanent.fishStar=3;g2.permanent.fishAwayFish=13440;g2.permanent.fishAwayCoins=2150400;g2.fs=chaos::fish2::Session{};{Surface sc=surf(px);s3::drawFishing(sc,C,g2,u2);frame(fAway,px,P.LT);}
  g2.permanent.fishAwayFish=0;g2.permanent.fishAwayCoins=0;g2.permanent.fishStar=6;g2.permanent.fishLine=6;g2.permanent.fishBait=6;g2.permanent.fishGold=0;g2.castLine();
  for(int t=0;t<3000&&!g2.fishIdle();t++){g2.fishTick(t%40<20?-1:1);g2.fishTap();if(t%2==0){u2.frame=unsigned(t/2);Surface sx=surf(px);s3::drawFishing(sx,C,g2,u2);}}   // 網の帯・群れの塊・数が増える・結果の札
  assert(g2.fishIdle()&&g2.lastFish.swarm>0);{Surface sd=surf(px);s3::drawFishing(sd,C,g2,u2);}}

 {chaos::Game g2;auto&p=g2.permanent;p.specialtyStock={3,0};p.specialtyEnabled=1;Surface s=surf(px);s3::drawSpecialty(s,C,g2);
  for(int i=0;i<2;i++)frame(spRow(i),px,P.CR);frame(spTog(0),px,P.C1);frame(spTog(1),px,P.H3);frame(spSell(0),px,P.LT);frame(spSell(1),px,P.CR);
  Surface s1=surf(px);s3::drawForecast(s1,C,g2);frame({12,156,296,44},px,P.LT);}
 {chaos::Game g2;s3::Ui2 u2;g2.sold={9,9,9,9};g2.newSpecies=~uint64_t(0);g2.newRecords=1;g2.newRelics=1;   // 段はどれも描ける（多い数でも面からはみ出さない＝落ちない）
  for(int ph:{s3::PH_SALES,s3::PH_STORM,s3::PH_RESCUE,s3::PH_DISC})for(uint32_t ms:{0u,600u,3000u}){u2.phase=ph;u2.resultMs=ms;Surface s=surf(px);s3::drawResultPhase(s,C,g2,u2);frame({96,209,128,22},px,P.LT);}
  for(auto e:{chaos::End::Returned,chaos::End::Storm,chaos::End::Lost}){g2.outcome=e;g2.lastValue=99999;g2.permanent.beacon=99;g2.recoveredCount=3;g2.facilityParts=9;g2.facilityCoins=999;Surface s=surf(px);s3::drawSummary(s,C,g2);frame({14,8,292,224},px,P.G1);}}
 {Surface s=surf(px);s3::drawStormConfirm(s,C,chaos::Game());frame(stGo,px,P.LT);frame(stNo,px,P.CR);frame({20,24,280,116},px,P.WA);}
 // 案内は 7 ページ全部が描け、ボタンの枠が当たり判定と同じ所にある（最初のページに もどる は無い）。保存失敗は 2 通り。目的: 英字だった案内・保存失敗を新しい絵へ移したときに、触る場所と絵がずれない・全ページで札が揃う
 {s3::Ui2 u2;static_assert(chaos::GuideCount==7);
  for(int pg=0;pg<7;pg++){u2.guidePage=pg;Surface s=surf(px);s3::drawGuide(s,C,u2);frame(gdSkip,px,P.CR);frame(gdNext,px,P.LT);frame({6,30,308,120},px,P.CR);if(pg)frame(gdPrev,px,P.CR);}
  u2.saveBlocked=true;{Surface s=surf(px);s3::drawSaveFail(s,C,u2);frame(sfRetry,px,P.LT);frame(sfExit,px,P.CR);frame({20,24,280,116},px,P.WA);}
  u2.saveBlocked=false;{Surface s=surf(px);s3::drawSaveFail(s,C,u2);frame(sfSave,px,P.LT);}}
 // 札を読まない（pack が壊れている）ときは ready が false になり、呼び出し側が従来の画面へ戻れる
 s3::Ctx none;assert(!s3::ready(none)&&!s3::ready2(none));
}
int main(){layout();layout2();rendered();printf("screens ok\n");}
