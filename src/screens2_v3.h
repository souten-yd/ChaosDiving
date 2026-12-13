// 画面の作り直し 2（CoreS3 320x240）: 目標・星船の記録・研究室・ウキ・釣り・店の名物・売上の見込み・結果の段・売上のまとめ・嵐の確認。
// 見本は docs/redesign/v3/screens2/cores3_11〜27（作り方 tools/make_screens2.py）。枠の座標・色・札の位置は見本と同じ。
// 道具（札 T・数字 snum・枠 box・下地）は src/screens_v3.h のもの。札の表は tools/screens2_defs.py（英字の元の文と同じ番号）。
// 決まり（game）は読むだけ。触る場所は include/chaos/screen_hits.hpp。札が足りないとき ready2() が false になり、呼び出し側は従来の英字の画面へ戻る。
#pragma once
#include "screens_v3.h"
#include "chaos/mission.hpp"
#include "chaos/technology.hpp"
#include "chaos/recipes.hpp"
#include "fishing_view.h"
namespace s3 {
// 画面ごとの選び（main.cpp の変数の写し）と、動きのコマ
struct Ui2{
 int goalPage=0,recordPage=0,techPage=0,techConfirm=-1;
 int droneMode=1,droneDuration=0,droneExcluded=3;uint32_t droneDest=0;bool droneUpgrade=false,droneConfirm=false;unsigned droneTab=0;
 unsigned frame=0;          // 釣り・ウキの揺れ（100 ms／1 秒ごとに進む）
 int treeX=0,treeY=0,treeSel=-1;bool treeAll=false;uint32_t treeMs=0;int treeBuyMs=-1;/*スキルツリー: 地図の中心（世界）・選び・全体・出てからの時間・買ってからの時間（-1=なし）*/
 int guidePage=0;bool saveBlocked=false;   // 遊び方の案内のページ・保存失敗が「読めない」か（false=保存できない）
 uint8_t setSound=1,setLevel=1,setCustom=0x20,setPage=0;   // 設定の画面: 音（0 切・1 小・2 大）・画質（chaos::gfxset）・StopWatch の頁（0 音と画質・1 カスタム）
 uint32_t resultMs=0;int phase=3;   // 結果の段。phase は chaos::ResultPhase の番号（0 売上・1 嵐・2 救助・3 まとめ・4 発見）
};
enum{PH_SALES=0,PH_STORM=1,PH_RESCUE=2,PH_SUMMARY=3,PH_DISC=4};
inline bool ready2(const Ctx&c){
 static const char* const need[]={"gl_title","gl7","rs_l5_2","lb_e5","dr_send","dr_mod3","bm11","fs_cast","fs_tree","fs_again","fu_4","tn115","td95","trb7","sk_up","sk_hint","mm_new","ft_buy","mn5","me5","ln5","le5","sn5","se5","fs_got","fx_beam","h_away","fs_need","sp_sell","fc_total","rp_storm","rr_total","st_no","gd_t6","gd_l6_3","gd_play","sf_save","t_skip","b_confirm","i_uki2","i_pier","i_buoy"};
 if(!ready(c))return false;for(auto n:need)if(c.pl->find(n)<0)return false;return true;
}
// ---- 共通の部品
inline void footer2(Surface&g,const Ctx&c,const char*back){v3::rect(g,0,206,320,34,pal().K1);v3::rect(g,0,206,320,1,pal().G1);T(g,c,back,8,214);}
inline void boxHit(Surface&g,const chaos::HitBox&b,uint16_t border,uint16_t fill,int inner=-1){box(g,b.x,b.y,b.x+b.w,b.y+b.h,border,fill,inner);}
inline void centerPlate(Surface&g,const Ctx&c,const chaos::HitBox&b,const char*n){Frame f;if(plateFrame(c,n,f))blitPlate(g,c,f,b.x+(b.w-f.w)/2,b.y+(b.h-f.h)/2);}
// 押せるボタン（hot=押すと進む: 灯りの色の二重枠）
inline void button(Surface&g,const Ctx&c,const chaos::HitBox&b,const char*n,bool hot){const Pal&P=pal();boxHit(g,b,hot?P.LT:P.CR,hot?P.NV:P.K1,hot?P.G1:-1);centerPlate(g,c,b,n);}
// 設定の束（spr_gfx.cds）の札のボタン。hot=いま選ばれている（灯りの色の二重枠）
inline void buttonG(Surface&g,const Ctx&c,const chaos::HitBox&b,const char*n,bool hot){const Pal&P=pal();boxHit(g,b,hot?P.LT:P.CR,hot?P.NV:P.K1,hot?P.G1:-1);Frame f;if(plateFrameG(c,n,f))blitPlateG(g,c,f,b.x+(b.w-f.w)/2,b.y+(b.h-f.h)/2);}
inline void pager(Surface&g,const Ctx&c,int page,int pages){
 char b[16];snprintf(b,sizeof b,"%d/%d",page+1,pages);int wl=pw(c,"j_prev"),wr=pw(c,"j_next"),wn=numW(b);int x=160-(wl+6+wn+6+wr)/2;
 T(g,c,"j_prev",x,214);snum(g,c,b,x+wl+6,214,'g');T(g,c,"j_next",x+wl+6+wn+6,214);
}
// 代金（¥ と部品）。足りない方は赤
inline void cost(Surface&g,const Ctx&c,int x,int y,int coins,int parts,bool okc=true,bool okp=true){
 x+=snumI(g,c,"Y",coins,x,y,okc?'g':'r',0,false)+12;v3::diamond(g,x-6,y+7,4,pal().C2);snumI(g,c,"",parts,x,y,okp?'w':'r',0,false);
}
inline int sector(Surface&g,const Ctx&c,const char*dai,const char*ku,unsigned n,int x,int y,int numDy){   // 「第 N 区」。戻りは次の x
 x+=T(g,c,dai,x,y)+3;x+=snumI(g,c,"",int(n),x,y+numDy,'w',0,false)+3;return x+T(g,c,ku,x,y);
}
// ---- 目標（2 つずつ）
inline void drawGoals(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 using namespace chaos::scr;const Pal&P=pal();drawBg(g,c,BG_JOURNAL,P.K1);header(g);T(g,c,"gl_title",8,4);
 {char b[12];snprintf(b,sizeof b,"%u/%u",chaos::bitCount(gm.permanent.goalsClaimed),chaos::GoalCount);int w=snum(g,c,b,312,4,'g',2);T(g,c,"gl_count",312-w-4,4,2);}
 for(int row=0;row<2;row++){
  unsigned id=unsigned(u.goalPage*2+row);if(id>=chaos::GoalCount)break;const auto&goal=chaos::goals[id];char nm[16];
  unsigned prog=std::min(goal.target,chaos::goalProgress(gm.permanent,id));bool claimed=gm.permanent.goalsClaimed&(1u<<id),open=prog==goal.target&&!claimed;
  auto b=rRow(row);int y=b.y;boxHit(g,b,open?P.LT:P.CR,P.K1);
  snprintf(nm,sizeof nm,"gl%u",id);T(g,c,nm,14,y+6);
  {int x=14+T(g,c,"gl_prog",14,y+28)+4;char s[16];snprintf(s,sizeof s,"%u/%u",prog,goal.target);snum(g,c,s,x,y+27,'w');}
  {int x=104+T(g,c,"gl_rew",104,y+28)+4;cost(g,c,x,y+27,int(goal.coins),int(goal.parts));}
  v3::rect(g,14,y+52,194,10,P.K0);v3::rect(g,15,y+53,192,8,P.H1);v3::rect(g,15,y+53,int(192*prog/goal.target),8,prog>=goal.target?P.LT:P.C1);
  if(claimed){auto r=rBtn(row);boxHit(g,r,P.H2,P.K1);centerPlate(g,c,r,"b_done");}
  else button(g,c,rBtn(row),open?"b_claim":"b_lock",open);
 }
 footer2(g,c,"b_book");pager(g,c,u.goalPage,int(chaos::GoalCount/2));
}
// ---- 星船の記録（記録 3・遺物 3）
inline void drawArchive(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 const Pal&P=pal();int p=std::clamp(u.recordPage,0,5);bool relic=p>=3;unsigned id=unsigned(relic?p-3:p);
 bool known=(relic?gm.permanent.relics:gm.permanent.records)&(1u<<id);char nm[16];
 drawBg(g,c,BG_CHART,P.K1);header(g);T(g,c,"rs_title",8,4);chip(g,c,258,3,58,relic?"rs_kind1":"rs_kind0",P.P2);
 box(g,6,30,314,200,P.P2,P.K1);v3::diamond(g,26,52,7,known?P.P2:P.H2);v3::diamond(g,26,52,3,known?P.C2:P.H3);
 if(known){snprintf(nm,sizeof nm,"rs_t%d",p);T(g,c,nm,44,43);}else T(g,c,relic?"rs_unk1":"rs_unk0",44,43);
 for(int i=0;i<3;i++){if(known){snprintf(nm,sizeof nm,"rs_l%d_%d",p,i);T(g,c,nm,24,78+i*24);}else T(g,c,"rs_dash",24,78+i*24);}
 v3::rect(g,24,160,272,1,P.H2);
 if(relic)T(g,c,"rs_cache",24,172);else{snprintf(nm,sizeof nm,"rs_term%d",p);T(g,c,nm,24,172);}
 footer2(g,c,"sh_back");pager(g,c,p,6);T(g,c,"rs_map",312,214,2);
}
// ---- 研究室（潜水・店・引き上げ × 2 つずつ）
inline void drawLab(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 using namespace chaos::scr;const Pal&P=pal();int page=std::clamp(u.techPage,0,2);char nm[16];
 drawBg(g,c,BG_GEAR,hex(0x141A36));header(g);T(g,c,"lb_title",8,4);
 for(int i=0;i<3;i++){bool hot=i==page;snprintf(nm,sizeof nm,hot?"lb_tab%dh":"lb_tab%d",i);chipHit(g,c,lTab(i),nm,hot?P.LT:P.CR);}
 {int w=snumI(g,c,"",gm.permanent.parts,312,4,'w',2,false);T(g,c,"g_parts",312-w-4,4,2);}
 for(int j=0;j<2;j++){
  unsigned k=unsigned(page*2+j);const auto&t=chaos::technologies[k];auto b=rRow(j);int y=b.y;
  bool own=gm.hasTech(k),elig=gm.techEligible(k),can=gm.canResearch(k);
  boxHit(g,b,own?P.C1:P.CR,P.K1);snprintf(nm,sizeof nm,own?"lb_n%uh":"lb_n%u",k);T(g,c,nm,14,y+6);snprintf(nm,sizeof nm,"lb_e%u",k);T(g,c,nm,14,y+27);
  if(own){T(g,c,"lb_own",14,y+52);continue;}
  if(!elig){   // 足りない条件: 要る記録の番号・星もの・前の研究
   int x=14+T(g,c,"lb_need",14,y+53)+4;
   if(t.records){x+=T(g,c,"lb_rec",x,y+53)+3;for(int r=0;r<3;r++)if(t.records&(1u<<r)){char d[2]={char('1'+r),0};x+=snum(g,c,d,x,y+52,'r')+2;}x+=4;}
   if(t.star&&!gm.permanent.research)x+=T(g,c,"lb_star",x,y+53)+6;
   if(t.prior&&!(gm.permanent.tech&t.prior))T(g,c,"lb_prior",x,y+53);
  }else cost(g,c,14,y+52,t.coins,t.parts,gm.permanent.coins>=t.coins,gm.permanent.parts>=t.parts);
  button(g,c,rBtn(j),!elig?"b_lock":u.techConfirm==int(k)?"b_confirm":can?"lb_go":"g_short",elig&&can);
 }
 footer2(g,c,"sh_back");T(g,c,"lb_gear",312,214,2);
}
// ---- ウキ（遠隔の調査）: 送り出す・調査中・帰ってきた・強化
inline void drawDroneConfig(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 using namespace chaos::scr;const Pal&P=pal();const auto&cp=gm.permanent;char nm[16];
 drawBg(g,c,BG_CHART,P.K1);header(g);T(g,c,"dr_title",8,4);chipHit(g,c,dHull,"dr_hull",P.CR);
 bool needFish=!u.droneMode&&!(cp.speciesSeen&7);
 if(const char*w=!cp.beacon?"dr_w0":!chaos::validClock(gm.now)?"dr_w1":needFish?"dr_w2":nullptr)T(g,c,w,176,6,1);
 static const char* const L[4]={"dr_lmode","dr_ltime","dr_ldest","dr_lomit"};
 for(int i=0;i<4;i++){
  auto b=dOpt(i);boxHit(g,b,P.CR,P.K1);T(g,c,L[i],b.x+7,b.y+5);v3::diamond(g,b.x+b.w-12,b.y+34,3,P.LT);
  if(i==0)T(g,c,u.droneMode?"dr_m1":"dr_m0",b.x+7,b.y+26);
  else if(i==1){snprintf(nm,sizeof nm,"dr_t%d",std::clamp(u.droneDuration,0,2));T(g,c,nm,b.x+7,b.y+26);}
  else if(i==2){if(u.droneDest)sector(g,c,"dr_sec","dr_ku",u.droneDest,b.x+7,b.y+26,1);else T(g,c,"dr_nodest",b.x+7,b.y+28);}
  else{int k=std::clamp(u.droneExcluded,0,3);snprintf(nm,sizeof nm,"dr_mod%d",k);T(g,c,nm,b.x+7,b.y+26);if(gm.moduleUpgraded(unsigned(k)))T(g,c,"dr_spare",b.x+b.w-7,b.y+5,2);}
 }
 box(g,6,148,206,200,P.P2,P.K1);put(g,c,"ih_uki",24,174);
 if(u.droneDest){
  auto plan=gm.planMission(u.droneMode,u.droneDuration,u.droneExcluded,u.droneDest);
  snprintf(nm,sizeof nm,"bm%d",int(plan.biome%12));T(g,c,nm,42,156);int x=42+T(g,c,"dr_tip",42,178)+4;snprintf(nm,sizeof nm,"dr_md%u",gm.recommendedModuleOmit(plan)&3);T(g,c,nm,x,178);
 }else T(g,c,"dr_nodest",42,167);
 button(g,c,dSend,"dr_send",u.droneDest&&chaos::validClock(gm.now)&&!needFish);footer2(g,c,"sh_back");
}
inline void drawDroneActive(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 const Pal&P=pal();const auto&m=gm.permanent.mission;auto r=chaos::simulate(m,gm.now);int rooms=std::min<int>(r.rooms,8);
 uint32_t remain=chaos::durations[m.duration>2?0:m.duration]-chaos::elapsed(m,gm.now);
 drawBg(g,c,BG_CHART,P.K1);header(g);T(g,c,"dr_out",8,4);
 {int x=312-T(g,c,"dr_ku",312,4,2)-3;x-=snumI(g,c,"",int(m.region),x,5,'w',2,false)+3;T(g,c,"dr_sec",x,4,2);}
 box(g,6,30,314,142,P.CR,P.K0);v3::rect(g,7,31,306,50,P.B2);v3::rect(g,7,81,306,60,hex(0x12264F));v3::rect(g,7,80,306,1,P.B3);
 auto at=[](int i){return std::pair<int,int>(34+i*36,104+(i%2)*14);};
 for(int i=1;i<8;i++){auto a=at(i-1),b=at(i);line(g,a.first,a.second,b.first,b.second,i>rooms?P.H3:P.C1);}
 for(int i=0;i<8;i++){auto a=at(i);v3::diamond(g,a.first,a.second,5,i<rooms?P.C2:P.H3);v3::diamond(g,a.first,a.second,2,i<rooms?P.WH:P.H1);}
 put(g,c,"i_uki2",34+std::min(rooms,7)*36,62+int(u.frame%2));
 box(g,6,148,314,200,P.P2,P.K1);
 {int x=14+T(g,c,"dr_rooms",14,156)+6;char b[8];snprintf(b,sizeof b,"%d/8",rooms);snum(g,c,b,x,160,'g');}
 {int x=306-T(g,c,"dr_s",306,156,2)-3;x-=snumI(g,c,"",int(remain),x,160,'w',2,false)+4;T(g,c,"dr_left",x,160,2);}
 for(int i=0;i<8;i++){v3::rect(g,14+i*37,180,33,10,P.K0);v3::rect(g,15+i*37,181,31,8,i<rooms?P.C1:P.H1);}
 footer2(g,c,"sh_back");
}
inline void drawDroneReward(Surface&g,const Ctx&c,const chaos::Game&gm){
 using namespace chaos::scr;const Pal&P=pal();const auto&r=gm.permanent.pending;char nm[16];
 drawBg(g,c,BG_CHART,P.K1);header(g);T(g,c,"dr_back",8,4);box(g,6,30,314,142,P.CR,P.K1);put(g,c,"i_uki2",40,86);
 T(g,c,"dr_rooms",80,38);{char b[8];snprintf(b,sizeof b,"%u/8",unsigned(r.rooms));snum(g,c,b,304,38,'g',2);}
 T(g,c,"g_parts",80,58);snumI(g,c,"+",r.parts,304,58,'w',2,false);v3::rect(g,80,77,224,1,P.H2);
 for(int i=0;i<3;i++){snprintf(nm,sizeof nm,"if_%s",kindKey(i));put(g,c,nm,112+i*76,100);snumI(g,c,"x",r.fish[i],112+i*76,124,'w',1,false);}
 box(g,6,148,206,200,P.P2,P.K1);
 if(r.obstacle<4){snprintf(nm,sizeof nm,"dr_md%u",unsigned(r.obstacle));int x=14+T(g,c,nm,14,167)+4;T(g,c,"dr_needs",x,167);}else T(g,c,"dr_safe",14,167);
 button(g,c,dSend,"b_claim",true);footer2(g,c,"sh_back");
}
inline void drawDroneUpgrade(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 using namespace chaos::scr;const Pal&P=pal();const auto&cp=gm.permanent;char nm[16];unsigned tab=u.droneTab%5;bool maxed=false,can=false;
 drawBg(g,c,BG_GEAR,hex(0x141A36));header(g);T(g,c,"dr_utitle",8,4);chipHit(g,c,dHull,"dr_nexttab",P.CR);
 {char b[8];snprintf(b,sizeof b,"%u/5",tab+1);snum(g,c,b,260,4,'g',2);}
 box(g,6,30,314,142,P.CR,P.K1);put(g,c,"i_uki2",46,86);
 if(tab==0){
  int lv=cp.droneLevel;{int x=90+T(g,c,"dr_hlv",90,40)+6;char b[8];snprintf(b,sizeof b,"%d/2",lv);snum(g,c,b,x,41,'g');}
  {int x=90+T(g,c,"dr_dur",90,66)+6;snumI(g,c,"",2+lv,x,66,'w',0,false);}
  if(lv<2){int cc=100*(lv+1),pp=3*(lv+1);bool okc=cp.coins>=uint32_t(cc),okp=cp.parts>=pp;cost(g,c,90,92,cc,pp,okc,okp);can=okc&&okp&&cp.beacon;}
  else{T(g,c,"g_mx",90,92);maxed=true;}
  if(!cp.beacon)T(g,c,"dr_w0",90,116);
 }else{
  unsigned k=tab-1;snprintf(nm,sizeof nm,"dr_mod%u",k);int x=90+T(g,c,nm,90,40)+2;T(g,c,"dr_bk",x,40);T(g,c,"dr_bk1",90,64);T(g,c,"dr_bk2",90,80);
  if(gm.moduleUpgraded(k)){T(g,c,"dr_inst",90,104);maxed=true;}
  else{bool okc=cp.coins>=uint32_t(chaos::Game::moduleCoins),okp=cp.parts>=chaos::Game::moduleParts;cost(g,c,90,106,chaos::Game::moduleCoins,chaos::Game::moduleParts,okc,okp);can=okc&&okp&&cp.beacon;}
 }
 box(g,6,148,206,200,P.P2,P.K1);{int x=14+T(g,c,"g_parts",14,157)+4;snumI(g,c,"",cp.parts,x,157,'w',0,false);}snumBig(g,c,"Y",cp.coins,14,178,'g');
 button(g,c,dSend,maxed?"g_mx2":u.droneConfirm?"b_confirm":can?"g_up":"g_short",!maxed&&(can||u.droneConfirm));footer2(g,c,"b_ret");
}
inline void drawDrone(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 if(gm.permanent.rewardReady)drawDroneReward(g,c,gm);else if(gm.permanent.mission.active)drawDroneActive(g,c,gm,u);else if(u.droneUpgrade)drawDroneUpgrade(g,c,gm,u);else drawDroneConfig(g,c,gm,u);
}
// ---- 釣り（F1: 落とす → 引き上げ → 水面で弾く・強化の木）。絵は src/fishing_view.h（CoreS3 と丸い画面で同じ描き方・配置だけ違う）
inline void drawFishing(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){s3::fview::draw(g,c,gm,u.frame,s3::fview::core());}
// ---- 店の名物（マグロ・イカ）
inline void drawSpecialty(Surface&g,const Ctx&c,const chaos::Game&gm){
 using namespace chaos::scr;const Pal&P=pal();char nm[16];drawBg(g,c,BG_SHOP,hex(0x5E3229));
 T(g,c,"sp_title",160,6,1);coinChip(g,c,sCoins,gm.permanent.coins);T(g,c,"sp_sub",160,40,1);
 for(int i=0;i<chaos::SpecialtyCount&&i<2;i++){
  auto b=spRow(i);int y=b.y;int high=gm.permanent.specialtyPremium[i],norm=gm.permanent.specialtyStock[i]-high;bool on=gm.specialtyOn(i);
  boxHit(g,b,P.CR,P.K1);ellipseFill(g,b.x+12,y+36,b.x+68,y+50,P.H1);put(g,c,i==0?"is_maguro":"is_ikasugata",b.x+40,y+30);
  snprintf(nm,sizeof nm,"sp_n%d",i);T(g,c,nm,96,y+6);snumI(g,c,"Y",chaos::specialties[i].price,208,y+6,'g',2,false);
  {int x=96+T(g,c,"sp_norm",96,y+21)+3;x+=snumI(g,c,"x",norm,x,y+21,'w',0,false)+10;x+=T(g,c,"sp_high",x,y+21)+3;snumI(g,c,"x",high,x,y+21,'g',0,false);}
  auto t=spTog(i);boxHit(g,t,on?P.C1:P.H3,P.K1);centerPlate(g,c,t,on?"sp_auto1":"sp_auto0");
  button(g,c,spSell(i),norm+high?"sp_sell":"sp_sell0",norm+high>0);
 }
 footer2(g,c,"sh_back");T(g,c,"sp_fc",312,214,2);
}
// ---- 売上の見込み（いまの在庫で店を開けたら）
inline void drawForecast(Surface&g,const Ctx&c,const chaos::Game&gm){
 using namespace chaos::scr;const Pal&P=pal();char nm[16];auto f=gm.forecast();drawBg(g,c,BG_SHOP,hex(0x5E3229));
 T(g,c,"fc_title",160,6,1);coinChip(g,c,sCoins,gm.permanent.coins);T(g,c,"fc_sub",160,40,1);box(g,12,60,308,150,P.CR,P.K1);
 for(int k=0;k<4;k++){
  int x=24+(k%2)*146,y=68+(k/2)*40;snprintf(nm,sizeof nm,"is_%s",kindKey(k));put(g,c,nm,x+23,y+16);snprintf(nm,sizeof nm,"sd%d",k);T(g,c,nm,x+54,y+2);
  int w=snumI(g,c,"",f.sold[k],x+54,y+19,'w',0,false);T(g,c,"sh_dish",x+54+w+3,y+19);
 }
 box(g,12,156,308,200,P.LT,P.NV,P.G1);T(g,c,"fc_total",26,169);snumBig(g,c,"+Y",f.coins,294,171,'g',2);
 footer2(g,c,"sh_back");T(g,c,"fc_note",160,215,1);T(g,c,"fc_shop",312,214,2);
}
// ---- 結果の段（売上・発見・嵐・救助）。どこでも触ればとばす
// スペシャルダンジョンの報酬（結果の「発見」の画面）。cx: 中心・y0: 上。初踏破は看板の衣装・設計図の欠片・スーツの部品（D7 だけ部品が 2 つで 4 行）、2 回目からは素材とお金、脇の宝箱は素材。札が無いときは何も描かない
inline void dunBlock(Surface&g,const Ctx&c,const chaos::Game&gm,int cx,int y0,int dy){
 const Pal&P=pal();const chaos::DunGrant&dg=gm.dunGrant;char nm[16];
 if(dg.first&&dg.suitPart2>=0)dy-=3;   // 4 行のときは詰める（下の「記録・新種」の行へ重ならない）
 {char tn[8];snprintf(tn,sizeof tn,"dn_t%d",std::clamp(gm.dunGrantId,0,chaos::DunLootCount-1));T(g,c,tn,cx,y0,1);}
 if(dg.first){
  T(g,c,"dn_first",cx,y0+dy,1);int y=y0+dy*2;
  const int ids[4]={dg.costume,dg.blueprint,dg.suitPart,dg.suitPart2};const char ch[4]={'c','b','s','s'};
  for(int i=0;i<4;i++)if(ids[i]>=0){snprintf(nm,sizeof nm,"dn_x%c%d",ch[i],ids[i]);const int w=pw(c,nm);v3::diamond(g,cx-w/2-10,y+6,4,P.LT);T(g,c,nm,cx-w/2,y);y+=dy;}
 }else if(dg.coins){int w=T(g,c,"dn_rep",cx-30,y0+dy,1);(void)w;snumBig(g,c,"+Y",dg.coins,cx+62,y0+dy+1,'g',1);}
 else if(dg.chests)T(g,c,"dn_side",cx,y0+dy,1);
}
inline void drawResultPhase(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 const Pal&P=pal();unsigned f=u.resultMs/200;char nm[16];
 if(u.phase==PH_STORM){
  drawBg(g,c,BG_STORM,P.P0);T(g,c,"rp_storm",160,10,1);
  if(f%4!=3){static const int B[6][2]={{196,30},{182,70},{200,74},{170,128},{184,132},{160,160}};   // 稲妻（4 コマに 1 回消える）
   for(int i=0;i<5;i++){line(g,B[i][0],B[i][1],B[i+1][0],B[i+1][1],P.WH);line(g,B[i][0]+1,B[i][1],B[i+1][0]+1,B[i+1][1],P.P3);}}
  for(int i=0;i<40;i++){int x=int((i*53+f*7)%320),y=30+int((i*37+f*11)%150);line(g,x,y,x-3,y+8,P.H3);}
  T(g,c,"rp_storm2",160,186,1);
 }else if(u.phase==PH_RESCUE){
  int dy=int(f%2);drawBg(g,c,BG_JOURNAL,P.K1);T(g,c,"rp_rescue",160,10,1);put(g,c,"i_uki2",160,70+dy);line(g,160,90+dy,160,112+dy,P.CR);put(g,c,"i_diver",160,132+dy);
  for(int i=0;i<6;i++)v3::diamond(g,120+i*16,170+(i%2)*6,2,P.C2);
  T(g,c,"rp_rescue2",160,186,1);
 }else if(u.phase==PH_DISC){
  drawBg(g,c,BG_NEWFISH,P.P0);T(g,c,"rp_disc",160,10,1);
  if(gm.dunGrantId>=0)dunBlock(g,c,gm,160,34,22);
  else{for(int a=0;a<360;a+=30){float ca=std::cos(a*3.14159265f/180),sa=std::sin(a*3.14159265f/180);int r0=34+int(f%2)*4;line(g,int(160+ca*r0),int(96+sa*r0),int(160+ca*(r0+20)),int(96+sa*(r0+20)),P.C2);}
  v3::diamond(g,160,96,22,P.P2);v3::diamond(g,160,96,14,P.C2);v3::diamond(g,160,96,6,P.WH);}
  int y=150;
  if(gm.newRelics){T(g,c,"rr_relic",160,y,1);y+=18;}
  if(gm.newRecords){T(g,c,"rr_record",160,y,1);y+=18;}
  if(gm.newSpecies){int n=int(chaos::bitCount(gm.newSpecies));char b[8];snprintf(b,sizeof b,"%d",n);int w1=pw(c,"rr_fish"),wn=numW(b),w2=pw(c,"rr_kinds");int x=160-(w1+4+wn+3+w2)/2;T(g,c,"rr_fish",x,y);snum(g,c,b,x+w1+4,y,'g');T(g,c,"rr_kinds",x+w1+4+wn+3,y);}
 }else{   // 売上: 売れた皿が 1 コマに 1 皿ずつ並ぶ
  drawBg(g,c,BG_SHOP,hex(0x5E3229));T(g,c,"rp_sales",160,6,1);
  if(gm.lastCatch){T(g,c,"rr_cnt",26,38);hikiBig(g,c,gm.lastCatch,294,30);}   // 持ち帰った匹数を大きく
  int total=0;for(int k=0;k<4;k++)total+=gm.sold[k];int served=std::min<int>(int(f)+1,std::min(total,15));int i=0;
  for(int k=0;k<4;k++)for(int n=0;n<gm.sold[k]&&i<served;n++,i++){int x=44+(i%5)*58,y=70+(i/5)*42;ellipseFill(g,x-28,y+6,x+28,y+18,P.H1);snprintf(nm,sizeof nm,"is_%s",kindKey(k));put(g,c,nm,x,y);}
  if(!total)T(g,c,"sh_empty",160,100,1);
 }
 box(g,96,209,224,231,P.LT,P.K1);T(g,c,"t_skip",160,213,1);
}
// ---- 売上のまとめ（嵐・救助・記録や遺物を持ち帰った潜水の後）。どこでも触れば港へ
inline void drawSummary(Surface&g,const Ctx&c,const chaos::Game&gm){
 const Pal&P=pal();char nm[16];bool lost=gm.outcome==chaos::End::Lost,storm=gm.outcome==chaos::End::Storm;
 if(storm)drawBg(g,c,BG_STORM,P.P0);else if(lost)drawBg(g,c,BG_JOURNAL,P.K1);else drawBg(g,c,BG_SHOP,hex(0x5E3229));
 box(g,14,8,306,232,P.G1,P.K1);v3::rect(g,18,12,284,1,P.G1);v3::rect(g,18,227,284,1,P.G1);T(g,c,storm?"rp_storm":lost?"rr_t2":"rr_t0",160,16,1);
 for(int k=0;k<4;k++){int x=26+(k%2)*138,y=36+(k/2)*26;snprintf(nm,sizeof nm,"is_%s",kindKey(k));put(g,c,nm,x+23,y+13);snprintf(nm,sizeof nm,"rk%d",k);T(g,c,nm,x+54,y+6);snumI(g,c,"x",gm.sold[k],x+128,y+6,'w',2,false);}
 if(!lost&&gm.lastCatch){T(g,c,"rr_cnt",26,92);hikiBig(g,c,gm.lastCatch,294,90);}   // 持ち帰った匹数（群れ倍率の効きが見える）
 if(!lost){int x=26+T(g,c,"rr_sp0",26,118)+4;snumI(g,c,"x",gm.specialtySold[0],x,118,'w',0,false);x=164+T(g,c,"rr_sp1",164,118)+4;snumI(g,c,"x",gm.specialtySold[1],x,118,'w',0,false);}
 v3::rect(g,26,134,268,1,P.G1);T(g,c,"rr_total",26,138);snumBig(g,c,"+Y",gm.lastValue,294,140,'g',2);
 if(gm.newRelics)T(g,c,"rr_relic",26,160);
 else if(gm.newRecords)T(g,c,"rr_record",26,160);
 else if(gm.newSpecies){int x=26+T(g,c,"rr_fish",26,160)+4;x+=snumI(g,c,"",int(chaos::bitCount(gm.newSpecies)),x,160,'g',0,false)+3;T(g,c,"rr_kinds",x,160);}
 else if(gm.analyzed)T(g,c,"rr_star",26,160);
 else if(gm.requestDone){int x=26+T(g,c,"rr_req",26,160)+6;snumBig(g,c,"+Y",gm.requestRewardNow(),x,160,'g');}
 {int x=26+T(g,c,"rr_beacon",26,177)+6;if(gm.permanent.beacon)sector(g,c,"rr_sec","rr_ku",gm.permanent.beacon,x,177,0);else T(g,c,"rr_none",x,177);}
 if(gm.coastalParts){int x=26+T(g,c,"rr_coast",26,192)+6;x+=T(g,c,"rr_part",x,192)+3;snum(g,c,"+1",x,192,'w');}
 else if(!lost&&gm.recoveredCount){int x=26+T(g,c,"rr_salv",26,191)+6;x+=T(g,c,"rr_part",x,191)+3;x+=snumI(g,c,"+",gm.facilityParts,x,191,'w',0,false)+8;snumI(g,c,"+Y",gm.facilityCoins,x,191,'g');}
 T(g,c,"t_harbor",160,208,1);
}
// ---- 遊び方の案内（7 ページ）と保存失敗。見本は cores3_28・29（tools/make_screens2.py）。文は tools/screens2_defs.py の GUIDE
inline const char* guideIcon(int p){static const char* const I[]={"ih_diver","ih_diver","is_aji","i_buoy","if_star1","i_uki2","if_aji"};return I[std::clamp(p,0,6)];}
inline void drawGuide(Surface&g,const Ctx&c,const Ui2&u){
 using namespace chaos::scr;const Pal&P=pal();int p=std::clamp(u.guidePage,0,6);char nm[16],b[8];
 drawBg(g,c,BG_CHART,P.K1);header(g);snprintf(nm,sizeof nm,"gd_t%d",p);T(g,c,nm,8,4);snprintf(b,sizeof b,"%d/7",p+1);snum(g,c,b,312,4,'g',2);
 box(g,6,30,314,150,P.CR,P.K1);
 for(int j=0;j<4;j++){snprintf(nm,sizeof nm,"gd_l%d_%d",p,j);T(g,c,nm,16,40+j*24);}
 put(g,c,guideIcon(p),276,70);
 v3::rect(g,16,134,288,8,P.K0);v3::rect(g,17,135,286,6,P.H1);v3::rect(g,17,135,286*(p+1)/7,6,p==6?P.LT:P.C1);
 if(p)button(g,c,gdPrev,"gd_prev",false);
 button(g,c,gdSkip,"gd_skip",false);button(g,c,gdNext,p==6?"gd_play":"gd_next",true);
}
inline void drawSaveFail(Surface&g,const Ctx&c,const Ui2&u){
 using namespace chaos::scr;const Pal&P=pal();drawBg(g,c,BG_JOURNAL,P.K1);
 box(g,20,24,300,140,P.WA,P.K1);T(g,c,u.saveBlocked?"sf_t0":"sf_t1",160,36,1);v3::rect(g,40,60,240,1,P.H2);
 if(u.saveBlocked){T(g,c,"sf_a0",160,70,1);T(g,c,"sf_a1",160,92,1);button(g,c,sfRetry,"sf_retry",true);button(g,c,sfExit,"sf_exit",false);}
 else{T(g,c,"sf_b0",160,70,1);button(g,c,sfSave,"sf_save",true);}
}
// 海のリセットで得る星の記憶（いまの稼ぎから。この潜水の売上を足す前なので、実際はこれ以上）。cx=中心・y=上端
inline void memoryLine(Surface&g,const Ctx&c,const chaos::Game&gm,int cx,int y){
 const Pal&P=pal();const uint32_t n=gm.predictMemory();char t[16];snprintf(t,sizeof t,"+%u",n);const int w1=pw(c,"mm_get"),w=w1+8+9+numW(t)+4+pw(c,"mm_now");const int x0=cx-w/2;
 box(g,x0-8,y-3,x0+w+8,y+19,P.P3,P.K1);int x=x0;x+=T(g,c,"mm_get",x,y+1)+8;v3::diamond(g,x+3,y+7,4,P.C2);x+=9;snum(g,c,t,x,y+2,'g');x+=numW(t)+4;T(g,c,"mm_now",x,y+3);
}
// ---- 嵐の確認（7 日目の最後の潜水）
inline void drawStormConfirm(Surface&g,const Ctx&c,const chaos::Game&gm){
 using namespace chaos::scr;const Pal&P=pal();drawBg(g,c,BG_STORM,P.P0);
 box(g,20,24,300,140,P.WA,P.K1);T(g,c,"st_title",160,36,1);v3::rect(g,40,60,240,1,P.H2);T(g,c,"st_l0",160,70,1);T(g,c,"st_l1",160,92,1);T(g,c,"st_l2",160,114,1);
 button(g,c,stGo,"st_go",true);button(g,c,stNo,"st_no",false);
 memoryLine(g,c,gm,160,208);
}
}
#include "skilltree_view.h"
namespace s3 {
// ---- スキルツリー（地図・選んだマスの札・覚える。決まりは skilltree.hpp・見せ方は skilltree_view.h）
inline void drawSkills(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 drawBg(g,c,BG_GEAR,hex(0x141A36));sv::treeBody(g,c,gm,u.treeX,u.treeY,u.treeAll,u.treeSel,u.treeMs,u.treeBuyMs,false);
}
}
