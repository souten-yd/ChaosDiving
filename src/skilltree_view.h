// スキルツリーの画面（お金で買う 1 枚の地図・WORLD_PLAN 6c 改定・P4d）。CoreS3（320x240）と丸い画面（466x466）で同じ描き方・置き場だけ違う。
// 決まり（game・skilltree.hpp）は読むだけ。触る場所は screen_hits.hpp（chaos::scr）と screen_hits_round.hpp（chaos::scrr）の t*。
// 札は tools/screens2_defs.py（tn=名前・td=効果の文・trb=枝の名前・sk_*）。マスの絵は札でなく、ここで描く（小さな図形）。数は共通の短い数（snumBig・numfmt.hpp）。
// screens2_v3.h の最後から include される（s3 の道具 T・snum・box・button が前に出ている）。
#pragma once
namespace s3::sv {
using namespace engine;using chaos::HitBox;namespace sk=chaos::sk;
// ---- 地図と札の置き場（機種ごと）。世界の座標は skilltree_data.hpp の x,y（根が 0,0）
struct TGeo{HitBox map,card,buy,back,all,coins;int radius;int cardX;};
inline TGeo tgeo(bool round){
 if(round){using namespace chaos::scrr;return {tMap,tCard,tBuy,tBack,tAll,tCoins,13,tCard.x+8};}
 using namespace chaos::scr;return {tMap,tCard,tBuy,tBack,tAll,tCoins,9,8};
}
struct TCam{int cx=0,cy=0;int pct=100;};   // 画面の中心に来る世界の点・拡大（百分率）
inline void worldBox(int&x0,int&y0,int&x1,int&y1){x0=y0=1<<20;x1=y1=-(1<<20);for(int i=0;i<sk::NodeCount;i++){const auto&d=sk::def(i);x0=std::min<int>(x0,d.x);x1=std::max<int>(x1,d.x);y0=std::min<int>(y0,d.y);y1=std::max<int>(y1,d.y);}}
// 全体の拡大（百分率）。地図の枠にぴったり
inline int fitPct(const TGeo&G){int x0,y0,x1,y1;worldBox(x0,y0,x1,y1);const int w=x1-x0+40,h=y1-y0+40;return std::max(8,std::min(G.map.w*100/w,G.map.h*100/h));}
inline TCam camOf(const TGeo&G,int panX,int panY,bool whole){
 TCam c;if(whole){int x0,y0,x1,y1;worldBox(x0,y0,x1,y1);c.cx=(x0+x1)/2;c.cy=(y0+y1)/2;c.pct=fitPct(G);}else{c.cx=panX;c.cy=panY;c.pct=100;}return c;
}
inline int toSx(const TGeo&G,const TCam&c,int wx){return G.map.x+G.map.w/2+(wx-c.cx)*c.pct/100;}
inline int toSy(const TGeo&G,const TCam&c,int wy){return G.map.y+G.map.h/2+(wy-c.cy)*c.pct/100;}
// 触った場所のマス（見えているものだけ）。無ければ -1。小さい地図でも触れるように、半径は 画面の 8 画素以上
inline int nodeAt(const chaos::Game&gm,const TGeo&G,const TCam&c,int x,int y){
 if(!G.map.contains(x,y))return -1;int best=-1,bd=1<<30;const int rr=std::max(G.radius*c.pct/100,8)+6;
 for(int i=0;i<sk::NodeCount;i++){if(!gm.nodeVisible(i))continue;const auto&d=sk::def(i);const int dx=toSx(G,c,d.x)-x,dy=toSy(G,c,d.y)-y,q=dx*dx+dy*dy;if(q<=rr*rr&&q<bd){bd=q;best=i;}}
 return best;
}
// ---- 絵（マスの中）。icon 番号ごとの小さな図形。枝の色は呼び出し側
inline void cellIcon(Surface&g,int cx,int cy,int r,int icon,uint16_t col){
 if(r<3){v3::px(g,cx,cy,col);return;}
 const int k=icon%8,q=std::max(2,r*2/3);
 switch(k){
  case 0:v3::disc(g,cx,cy,std::max(1,q/2+1),col);break;
  case 1:v3::diamond(g,cx,cy,q,col);break;
  case 2:v3::rect(g,cx-q,cy,q*2+1,1,col);v3::rect(g,cx,cy-q,1,q*2+1,col);break;
  case 3:line(g,cx,cy-q,cx-q,cy+q/2,col);line(g,cx,cy-q,cx+q,cy+q/2,col);line(g,cx-q,cy+q/2,cx+q,cy+q/2,col);break;
  case 4:v3::circ(g,cx,cy,q,col);break;
  case 5:v3::rect(g,cx-q+1,cy-q,2,q*2+1,col);v3::rect(g,cx+q-2,cy-q/2,2,q+q/2+1,col);break;
  case 6:v3::rect(g,cx-q,cy,q*2+1,1,col);v3::rect(g,cx,cy-q,1,q*2+1,col);line(g,cx-q+1,cy-q+1,cx+q-1,cy+q-1,col);line(g,cx+q-1,cy-q+1,cx-q+1,cy+q-1,col);break;
  default:for(int i=-q;i<=q;i++)v3::px(g,cx+i,cy+((i/2)%2?-1:1),col);break;
 }
}
inline uint16_t branchColor(int br){const Pal&P=pal();switch(br){case sk::BR_DIVER:return P.C1;case sk::BR_UNLOCK:return P.LT;case sk::BR_CREW:return P.P3;case sk::BR_BLAST:return P.WA;case sk::BR_FISH:return P.C2;case sk::BR_SELL:return P.WH;case sk::BR_STAR:return P.P2;default:return P.WH;}}
// ---- 効果の数（いま → 次）の描き方
inline int effW(const Ctx&c,const sk::EffText&e){char n[8];snprintf(n,sizeof n,"fu_%d",e.unit);return numW(e.t)+(e.unit?pw(c,n)+1:0);}
inline int drawEff(Surface&g,const Ctx&c,const sk::EffText&e,int x,int y,char col){snum(g,c,e.t,x,y,col);if(e.unit){char n[8];snprintf(n,sizeof n,"fu_%d",e.unit);T(g,c,n,x+numW(e.t)+1,y);}return effW(c,e);}
inline void arrow(Surface&g,int x,int y,uint16_t col){v3::rect(g,x,y+5,7,1,col);v3::rect(g,x+5,y+3,1,5,col);v3::rect(g,x+6,y+4,1,3,col);}
// ---- 1 つのマス
inline void drawCell(Surface&g,const Ctx&c,const chaos::Game&gm,const TGeo&G,const TCam&cam,int i,bool sel,uint32_t ms){
 const Pal&P=pal();const auto&d=sk::def(i);const int x=toSx(G,cam,d.x),y=toSy(G,cam,d.y);const int r=std::max(3,G.radius*cam.pct/100);
 if(x<G.map.x-r||x>G.map.x+G.map.w+r||y<G.map.y-r||y>G.map.y+G.map.h+r)return;
 const int lv=gm.nodeLevel(i);const bool own=lv>0,gate=sk::gateOk(gm.skCtx(),i),maxed=lv>=d.maxLv;const bool afford=!maxed&&gate&&gm.canBuyNode(i);
 const uint16_t bc=branchColor(d.branch);
 if(cam.pct<70){   // 全体: 小さな点（持っている=枝の色で塗る・買える=輪・まだ=暗い）。枝の見分けが付く
  const int q=std::max(2,r-1);if(own)v3::disc(g,x,y,q,bc);else if(gate){v3::disc(g,x,y,q,P.K1);v3::circ(g,x,y,q,afford?P.WH:bc);}else v3::disc(g,x,y,q-1,P.H1);
  if(sel)v3::circ(g,x,y,q+3,P.WH);return;}
 if(own){   // 光る: 外の輪（枝の色）・中は明るい
  v3::disc(g,x,y,r+2,P.K1);v3::circ(g,x,y,r+2,bc);v3::disc(g,x,y,r,P.H1);v3::circ(g,x,y,r,P.WH);cellIcon(g,x,y,r-2,d.icon,bc);
  if(r>=7&&d.maxLv>1){char t[8];snprintf(t,sizeof t,"%d",lv);snum(g,c,t,x+r-2,y+r-4,maxed?'g':'w');}
 }else if(gate){   // まだ（隣に現れた）: 枠だけ。買えれば明るく脈打つ
  v3::disc(g,x,y,r,P.K1);v3::circ(g,x,y,r,afford?P.LT:P.H3);if(afford&&(ms/400)%2==0)v3::circ(g,x,y,r+2,P.GD);cellIcon(g,x,y,r-2,d.icon,afford?P.LT:P.H3);
 }else{v3::disc(g,x,y,r,P.K0);v3::circ(g,x,y,r,P.H1);cellIcon(g,x,y,r-2,d.icon,P.H1);}   // 条件がまだ: 暗い
 if(sel)v3::circ(g,x,y,r+4,P.WH);
}
// 買った瞬間（ms=買ってからの時間）: 輪が広がり、光の粒が散る
inline void buyBurst(Surface&g,const TGeo&G,const TCam&cam,int i,uint32_t ms){
 if(i<0||ms>900)return;const Pal&P=pal();const auto&d=sk::def(i);const int x=toSx(G,cam,d.x),y=toSy(G,cam,d.y),r0=G.radius*cam.pct/100;const double t=double(ms)/900.0;
 v3::circ(g,x,y,r0+2+int(t*r0*3),t<.5?P.WH:P.LT);v3::circ(g,x,y,r0+2+int(t*r0*2),P.GD);
 for(int k=0;k<10;k++){const float a=float(k)*0.6283f+float(i);const int rr=r0+3+int(t*r0*3.5)+(k%3);v3::px(g,x+int(std::cos(a)*rr),y+int(std::sin(a)*rr),k%2?P.WH:P.LT);}
}
// ---- 地図
inline void drawMap(Surface&g0,const Ctx&c,const chaos::Game&gm,const TGeo&G0,const TCam&cam0,int sel,uint32_t ms,int buyMs){
 const Pal&P=pal();const HitBox&m0=G0.map;box(g0,m0.x,m0.y,m0.x+m0.w,m0.y+m0.h,P.H2,P.K0);
 // 中は枠の内側だけの小さな面へ描く（線・マスが枠や札へはみ出さない）。面の座標 = 画面の座標 − (枠の左上 + 1)
 Surface g(g0.px+size_t(m0.y+1)*size_t(g0.stride)+size_t(m0.x+1),m0.w-2,m0.h-2,g0.swapped,g0.stride);
 TGeo G=G0;G.map={-1,-1,m0.w,m0.h};TCam cam=cam0;
 const HitBox&m=G.map;(void)m;
 // 線（見えている子から親へ）
 for(int i=1;i<sk::NodeCount;i++){if(!gm.nodeVisible(i))continue;const auto&d=sk::def(i),&p=sk::def(d.parent);
  const int x0=toSx(G,cam,p.x),y0=toSy(G,cam,p.y),x1=toSx(G,cam,d.x),y1=toSy(G,cam,d.y);
  if((x0<0&&x1<0)||(x0>g.w&&x1>g.w)||(y0<0&&y1<0)||(y0>g.h&&y1>g.h))continue;
  const bool own=gm.nodeLevel(i)>0;line(g,x0,y0,x1,y1,own?branchColor(d.branch):P.H1);if(own&&cam.pct>=60)line(g,x0+1,y0,x1+1,y1,P.H3);}
 for(int pass=0;pass<2;pass++)for(int i=0;i<sk::NodeCount;i++){if(!gm.nodeVisible(i))continue;if((i==sel)!=(pass==1))continue;drawCell(g,c,gm,G,cam,i,i==sel,ms);}
 if(buyMs>=0)buyBurst(g,G,cam,gm.lastBuy,uint32_t(buyMs));
 if(cam.pct<70){   // 全体: 枝の名前（枝の一番外のマスの外側へ。枝の色）
  for(int b=1;b<=7;b++){int best=-1,br=-1;for(int i=1;i<sk::NodeCount;i++){const auto&d=sk::def(i);if(d.branch!=b)continue;const int r2=d.x*d.x+d.y*d.y;if(r2>br){br=r2;best=i;}}
   if(best<0)continue;const auto&d=sk::def(best);char nm[8];snprintf(nm,sizeof nm,"trb%d",b);const int w=pw(c,nm);const double L=std::sqrt(double(br));
   int lx=toSx(G,cam,d.x+int(d.x/L*26)),ly=toSy(G,cam,d.y+int(d.y/L*26));lx=std::clamp(lx,w/2+3,g.w-w/2-3);ly=std::clamp(ly,8,g.h-8);
   v3::rect(g,lx-w/2-2,ly-7,w+4,14,P.K0);T(g,c,nm,lx,ly-5,1);}
 }
}
// ---- 選んだマスの札（名前・効果・いま→次・値段・覚える）
inline void drawCard(Surface&g,const Ctx&c,const chaos::Game&gm,const TGeo&G,int sel,bool round){
 const Pal&P=pal();const HitBox&k=G.card;
 if(sel<0||!gm.nodeVisible(sel)){T(g,c,"sk_hint",G.map.x+G.map.w/2,G.map.y+G.map.h-(round?14:12),1);return;}   // 何も選んでいないときは 1 行の ヒントだけ（地図を広く）
 box(g,k.x,k.y,k.x+k.w,k.y+k.h,P.G1,P.K1);
 const auto&d=sk::def(sel);const int lv=gm.nodeLevel(sel);const bool maxed=lv>=d.maxLv,gate=sk::gateOk(gm.skCtx(),sel);char nm[16];
 const int x=G.cardX,dy=round?6:0;
 snprintf(nm,sizeof nm,"tn%d",sel);int w=T(g,c,nm,x,k.y+5+dy);
 {char t[16];snprintf(t,sizeof t,"%d/%d",lv,d.maxLv);if(d.maxLv>1){snum(g,c,t,x+w+8,k.y+7+dy,maxed?'g':'w');}}
 snprintf(nm,sizeof nm,"td%d",d.desc);T(g,c,nm,x,k.y+(round?26:21)+dy);
 // いま → 次
 const int ey=k.y+(round?46:38)+dy;
 if(d.eff!=sk::E_NONE||d.maxLv>1){
  const sk::EffText a=sk::effText(sel,lv),n=sk::effText(sel,std::min(lv+1,int(d.maxLv)));int xx=x;
  xx+=T(g,c,"sk_nowl",xx,ey)+4;xx+=drawEff(g,c,a,xx,ey,lv?'w':'g')+6;
  if(!maxed){arrow(g,xx,ey,P.GY);xx+=11;xx+=T(g,c,"sk_nextl",xx,ey)+4;drawEff(g,c,n,xx,ey,'g');}
 }
 // 値段（円記号つきの短い数）か 条件
 const int py=k.y+(round?66:58)+dy;
 const bool can=gm.canBuyNode(sel);const char*why=nullptr;
 if(!gate){const int g0=d.gate;why=g0==1?"sk_bp":g0==2?"sk_biome":"sk_memg";}
 if(!maxed&&gate){const uint64_t price=gm.nodePrice(sel);snumBig(g,c,"Y",price,x,py,gm.permanent.coins>=price?'g':'r',0);
  const auto st=sk::starStepOf(sel);if(st>=0&&gm.permanent.coins>=price&&!can)T(g,c,"sk_part",x+bigW(c,"Y",price)+8,py);}
 else if(why)T(g,c,why,x,py);
 const HitBox&b=G.buy;const bool hot=can;box(g,b.x,b.y,b.x+b.w,b.y+b.h,hot?P.LT:P.CR,hot?P.NV:P.K1,hot?P.G1:-1);
 centerPlate(g,c,b,maxed?"sk_max":!gate?"sk_lock":can?"sk_up":"sk_upx");
}
// ---- 画面全体（地図・札・上の帯）。panX・panY: 地図の中心（世界）・whole: 全体の縮小・ms: 画面が出てからの時間（点滅）・buyMs: 買ってからの時間（無ければ -1）
inline void treeBody(Surface&g,const Ctx&c,const chaos::Game&gm,int panX,int panY,bool whole,int sel,uint32_t ms,int buyMs,bool round){
 const Pal&P=pal();const TGeo G=tgeo(round);const TCam cam=camOf(G,panX,panY,whole);
 if(!round){header(g);box(g,G.back.x,G.back.y,G.back.x+G.back.w,G.back.y+G.back.h,P.CR,P.K1);T(g,c,"sh_back",G.back.x+6,G.back.y+3);
  coinChip(g,c,G.coins,gm.permanent.coins,0);
  box(g,G.all.x,G.all.y,G.all.x+G.all.w,G.all.y+G.all.h,whole?P.LT:P.CR,whole?P.NV:P.K1);centerPlate(g,c,G.all,whole?"sk_near":"sk_all");}
 else{T(g,c,"sk_title",233,14,1);coinChip(g,c,G.coins,gm.permanent.coins,0);}
 drawMap(g,c,gm,G,cam,sel,ms,buyMs);drawCard(g,c,gm,G,sel,round);
 if(round){box(g,G.back.x,G.back.y,G.back.x+G.back.w,G.back.y+G.back.h,P.CR,P.K1);centerPlate(g,c,G.back,"sh_back");
  box(g,G.all.x,G.all.y,G.all.x+G.all.w,G.all.y+G.all.h,whole?P.LT:P.CR,whole?P.NV:P.K1);centerPlate(g,c,G.all,whole?"sk_near":"sk_all");}
}
}
