// 遺棄船「白鳥丸」（スペシャルダンジョン D1）の船内の景色: 奥の壁（視差 2 枚）・部屋ごとの影・核の鼓動に合わせて明滅する光・非常灯の明かり・入口の船体の縁光。
// 決まり（当たり・仕掛け・報酬）には一切かかわらない見た目だけの層。dive3_view.h の中から読み込む（px・rect・spr・glow・Scenery を使う）。
// 作り:
//  奥の壁（視差 0.55）… 外板の条（横の継ぎ目・32px ごとに 1px ずつ傾く＝船が傾いている）・肋材（88px ごと）・奥の甲板の線・丸窓・錆の垂れ・苔・垂れた配線。
//                         その上に部屋ごとの影（船倉＝荷の網と樽・コンテナ群＝積まれたコンテナと番号・機関室＝機関と槽と配管と計器・艦橋＝割れた窓の外の海と遠い核の光・舵輪・計器盤）。
//  手前の柱（視差 0.8）… 暗い支柱。奥の壁より速く動いて奥行きを作る。
//  光（暗さの後）      … 計器・表示灯・核に同調した機関の窓。岩（船体）の上には置かない。全部が同じ鼓動（coreBeat）で明滅する。
//  非常灯の明かり      … 暗さをかける前の画素を円の分だけ取っておき、暗さの後に Bayer の網目で戻す（円の中だけ質感が見える。読み書きは灯 1 つにつき 4 千画素ほど）。
// 計算量（ESP32-S3）: 壁は矩形の塗り（1 画面ぶん＋条と肋材の細い矩形 300 個ほど）。半透明の重ねは光のにじみだけ。部屋は 1 画面に 1〜2 つ（部屋の境で切って描く）。
#pragma once
namespace v3 {
inline void text5(Surface&s,int x,int y,const char*t,uint16_t c);
constexpr float SHIP_PAR=.55f,SHIP_PAR_NEAR=.8f;
// 奥の壁の色の段（暗→明）。手前の船体（錆の茶）より暗く冷たい。tools/make_dive_deco.py の SB と同じ
inline uint16_t sbc(int i){static const uint16_t t[6]={rgb565(8,11,22),rgb565(13,18,33),rgb565(20,27,47),rgb565(29,39,63),rgb565(42,55,84),rgb565(60,76,108)};return t[i<0?0:i>5?5:i];}
// 部屋ごとの壁の色（地・暗い板・明るい板・甲板）と、奥の甲板の線の行（世界の行）・傾きの向き
struct ShipRoomDef{uint8_t wall[3],lo[3],hi[3],deck[3];float deckRow;int8_t tilt;};
static const ShipRoomDef kShipRoom[SHIP_ROOMS]={
 {{17,23,41},{13,18,33},{22,30,52},{8,11,22},25.7f,1},     // 船倉
 {{12,16,30},{9,12,24},{16,22,40},{6,8,17},25.8f,-1},      // コンテナ群（暗い）
 {{20,21,40},{15,15,30},{27,28,52},{9,9,20},25.8f,1},      // 機関室（わずかに紫）
 {{20,29,52},{15,22,41},{26,37,64},{10,14,28},20.8f,-1},   // 艦橋（窓の光で青い）
};
// Bayer の網目で色を置く（書き込みだけ）。lvl 0..16
inline void ditherRect(Surface&g,int x,int y,int w,int h,uint16_t c,int lvl){
 if(lvl<=0)return;Rect r=Rect::intersect({x,y,w,h},g.bounds());if(r.empty())return;const uint16_t v=g.swapped?swap16(c):c;
 for(int j=r.y;j<r.y+r.h;j++){const uint8_t*b=dive3::kBayer4[j&3];uint16_t*row=g.row(j);for(int i=r.x;i<r.x+r.w;i++)if(b[i&3]<lvl)row[i]=v;}
}
// ---- 奥の壁（1 部屋ぶん）。g: その部屋の列だけに切った面（左端が画面の xa）・ax,ay: カメラの中心（部屋の中の座標 px）・W,H: 画面の大きさ
// 光は S.sl へ「画面の座標」で積む（暗さの後に drawShipGlow が置く）
inline void drawShipRoom(Surface&g,Scenery&S,int room,float tm,float ax,float ay,int W,int H,int xa){
 if(room<0||room>=SHIP_ROOMS)room=room<0?0:SHIP_ROOMS-1;
 const ShipRoomDef&D=kShipRoom[room];const float p=SHIP_PAR;const float beat=coreBeat(tm);
 const int ox=int(std::floor(ax*p))-W/2+xa,oy=int(std::floor(ay*p))-H/2;   // 奥の壁の座標 (u,v) の、この面の左上
 const int dir=D.tilt;auto tiltU=[&](int u){return dir*fdiv(u,32);};
 const uint16_t cw=rgb565(D.wall[0],D.wall[1],D.wall[2]),clo=rgb565(D.lo[0],D.lo[1],D.lo[2]),chi=rgb565(D.hi[0],D.hi[1],D.hi[2]),cdk=rgb565(D.deck[0],D.deck[1],D.deck[2]);
 const uint16_t seamD=rgb565(D.lo[0]*2/3,D.lo[1]*2/3,D.lo[2]*2/3),seamL=rgb565(D.hi[0]+8,D.hi[1]+10,D.hi[2]+14);
 auto hint=[&](int x,int y,int w,int h){if(S.nhint<SHIP_HINTS&&x<g.w&&x+w>0&&y<g.h&&y+h>0)S.hint[S.nhint++]={int16_t(x+xa),int16_t(y),int16_t(w),int16_t(h)};};
 auto light=[&](int x,int y,uint16_t c,int r,int a){if(S.nsl<SHIP_LIGHTS&&x>=-r&&x<g.w+r&&y>=-r&&y<g.h+r)S.sl[S.nsl++]={int16_t(x+xa),int16_t(y),c,uint8_t(r),uint8_t(a)};};
 const int deckV=int(D.deckRow*TILE*p);
 auto deckY=[&](int u){return deckV+tiltU(u)-oy;};                        // 奥の甲板の線の画面の y（u の所）
 auto U=[&](float lc){return int(lc*TILE*p);};auto V_=[&](float lr){return int(lr*TILE*p);};
 fillRect(g,g.bounds(),cw);
 // 艦橋: 窓の外の海（壁より先に。窓の帯の中だけに描き、後から窓の桟と壁で囲む）
 const int winU0=U(7.f),winU1=U(36.f),winV0=V_(10.4f),winV1=V_(14.6f);
 if(room==3){
  const int wy0=winV0-oy-4,wy1=winV1-oy+6,wx0=std::max(0,winU0-ox),wx1=std::min(g.w,winU1-ox),y0=std::max(0,wy0),y1=std::min(g.h,wy1);
  if(wx1>wx0&&y1>y0){
   Surface w(g.row(y0)+wx0,wx1-wx0,y1-y0,g.swapped,g.stride);const int sx0=wx0,sy0=y0;   // 窓の帯だけの面
   const int bh=wy1-wy0;fillRect(w,{0,wy0-sy0,w.w,bh*2/5},rgb565(0x15,0x34,0x66));fillRect(w,{0,wy0-sy0+bh*2/5,w.w,bh-bh*2/5},rgb565(0x10,0x26,0x50));
   ditherRect(w,0,wy0-sy0+bh*2/5-6,w.w,6,rgb565(0x10,0x26,0x50),8);ditherRect(w,0,wy0-sy0+bh*3/4,w.w,bh,rgb565(0x0B,0x17,0x32),7);
   // 遠くの岩の影（視差 0.3）と、遠い星船の核の光（鼓動で明滅する。光の柱が上へ伸びる）
   const float pf=.3f;const int fx=int(std::floor(ax*pf)),fyb=wy1-sy0-int((ay-13.f*TILE)*.08f);
   for(int i=fdiv(fx-W/2,8);i<=fdiv(fx+W/2,8)+1;i++){const uint32_t h=sh2(uint32_t(i+9000),77u);const int hgt=10+int(h%22u)+((h>>8)%5==0?18:0),x=i*8-fx+W/2-xa-sx0;
    fillRect(w,{x,fyb-hgt,8,hgt+40},rgb565(0x0B,0x1A,0x3C));fillRect(w,{x,fyb-hgt,8,1},rgb565(0x12,0x2A,0x58));}
   const int kx=int(30.f*TILE*pf)-fx+W/2-xa-sx0,ky=fyb-34;const uint16_t P2c=C_P2();
   for(int q=0;q<70;q+=2)ditherRect(w,kx-1-(q>40?1:0),ky-8-q,3+(q>40?2:0),2,rgb565(0x4A,0x34,0x9A),std::max(1,int((6.f+5.f*beat)*(1.f-q/70.f))));
   glow(w,kx,ky,int(13+7*beat),P2c,.07f+.05f*beat);disc(w,kx,ky,3,P2c);disc(w,kx,ky,1,col().w);px(w,kx-5,ky,col().s);px(w,kx+5,ky,col().s);px(w,kx,ky-5,col().s);px(w,kx,ky+5,col().s);
   for(int i=0;i<7;i++){const int qx=int(pmodf(float(i*53)+tm*(3.f+i%3)-ax*.4f,float(W+40)))-20-sx0-xa,qy=wy0-sy0+8+(i*29)%std::max(8,bh-16);   // 窓の外を横切る小魚の影
    fillRect(w,{qx,qy,4,2},rgb565(0x1E,0x50,0x8C));fillRect(w,{qx-2,qy-1+int(int(tm*4+i)&1),2,3},rgb565(0x1E,0x50,0x8C));}
  }
 }
 // 外板: 条（40px ごとの横の継ぎ目・32px ごとに 1px 傾く）・板ごとの濃淡・縦の継ぎ目・鋲
 for(int j=fdiv(ox,32);j<=fdiv(ox+g.w-1,32);j++){
  const int ty=tiltU(j*32),x=j*32-ox;
  for(int k=fdiv(oy-ty,40);k<=fdiv(oy+g.h-1-ty,40);k++){
   const int y=k*40+ty-oy;const uint32_t h=sh2(uint32_t(j+room*4099+70000),uint32_t(k+500));
   if(room==3&&k*40+40>winV0-8&&k*40<winV1+8&&j*32+32>winU0&&j*32<winU1)continue;      // 窓の帯は後で
   if(h%100<34u)fillRect(g,{x,y+2,32,38},(h>>8)&1?clo:chi);
   fillRect(g,{x,y,32,1},seamD);fillRect(g,{x,y+1,32,1},seamL);
   if((h>>10)%5<2){const int jx=x+4+int((h>>13)%24u);fillRect(g,{jx,y+2,1,38},seamD);fillRect(g,{jx+1,y+2,1,38},(h>>8)&1&&h%100<34u?cw:chi);}
   for(int q=3;q<32;q+=8)px(g,x+q,y+4,seamL);
  }
 }
 // 壁の汚れ（96x80 の升に 1 つ）: 丸窓・錆の垂れ・苔・垂れた配線
 const uint16_t rust1=rgb565(62,40,40),rust2=rgb565(40,28,34),moss=rgb565(24,74,76),mossL=rgb565(38,110,100);
 for(int cvv=fdiv(oy-40,80);cvv<=fdiv(oy+g.h,80);cvv++)for(int cu=fdiv(ox-70,96);cu<=fdiv(ox+g.w,96);cu++){
  const uint32_t h=sh2(uint32_t(cu+room*977+30000),uint32_t(cvv+31));const int u=cu*96+8+int((h>>8)%60u),v=cvv*80+10+int((h>>16)%50u),x=u-ox,y=v+tiltU(u)-oy;
  if(room==3&&v>winV0-30&&v<winV1+12)continue;
  if(y+40>=deckY(u))continue;
  switch(h%9){
   case 0:if(room==0||room==2){spr(g,S.sbk[SBK_PORT],0,float(x+12),float(y+12));for(int q=0;q<9;q++)px(g,x+10+(q&1),y+24+q,q<5?rust1:rust2);}break;
   case 1:case 2:case 3:{fillRect(g,{x,y,5+int(h>>20)%4,2},rust1);fillRect(g,{x+1,y+2,3,1},rust2);const int L=10+int((h>>22)%26u);
    for(int q=0;q<L;q++){if(q>L*2/3&&(q&1))continue;px(g,x+1+((h>>4)&1),y+3+q,q<L/2?rust1:rust2);if(q<L/3)px(g,x+3,y+3+q,rust2);}}break;
   case 4:case 5:for(int q=0;q<9;q++){const uint32_t m=sh2(h,uint32_t(q));px(g,x+int(m%14u),y+int((m>>8)%9u),(m>>16)&1?moss:mossL);if((m>>17)&1)px(g,x+int(m%14u),y+1+int((m>>8)%9u),moss);}break;
   case 6:{const int L=50+int((h>>20)%30u);for(int q=0;q<=L;q+=1){const float t=float(q)/L;const int yy=y+int(4.f*t+(14.f+float((h>>5)&7))*4.f*t*(1.f-t));px(g,x+q,yy,sbc(0));if(q%7==3)px(g,x+q,yy+1,sbc(3));}}break;   // 垂れた配線
   default:break;}
 }
 // 肋材（88px ごと・壁と直角に傾く）: 左の縁が明るく右が暗い・軽め穴・右に落ちる影
 for(int i=fdiv(ox-16,88);i<=fdiv(ox+g.w+40,88);i++){
  for(int m=fdiv(oy,32);m<=fdiv(oy+g.h-1,32);m++){
   const int u=i*88+20-dir*m,x=u-ox,y=m*32-oy;
   if(room==3&&m*32+32>winV0-6&&m*32<winV1+6)continue;
   fillRect(g,{x+8,y,3,32},clo);fillRect(g,{x,y,8,32},sbc(3));fillRect(g,{x,y,1,32},sbc(4));hint(x,y,1,32);fillRect(g,{x+6,y,2,32},sbc(2));
   if((m&1)==0){fillRect(g,{x+2,y+11,3,9},sbc(1));fillRect(g,{x+2,y+20,3,1},sbc(4));}px(g,x+3,y+3,sbc(5));px(g,x+3,y+27,sbc(5));
  }
 }
 // 部屋ごとの影（甲板の線より先に描いて、足元を甲板が隠す）
 auto prop=[&](int k,float lc,bool flip=false,int dy=0){const int u=U(lc);spr(g,S.sbk[k],0,float(u-ox),float(deckY(u)+dy),flip);return Pt{float(u-ox),float(deckY(u)+dy)};};
 auto hang=[&](int k,float lc,float lr){const int u=U(lc);spr(g,S.sbk[k],0,float(u-ox),float(V_(lr)+tiltU(u)-oy));};
 if(room==0){   // 船倉: 吊られた荷の網・積まれた樽と木箱・鉤
  hang(SBK_HOOK,3.5f,11.2f);hang(SBK_HOOK,15.5f,17.2f);hang(SBK_HOOK,26.f,12.2f);hang(SBK_HOOK,33.f,20.8f);
  prop(SBK_NET,8.f,false,-18);prop(SBK_STACK,14.f);prop(SBK_NET,21.f,true,-8);prop(SBK_STACK,29.5f,true);prop(SBK_NET,36.f,false,-22);prop(SBK_STACK,2.5f,true);
  {const int u=U(6.f);spr(g,S.sbk[SBK_STACK],0,float(u-ox),float(V_(16.9f)+tiltU(u)-oy));const int u2=U(29.f);spr(g,S.sbk[SBK_STACK],0,float(u2-ox),float(V_(13.9f)+tiltU(u2)-oy),true);}   // 上の船室・物置の荷
  light(U(11.f)-ox,V_(20.f)+tiltU(U(11.f))-oy,col().g,7,int(5+5*beat));light(U(25.f)-ox,V_(22.4f)+tiltU(U(25.f))-oy,col().g,7,int(5+5*beat));
 }else if(room==1){   // コンテナ群: 70px ごとの列に 0〜3 段。波板・扉の棒・番号・表示灯
  static const uint8_t kc[4][3]={{22,46,54},{54,30,32},{52,42,26},{28,34,56}};
  for(int i=fdiv(ox-70,70);i<=fdiv(ox+g.w,70);i++){
   const uint32_t h=sh2(uint32_t(i+52000),91u);const int n=int(h%7u)==0?0:2+int((h>>4)%5u),u=i*70,x=u-ox,by=deckY(u+33);
   for(int k=0;k<n;k++){
    const uint32_t hk=sh2(h,uint32_t(k+1));const uint8_t*c=kc[(hk>>3)&3];const int y=by-(k+1)*29,w=64+int((hk>>9)&3)-2,xo=x+int((hk>>12)%5u)-2;
    const uint16_t body=rgb565(c[0],c[1],c[2]),dk=rgb565(c[0]*2/3,c[1]*2/3,c[2]*2/3),lt=rgb565(c[0]+14,c[1]+16,c[2]+18);
    fillRect(g,{xo,y,w,28},body);for(int q=4;q<w-10;q+=4)fillRect(g,{xo+q,y+2,1,24},dk);
    fillRect(g,{xo,y,w,1},lt);fillRect(g,{xo,y,1,28},lt);hint(xo,y,w,1);fillRect(g,{xo,y+27,w,1},sbc(0));fillRect(g,{xo+w-1,y,1,28},dk);
    fillRect(g,{xo+w-9,y+2,1,24},lt);fillRect(g,{xo+w-5,y+2,1,24},lt);fillRect(g,{xo+w-8,y+12,3,3},dk);
    fillRect(g,{xo+8,y+8,27,11},body);char t[6];snprintf(t,sizeof t,"SW%02u",unsigned((hk>>16)%90u)+10u);text5(g,xo+10,y+10,t,rgb565(c[0]+44,c[1]+48,c[2]+52));
    if((hk>>20)%3==0){for(int q=0;q<12;q++)px(g,xo+14+int((hk>>22)%30u),y+1+q,q<6?rust1:rust2);}
    if((hk>>24)%3!=0)light(xo+w-3,y+5,(hk>>26)&1?col().g:col().t,0,((int(tm*.45f)+int(hk>>27))&3)?int(7+8*beat):2);   // 表示灯（冷凍コンテナ）
   }
  }
 }else if(room==2){   // 機関室: 天井の太い配管と立ち下がり・燃料の槽・機関（核に同調した窓が紫に脈打つ）・計器の盤
  const int pv=V_(14.3f);
  for(int j=fdiv(ox,32);j<=fdiv(ox+g.w-1,32);j++){const int x=j*32-ox,y=pv+tiltU(j*32)-oy;
   fillRect(g,{x,y,32,2},sbc(4));fillRect(g,{x,y+2,32,4},sbc(3));fillRect(g,{x,y+6,32,2},sbc(1));fillRect(g,{x,y+13,32,1},sbc(3));fillRect(g,{x,y+14,32,2},sbc(2));
   if(pmod(j,3)==0){fillRect(g,{x+10,y-1,4,10},sbc(4));fillRect(g,{x+13,y-1,1,10},sbc(1));}
   if(pmod(j,5)==2){const int dl=40+int(sh2(uint32_t(j+800),3u)%70u);fillRect(g,{x+18,y+8,4,dl},sbc(3));fillRect(g,{x+18,y+8,1,dl},sbc(4));fillRect(g,{x+21,y+8,1,dl},sbc(1));fillRect(g,{x+16,y+8+dl,8,3},sbc(4));}}
  {const int cv=V_(20.6f);   // 中 2 階の歩み板（格子の床と手すり）
   for(int j=fdiv(ox,32);j<=fdiv(ox+g.w-1,32);j++){const int x=j*32-ox,y=cv+tiltU(j*32)-oy;if(pmod(j,11)>=8)continue;
    fillRect(g,{x,y,32,1},sbc(5));fillRect(g,{x,y+1,32,3},sbc(3));fillRect(g,{x,y+4,32,1},sbc(0));for(int q=2;q<32;q+=4)fillRect(g,{x+q,y+1,1,3},sbc(1));
    fillRect(g,{x,y-14,32,1},sbc(4));fillRect(g,{x,y-7,32,1},sbc(2));fillRect(g,{x+15,y-14,2,14},sbc(3));if(pmod(j,4)==1)fillRect(g,{x+6,y+5,3,60},sbc(2));}}
  prop(SBK_TANK,4.5f);prop(SBK_TANK,7.2f,true);prop(SBK_TANK,33.f);
  const Pt e=prop(SBK_ENGINE,18.f);const int ex=int(e.x)-84,ey=int(e.y)-95;   // 絵の左上
  {const int lv=int(4+11*beat);ditherRect(g,ex+85,ey+67,14,12,rgb565(0x4A,0x34,0x9A),16);ditherRect(g,ex+85,ey+67,14,12,C_P2(),lv);for(int q=86;q<99;q+=4)fillRect(g,{ex+q,ey+67,1,12},sbc(0));}
  light(ex+92,ey+73,C_P2(),int(12+12*beat),int(6+10*beat));
  for(int i=0;i<6;i++)light(ex+41+i*17,ey+46,col().t,0,(int(tm*1.4f)%6)==i?16:int(3+5*beat));        // 気筒の表示灯（順に灯る）
  light(ex+153,ey+72,col().g,5,int(5+8*beat));
  const float pl[3][2]={{11.5f,19.5f},{25.5f,18.5f},{29.f,21.5f}};
  for(auto&q:pl){const int u=U(q[0]),x=u-ox,y=V_(q[1])+tiltU(u)-oy;spr(g,S.sbk[SBK_PANEL],0,float(x),float(y));
   for(int k=0;k<3;k++){const int gx=x-10+k*10,gy=y-5;const float a=-2.4f+1.6f*beat+k*.5f+std::sin(tm*.7f+k)*.2f;px(g,gx+int(std::lround(std::cos(a)*2)),gy+int(std::lround(std::sin(a)*2)),col().g);px(g,gx,gy,col().g);light(gx,gy,col().g,k==1?6:0,int(5+7*beat));}
   for(int k=0;k<6;k++)light(x-13+k*5,y+9,k%3==0?col().r:col().t,0,((int(tm*.5f)+k)&3)?int(4+6*beat):1);}
 }else{   // 艦橋: 窓の桟と割れた硝子・窓から差す光・計器盤・舵輪・船長の椅子
  const int wy0=winV0-oy,wy1=winV1-oy;
  for(int j=fdiv(ox,32);j<=fdiv(ox+g.w-1,32);j++){const int u=j*32,x=u-ox;if(u+32<=winU0||u>=winU1)continue;   // 上と下の枠
   fillRect(g,{x,wy0-8,32,4},sbc(3));fillRect(g,{x,wy0-4,32,1},sbc(5));fillRect(g,{x,wy0-3,32,3},sbc(1));fillRect(g,{x,wy1+2,32,2},sbc(5));fillRect(g,{x,wy1+4,32,5},sbc(3));fillRect(g,{x,wy1+9,32,2},sbc(1));}
  for(int i=fdiv(ox-12,76);i<=fdiv(ox+g.w,76);i++){const int u=i*76+winU0%76,x=u-ox;if(u<winU0-8||u>winU1)continue;const uint32_t h=sh2(uint32_t(i+6100),5u);
   fillRect(g,{x,wy0-3,9,wy1-wy0+6},sbc(2));fillRect(g,{x,wy0-3,1,wy1-wy0+6},sbc(4));fillRect(g,{x+7,wy0-3,2,wy1-wy0+6},sbc(0));   // 縦の桟
   const uint16_t gl=rgb565(0x4C,0x8C,0xC0),gl2=rgb565(0x2C,0x58,0x90);
   if(h%3!=0){   // 割れた硝子: 枠から伸びる破片と、ひびの線
    const int bx=x+12+int((h>>8)%30u);for(int q=0;q<14;q++){px(g,bx+q,wy0+q*2,gl);px(g,bx+q,wy0+q*2+1,gl2);if(q<9)px(g,bx+14-q,wy0+28+q*2,gl2);}
    for(int q=0;q<10;q++){fillRect(g,{x+9+q*3,wy1+1-std::max(0,6-std::abs(q-4)*2),3,std::max(1,6-std::abs(q-4)*2)},gl2);}
    for(int q=0;q<7;q++)px(g,x+50-q,wy0+3+q,gl);}
   else{for(int q=0;q<9;q++){px(g,x+16+q,wy0+6+q,gl2);px(g,x+17+q,wy0+6+q,rgb565(0x1E,0x50,0x8C));}}   // 残った硝子の反射
   // 窓から差す光（左下へ傾く Bayer の帯。甲板の線まで）
   const int dk=deckY(u+40);
   for(int y=wy1+11;y<std::min(g.h,dk);y++){if(y<0)continue;const int t=y-wy1,xs=x+14-t*2/5,lvl=std::max(0,int((3.f+1.2f*std::sin(tm*.5f+i))*(1.f-float(t)/float(std::max(1,dk-wy1)))+1.f));
    const uint8_t*b=dive3::kBayer4[y&3];uint16_t*row=g.row(y);const uint16_t v=g.swapped?swap16(rgb565(0x23,0x50,0x86)):rgb565(0x23,0x50,0x86);
    for(int xx=std::max(0,xs);xx<std::min(g.w,xs+50);xx++)if(b[xx&3]<lvl)row[xx]=v;}
  }
  prop(SBK_SEAT,11.f);const Pt c1=prop(SBK_CONSOLE,23.f);const Pt c2=prop(SBK_CONSOLE,31.5f,true);prop(SBK_HELM,17.f);
  for(const Pt*c:{&c1,&c2}){const int x0=int(c->x)-52,y0=int(c->y)-31;const bool fl=c==&c2;auto mx=[&](int q){return fl?103-q:q;};
   for(int k=0;k<3;k++)light(x0+mx(14+k*12),y0+15,col().g,k==0?6:0,int(5+8*beat));
   {const int sx=x0+(fl?103-67:48);if((int(tm*3.f)%7)!=0){fillRect(g,{sx+1,y0+13,18,5},rgb565(0x12,0x3C,0x50));fillRect(g,{sx+2,y0+14+int(tm*2)%3,10+int(tm*5)%6,1},col().t);}light(sx+9,y0+15,col().t,8,int(3+4*beat));}
   for(int k=0;k<5;k++)light(x0+mx(74+k*4),y0+14,k&1?col().r:col().s,0,((int(tm*.6f)+k)&3)?int(5+8*beat):1);}
 }
 // 奥の甲板（線から下。板の合わせ目が手前ほど広い）
 for(int j=fdiv(ox,32);j<=fdiv(ox+g.w-1,32);j++){const int x=j*32-ox,y=deckY(j*32);if(y>=g.h)continue;
  fillRect(g,{x,y-3,32,3},clo);fillRect(g,{x,y,32,g.h-y},cdk);fillRect(g,{x,y,32,1},sbc(4));hint(x,y,32,1);fillRect(g,{x,y+1,32,2},sbc(2));
  fillRect(g,{x,y+9,32,1},sbc(1));fillRect(g,{x,y+21,32,1},sbc(1));fillRect(g,{x,y+38,32,1},sbc(1));fillRect(g,{x,y+62,32,1},sbc(1));
  if(pmod(j,2))fillRect(g,{x+11,y+3,1,6},sbc(1));else fillRect(g,{x+20,y+10,1,11},sbc(1));}
 // 奥を横切る小魚の影（船倉と機関室。5 匹の小さな群れ）
 if(room==0||room==2)for(int i=0;i<5;i++){const float span=float(W+120);const int fxp=int(pmodf(float(i*23)+tm*9.f-ax*p,span))-60-xa,fyp=V_(D.deckRow-4.5f)-oy+(i*13)%22+int(std::lround(std::sin(tm*1.3f+i)*2.f));
  fillRect(g,{fxp,fyp,4,2},sbc(5));fillRect(g,{fxp-2,fyp-1+int(int(tm*5+i)&1),2,3},sbc(4));}
 // 手前の支柱（視差 0.8）: 暗い柱と腕木。奥の壁より速く動く
 {const float pn=SHIP_PAR_NEAR;const int oxn=int(std::floor(ax*pn))-W/2+xa,oyn=int(std::floor(ay*pn))-H/2;const uint16_t c0=rgb565(D.deck[0]*2/3,D.deck[1]*2/3,D.deck[2]*2/3+2),c1=rgb565(D.lo[0]+6,D.lo[1]+8,D.lo[2]+12);
  for(int i=fdiv(oxn-20,290);i<=fdiv(oxn+g.w+20,290);i++){const uint32_t h=sh2(uint32_t(i+room*131+400),17u);if(h%4==0)continue;const int x=i*290+60+int((h>>8)%160u)-oxn;
   fillRect(g,{x,0,11,g.h},c0);fillRect(g,{x,0,1,g.h},c1);fillRect(g,{x+3,0,1,g.h},c1);
   for(int m=fdiv(oyn,96);m<=fdiv(oyn+g.h,96);m++){const int y=m*96+30-oyn;fillRect(g,{x-4,y,19,4},c0);fillRect(g,{x-4,y,19,1},c1);px(g,x-2,y+2,c1);px(g,x+12,y+2,c1);}}}
}
// ---- 鳴き洞（D2）・旧・海洋研究所（D3）の奥の壁。遺棄船と同じ作り（視差 0.55 の奥の壁＋0.8 の手前の影・光は S.sl へ積む）。部屋ごとの色と形だけ違う
struct DunRoomDef{uint8_t wall[3],lo[3],hi[3];};
static const DunRoomDef kCaveRoom[SHIP_ROOMS]={{{26,22,34},{20,17,28},{36,30,46}},{{22,24,40},{17,19,33},{32,36,56}},{{14,26,40},{10,20,32},{22,40,58}},{{34,26,30},{26,20,24},{48,36,38}}};
static const DunRoomDef kLabRoom[SHIP_ROOMS]={{{18,32,44},{13,25,35},{28,48,62}},{{16,30,42},{11,23,33},{26,46,60}},{{12,22,32},{8,16,25},{20,36,48}},{{14,34,66},{10,26,52},{20,50,90}}};
inline void drawDunRoom(Surface&g,Scenery&S,int dun,int room,float tm,float ax,float ay,int W,int H,int xa){
 if(room<0||room>=SHIP_ROOMS)room=room<0?0:SHIP_ROOMS-1;
 const DunRoomDef&D=dun==1?kCaveRoom[room]:kLabRoom[room];const float p=SHIP_PAR;
 const int ox=int(std::floor(ax*p))-W/2+xa,oy=int(std::floor(ay*p))-H/2;
 const uint16_t cw=rgb565(D.wall[0],D.wall[1],D.wall[2]),clo=dun==1?rgb565(D.lo[0]*3/2,D.lo[1]*3/2,D.lo[2]*3/2):rgb565(D.lo[0],D.lo[1],D.lo[2]),chi=dun==1?rgb565(D.hi[0]*2,D.hi[1]*2,D.hi[2]*2):rgb565(D.hi[0],D.hi[1],D.hi[2]);   // 洞の岩は壁より明るい段で重ねる
 auto hint=[&](int x,int y,int w,int h){if(S.nhint<SHIP_HINTS&&x<g.w&&x+w>0&&y<g.h&&y+h>0)S.hint[S.nhint++]={int16_t(x+xa),int16_t(y),int16_t(w),int16_t(h)};};
 auto light=[&](int x,int y,uint16_t c,int r,int a){if(S.nsl<SHIP_LIGHTS&&x>=-r&&x<g.w+r&&y>=-r&&y<g.h+r)S.sl[S.nsl++]={int16_t(x+xa),int16_t(y),c,uint8_t(r),uint8_t(a)};};
 fillRect(g,g.bounds(),cw);const float beat=coreBeat(tm);
 if(dun==1){
  // 岩肌のまだら（16px の升ごとに明暗を網目で）→ 波打つ地層の筋 → 遠い岩柱と鍾乳石・石筍（視差 0.35）→ 近い岩柱と鍾乳石・石筍（0.55）→ 水晶の光
  {const int RH=28;for(int m=fdiv(oy,RH);m<=fdiv(oy+g.h,RH);m++)for(int q=0;q<3;q++){const uint32_t h=sh2(uint32_t(m*3+q+room*977),uint32_t(31+q));const int w=30+int(h%90u),x0=int((h>>8)%uint32_t(g.w+120))-60+((ox>>3)%7),y=m*RH+int((h>>20)%14u)-oy,hh=5+int((h>>4)%9u);
    ditherRect(g,x0,y,w,hh,(h>>16)&1?chi:clo,3+int((h>>12)%4u));ditherRect(g,x0+4,y+hh,w-8,2,(h>>16)&1?chi:clo,2);}}
  for(int m=fdiv(oy,46);m<=fdiv(oy+g.h,46);m++){const uint32_t h=sh2(uint32_t(m+room*77),5u);const int base=m*46+int(h%16u)-oy;const float ph=float(h&63)*.1f;
   for(int x=0;x<g.w;x+=8){const int y=base+int(3.f*std::sin(float(x+ox)*.045f+ph));fillRect(g,{x,y,8,2},clo);fillRect(g,{x,y+2,8,1},chi);if((h>>6)%3==0)ditherRect(g,x,y+3,8,5,clo,4);}}
  const int topV=int(2.f*TILE),botV=int(25.f*TILE);
  for(int layer=0;layer<2;layer++){
   const float pp=layer==0?.35f:p;const int ox2=int(std::floor(ax*pp))-W/2+xa,oy2=int(std::floor(ay*pp))-H/2;
   const uint16_t cf=layer==0?rgb565(D.lo[0]*3/4,D.lo[1]*3/4,D.lo[2]*3/4+1):rgb565(D.lo[0]*3/2+4,D.lo[1]*3/2+4,D.lo[2]*3/2+8),ce=layer==0?clo:chi;
   const int ceilY=int(float(topV)*pp)-oy2,floorY=int(float(botV)*pp)-oy2,SP=layer==0?70:56;
   for(int i=fdiv(ox2-30,SP);i<=fdiv(ox2+g.w+30,SP)+1;i++){const uint32_t h=sh2(uint32_t(i+room*313+layer*5000),11u);if(h%7==0)continue;
    const int x=i*SP+int(h%40u)-ox2,ww=9+int((h>>8)%12u),hh=22+int((h>>16)%52u);const bool up=(h>>24)%3==0;   // up: 石筍
    if((h>>28)%9==0){   // 岩柱: 天井から床まで（上下の端はふくらむ）
     const int cw=ww+6;fillRect(g,{x-cw/2,ceilY-10,cw,floorY-ceilY+20},cf);fillRect(g,{x-cw/2,ceilY-10,1,floorY-ceilY+20},ce);fillRect(g,{x-cw/2-3,ceilY-10,cw+6,10},cf);fillRect(g,{x-cw/2-3,floorY,cw+6,10},cf);
     if(layer==1)hint(x-cw/2,ceilY,1,floorY-ceilY);continue;}
    for(int k=0;k<hh;k+=2){const int w2=std::max(2,ww*(hh-k)/hh);const int yy=up?floorY-k:ceilY+k-2;fillRect(g,{x-w2/2,yy,w2,2},cf);if(w2>4)fillRect(g,{x-w2/2,yy,1,2},ce);}
    if(layer==1&&hh>40)hint(x-ww/2,up?floorY-hh:ceilY,ww,hh);}
   }
  // 手前の岩柱の影（視差 0.8）と、坑道の灯り・水晶の光
  {const float pn=SHIP_PAR_NEAR;const int oxn=int(std::floor(ax*pn))-W/2+xa;const uint16_t c0=rgb565(D.lo[0]*2/3,D.lo[1]*2/3,D.lo[2]*2/3+2);
   for(int i=fdiv(oxn-30,330);i<=fdiv(oxn+g.w+30,330);i++){const uint32_t h=sh2(uint32_t(i+room*131+400),17u);if(h%3==0)continue;const int x=i*330+60+int((h>>8)%180u)-oxn,w=18+int((h>>16)%18u);
    fillRect(g,{x,0,w,g.h},c0);fillRect(g,{x,0,1,g.h},clo);for(int y=fdiv(0,40);y<g.h;y+=40+int((h>>4)%3u)*8)fillRect(g,{x-3,y,w+6,3},c0);}}
  for(int i=fdiv(ox-30,96);i<=fdiv(ox+g.w+30,96);i++){const uint32_t h=sh2(uint32_t(i+room*17),3u);if(h%3)continue;const int x=i*96+int((h>>8)%60u)-ox,y=60+int((h>>14)%120u)-(oy>>2);
   const bool blue=room==1||room==2;light(x,y,blue?rgb565(90,200,230):rgb565(230,170,80),blue?14:10,int(8+6*(blue?beat:1.f)));hint(x-2,y-2,5,5);
   fillRect(g,{x-1,y-3,3,7},blue?rgb565(40,110,150):rgb565(150,100,40));fillRect(g,{x,y-5,1,11},blue?rgb565(110,210,240):rgb565(255,200,100));}
 }else{
  // タイルの壁（格子・窓の帯・横の配管・縦の柱）
  const int T=32;
  for(int m=fdiv(oy,T);m<=fdiv(oy+g.h,T);m++){const int y=m*T-oy;fillRect(g,{0,y,g.w,1},clo);}
  for(int n=fdiv(ox,T);n<=fdiv(ox+g.w,T);n++){const int x=n*T-ox;fillRect(g,{x,0,1,g.h},clo);}
  for(int m=fdiv(oy,T*5);m<=fdiv(oy+g.h,T*5);m++){const int y=m*T*5+T-oy;
   if(room==3){ // 沈んだ連絡橋: 壁が割れて外の海が見える
    fillRect(g,{0,y,g.w,T*2},rgb565(12,30,58));ditherRect(g,0,y+T,g.w,T,rgb565(8,20,42),8);fillRect(g,{0,y-3,g.w,3},chi);fillRect(g,{0,y+T*2,g.w,3},clo);
    for(int i=fdiv(ox-20,40);i<=fdiv(ox+g.w+20,40);i++){const uint32_t h=sh2(uint32_t(i+900),7u);if(h%3)continue;const int x=i*40+int(h%30u)-ox,hh=10+int((h>>8)%24u);fillRect(g,{x,y+T*2-hh,5,hh},rgb565(10,26,40));}
    continue;}
   fillRect(g,{0,y,g.w,T*2},clo);fillRect(g,{0,y,g.w,1},chi);fillRect(g,{0,y+T*2-1,g.w,1},chi);
   for(int n=fdiv(ox,48);n<=fdiv(ox+g.w,48);n++){const uint32_t h=sh2(uint32_t(n+room*57+m*13),21u);const int x=n*48+4-ox;const bool on=h%4==0;
    fillRect(g,{x,y+6,40,T*2-12},on?rgb565(16,56,64):rgb565(7,14,22));fillRect(g,{x,y+6,40,1},chi);
    if(on){light(x+20,y+T,rgb565(110,230,220),18,int(5+3*beat));}}}
  for(int m=fdiv(oy,T*5);m<=fdiv(oy+g.h,T*5);m++){const int y=m*T*5+T*3+8-oy;fillRect(g,{0,y,g.w,4},chi);fillRect(g,{0,y+4,g.w,2},clo);for(int n=fdiv(ox,96);n<=fdiv(ox+g.w,96);n++)fillRect(g,{n*96-ox,y-2,3,8},clo);hint(0,y,g.w,2);}
  {const float pn=SHIP_PAR_NEAR;const int oxn=int(std::floor(ax*pn))-W/2+xa;const uint16_t c0=rgb565(D.lo[0]*2/3,D.lo[1]*2/3,D.lo[2]*2/3+2);
   for(int i=fdiv(oxn-20,270);i<=fdiv(oxn+g.w+20,270);i++){const uint32_t h=sh2(uint32_t(i+room*131+700),17u);if(h%4==0)continue;const int x=i*270+40+int((h>>8)%170u)-oxn;fillRect(g,{x,0,12,g.h},c0);fillRect(g,{x,0,1,g.h},chi);fillRect(g,{x+11,0,1,g.h},clo);}}
  if(room!=3)for(int i=fdiv(ox-30,200);i<=fdiv(ox+g.w+30,200);i++){const uint32_t h=sh2(uint32_t(i+room*29),33u);const bool on=((int(tm*.5f)+int(h>>20))&5)!=0;if(h%3)continue;const int x=i*200+int(h%120u)-ox,y=40+int((h>>10)%60u);light(x,y,on?rgb565(120,240,230):rgb565(220,60,60),on?16:8,int(on?8:12));}
 }
}
// 奥の壁の全部（持っている部屋を、部屋の境で切って描く）。船内の背景の単色の代わり
inline void drawShipBack(Surface&g,Scenery&S,const Game&G,float tm,int cx,int cy){
 S.nsl=0;S.nhint=0;
 for(int zk=0;zk<2;zk++){const dive3::Seabed*z=zk==0?&G.sb:G.nbOn?&G.nb:nullptr;if(!z||z->layer<4)continue;
  const int x0=int(G.zoneX(*z))-cx,xa=std::max(0,x0),xb=std::min(g.w,x0+int(WW));if(xb<=xa)continue;
  Surface sub(g.row(0)+xa,xb-xa,g.h,g.swapped,g.stride);
  const int dn=z->layer-4;const float ax=float(cx+g.w/2)-G.zoneX(*z),ay=float(cy+g.h/2);
  if(dn>=1)drawDunRoom(sub,S,dn,z->zone,tm,ax,ay,g.w,g.h,xa);else drawShipRoom(sub,S,z->zone,tm,ax,ay,g.w,g.h,xa);}
}
// 暗さの後: 奥の光をもう一度置く（岩＝船体の上には置かない）
inline void drawShipGlow(Surface&g,const Scenery&S,const Game&G,float tm,int cx,int cy){
 (void)tm;
 // 暗がりに薄く残す形（肋材の縁・奥の甲板の線・コンテナの上の縁）: 真っ暗な所だけ・船体の上とライトの届く所には置かない
 {const float dk=G.darkNow(),lr=G.fx.lightR*G.bfx.light*1.35f;const int lx=int(G.d.x)-cx,ly=int(G.d.y)-cy;const uint16_t hc=rgb565(15,24,46);
  for(int i=0;i<S.nhint;i++){const ShipHint&Hn=S.hint[i];const int mx=Hn.x+Hn.w/2,my=Hn.y+Hn.h/2;
   if(dive3::ambient16(float(my+cy),dk)>5||solid(fdiv(mx+cx,TILE),fdiv(my+cy,TILE))||solid(fdiv(Hn.x+cx,TILE),fdiv(Hn.y+cy,TILE))||solid(fdiv(Hn.x+Hn.w-1+cx,TILE),fdiv(Hn.y+Hn.h-1+cy,TILE)))continue;
   if(hyp(float(mx-lx),float(my-ly))<lr+16.f)continue;
   fillRect(g,{Hn.x,Hn.y,Hn.w,Hn.h},hc);}}
 for(int i=0;i<S.nsl;i++){const ShipLight&L=S.sl[i];
  if(solid(fdiv(L.x+cx,TILE),fdiv(L.y+cy,TILE)))continue;
  if(L.r)glow(g,L.x,L.y,L.r,L.c,.05f+.004f*L.a);
  px(g,L.x,L.y,L.c,L.a);px(g,L.x+1,L.y,L.c,L.a);if(L.r){px(g,L.x,L.y+1,L.c,L.a);px(g,L.x+1,L.y+1,L.c,L.a);}}
}
// ---- 非常灯の明かり。save: 暗さの前（画面にある灯の周りの画素を取っておく）→ restore: 暗さの後（円の中を網目で戻し、赤いにじみを足す）
inline void shipPoolsSave(Surface&g,Scenery&S,float tm,int cx,int cy){
 S.npool=0;if(S.lampKind<0||!S.ok)return;const int R=SHIP_POOL_R,D=R*2+1;
 for(auto&d:S.items){const bool fl=int(d.kind)==S.lanternKind;if(int(d.kind)!=S.lampKind&&!fl)continue;const int sx=int(d.x)-cx,sy=int(d.y)-cy+(fl?-8:8);
  if(sx<-R||sx>=g.w+R||sy<-R||sy>=g.h+R)continue;if(S.npool>=SHIP_POOLS)break;
  if(S.poolBuf.size()<size_t(SHIP_POOLS)*D*D)S.poolBuf.assign(size_t(SHIP_POOLS)*D*D,0);
  uint16_t*b=S.poolBuf.data()+size_t(S.npool)*D*D;
  for(int y=0;y<D;y++){const int yy=sy-R+y;if(yy<0||yy>=g.h)continue;const uint16_t*row=g.row(yy);const int xs=std::max(0,sx-R),xe=std::min(g.w,sx+R+1);
   if(xe>xs)std::memcpy(b+size_t(y)*D+(xs-(sx-R)),row+xs,size_t(xe-xs)*2);}
  S.pool[S.npool++]={int16_t(sx),int16_t(sy),int16_t(R)};}
 (void)tm;
}
inline void shipPoolsRestore(Surface&g,const Scenery&S,float tm){
 const float beat=coreBeat(tm);const int R=SHIP_POOL_R,D=R*2+1;const float k=.62f+.38f*beat;const int r2=R*R;
 for(int i=0;i<S.npool;i++){const ShipPool&P=S.pool[i];const uint16_t*b=S.poolBuf.data()+size_t(i)*D*D;
  for(int y=0;y<D;y++){const int yy=P.y-R+y;if(yy<0||yy>=g.h)continue;uint16_t*row=g.row(yy);const uint8_t*bay=dive3::kBayer4[yy&3];const int dy=y-R;
   const int hw=int(std::sqrt(float(r2-dy*dy)));const int xs=std::max(0,P.x-hw),xe=std::min(g.w,P.x+hw+1);
   for(int xx=xs;xx<xe;xx++){const int dx=xx-P.x,d2=dx*dx+dy*dy;const int lvl=int(float(r2-d2)*26.f*k/float(r2));if(bay[xx&3]<lvl)row[xx]=b[size_t(y)*D+size_t(xx-(P.x-R))];}}
  glow(g,P.x,P.y,int(16+10*beat),S.lampKind>=0&&S.poolWarm?col().w:col().r,.04f+.05f*beat);}
}
// ---- 入口の船体（海の区に置かれた DunGate の四角）の縁光。暗さの後に、水に面した縁へ青緑の 1px を置く（深い区でも船体の形が分かる）。
// ハッチに近い縁は明るく（ハッチの光の照り返し）・船体の上の端に核の鼓動で明滅する標識灯・舷窓の灯りを所々に
inline void drawGateRim(Surface&g,const dive3::Seabed&z,const dive3::Placed&gate,float x0,float tm,int cx,int cy,float hx,float hy){
 const Col&C=col();const float beat=coreBeat(tm);const int c0=int(gate.c),r0=int(gate.r),c1=c0+int(gate.w),r1=r0+int(gate.h);
 if(int(x0)+c1*TILE-cx<-8||int(x0)+c0*TILE-cx>g.w+8)return;
 int topC=-1,topR=1<<30;
 for(int r=r0;r<r1;r++)for(int c=c0;c<c1;c++){
  if(!z.solid(c,r))continue;const int sx=int(x0)+c*TILE-cx,sy=r*TILE-cy;if(sx<-TILE||sx>g.w||sy<-TILE||sy>g.h)continue;
  const float dd=hyp((c+.5f)*TILE+x0-hx,(r+.5f)*TILE-hy);const float nearK=clampf(1.f-dd/(4.5f*TILE),0,1);
  const bool cave=gate.tag==2;const unsigned a=A16((cave?.4f:.24f)+.5f*nearK+.06f*beat);const uint16_t col_=cave?(nearK>.45f?rgb565(255,214,140):rgb565(200,130,70)):nearK>.45f?C.s:C.t;   // 洞の口（D2）の縁は坑道の灯りの暖色
  const bool n=!z.solid(c,r-1),w=!z.solid(c-1,r),e=!z.solid(c+1,r),s=!z.solid(c,r+1);
  if(n){for(int q=0;q<TILE;q++)px(g,sx+q,sy,col_,a);for(int q=0;q<TILE;q+=2)px(g,sx+q,sy+1,col_,a/3);if(r<topR&&c>c0+2&&c<c1-3){topR=r;topC=c;}}
  if(w)for(int q=0;q<TILE;q++)px(g,sx,sy+q,col_,a);
  if(e)for(int q=0;q<TILE;q++)px(g,sx+TILE-1,sy+q,col_,a*2/3);
  if(s)for(int q=0;q<TILE;q+=2)px(g,sx+q,sy+TILE-1,col_,a/2);
  const uint32_t h=sh2(uint32_t(c*31+7),uint32_t(r*17+int(z.seed&255)));   // 舷窓の灯り（水に面した板の 3 つに 1 つ）
  if((n||w||e)&&h%3==0&&!n){const int wx=sx+14+int((h>>8)%18u),wy=sy+16+int((h>>14)%14u);const bool on=((int(tm*.4f)+int(h>>20))&7)!=0;
   rect(g,wx,wy,4,3,on?C.g:rgb565(0x5E,0x32,0x29),on?unsigned(8+6*beat):8u);if(on)px(g,wx+1,wy,C.w,10u);}
 }
 if(topC>=0){const int sx=int(x0)+topC*TILE+24-cx,sy=topR*TILE-cy;   // 標識灯（船体の一番高い所の柱）
  rect(g,sx,sy-12,2,12,rgb565(0x56,0x65,0x7E));rect(g,sx-2,sy-15,6,4,beat>.25f?C.r:rgb565(0xB8,0x34,0x4A));px(g,sx,sy-14,C.w,unsigned(4+12*beat));glow(g,sx,sy-13,int(10+10*beat),C.r,.05f+.07f*beat);}
}
inline void drawGateRims(Surface&g,const Game&G,float tm,int cx,int cy){
 for(int zk=0;zk<2;zk++){const dive3::Seabed*z=zk==0?&G.sb:G.nbOn?&G.nb:nullptr;if(!z)continue;const float x0=G.zoneX(*z);
  for(auto&o:z->items){if(o.kind!=dive3::ObjKind::DunGate)continue;float hx=x0+(o.c+o.w*.5f)*TILE,hy=(o.r+o.h*.5f)*TILE;
   for(auto&e:z->items)if(e.kind==dive3::ObjKind::Entrance&&e.tag==o.tag){hx=x0+e.c*TILE;hy=e.r*TILE;}
   drawGateRim(g,*z,o,x0,tm,cx,cy,hx,hy);}}
}
}
