// 潜水以外の新しい画面を PPM に書き出す host の道具（firmware と同じ src/screens_v3.h を使う）。目で確かめるためのもので、試験ではない。
// 使い方: render_screens <pack の置き場> <出力の置き場> [round] [場面 ...]   場面: title harbor shop gear chart journal newfish（省略で全部）
// round を付けると丸い画面（StopWatch 466x466・src/screens_round.h）。円の外は黒で書く。同じ場面の名前・同じ状態で描く。
// 出力は <場面>.ppm。見本との並べ比較は tools/compare_screens.py。
#include <cstdlib>
#include <cstring>
#include "engine_common.hpp"
#include "../src/screens_round.h"
using namespace engine;
static bool roundMode=false;
#define DRAW(fn,...) (roundMode?s3r::fn(s,C,##__VA_ARGS__):s3::fn(s,C,##__VA_ARGS__))
static std::vector<Blob> blobs;
static SpriteSet plates,uiSet;static LayerView layers[s3::BG_N];static bool layerOk[s3::BG_N];static std::string packDir;
static const SpriteSet* loadSprites(SpriteSet&s,const char*n){std::string p=packDir+"/"+n;if(!exists(p))return nullptr;blobs.push_back(loadFile(p));return s.parse(blobs.back().data(),blobs.back().size())?&s:nullptr;}
static const LayerView* bgOf(int id,void*){
 if(id<0||id>=s3::BG_N)return nullptr;if(!layerOk[id]){std::string p=packDir+"/"+s3::kBgFile[id];if(!exists(p))return nullptr;blobs.push_back(loadFile(p));layerOk[id]=layers[id].parse(blobs.back().data(),blobs.back().size());}
 return layerOk[id]?&layers[id]:nullptr;
}
static void writePpm(const std::string&path,const std::vector<uint16_t>&buf,int w,int h){
 FILE*o=fopen(path.c_str(),"wb");fprintf(o,"P6\n%d %d\n255\n",w,h);
 for(int i=0;i<w*h;i++){uint16_t v=buf[i];uint8_t p3[3]={uint8_t((v>>11)<<3|(v>>13)),uint8_t(((v>>5)&63)<<2|((v>>9)&3)),uint8_t((v&31)<<3|((v>>2)&7))};fwrite(p3,1,3,o);}
 fclose(o);
}
int main(int argc,char**argv){
 if(argc<3){fprintf(stderr,"usage: render_screens <pack> <out> [scene...]\n");return 2;}
 packDir=argv[1];std::string out=argv[2];
 s3::Ctx C;C.pl=loadSprites(plates,"spr_scr.cds");static v3::View V;V.art.ui=loadSprites(uiSet,"spr_ui.cds");V.art.bind();C.nv=&V;C.bg=bgOf;
 if(!s3::ready(C)){fprintf(stderr,"spr_scr.cds が読めない／札が足りない\n");return 1;}
 std::vector<std::string> want;for(int i=3;i<argc;i++){if(!std::strcmp(argv[i],"round"))roundMode=true;else want.push_back(argv[i]);}
 const int SW=roundMode?466:320,SH=roundMode?466:240;
 if(want.empty())want={"title","harbor","shop","gear","chart","journal","newfish"};
 for(auto&n:want){
  chaos::Game gm;auto&p=gm.permanent;p.coins=1280;p.day=2;s3::UiState u;u.gearSel=1;s3::Ui2 u2;
  std::vector<uint16_t> buf(SW*SH,0);Surface s(buf.data(),SW,SH,false);
  if(n=="title"){p.day=3;DRAW(drawTitle,gm);}
  else if(n=="harbor"){p.stock[0]=6;DRAW(drawHarbor,gm,u);}
  else if(n=="shop"){p.research=true;p.excluded=2;p.signature=3;p.reputation=20;p.request=2;p.stock[0]=6;p.stock[1]=2;p.stock[3]=1;DRAW(drawShop,gm);}
  else if(n=="gear"){p.parts=7;p.gear={2,1,1,0};DRAW(drawGear,gm,u);}
  else if(n=="chart"){p.speciesSeen=0xF;DRAW(drawChart,gm);}
  else if(n.rfind("chart_",0)==0){   // chart_<区>[_scan]: 区ごとの図・今日の魚の信号
   p.speciesSeen=0xF;p.epochBest=12;p.beacon=6;p.records=1;u.chartIdx=unsigned(atoi(n.c_str()+6));u.chartScan=n.find("_scan")!=std::string::npos;DRAW(drawChart,gm,u);}
  else if(n=="journal"){p.speciesSeen=0xF;u.jSel=3;DRAW(drawJournal,gm,u);}
  else if(n=="newfish"){DRAW(drawNewFish,3);}
  // 見本に無い状態（新しい遊び始め・最大・後ろのページ）。表示が崩れないかを目で見る
  else if(n=="shop_arm"){p.research=true;p.excluded=2;p.signature=1;p.reputation=20;p.request=2;p.stock[0]=6;p.stock[1]=2;p.stock[3]=1;DRAW(drawShop,gm,1);}
  else if(n=="shop_new"){p.coins=0;DRAW(drawShop,gm);}
  else if(n=="gear_max"){p.parts=0;p.coins=30;p.gear={2,2,2,2};u.gearSel=3;DRAW(drawGear,gm,u);}
  else if(n=="journal_p7"){p.speciesSeen=(uint64_t(1)<<49)|(uint64_t(1)<<48)|1;u.jPage=6;DRAW(drawJournal,gm,u);}
  else if(n=="harbor_gain"){p.coins=123456;p.day=7;p.mission.active=false;u.gain=905;u.sound=0;DRAW(drawHarbor,gm,u);}
  else if(n=="newfish_aji"){DRAW(drawNewFish,0);}
  // ---- 画面の作り直し 2（見本 docs/redesign/v3/screens2・tools/make_screens2.py と同じ状態）
  else if(!s3::ready2(C)){fprintf(stderr,"画面の作り直し 2 の札が足りない\n");return 1;}
  else if(n=="goals"){p.best=3;p.speciesSeen=0x1FF;p.goalsClaimed=0;DRAW(drawGoals,gm,u2);}
  else if(n=="goals_done"){p.best=3;p.speciesSeen=0x1FF;p.goalsClaimed=1;p.reputation=12;u2.goalPage=3;DRAW(drawGoals,gm,u2);}
  else if(n=="archive"){p.records=1;DRAW(drawArchive,gm,u2);}
  else if(n=="archive_unknown"){u2.recordPage=4;DRAW(drawArchive,gm,u2);}
  else if(n=="archive_relic"){p.relics=4;u2.recordPage=5;DRAW(drawArchive,gm,u2);}
  else if(n=="lab"){p.parts=7;p.records=1;DRAW(drawLab,gm,u2);}
  else if(n=="lab_shop"){p.parts=1;p.coins=90;p.records=7;p.tech=1u<<chaos::MenuLens;u2.techPage=1;u2.techConfirm=-1;DRAW(drawLab,gm,u2);}
  else if(n=="lab_confirm"){p.parts=7;p.records=7;p.research=true;p.tech=1;u2.techConfirm=1;DRAW(drawLab,gm,u2);}
  else if(n=="uki"){p.beacon=3;p.speciesSeen=7;p.droneModules=8;gm.now=chaos::ClockMin+100;u2.droneMode=1;u2.droneDuration=1;u2.droneExcluded=3;u2.droneDest=3;DRAW(drawDroneConfig,gm,u2);}
  else if(n=="uki_new"){u2.droneMode=0;u2.droneDest=0;DRAW(drawDroneConfig,gm,u2);}
  else if(n=="uki_out"){gm.now=chaos::ClockMin+100000;auto&m=p.mission;m.active=true;m.mode=1;m.duration=1;m.excluded=3;m.region=3;m.rules=2;m.level=2;m.backup=true;m.seed=7;m.clockAnchor=gm.now;m.elapsed=2250;DRAW(drawDroneActive,gm,u2);}
  else if(n=="uki_back"){p.rewardReady=true;p.pending.rooms=6;p.pending.parts=5;p.pending.fish={4,2,0};p.pending.obstacle=1;DRAW(drawDroneReward,gm);}
  else if(n=="uki_back_ok"){p.rewardReady=true;p.pending.rooms=8;p.pending.parts=16;p.pending.fish={24,24,24};DRAW(drawDroneReward,gm);}
  else if(n=="uki_hull"){p.beacon=3;p.parts=4;p.droneLevel=1;u2.droneUpgrade=true;u2.droneTab=0;DRAW(drawDroneUpgrade,gm,u2);}
  else if(n=="uki_module"){p.beacon=3;p.parts=9;u2.droneUpgrade=true;u2.droneTab=2;DRAW(drawDroneUpgrade,gm,u2);}
  else if(n=="uki_hull_max"){p.beacon=3;p.parts=9;p.droneLevel=2;u2.droneUpgrade=true;DRAW(drawDroneUpgrade,gm,u2);}
  else if(n=="fishing"){p.beacon=3;gm.scene=chaos::Scene::Fishing;DRAW(drawFishing,gm,u2);}
  else if(n=="fishing_bite"){p.beacon=3;gm.scene=chaos::Scene::Fishing;gm.fishingTick=2;gm.fishingPhase=chaos::FishingPhase::Bite;DRAW(drawFishing,gm,u2);}
  else if(n=="fishing_reel"){p.beacon=3;gm.scene=chaos::Scene::Fishing;gm.fishingTick=20;gm.fishingPhase=chaos::FishingPhase::Reeling;gm.tension=52;gm.fishProgress=60;DRAW(drawFishing,gm,u2);}
  else if(n=="fishing_wait"){gm.scene=chaos::Scene::Fishing;gm.fishingTick=2;gm.fishingSlot=1;gm.assist=true;gm.fishingPhase=chaos::FishingPhase::Waiting;DRAW(drawFishing,gm,u2);}
  else if(n=="fishing_buoy"){p.beacon=3;p.fished=0x08|0x20;gm.scene=chaos::Scene::Fishing;gm.fishingSite=1;gm.fishingSlot=1;gm.fishingCaught=true;gm.fishingSpecies=7;DRAW(drawFishing,gm,u2);}
  else if(n=="fishing_empty"){p.fished=7;gm.scene=chaos::Scene::Fishing;DRAW(drawFishing,gm,u2);}
  else if(n=="specialty"){p.specialtyStock={4,0};p.specialtyPremium={1,0};p.specialtyEnabled=1;DRAW(drawSpecialty,gm);}
  else if(n=="forecast"){p.stock={6,2,0,1};p.reputation=20;DRAW(drawForecast,gm);}
  else if(n=="storm"){u2.phase=s3::PH_STORM;DRAW(drawResultPhase,gm,u2);}
  else if(n=="rescue"){u2.phase=s3::PH_RESCUE;DRAW(drawResultPhase,gm,u2);}
  else if(n=="sales"){u2.phase=s3::PH_SALES;u2.resultMs=1500;gm.sold={3,1,0,1};DRAW(drawResultPhase,gm,u2);}
  else if(n=="discovery"){u2.phase=s3::PH_DISC;gm.newSpecies=5;gm.newRecords=1;DRAW(drawResultPhase,gm,u2);}
  else if(n=="summary"){gm.outcome=chaos::End::Returned;gm.sold={3,1,0,1};gm.specialtySold={1,0};gm.lastValue=905;gm.newRecords=1;p.beacon=3;gm.recoveredCount=1;gm.facilityParts=2;gm.facilityCoins=30;DRAW(drawSummary,gm);}
  else if(n=="summary_storm"){gm.outcome=chaos::End::Storm;gm.sold={3,1,0,1};gm.specialtySold={1,0};gm.lastValue=905;gm.newSpecies=3;DRAW(drawSummary,gm);}
  else if(n=="summary_lost"){gm.outcome=chaos::End::Lost;gm.lastValue=0;DRAW(drawSummary,gm);}
  else if(n=="summary_req"){gm.outcome=chaos::End::Returned;gm.sold={9,9,9,9};gm.specialtySold={9,9};gm.lastValue=12345;gm.requestDone=true;p.beacon=12;gm.coastalParts=1;DRAW(drawSummary,gm);}
  else if(n=="lastdive"){DRAW(drawStormConfirm);}
  else if(n=="guide"){u2.guidePage=0;DRAW(drawGuide,u2);}
  else if(n=="guide_beacon"){u2.guidePage=3;DRAW(drawGuide,u2);}
  else if(n=="guide_last"){u2.guidePage=6;DRAW(drawGuide,u2);}
  else if(n.rfind("guide_p",0)==0){u2.guidePage=atoi(n.c_str()+7);DRAW(drawGuide,u2);}   // guide_p<0〜6>: 全ページを目で見る
  else if(n=="savefail_blocked"){u2.saveBlocked=true;DRAW(drawSaveFail,u2);}
  else if(n=="savefail"){u2.saveBlocked=false;DRAW(drawSaveFail,u2);}
  else{fprintf(stderr,"unknown scene %s\n",n.c_str());return 2;}
  if(roundMode)for(int y=0;y<SH;y++)for(int x=0;x<SW;x++){float dx=x-232.5f,dy=y-232.5f;if(dx*dx+dy*dy>233.f*233.f)buf[y*SW+x]=0;}
  writePpm(out+"/"+n+".ppm",buf,SW,SH);printf("wrote %s/%s.ppm\n",out.c_str(),n.c_str());
 }
}
