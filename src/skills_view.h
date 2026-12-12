// スキルの画面・経験の結果・星の記憶の見せ方（WORLD_PLAN 6c「インフレ感」の見せ方）。CoreS3（320x240）と丸い画面（466x466）で同じ描き方・置き場だけ違う。
// 決まり（game・skills.hpp）は読むだけ。触る場所は include/chaos/screen_hits.hpp（chaos::scr）と screen_hits_round.hpp（chaos::scrr）の sk*。
// 札は tools/screens2_defs.py の SKILLS ほか（kn・ke・sk_・xp_・mm_）。数は共通の短い数（snumBig・numfmt.hpp）。
// screens2_v3.h の最後から include される（s3 の道具 T・snum・box・button・pager が前に出ている）。
#pragma once
namespace s3::sv {
using namespace engine;using chaos::HitBox;namespace sk=chaos::sk;
// ---- 効果の数の見せ方: 掛け算は「x1.10」・足し算は「+9」（disp 倍して 30% なら +30）。大きい掛け算は 1.2万 のように短く
struct EffS{char t[16]{};int unit=0;};
inline EffS effS(int i,int lv){
 const sk::Def&d=sk::def(i);EffS e;
 if(d.mulBase>0){double m=std::pow(d.mulBase,lv);
  if(m<10)snprintf(e.t,sizeof e.t,"x%.2f",m);else if(m<100)snprintf(e.t,sizeof e.t,"x%.1f",m);else if(m<10000)snprintf(e.t,sizeof e.t,"x%.0f",m);
  else{auto s=chaos::shortNum(sk::satU64(m));snprintf(e.t,sizeof e.t,"x%s",s.text);e.unit=s.unit;}
 }else{double v=d.per*lv*d.disp;if(std::fabs(v-std::round(v))<1e-6)snprintf(e.t,sizeof e.t,"+%.0f",v);else snprintf(e.t,sizeof e.t,"+%.1f",v);}
 return e;
}
inline int effW(const Ctx&c,const EffS&e){char n[8];snprintf(n,sizeof n,"fu_%d",e.unit);return numW(e.t)+(e.unit?pw(c,n)+1:0);}
inline int drawEff(Surface&g,const Ctx&c,const EffS&e,int x,int y,char col){   // x=左端。戻りは幅
 snum(g,c,e.t,x,y,col);if(e.unit){char n[8];snprintf(n,sizeof n,"fu_%d",e.unit);T(g,c,n,x+numW(e.t)+1,y);}return effW(c,e);
}
inline void arrow(Surface&g,int x,int y,uint16_t col){v3::rect(g,x,y+5,7,1,col);v3::rect(g,x+5,y+3,1,5,col);v3::rect(g,x+6,y+4,1,3,col);}   // 「→」（幅 8・高さ 11）
// 右端 xr から左へ詰める小さな部品（札・数・隙間）
struct Pt{char t;const char*s;char col;int w;int unit;};   // t: 'p' 札・'n' 数（s）・'g' 隙間（w）・'a' 矢印・'e' 効果の数（e を使う）
// ---- 1 行の中身
struct RowGeo{int nameDy,effDy,lvDy,numDy;};
inline RowGeo geo(bool round){return round?RowGeo{6,25,8,27}:RowGeo{2,15,3,15};}
inline void rowC(Surface&g,const Ctx&c,const HitBox&b,int i,int lv,bool hot,bool round,const chaos::Game&gm){
 const Pal&P=pal();const sk::Def&d=sk::def(i);const RowGeo G=geo(round);const auto&p=gm.permanent;
 const bool unl=sk::unlocked(p.skill,p.memories,i),maxed=d.cap&&lv>=d.cap;
 const unsigned ga=unl?16:8;
 box(g,b.x,b.y,b.x+b.w,b.y+b.h,hot?P.LT:!unl?P.H2:lv?P.C1:P.CR,hot?P.NV:!unl?P.K0:P.K1,hot?P.G1:-1);
 char nm[8];Frame f;
 snprintf(nm,sizeof nm,"kn%d",i);if(plateFrame(c,nm,f))blitPlate(g,c,f,b.x+8,b.y+G.nameDy,false,ga);
 snprintf(nm,sizeof nm,"ke%d",i);if(plateFrame(c,nm,f))blitPlate(g,c,f,b.x+8,b.y+G.effDy,false,ga);
 const int xr=b.x+b.w-8;
 {char t[16];if(d.cap)snprintf(t,sizeof t,"%d/%d",lv,d.cap);else snprintf(t,sizeof t,"%d",lv);   // 段（上限があれば「3/10」）
  const int wd=pw(c,"sk_dan");snum(g,c,t,xr-wd-2-numW(t),b.y+G.lvDy,lv?'g':'w');T(g,c,"sk_dan",xr-wd,b.y+G.lvDy);}
 const int ny=b.y+G.numDy;
 if(!unl){   // 開く条件: 根元 n 段で開く／星の記憶 n で開く
  char t[16];const bool mem=d.kind==sk::K_MEMORY;snprintf(t,sizeof t,"%d",mem?int(d.needMem):int(d.needRoot));
  const int w1=pw(c,mem?"sk_mem":"sk_root"),w2=numW(t),w3=mem?0:pw(c,"sk_dan"),w4=pw(c,"sk_open");int x=xr-(w1+3+w2+(mem?0:2+w3)+2+w4);
  T(g,c,mem?"sk_mem":"sk_root",x,ny-1);x+=w1+3;snum(g,c,t,x,ny,'r');x+=w2;if(!mem){x+=2;T(g,c,"sk_dan",x,ny-1);x+=w3;}x+=2;T(g,c,"sk_open",x,ny-1);
 }else if(d.kind==sk::K_OUGI){T(g,c,lv?"sk_on":"sk_off",xr-pw(c,lv?"sk_on":"sk_off"),ny-1);}
 else if(maxed){T(g,c,"sk_max",xr-pw(c,"sk_max"),ny-1);}
 else{   // いま → 次の段（×1.10 → ×1.21）
  const EffS a=effS(i,lv),n=effS(i,lv+1);const int wn=effW(c,n),wa=effW(c,a);int x=xr-wn;drawEff(g,c,n,x,ny,'g');x-=11;arrow(g,x,ny+1,P.GY);x-=3+wa;drawEff(g,c,a,x,ny,lv?'w':'g');
 }
}
// ---- スキルの画面（頁 page・選び sel）。背景と下の帯は呼び出し側。strip: 上の帯。丸い画面は縦にゆったり
inline void skillsBody(Surface&g,const Ctx&c,const chaos::Game&gm,int page,int sel,bool round){
 const Pal&P=pal();const auto&p=gm.permanent;page=std::clamp(page,0,sk::PageCount-1);const int cx=round?233:160;
 char b[16];const int left=sk::pointsLeft(p.skill,gm.playerLevel());
 if(!round){
  char tk[8];snprintf(tk,sizeof tk,"sk_t%d",page);
  header(g);T(g,c,"sk_title",8,4);T(g,c,tk,66,4);
  {int x=132;x+=T(g,c,"sk_pt",x,4)+3;snprintf(b,sizeof b,"%d",left);snum(g,c,b,x,5,left>0?'g':'w');}
  const auto&r=chaos::scr::skRespec;const bool can=p.skill!=sk::Levels{}&&p.coins>=gm.respecCost();
  box(g,r.x,r.y,r.x+r.w,r.y+r.h,can?P.LT:P.H2,P.K1);T(g,c,can?"sk_rs":"sk_rsx",r.x+6,r.y+3);snumBig(g,c,"Y",gm.respecCost(),r.x+r.w-5,r.y+3,can?'g':'r',2);
 }else{
  char tk[8];snprintf(tk,sizeof tk,"sk_t%d",page);
  {const int wt=pw(c,"sk_title"),wn=pw(c,tk);const int x0=cx-(wt+10+wn)/2;T(g,c,"sk_title",x0,26);T(g,c,tk,x0+wt+10,26);}
  for(int k=0;k<sk::PageCount;k++)v3::rect(g,106+k*6,62,4,4,k==page?P.LT:P.H3);   // 頁の点（6 頁）
  const auto&r=chaos::scrr::skRespec;const bool can=p.skill!=sk::Levels{}&&p.coins>=gm.respecCost();
  box(g,r.x,r.y,r.x+r.w,r.y+r.h,can?P.LT:P.H2,P.K1);T(g,c,can?"sk_rs":"sk_rsx",r.x+8,r.y+5);snumBig(g,c,"Y",gm.respecCost(),r.x+r.w-8,r.y+7,can?'g':'r',2);
  {int x=r.x+8;x+=T(g,c,"sk_ptl",x,r.y+27)+4;snprintf(b,sizeof b,"%d",left);snum(g,c,b,x,r.y+28,left>0?'g':'w');}
 }
 const int n=sk::pageSize(page);
 for(int s=0;s<6;s++){const int i=sk::pageAt(page,s);if(i<0)break;rowC(g,c,round?chaos::scrr::skRow(s):chaos::scr::skRow(s),i,p.skill[size_t(i)],s==sel,round,gm);}
 (void)n;
}
// 強くするボタンの札（選んでいるスキルで変わる）
inline const char* upPlate(const chaos::Game&gm,int page,int sel,bool&can){
 const int i=sk::pageAt(page,sel);can=false;if(i<0)return "sk_upx";const auto&p=gm.permanent;const sk::Def&d=sk::def(i);
 if(!sk::unlocked(p.skill,p.memories,i))return "sk_lock";if(d.cap&&p.skill[size_t(i)]>=d.cap)return "sk_max";
 can=sk::canRaise(p.skill,p.memories,gm.playerLevel(),i);return can?"sk_up":"sk_upx";
}
// ---- 経験の結果（潜水のあと）。ms=画面が出てからの時間。段の位置 pos = 段 + 段の中の割合 を before → after へ動かす（何周も回って段が連続で上がる）
inline double levelPos(uint64_t xp){auto p=sk::progressOf(xp);return p.level+(p.need?double(p.into)/double(p.need):0);}
struct XpAnim{double pos=1;int cur=1,from=1,to=1;bool done=true;double flash=0;uint64_t shown=0;};   // flash: 段が上がった直後の光（1→0）
inline XpAnim xpAnim(const chaos::Game::XpRec&r,uint32_t ms){
 XpAnim a;const double p0=levelPos(r.before),p1=levelPos(r.after);a.from=sk::levelOf(r.before);a.to=sk::levelOf(r.after);
 const double dur=std::min(4500.0,900.0+330.0*(p1-p0));const double t=std::clamp(double(ms)/dur,0.0,1.0),e=1-(1-t)*(1-t);   // 先に速く・あとでゆっくり
 a.pos=p0+(p1-p0)*e;a.cur=int(a.pos);a.done=t>=1;
 const double frac=a.pos-a.cur;a.flash=a.cur>a.from&&frac<.3?1-frac/.3:0;if(a.done&&a.to>a.from){const double q=std::clamp((double(ms)-dur)/900.0,0.0,1.0);a.flash=std::max(a.flash,1-q);}
 a.shown=uint64_t(double(r.gain)*e);return a;
}
inline void rays(Surface&g,int cx,int cy,int r0,int r1,double flash,unsigned ms){   // 段が上がった時の光（放射の線と輪）
 if(flash<=0)return;const Pal&P=pal();const int n=16;
 for(int k=0;k<n;k++){const float a=float(k)*6.2831853f/float(n)+float(ms%4000)/4000.f*1.2f;const int rr1=r0+int(double(r1-r0)*(.4+.6*flash));
  line(g,cx+int(std::cos(a)*r0),cy+int(std::sin(a)*r0),cx+int(std::cos(a)*rr1),cy+int(std::sin(a)*rr1),k%2?P.LT:P.C2);}
 v3::circ(g,cx,cy,r0-2,flash>.5?P.WH:P.LT);
}
inline void xpBody(Surface&g,const Ctx&c,const chaos::Game&gm,uint32_t ms,bool round){
 const Pal&P=pal();const auto&r=gm.diveXp;const XpAnim a=xpAnim(r,ms);const int cx=round?233:160;
 const int yTitle=round?46:7,yLv=round?72:28,yFromTo=round?112:54,yGauge=round?138:72,yNum=round?160:88,yGain=round?186:104,yPts=round?208:119,yPerk=round?230:133,yHint=round?252:147,yMem=round?282:160;
 const int gw=round?260:260,gx=cx-gw/2;
 T(g,c,"xp_title",cx,yTitle,1);
 rays(g,cx,yLv+10,round?34:28,round?70:56,a.flash,ms);
 {char t[16];snprintf(t,sizeof t,"%d",a.cur);const int wd=pw(c,"sk_dan"),wn=int(std::strlen(t))*12;const int x=cx-(wn+4+wd)/2;   // 大きな数（段）
  v3::num(g,*c.nv,t,x,yLv,a.flash>.2?'w':'g',0,true);T(g,c,"sk_dan",x+wn+4,yLv+6);}
 if(a.to>a.from){char t[24];snprintf(t,sizeof t,"%d",a.from);char u[24];snprintf(u,sizeof u,"%d",a.to);const int w=numW(t)+4+8+4+numW(u);int x=cx-w/2;
  snum(g,c,t,x,yFromTo,'w');x+=numW(t)+4;arrow(g,x,yFromTo+1,P.LT);x+=12;snum(g,c,u,x,yFromTo,a.done?'g':'w');
  if(a.done)T(g,c,"xp_lvup",cx+(round?70:62),yFromTo-2);}
 // 経験のゲージ（1 周ごとに満ちて空になる）
 const double fr=a.pos-a.cur;box(g,gx,yGauge,gx+gw,yGauge+12,a.flash>.2?P.LT:P.G1,P.K1);
 v3::rect(g,gx+2,yGauge+2,int((gw-4)*std::clamp(fr,0.0,1.0)),8,a.flash>.2?P.WH:P.C1);
 if(a.cur>a.from&&!a.done){for(int k=0;k<5;k++){const int sx=gx+4+int((ms/9+k*53)%(unsigned)(gw-8));v3::px(g,sx,yGauge-2-int((ms/40+k)%4),P.LT);}}   // 段を越えるあいだは粒が昇る
 {const auto pr=sk::progressOf(r.after);const uint64_t left=pr.need-pr.into;   // 次の段まで（最後の段の値）
  if(a.done){const int w1=pw(c,"xp_next"),w2=bigW(c,"",left);int x=cx-(w1+4+w2)/2;T(g,c,"xp_next",x,yNum);snumBig(g,c,"",left,x+w1+4,yNum,'w');}}
 {const int w1=pw(c,"xp_gain"),w2=bigW(c,"+",a.shown);int x=cx-(w1+6+w2)/2;T(g,c,"xp_gain",x,yGain);snumBig(g,c,"+",a.shown,x+w1+6,yGain,'g');}   // 入った経験（数が増えていく）
 const auto lu=sk::levelUp(r.before,r.after);
 if(lu.points&&a.done){const int w1=pw(c,"xp_pts");char t[12];snprintf(t,sizeof t,"%u",lu.points);const int x=cx-(w1+4+numW(t))/2;T(g,c,"xp_pts",x,yPts);snum(g,c,t,x+w1+4,yPts,'g');
  if((ms/400)%2==0)T(g,c,"xp_skill",cx,yHint,1);}
 {char t[16];const double m=sk::levelSellMul(a.cur);if(m<100)snprintf(t,sizeof t,"%.2f",m);else{auto s=chaos::shortNum(sk::satU64(m));snprintf(t,sizeof t,"%s",s.text);}
  const int w1=pw(c,"xp_perk");int u=0;char nu[8]="";if(m>=100){auto s=chaos::shortNum(sk::satU64(m));if(s.unit){u=pw(c,"fu_1");snprintf(nu,sizeof nu,"fu_%d",s.unit);}}
  const int x=cx-(w1+2+numW(t)+(u?u+1:0))/2;T(g,c,"xp_perk",x,yPerk);snum(g,c,t,x+w1+2,yPerk,'w');if(u)T(g,c,nu,x+w1+2+numW(t)+1,yPerk);}
 if(gm.lastReset&&a.done){   // 海のリセット: 得た星の記憶
  const int bx=round?93:20,bw=round?280:280;box(g,bx,yMem,bx+bw,yMem+(round?48:40),P.P3,P.K1,P.P2);
  T(g,c,"mm_new",bx+bw/2,yMem+(round?7:5),1);char t[24];snprintf(t,sizeof t,"+%u",gm.lastMemGain);const auto tot=chaos::shortNum(gm.lastMemTotal);char tt[24];snprintf(tt,sizeof tt,"%s",tot.text);
  const int w=numW(t)+10+pw(c,"mm_sum")+4+numW(tt)+(tot.unit?pw(c,"fu_1")+1:0);int x=cx-w/2;const int yy=yMem+(round?28:24);
  v3::diamond(g,x-8,yy+6,4,P.C2);snum(g,c,t,x,yy,'g');x+=numW(t)+10;x+=T(g,c,"mm_sum",x,yy)+4;snum(g,c,tt,x,yy,'w');if(tot.unit){char n[8];snprintf(n,sizeof n,"fu_%d",tot.unit);T(g,c,n,x+numW(tt)+1,yy);}
 }
}
}
