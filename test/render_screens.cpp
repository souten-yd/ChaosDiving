// 潜水以外の新しい画面を PPM に書き出す host の道具（firmware と同じ src/screens_v3.h を使う）。目で確かめるためのもので、試験ではない。
// 使い方: render_screens <pack の置き場> <出力の置き場> [round] [場面 ...]   場面: title harbor shop gear chart journal newfish（省略で全部）
// round を付けると丸い画面（StopWatch 466x466・src/screens_round.h）。円の外は黒で書く。同じ場面の名前・同じ状態で描く。
// 動く下地（scenefx）: fx を付けると題・港・店・嵐の確認（lastdive）・沖（fish_fx）の下地を動く下地で描く。minute=<日本時間の分 0..1439・無ければ画面の既定> wx=<0 晴れ 1 霧 2 風雨 3 嵐> seed=<n> t=<ms>
// 出力は <場面>.ppm。見本との並べ比較は tools/compare_screens.py。
#include <cstdlib>
#include <cstring>
#include "engine_common.hpp"
#include "../src/settings_v3.h"
using namespace engine;
static bool roundMode=false;
#define DRAW(fn,...) (roundMode?s3r::fn(s,C,##__VA_ARGS__):s3::fn(s,C,##__VA_ARGS__))
static bool fxOn=false;static int fxMinute=-1,fxWx=0,fxSeed=1;static uint32_t fxT=0;
static std::vector<Blob> blobs;
static SpriteSet plates,uiSet,gfxSet;static LayerView layers[s3::BG_N];static bool layerOk[s3::BG_N];static std::string packDir;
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
 C.gf=loadSprites(gfxSet,"spr_gfx.cds");   // 設定の札（無ければ港の札は「音」のまま）
 if(!s3::ready(C)){fprintf(stderr,"spr_scr.cds が読めない／札が足りない\n");return 1;}
 std::vector<std::string> want;for(int i=3;i<argc;i++){std::string a=argv[i];
  if(a=="round")roundMode=true;else if(a=="fx")fxOn=true;else if(a.rfind("minute=",0)==0)fxMinute=atoi(a.c_str()+7);else if(a.rfind("wx=",0)==0)fxWx=atoi(a.c_str()+3);else if(a.rfind("seed=",0)==0)fxSeed=atoi(a.c_str()+5);else if(a.rfind("t=",0)==0)fxT=uint32_t(atoi(a.c_str()+2));else want.push_back(a);}
 namespace sx=chaos::scenefx;static sx::State fxs[sx::S_COUNT];static s3::FxCtx fxc;static SpriteSet fxSet;
 if(fxOn){blobs.reserve(64);auto p=packDir+"/scr_fx.cds";blobs.push_back(loadFile(p));if(!fxSet.parse(blobs.back().data(),blobs.back().size())){fprintf(stderr,"scr_fx.cds が読めない\n");return 1;}}
 const int SW=roundMode?466:320,SH=roundMode?466:240;
 if(want.empty())want={"title","harbor","shop","gear","gear2","chart","journal","newfish"};
 for(auto&n:want){
  int fsc=-1;if(fxOn){fsc=n=="title"?sx::S_TITLE:n=="harbor"||n=="harbor_gain"?sx::S_HARBOR:n=="shop"||n=="shop_arm"||n=="shop_new"?sx::S_SHOP:n=="lastdive"?sx::S_STORM:n=="fish_fx"||n.rfind("fishing",0)==0?sx::S_FISH:-1;
   if(fsc>=0&&!fxs[fsc].ready()){const LayerView*L=bgOf(s3::fxBgOf(fsc),nullptr);if(!L||!sx::begin(fxs[fsc],fsc,*L,[](size_t k)->void*{return std::calloc(1,k);})){fprintf(stderr,"scenefx begin 失敗\n");return 1;}sx::bindSprites(fxs[fsc],&fxSet);}
   fxc.st=fsc>=0?&fxs[fsc]:nullptr;fxc.env.minute=fxMinute;fxc.env.weather=uint8_t(fxWx);fxc.env.seed=uint32_t(fxSeed);fxc.tMs=fxT;C.fx=fsc>=0&&n!="fish_fx"?&fxc:nullptr;}
  const bool fishScene=n.rfind("fishing",0)==0||n=="harbor_f2";
  chaos::Game gm;auto&p=gm.permanent;p.coins=1280;p.day=2;s3::UiState u;u.gearSel=1;s3::Ui2 u2;
  if(fishScene&&(fxOn||fxWx||fxMinute>=0)){static const int dayOf[4]={1,2,3,7};p.day=uint8_t(dayOf[fxWx&3]);if(fxMinute>=0)gm.now=(chaos::ClockMin/86400+30)*86400+uint64_t(((fxMinute-540)%1440+1440)%1440)*60;}   // 釣りの天気・夜は Game 側（fishWeather・fishNight）も同じ条件にする
  std::vector<uint16_t> buf(SW*SH,0);Surface s(buf.data(),SW,SH,false);
  if(n=="fish_fx"){if(fsc<0){fprintf(stderr,"fish_fx は fx が要る\n");return 2;}sx::draw(s,fxs[fsc],fxc.env,fxc.tMs,roundMode);}
  else if(n=="title"){p.day=3;DRAW(drawTitle,gm);}
  else if(n=="harbor"){p.stock[0]=6;DRAW(drawHarbor,gm,u);}
  else if(n=="harbor_dun"){p.stock[0]=6;p.dunCleared=31;p.costumes=31;p.suitParts=15;p.blueprints=31;DRAW(drawHarbor,gm,u);}   // 5 つのダンジョンを踏破した港の踏破の印
  else if(n=="harbor_f3"){p.stock[0]=6;p.mats={12,3,207,1840};gm.ensureSea();p.fishSeaLeft=p.fishSeaTotal*37/100;chaos::sk::setFishChains(p.tree,0,0,0,3);chaos::sk::grantAncestors(p.tree);p.fishAwayFish=13440;DRAW(drawHarbor,gm,u);}   // 釣り F3: 港の「留守の釣果」の札
  else if(n=="harbor_f2"){p.stock[0]=6;p.mats={12,3,207,1840};gm.ensureSea();p.fishSeaLeft=p.fishSeaTotal*37/100;DRAW(drawHarbor,gm,u);}   // 釣り F2: 港の「釣り」の札の残りと素材
  else if(n=="shop"){p.research=true;p.excluded=2;p.signature=3;p.reputation=20;p.request=2;p.stock[0]=6;p.stock[1]=2;p.stock[3]=1;DRAW(drawShop,gm);}
  else if(n=="chart"){p.speciesSeen=0xF;DRAW(drawChart,gm);}
  else if(n.rfind("chart_",0)==0){   // chart_<区>[_scan]: 区ごとの図・今日の魚の信号
   p.speciesSeen=0xF;p.seaVisited=0x1FF;p.seaStars=0x105;p.seaLamps=3;p.seaStart=5;p.records=1;u.chartIdx=unsigned(atoi(n.c_str()+6));u.chartScan=n.find("_scan")!=std::string::npos;DRAW(drawChart,gm,u);}
  else if(n=="journal"){p.speciesSeen=0xF;u.jSel=3;DRAW(drawJournal,gm,u);}
  else if(n=="newfish"){DRAW(drawNewFish,3);}
  // 見本に無い状態（新しい遊び始め・最大・後ろのページ）。表示が崩れないかを目で見る
  else if(n=="shop_arm"){p.research=true;p.excluded=2;p.signature=1;p.reputation=20;p.request=2;p.stock[0]=6;p.stock[1]=2;p.stock[3]=1;DRAW(drawShop,gm,1);}
  else if(n=="shop_new"){p.coins=0;DRAW(drawShop,gm);}
  // 工房の新しい頁（P4b）: 艇体・艇の部品・スーツ・衣装
  else if(n.rfind("ws_",0)==0){
   p.coins=48000;p.parts=12;p.mats={9,6,4,7};p.day=3;p.dunCleared=1;p.costumes=1;p.suitParts=1;p.blueprints=1;
   if(n=="ws_hull"){p.subBuilt=2;p.subHull=1;u.gearPage=2;u.gearSel=1;}                               // 建造済みのはくちょうに乗る
   else if(n.rfind("ws_hull_sel",0)==0){p.blueprints=31;p.subBuilt=62;p.subHull=unsigned(atoi(n.c_str()+11))>0?uint8_t(atoi(n.c_str()+11)):1;u.gearPage=2;u.gearSel=atoi(n.c_str()+11);}   // 6 つの船体の絵を順に
   else if(n=="ws_hull_build"){u.gearPage=2;u.gearSel=1;}                                              // 設計図あり・まだ建てていない（建造できる）
   else if(n=="ws_hull_short"){p.mats={1,0,0,0};u.gearPage=2;u.gearSel=1;}                           // 素材が足りない（赤）
   else if(n=="ws_hull_unk"){p.subBuilt=2;p.subHull=1;u.gearPage=2;u.gearSel=3;}                     // 設計図がまだ無い（？）
   else if(n=="ws_parts"){p.subBuilt=2;p.subHull=1;p.subParts={1,1,0,0,1,0};u.gearPage=3;u.gearSel=1;}
   else if(n=="ws_parts_full"){p.blueprints=31;p.subBuilt=62;p.subHull=5;p.subParts={3,3,2,1,3,2};u.gearPage=3;u.gearSel=5;}
   else if(n=="ws_suit"){p.suit={1,2,0,1,0};u.gearPage=4;u.gearSel=2;}
   else if(n=="ws_suit_max"){p.suit={3,3,3,3,3};u.gearPage=4;u.gearSel=4;}
   else if(n=="ws_wear"){p.costumeWorn=255;u.gearPage=5;u.gearSel=1;}                                  // 着られる
   else if(n=="ws_wear_on"){p.costumeWorn=0;u.gearPage=5;u.gearSel=1;}                                 // 着ている
   else if(n=="ws_wear_c2"){p.dunCleared=7;p.costumes=7;p.suitParts=3;p.costumeWorn=1;u.gearPage=5;u.gearSel=2;}                  // 洞窟探検服を着ている
   else if(n=="ws_wear_c3"){p.dunCleared=7;p.costumes=7;p.suitParts=3;p.costumeWorn=2;u.gearPage=5;u.gearSel=3;}                  // 研究所の白衣スーツを着ている
   else if(n=="ws_wear_c4"){p.dunCleared=31;p.costumes=31;p.suitParts=15;p.blueprints=31;p.costumeWorn=3;u.gearPage=5;u.gearSel=4;}                  // 星船の操縦士服を着ている（D4）
   else if(n=="ws_wear_c5"){p.dunCleared=31;p.costumes=31;p.suitParts=15;p.blueprints=31;p.costumeWorn=4;u.gearPage=5;u.gearSel=5;}                  // 氷の繭スーツを着ている（D5）
   else if(n=="ws_suit_all"){p.dunCleared=31;p.costumes=31;p.suitParts=15;p.blueprints=31;u.gearPage=4;u.gearSel=1;}                              // 5 つのダンジョンの部品がそろったスーツの頁
   else if(n=="ws_helm"){p.dunCleared=7;p.costumes=7;p.suitParts=3;u.gearPage=4;u.gearSel=0;}                                      // 反響ソナーの兜（スーツの兜の行）
   // D6〜D8（衣装 8 着・スーツの改良 6 つ）。頁 5=ふつう＋衣装 0〜4・頁 6=衣装 5〜7・頁 7=スーツの改良
   else if(n=="ws_cos1_all"){p.dunCleared=255;p.costumes=255;p.suitParts=255;p.blueprints=31;p.costumeWorn=4;u.gearPage=5;u.gearSel=5;}               // 頁 5（衣装 0〜4 を全部持つ）
   else if(n=="ws_cos2_all"){p.dunCleared=255;p.costumes=255;p.suitParts=255;p.blueprints=31;p.costumeWorn=6;u.gearPage=6;u.gearSel=1;}              // 頁 6（5〜7 を全部持つ・軌道の宇宙服を着ている）
   else if(n=="ws_cos2_c5"){p.dunCleared=255;p.costumes=255;p.costumeWorn=255;u.gearPage=6;u.gearSel=0;}                                          // 頁 6 の先頭（結晶の衣・着られる）
   else if(n=="ws_cos2_c7"){p.dunCleared=255;p.costumes=255;p.costumeWorn=7;u.gearPage=6;u.gearSel=2;}                                            // 核の光のスーツを着ている
   else if(n=="ws_cos2_some"){p.dunCleared=31;p.costumes=63;p.costumeWorn=5;u.gearPage=6;u.gearSel=1;}                                            // 結晶の衣だけ持つ（残りは「？」）
   else if(n=="ws_parts_all"){p.dunCleared=255;p.costumes=255;p.suitParts=255;u.gearPage=7;u.gearSel=1;}                                          // 改良部品を全部持つ
   else if(n=="ws_parts_some"){p.dunCleared=31;p.costumes=31;p.suitParts=0x0F;u.gearPage=7;u.gearSel=1;}                                          // 防衛の盾・冷却材の被膜だけ（D4・D5）
   else if(n=="ws_parts_unk"){p.dunCleared=31;p.costumes=31;p.suitParts=0x0F;u.gearPage=7;u.gearSel=3;}                                           // 持っていない部品を選ぶ
   else if(n=="ws_parts_d7"){p.dunCleared=127;p.costumes=127;p.suitParts=0x7F;u.gearPage=7;u.gearSel=2;}                                          // D7 まで（姿勢制御を選ぶ）
   else if(n=="ws_wear_unk"){p.costumeWorn=0;u.gearPage=5;u.gearSel=3;}
   DRAW(drawGear,gm,u);}
  else if(n=="harbor_sub"){p.stock[0]=6;p.blueprints=1;p.subBuilt=2;p.subHull=1;DRAW(drawHarbor,gm,u);}
  else if(n.rfind("chartsub_",0)==0){p.speciesSeen=0xF;p.seaVisited=0x3F;p.seaLamps=1;const bool far=n.find("_far")!=std::string::npos;p.subBuilt=far?8:2;p.subHull=far?3:1;p.blueprints=5;p.subParts={0,0,0,1,0,0};p.dunEntered=0;u.chartIdx=unsigned(atoi(n.c_str()+9));DRAW(drawChart,gm,u);}
  else if(n=="journal_alien"){p.speciesSeen=(uint64_t(1)<<50)|(uint64_t(1)<<53)|(uint64_t(1)<<49)|1;u.jPage=6;u.jSel=50;DRAW(drawJournal,gm,u);}   // 特別枠を見つけた頁（ゆりかごクラゲ・信号のこ）。未発見の 2 つは「？？？」
  else if(n=="journal_alien2"){p.speciesSeen=(uint64_t(1)<<50)|(uint64_t(1)<<53);u.jPage=6;u.jSel=53;DRAW(drawJournal,gm,u);}              // 信号のこを選ぶ
  else if(n=="journal_alien_unk"){p.speciesSeen=(uint64_t(1)<<49)|1;u.jPage=6;u.jSel=51;DRAW(drawJournal,gm,u);}                           // 特別枠が 4 つとも未発見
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
  // ---- 釣り（F1）。同じ種・同じ操り手で決まった場面まで進めて描く。fishing_f<番号> は 15 コマごとの連続の絵
  else if(n.rfind("fishing",0)==0){
   gm.scene=chaos::Scene::Fishing;p.coins=1234;chaos::sk::setFishChains(p.tree,5,3,0,0);chaos::sk::grantAncestors(p.tree);p.fishEarned=9999;
   bool tree=false;
   auto bot=[&](bool down){const auto&q=gm.fs;int best=-1,bd=1<<30;
    for(int i=0;i<q.fishCount;i++){const auto&f=q.fish[i];if(f.hooked)continue;
     if(down){int dy=f.y-q.hy,dx=std::abs(f.x-q.hx);if(dy<-10||dy>70||dx>60)continue;if(dx<bd){bd=dx;best=i;}}
     else{int dy=q.hy-f.y;if(dy<-5||dy>110)continue;int d=dy+std::abs(f.x-q.hx);if(d<bd){bd=d;best=i;}}}
    if(best<0)return 0;int dx=q.fish[best].x-q.hx;if(down)return dx>=0?-1:1;return dx>6?1:dx<-6?-1:0;};
   auto run=[&](auto stop){gm.castLine();for(int t=0;t<4000&&!stop(gm.fs);t++){int d=gm.fs.phase==chaos::fish2::Phase::Drop?bot(true):gm.fs.phase==chaos::fish2::Phase::Reel?bot(false):0;gm.fishTick(d);if(gm.fs.phase==chaos::fish2::Phase::Splash&&gm.fs.phaseTick>=3&&gm.fs.tick%3==0)gm.fishTap();}};
   using chaos::fish2::Phase;
   if(n=="fishing"){gm.openFishing();}
   else if(n=="fishing_drop"){gm.fishEnv.spawnPermille=1000;run([](const chaos::fish2::Session&q){return q.phase!=Phase::Drop||q.tick>=70;});}
   else if(n=="fishing_reel"){run([](const chaos::fish2::Session&q){return q.phase==Phase::Reel&&q.hookedCount>=4&&q.hy<=120;});}
   else if(n=="fishing_splash"){run([](const chaos::fish2::Session&q){return q.phase==Phase::Splash&&q.phaseTick>=9;});}
   else if(n=="fishing_result"){p.fishLine=6;p.fishMarket=4;run([](const chaos::fish2::Session&q){return q.phase==Phase::Done;});gm.lastFishNew=3;}
   else if(n=="fishing_result0"){p.fishLine=0;p.fishMarket=0;gm.fs=chaos::fish2::Session{};gm.fs.phase=Phase::Done;gm.fs.settled=true;gm.lastFish=chaos::fish2::Result{};}
   else if(n=="fishing_left"){p.mats={12,3,207,1840};gm.ensureSea();p.fishSeaLeft=p.fishSeaTotal*37/100;gm.openFishing();}   // 港から開いた直後（この海の残り・素材・天気）
   else if(n=="fishing_empty"){gm.ensureSea();p.fishSeaLeft=0;p.mats={12,3,207,1840};gm.openFishing();}
   else if(n=="fishing_chest"||n=="fishing_storm_drop"||n=="fishing_night_drop"){   // 宝箱が開く瞬間（寄せ餌 5・毎回同じ操り手で探す）／嵐・夜の落下
    p.fishBait=n=="fishing_chest"?5:6;p.fishLine=6;gm.ensureSea();p.fishSeaLeft=p.fishSeaTotal*52/100;
    if(n!="fishing_chest")run([](const chaos::fish2::Session&q){return q.phase!=Phase::Drop||q.tick>=70;});
    else{for(int at=0;at<400;at++){gm.fs=chaos::fish2::Session{};gm.scene=chaos::Scene::Fishing;bool found=false;
      auto stop=[&](const chaos::fish2::Session&q){if(q.phase==Phase::Splash)for(int i=0;i<q.hookedCount;i++)if(q.hooked[i].chest&&q.hooked[i].state==2&&int(q.phaseTick)-q.hooked[i].at<=3)return found=true;return false;};
      run(stop);if(found)break;gm.fs.phase=Phase::Ready;}}}
   else if(n=="fishing_cleared"){p.fishBait=3;gm.ensureSea();p.fishSeaLeft=1;p.fishLine=4;for(int at=0;at<50&&!gm.lastFishCleared;at++){gm.fs=chaos::fish2::Session{};run([](const chaos::fish2::Session&q){return q.phase==Phase::Done;});}}
   // 釣り F3: 星船の技術。fishing_star<段>[_<場面>]: 網が掛かった瞬間(reel)・水面で弾ける(burst)・数が増える(surge)・結果(done)
   else if(n.rfind("fishing_star",0)==0&&n.size()>=13&&n[12]>='4'&&n[12]<='6'){int st=n[12]-'0';p.fishStar=uint8_t(st);p.fishBait=6;p.fishLine=6;p.fishMarket=6;gm.ensureSea();
    std::string w=n.size()>13?n.substr(14):"reel";
    if(w=="reel")run([](const chaos::fish2::Session&q){return q.phase==Phase::Reel&&q.swarmN>0&&int(q.tick)-int(q.sweepAt)>=5;});
    else if(w=="rise")run([](const chaos::fish2::Session&q){return q.phase==Phase::Reel&&q.swarmN>0&&q.hy<=200;});
    else if(w=="burst")run([](const chaos::fish2::Session&q){return q.phase==Phase::Splash&&q.swarmN>0&&int(q.phaseTick)>=chaos::fish2::Session::SwarmAt+5;});
    else if(w=="surge")run([](const chaos::fish2::Session&q){return q.phase==Phase::Splash&&q.swarmN>0&&int(q.phaseTick)>=chaos::fish2::Session::SwarmAt+16;});
    else run([](const chaos::fish2::Session&q){return q.phase==Phase::Done;});}
   else if(n=="fishing_away"){chaos::sk::setFishChains(p.tree,5,3,0,3);chaos::sk::grantAncestors(p.tree);p.fishAwayFish=13440;p.fishAwayCoins=2150400;p.mats={12,3,207,1840};gm.ensureSea();p.fishSeaLeft=p.fishSeaTotal*61/100;}
   else if(n=="fishing_away_big"){chaos::sk::setFishChains(p.tree,6,6,6,6);chaos::sk::grantAncestors(p.tree);p.fishAwayFish=360000000;p.fishAwayCoins=123456789012ULL;gm.ensureSea();p.fishSeaLeft=0;}
   else if(n.rfind("fishing_f",0)==0){int target=atoi(n.c_str()+9)*15;run([&](const chaos::fish2::Session&q){return int(q.tick)>=target||q.phase==Phase::Done;});}
   else{fprintf(stderr,"unknown scene %s\n",n.c_str());return 2;}
   (void)tree;u2.frame=gm.fs.tick/2;DRAW(drawFishing,gm,u2);}
  else if(n=="specialty"){p.specialtyStock={4,0};p.specialtyPremium={1,0};p.specialtyEnabled=1;DRAW(drawSpecialty,gm);}
  else if(n=="forecast"){p.stock={6,2,0,1};p.reputation=20;DRAW(drawForecast,gm);}
  else if(n=="storm"){u2.phase=s3::PH_STORM;DRAW(drawResultPhase,gm,u2);}
  else if(n=="rescue"){u2.phase=s3::PH_RESCUE;DRAW(drawResultPhase,gm,u2);}
  else if(n=="sales"){u2.phase=s3::PH_SALES;u2.resultMs=1500;gm.sold={3,1,0,1};gm.lastCatch=48600;DRAW(drawResultPhase,gm,u2);}
  else if(n=="discovery"){u2.phase=s3::PH_DISC;gm.newSpecies=5;gm.newRecords=1;DRAW(drawResultPhase,gm,u2);}
  else if(n=="dun_reward"){u2.phase=s3::PH_DISC;chaos::Campaign q;gm.dunGrant=chaos::grantDungeon(q,0,1,7);gm.dunGrantId=0;DRAW(drawResultPhase,gm,u2);}   // スペシャルダンジョンの初踏破
  else if(n=="dun_repeat"){u2.phase=s3::PH_DISC;chaos::Campaign q;chaos::grantDungeon(q,0,1,0);q.dunLooted=0;gm.dunGrant=chaos::grantDungeon(q,0,1,0);gm.dunGrantId=0;DRAW(drawResultPhase,gm,u2);}   // 2 回目から（素材とお金）
  else if(n=="dun_reward2"){u2.phase=s3::PH_DISC;chaos::Campaign q;gm.dunGrant=chaos::grantDungeon(q,1,1,7);gm.dunGrantId=1;DRAW(drawResultPhase,gm,u2);}   // D2 鳴き洞の初踏破（洞窟探検服・反響ソナーの兜）
  else if(n=="dun_reward4"){u2.phase=s3::PH_DISC;chaos::Campaign q;gm.dunGrant=chaos::grantDungeon(q,3,1,7);gm.dunGrantId=3;DRAW(drawResultPhase,gm,u2);}   // D4 星船の格納庫の初踏破（星船の脱出艇の設計図・操縦士服・防衛の盾）
  else if(n=="dun_reward5"){u2.phase=s3::PH_DISC;chaos::Campaign q;gm.dunGrant=chaos::grantDungeon(q,4,1,7);gm.dunGrantId=4;DRAW(drawResultPhase,gm,u2);}   // D5 冬眠区画の初踏破（深海の鐘の設計図・氷の繭スーツ・冷却材の被膜）
  else if(n=="dun_reward3"){u2.phase=s3::PH_DISC;chaos::Campaign q;gm.dunGrant=chaos::grantDungeon(q,2,1,7);gm.dunGrantId=2;DRAW(drawResultPhase,gm,u2);}   // D3 旧・海洋研究所の初踏破（エビ型探査艇の設計図・白衣スーツ）
  else if(n=="dun_reward6"){u2.phase=s3::PH_DISC;chaos::Campaign q;gm.dunGrant=chaos::grantDungeon(q,5,1,7);gm.dunGrantId=5;DRAW(drawResultPhase,gm,u2);}   // D6 結晶の書庫の初踏破（結晶の衣・結晶の照準器）
  else if(n=="dun_reward7"){u2.phase=s3::PH_DISC;chaos::Campaign q;gm.dunGrant=chaos::grantDungeon(q,6,1,7);gm.dunGrantId=6;DRAW(drawResultPhase,gm,u2);}   // D7 落ちた軌道塔の初踏破（軌道の宇宙服・マンタ型高速艇の設計図・重力の錨・姿勢制御の 4 行）
  else if(n=="dun_reward7n"){u2.phase=s3::PH_DISC;chaos::Campaign q;gm.dunGrant=chaos::grantDungeon(q,6,1,7);gm.dunGrantId=6;gm.newRecords=1;gm.newSpecies=0x30;DRAW(drawResultPhase,gm,u2);}   // 4 行の下に「記録・新種」の行が続くとき
  else if(n=="dun_reward8"){u2.phase=s3::PH_DISC;chaos::Campaign q;gm.dunGrant=chaos::grantDungeon(q,7,1,7);gm.dunGrantId=7;DRAW(drawResultPhase,gm,u2);}   // D8 核への回廊の初踏破（核の光のスーツ・核の共鳴器）
  else if(n=="dun_repeat8"){u2.phase=s3::PH_DISC;chaos::Campaign q;chaos::grantDungeon(q,7,1,0);gm.dunGrant=chaos::grantDungeon(q,7,3,0);gm.dunGrantId=7;DRAW(drawResultPhase,gm,u2);}   // D8 の 2 回目（素材とお金・脇の宝箱）
  else if(n=="harbor_dun8"){p.stock[0]=6;p.dunCleared=255;p.costumes=255;p.suitParts=255;p.blueprints=31;DRAW(drawHarbor,gm,u);}   // 8 つ全部の踏破の印
  else if(n=="harbor_dun6"){p.stock[0]=6;p.dunCleared=0x2B;p.costumes=0x2B;DRAW(drawHarbor,gm,u);}   // D1・D2・D4・D6 だけ（点く・点かないが混ざる）
  else if(n.rfind("chartd8_",0)==0){p.speciesSeen=0xF;p.seaVisited=0xFFF;p.seaLamps=1;p.subBuilt=8;p.subHull=3;p.blueprints=5;p.subParts={0,0,0,1,0,0};u.chartIdx=unsigned(atoi(n.c_str()+8));DRAW(drawChart,gm,u);}   // 海図の入口の印（ソナーあり・D8 は紫）
  else if(n=="harbor_dun3"){p.dunCleared=7;p.costumes=7;p.blueprints=3;p.suitParts=3;DRAW(drawHarbor,gm,u);}   // 3 つとも踏破（港の踏破の印）
  else if(n=="harbor_dun"){p.dunCleared=1;p.costumes=1;p.blueprints=1;p.suitParts=0;DRAW(drawHarbor,gm,u);}
  else if(n=="summary"){gm.outcome=chaos::End::Returned;gm.sold={3,1,0,1};gm.specialtySold={1,0};gm.lastValue=905;gm.lastCatch=1250;gm.newRecords=1;p.beacon=3;gm.recoveredCount=1;gm.facilityParts=2;gm.facilityCoins=30;DRAW(drawSummary,gm);}
  else if(n=="summary_storm"){gm.outcome=chaos::End::Storm;gm.sold={3,1,0,1};gm.specialtySold={1,0};gm.lastValue=905;gm.newSpecies=3;DRAW(drawSummary,gm);}
  else if(n=="summary_lost"){gm.outcome=chaos::End::Lost;gm.lastValue=0;DRAW(drawSummary,gm);}
  else if(n=="summary_req"){gm.outcome=chaos::End::Returned;gm.sold={9,9,9,9};gm.specialtySold={9,9};gm.lastValue=12345;gm.requestDone=true;p.beacon=12;gm.coastalParts=1;DRAW(drawSummary,gm);}
  else if(n=="lastdive"){p.day=7;p.seaEarned=5600000;DRAW(drawStormConfirm,gm);}   // 海のリセットの確認（いまの稼ぎで得る星の記憶つき）
  // スキルツリー（P4d）。tree_<場面>: early（序盤）・mid（中盤）・late（終盤）・all（全体の縮小）・card（選んだマス）・poor（お金が足りない）・locked（条件がまだ）・buy（買った瞬間）・max（極めたマス）／fishing_up: 釣りの強化から
  else if(n.rfind("tree_",0)==0){
   using namespace chaos;auto buyUpTo=[&](uint64_t budget){gm.scene=Scene::Skills;p.coins=budget;for(int k=0;k<5000;k++){int best=-1;uint64_t bp=~uint64_t(0);for(int i=1;i<sk::NodeCount;i++)if(gm.canBuyNode(i)&&gm.nodePrice(i)<bp){bp=gm.nodePrice(i);best=i;}if(best<0||!gm.buyNode(best))break;}};
   auto centroid=[&](){long sx=0,sy=0,c=0;for(int i=1;i<sk::NodeCount;i++)if(gm.nodeLevel(i)){sx+=sk::def(i).x;sy+=sk::def(i).y;++c;}if(c){u2.treeX=int(sx/c);u2.treeY=int(sy/c);}};
   auto focusNewest=[&](){int best=-1;for(int i=1;i<sk::NodeCount;i++)if(gm.nodeLevel(i)&&(best<0||sk::def(i).tier>=sk::def(best).tier))best=i;if(best>=0){u2.treeX=sk::def(best).x;u2.treeY=sk::def(best).y;}};
   p.memories=n=="tree_late"||n=="tree_all"||n=="tree_max"?120:4;p.seasDone=n=="tree_late"||n=="tree_all"?9:1;p.blueprints=n=="tree_late"||n=="tree_all"?31:0;p.biomesSeen=n=="tree_late"||n=="tree_all"?0xfff:3;
   if(n=="tree_early"||n=="tree_card"||n=="tree_poor"||n=="tree_buy"){buyUpTo(2500);centroid();}
   else if(n=="tree_mid"){buyUpTo(900000);p.biomesSeen=0x3f;focusNewest();}
   else if(n=="tree_late"){buyUpTo(~uint64_t(0)/50);p.coins=912345678901ULL;focusNewest();}
   else if(n=="tree_all"){buyUpTo(~uint64_t(0)/50);p.coins=912345678901ULL;u2.treeAll=true;}
   else if(n=="tree_max"){for(int i=1;i<sk::NodeCount;i++)p.tree[size_t(i)]=sk::def(i).maxLv;p.coins=123456789012ULL;u2.treeX=0;u2.treeY=0;}
   else if(n=="tree_locked"){p.tree[sk::N_HUBU]=1;p.biomesSeen=0;p.coins=5000;u2.treeX=sk::def(sk::N_BGLOW).x;u2.treeY=sk::def(sk::N_BGLOW).y;u2.treeSel=sk::N_BGLOW;}
   else{fprintf(stderr,"unknown scene %s\n",n.c_str());return 2;}
   gm.scene=Scene::Skills;
   if(n=="tree_card"||n=="tree_poor"||n=="tree_buy"){   // 買える中で一番高いマス（poor は買えない一番安いマス）を選ぶ
    p.coins=n=="tree_poor"?0:3000;int pick=-1;for(int i=1;i<sk::NodeCount;i++){if(!gm.nodeVisible(i))continue;const bool can=gm.canBuyNode(i);if(n=="tree_poor"){if(!can&&sk::gateOk(gm.skCtx(),i)&&gm.nodeLevel(i)<sk::def(i).maxLv&&(pick<0||gm.nodePrice(i)<gm.nodePrice(pick)))pick=i;}else if(can&&(pick<0||gm.nodePrice(i)>gm.nodePrice(pick)))pick=i;}
    if(n!="tree_poor")p.coins=std::max<uint64_t>(p.coins,pick>=0?gm.nodePrice(pick)*2:0);else p.coins=pick>=0?gm.nodePrice(pick)/3:0;
    u2.treeSel=pick;if(pick>=0){u2.treeX=sk::def(pick).x;u2.treeY=sk::def(pick).y;}
    if(n=="tree_buy"&&pick>=0){gm.buyNode(pick);u2.treeBuyMs=260;}}
   if(n=="tree_max"){u2.treeSel=sk::N_M_CORE;u2.treeX=sk::def(sk::N_M_CORE).x;u2.treeY=sk::def(sk::N_M_CORE).y;}
   if(n=="tree_late"||n=="tree_mid"){u2.treeSel=-1;}
   u2.treeMs=800;DRAW(drawSkills,gm,u2);}
  else if(n.rfind("big_",0)==0){   // 桁ごとの短い数（所持金の札・値段・獲得）。big_man・big_oku・big_cho・big_kei
   const uint64_t v=n=="big_man"?35600:n=="big_oku"?1234567890ULL:n=="big_cho"?45678901234567ULL:9876543210987654321ULL;p.coins=v;u.gain=v/7;u.pulseMs=n=="big_pulse"?280:0;p.memories=31;p.seasDone=3;DRAW(drawHarbor,gm,u);}
  else if(n=="harbor_pulse"){p.coins=123456789ULL;u.pulseMs=280;p.memories=77;p.seasDone=6;DRAW(drawHarbor,gm,u);}   // 桁が増えた瞬間の強調（所持金の札が光る）
  // 設定の画面（港の「設定」札から開く）。settings=音 小・画質 中（CoreS3 は高として見せる）・settings_high/lite=プリセット・settings_cus=StopWatch の 2 枚目・settings_custom=カスタム（項目をいくつか切った状態）・settings_custom2=その 2 枚目
  else if(n.rfind("settings",0)==0){
   u2.setSound=1;u2.setLevel=1;u2.setCustom=0x20;u2.setPage=0;
   if(n=="settings_high"){u2.setLevel=0;u2.setCustom=0;}else if(n=="settings_lite"){u2.setLevel=2;u2.setCustom=0x27;u2.setSound=0;}
   else if(n=="settings_cus"){u2.setPage=1;}else if(n=="settings_custom"||n=="settings_custom2"){u2.setLevel=3;u2.setCustom=0x2D;u2.setSound=2;u2.setPage=n=="settings_custom2"?1:0;}
   else if(n!="settings"){fprintf(stderr,"unknown scene %s\n",n.c_str());return 2;}
   DRAW(drawSettings,u2);}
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
