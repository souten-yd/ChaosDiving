// 潜水以外の画面の絵・丸い画面（StopWatch 466x466）。見本は docs/redesign/v3/screens_round（作り方 tools/make_screens_round.py）。
// 基準は design の stopwatch_01_harbor・03_result: 円の内側（半径 217）に収める・縦長で中央寄せ・押す場所は 48px 以上。
// 札・小さな絵・下地は CoreS3 と同じ物（spr_scr.cds・scr_*.cdl）を 1 倍のまま使う（丸い画面のために素材は増やさない）。
// 下地 320x240 は置いた所から外へ端の色を伸ばす。道具（T・put・snum・box）と決まりの読み方は src/screens_v3.h・screens2_v3.h のもの。
// 触る場所は include/chaos/screen_hits_round.hpp（chaos::scrr）。名前は CoreS3 の表と同じで、main.cpp の触りは 1 つの本体が両方の表を使う。
// Arduino・M5 に依存せず、firmware（screens_fw.h）と host の PNG 書き出し（test/render_screens.cpp）で同じコードが動く。
#pragma once
#include "screens2_v3.h"
#include "chaos/screen_hits_round.hpp"
namespace s3r {
using namespace engine;using namespace s3;using chaos::HitBox;
using s3::pal;using s3::button;using s3::box;using s3::line;using s3::put;using s3::chip;using s3::cost;   // main.cpp の同じ名前（pal・button など）より先に見つける
constexpr int RC=chaos::scrr::kCenter;
// 下地を (ox,oy) へ。外へは伸ばすが、端の 1 列をそのまま伸ばすと筋になる（12/11 見直し）ので、
// 横: 端の 16 列×前後 3 行の平均（帯の色）へ 8px で移し、外へ行くほど K0 へ寄せる（最大 80/256）。
// 上: 置いた絵の一番上の行を写し、top>=0 なら上へ行くほど top の色へ寄せる（最大 192/256。単色の空にしない）。
// below>=0 なら下は単色（点や岩の列を伸ばさない）。色の計算は 8bit に戻した整数だけ（tools/make_screens_round.py の bgR と同じ式）
struct C3{int r,g,b;};
inline C3 un5(uint16_t v,bool sw){if(sw)v=swap16(v);int r=v>>11,gg=(v>>5)&63,b=v&31;return {r<<3|r>>2,gg<<2|gg>>4,b<<3|b>>2};}
inline uint16_t pk5(C3 c,bool sw){uint16_t v=uint16_t((c.r>>3)<<11|(c.g>>2)<<5|(c.b>>3));return sw?swap16(v):v;}
inline C3 mix3(C3 a,C3 b,int t){return {(a.r*(256-t)+b.r*t)>>8,(a.g*(256-t)+b.g*t)>>8,(a.b*(256-t)+b.b*t)>>8};}
inline void bgR(Surface&g,const Ctx&c,int id,int ox,int oy,uint16_t fallback,int below=-1,int top=-1){
 if(drawFxBg(g,c,id,true))return;   // 動く下地（scenefx。外への伸ばしも中で）
 const LayerView*L=c.bg?c.bg(id,c.user):nullptr;
 if(!(L&&L->w==320&&L->h==240&&!L->tiles)){fillRect(g,g.bounds(),fallback);return;}
 Src s;s.px=L->px;s.alpha=L->alpha;s.stride=L->w;s.key=L->key;s.opaque=true;blitRegion(g,s,0,0,320,240,ox,oy);
 const int y0=std::max(0,oy),y1=std::min(g.h,oy+240);const bool sw=g.swapped;const C3 dk=un5(hex(0x050A1A),false);
 if(ox>0&&ox+320<=g.w)for(int y=y0;y<y1;y++){uint16_t*r=g.row(y);
  for(int side=0;side<2;side++){
   const int ex=side?ox+319:ox,bx=side?ox+304:ox,w=side?g.w-(ox+320):ox;if(w<=0)continue;
   long sr=0,sg=0,sb=0;int n=0;
   for(int yy=std::max(y0,y-3);yy<=std::min(y1-1,y+3);yy++){const uint16_t*q=g.row(yy);for(int x=bx;x<bx+16;x++){C3 p=un5(q[x],sw);sr+=p.r;sg+=p.g;sb+=p.b;n++;}}
   const C3 band{int(sr/n),int(sg/n),int(sb/n)},edge=un5(r[ex],sw);
   for(int d=1;d<=w;d++)r[side?ex+d:ex-d]=pk5(mix3(mix3(edge,band,std::min(d,8)*32),dk,d*80/w),sw);
  }}
 for(int y=0;y<y0;y++){uint16_t*r=g.row(y);const uint16_t*sr0=g.row(y0);
  if(top<0){std::copy_n(sr0,g.w,r);continue;}
  const C3 z=un5(uint16_t(top),false);const int t=(y0-y)*192/y0;for(int x=0;x<g.w;x++)r[x]=pk5(mix3(un5(sr0[x],sw),z,t),sw);}
 for(int y=y1;y<g.h;y++)std::copy_n(g.row(y1-1),g.w,g.row(y));
 if(below>=0&&y1<g.h)fillRect(g,{0,y1,g.w,g.h-y1},uint16_t(below));
}
// 暗い下地（海図・図鑑・工房・新しい魚）はコードで描く。CoreS3 の下地（scr_chart・journal・gear・newfish の 4 枚＝約 0.6MB）を丸い画面では取らない
// （Wi-Fi で取る量と、素材の置き場 6MB の余りを減らさないため）。色と段の付け方は tools/make_screen_assets.py の dither_bgs と同じ考え（Bayer 4x4 の段）。整数だけで決めるので見本（Python）と同じ絵になる
enum Soft{F_CHART,F_JOURNAL,F_GEAR,F_NEWFISH};
inline void softBg(Surface&g,int kind){
 static const uint8_t B[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
 const uint16_t K0=hex(0x050A1A),K1=hex(0x0B1732),B1=hex(0x12264F),B2=hex(0x17407A),H0=hex(0x141A36),H1=hex(0x232C55),P0=hex(0x241A4A),P1=hex(0x4A349A);
 const uint16_t ramps[4][4]={{K0,K1,B1,B1},{K0,K1,B1,B2},{K0,H0,H1,H1},{K0,P0,P1,P1}};const int segs[4]={2,3,2,2};
 const uint16_t*R=ramps[kind&3];const int top=segs[kind&3]*16;
 for(int y=0;y<g.h;y++){uint16_t*r=g.row(y);
  for(int x=0;x<g.w;x++){
   int L;
   if(kind==F_CHART)L=11;
   else if(kind==F_JOURNAL)L=24-y*48/820;
   else if(kind==F_GEAR)L=(176-y*320/970+((x/40+y/40)%2)*26)/10;
   else{int dx=x-233,dy=y-200;int d=int(std::sqrt(float(dx*dx+dy*dy)));L=(285-2*d)*16/190;}
   L=std::clamp(L,0,top);int i=std::min(top/16-1,L/16),t=L-i*16;uint16_t c=B[y&3][x&3]<t?R[i+1]:R[i];r[x]=g.swapped?swap16(c):c;
  }}
}
// 札と数字を横に並べて中央へ（y は札の上端。数字は dy でずらす）
struct Part{char t;const char*s;char col;int dy;};   // t: 'p' 札・'n' 数字・'g' すきま（s=nullptr・dy=幅）
inline Part pp(const char*n,int dy=0){return {'p',n,0,dy};}
inline Part pn(const char*s,char col='w',int dy=0){return {'n',s,col,dy};}
inline Part pg(int w){return {'g',nullptr,0,w};}
template<size_t N> inline void rowC(Surface&g,const Ctx&c,int y,const Part(&p)[N],int cx=RC){
 int w=0;for(auto&q:p)w+=q.t=='p'?pw(c,q.s):q.t=='n'?numW(q.s):q.dy;int x=cx-w/2;
 for(auto&q:p){if(q.t=='p')x+=T(g,c,q.s,x,y+q.dy);else if(q.t=='n')x+=snum(g,c,q.s,x,y+q.dy,q.col);else x+=q.dy;}
}
inline void btn(Surface&g,const Ctx&c,const HitBox&b,const char*n,bool hot=false){button(g,c,b,n,hot);}
inline void arrows(Surface&g,const Ctx&c){using namespace chaos::scrr;btn(g,c,jPrev,"j_prev");btn(g,c,jNext,"j_next");}
inline void pagerR(Surface&g,const Ctx&c,const char*s,int y){const Part p[]={pp("j_prev"),pg(6),pn(s,'g'),pg(6),pp("j_next")};rowC(g,c,y,p);}
inline void backBtn(Surface&g,const Ctx&c,const char*n="sh_back"){btn(g,c,chaos::scrr::kBack,n);}
inline void footBtn(Surface&g,const Ctx&c,const char*n,bool hot=false){btn(g,c,chaos::scrr::kFootR,n,hot);}
// ---- 題
inline void drawTitle(Surface&g,const Ctx&c,const chaos::Game&gm){
 const Pal&P=pal();bgR(g,c,BG_TITLE,73,96,P.K0,P.K0,hex(0x241A4A));
 T(g,c,"tl_sub",RC,60,1);T(g,c,"tl_main",RC,278,1);box(g,169,318,297,366,P.LT,P.K1);T(g,c,"tl_tap",RC,335,1);
 T(g,c,"tl_ver",190,392);int w=T(g,c,"tl_day",276,392,2);snumI(g,c,"",gm.permanent.day,276-w-3,392,'w',2,false);
}
// ---- 港（見本 stopwatch_01_harbor。工房・図鑑・音・出るは絵の左右の端）
inline void drawHarbor(Surface&g,const Ctx&c,const chaos::Game&gm,const UiState&u){
 using namespace chaos::scrr;const Pal&P=pal();bgR(g,c,BG_HARBOR,73,120,P.K1,-1,hex(0x3E8FD0));s3::harborSub(g,gm,73+62,120+174);
 coinChip(g,c,hCoins,gm.permanent.coins,u.pulseMs);levelChip(g,c,{hSkill.x,hSkill.y,hSkill.w,18},gm);chipHit(g,c,hTide,tidePlate(gm,0),P.CR);v3::diamond(g,hTide.x+10,hTide.y+9,5,tideColor(gm));
 if(u.gain>0){box(g,hGain.x,hGain.y,hGain.x+hGain.w,hGain.y+18,P.G1,P.K1);snumBig(g,c,"+Y",u.gain,hGain.x+hGain.w/2,hGain.y+3,'g',1);}
 btn(g,c,hGear,"h_gear");btn(g,c,hBook,"h_book");btn(g,c,hSound,!u.soundOK&&u.sound?"h_sndx":u.sound==0?"h_snd0":u.sound==1?"h_snd1":"h_snd2");btn(g,c,hExit,"h_exit");
 menuButton(g,c,hShop,"h_shop","ih_sushi",false,anyStock(gm));menuButton(g,c,hDive,"h_dive","ih_diver",true,false);
 menuButton(g,c,hFish,"h_fish","ih_aji",false,false);menuButton(g,c,hUki,"h_uki","ih_uki",false,gm.permanent.rewardReady);
 s3::dunChip(g,c,gm,RC-39,128);fishLeftTag(g,c,hFish,gm.fishSeaLeft());awayTag(g,c,hFish,gm.permanent.fishAwayFish);if(u.gain<=0)matChipAt(g,c,144,84,gm.permanent.mats,0);
 if(gm.permanent.mission.active){auto r=chaos::simulate(gm.permanent.mission,gm.now);char b[16];snprintf(b,sizeof b,"%u/8",unsigned(r.rooms));snum(g,c,b,hUki.x+hUki.w/2,hUki.y+hUki.h-6,'g',1);}
}
// ---- 店
inline void shopHead(Surface&g,const Ctx&c,const char*title,const char*sub){bgR(g,c,BG_SHOP,73,22,hex(0x5E3229));T(g,c,title,RC,28,1);if(sub)T(g,c,sub,RC,80,1);}
inline void drawShop(Surface&g,const Ctx&c,const chaos::Game&gm,int arm=-1){
 using namespace chaos::scrr;const Pal&P=pal();shopHead(g,c,"sh_title","sh_tonight");coinChip(g,c,sCoins,gm.permanent.coins);
 {boxHit(g,sRep,P.CR,P.K1);T(g,c,"sh_rep",sRep.x+6,sRep.y+3);int stars=(gm.permanent.reputation+9)/10;for(int i=0;i<3;i++)v3::diamond(g,sRep.x+40+i*9,sRep.y+9,3,i<stars?P.LT:P.H3);}
 Dishes d=dishes(gm);
 for(int i=0;i<d.n;i++){
  int k=d.k[i];bool hot=gm.permanent.signature==k,ask=arm==k&&canExclude(gm);auto b=sCard(i);int x=b.x,y=b.y;char nm[16];
  boxHit(g,b,ask?P.WA:hot?P.LT:P.CR,P.K1,ask?P.WA:hot?P.G1:-1);ellipseFill(g,x+18,y+34,x+74,y+48,P.H1);
  snprintf(nm,sizeof nm,"is_%s",kindKey(k));put(g,c,nm,x+46,y+28);snprintf(nm,sizeof nm,hot?"sd%dh":"sd%d",k);T(g,c,nm,x+46,y+52,1);
  snumI(g,c,"Y",chaos::price(k),x+8,y+69,'g');snumI(g,c,"x",gm.permanent.stock[k],x+84,y+69,'w',2);
  if(ask)T(g,c,"sh_off",x+46,y+2,1);else if(hot)T(g,c,"sh_sign",x+46,y+2,1);
 }
 boxHit(g,sRequest,P.P2,P.K1);v3::diamond(g,99,219,7,P.P2);v3::diamond(g,99,219,3,P.C2);
 {int w=T(g,c,"sh_req",113,201);char nm[16];snprintf(nm,sizeof nm,"sd%d",std::min<int>(gm.permanent.request,3));T(g,c,nm,113+w+4,201);
  int w2=T(g,c,"sh_rew",113,221);snumBig(g,c,"Y",gm.requestRewardNow(),113+w2+4,221,'g');}
 btn(g,c,sOpen,"sh_open",true);T(g,c,arm>=0&&canExclude(gm)?"sh_hint2":canExclude(gm)?"sh_hint3":"sh_hint",RC,312,1);
 {int total=0;for(int i=0;i<d.n;i++)total+=gm.permanent.stock[d.k[i]];char b[12];snprintf(b,sizeof b,"%d",total);const Part p[]={pp("sh_stock"),pg(4),pn(b),pg(4),pp("sh_dish")};rowC(g,c,332,p);}
 backBtn(g,c);footBtn(g,c,"sh_spec");
}
// ---- 工房・装備（潜水の装備 9 種を 2 ページに。順は rig.hpp の rigAt）。3 ページ目から先（艇体・艇の部品・スーツ・衣装）は drawWorkshopSub
inline void gearPagerR(Surface&g,const Ctx&c,int page){char b[16];snprintf(b,sizeof b,"%d/%d",page+1,chaos::WsPages);const Part p[]={pp("j_prev"),pg(6),pn(b,'g'),pg(6),pp("j_next")};rowC(g,c,340,p,331);}
inline void drawWorkshopSub(Surface&g,const Ctx&c,const chaos::Game&gm,const UiState&u){
 using namespace chaos::scrr;using namespace chaos;const Pal&P=pal();softBg(g,F_GEAR);
 const int page=u.gearPage,n=wsRowCount(page),sel=std::clamp(u.gearSel,0,n-1);
 T(g,c,wsTitlePlate(page),RC,22,1);
 const WsRow rs=wsRow(gm,page,sel);char nm[16],ef[16];
 // 上: 選んだ行の絵（左）と、要る物（右）
 if(page==2||page==3){const int h=page==2?rs.id:gm.outfit().hull;drawHull(g,h,148,58,1,page==2&&rs.st==WsState::Unknown);}
 else put(g,c,page==5&&rs.id==0?"i_diver_c0":"i_diver",148,56);
 if(rs.showNeed)needChip(g,c,196,48,rs.need,gm);
 else{char b[12];snprintf(b,sizeof b,"%u",unsigned(gm.permanent.parts));const Part p[]={pp("g_parts"),pg(4),pn(b)};rowC(g,c,52,p,300);}
 for(int i=0;i<n;i++){
  const auto b=gRow6(i);const WsRow r=wsRow(gm,page,i);const bool hot=i==sel;const bool unk=r.st==WsState::Unknown;
  boxHit(g,b,hot?P.LT:unk?P.H2:P.CR,hot?P.NV:P.K1);
  T(g,c,wsName(page,r,hot,nm,sizeof nm),b.x+8,b.y+3);T(g,c,wsEff(page,r,ef,sizeof ef),b.x+8,b.y+21);
  if((page==3||page==4)&&r.mx>0&&r.st!=WsState::NoSlot)for(int j=0;j<r.mx;j++){v3::rect(g,b.x+98+j*12,b.y+6,9,7,j<r.lv?P.C1:P.H1);outline(g,b.x+98+j*12,b.y+6,9,7,P.K0);}
  const int rx=b.x+b.w-8;
  switch(r.st){
   case WsState::Ready:case WsState::Short:{const uint64_t cc=gm.needCoinsNow(r.need);snumBig(g,c,"Y",cc,rx,b.y+8,gm.permanent.coins>=cc?'g':'r',2);break;}
   case WsState::Own:T(g,c,page==5?"ws_has":"ws_own",rx,b.y+11,2);break;
   case WsState::Ride:T(g,c,"ws_ride",rx,b.y+11,2);break;
   case WsState::Worn:T(g,c,"ws_worn",rx,b.y+11,2);break;
   case WsState::Maxed:T(g,c,"g_mx",rx,b.y+11,2);break;
   default:break;
  }
 }
 btn(g,c,gUp,wsButton(page,rs),wsCan(rs));gearPagerR(g,c,page);
 arrows(g,c);backBtn(g,c);footBtn(g,c,"g_lab");
}
inline void drawGear(Surface&g,const Ctx&c,const chaos::Game&gm,const UiState&u){
 using namespace chaos::scrr;const Pal&P=pal();
 if(u.gearPage>=2){s3r::drawWorkshopSub(g,c,gm,u);return;}
 softBg(g,F_GEAR);T(g,c,"g_title",RC,24,1);
 {char b[12];snprintf(b,sizeof b,"%u",unsigned(gm.permanent.parts));const Part p[]={pp("g_parts"),pg(4),pn(b)};rowC(g,c,44,p);}
 const int page=u.gearPage;
 for(int slot=0;slot<5;slot++){
  const int k=dive3::rigAt(page,slot);if(k<0)continue;
  auto b=gRow(slot);int x=b.x,y=b.y+7;bool hot=k==u.gearSel;int lv=gm.permanent.rig[size_t(k)],mx=dive3::rigMax(k);char nm[16];
  boxHit(g,b,hot?P.LT:P.CR,hot?P.NV:P.K1);snprintf(nm,sizeof nm,hot?"gn%dh":"gn%d",k);T(g,c,nm,x+8,y+2);
  for(int j=0;j<mx;j++){v3::rect(g,x+90+j*12,y+5,9,7,j<lv?P.C1:P.H1);outline(g,x+90+j*12,y+5,9,7,P.K0);}
  snprintf(nm,sizeof nm,"ge%d",k);T(g,c,nm,x+8,y+18);
  if(lv>=mx)T(g,c,"g_mx",x+288,y+10,2);
  else{const uint64_t cc=gm.rigCoinsNow(k,lv);const int pt=dive3::rigParts(k,lv);
   snumBig(g,c,"Y",cc,x+258,y+10,gm.permanent.coins>=cc?'g':'r',2);v3::diamond(g,x+266,y+17,4,P.C2);snumI(g,c,"",pt,x+288,y+10,gm.permanent.parts>=pt?'w':'r',2,false);}
 }
 {int sel=std::clamp(u.gearSel,0,dive3::R_COUNT-1);int lv=gm.permanent.rig[size_t(sel)];bool maxed=lv>=dive3::rigMax(sel);
  bool can=!maxed&&gm.permanent.coins>=gm.rigCoinsNow(sel,lv)&&gm.permanent.parts>=dive3::rigParts(sel,lv);
  btn(g,c,gUp,maxed?"g_mx2":can?"g_up":"g_short",can);}
 {const auto fx=gm.diveEffects();char a[8],l[8],k[8];snprintf(a,sizeof a,"%d",int(fx.airMax+.5f));snprintf(l,sizeof l,"%d",int(fx.lightR+.5f));snprintf(k,sizeof k,"%d",fx.cap+2);
  const Part p[]={pp("g_air"),pg(4),pn(a),pg(12),pp("g_lr"),pg(4),pn(l),pg(12),pp("g_cap"),pg(4),pn(k),pg(4),pp("g_slot")};rowC(g,c,62,p);}
 gearPagerR(g,c,page);arrows(g,c);backBtn(g,c);footBtn(g,c,"g_lab");
}
// ---- 海図（12 区の海。◀▶ で区を切り替え。訪れた区の縮図・灯した星灯標・見つけた星）
inline void drawChart(Surface&g,const Ctx&c,const chaos::Game&gm,const UiState&u=UiState()){
 using namespace chaos::scrr;using namespace chaos;const Pal&P=pal();softBg(g,F_CHART);
 const int zone=int(chartClamp(gm,u.chartIdx));char nm[16];const bool seenZ=(gm.permanent.seaVisited>>zone)&1u;
 T(g,c,"c_title",RC,18,1);
 {char b[12];snprintf(b,sizeof b,"%d",zone+1);const Part p[]={pn(b),pg(3),pp("z_kuno")};rowC(g,c,38,p);}
 snprintf(nm,sizeof nm,"z_l%d",chartLayerPlate(zone));chip(g,c,204,58,58,nm,P.C1);
 box(g,80,84,386,210,P.CR,P.K0);const int CW=7,CH=3,OX=95,OY=88;   // 縮図は 280×84。丸い画面の弦の中に収める
 const bool real=drawZoneMini(g,P,gm,zone,OX,OY,CW,CH);if(!real)T(g,c,"z_unv",RC,130,1);
 for(int i=0;i<SeaZones;i++){const int x=98+i*23;const bool vis=(gm.permanent.seaVisited>>i)&1u;
  v3::rect(g,x,184,19,5,i==zone?P.LT:vis?P.CR:P.H2);
  if(s3::sonarEntrance(gm,i))v3::diamond(g,x+9,195,3,P.WA);   // ソナーが見つけたダンジョンの入口
  if(chaos::lampLit(gm.permanent,i))v3::diamond(g,x+9,181,2,P.LT);
  if(i==chaos::startZone(gm.permanent))v3::rect(g,x,189,19,1,P.C2);}
 {char bn[12];const int w=T(g,c,chartBioPlate(gm,zone,bn,sizeof bn),RC,215,1);if(s3::sonarEntrance(gm,zone))T(g,c,"z_sonar",RC+w/2+8,215);}
 box(g,79,234,279,290,P.CR,P.K1);
 {int x=87;x+=T(g,c,"c_seen",x,238)+4;char b[16];snprintf(b,sizeof b,"%d/%d",chaos::bitCount(gm.permanent.speciesSeen&chaos::DiveSpeciesMask),chaos::DiveSpeciesCount);x+=snum(g,c,b,x,238,'w')+4;T(g,c,"c_species",x,238);}
 {int x=87;x+=T(g,c,"z_lamp",x,254)+4;char b[16];snprintf(b,sizeof b,"%d/3",chaos::bitCount(gm.permanent.seaLamps));x+=snum(g,c,b,x,254,'g')+10;
  x+=T(g,c,"z_star",x,254)+4;snprintf(b,sizeof b,"%d/%d",chaos::bitCount(gm.permanent.seaStars),SeaZones);snum(g,c,b,x,254,'c');}
 if(chaos::lampIndexOf(zone)>=0&&seenZ&&!chaos::lampLit(gm.permanent,zone)&&!chaos::dropOkNow(gm.permanent,zone))T(g,c,"z_nolamp",87,271);
 else if(zone>0&&!chaos::lampLit(gm.permanent,zone)&&chaos::dropOkNow(gm.permanent,zone))T(g,c,"z_sub",87,271);   // 潜水艇が下ろす区
 else T(g,c,tidePlate(gm,2),87,271);
 const bool ok=chaos::validStart(gm.permanent,zone);
 if(ok){boxHit(g,cGo,P.LT,P.NV,P.G1);T(g,c,"c_from",336,244,1);T(g,c,"c_dive",336,264,1);}
 else{box(g,cGo.x,cGo.y,cGo.x+cGo.w,cGo.y+cGo.h,P.H2,P.K1);T(g,c,"z_nogo",336,254,1);}
 {char b[24];snprintf(b,sizeof b,"%d/%d",zone+1,SeaZones);pagerR(g,c,b,302);}
 arrows(g,c);backBtn(g,c);
}
// ---- 図鑑
inline int journalPages(){return (chaos::SpeciesCount+chaos::scrr::kJournalPerPage-1)/chaos::scrr::kJournalPerPage;}
inline void drawJournal(Surface&g,const Ctx&c,const chaos::Game&gm,const UiState&u){
 using namespace chaos::scrr;const Pal&P=pal();softBg(g,F_JOURNAL);T(g,c,"j_title",RC,22,1);
 {char b[16];snprintf(b,sizeof b,"%d/%d",chaos::bitCount(gm.permanent.speciesSeen&chaos::SpeciesMask),chaos::SpeciesCount);const Part p[]={pn(b,'g'),pg(3),pp("j_species")};rowC(g,c,46,p);}
 int sel=selectedSpecies(gm,u),first=u.jPage*kJournalPerPage;
 for(int i=0;i<kJournalPerPage;i++){
  int id=first+i;if(id>=chaos::SpeciesCount)break;auto b=jCard(i);bool known=seen(gm,id),hot=id==sel;int kind=chaos::species[id].kind;
  boxHit(g,b,hot?P.LT:known?P.CR:P.H2,hot?P.NV:P.K1);
  char ic[16];snprintf(ic,sizeof ic,"%s_%s",known?"if":"ig",kindKey(kind));put(g,c,ic,b.x+37,b.y+24);
  char nm[16];snprintf(nm,sizeof nm,"sn%02d",id);if(known)T(g,c,nm,b.x+37,b.y+41,1);else T(g,c,"j_unk",b.x+37,b.y+41,1);
 }
 box(g,79,216,387,264,P.P2,P.K1);
 if(sel<chaos::SpeciesCount&&seen(gm,sel)){
  int kind=chaos::species[sel].kind;char nm[16];put(g,c,kind==3?"if_star1":(snprintf(nm,sizeof nm,"if_%s",kindKey(kind)),nm),113,240);
  snprintf(nm,sizeof nm,"sn%02d",sel);T(g,c,nm,149,219);snprintf(nm,sizeof nm,"jk%d",kind);{int wk=T(g,c,nm,149,234);journalBiomes(g,c,sel,149+wk+8,234,372);}
  snprintf(nm,sizeof nm,"jz%d",std::clamp(int(chaos::species[sel].size)-1,0,2));int w=T(g,c,nm,149,247);
  if(sel<chaos::DiveSpeciesCount){snprintf(nm,sizeof nm,"jw%d",int(chaos::swimStyle(unsigned(sel))));T(g,c,nm,149+w+8,247);}
 }else T(g,c,"j_none",149,234);
 btn(g,c,jMap,"j_map");btn(g,c,jRec,"j_rec");btn(g,c,jHelp,"j_help");
 {char b[24];snprintf(b,sizeof b,"%d/%d",u.jPage+1,s3r::journalPages());pagerR(g,c,b,334);}
 arrows(g,c);backBtn(g,c);footBtn(g,c,"j_goal");
}
// ---- 新しい魚
inline void drawNewFish(Surface&g,const Ctx&c,int id){
 const Pal&P=pal();softBg(g,F_NEWFISH);const int cx=RC,cy=200;id=std::clamp(id,0,chaos::SpeciesCount-1);
 for(int a=0;a<360;a+=30){float ca=std::cos(a*3.14159265f/180),sa=std::sin(a*3.14159265f/180);line(g,int(cx+ca*62),int(cy+sa*62),int(cx+ca*86),int(cy+sa*86),P.C2);}
 v3::circ(g,cx,cy,52,P.C2);v3::circ(g,cx,cy,51,P.C1,0,0,8);v3::rect(g,cx-29,cy-31,3,1,P.WH);v3::rect(g,cx-36,cy-23,1,2,P.WH);
 int kind=chaos::species[id].kind;char nm[16];snprintf(nm,sizeof nm,"ix_%s",kindKey(kind));put(g,c,nm,cx,cy);T(g,c,kind==3?"nf_star":"nf_first",RC,70,1);
 box(g,133,296,333,340,P.P2,P.K1,P.G1);snprintf(nm,sizeof nm,"sb%02d",id);T(g,c,nm,RC,300,1);
 {char a[16],b[16];snprintf(a,sizeof a,"nk%d",kind);snprintf(b,sizeof b,"nz%d",std::clamp(int(chaos::species[id].size)-1,0,2));const Part p[]={pp(a),pg(6),pp("nf_dot"),pg(6),pp(b)};rowC(g,c,318,p);}
 T(g,c,"nf_reg",RC,356,1);
}
// ---- 目標（2 つずつ）
inline void drawGoals(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 using namespace chaos::scrr;const Pal&P=pal();softBg(g,F_JOURNAL);T(g,c,"gl_title",RC,24,1);
 {char b[12];snprintf(b,sizeof b,"%u/%u",chaos::bitCount(gm.permanent.goalsClaimed),chaos::GoalCount);const Part p[]={pp("gl_count"),pg(4),pn(b,'g')};rowC(g,c,54,p);}
 for(int row=0;row<2;row++){
  unsigned id=unsigned(u.goalPage*2+row);if(id>=chaos::GoalCount)break;const auto&goal=chaos::goals[id];char nm[16];
  unsigned prog=std::min(goal.target,chaos::goalProgress(gm.permanent,id));bool claimed=gm.permanent.goalsClaimed&(1u<<id),open=prog==goal.target&&!claimed;
  auto b=rRow(row);int x=b.x,y=b.y;boxHit(g,b,open?P.LT:P.CR,P.K1);snprintf(nm,sizeof nm,"gl%u",id);T(g,c,nm,x+8,y+6);
  {int xx=x+8+T(g,c,"gl_prog",x+8,y+28)+4;char s[16];snprintf(s,sizeof s,"%u/%u",prog,goal.target);snum(g,c,s,xx,y+27,'w');}
  {int xx=x+98+T(g,c,"gl_rew",x+98,y+28)+4;cost(g,c,xx,y+27,int(goal.coins),int(goal.parts));}
  v3::rect(g,x+8,y+52,194,10,P.K0);v3::rect(g,x+9,y+53,192,8,P.H1);v3::rect(g,x+9,y+53,int(192*prog/goal.target),8,prog>=goal.target?P.LT:P.C1);
  if(claimed){auto r=rBtn(row);boxHit(g,r,P.H2,P.K1);centerPlate(g,c,r,"b_done");}else btn(g,c,rBtn(row),open?"b_claim":"b_lock",open);
 }
 {char b[16];snprintf(b,sizeof b,"%d/%d",u.goalPage+1,int(chaos::GoalCount/2));pagerR(g,c,b,302);}
 arrows(g,c);backBtn(g,c,"b_book");
}
// ---- 星船の記録（記録 3・遺物 3）
inline void drawArchive(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 const Pal&P=pal();int p=std::clamp(u.recordPage,0,5);bool relic=p>=3;unsigned id=unsigned(relic?p-3:p);
 bool known=(relic?gm.permanent.relics:gm.permanent.records)&(1u<<id);char nm[16];
 softBg(g,F_CHART);T(g,c,"rs_title",RC,24,1);chip(g,c,204,50,58,relic?"rs_kind1":"rs_kind0",P.P2);
 box(g,79,88,387,292,P.P2,P.K1);v3::diamond(g,101,112,7,known?P.P2:P.H2);v3::diamond(g,101,112,3,known?P.C2:P.H3);
 if(known){snprintf(nm,sizeof nm,"rs_t%d",p);T(g,c,nm,119,103);}else T(g,c,relic?"rs_unk1":"rs_unk0",119,103);
 for(int i=0;i<3;i++){if(known){snprintf(nm,sizeof nm,"rs_l%d_%d",p,i);T(g,c,nm,99,140+i*26);}else T(g,c,"rs_dash",99,140+i*26);}
 v3::rect(g,99,226,268,1,P.H2);
 if(relic)T(g,c,"rs_cache",99,240);else{snprintf(nm,sizeof nm,"rs_term%d",p);T(g,c,nm,99,240);}
 {char b[16];snprintf(b,sizeof b,"%d/6",p+1);pagerR(g,c,b,306);}
 arrows(g,c);backBtn(g,c);footBtn(g,c,"rs_map");
}
// ---- 研究室（潜水・店・引き上げ × 2 つずつ）
inline void drawLab(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 using namespace chaos::scrr;const Pal&P=pal();int page=std::clamp(u.techPage,0,2);char nm[16];
 softBg(g,F_GEAR);T(g,c,"lb_title",RC,16,1);
 {char b[12];snprintf(b,sizeof b,"%u",unsigned(gm.permanent.parts));const Part p[]={pp("g_parts"),pg(4),pn(b)};rowC(g,c,37,p);}
 for(int i=0;i<3;i++){bool hot=i==page;snprintf(nm,sizeof nm,hot?"lb_tab%dh":"lb_tab%d",i);boxHit(g,lTab(i),hot?P.LT:P.CR,hot?P.NV:P.K1);centerPlate(g,c,lTab(i),nm);}
 for(int j=0;j<2;j++){
  unsigned k=unsigned(page*2+j);const auto&t=chaos::technologies[k];auto b=rRow(j);int x=b.x+8,y=b.y;
  bool own=gm.hasTech(k),elig=gm.techEligible(k),can=gm.canResearch(k);
  boxHit(g,b,own?P.C1:P.CR,P.K1);snprintf(nm,sizeof nm,own?"lb_n%uh":"lb_n%u",k);T(g,c,nm,x,y+6);snprintf(nm,sizeof nm,"lb_e%u",k);T(g,c,nm,x,y+27);
  if(own){T(g,c,"lb_own",x,y+52);continue;}
  if(!elig){
   int xx=x+T(g,c,"lb_need",x,y+53)+4;
   if(t.records){xx+=T(g,c,"lb_rec",xx,y+53)+3;for(int r=0;r<3;r++)if(t.records&(1u<<r)){char d[2]={char('1'+r),0};xx+=snum(g,c,d,xx,y+52,'r')+2;}xx+=4;}
   if(t.star&&!gm.permanent.research)xx+=T(g,c,"lb_star",xx,y+53)+6;
   if(t.prior&&!(gm.permanent.tech&t.prior))T(g,c,"lb_prior",xx,y+53);
  }else cost(g,c,x,y+52,t.coins,t.parts,gm.permanent.coins>=t.coins,gm.permanent.parts>=t.parts);
  btn(g,c,rBtn(j),!elig?"b_lock":u.techConfirm==int(k)?"b_confirm":can?"lb_go":"g_short",elig&&can);
 }
 backBtn(g,c);footBtn(g,c,"lb_gear");
}
// ---- ウキ: 送り出す・調査中・帰ってきた・強化
inline void drawDroneConfig(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 using namespace chaos::scrr;const Pal&P=pal();const auto&cp=gm.permanent;char nm[16];
 softBg(g,F_CHART);T(g,c,"dr_title",RC,24,1);
 bool needFish=!u.droneMode&&!(cp.speciesSeen&7);
 if(const char*w=!cp.beacon?"dr_w0":!chaos::validClock(gm.now)?"dr_w1":needFish?"dr_w2":nullptr)T(g,c,w,RC,52,1);
 static const char* const L[4]={"dr_lmode","dr_ltime","dr_ldest","dr_lomit"};
 for(int i=0;i<4;i++){
  auto b=dOpt(i);boxHit(g,b,P.CR,P.K1);T(g,c,L[i],b.x+7,b.y+5);v3::diamond(g,b.x+b.w-12,b.y+34,3,P.LT);
  if(i==0)T(g,c,u.droneMode?"dr_m1":"dr_m0",b.x+7,b.y+26);
  else if(i==1){snprintf(nm,sizeof nm,"dr_t%d",std::clamp(u.droneDuration,0,2));T(g,c,nm,b.x+7,b.y+26);}
  else if(i==2){if(u.droneDest)sector(g,c,"dr_sec","dr_ku",u.droneDest,b.x+7,b.y+26,1);else T(g,c,"dr_nodest",b.x+7,b.y+28);}
  else{int k=std::clamp(u.droneExcluded,0,3);snprintf(nm,sizeof nm,"dr_mod%d",k);T(g,c,nm,b.x+7,b.y+26);if(gm.moduleUpgraded(unsigned(k)))T(g,c,"dr_spare",b.x+b.w-7,b.y+5,2);}
 }
 box(g,79,212,387,256,P.P2,P.K1);put(g,c,"ih_uki",97,234);
 if(u.droneDest){
  auto plan=gm.planMission(u.droneMode,u.droneDuration,u.droneExcluded,u.droneDest);
  snprintf(nm,sizeof nm,"bm%d",int(plan.biome%12));T(g,c,nm,115,216);int x=115+T(g,c,"dr_tip",115,236)+4;snprintf(nm,sizeof nm,"dr_md%u",gm.recommendedModuleOmit(plan)&3);T(g,c,nm,x,236);
 }else T(g,c,"dr_nodest",115,227);
 btn(g,c,dSend,"dr_send",u.droneDest&&chaos::validClock(gm.now)&&!needFish);backBtn(g,c);footBtn(g,c,"dr_hull");
}
inline void drawDroneActive(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 const Pal&P=pal();const auto&m=gm.permanent.mission;auto r=chaos::simulate(m,gm.now);int rooms=std::min<int>(r.rooms,8);
 uint32_t remain=chaos::durations[m.duration>2?0:m.duration]-chaos::elapsed(m,gm.now);
 softBg(g,F_CHART);T(g,c,"dr_out",RC,24,1);
 {char b[12];snprintf(b,sizeof b,"%u",unsigned(m.region));const Part p[]={pp("dr_sec"),pg(3),pn(b,'w',1),pg(3),pp("dr_ku")};rowC(g,c,50,p);}
 box(g,79,84,387,204,P.CR,P.K0);v3::rect(g,80,85,306,54,P.B2);v3::rect(g,80,139,306,64,hex(0x12264F));v3::rect(g,80,138,306,1,P.B3);
 auto at=[](int i){return std::pair<int,int>(107+i*36,164+(i%2)*14);};
 for(int i=1;i<8;i++){auto a=at(i-1),b=at(i);line(g,a.first,a.second,b.first,b.second,i>rooms?P.H3:P.C1);}
 for(int i=0;i<8;i++){auto a=at(i);v3::diamond(g,a.first,a.second,5,i<rooms?P.C2:P.H3);v3::diamond(g,a.first,a.second,2,i<rooms?P.WH:P.H1);}
 put(g,c,"i_uki2",107+std::min(rooms,7)*36,118+int(u.frame%2));
 box(g,79,212,387,264,P.P2,P.K1);
 {int x=87+T(g,c,"dr_rooms",87,220)+6;char b[8];snprintf(b,sizeof b,"%d/8",rooms);snum(g,c,b,x,220,'g');}
 {int x=379-T(g,c,"dr_s",379,220,2)-3;x-=snumI(g,c,"",int(remain),x,220,'w',2,false)+4;T(g,c,"dr_left",x,220,2);}
 for(int i=0;i<8;i++){v3::rect(g,87+i*37,244,33,10,P.K0);v3::rect(g,88+i*37,245,31,8,i<rooms?P.C1:P.H1);}
 backBtn(g,c);
}
inline void drawDroneReward(Surface&g,const Ctx&c,const chaos::Game&gm){
 using namespace chaos::scrr;const Pal&P=pal();const auto&r=gm.permanent.pending;char nm[16];
 softBg(g,F_CHART);T(g,c,"dr_back",RC,24,1);box(g,79,84,387,204,P.CR,P.K1);put(g,c,"i_uki2",113,144);
 T(g,c,"dr_rooms",153,94);{char b[8];snprintf(b,sizeof b,"%u/8",unsigned(r.rooms));snum(g,c,b,377,94,'g',2);}
 T(g,c,"g_parts",153,116);snumI(g,c,"+",r.parts,377,116,'w',2,false);v3::rect(g,153,137,224,1,P.H2);
 for(int i=0;i<3;i++){snprintf(nm,sizeof nm,"if_%s",kindKey(i));put(g,c,nm,185+i*76,160);snumI(g,c,"x",r.fish[i],185+i*76,184,'w',1,false);}
 box(g,79,212,387,256,P.P2,P.K1);
 if(r.obstacle<4){snprintf(nm,sizeof nm,"dr_md%u",unsigned(r.obstacle));int x=87+T(g,c,nm,87,227)+4;T(g,c,"dr_needs",x,227);}else T(g,c,"dr_safe",87,227);
 btn(g,c,dSend,"b_claim",true);backBtn(g,c);
}
inline void drawDroneUpgrade(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 using namespace chaos::scrr;const Pal&P=pal();const auto&cp=gm.permanent;char nm[16];unsigned tab=u.droneTab%5;bool maxed=false,can=false;
 softBg(g,F_GEAR);T(g,c,"dr_utitle",RC,24,1);{char b[8];snprintf(b,sizeof b,"%u/5",tab+1);snum(g,c,b,RC,50,'g',1);}
 box(g,79,84,387,204,P.CR,P.K1);put(g,c,"i_uki2",119,144);const int X=163;
 if(tab==0){
  int lv=cp.droneLevel;{int x=X+T(g,c,"dr_hlv",X,96)+6;char b[8];snprintf(b,sizeof b,"%d/2",lv);snum(g,c,b,x,97,'g');}
  {int x=X+T(g,c,"dr_dur",X,122)+6;snumI(g,c,"",2+lv,x,122,'w',0,false);}
  if(lv<2){int cc=100*(lv+1),pt=3*(lv+1);bool okc=cp.coins>=uint32_t(cc),okp=cp.parts>=pt;cost(g,c,X,148,cc,pt,okc,okp);can=okc&&okp&&cp.beacon;}
  else{T(g,c,"g_mx",X,148);maxed=true;}
  if(!cp.beacon)T(g,c,"dr_w0",X,174);
 }else{
  unsigned k=tab-1;snprintf(nm,sizeof nm,"dr_mod%u",k);int x=X+T(g,c,nm,X,96)+2;T(g,c,"dr_bk",x,96);T(g,c,"dr_bk1",X,122);T(g,c,"dr_bk2",X,140);
  if(gm.moduleUpgraded(k)){T(g,c,"dr_inst",X,164);maxed=true;}
  else{bool okc=cp.coins>=uint32_t(chaos::Game::moduleCoins),okp=cp.parts>=chaos::Game::moduleParts;cost(g,c,X,166,chaos::Game::moduleCoins,chaos::Game::moduleParts,okc,okp);can=okc&&okp&&cp.beacon;}
 }
 box(g,79,212,387,256,P.P2,P.K1);{int x=87+T(g,c,"g_parts",87,227)+4;snumI(g,c,"",cp.parts,x,227,'w',0,false);}snumBig(g,c,"Y",cp.coins,379,227,'g',2);
 btn(g,c,dSend,maxed?"g_mx2":u.droneConfirm?"b_confirm":can?"g_up":"g_short",!maxed&&(can||u.droneConfirm));backBtn(g,c,"b_ret");footBtn(g,c,"dr_nexttab");
}
inline void drawDrone(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 if(gm.permanent.rewardReady)s3r::drawDroneReward(g,c,gm);else if(gm.permanent.mission.active)s3r::drawDroneActive(g,c,gm,u);else if(u.droneUpgrade)s3r::drawDroneUpgrade(g,c,gm,u);else s3r::drawDroneConfig(g,c,gm,u);   // s3 に同じ名前がある（引数の型から両方見える）ので名指し
}
// ---- 釣り（F1: 落とす → 引き上げ → 水面で弾く・強化の木）。絵は src/fishing_view.h（CoreS3 と丸い画面で同じ描き方・配置だけ違う）
inline void drawFishing(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){s3::fview::draw(g,c,gm,u.frame,s3::fview::roundL());}
// ---- 店の名物
inline void drawSpecialty(Surface&g,const Ctx&c,const chaos::Game&gm){
 using namespace chaos::scrr;const Pal&P=pal();char nm[16];shopHead(g,c,"sp_title","sp_sub");coinChip(g,c,sCoins1,gm.permanent.coins);
 for(int i=0;i<chaos::SpecialtyCount&&i<2;i++){
  auto b=spRow(i);int x=b.x,y=b.y;int high=gm.permanent.specialtyPremium[i],norm=gm.permanent.specialtyStock[i]-high;bool on=gm.specialtyOn(i);
  boxHit(g,b,P.CR,P.K1);ellipseFill(g,x+12,y+40,x+68,y+54,P.H1);put(g,c,i==0?"is_maguro":"is_ikasugata",x+40,y+34);
  snprintf(nm,sizeof nm,"sp_n%d",i);T(g,c,nm,x+84,y+6);snumI(g,c,"Y",chaos::specialties[i].price,x+288,y+6,'g',2,false);
  {int xx=x+84+T(g,c,"sp_norm",x+84,y+23)+3;xx+=snumI(g,c,"x",norm,xx,y+23,'w',0,false)+10;xx+=T(g,c,"sp_high",xx,y+23)+3;snumI(g,c,"x",high,xx,y+23,'g',0,false);}
  auto t=spTog(i);boxHit(g,t,on?P.C1:P.H3,P.K1);centerPlate(g,c,t,on?"sp_auto1":"sp_auto0");btn(g,c,spSell(i),norm+high?"sp_sell":"sp_sell0",norm+high>0);
 }
 backBtn(g,c);footBtn(g,c,"sp_fc");
}
// ---- 売上の見込み
inline void drawForecast(Surface&g,const Ctx&c,const chaos::Game&gm){
 using namespace chaos::scrr;const Pal&P=pal();char nm[16];auto f=gm.forecast();shopHead(g,c,"fc_title","fc_sub");coinChip(g,c,sCoins1,gm.permanent.coins);box(g,85,102,381,202,P.CR,P.K1);
 for(int k=0;k<4;k++){
  int x=97+(k%2)*146,y=110+(k/2)*46;snprintf(nm,sizeof nm,"is_%s",kindKey(k));put(g,c,nm,x+23,y+16);snprintf(nm,sizeof nm,"sd%d",k);T(g,c,nm,x+54,y+2);
  int w=snumI(g,c,"",f.sold[k],x+54,y+19,'w',0,false);T(g,c,"sh_dish",x+54+w+3,y+19);
 }
 box(g,85,210,381,262,P.LT,P.NV,P.G1);T(g,c,"fc_total",99,227);snumBig(g,c,"+Y",f.coins,367,229,'g',2);T(g,c,"fc_note",RC,274,1);
 backBtn(g,c);footBtn(g,c,"fc_shop");
}
// ---- 結果の段（売上・発見・嵐・救助）。どこでも触ればとばす
inline void drawResultPhase(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 const Pal&P=pal();unsigned f=u.resultMs/200;char nm[16];
 if(u.phase==PH_STORM){
  bgR(g,c,BG_STORM,73,113,P.P0);T(g,c,"rp_storm",RC,60,1);
  if(f%4!=3){static const int B[6][2]={{196,30},{182,70},{200,74},{170,128},{184,132},{160,160}};
   for(int i=0;i<5;i++){line(g,B[i][0]+73,B[i][1]+90,B[i+1][0]+73,B[i+1][1]+90,P.WH);line(g,B[i][0]+74,B[i][1]+90,B[i+1][0]+74,B[i+1][1]+90,P.P3);}}
  for(int i=0;i<60;i++){int x=int((i*53+f*7)%466),y=90+int((i*37+f*11)%230);line(g,x,y,x-3,y+8,P.H3);}
  T(g,c,"rp_storm2",RC,300,1);
 }else if(u.phase==PH_RESCUE){
  int dy=int(f%2);softBg(g,F_JOURNAL);T(g,c,"rp_rescue",RC,60,1);put(g,c,"i_uki2",RC,160+dy);line(g,RC,180+dy,RC,202+dy,P.CR);put(g,c,"i_diver",RC,222+dy);
  for(int i=0;i<6;i++)v3::diamond(g,193+i*16,262+(i%2)*6,2,P.C2);
  T(g,c,"rp_rescue2",RC,300,1);
 }else if(u.phase==PH_DISC){
  softBg(g,F_NEWFISH);T(g,c,"rp_disc",RC,60,1);const int cy=200;
  if(gm.dunGrantId>=0)s3::dunBlock(g,c,gm,RC,110,26);
  else{for(int a=0;a<360;a+=30){float ca=std::cos(a*3.14159265f/180),sa=std::sin(a*3.14159265f/180);int r0=34+int(f%2)*4;line(g,int(RC+ca*r0),int(cy+sa*r0),int(RC+ca*(r0+20)),int(cy+sa*(r0+20)),P.C2);}
  v3::diamond(g,RC,cy,22,P.P2);v3::diamond(g,RC,cy,14,P.C2);v3::diamond(g,RC,cy,6,P.WH);}
  int y=262;
  if(gm.newRelics){T(g,c,"rr_relic",RC,y,1);y+=20;}
  if(gm.newRecords){T(g,c,"rr_record",RC,y,1);y+=20;}
  if(gm.newSpecies){char b[8];snprintf(b,sizeof b,"%d",int(chaos::bitCount(gm.newSpecies)));const Part p[]={pp("rr_fish"),pg(4),pn(b,'g'),pg(3),pp("rr_kinds")};rowC(g,c,y,p);}
 }else{   // 売上: 売れた皿が 1 コマに 1 皿ずつ並ぶ
  shopHead(g,c,"rp_sales",nullptr);
  int total=0;for(int k=0;k<4;k++)total+=gm.sold[k];int served=std::min<int>(int(f)+1,std::min(total,15));int i=0;
  for(int k=0;k<4;k++)for(int n=0;n<gm.sold[k]&&i<served;n++,i++){int x=117+(i%5)*58,y=130+(i/5)*52;ellipseFill(g,x-28,y+6,x+28,y+18,P.H1);snprintf(nm,sizeof nm,"is_%s",kindKey(k));put(g,c,nm,x,y);}
  if(!total)T(g,c,"sh_empty",RC,180,1);
 }
 box(g,169,328,297,370,P.LT,P.K1);T(g,c,"t_skip",RC,342,1);
}
// ---- 売上のまとめ（嵐・救助・記録や遺物を持ち帰った潜水の後）。丸い札の中に縦に並べる。どこでも触れば港へ
inline void drawSummary(Surface&g,const Ctx&c,const chaos::Game&gm){
 const Pal&P=pal();char nm[16];bool lost=gm.outcome==chaos::End::Lost,storm=gm.outcome==chaos::End::Storm;
 if(storm)bgR(g,c,BG_STORM,73,113,P.P0);else if(lost)softBg(g,F_JOURNAL);else bgR(g,c,BG_SHOP,73,22,hex(0x5E3229));
 v3::disc(g,RC,RC,205,P.K1);v3::circ(g,RC,RC,205,P.G1);v3::circ(g,RC,RC,201,P.H2);T(g,c,storm?"rp_storm":lost?"rr_t2":"rr_t0",RC,52,1);
 const int X=99;
 for(int k=0;k<4;k++){int x=X+(k%2)*138,y=86+(k/2)*36;snprintf(nm,sizeof nm,"is_%s",kindKey(k));put(g,c,nm,x+23,y+13);snprintf(nm,sizeof nm,"rk%d",k);T(g,c,nm,x+54,y+6);snumI(g,c,"x",gm.sold[k],x+128,y+6,'w',2,false);}
 if(!lost){int x=X+T(g,c,"rr_sp0",X,162)+4;snumI(g,c,"x",gm.specialtySold[0],x,162,'w',0,false);x=237+T(g,c,"rr_sp1",237,162)+4;snumI(g,c,"x",gm.specialtySold[1],x,162,'w',0,false);}
 v3::rect(g,X,184,268,1,P.G1);T(g,c,"rr_total",X,194);snumBig(g,c,"+Y",gm.lastValue,367,196,'g',2);
 if(gm.newRelics)T(g,c,"rr_relic",X,224);
 else if(gm.newRecords)T(g,c,"rr_record",X,224);
 else if(gm.newSpecies){int x=X+T(g,c,"rr_fish",X,224)+4;x+=snumI(g,c,"",int(chaos::bitCount(gm.newSpecies)),x,224,'g',0,false)+3;T(g,c,"rr_kinds",x,224);}
 else if(gm.analyzed)T(g,c,"rr_star",X,224);
 else if(gm.requestDone){int x=X+T(g,c,"rr_req",X,224)+6;snumBig(g,c,"+Y",gm.requestRewardNow(),x,224,'g');}
 {int x=X+T(g,c,"rr_beacon",X,248)+6;if(gm.permanent.beacon)sector(g,c,"rr_sec","rr_ku",gm.permanent.beacon,x,248,0);else T(g,c,"rr_none",x,248);}
 if(gm.coastalParts){int x=X+T(g,c,"rr_coast",X,270)+6;x+=T(g,c,"rr_part",x,270)+3;snum(g,c,"+1",x,270,'w');}
 else if(!lost&&gm.recoveredCount){int x=X+T(g,c,"rr_salv",X,270)+6;x+=T(g,c,"rr_part",x,270)+3;x+=snumI(g,c,"+",gm.facilityParts,x,270,'w',0,false)+8;snumI(g,c,"+Y",gm.facilityCoins,x,270,'g');}
 box(g,169,316,297,358,P.LT,P.NV,P.G1);T(g,c,"t_harbor",RC,330,1);
}
// ---- 遊び方の案内・保存失敗（見本 round_28・29）。円の内側に縦長で中央寄せ
inline void drawGuide(Surface&g,const Ctx&c,const Ui2&u){
 using namespace chaos::scrr;const Pal&P=pal();int p=std::clamp(u.guidePage,0,6);char nm[16],b[8];
 softBg(g,F_CHART);snprintf(nm,sizeof nm,"gd_t%d",p);T(g,c,nm,RC,92,1);put(g,c,guideIcon(p),RC,134);
 box(g,79,158,387,270,P.CR,P.K1);
 for(int j=0;j<4;j++){snprintf(nm,sizeof nm,"gd_l%d_%d",p,j);T(g,c,nm,RC,166+j*22,1);}
 v3::rect(g,113,258,240,6,P.K0);v3::rect(g,114,259,238,4,P.H1);v3::rect(g,114,259,238*(p+1)/7,4,p==6?P.LT:P.C1);
 snprintf(b,sizeof b,"%d/7",p+1);snum(g,c,b,RC,278,'g',1);
 if(p)btn(g,c,gdPrev,"gd_prev");
 btn(g,c,gdSkip,"gd_skip");btn(g,c,gdNext,p==6?"gd_play":"gd_next",true);
}
inline void drawSaveFail(Surface&g,const Ctx&c,const Ui2&u){
 using namespace chaos::scrr;const Pal&P=pal();softBg(g,F_JOURNAL);
 box(g,93,130,373,250,P.WA,P.K1);T(g,c,u.saveBlocked?"sf_t0":"sf_t1",RC,144,1);v3::rect(g,113,170,240,1,P.H2);
 if(u.saveBlocked){T(g,c,"sf_a0",RC,184,1);T(g,c,"sf_a1",RC,208,1);btn(g,c,sfRetry,"sf_retry",true);btn(g,c,sfExit,"sf_exit");}
 else{T(g,c,"sf_b0",RC,190,1);btn(g,c,sfSave,"sf_save",true);}
}
// ---- 嵐の確認（7 日目の最後の潜水）
inline void drawStormConfirm(Surface&g,const Ctx&c,const chaos::Game&gm){
 using namespace chaos::scrr;const Pal&P=pal();bgR(g,c,BG_STORM,73,113,P.P0);
 box(g,93,84,373,204,P.WA,P.K1);T(g,c,"st_title",RC,98,1);v3::rect(g,113,124,240,1,P.H2);T(g,c,"st_l0",RC,136,1);T(g,c,"st_l1",RC,158,1);T(g,c,"st_l2",RC,180,1);
 btn(g,c,stGo,"st_go",true);btn(g,c,stNo,"st_no");
 s3::memoryLine(g,c,gm,RC,312);
}
// ---- スキル・経験の結果（丸い画面。行は 48px・残りの点と振り直しは上・強くするは右下）
inline void drawSkills(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 using namespace chaos::scrr;softBg(g,F_GEAR);sv::skillsBody(g,c,gm,u.skillPage,u.skillSel,true);
 arrows(g,c);bool can=false;const char*pl=sv::upPlate(gm,u.skillPage,u.skillSel,can);btn(g,c,skUp,pl,can);backBtn(g,c);
}
inline void drawXpResult(Surface&g,const Ctx&c,const chaos::Game&gm,const Ui2&u){
 const Pal&P=pal();softBg(g,F_NEWFISH);sv::xpBody(g,c,gm,u.xpMs,true);box(g,169,372,297,396,P.LT,P.K1);T(g,c,"t_harbor",RC,378,1);
}
}
