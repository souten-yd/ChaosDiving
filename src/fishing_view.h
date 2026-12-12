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
 HitBox back,tree,cast,prev,next,buy,away;
 int rowX,rowW,rowY0,rowH,rowPitch,titleY,goldY;bool twoLine;   // 強化の木の行
 int reqX,reqY,reqW;   // 星船の技術: 次の段に要る素材の札（左端・上端・幅）
};
inline Lay core(){using namespace chaos::scr;return {0,0,320,240,66,false,4, 36,8,248,176,32,19,17, fBack,fTree,fCast,fPrev,fNext,fBuy,fAway, 6,308,32,22,24,8,0,false, 6,175,308};}
inline Lay roundL(){using namespace chaos::scrr;return {73,56,320,346,96,true,64, 100,80,266,224,40,24,20, fBack,fTree,fCast,fPrev,fNext,fBuy,fAway, 93,280,96,32,34,66,40,true, 93,300,280};}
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
// ---- F3: 群れの塊の絵（描く魚は MaxFish まで。それを超える分は塊と数字で見せる）
inline int swarmKind(const f2::Session&s){int b=0;for(int k=1;k<4;k++)if(s.sweptKind[k]>s.sweptKind[b])b=k;return b;}
// 痺れた層の帯（電磁の網・重力の井戸・牽引光）。引き上げの始まりの SweepTicks コマの間、帯が光って稲妻が走る
constexpr int SweepTicks=20;
inline void sweepBand(Surface&g,const Ctx&c,const Lay&L,const f2::Session&s,int camY){
 const int t=int(s.tick)-int(s.sweepAt);if(t<0||t>=SweepTicks||s.sweepHi<=s.sweepLo)return;
 const Pal&P=pal();const int y0=std::max(0,L.vy+s.sweepLo-camY),y1=std::min(g.h,L.vy+s.sweepHi-camY);if(y1<=y0)return;
 const unsigned fade=t<4?9u:unsigned(std::max(2,9-(t-4)/2));   // 光は強く入ってゆっくり引く
 const int x0=L.vx,x1=std::min(g.w,L.vx+L.vw);
 for(int y=y0+((t&1)?1:0);y<y1;y+=4)v3::rect(g,x0,y,x1-x0,1,P.C2,fade);   // 走査線
 v3::rect(g,x0,y0,x1-x0,2,P.WH,fade+2);v3::rect(g,x0,std::max(y0,y1-2),x1-x0,2,P.WH,fade+2);   // 帯の上下の縁
 for(int k=0;k<4;k++){   // 稲妻 4 本（ジグザグ・コマごとに形が変わる）
  uint32_t h=f2::Session::hash2(uint32_t(s.sweepAt)+uint32_t(k)*977u,uint32_t(t/2));int x=x0+int(h%uint32_t(std::max(1,x1-x0)));int y=y0;
  while(y<y1){uint32_t q=f2::Session::hash2(h,uint32_t(y));int nx=std::clamp(x+int(q%21)-10,x0,x1-1),ny=std::min(y1,y+10+int(q%9));line(g,x,y,nx,ny,t&1?P.WH:P.LT);x=nx;y=ny;h=q;}}
}
// 群れの塊: 中心 (cx,cy)・半径 rad の雲に小さな魚が最大 icons 匹（掛けた魚の種類を混ぜる）。光る暈は加算で薄く
inline int swarmKindAt(const f2::Session&s,int i){for(int j=0;j<4;j++){int k=(i+j)&3;if(s.sweptKind[size_t(k)])return k;}return 0;}
inline void swarmCloud(Surface&g,const Ctx&c,const f2::Session&s,int cx,int cy,int icons,int rad,unsigned frame){
 const Pal&P=pal();v3::disc(g,cx,cy,rad+6,P.C2,3,true);v3::disc(g,cx,cy,rad/2+2,P.WH,2,true);
 for(int i=0;i<icons;i++){uint32_t h=f2::Session::hash2(uint32_t(i)*31u+uint32_t(s.sweepAt),0x51u);int dx=int(h%uint32_t(rad*3+1))-rad*3/2,dy=int((h>>10)%uint32_t(rad+1))-rad/2+((int(frame)+i)%6<3?0:1);
  if(dx*dx/6+dy*dy>rad*rad/2+8)continue;fishIcon(g,c,swarmKindAt(s,i),cx+dx,cy+dy,(h&1u)!=0);}
}
// 数が勢いよく増える（0 → v を p/n で。先に速く・あとでゆっくり）
inline uint64_t surge(uint64_t v,int p,int n){if(p<=0)return 0;if(p>=n)return v;const double q=double(n-p)/double(n);return v-uint64_t(double(v)*q*q*q);}
// 大きな数（字は大きい）。unit の札つき。x=左端。戻りは幅
inline int bigShortW(const Ctx&c,uint64_t v){auto sn=f2::shortNum(v);char n[8];snprintf(n,sizeof n,"fu_%d",sn.unit);return int(std::strlen(sn.text))*12+(sn.unit?pw(c,n)+2:0);}
inline int bigShort(Surface&g,const Ctx&c,uint64_t v,int x,int y,char col){
 auto sn=f2::shortNum(v);char n[8];snprintf(n,sizeof n,"fu_%d",sn.unit);const int tw=int(std::strlen(sn.text))*12;
 v3::num(g,*c.nv,sn.text,x,y,col,0,true);if(sn.unit)T(g,c,n,x+tw+2,y+6);return bigShortW(c,v);
}
// 群れの絵・数・稼ぎ。引き上げの間は塊が針に付いて上がり、水面で弾けて数が増える
inline void drawSwarm(Surface&g,const Ctx&c,const Lay&L,const f2::Session&s,int wy,int hsx,int hsy,unsigned frame){
 if(s.swarmN==0)return;const Pal&P=pal();
 int mag=0;for(uint64_t v=s.swarmN;v>=10;v/=10)++mag;   // 桁（群れの大きさ）
 const int rad=18+std::min(22,mag*4),icons=std::min(18,5+s.swarmSwept/3);
 if(s.phase==f2::Phase::Reel){swarmCloud(g,c,s,hsx,hsy+26,icons,rad,frame);return;}
 if(s.phase!=f2::Phase::Splash)return;
 const int pt=int(s.phaseTick),at=f2::Session::SwarmAt;
 if(pt<at){swarmCloud(g,c,s,hsx,wy+10-pt,icons,rad,frame);return;}   // 水面へ上がる
 const int k=pt-at,air=f2::AirTicks;
 if(k<air){   // 弾ける: 魚が四方へ跳ね上がって落ちる・輪が広がる
  v3::circ(g,hsx,wy,6+k*5,P.LT,3.f,float(k));v3::circ(g,hsx,wy,3+k*3,P.WH,2.f,float(k));
  for(int i=0;i<icons;i++){uint32_t h=f2::Session::hash2(uint32_t(i)*31u+uint32_t(s.sweepAt),0x77u);int vx=int(h%41)-20,top=14+int((h>>8)%28);int x=hsx+vx*k/4,hh=k*(air-k)*top/((air/2)*(air/2));fishIcon(g,c,swarmKindAt(s,i),x,wy-6-hh,(h&1u)!=0);}
 }
 {const uint64_t shown=surge(s.swarmN,k,f2::Session::SwarmTicks);const int cx=L.vx+L.vw/2,ny=wy+34,wk=pw(c,"fs_n");
  const int tw=bigShortW(c,s.swarmN)+5+wk,bw=std::max(tw,shortW(c,s.swarmCoins))/2+14,x0=cx-tw/2;   // 箱と匹の位置は最終の数に合わせる（増える間も動かない）
  box(g,cx-bw,ny-8,cx+bw,ny+44,P.G1,P.K1);bigShort(g,c,shown,x0,ny,k<f2::Session::SwarmTicks?'g':'w');T(g,c,"fs_n",x0+tw-wk,ny+6);
  if(k>=f2::Session::SwarmTicks/2){const int half=f2::Session::SwarmTicks/2;uint64_t cv=surge(s.swarmCoins,k-half,half);snumShort(g,c,cv,cx,ny+28,'g',1);}}
}
// 名前の札（電磁の網! など）。引き上げの始まりに上へ
inline void sweepBanner(Surface&g,const Ctx&c,const Lay&L,const f2::Session&s){
 const int t=int(s.tick)-int(s.sweepAt);if(s.swarmN==0||t<0||t>=SweepTicks+16)return;
 const char*n=s.fx.starLevel>=6?"fx_beam":s.fx.starLevel>=5?"fx_well":"fx_net";const int w=pw(c,n)+20,cx=L.vx+L.vw/2,y=L.round?L.vy+34:34;
 box(g,cx-w/2,y-4,cx+w/2,y+22,pal().LT,pal().K1,pal().G1);T(g,c,n,cx,y,1);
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
 if(s.phase==f2::Phase::Reel)sweepBand(g,c,L,s,camY);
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
 if(s.phase==f2::Phase::Reel||s.phase==f2::Phase::Splash)drawSwarm(g,c,L,s,wy,hsx,hsy,frame);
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
 row("fs_cnt");{int wn=pw(c,"fs_n");T(g,c,"fs_n",rx-wn,y);snumShort(g,c,r.swarm?uint64_t(r.fish):uint64_t(r.catches),rx-wn-3-shortW(c,r.swarm?uint64_t(r.fish):uint64_t(r.catches)),y,'w');}y+=L.cardPitch;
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
// ---- 強化の木（4 本の枝: 糸と針・市場・寄せ餌・星船の技術。◀▶ で切り替える）
inline bool canBuy(const chaos::Game&gm,int branch){return gm.fishCanBuy(branch);}
// 星船の技術の次の段に要るもの（素材 4 種と部品）。足りないものは赤
inline void needStrip(Surface&g,const Ctx&c,const Lay&L,const chaos::Game&gm,int lv){
 const Pal&P=pal();const auto&n=f2::kStarNeed[lv];const int x0=L.reqX,y=L.reqY,w=L.reqW;box(g,x0,y,x0+w,y+14,P.G1,P.K1);T(g,c,"fs_need",x0+6,y+2);
 int x=x0+w-4;
 for(int i=4;i>=0;i--){int need=i==4?int(n.parts):int(n.mats[size_t(i)]);if(!need)continue;int have=i==4?int(gm.permanent.parts):int(gm.permanent.mats[size_t(i)]);char b[8];snprintf(b,sizeof b,"%d",need);int cw=9+3+numW(b)+7;x-=cw;matIcon(g,i,x+4,y+7);snum(g,c,b,x+13,y+2,have>=need?'w':'r');}
}
inline void drawTree(Surface&g,const Ctx&c,const Lay&L,const chaos::Game&gm){
 const Pal&P=pal();int br=gm.fishBranch%f2::Branches;uint8_t lv=gm.fishLevelOf(br);
 static const char*const NM[4]={"ln","mn","bn","sn"};static const char*const EF[4]={"le","me","be","se"};static const char*const TT[4]={"ft_l","ft_m","ft_b","ft_s"};
 fillRect(g,g.bounds(),P.K0);
 if(L.round){for(int y=0;y<g.h;y++)for(int x=0;x<g.w;x++){int dx=x-233,dy=y-233;if(dx*dx+dy*dy>233*233)continue;if(((x/4+y/4)&1)==0&&y>40&&y<400)v3::px(g,x,y,P.K1);}}
 else for(int y=0;y<240;y+=4)v3::rect(g,0,y,320,1,P.K1);
 fbtn(g,c,L.prev,"j_prev",false);fbtn(g,c,L.next,"j_next",false);
 T(g,c,TT[br],L.vx+L.vw/2,L.titleY,1);
 for(int i=0;i<f2::Branches;i++){int dx=L.vx+L.vw/2+(i*2-(f2::Branches-1))*6;int dy=L.titleY+(L.round?26:19);v3::rect(g,dx-2,dy,5,4,i==br?P.LT:P.H3);}   // 何本目か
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
 if(br==3&&lv<f2::MaxLevel)needStrip(g,c,L,gm,lv);
 bool maxed=lv>=f2::MaxLevel,can=canBuy(gm,br);
 fbtn(g,c,L.buy,maxed?"g_mx2":can?"ft_buy":"g_short",can);fbtn(g,c,L.back,"sh_back",false);
}
// ---- 留守の間の釣果の札（ウキの群れ）。受け取る（fAway）か、そのまま投げる（投げると受け取る）
inline void drawAway(Surface&g,const Ctx&c,const Lay&L,const chaos::Game&gm){
 const Pal&P=pal();const auto&p=gm.permanent;box(g,L.cardX,L.cardY,L.cardX+L.cardW,L.cardY+L.cardH,P.G1,P.K1,P.H1);
 const int cx=L.cardX+L.cardW/2,lx=L.cardX+22,rx=L.cardX+L.cardW-22;int y=L.cardY+L.cardRow0;
 T(g,c,"fs_away",cx,L.cardY+8,1);
 {const uint64_t v=p.fishAwayFish;const int wn=pw(c,"fs_n");T(g,c,"fs_cnt",lx,y);T(g,c,"fs_n",rx-wn,y);snumShort(g,c,v,rx-wn-3-shortW(c,v),y,'w');}y+=L.cardPitch;
 T(g,c,"fs_amt",lx,y);snumShort(g,c,p.fishAwayCoins,rx-shortW(c,p.fishAwayCoins),y,'g');y+=L.cardPitch;
 leftChip(g,c,cx,y+4,gm.fishSeaLeft());
 fbtn(g,c,L.away,"fs_got",true);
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
   const int cx=L.vx+L.vw/2;const int tw=pw(c,"fs_pier");const int ty=L.round?L.vy+16:30;if(!gm.awayPending()){box(g,cx-tw/2-8,ty-4,cx+tw/2+8,ty+22,P.G1,P.K1);T(g,c,"fs_pier",cx,ty,1);}
   if(!gm.awayPending())goldChip(g,c,L.round?233:160,L.round?L.hudY-26:4,gm.permanent.fishGold);
   if(gm.awayPending())drawAway(g,c,L,gm);
   else{int y=L.round?ty+32:ty+30;y+=leftChip(g,c,cx,y,gm.fishSeaLeft())+4;   // この海の残り・天気の札・素材
    if(const char*wn=weatherNote(gm.fishWeather())){T(g,c,wn,cx,y,1);y+=14;}
    if(gm.fishNight()){T(g,c,"fw_night",cx,y,1);y+=14;}
    matChip(g,c,cx,y+2,gm.permanent.mats,0);}
   if(!gm.awayPending())T(g,c,"fs_h0",cx,L.round?L.vy+L.vh-110:150,1);
  }else drawCard(g,c,L,gm);
  bool afford=canBuy(gm,0)||canBuy(gm,1)||canBuy(gm,2)||canBuy(gm,3);
  fbtn(g,c,L.back,"sh_back",false);fbtn(g,c,L.tree,"fs_tree",afford);fbtn(g,c,L.cast,s.phase==f2::Phase::Done?"fs_again":"fs_cast",true);
 }else{
  if(s.phase!=f2::Phase::Splash||s.hookedCount)hudChip(g,c,L,gm);
  drawCombo(g,c,L,gm);sweepBanner(g,c,L,s);
 }
 (void)P;
}
}   // fview
}   // s3
