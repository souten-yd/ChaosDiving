// 釣り（F1）の絵。CoreS3（320x240）と丸い画面（466x466）で同じ描き方を使い、配置（Lay）だけが違う。
// 決まり（落とす・引き上げ・弾く・強化）は include/chaos/fishing2.hpp と Game（game.hpp）。ここは読むだけ。触る場所は screen_hits(.hpp / _round.hpp) の fBack・fTree・fCast・fPrev・fNext・fBuy。
// 座標: 決まりは画面の画素と同じ大きさ（横 0..319・水面が深さ 0）。画面へは (vx, vy) を左上に足し、カメラ（針を追う）で縦へずらす。
// 素材: 魚の絵は札の表（spr_scr.cds）の if_aji・if_ika・if_tako・if_star（潜水と同じ絵）、水の中はコードで描く深さの段（ディザ）、水面の上の空は下地 scr_fish。
#pragma once
#include "screens_v3.h"
#include "chaos/screen_hits_round.hpp"
#include "chaos/fishing2.hpp"
namespace s3 {
namespace fview {
using namespace engine;namespace f2=chaos::fish2;using chaos::HitBox;
struct Lay{
 int vx,vy,vw,vh,skyH;bool round;int hudY;
 int cardX,cardY,cardW,cardH,cardRow0,cardPitch,cardExtra;   // 結果の札（cardExtra=札の下の段の行の高さ）
 HitBox back,tree,cast,prev,next,buy;
 int rowX,rowW,rowY0,rowH,rowPitch,titleY,goldY;bool twoLine;   // 強化の木の行
};
inline Lay core(){using namespace chaos::scr;return {0,0,320,240,66,false,4, 36,8,248,176,32,19,17, fBack,fTree,fCast,fPrev,fNext,fBuy, 6,308,32,22,24,8,0,false};}
inline Lay roundL(){using namespace chaos::scrr;return {73,56,320,346,96,true,64, 100,80,266,224,40,24,20, fBack,fTree,fCast,fPrev,fNext,fBuy, 93,280,96,32,36,66,40,true};}
inline void fbtn(Surface&g,const Ctx&c,const HitBox&b,const char*n,bool hot){   // screens2_v3.h の button と同じ見た目（hot=灯りの色の二重枠）
 const Pal&P=pal();box(g,b.x,b.y,b.x+b.w,b.y+b.h,hot?P.LT:P.CR,hot?P.NV:P.K1,hot?P.G1:-1);Frame f;if(plateFrame(c,n,f))blitPlate(g,c,f,b.x+(b.w-f.w)/2,b.y+(b.h-f.h)/2);
}
// ---- 水: 深さの段（B3 → K0）を 4x4 のディザで。行ごとに 4 画素の型を繰り返す（毎コマ描いても軽い）
// 天気と夜の水の色（暗さ k=0..256・霧は灰青へ寄せる）。嵐 ×0.74・夜 ×0.55・霧 25% 灰青
inline uint16_t dim16(uint16_t c,int k){int r=((c>>11)&31)*k>>8,gg=((c>>5)&63)*k>>8,b=(c&31)*k>>8;return uint16_t((r<<11)|(gg<<5)|b);}
inline uint16_t mix16(uint16_t a,uint16_t b,int t){int r=(((a>>11)&31)*(256-t)+((b>>11)&31)*t)>>8,gg=(((a>>5)&63)*(256-t)+((b>>5)&63)*t)>>8,bl=((a&31)*(256-t)+(b&31)*t)>>8;return uint16_t((r<<11)|(gg<<5)|bl);}
inline uint16_t waterTint(uint16_t c,int weather,bool night){
 if(weather==f2::WxHaze)c=mix16(c,hex(0x8FA3B8),64);
 if(weather==f2::WxStorm)c=dim16(c,190);
 if(night)c=dim16(c,140);
 return c;
}
inline void waterRows(Surface&g,const Lay&L,int camY,int weather=0,bool night=false){
 static const uint8_t B[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
 const Pal&P=pal();uint16_t ramp[5]={P.B3,P.B2,hex(0x12264F),P.K1,P.K0};for(auto&r:ramp)r=waterTint(r,weather,night);
 for(int y=0;y<g.h;y++){
  int d=y-L.vy+camY;if(d<0)continue;
  int pos=std::min(64,d*64/(f2::MaxDepth+20)),i=pos/16,fr=pos%16;uint16_t*r=g.row(y);
  uint16_t pat[4];for(int k=0;k<4;k++){uint16_t c=(i>=4)?ramp[4]:(B[y&3][k]<fr?ramp[i+1]:ramp[i]);pat[k]=g.swapped?swap16(c):c;}
  for(int x=0;x<g.w;x++)r[x]=pat[x&3];
 }
}
// 空と水面（下地 scr_fish の上 82 行）。動く下地（scenefx の沖・時間帯・天気）が開いていればそれで描く。無ければ静止画（下地が取れなければ単色）
inline void skyAndSurface(Surface&g,const Ctx&c,const Lay&L,int wy){
 const Pal&P=pal();const LayerView*V=c.bg?c.bg(BG_FISH,c.user):nullptr;
 const int top=wy-66,rows=82;namespace sx=chaos::scenefx;
 if(top+rows<=0)return;   // 空が画面の上へ流れ切った（針が深い）: 描かない
 const bool fx=c.fx&&c.fx->st&&c.fx->st->ready()&&c.fx->st->id==sx::S_FISH&&g.w>=(L.round?466:320)&&g.h>=(L.round?466:240);
 if(fx){
  if(top>0){sx::Win p;p.oy=top;p.y0=0;p.y1=1;p.plain=true;sx::draw(g,*c.fx->st,c.fx->env,c.fx->tMs,L.round,&p);   // 窓より上（丸い画面の空）は、動くものを除いた先頭の行をそのまま伸ばす
   if(top<g.h){uint16_t*r=g.row(top);if(L.vx>0){uint16_t a=r[L.vx],b=r[std::min(g.w-1,L.vx+319)];for(int x=0;x<L.vx;x++)r[x]=a;for(int x=L.vx+320;x<g.w;x++)r[x]=b;}}
   for(int y=0;y<std::min(top,g.h);y++)std::copy_n(g.row(std::min(top,g.h-1)),g.w,g.row(y));}
  sx::Win w;w.oy=top;w.y0=0;w.y1=rows;sx::draw(g,*c.fx->st,c.fx->env,c.fx->tMs,L.round,&w);}
 else{
  if(!(V&&V->w==320&&V->h==240&&!V->tiles)){fillRect(g,{0,0,g.w,std::max(0,std::min(g.h,wy))},P.B2);return;}
  Src s;s.px=V->px;s.alpha=V->alpha;s.stride=V->w;s.key=V->key;s.opaque=true;blitRegion(g,s,0,0,320,rows,L.vx,top);
 }
 const int y0=std::max(0,top),y1=std::min(g.h,top+rows);
 if(L.vx>0)for(int y=y0;y<y1;y++){uint16_t*r=g.row(y);uint16_t a=r[L.vx],b=r[std::min(g.w-1,L.vx+319)];for(int x=0;x<L.vx;x++)r[x]=a;for(int x=L.vx+320;x<g.w;x++)r[x]=b;}
 if(!fx&&y0>0&&y0<g.h)for(int y=0;y<y0;y++)std::copy_n(g.row(y0),g.w,g.row(y));   // 上端より上（丸い画面の空）は先頭の行をそのまま（動く沖のときは上で作った行）
}
inline void putA(Surface&g,const Ctx&c,const char*n,int cx,int cy,bool flip=false,unsigned ga=16){
 Frame f;if(!plateFrame(c,n,f))return;blitPlate(g,c,f,int(cx-f.w/2.0),int(cy-f.h/2.0),flip,ga);
}
inline void fishIcon(Surface&g,const Ctx&c,int kind,int cx,int cy,bool flip,unsigned ga=16){
 char nm[12];snprintf(nm,sizeof nm,"if_%s",kindKey(kind));putA(g,c,nm,cx,cy,flip,ga);
}
// 宝箱（光る箱）。frame で光が脈打つ。水の中・針・水面で同じ絵
inline void chestBox(Surface&g,int cx,int cy,unsigned frame){
 const Pal&P=pal();int pulse=int(frame%12);pulse=pulse<6?pulse:12-pulse;
 v3::disc(g,cx,cy,11+pulse/2,P.LT,3+pulse/2,true);   // 光の暈（加算）
 v3::rect(g,cx-8,cy-5,16,11,P.K0);v3::rect(g,cx-7,cy-4,14,9,P.G1);v3::rect(g,cx-7,cy-4,14,4,P.LT);v3::rect(g,cx-7,cy,14,1,P.K0);v3::rect(g,cx-1,cy-1,3,4,P.K0);v3::px(g,cx,cy,P.WH);
 if(frame%9<2){v3::rect(g,cx+6,cy-8,1,5,P.WH);v3::rect(g,cx+4,cy-6,5,1,P.WH);}   // きらめき
}
// 針に掛かった魚・水面で跳ねる魚の絵（宝箱は箱・光る魚は暈つき）
inline void hookedIcon(Surface&g,const Ctx&c,const f2::Hooked&h,int x,int y,bool flip,unsigned frame){
 if(h.chest){chestBox(g,x,y,frame);return;}
 if(h.glow)v3::disc(g,x,y,10,pal().C2,4,true);
 fishIcon(g,c,h.kind,x,y,flip);
}
// 魚 1 匹の絵（動きの癖ごとの飾りをコードで足す。大物は同じ絵を 2 つ並べて大きく・結晶ウニは水晶のかけら・回路エイは回路の尾・光る魚は暈）
inline void seaFishIcon(Surface&g,const Ctx&c,const f2::Session&s,const f2::SeaFish&f,int sx,int sy,unsigned frame){
 const Pal&P=pal();const bool flip=f.vx>0;
 if(f.chest){chestBox(g,sx,sy,frame);return;}
 switch(f2::Motion(f.motion)){
  case f2::Motion::Glow:v3::disc(g,sx,sy,12+int(frame/4%3),P.C2,4,true);v3::disc(g,sx,sy,7,P.WH,3,true);fishIcon(g,c,f.kind,sx,sy,flip);break;
  case f2::Motion::Urchin:{int t=int((s.tick+f.phase)%std::max<int>(8,f.period));
   if(t<5){int r=4+t*3;v3::circ(g,sx,sy,r,P.P3);}   // 現れる輪
   fishIcon(g,c,f.kind,sx,sy,flip);
   for(int q=0;q<4;q++){int dx=(q&1?1:-1)*11,dy=(q&2?1:-1)*7;v3::diamond(g,sx+dx,sy+dy,2,P.P3);v3::px(g,sx+dx,sy+dy,P.WH);}   // 結晶のとげ
   break;}
  case f2::Motion::Ray:{fishIcon(g,c,f.kind,sx,sy,flip);int d=flip?-1:1;v3::rect(g,sx+d*10-(d<0?8:0),sy+3,9,1,P.C1);v3::rect(g,sx+d*18-(d<0?3:0),sy+1,3,3,P.C2);v3::px(g,sx+d*19-(d<0?3:0),sy+2,P.WH);break;}   // 回路の尾
  case f2::Motion::Brute:fishIcon(g,c,f.kind,sx-7,sy,flip);fishIcon(g,c,f.kind,sx+7,sy,flip);v3::rect(g,sx-4,sy+8,8,1,P.WA);break;
  default:fishIcon(g,c,f.kind,sx,sy,flip);break;
 }
}
inline void hookShape(Surface&g,int x,int y){   // 針（J の形）。x,y は針先の少し上
 const Pal&P=pal();
 v3::rect(g,x,y-9,2,10,P.K0);v3::rect(g,x-4,y,6,2,P.K0);v3::rect(g,x-4,y-3,2,4,P.K0);
 v3::rect(g,x,y-8,1,9,P.WH);v3::rect(g,x-3,y,4,1,P.WH);v3::rect(g,x-3,y-2,1,3,P.WH);
}
// ---- 数をひとまとめに（画面の中央・上）
inline void hudChip(Surface&g,const Ctx&c,const Lay&L,const chaos::Game&gm){
 const Pal&P=pal();const auto&s=gm.fs;char d[8],k[12];snprintf(d,sizeof d,"%d",std::max(0,s.hy)/10);snprintf(k,sizeof k,"%d/%d",s.hookedCount,s.fx.catchCap);
 int wl=pw(c,"fs_deep"),wm=pw(c,"fs_m"),wc=pw(c,"fs_catch");int w=wl+4+numW(d)+2+wm+14+wc+4+numW(k)+12;int x=L.vx+L.vw/2-w/2,y=L.hudY;
 box(g,x,y,x+w,y+20,P.G1,P.K1);int xx=x+6;xx+=T(g,c,"fs_deep",xx,y+4)+4;xx+=snum(g,c,d,xx,y+4,'w')+2;xx+=T(g,c,"fs_m",xx,y+3)+14;xx+=T(g,c,"fs_catch",xx,y+4)+4;snum(g,c,k,xx,y+4,s.hookedCount>=s.fx.catchCap?'r':'g');
}
inline void goldChip(Surface&g,const Ctx&c,int cx,int y,uint64_t gold){
 const Pal&P=pal();int wl=pw(c,"fs_gold"),wn=shortW(c,gold);int w=wl+6+wn+12;int x=cx-w/2;
 box(g,x,y,x+w,y+20,P.G1,P.K1);T(g,c,"fs_gold",x+6,y+4);snumShort(g,c,gold,x+6+wl+6,y+4,'g');
}
// ---- 場面（水・魚・針）
inline void drawScene(Surface&g,const Ctx&c,const chaos::Game&gm,unsigned frame,const Lay&L,int camY){
 const Pal&P=pal();const auto&s=gm.fs;const int wy=L.vy-camY;   // 水面の画面の y
 waterRows(g,L,camY,gm.fishWeather(),gm.fishNight());skyAndSurface(g,c,L,wy);
 for(int i=0;i<14;i++){   // 水中のちり（ゆっくり上へ）
  int wx=(i*97+13)%320,wd=((i*173+40)-int(frame)*2%900+900*4)%900;int sy=L.vy+wd-camY+0;int sx=L.vx+wx;if(sy>wy+4)v3::px(g,sx,sy,P.B3,8);}
 const bool idle=s.phase==f2::Phase::Ready||s.phase==f2::Phase::Done;
 if(wy>-70)T(g,c,"i_pier",L.vx,wy-20);   // 桟橋（板の上面が水面）。カメラが下がると上へ流れる
 const int tipX=L.vx+90,tipY=wy-20;
 // 魚
 if(!idle)for(int i=0;i<s.fishCount;i++){const auto&f=s.fish[i];if(f.hooked||f.hidden)continue;int sy=L.vy+f.y-camY,sx=L.vx+f.x;if(sy<-20||sy>g.h+20)continue;
  seaFishIcon(g,c,s,f,sx,sy,frame);}
 // 針・糸・掛かった魚
 const int hsx=L.vx+s.hx,hsy=L.vy+s.hy-camY;
 if(!idle&&s.phase!=f2::Phase::Done){
  line(g,tipX,tipY,hsx,wy,P.CR);if(hsy>wy)v3::rect(g,hsx,wy,1,hsy-wy-9,P.CR);
  if(s.phase!=f2::Phase::Splash){
   v3::circ(g,hsx,hsy,s.fx.hookRadius+10,P.LT,3.f,float(frame%6),7);
   for(int i=0;i<s.hookedCount;i++){const auto&h=s.hooked[i];hookedIcon(g,c,h,hsx+h.ox,hsy+h.oy,(i&1)!=0,frame);}
  }
  hookShape(g,hsx,hsy);
 }
 if(idle)line(g,tipX,tipY,L.vx+f2::StartX,wy,P.CR);
 // 水面の跳ね上がり
 if(s.phase==f2::Phase::Splash||s.phase==f2::Phase::Done){
  for(int i=0;i<s.hookedCount;i++){const auto&h=s.hooked[i];int t=int(s.phaseTick)-h.launch;
   if(s.phase==f2::Phase::Done)continue;
   if(h.state==0){hookedIcon(g,c,h,hsx+h.ox,wy+h.oy/2,(i&1)!=0,frame);continue;}
   if(h.state==1){int hh=t*(f2::AirTicks-t)*90/((f2::AirTicks/2)*(f2::AirTicks/2));int x=hsx+(L.vx+h.sx-hsx)*t/f2::AirTicks;
    hookedIcon(g,c,h,x,wy-12-hh,(t&2)!=0,frame);if(h.chest)continue;}
   else{int k=int(s.phaseTick)-h.at;if(k<0||k>8)continue;int x=hsx+(L.vx+h.sx-hsx),y=h.state==2?wy-70-k*2:wy;
    if(h.state==2){int r=4+k*3;v3::circ(g,x,y,r,P.LT);v3::circ(g,x,y,std::max(1,r-4),P.WH,2.f,float(k));for(int q=0;q<4;q++){int dx=(q&1?1:-1)*(r+3),dy=(q&2?1:-1)*(r+3);v3::rect(g,x+dx,y+dy,2,2,P.CR);}
     snumShort(g,c,h.paid,x,y-24-k,'g',1);
     if(h.chest&&h.lootN){char q[8];snprintf(q,sizeof q,"+%d",int(h.lootN));int w=numW(q)+12;int lx=x-w/2,ly=wy-38-k;matIcon(g,h.lootKind,lx+4,ly+7);snum(g,c,q,lx+12,ly+3,'g');}}   // 宝箱が開く: 中身（素材か部品）が上がる
    else v3::circ(g,hsx+(h.sx-s.hx),wy,3+k*2,P.CR,2.f,0.f,8);}   // 落ちた: 水しぶきの輪
  }
 }
}
// 水面の合図（コンボ・タップの促し）と、操作の矢印
inline void drawCombo(Surface&g,const Ctx&c,const Lay&L,const chaos::Game&gm){
 const auto&s=gm.fs;const Pal&P=pal();
 if(s.phase==f2::Phase::Splash){
  if(s.combo>=2){char b[8];snprintf(b,sizeof b,"%d",s.combo);int w=int(std::strlen(b))*12+pw(c,"fs_combo")+8;int x=L.vx+L.vw/2-w/2;v3::num(g,*c.nv,b,x,L.hudY+30,s.combo>=8?'r':'g',0,true);T(g,c,"fs_combo",x+int(std::strlen(b))*12+8,L.hudY+44);}
  if(s.popped==0)T(g,c,"fs_h3",L.vx+L.vw/2,L.vy+L.vh-60,1);
 }else if(s.phase==f2::Phase::Drop||s.phase==f2::Phase::Reel){
  if(s.phaseTick<90)T(g,c,s.phase==f2::Phase::Drop?"fs_h1":"fs_h2",L.vx+L.vw/2,L.vy+L.vh-48,1);
  uint16_t l=s.dir<0?P.LT:P.H3,r=s.dir>0?P.LT:P.H3;int my=L.vy+L.vh/2;   // 左右の矢印（触っている側が光る）
  for(int i=0;i<6;i++){v3::rect(g,L.vx+10+i,my-6+i,1,12-2*i,l);v3::rect(g,L.vx+L.vw-11-i,my-6+i,1,12-2*i,r);}
 }
}
// ---- この海の残り・素材・天気の札
// 「この海の残り ○○万 匹」の札（中心 cx・上端 y）。0 のときは「釣り尽くした!」の札。戻りは高さ
inline int leftChip(Surface&g,const Ctx&c,int cx,int y,uint64_t left){
 const Pal&P=pal();
 if(left==0){int w=pw(c,"fs_empty")+16;box(g,cx-w/2,y,cx+w/2,y+20,P.LT,P.K1,P.G1);T(g,c,"fs_empty",cx,y+4,1);return 20;}
 int wl=pw(c,"fs_left"),wn=shortW(c,left),wk=pw(c,"fs_n");int w=wl+6+wn+3+wk+12;
 box(g,cx-w/2,y,cx+w/2,y+18,P.G1,P.K1);int x=cx-w/2+6;T(g,c,"fs_left",x,y+4);x+=wl+6;snumShort(g,c,left,x,y+3,'g');x+=wn+3;T(g,c,"fs_n",x,y+3);return 18;
}
inline const char* weatherNote(int wx){return wx==f2::WxStorm?"fw_storm":wx==f2::WxHaze?"fw_haze":wx==f2::WxRain?"fw_rain":nullptr;}
// ---- 結果の札
inline void drawCard(Surface&g,const Ctx&c,const Lay&L,const chaos::Game&gm){
 const Pal&P=pal();const auto&r=gm.lastFish;box(g,L.cardX,L.cardY,L.cardX+L.cardW,L.cardY+L.cardH,P.G1,P.K1,P.H1);
 T(g,c,"fs_res",L.cardX+L.cardW/2,L.cardY+8,1);
 if(!r.any()){T(g,c,"fs_none",L.cardX+L.cardW/2,L.cardY+L.cardH/2-6,1);leftChip(g,c,L.cardX+L.cardW/2,L.cardY+L.cardH-26,gm.fishSeaLeft());return;}
 const int lx=L.cardX+22,rx=L.cardX+L.cardW-22;int y=L.cardY+L.cardRow0;char b[16];
 auto row=[&](const char*lab){T(g,c,lab,lx,y);};
 row("fs_cnt");snprintf(b,sizeof b,"%u",unsigned(r.catches));{int wn=pw(c,"fs_n");T(g,c,"fs_n",rx-wn,y);snum(g,c,b,rx-wn-3,y,'w',2);}y+=L.cardPitch;
 row("fs_kinds");snprintf(b,sizeof b,"%u",unsigned(r.species));{int wn=pw(c,"fs_sp");T(g,c,"fs_sp",rx-wn,y);snum(g,c,b,rx-wn-3,y,'w',2);}y+=L.cardPitch;
 row("fs_amt");snumShort(g,c,r.coins,rx,y,'g',2);y+=L.cardPitch;
 row("fs_dep");snprintf(b,sizeof b,"%u",unsigned(r.deepest/10));{int wn=pw(c,"fs_m");T(g,c,"fs_m",rx-wn,y);snum(g,c,b,rx-wn-3,y,'w',2);}y+=L.cardPitch;
 row("fs_combo");snprintf(b,sizeof b,"%u",unsigned(r.bestCombo));snum(g,c,b,rx,y,r.bestCombo>=8?'r':'w',2);y+=L.cardPitch;
 // 札の下の段（入るだけ・優先順）: 釣り尽くした・宝箱の中身・新しい魚・この海の残り
 const bool wantRow[4]={gm.lastFishCleared,r.chests>0,gm.lastFishNew!=0,!gm.lastFishCleared};
 int ey=y+2;const int bottom=L.cardY+L.cardH-4;int cap=std::max(1,(bottom-ey)/L.cardExtra);
 for(int k=0;k<4&&cap>0;k++){
  if(!wantRow[k])continue;--cap;const int cx=L.cardX+L.cardW/2;
  if(k==0){T(g,c,"fs_cleared",cx,ey,1);}
  else if(k==1){T(g,c,"fs_chest",lx,ey+1);matCells(g,c,rx+4,ey,r.mats,int(r.parts),false);}
  else if(k==2){char n[8];snprintf(n,sizeof n,"%d",int(chaos::bitCount(gm.lastFishNew)));int w1=pw(c,"rr_fish"),wn=numW(n),w2=pw(c,"rr_kinds");int x=cx-(w1+4+wn+3+w2)/2;
   T(g,c,"rr_fish",x,ey+2);snum(g,c,n,x+w1+4,ey+2,'g');T(g,c,"rr_kinds",x+w1+4+wn+3,ey+2);}
  else{int wl=pw(c,"fs_left"),wn=shortW(c,gm.fishSeaLeft()),wk=pw(c,"fs_n");int w=wl+6+wn+3+wk;int x=cx-w/2;
   if(gm.fishSeaLeft()==0)T(g,c,"fs_empty",cx,ey,1);else{T(g,c,"fs_left",x,ey+2);x+=wl+6;snumShort(g,c,gm.fishSeaLeft(),x,ey+1,'g');x+=wn+3;T(g,c,"fs_n",x,ey+1);}}
  ey+=L.cardExtra;
 }
}
// ---- 強化の木（3 本の枝: 糸と針・市場・寄せ餌。◀▶ で切り替える）
inline bool canBuy(const chaos::Game&gm,int branch){uint8_t lv=gm.fishLevelOf(branch);return lv<f2::MaxLevel&&gm.permanent.fishGold>=f2::upgradeCost(branch,lv);}
inline void drawTree(Surface&g,const Ctx&c,const Lay&L,const chaos::Game&gm){
 const Pal&P=pal();int br=gm.fishBranch%f2::Branches;uint8_t lv=gm.fishLevelOf(br);
 static const char*const NM[3]={"ln","mn","bn"};static const char*const EF[3]={"le","me","be"};static const char*const TT[3]={"ft_l","ft_m","ft_b"};
 fillRect(g,g.bounds(),P.K0);
 if(L.round){for(int y=0;y<g.h;y++)for(int x=0;x<g.w;x++){int dx=x-233,dy=y-233;if(dx*dx+dy*dy>233*233)continue;if(((x/4+y/4)&1)==0&&y>40&&y<400)v3::px(g,x,y,P.K1);}}
 else for(int y=0;y<240;y+=4)v3::rect(g,0,y,320,1,P.K1);
 fbtn(g,c,L.prev,"j_prev",false);fbtn(g,c,L.next,"j_next",false);
 T(g,c,TT[br],L.vx+L.vw/2,L.titleY,1);
 for(int i=0;i<f2::Branches;i++){int dx=L.vx+L.vw/2+(i-1)*12;int dy=L.titleY+(L.round?26:19);v3::rect(g,dx-2,dy,5,4,i==br?P.LT:P.H3);}   // 何本目か
 if(L.round)goldChip(g,c,233,L.goldY,gm.permanent.fishGold);
 for(int i=0;i<f2::MaxLevel;i++){
  int x=L.rowX,y=L.rowY0+i*L.rowPitch,w=L.rowW,h=L.rowH;bool own=i<lv,next=i==lv;
  box(g,x,y,x+w,y+h,own?P.C1:next?P.LT:P.H2,own?P.K1:next?P.NV:P.K0,next?P.G1:-1);
  unsigned ga=own||next?16:8;char nm[8];
  char n[4];snprintf(n,sizeof n,"%d",i+1);snum(g,c,n,x+9,y+(h-11)/2,own?'w':next?'g':'w');
  snprintf(nm,sizeof nm,"%s%d",NM[br],i);Frame f;
  int ny=L.twoLine?y+2:y+(h-14)/2;
  if(plateFrame(c,nm,f)){blitPlate(g,c,f,x+26,ny,false,ga);int ex=L.twoLine?x+26:x+26+f.w+8;int ey=L.twoLine?y+17:y+(h-12)/2+1;
   snprintf(nm,sizeof nm,"%s%d",EF[br],i);Frame e;if(plateFrame(c,nm,e))blitPlate(g,c,e,ex,ey,false,ga);}
  if(own)T(g,c,"ft_own",x+w-8,y+(h-14)/2,2);
  else{uint64_t cost=f2::upgradeCost(br,i);snumShort(g,c,cost,x+w-8,y+(h-11)/2,next&&gm.permanent.fishGold>=cost?'g':'r',2);}
 }
 if(!L.round){goldChip(g,c,144,194+4,gm.permanent.fishGold);}
 bool maxed=lv>=f2::MaxLevel,can=canBuy(gm,br);
 fbtn(g,c,L.buy,maxed?"g_mx2":can?"ft_buy":"g_short",can);fbtn(g,c,L.back,"sh_back",false);
}
// ---- 入口
inline void draw(Surface&g,const Ctx&c,const chaos::Game&gm,unsigned frame,const Lay&L){
 const Pal&P=pal();const auto&s=gm.fs;
 if(gm.fishTree){drawTree(g,c,L,gm);return;}
 int camY=-L.skyH;
 if(s.phase==f2::Phase::Drop||s.phase==f2::Phase::Reel)camY=std::clamp(s.hy-L.vh*40/100,-L.skyH,f2::MaxDepth-L.vh+30);
 drawScene(g,c,gm,frame,L,camY);
 const bool idle=gm.fishIdle();
 if(idle){
  if(s.phase!=f2::Phase::Done){
   const int cx=L.vx+L.vw/2;const int tw=pw(c,"fs_pier");const int ty=L.round?L.vy+16:30;box(g,cx-tw/2-8,ty-4,cx+tw/2+8,ty+22,P.G1,P.K1);T(g,c,"fs_pier",cx,ty,1);
   goldChip(g,c,L.round?233:160,L.round?L.hudY-26:4,gm.permanent.fishGold);
   {int y=L.round?ty+32:ty+30;y+=leftChip(g,c,cx,y,gm.fishSeaLeft())+4;   // この海の残り・天気の札・素材
    if(const char*wn=weatherNote(gm.fishWeather())){T(g,c,wn,cx,y,1);y+=14;}
    if(gm.fishNight()){T(g,c,"fw_night",cx,y,1);y+=14;}
    matChip(g,c,cx,y+2,gm.permanent.mats,0);}
   T(g,c,"fs_h0",cx,L.round?L.vy+L.vh-110:150,1);
  }else drawCard(g,c,L,gm);
  bool afford=canBuy(gm,0)||canBuy(gm,1)||canBuy(gm,2);
  fbtn(g,c,L.back,"sh_back",false);fbtn(g,c,L.tree,"fs_tree",afford);fbtn(g,c,L.cast,s.phase==f2::Phase::Done?"fs_again":"fs_cast",true);
 }else{
  if(s.phase!=f2::Phase::Splash||s.hookedCount)hudChip(g,c,L,gm);
  drawCombo(g,c,L,gm);
 }
 (void)P;
}
}   // fview
}   // s3
