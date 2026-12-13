// 鳴き洞（D2）・旧・海洋研究所（D3）の奥の壁。遺棄船（dive3_ship.h の drawShipRoom）と同じ枠組み（視差つきの奥の壁・光は S.sl へ積む・暗がりに残す形は S.hint）で、
// 絵は全部コードで描く（素材を増やさない）。決まり（当たり・仕掛け・報酬）には一切かかわらない見た目だけの層。dive3_ship.h の中から読み込む。
// 作り:
//  鳴き洞   … 岩の壁（波打つ地層・水の染み）に「横穴」が何段も開いている（4px の列ごとに天井と床の線を決める）。穴の奥に遠い岩（視差 0.3）、穴の中に鍾乳石・石筍・石柱・
//              流れ石の幕・水晶・光る茸と苔（暗さの後にもう一度描く）。入口の洞と坑道は坑木の枠・吊りランプ・線路・トロッコ・崩れた岩の山。地底湖は水面と反射・光る粒・大ナマズの影。
//  研究所   … 階ごとの帯（配管 → タイル → 案内の帯 → 腰壁 → 巾木）。タイルは 1 枚ごとに濃淡・剥がれ・割れ。本館は窓の外の海と掲示板・扉、実験棟は棚と水槽の列、
//              連絡管はガラスの管（曲面の照り返し・輪の枠）と外の海、連絡橋は外の海（遠い岩・研究所の建物の影・折れた橋桁・魚群・光の筋・遠くの核の光）。
// 計算量: どれも矩形の塗りと網目。1 画面で矩形 2〜3 千個ほど（遺棄船の機関室と同じ桁）。半透明の重ねは灯りのにじみだけ。
#pragma once
namespace v3 {
// 1 次元のなめらかな乱数（0..1）。x を cell ごとの格子で補間する
inline float vn1(int x,int cell,uint32_t seed){const int i=fdiv(x,cell);float f=float(x-i*cell)/float(cell);f=f*f*(3.f-2.f*f);const float a=float(sh2(uint32_t(i),seed)&1023u)*(1.f/1023.f),b=float(sh2(uint32_t(i+1),seed)&1023u)*(1.f/1023.f);return a+(b-a)*f;}
inline void wline(Surface&g,int x0,int y0,int x1,int y1,uint16_t c){
 if((y0<g.y0&&y1<g.y0)||(y0>=g.y1&&y1>=g.y1)||(x0<0&&x1<0)||(x0>=g.w&&x1>=g.w))return;   // 全体が面（帯）の外なら何も描かない
 int dx=std::abs(x1-x0),dy=-std::abs(y1-y0),sx=x0<x1?1:-1,sy=y0<y1?1:-1,e=dx+dy;
 for(int n=0;n<600;n++){px(g,x0,y0,c);if(x0==x1&&y0==y1)break;const int e2=2*e;if(e2>=dy){e+=dy;x0+=sx;}if(e2<=dx){e+=dx;y0+=sy;}}
}
// ---- 暗がりでも光る物（暗さの前と後の 2 度描く。後は drawShipGlow から）。(x,y) は根元の中心
// 水晶の群れ。seed の下位 2bit が色（0 青緑・1 紫・2 琥珀）・bit2 が下向き（天井から）
inline void caveCrystal(Surface&g,int x,int y,unsigned seed){
 static const uint8_t tc[3][3][3]={{{129,245,219},{56,201,203},{35,108,160}},{{214,196,255},{138,107,232},{74,52,154}},{{255,236,170},{236,170,84},{150,92,50}}};
 const uint8_t(*t)[3]=tc[(seed&3u)%3u];const bool down=(seed&4u)!=0;const uint32_t h=sh2(seed,977u);const int n=3+int(h%3u);
 const uint16_t lt=rgb565(t[0][0],t[0][1],t[0][2]),md=rgb565(t[1][0],t[1][1],t[1][2]),dk=rgb565(t[2][0],t[2][1],t[2][2]);
 for(int k=0;k<n;k++){const uint32_t q=sh2(h,uint32_t(k+1));const int bx=x-7+int(q%13u),L=5+int((q>>4)%(k==0?11u:7u)),lean=int((q>>8)%3u)-1,w=3+int((q>>10)&1u);
  for(int i=0;i<L;i++){const int ww=std::min(w,L-i),x0=bx+lean*i/3,yy=down?y+i:y-1-i;
   for(int d=0;d<ww;d++)px(g,x0+d,yy,d==0?lt:(d==ww-1&&ww>1)?dk:md);}
  px(g,bx+lean*(L-1)/3,down?y+L:y-1-L,col().w);}
}
// 光る茸（床）
inline void caveShroom(Surface&g,int x,int y,unsigned seed){
 const uint32_t h=sh2(seed,313u);const int n=2+int(h%3u);const bool vio=(seed&1u)!=0;
 const uint16_t cap=vio?rgb565(150,120,240):rgb565(80,226,190),hi=vio?rgb565(220,200,255):rgb565(196,255,234),stem=rgb565(120,140,140);
 for(int k=0;k<n;k++){const uint32_t q=sh2(h,uint32_t(k+3));const int bx=x-8+int(q%17u),sh=2+int((q>>5)%5u),cw=sh>3?7:5;
  fillRect(g,{bx,y-sh,1,sh},stem);fillRect(g,{bx-cw/2,y-sh-2,cw,2},cap);fillRect(g,{bx-cw/2+1,y-sh-3,cw-2,1},cap);px(g,bx-1,y-sh-3,hi);px(g,bx+1,y-sh-2,hi);}
}
// 光る苔（面に貼り付く点の群れ）
inline void caveMoss(Surface&g,int x,int y,unsigned seed){
 const uint32_t h=sh2(seed,131u);const uint16_t a=rgb565(34,140,116),b=rgb565(96,226,176);
 for(int k=0;k<12;k++){const uint32_t q=sh2(h,uint32_t(k));const int mx=x-10+int(q%21u),my=y-int((q>>6)%4u)+int((q>>9)&1u)*((seed&4u)?3:0);px(g,mx,my,(q>>12)%3u?a:b);if((q>>14)&1u)px(g,mx+1,my,a);}
}
// ---- 奥の壁を描くときの持ち物（面・光と形の積み先・壁の座標）
struct DunWall{
 Surface&g;const Scenery&S;ShipWork&wk;int room,W,H,xa,ox,oy;float tm,beat,ax,ay;uint16_t c[6];int ex0=1<<20,ex1=-(1<<20);   // ex0..ex1: 光と形を積まない帯（面の y。後から別の絵で塗り直す所）
 void hint(int x,int y,int w,int h)const{if(wk.nhint<SHIP_HINTS&&!(y>=ex0&&y<ex1)&&x<g.w&&x+w>0&&y<g.h&&y+h>0)wk.hint[wk.nhint++]={int16_t(x+xa),int16_t(y),int16_t(w),int16_t(h)};}
 void light(int x,int y,uint16_t col_,int r,int a,int kind=0,unsigned seed=0)const{if(wk.nsl<SHIP_LIGHTS&&!(y>=ex0&&y<ex1)&&x>=-r-8&&x<g.w+r+8&&y>=-r-8&&y<g.h+r+8)wk.sl[wk.nsl++]={int16_t(x+xa),int16_t(y),col_,uint8_t(r),uint8_t(a<0?0:a>16?16:a),uint8_t(kind),uint8_t(seed)};}
 int U(float lc)const{return int(lc*TILE*SHIP_PAR);}int V(float lr)const{return int(lr*TILE*SHIP_PAR);}
 void ramp(const uint8_t t[6][3]){for(int i=0;i<6;i++)c[i]=rgb565(t[i][0],t[i][1],t[i][2]);}
};
// ================= 鳴き洞 =================
// 岩の色の段（暗→明）。部屋ごと: 入口の洞（暖かい灰紫）・広間（青紫の石灰岩）・地底湖（青緑の闇）・坑道（赤茶）
static const uint8_t kCaveRamp[SHIP_ROOMS][6][3]={
 {{12,10,18},{22,18,28},{34,28,40},{50,41,54},{72,59,70},{104,88,92}},
 {{9,10,21},{16,18,34},{25,28,49},{38,43,70},{56,63,96},{86,96,132}},
 {{4,8,16},{8,16,28},{13,26,42},{21,40,60},{33,58,82},{54,88,114}},
 {{15,10,13},{27,19,22},{41,30,32},{60,45,44},{84,65,58},{118,93,78}},
};
// 横穴の段の高さ（壁の座標）と、列 u での天井・床の線。vf-vc が 8 未満の所は閉じている（岩）
inline int caveGH(int room){return room==1?176:room==3?124:128;}
inline void caveContour(int room,int m,int u,int&vc,int&vf){
 const int GH=caveGH(room);const uint32_t s=uint32_t(room*131+m*17+40);u+=m*97;
 if(room==3){   // 坑道: まっすぐな坑。所々で崩れて狭い
  const float col_=vn1(u,150,s+3u),k=col_>.78f?(col_-.78f)*4.5f:0.f;
  const int cv=m*GH+GH/2+int((vn1(u,260,s+1u)-.5f)*10.f);
  vc=cv-30+int(vn1(u,23,s+5u)*5.f)+int(k*26.f);vf=cv+28-int(vn1(u,31,s+7u)*4.f)-int(k*22.f);return;}
 const float wav=room==1?22.f:16.f,op=room==1?76.f:62.f;
 const int cv=m*GH+GH/2+int((vn1(u,170,s+1u)-.5f)*2.f*wav);const float ho=op*(-.06f+1.12f*vn1(u,190,s+2u));
 vc=cv-int(ho)-int(vn1(u,37,s+5u)*10.f);vf=cv+int(ho*.72f)+int(vn1(u,53,s+7u)*8.f);
}
// 鍾乳石（up=false）・石筍（up=true）。(x,y) は付け根の中心・w は付け根の幅・L は長さ。tone は c[] の段（1..4）
inline void caveSpike(Surface&g,const uint16_t*c,int x,int y,int w,int L,bool up,int tone){
 for(int k=0;k<L;k+=2){const float t=float(k)/float(L);const int w2=std::max(1,int(float(w)*(1.f-t)*(1.f-.4f*t)+.5f)),yy=up?y-k-2:y+k,x0=x-w2/2;
  fillRect(g,{x0,yy,w2,2},c[tone]);if(w2>=3){fillRect(g,{x0,yy,1,2},c[tone+1]);fillRect(g,{x0+w2-1,yy,1,2},c[tone-1]);}
  if(w2>=5&&(k&7)==6)fillRect(g,{x0+1,yy+(up?0:1),w2-2,1},c[tone-1]);}
 px(g,x,up?y-L-1:y+L,c[tone+1]);
}
// 石柱（天井 y0 から床 y1 まで。上下の端はふくらむ・縦の溝・輪の筋）
inline void caveColumn(Surface&g,const uint16_t*c,int x,int y0,int y1,int w,int tone){
 const int hh=y1-y0;if(hh<=4)return;const int xl=x-w/2;
 fillRect(g,{xl,y0,w,hh},c[tone]);fillRect(g,{xl,y0,1,hh},c[tone+1]);fillRect(g,{xl+w-2,y0,2,hh},c[tone-1]);
 if(w>=9){fillRect(g,{xl+w/3,y0,1,hh},c[tone+1]);fillRect(g,{xl+w*2/3-1,y0,1,hh},c[tone-1]);}
 for(int y=y0+12;y<y1-10;y+=13)fillRect(g,{xl+1,y,w-3,1},c[tone-1]);
 for(int k=0;k<3;k++){const int e=(3-k)*2;
  fillRect(g,{xl-e,y0+k*2,w+2*e,2},c[tone]);fillRect(g,{xl-e,y0+k*2,1,2},c[tone+1]);fillRect(g,{xl+w+e-1,y0+k*2,1,2},c[tone-1]);
  fillRect(g,{xl-e,y1-2-k*2,w+2*e,2},c[tone]);fillRect(g,{xl-e,y1-2-k*2,1,2},c[tone+1]);fillRect(g,{xl-e,y1-1-k*2,w+2*e,1},c[tone-1]);}
}
// 崩れた岩の山（床 y の上に、丸い岩を三角に積む）
inline void caveRubble(Surface&g,const uint16_t*c,int x,int y,uint32_t h){
 const int n=5+int(h%4u);
 for(int k=0;k<n;k++){const uint32_t q=sh2(h,uint32_t(k+9));const int lvl=k<n*3/5?0:k<n-1?1:2,r=5-lvl+int(q%3u),bx=x-16+int((q>>4)%33u)*(3-lvl)/3+lvl*5,by=y-r+1-lvl*6;
  disc(g,bx,by,r,c[3-(k&1)]);fillRect(g,{bx-r/2,by-r+1,r,1},c[4]);px(g,bx-r+1,by-1,c[4]);fillRect(g,{bx-r/2+1,by+r-1,r,1},c[1]);px(g,bx+1,by,c[1]);}
 for(int k=0;k<4;k++){const uint32_t q=sh2(h,uint32_t(k+40));px(g,x-22+int(q%45u),y-1,c[4]);}
}
// 坑木の枠（左右の柱と笠木・方杖）。yl: 笠木の下の線・床は左右で別。lamp: 吊りランプを下げる
static const uint8_t kWood[4][3]={{30,20,22},{56,38,32},{86,60,44},{122,90,60}};
inline uint16_t wood(int i){return rgb565(kWood[i][0],kWood[i][1],kWood[i][2]);}
inline void caveTimber(Surface&g,int x,int half,int yl,int yfl,int yfr){
 fillRect(g,{x-half-4,yl-6,half*2+8,6},wood(2));fillRect(g,{x-half-4,yl-6,half*2+8,1},wood(3));fillRect(g,{x-half-4,yl-1,half*2+8,1},wood(0));
 for(int q=x-half+6;q<x+half-4;q+=11)fillRect(g,{q,yl-4,5,1},wood(1));
 for(int s=-1;s<=1;s+=2){const int px_=s<0?x-half:x+half-5,yf=s<0?yfl:yfr;
  fillRect(g,{px_,yl,5,yf-yl},wood(2));fillRect(g,{px_,yl,1,yf-yl},wood(3));fillRect(g,{px_+4,yl,1,yf-yl},wood(0));
  for(int y=yl+9;y<yf-4;y+=12)fillRect(g,{px_+2,y,1,5},wood(1));
  for(int k=0;k<8;k++){px(g,px_+(s<0?5+k:-1-k),yl+8-k,wood(1));px(g,px_+(s<0?5+k:-1-k),yl+9-k,wood(0));}   // 方杖
  px(g,px_+2,yl-3,rgb565(150,150,160));}
}
inline void drawCave(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const int room=D.room,ox=D.ox,oy=D.oy;const float tm=D.tm;
 const float pf=.3f;const int oxf=int(std::floor(D.ax*pf))-D.W/2+D.xa;   // 遠い岩の列の座標
 fillRect(g,g.bounds(),c[2]);
 // 波打つ地層（26px の層。全部の層が同じうねりで平行に流れる）。層ごとに暗い層・明るい層・筋だけ。筋は所々で切れる
 const int BH=26;
 for(int k=fdiv(oy-30,BH);k<=fdiv(oy+g.h+4,BH);k++){const uint32_t hk=sh2(uint32_t(k+room*77),5u);const int kind=int(hk%6u);
  if(k*BH-oy>=g.y1||k*BH+30+BH+2-oy<g.y0)continue;   // 層の y は k*BH..+30、描くのはその +BH+1 まで。帯の外の層は飛ばす
  for(int x=-pmod(ox,8);x<g.w;x+=8){const int u=x+ox,y=k*BH+int(vn1(u,110,uint32_t(room*7+3))*26.f)+int(vn1(u,29,hk)*4.f)-oy;const uint32_t hs=sh2(uint32_t(u>>3),hk);
   if(kind==0)ditherRect(g,x,y+1,8,BH,c[1],5);else if(kind==1)ditherRect(g,x,y+1,8,BH/2,c[3],4);
   if(hs%4u==0u)continue;fillRect(g,{x,y,8,1},c[1]);if(kind>=2&&(hs>>3)%3u)fillRect(g,{x,y+1,8,1},c[3]);}}
 // 岩の塊（左と上の縁が明るく、右と下が暗い＝出っ張り。大きさはまちまち）
 for(int cv=fdiv(oy-40,38);cv<=fdiv(oy+g.h,38);cv++)for(int cu=fdiv(ox-60,54);cu<=fdiv(ox+g.w,54);cu++){
  const uint32_t h=sh2(uint32_t(cu+room*419+9000),uint32_t(cv+77));if(h%5u>=2u)continue;const int w=14+int((h>>4)%40u),hh=8+int((h>>10)%20u),x=cu*54+int((h>>16)%30u)-ox,y=cv*38+int((h>>21)%20u)-oy;
  if(y>=g.y1||y+hh<g.y0)continue;   // 岩の絵は y..y+hh に収まる
  if((h>>26)%3u==0u)ditherRect(g,x+1,y+1,w-2,hh-2,c[3],4);else if((h>>26)%3u==1u)ditherRect(g,x+1,y+1,w-2,hh-2,c[1],4);
  const int e=2+int((h>>28)%4u);fillRect(g,{x+e,y,w*2/3-e,1},c[(h>>30)&1u?4:3]);fillRect(g,{x,y+e,1,hh/2},c[3]);px(g,x+1,y+e-1,c[3]);px(g,x+e-1,y+1,c[3]);fillRect(g,{x+w/3,y+hh-1,w*2/3-e,1},c[1]);fillRect(g,{x+w-1,y+hh/2,1,hh/2-e},c[1]);px(g,x+w-2,y+hh-2,c[1]);}
 // 水の染み（縦に垂れる暗い筋と、濡れた照り）・ひび
 for(int cv=fdiv(oy-80,84);cv<=fdiv(oy+g.h,84);cv++)for(int cu=fdiv(ox-12,62);cu<=fdiv(ox+g.w,62);cu++){
  const uint32_t h=sh2(uint32_t(cu+room*977+3000),uint32_t(cv+31));const int x=cu*62+int((h>>8)%50u)-ox,y=cv*84+int((h>>16)%60u)-oy;
  if(y>=g.y1||y+68<g.y0)continue;   // 染みは y..y+65 まで（L<=65）
  switch(h%5u){
   case 0:case 1:{const int L=22+int((h>>20)%44u),w=2+int((h>>4)%3u);ditherRect(g,x,y,w,L,c[1],7);ditherRect(g,x-1,y,w+2,L/3,c[1],4);for(int q=3;q<L;q+=5+int((h>>26)%3u))px(g,x,y+q,c[4]);}break;
   case 2:{int xx=x,yy=y;for(int q=0;q<16;q++){px(g,xx,yy,c[0]);px(g,xx+1,yy,c[3]);yy++;xx+=int((sh2(h,uint32_t(q))%3u))-1;}}break;
   default:break;}}
 // 横穴（4px の列ごと）: 奥の闇 → 遠い岩（視差 0.3）→ 天井の下面の陰・床の明るい縁・左右の面
 const int GH=caveGH(room),m0=fdiv(oy-GH,GH),m1=fdiv(oy+g.h+GH,GH);
 struct Prev{int yc,yf;bool open;};Prev pv[10];for(auto&p:pv)p={0,0,false};
 for(int x=-pmod(ox,4);x<g.w;x+=4){const int u=x+ox;
  for(int m=m0;m<=m1&&m-m0<10;m++){Prev&P=pv[m-m0];
   {const int mid=m*GH+GH/2-oy;if(mid-140>=g.y1||mid+112<g.y0)continue;}   // この段の岩の線は中心の -113..+88、縁の描き足しで -8..+8（帯の外なら何も描かない）
   int vc,vf;caveContour(room,m,u,vc,vf);const int yc=vc-oy,yf=vf-oy;const bool open=vf-vc>=8;
   if(open&&yf>=0&&yc<g.h){
    const int uf=x+oxf;const uint32_t hp=sh2(uint32_t(fdiv(uf,78)+m*11+room*5),61u);const int pc=fdiv(uf,78)*78+14+int((hp>>4)%44u),pw=4+int((hp>>10)%5u);
    const bool pil=hp%5u<2u&&std::abs(uf-pc)<=pw;
    if(pil)fillRect(g,{x,yc,4,yf-yc},c[1]);
    else{const int fc=yc+3+int(vn1(uf,41,uint32_t(m*3+5))*float(std::min(34,(yf-yc)/2))),ff=yf-2-int(vn1(uf,57,uint32_t(m*3+9))*float(std::min(26,(yf-yc)/3)));
     fillRect(g,{x,yc,4,yf-yc},c[0]);fillRect(g,{x,yc,4,fc-yc},c[1]);fillRect(g,{x,ff,4,yf-ff},c[1]);ditherRect(g,x,fc,4,3,c[1],6);}
    fillRect(g,{x,yc-3,4,3},c[1]);ditherRect(g,x,yc-7,4,4,c[1],7);
    fillRect(g,{x,yf,4,1},c[4]);fillRect(g,{x,yf+1,4,2},c[3]);ditherRect(g,x,yf+3,4,3,c[3],6);
    if(room==3){fillRect(g,{x,yf-2,4,1},rgb565(96,100,112));if(pmod(u>>2,3)==0)fillRect(g,{x,yf-1,3,1},wood(1));}   // 坑道の線路
    if(P.open){
     if(P.yc<yc)fillRect(g,{x,P.yc,1,yc-P.yc},c[3]);else if(P.yc>yc)fillRect(g,{x-1,yc,1,P.yc-yc},c[1]);
     if(P.yf>yf)fillRect(g,{x,yf,1,P.yf-yf},c[4]);else if(P.yf<yf)fillRect(g,{x-1,P.yf,1,yf-P.yf},c[1]);}
    else fillRect(g,{x,yc,1,yf-yc},c[3]);
    if(pmod(u>>2,5)==0&&(yf-yc)>20)D.hint(x,yf,10,1);}
   else if(P.open&&x>0)fillRect(g,{x-1,P.yc,1,P.yf-P.yc},c[1]);
   P={yc,yf,open};}}
 // 穴の中の物（段と格子ごとに 1 つ）
 const int SP=room==1?34:44;
 for(int m=m0;m<=m1;m++){
  {const int mid=m*GH+GH/2-oy;if(mid-180>=g.y1||mid+155<g.y0)continue;}   // 段の物は岩の線（中心の -113..+88）に収まり、光の形は +-64 まで。帯から離れた段は何も描かない・光も積まない（光は帯の外では見えない）
  for(int i=fdiv(ox-40,SP);i<=fdiv(ox+g.w+40,SP);i++){
  const uint32_t h=sh2(uint32_t(i*7+room*313),uint32_t(m*57+11));const int u0=i*SP+6+int(h%uint32_t(SP-12));int vc,vf;caveContour(room,m,u0,vc,vf);if(vf-vc<14)continue;
  const int x=u0-ox,yc=vc-oy,yf=vf-oy,hh=vf-vc;if(yf<-20||yc>g.h+20)continue;const int t=int((h>>8)%20u);const unsigned sd=unsigned(h>>20)&0xF8u;
  auto spike=[&](bool up,int Lmax){const int L=std::min(std::min(hh-10,Lmax),10+int((h>>13)%52u)),w=5+int((h>>19)%8u);if(L<6)return;
   caveSpike(g,c,x,up?yf+1:yc-1,w,L,up,4);if(((h>>23)&1u)&&L>14)caveSpike(g,c,x+(((h>>24)&1u)?w:-w),up?yf+1:yc-1,w*2/3,L/2,up,3);
   if(L>26)D.hint(x-w/2,up?yf-L*2/3:yc,1,L*2/3);
   if(!up&&((h>>25)&3u)==0){const int dy=int(pmodf(tm*46.f+float(h&63u),float(hh+40)));if(dy>L&&dy<hh)px(g,x,yc+dy,c[5]);}};   // 滴
  if(room==1){
   if(t<7)spike(false,90);else if(t<11)spike(true,70);
   else if(t<13&&hh<170){caveColumn(g,c,x,yc-1,yf+1,7+int((h>>19)%7u),4);D.hint(x-4,yc,1,hh);}
   else if(t==13){for(int q=0;q<6;q++){const int L=std::min(hh-8,14+int(sh2(h,uint32_t(q))%22u)+q*3);caveSpike(g,c,x-12+q*5,yc-1,5,L,false,4);}}   // 流れ石の幕
   else if(t<16){caveCrystal(g,x,yf,sd);D.light(x,yf,rgb565(56,201,203),12,int(7+5*D.beat),1,sd);}
   else if(t==16){caveCrystal(g,x,yc,sd|5u);D.light(x,yc,rgb565(138,107,232),11,int(7+5*D.beat),1,sd|5u);}
   else if(t==17){caveShroom(g,x,yf,sd);D.light(x,yf-3,rgb565(80,226,190),8,8,3,sd);}
   else if(t==18){caveMoss(g,x,yf+1,sd);D.light(x,yf+1,rgb565(60,180,140),0,6,2,sd);}
  }else if(room==0){
   if(t<5)spike(false,60);else if(t<8)spike(true,40);
   else if(t==8){caveColumn(g,c,x,yc-1,yf+1,7+int((h>>19)%6u),3);D.hint(x-4,yc,1,hh);}
   else if(t<12&&hh>=30&&hh<96){int a0,a1,b0,b1;caveContour(room,m,u0-20,a0,a1);caveContour(room,m,u0+20,b0,b1);if(a1-a0<20||b1-b0<20)continue;
    const int yl=std::max(vc,std::max(a0,b0))+7-oy;caveTimber(g,x,20,yl,a1-oy,b1-oy);
    if((h>>26)&1u){fillRect(g,{x,yl,1,6},rgb565(20,16,18));fillRect(g,{x-2,yl+6,5,6},rgb565(120,84,40));fillRect(g,{x-1,yl+7,3,4},rgb565(255,206,110));D.light(x,yl+9,rgb565(255,190,96),15,10);}}
   else if(t==12)caveRubble(g,c,x,yf,h);
   else if(t==13){caveShroom(g,x,yf,sd);D.light(x,yf-3,rgb565(80,226,190),8,8,3,sd);}
   else if(t==14){caveMoss(g,x,yf+1,sd);D.light(x,yf+1,rgb565(60,180,140),0,6,2,sd);}
   else if(t==15){caveCrystal(g,x,yf,sd|2u);D.light(x,yf,rgb565(236,170,84),10,7,1,sd|2u);}
   else if(t==16){fillRect(g,{x-6,yf-9,12,9},wood(2));fillRect(g,{x-6,yf-9,12,1},wood(3));fillRect(g,{x-6,yf-5,12,1},wood(0));fillRect(g,{x+5,yf-9,1,9},wood(0));fillRect(g,{x+7,yf-6,8,6},wood(1));fillRect(g,{x+7,yf-6,8,1},wood(3));}   // 採掘者の木箱
  }else{   // 坑道
   if(t<3)spike(false,22);else if(t<6)caveRubble(g,c,x,yf,h);
   else if(t==7||t==8){const int by=yf-3;   // トロッコ（鉱石を積んだ箱と車輪）
    fillRect(g,{x-10,by-10,20,9},rgb565(52,50,60));fillRect(g,{x-10,by-10,20,1},rgb565(110,112,126));fillRect(g,{x-10,by-10,1,9},rgb565(84,84,98));fillRect(g,{x+9,by-10,1,9},rgb565(24,22,30));
    fillRect(g,{x-7,by-6,14,1},rgb565(30,28,36));for(int q=-7;q<7;q+=3){px(g,x+q,by-11-int((sh2(h,uint32_t(q+9))>>3)&1u),c[4]);px(g,x+q+1,by-11,(q&1)?rgb565(222,164,60):c[3]);}
    disc(g,x-6,by,2,rgb565(20,18,24));disc(g,x+6,by,2,rgb565(20,18,24));px(g,x-6,by,rgb565(110,112,126));px(g,x+6,by,rgb565(110,112,126));}
   else if(t<11){caveCrystal(g,x,yf,sd|2u);D.light(x,yf,rgb565(236,170,84),9,7,1,sd|2u);}
   else if(t==11){caveMoss(g,x,yc-1,sd|4u);D.light(x,yc,rgb565(60,180,140),0,6,2,sd|4u);}
   else if(t<14){for(int q=0;q<30;q++){const int bx=x-10+q*2/3,by=yf-2-q;if(by<=yc+2)break;fillRect(g,{bx,by,4,1},wood(q%9==4?0:2));px(g,bx,by,wood(3));}}   // 倒れかけた坑木
  }}}
 if(room==3){   // 坑道: 決まった間隔の坑木の枠と吊りランプ（3 つに 1 つ灯っている）
  for(int m=m0;m<=m1;m++){const int mid=m*GH+GH/2-oy;if(mid-180>=g.y1||mid+155<g.y0)continue;for(int i=fdiv(ox-40,66);i<=fdiv(ox+g.w+40,66);i++){const int u0=i*66+20-m*97%66;int a0,a1,b0,b1,vc,vf;caveContour(room,m,u0,vc,vf);caveContour(room,m,u0-22,a0,a1);caveContour(room,m,u0+22,b0,b1);
   if(vf-vc<44||a1-a0<40||b1-b0<40)continue;const int x=u0-ox,yl=std::max(vc,std::max(a0,b0))+6-oy;caveTimber(g,x,22,yl,a1-oy,b1-oy);D.hint(x-22,yl,1,a1-oy-yl);
   const uint32_t h=sh2(uint32_t(i+900),uint32_t(m+7));
   if(h%3u!=1u){const bool on=h%3u==0u;fillRect(g,{x,yl,1,5},rgb565(20,16,18));fillRect(g,{x-2,yl+5,5,6},rgb565(104,72,36));fillRect(g,{x-1,yl+6,3,4},on?rgb565(255,206,110):rgb565(70,52,36));
    if(on){ditherRect(g,x-14,yl+11,29,vf-oy-yl-11,rgb565(76,54,44),2);D.light(x,yl+8,rgb565(255,190,96),16,int(9+3*std::sin(tm*5.f+float(i))));}}}}}
 if(room==0){   // 入口の洞: 洞の口（西）から差す光の帯。東へ行くほど薄い
  for(int k=0;k<4;k++){const int u0=D.U(1.f+float(k)*4.4f),lv=5-k;const uint16_t sc_=rgb565(84,80,100),v=g.swapped?swap16(sc_):sc_;const int sway=int(std::lround(std::sin(tm*.35f+float(k))*3.f));
   for(int y=g.y0;y<g.y1;y++){const int vv=y+oy,xs=u0+(vv-D.V(8.f))*2/5-ox+sway,lvl=std::max(0,lv-std::max(0,vv-D.V(11.f))/140);if(lvl<=0||xs>=g.w||xs+22<0)continue;
    const uint8_t*b=bayRow(g,y);WRow row(g,y);if(row.skip())continue;for(int xx=std::max(0,xs);xx<std::min(g.w,xs+22);xx++)if(b[xx&7]<lvl)row.set(xx,v);}}}
 // 手前の岩の影（視差 0.8）: ふちがでこぼこした暗い柱。坑道は暗い坑木
 {const float pn=SHIP_PAR_NEAR;const int oxn=int(std::floor(D.ax*pn))-D.W/2+D.xa,oyn=int(std::floor(D.ay*pn))-D.H/2;const uint16_t c0=rgb565(kCaveRamp[room][0][0]*2/3,kCaveRamp[room][0][1]*2/3,kCaveRamp[room][0][2]*2/3+1);
  for(int i=fdiv(oxn-40,340);i<=fdiv(oxn+g.w+40,340);i++){const uint32_t h=sh2(uint32_t(i+room*131+400),17u);if(h%3u==0u)continue;const int xb=i*340+60+int((h>>8)%190u)-oxn,w=room==3?12:16+int((h>>16)%16u);
   if(room==3){fillRect(g,{xb,0,w,g.h},c0);fillRect(g,{xb,0,1,g.h},c[1]);fillRect(g,{xb+4,0,1,g.h},c[1]);for(int y=-pmod(oyn,110);y<g.h;y+=110){fillRect(g,{xb-8,y,w+16,7},c0);fillRect(g,{xb-8,y,w+16,1},c[1]);}continue;}
   for(int y=-pmod(oyn,6);y<g.h;y+=6){const int v=y+oyn,l=int(vn1(v,34,h)*9.f),r_=int(vn1(v,27,h+5u)*9.f);fillRect(g,{xb-l,y,w+l+r_,6},c0);fillRect(g,{xb-l,y,1,6},c[1]);}}}
}
// ---- 地底湖: 天井の岩と鍾乳石 → 奥の岸（光る茸）→ 水面（照り返しのきらめき）→ 水の中（岸と茸の反射・光る粒・目の無い大ナマズの影）→ 湖底（光る苔）
inline void drawCaveLake(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const int ox=D.ox,oy=D.oy;const float tm=D.tm;
 const float pf=.3f;const int oxf=int(std::floor(D.ax*pf))-D.W/2+D.xa;
 const int WL=D.V(14.3f),wl=WL-oy;
 const uint16_t wa=rgb565(10,27,44),wb=rgb565(7,19,34),wc=rgb565(4,10,20),shore=rgb565(6,13,24),refl=rgb565(5,14,26),wlc=rgb565(30,70,96);
 // 水（3 段の青）と、水面より上の闇
 fillRect(g,{0,0,g.w,std::max(0,wl)},c[0]);
 fillRect(g,{0,wl,g.w,70},wa);fillRect(g,{0,wl+70,g.w,150},wb);ditherRect(g,0,wl+58,g.w,12,wb,8);fillRect(g,{0,wl+220,g.w,g.h},wc);ditherRect(g,0,wl+206,g.w,14,wc,8);
 struct Sh{int x,y;unsigned sd;};Sh shr[8];int nsh=0,pvf=0,pvn=0;
 for(int x=-pmod(ox,4);x<g.w;x+=4){const int u=x+ox,uf=x+oxf;
  // 天井の岩（波打つ下の線）と、岩の地層
  const int vcl=D.V(10.6f)-int(vn1(u,64,91u)*30.f)-int(vn1(u,23,92u)*6.f),yc=vcl-oy;
  if(yc>0){fillRect(g,{x,0,4,yc},c[2]);fillRect(g,{x,yc-3,4,3},c[1]);ditherRect(g,x,yc-8,4,5,c[1],7);
   for(int k=fdiv(oy,17);k<=fdiv(vcl,17);k++){const int y=k*17+int(vn1(u,90,7u)*14.f)-oy;if(y<yc-4){fillRect(g,{x,y,4,1},c[1]);if(pmod(k,3)==0)fillRect(g,{x,y+1,4,1},c[3]);else if(pmod(k,3)==1)ditherRect(g,x,y+1,4,8,c[1],5);}}}
  // 奥の岸（視差 0.3 の岩の影）と、その反射
  const int hs=8+int(vn1(uf,74,93u)*46.f)+int(vn1(uf,19,94u)*5.f);
  fillRect(g,{x,wl-hs,4,hs},c[1]);fillRect(g,{x,wl-hs,4,1},c[2]);
  fillRect(g,{x,wl+1,4,hs*3/4},refl);ditherRect(g,x,wl+1+hs*3/4,4,6,refl,7);
  fillRect(g,{x,wl,4,1},wlc);
  // 水の中の石筍の林（遠い列は水にかすむ・近い列は暗い影。湖底から立つ）
  {const int vbase=D.V(27.2f)-oy;int hf=0,hn=0;
   for(int j=fdiv(uf,58)-1;j<=fdiv(uf,58)+1;j++){const uint32_t h=sh2(uint32_t(j+300),71u);const int cx_=j*58+int(h%40u),H_=70+int((h>>6)%230u),wd=10+int((h>>14)%14u)+H_/9;const float d=1.f-float(std::abs(uf-cx_))/float(wd);if(d>0.f)hf=std::max(hf,int(float(H_)*d*std::sqrt(d)));}
   for(int j=fdiv(u,96)-1;j<=fdiv(u,96)+1;j++){const uint32_t h=sh2(uint32_t(j+500),73u);if(h%3u==0u)continue;const int cx_=j*96+int((h>>2)%60u),H_=50+int((h>>8)%220u),wd=9+int((h>>16)%12u)+H_/10;const float d=1.f-float(std::abs(u-cx_))/float(wd);if(d>0.f)hn=std::max(hn,int(float(H_)*d*std::sqrt(d)));}
   hf=std::min(hf,vbase-wl-52);hn=std::min(hn,vbase-wl-70);
   if(hf>0){fillRect(g,{x,vbase-hf,4,hf},rgb565(13,33,54));if(hf>pvf+2)fillRect(g,{x,vbase-hf,1,hf-pvf},rgb565(24,54,82));else if(hf<pvf-2)fillRect(g,{x-1,vbase-pvf,1,pvf-hf},rgb565(8,22,38));ditherRect(g,x,vbase-hf,4,std::min(hf,40),wb,5);}
   if(hn>0){fillRect(g,{x,vbase-hn,4,hn},rgb565(2,6,13));if(hn>pvn+2){fillRect(g,{x,vbase-hn,1,hn-pvn},c[3]);if(pmod(u>>2,3)==0)D.hint(x,vbase-hn,1,std::min(24,hn-pvn));}
    if(hn>20&&pmod(u>>2,7)==2){const uint32_t h=sh2(uint32_t(u>>2),781u);const unsigned sd=unsigned(h>>8)&0xFBu;const int my=vbase-hn+2+int((h>>3)%uint32_t(std::max(1,hn/2)));caveMoss(g,x+2,my,sd);D.light(x+2,my,rgb565(60,180,140),0,6,2,sd);}}
   pvf=hf;pvn=hn;}
  // 湖底
  const int vb=D.V(26.8f)-int(vn1(u,84,95u)*34.f)-int(vn1(u,21,96u)*5.f),yb=vb-oy;
  if(yb<g.h){fillRect(g,{x,yb,4,g.h-yb},c[1]);fillRect(g,{x,yb,4,1},c[3]);ditherRect(g,x,yb+1,4,4,c[2],8);if(pmod(u>>2,6)==0)D.hint(x,yb,12,1);}
  // 岸の茸（格子ごと）と湖底の苔
  if(pmod(uf>>2,13)==5){const uint32_t h=sh2(uint32_t(uf>>2),777u);if(h%3u!=0u&&nsh<8)shr[nsh++]={x,wl-hs,unsigned(h>>8)&0xFFu};}
  if(pmod(u>>2,11)==3){const uint32_t h=sh2(uint32_t(u>>2),778u);if(h%2u==0u&&yb<g.h+6){const unsigned sd=unsigned(h>>8)&0xFBu;caveMoss(g,x,yb+1,sd);D.light(x,yb+1,rgb565(60,180,140),(h>>4)%3u==0u?6:0,6,2,sd);}
   else if(h%5u==1u&&yb<g.h+6){const unsigned sd=unsigned(h>>8)&0xF8u;caveCrystal(g,x,yb+1,sd);D.light(x,yb,rgb565(56,201,203),10,int(6+5*D.beat),1,sd);}}
 }
 // 水面のさざ波（明るい短い線が流れる）と、反射を切るさざ波
 for(int r=2;r<56;r+=3){const int y=wl+r;if(y<0||y>=g.h)continue;const int sh_=int(tm*(6.f-float(r)*.08f))+r*37;
  for(int x=-pmod(ox+sh_,29);x<g.w;x+=29){const uint32_t h=sh2(uint32_t(fdiv(x+ox+sh_,29)),uint32_t(r));if(h%3u==0u)continue;fillRect(g,{x+int((h>>3)%9u),y,3+int((h>>8)%(r<20?12u:7u)),1},r<8?wlc:wa);}}
 for(int x=-pmod(ox,8);x<g.w;x+=8){const uint32_t h=sh2(uint32_t((x+ox)>>3),uint32_t(int(tm*2.5f)));if(h%7u==0u){px(g,x+int((h>>4)&7u),wl,rgb565(150,220,230));if(h%21u==0u)D.light(x+int((h>>4)&7u),wl,rgb565(110,190,210),0,7,5);}}
 // 岸の茸（暗さの後にも光る）と、水に落ちる光の筋
 for(int i=0;i<nsh;i++){const Sh&s=shr[i];caveShroom(g,s.x,s.y,s.sd);D.light(s.x,s.y-3,(s.sd&1u)?rgb565(150,120,240):rgb565(80,226,190),9,8,3,s.sd);
  const uint16_t rc=(s.sd&1u)?rgb565(60,48,120):rgb565(24,96,90);
  for(int r=3;r<40;r+=2){if(sh2(uint32_t(r+int(tm*4.f)),s.sd)%4u==0u)continue;const int w=std::max(1,5-r/9);fillRect(g,{s.x-w/2+int(std::lround(std::sin(tm*1.7f+float(r)*.6f)*1.6f)),wl+r,w,1},rc);}}
 // 天井の鍾乳石（列で決める）
 for(int i=fdiv(ox-30,38);i<=fdiv(ox+g.w+30,38);i++){const uint32_t h=sh2(uint32_t(i*7+99),55u);if(h%4u==0u)continue;const int u0=i*38+int((h>>4)%26u),x=u0-ox;
  const int vcl=D.V(10.6f)-int(vn1(u0,64,91u)*30.f)-int(vn1(u0,23,92u)*6.f),L=12+int((h>>10)%50u),w=5+int((h>>17)%8u);caveSpike(g,c,x,vcl-oy-1,w,L,false,3);
  if(L>30)D.hint(x-w/2,vcl-oy,1,L*2/3);
  if(((h>>22)&3u)==0u){const int dy=int(pmodf(tm*46.f+float(h&63u),float(WL-vcl+30)));if(dy>L&&vcl+dy<WL)px(g,x,vcl-oy+dy,c[5]);}}
 // 目の無い大ナマズの影: 58 秒に 1 度、34 秒かけて右から左へ。暗がりでは輪郭だけ薄く残り、ひげの先がかすかに光る
 {const float per=58.f,t=pmodf(tm+31.f,per);if(t<34.f){const int cxn=int(float(D.W)+110.f-t/34.f*float(D.W+300))-D.xa,cyn=WL+118+int(std::lround(std::sin(tm*.33f)*10.f))-oy;
   const uint16_t body=rgb565(2,5,11),belly=rgb565(12,28,44),fin=rgb565(4,10,19);
   for(int j=-58;j<64;j+=2){float hb;if(j<-22){const float q=float(j+22)/36.f;hb=14.f*std::sqrt(std::max(0.f,1.f-q*q));}else if(j<50)hb=14.f*std::pow(1.f-float(j+22)/86.f,1.25f)+1.5f;else hb=2.f+float(j-50)*.75f;
    const int yo=int(std::lround(std::sin(tm*1.9f-float(j)*.045f)*float(std::max(0,j+10))*.09f)),ih=std::max(1,int(hb));
    fillRect(g,{cxn+j,cyn-ih+yo,2,ih*2},j>=50?fin:body);if(j>-46&&j<40&&ih>4)fillRect(g,{cxn+j,cyn+ih-2+yo,2,1},belly);
    if(j>-18&&j<8)fillRect(g,{cxn+j,cyn-ih-std::min(5,(j+18)/2)+yo,2,std::min(5,(j+18)/2)},fin);   // 背びれ
    if((j&3)==2)D.hint(cxn+j-1,cyn-ih+yo,4,ih*2);}
   for(int s=-1;s<=1;s+=2){int wx=cxn-56,wy=cyn+3;for(int q=0;q<34;q++){wx-=1;wy=cyn+3+s*(q*q/52)+int(std::lround(std::sin(tm*1.4f+float(q)*.3f+float(s))*1.5f))+(s>0?q/4:0);px(g,wx,wy,q<12?belly:rgb565(26,60,80));}
    D.light(wx,wy,rgb565(120,214,200),4,5,5);}}}
 // 光る生き物の粒（奥行き 3 段。ゆっくり流れてまたたく）。水面より下だけ
 for(int i=0;i<34;i++){const float par=i%3==0?.34f:i%3==1?.55f:.76f;const float sp=(2.f+float(i%4))*((i&1)?1.f:-1.f);
  const int x=int(pmodf(float(i)*71.3f+tm*sp-D.ax*par,float(D.W+40)))-20-D.xa,y=int(pmodf(float(i)*47.7f+std::sin(tm*.3f+float(i))*7.f-D.ay*par,float(D.H+40)))-20;
  if(y<wl+6)continue;const int a=int(8.f+6.f*std::sin(tm*1.5f+float(i)*1.7f));const uint16_t pc=i%5==0?rgb565(170,150,250):i%2?rgb565(90,230,200):rgb565(130,210,240);
  D.light(x,y,pc,i%4==0?5:0,a,5);}
}
// ================= 旧・海洋研究所 =================
static const uint8_t kLabRamp[SHIP_ROOMS][6][3]={
 {{7,15,23},{12,24,34},{18,33,45},{27,46,60},{40,65,81},{66,100,116}},
 {{6,13,21},{10,21,31},{15,29,41},{23,41,55},{35,59,73},{58,90,104}},
 {{5,11,19},{8,17,27},{12,24,36},{19,35,49},{29,51,67},{50,82,100}},
 {{5,12,22},{8,19,33},{12,27,45},{18,38,60},{28,54,80},{50,86,116}},
};
// 窓・ガラスの管・橋の外の海。w: 海を描く面（帯）・gy: 遠い海底の線（この面の y）・sxo: この面の左端（部屋の面 g の x）。魚群の影・光の筋・遠い岩・遠くの核の光
inline void labSea(Surface&w,const DunWall&D,int gy,int sxo,bool big){
 const float tm=D.tm;const int W=D.W;
 const uint16_t s0=rgb565(15,44,84),s1=rgb565(11,31,64),s2=rgb565(7,20,44),rk0=rgb565(8,24,52),rk0e=rgb565(14,38,72),rk1=rgb565(5,15,34),rk1e=rgb565(9,27,54);
 fillRect(w,{0,0,w.w,gy-88},s0);fillRect(w,{0,gy-88,w.w,56},s1);ditherRect(w,0,gy-100,w.w,12,s1,8);fillRect(w,{0,gy-32,w.w,w.h},s2);ditherRect(w,0,gy-44,w.w,12,s2,8);
 // 光の筋（左下へ傾く網目の帯。ゆっくり揺れる）
 for(int k=0;k<(big?5:3);k++){const int x0=int(pmodf(float(k)*(big?97.f:131.f)-D.ax*.12f,float(W+120)))-60-D.xa-sxo+int(std::lround(std::sin(tm*.3f+float(k)*2.f)*5.f)),wd=14+k%3*8;
  const uint16_t lc_=rgb565(34,84,134),v=w.swapped?swap16(lc_):lc_;const int yb=std::min(w.h,gy-14);
  for(int y=std::max(std::max(0,w.y0),gy-(big?330:150));y<std::min(yb,w.y1);y++){const int lvl=std::max(1,int((3.4f+std::sin(tm*.5f+float(k)))*float(yb-y)/float(big?190:90)));const int xs=x0-(y-gy)*2/7;
   const uint8_t*b=bayRow(w,y);WRow row(w,y);if(row.skip())continue;for(int xx=std::max(0,xs);xx<std::min(w.w,xs+wd);xx++)if(b[xx&7]<std::min(lvl,6))row.set(xx,v);}}
 // 遠い岩（視差 0.2）と、遠い星船の核の光（鼓動で明滅する。光の柱が上へ伸びる）
 {const float pf=.2f;const int fx=int(std::floor(D.ax*pf));
  for(int i=fdiv(fx-W/2,8);i<=fdiv(fx+W/2,8)+1;i++){const int x=i*8-fx+W/2-D.xa-sxo;if(x<-8||x>=w.w)continue;const int hgt=8+int(vn1(i*8,90,401u)*(big?70.f:34.f))+int(vn1(i*8,22,402u)*10.f)+(pmod(i,37)<3?18:0);
   fillRect(w,{x,gy-hgt,8,hgt+w.h},rk0);fillRect(w,{x,gy-hgt,8,1},rk0e);}
  const int kx=int(34.f*TILE*pf)-fx+W/2-D.xa-sxo,ky=gy-(big?62:40);const uint16_t P2c=C_P2();
  for(int q=0;q<(big?110:60);q+=2)ditherRect(w,kx-1-(q>40?1:0),ky-8-q,3+(q>40?2:0),2,rgb565(0x4A,0x34,0x9A),std::max(1,int((6.f+5.f*D.beat)*(1.f-float(q)/(big?110.f:60.f)))));
  glow(w,kx,ky,int(12+7*D.beat),P2c,.07f+.05f*D.beat);disc(w,kx,ky,2,P2c);px(w,kx,ky,col().w);px(w,kx-4,ky,col().s);px(w,kx+4,ky,col().s);px(w,kx,ky-4,col().s);px(w,kx,ky+4,col().s);}
 // 魚群の影（2 群れ。群れごとに向きが違う）
 for(int s=0;s<2;s++){const float dir=s?-1.f:1.f,span=float(W+260);const int scx=int(pmodf(float(s)*211.f+dir*tm*(7.f+float(s)*3.f)-D.ax*.3f,span))-130-D.xa-sxo,scy=gy-(big?150:52)+s*(big?70:22)+int(std::lround(std::sin(tm*.4f+float(s))*6.f));
  const uint16_t fc=s?rgb565(20,54,98):rgb565(26,70,120);
  for(int i=0;i<(big?14:9);i++){const uint32_t h=sh2(uint32_t(i+s*40),909u);const int fxp=scx+int(h%70u)-35+int(std::lround(std::sin(tm*1.1f+float(i))*3.f)),fyp=scy+int((h>>8)%(big?34u:20u))-10+int(std::lround(std::cos(tm*.9f+float(i)*1.3f)*2.f));
   fillRect(w,{fxp,fyp,4,2},fc);fillRect(w,{fxp+(dir>0?-2:4),fyp-1+int(int(tm*5.f+float(i))&1),2,3},fc);}}
 // 近い岩（視差 0.36。暗い）と、ゆれる海藻
 {const float pf=.36f;const int fx=int(std::floor(D.ax*pf));
  for(int i=fdiv(fx-W/2,8);i<=fdiv(fx+W/2,8)+1;i++){const int x=i*8-fx+W/2-D.xa-sxo;if(x<-8||x>=w.w)continue;const int hgt=int(vn1(i*8,70,411u)*(big?52.f:22.f))+int(vn1(i*8,17,412u)*7.f)-(big?0:4);if(hgt<=0)continue;
   fillRect(w,{x,gy+8-hgt,8,hgt+w.h},rk1);fillRect(w,{x,gy+8-hgt,8,1},rk1e);
   if(pmod(i,5)==2){const int L=10+int(sh2(uint32_t(i),413u)%(big?26u:12u));for(int q=0;q<L;q++)px(w,x+3+int(std::lround(std::sin(tm*1.2f+float(q)*.35f+float(i))*float(q)*.12f)),gy+8-hgt-q,q%4==3?rgb565(20,70,76):rgb565(10,40,52));}}}
}
// 文字（影なし・3x5）。案内の表示と番号。使える字: 0-9 A-Z - > と空白
inline void sign35(Surface&g,int x,int y,const char*t,uint16_t c){
 static const uint16_t dg[10]={0x7B6F,0x2C97,0x73E7,0x73CF,0x5BC9,0x79CF,0x79EF,0x7249,0x7BEF,0x7BCF};
 static const uint16_t az[26]={0x2BED,0x6BAE,0x3923,0x6B6E,0x79A7,0x79A4,0x396B,0x5BED,0x7497,0x126A,0x5BAD,0x4927,0x5FED,0x6B6D,0x2B6A,0x6BA4,0x2B73,0x6BAD,0x388E,0x7492,0x5B6F,0x5B52,0x5B7D,0x5AAD,0x5A92,0x72A7};
 for(int i=0;t[i];i++){const char ch=t[i];uint16_t b=0;if(ch>='0'&&ch<='9')b=dg[ch-'0'];else if(ch>='A'&&ch<='Z')b=az[ch-'A'];else if(ch=='-')b=0x01C0;else if(ch=='>')b=0x4454;
  for(int k=0;k<15;k++)if(b>>(14-k)&1u)px(g,x+i*4+k%3,y+k/3,c);}
}
// 水槽（実験棟）: 台座と蓋・ガラスの筒・光る液・中の影。broken: 上が割れて液が抜けている。(x,yb) は台座の下の中心
inline void labTank(DunWall&D,int x,int yb,uint32_t h){
 Surface&g=D.g;const uint16_t*c=D.c;const bool broken=h%4u==0u,dead=h%4u==1u;const int w=22,hh=62+int((h>>4)%3u)*8,xl=x-w/2,yt=yb-hh;
 const uint16_t liq=dead?rgb565(16,40,46):rgb565(18,74,62),liqL=dead?rgb565(24,58,64):rgb565(40,140,108),gl=rgb565(120,214,200),dkc=rgb565(5,12,16);
 fillRect(g,{xl,yt+5,w,hh-11},dkc);
 const int top=broken?yb-6-(hh-12)/3:yt+9;
 fillRect(g,{xl+1,top,w-2,yb-6-top},liq);ditherRect(g,xl+1,top,w-2,(yb-6-top)/2,liqL,dead?3:6);fillRect(g,{xl+1,top,w-2,1},liqL);
 if(!broken){   // 中の影（標本）と泡
  const int sy=yt+hh/2+int(std::lround(std::sin(D.tm*.8f+float(h&31u))*2.f));
  if((h>>8)&1u){fillRect(g,{x-3,sy-6,7,9},dkc);fillRect(g,{x-2,sy-8,5,2},dkc);for(int q=0;q<3;q++)fillRect(g,{x-3+q*3,sy+3,1,6+q%2*3},dkc);}
  else{fillRect(g,{x-2,sy-9,5,16},dkc);fillRect(g,{x-5,sy-3,11,3},dkc);px(g,x-1,sy-7,liqL);}
  if(!dead)for(int q=0;q<3;q++){const int by=yb-8-int(pmodf(D.tm*(9.f+float(q)*4.f)+float((h>>12)%40u)+float(q)*17.f,float(hh-20)));px(g,xl+5+q*5,by,gl);}}
 else{for(int q=0;q<w-2;q++){const int jag=int(sh2(h,uint32_t(q/3))%9u);px(g,xl+1+q,top-3-jag%5,gl);if(q%3==0)fillRect(g,{xl+1+q,top-2-jag,1,jag},rgb565(40,84,96));}   // 割れた縁
  px(g,xl-3,yb-1,gl);px(g,xl+w+2,yb-2,gl);px(g,xl+w+5,yb-1,rgb565(40,84,96));}
 fillRect(g,{xl+3,(broken?top:yt+7),1,yb-8-(broken?top:yt+7)},broken?rgb565(40,84,96):gl);fillRect(g,{xl+w-3,(broken?top:yt+10),1,yb-12-(broken?top:yt+10)},rgb565(30,64,72));   // ガラスの照り
 fillRect(g,{xl-1,yt,w+2,5},c[4]);fillRect(g,{xl-1,yt,w+2,1},c[5]);fillRect(g,{xl-1,yt+4,w+2,1},c[1]);fillRect(g,{xl+3,yt-3,w-6,3},c[3]);
 fillRect(g,{xl-2,yb-6,w+4,6},c[4]);fillRect(g,{xl-2,yb-6,w+4,1},c[5]);fillRect(g,{xl-2,yb-1,w+4,1},c[0]);px(g,xl+2,yb-3,dead||broken?col().r:col().s);
 D.hint(xl-1,yt,1,hh);
 if(!broken&&!dead){D.light(x,yb-hh/2,rgb565(70,220,170),18,int(6+5*D.beat));}
 else D.light(xl+2,yb-3,col().r,0,((int(D.tm*1.2f)+int(h>>20))&1)?12:3);
}
// 階の帯で作る壁（本館・実験棟・連絡管の上下）。SH=160 の階ごとに: 天井の板と配管 → タイル → 案内の帯 → 腰壁 → 巾木
inline void drawLabWall(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const int room=D.room,ox=D.ox,oy=D.oy;const float tm=D.tm;const int SH=160,T=32;
 Surface&w=g;const int oyw=oy,yTop=0;
 const uint16_t stripe=room==1?rgb565(150,92,40):rgb565(30,120,124),stripeD=room==1?rgb565(84,50,28):rgb565(16,64,72),mossA=rgb565(22,70,62),mossB=rgb565(38,104,84);
 fillRect(w,w.bounds(),c[2]);
 for(int m=fdiv(oyw,SH);m<=fdiv(oyw+w.h,SH);m++){const int y0=m*SH-oyw;
  // 腰壁の地・水の跡
  fillRect(w,{0,y0+104,w.w,48},c[1]);
  // タイル 1 枚ごとの濃淡・剥がれ・割れ・苔
  for(int n=fdiv(ox,T);n<=fdiv(ox+w.w,T);n++){const int x=n*T-ox;
   for(int r=1;r<5;r++){const uint32_t h=sh2(uint32_t(n+room*57+m*131),uint32_t(r*13+m));const bool lo=r>=3;const int y=y0+(lo?32+r*24:r*T),k=int(h%40u),th=lo?24:T;
    if(k<5)fillRect(w,{x+1,y+1,T-1,th-1},c[lo?2:3]);else if(k<9)fillRect(w,{x+1,y+1,T-1,th-1},c[lo?0:1]);
    else if(k<12)ditherRect(w,x+1,y+1,T-1,th-1,c[lo?2:3],5);
    else if(k<14){fillRect(w,{x+2,y+2,T-3,th-3},c[0]);fillRect(w,{x+2,y+2,T-3,1},rgb565(3,7,11));fillRect(w,{x+2,y+2,1,th-3},rgb565(3,7,11));for(int q=0;q<7;q++){const uint32_t qq=sh2(h,uint32_t(q));px(w,x+4+int(qq%24u),y+4+int((qq>>6)%uint32_t(th-8)),c[(qq>>12)&1u?1:2]);}
     if((h>>9)&1u)for(int q=0;q<6;q++){const uint32_t qq=sh2(h,uint32_t(q+20));px(w,x+3+int(qq%26u),y+th-3-int((qq>>6)%4u),(qq>>10)&1u?mossA:mossB);}}   // 剥がれ（下地と苔）
    else if(k<16){int xx=x+4+int((h>>8)%20u),yy=y+2;for(int q=0;q<th-4;q++){px(w,xx,yy,c[0]);if(q%3==0)px(w,xx+1,yy,c[lo?2:4]);yy++;xx+=int(sh2(h,uint32_t(q))%3u)-1;}}   // ひび
    if(k!=12&&k!=13)px(w,x+2,y+2,c[lo?2:4]);}
   fillRect(w,{x,y0+T,1,120},c[0]);}
  for(int yy:{32,64,128})fillRect(w,{0,y0+yy,w.w,1},c[0]);
  // 水の跡（腰壁の上を横切る暗い帯）と、巾木の苔
  ditherRect(w,0,y0+113,w.w,3,c[0],7);ditherRect(w,0,y0+116,w.w,36,c[0],3);
  for(int x=-pmod(ox,6);x<w.w;x+=6){const uint32_t h=sh2(uint32_t(fdiv(x+ox,6)+m*71),uint32_t(room+5));if(h%3u==0u){const int hh=1+int((h>>3)%5u);fillRect(w,{x+int((h>>8)%4u),y0+152-hh,2,hh},(h>>12)&1u?mossA:mossB);if((h>>13)%4u==0u)px(w,x+1,y0+151-hh,rgb565(70,150,110));}}
  // 案内の帯（色の線・矢印・行き先）
  fillRect(w,{0,y0+96,w.w,8},stripe);fillRect(w,{0,y0+96,w.w,1},rgb565(room==1?196:60,room==1?130:170,room==1?64:170));fillRect(w,{0,y0+103,w.w,1},stripeD);
  for(int n=fdiv(ox-90,96);n<=fdiv(ox+w.w,96);n++){const int x=n*96+20-ox;const uint32_t h=sh2(uint32_t(n+m*19+room*7),77u);const uint16_t ac=rgb565(214,236,232);
   for(int q=0;q<3;q++)fillRect(w,{x+2-q,y0+99-q,1,1+q*2},ac);fillRect(w,{x-6,y0+99,6,1},ac);   // 矢印（右向き）
   if(h%3u==0u){static const char*const lb[6]={"LAB-2","B2","EXIT","R-4","TANK","DOCK"};sign35(w,x+8,y0+87,lb[(h>>4)%6u],c[5]);}
   if((h>>10)%5u==0u)ditherRect(w,x+30,y0+96,18+int((h>>14)%20u),8,c[2],9);}   // 帯の剥がれ
  // 巾木と床の板
  fillRect(w,{0,y0+152,w.w,1},c[4]);fillRect(w,{0,y0+153,w.w,4},c[3]);fillRect(w,{0,y0+157,w.w,3},c[0]);
  // 天井の板・配管の束（太い管・細い管 2 本）・吊り金具・継ぎ手・弁・垂れる水
  fillRect(w,{0,y0,w.w,8},c[0]);fillRect(w,{0,y0+7,w.w,1},c[3]);fillRect(w,{0,y0+8,w.w,24},c[1]);
  fillRect(w,{0,y0+11,w.w,6},c[3]);fillRect(w,{0,y0+11,w.w,1},c[5]);fillRect(w,{0,y0+12,w.w,1},c[4]);fillRect(w,{0,y0+16,w.w,1},c[0]);
  fillRect(w,{0,y0+20,w.w,3},rgb565(64,50,40));fillRect(w,{0,y0+20,w.w,1},rgb565(112,84,58));fillRect(w,{0,y0+25,w.w,3},c[2]);fillRect(w,{0,y0+25,w.w,1},c[4]);fillRect(w,{0,y0+28,w.w,1},c[0]);
  for(int n=fdiv(ox-8,64);n<=fdiv(ox+w.w,64);n++){const int x=n*64+9-ox;const uint32_t h=sh2(uint32_t(n+m*29+room*3),91u);
   fillRect(w,{x,y0+8,2,22},c[4]);fillRect(w,{x+2,y0+8,1,22},c[0]);fillRect(w,{x+26,y0+10,3,8},c[4]);fillRect(w,{x+26,y0+10,1,8},c[5]);
   if(h%4u==0u){fillRect(w,{x+40,y0+6,1,5},c[4]);fillRect(w,{x+37,y0+5,7,2},rgb565(150,54,50));px(w,x+38,y0+5,rgb565(214,100,90));}   // 弁
   if(h%3u==1u){const int L=18+int((h>>6)%60u);ditherRect(w,x+27,y0+32,3,L,c[0],6);ditherRect(w,x+26,y0+32,5,L/3,c[0],4);   // 継ぎ手の下の水垢
    const int dy=int(pmodf(tm*52.f+float(h&127u),150.f));if(dy<118)px(w,x+28,y0+18+dy,c[5]);}
   if(h%7u==3u){const int L=120;fillRect(w,{x+48,y0+28,5,L},c[3]);fillRect(w,{x+48,y0+28,1,L},c[5]);fillRect(w,{x+52,y0+28,1,L},c[0]);fillRect(w,{x+47,y0+60,7,3},c[4]);fillRect(w,{x+47,y0+120,7,3},c[4]);}}   // 立ち下がりの管
  // 非常灯（赤い明滅。灯ごとに間がずれる）
  for(int n=fdiv(ox-30,224);n<=fdiv(ox+w.w+30,224);n++){const uint32_t h=sh2(uint32_t(n+m*5+room*29),33u);if(h%4u==3u)continue;const int x=n*224+40+int(h%120u)-ox,y=y0+33;
   const float ph=pmodf(tm*.9f+float((h>>8)&15u)*.17f,1.6f);const bool on=ph<.55f;
   fillRect(w,{x-5,y,10,6},rgb565(40,16,20));fillRect(w,{x-5,y,10,1},c[4]);fillRect(w,{x-3,y+2,6,3},on?rgb565(255,104,92):rgb565(96,30,34));
   if(on){px(w,x-2,y+2,col().w);ditherRect(w,x-22,y+7,44,22,rgb565(74,22,30),3);ditherRect(w,x-12,y+7,24,12,rgb565(110,30,36),4);}
   if(yTop+y>-20&&yTop+y<g.h+20)D.light(x,yTop+y+3,rgb565(255,80,70),on?18:6,on?13:3);}
  // 階ごとの格子の物（96px の間ごと）
  for(int n=fdiv(ox-96,96);n<=fdiv(ox+w.w,96);n++){const int x=n*96-ox;const uint32_t h=sh2(uint32_t(n+room*211+m*37),13u);const int k=int(h%12u);
   if(room==1){   // 実験棟: 水槽の列・薬品の棚・配電盤
    if(k<6){labTank(D,x+26,y0+152,h>>4);if(k<3)labTank(D,x+62,y0+152,h>>9);}
    else if(k<9){for(int s=0;s<2;s++){const int sy=y0+58+s*22;fillRect(w,{x+8,sy,60,2},c[4]);fillRect(w,{x+8,sy+2,60,1},c[0]);fillRect(w,{x+10,sy+3,2,4},c[3]);fillRect(w,{x+64,sy+3,2,4},c[3]);
      for(int q=0;q<9;q++){const uint32_t qq=sh2(h,uint32_t(q+s*16));if(qq%5u==0u)continue;const int bx=x+11+q*6,bh=4+int((qq>>3)%5u);const int ci=int((qq>>7)%5u);
       static const uint8_t jc[5][3]={{50,150,120},{130,150,160},{150,110,50},{90,70,150},{60,110,150}};const uint16_t jcol=rgb565(jc[ci][0],jc[ci][1],jc[ci][2]);
       fillRect(w,{bx,sy-bh,4,bh},jcol);fillRect(w,{bx,sy-bh,1,bh},rgb565(170,210,210));fillRect(w,{bx+1,sy-bh-1,2,1},c[5]);
       if(ci==0&&(qq>>11)%2u==0u&&yTop+sy>-8&&yTop+sy<g.h+8)D.light(x+13+q*6,yTop+sy-bh/2-1,rgb565(80,230,180),5,int(6+5*D.beat));}}}
    else if(k<11){const int bx=x+20,by=y0+50;fillRect(w,{bx,by,30,40},c[3]);fillRect(w,{bx,by,30,1},c[5]);fillRect(w,{bx,by,1,40},c[4]);fillRect(w,{bx+29,by,1,40},c[0]);fillRect(w,{bx,by+39,30,1},c[0]);fillRect(w,{bx+15,by+2,1,36},c[1]);
     fillRect(w,{bx+4,by+5,8,5},rgb565(232,196,56));for(int q=0;q<8;q+=2)px(w,bx+4+q,by+9-q/2,rgb565(38,34,36));fillRect(w,{bx+18,by+6,9,1},c[1]);fillRect(w,{bx+18,by+9,9,1},c[1]);
     for(int q=0;q<6;q++){const bool on=((int(tm*(.7f+float(q%3)*.4f))+q+int(h>>20))&3)!=0;const uint16_t lc=q%3==0?col().r:q%3==1?col().g:col().s;if(yTop+by>-40&&yTop+by<g.h)D.light(bx+5+(q%3)*4,yTop+by+18+(q/3)*5,lc,0,on?12:2);}
     fillRect(w,{bx+12,by+40,2,62},rgb565(8,10,14));fillRect(w,{bx+17,by+40,1,62},rgb565(40,30,26));}}   // 配電盤と下がる配線
   else{   // 本館・連絡管の下: 掲示板・時計・扉・昇降機・通気口
    if(k<3&&room==0){/* 窓は drawLabWall の後で重ねる */}
    else if(k==3||k==4){const int bx=x+18,by=y0+44;fillRect(w,{bx,by,46,30},rgb565(46,40,38));fillRect(w,{bx,by,46,1},c[5]);fillRect(w,{bx,by,1,30},c[4]);fillRect(w,{bx+45,by,1,30},c[0]);fillRect(w,{bx,by+29,46,1},c[0]);   // 掲示板
     for(int q=0;q<5;q++){const uint32_t qq=sh2(h,uint32_t(q+3));const int qx=bx+3+int(qq%32u),qy=by+3+int((qq>>6)%16u),qw=6+int((qq>>10)%6u),qh=6+int((qq>>13)%5u);
      fillRect(w,{qx,qy,qw,qh},(qq>>16)%3u==0u?rgb565(150,140,96):rgb565(128,150,150));for(int e=2;e<qh-1;e+=2)fillRect(w,{qx+1,qy+e,qw-3,1},rgb565(70,84,88));px(w,qx+qw/2,qy,col().r);}}
    else if(k==5){const int bx=x+48,by=y0+56;disc(w,bx,by,8,c[4]);disc(w,bx,by,6,rgb565(150,170,166));wline(w,bx,by,bx+3,by-3,c[0]);wline(w,bx,by,bx-1,by+4,c[0]);px(w,bx,by-5,c[0]);px(w,bx+5,by,c[0]);}   // 止まった時計
    if(k>=6&&k<9){const int bx=x+30,by=y0+104;const bool lift=k==8;   // 扉（番号の札）・昇降機
     fillRect(w,{bx-2,by-2,lift?46:34,50},c[4]);fillRect(w,{bx-2,by-2,lift?46:34,1},c[5]);fillRect(w,{bx,by,lift?42:30,48},c[2]);fillRect(w,{bx,by,1,48},c[0]);
     if(lift){fillRect(w,{bx+20,by,2,48},c[0]);fillRect(w,{bx+10,by+6,1,36},c[3]);fillRect(w,{bx+31,by+6,1,36},c[3]);fillRect(w,{bx+15,by-10,12,6},c[0]);
      if(yTop+by>-10&&yTop+by<g.h+16)D.light(bx+20,yTop+by-7,col().g,5,((int(tm*.6f)+int(h>>12))&3)?int(7+6*D.beat):2);}
     else{fillRect(w,{bx+4,by+5,22,14},c[0]);fillRect(w,{bx+5,by+6,20,1},c[3]);for(int q=0;q<7;q++)px(w,bx+8+q,by+8+q,c[3]);fillRect(w,{bx+24,by+26,3,2},c[5]);fillRect(w,{bx+3,by+24,20,1},c[3]);
      char nb[5];snprintf(nb,sizeof nb,"%u%02u",unsigned(1+pmod(m,3)),unsigned((h>>12)%40u)+1u);fillRect(w,{bx+35,by+4,15,9},c[0]);sign35(w,bx+37,by+6,nb,c[5]);}
     D.hint(bx-2,yTop+by-2,1,50);}
    else if(k==9||k==10){const int bx=x+26,by=y0+122;fillRect(w,{bx,by,30,18},c[0]);fillRect(w,{bx,by,30,1},c[4]);fillRect(w,{bx,by,1,18},c[4]);for(int q=3;q<16;q+=3){fillRect(w,{bx+2,by+q,26,1},c[3]);}   // 通気口
     for(int q=0;q<5;q++){const uint32_t qq=sh2(h,uint32_t(q+50));px(w,bx+3+int(qq%24u),by+15-int((qq>>6)%3u),mossB);}
     for(int q=0;q<14;q++)if(sh2(h,uint32_t(q+70))%3u)px(w,bx+8+int(h>>9)%12,by+18+q,c[0]);}}}
 }
}
// 本館の窓（外の海が見える帯）。壁を描いた後に、窓の所だけ海で塗り直して桟と照りを置く
inline void drawLabWindows(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const int ox=D.ox,oy=D.oy,SH=160;
 for(int m=fdiv(oy,SH);m<=fdiv(oy+g.h,SH);m++){const int y0=m*SH-oy+40,y1=y0+52,ya=std::max(0,y0),yb=std::min(g.h,y1);if(yb<=ya||yb<=g.y0||ya>=g.y1)continue;
  for(int n=fdiv(ox-96,96);n<=fdiv(ox+g.w,96);n++){const uint32_t h=sh2(uint32_t(n+D.room*211+m*37),13u);if(int(h%12u)>=3)continue;
   const int x=n*96+10-ox,xa_=std::max(0,x),xb=std::min(g.w,x+76);if(xb<=xa_)continue;
   Surface w=g.window({xa_,ya,xb-xa_,yb-ya});labSea(w,D,y1-ya+14-int((D.ay-21.f*TILE)*.05f),xa_,false);
   // 枠と桟・ガラスの照り・割れ
   fillRect(g,{x-3,y0-3,82,3},c[5]);fillRect(g,{x-3,y1,82,2},c[4]);fillRect(g,{x-3,y1+2,82,2},c[0]);fillRect(g,{x-3,y0-3,3,57},c[4]);fillRect(g,{x+76,y0-3,3,57},c[0]);
   fillRect(g,{x+37,y0,3,52},c[3]);fillRect(g,{x+37,y0,1,52},c[5]);fillRect(g,{x,y0+25,76,1},c[3]);
   const uint16_t gl=rgb565(90,150,196),gl2=rgb565(40,88,136);
   for(int q=0;q<12;q++){px(g,x+6+q,y0+16-q,gl2);px(g,x+9+q,y0+16-q,gl);px(g,x+46+q,y0+44-q,gl2);}
   if((h>>6)%3u==0u){const int bx=x+44+int((h>>9)%20u),by=y0+8+int((h>>13)%20u);for(int a=0;a<6;a++){const float an=float(a)*1.05f+float(h&7u)*.2f;const int L=5+int(sh2(h,uint32_t(a))%9u);wline(g,bx,by,bx+int(std::cos(an)*float(L)),by+int(std::sin(an)*float(L)),a&1?gl:rgb565(200,232,236));}}
   D.hint(x-3,y0-3,82,1);D.hint(x-3,y0-3,1,57);
   // 窓の下の水垢
   if((h>>16)&1u){ditherRect(g,x+8+int((h>>17)%50u),y1+4,3,26,c[0],6);}}}
}
// 連絡管: ガラスの管（輪の枠の間に外の海・曲面の照り返し）。上は配管の天井、下は発電機室の壁
inline void drawLabTube(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const int ox=D.ox,oy=D.oy;const float tm=D.tm;
 const int vT=D.V(15.2f),vB=D.V(21.8f),yT=vT-oy,yB=vB-oy;
 D.ex0=yT-16;D.ex1=yB+16;drawLabWall(D);D.ex0=1<<20;D.ex1=-(1<<20);
 // 管の殻（上下の鉄の帯・鋲）
 for(int s=0;s<2;s++){const int y=s?yB:yT-14;fillRect(g,{0,y,g.w,14},c[3]);fillRect(g,{0,y,g.w,1},c[5]);fillRect(g,{0,y+1,g.w,2},c[4]);fillRect(g,{0,y+11,g.w,3},c[1]);fillRect(g,{0,y+(s?13:13),g.w,1},c[0]);
  for(int x=-pmod(ox,12);x<g.w;x+=12){px(g,x+5,y+6,c[5]);px(g,x+5,y+7,c[0]);}
  if(s==0)for(int x=-pmod(ox,48);x<g.w;x+=48){fillRect(g,{x+10,y+4,16,2},rgb565(232,196,56));for(int q=0;q<16;q+=4)fillRect(g,{x+10+q,y+4,2,2},rgb565(38,34,36));}}
 // ガラスの向こうの海
 {const int ya=std::max(0,yT),yb=std::min(g.h,yB);if(yb>ya&&yb>g.y0&&ya<g.y1){Surface w=g.window({0,ya,g.w,yb-ya});labSea(w,D,yB-ya-22-int((D.ay-18.5f*TILE)*.06f),0,false);}}
 // 曲面の照り返し: 上に細い明るい線と、その下の淡い帯・下は暗く回り込む。ガラスの継ぎ目の斜めの照り
 {const uint16_t hl=rgb565(150,208,226),hm=rgb565(44,98,140),dk=rgb565(4,11,24);const int hh=yB-yT;
  ditherRect(g,0,yT,g.w,5,dk,9);ditherRect(g,0,yT+hh/9+3,g.w,hh/7,hm,3);ditherRect(g,0,yT+hh/9+3,g.w,3,hm,6);
  for(int x=-pmod(ox,37);x<g.w;x+=37){const uint32_t h=sh2(uint32_t(fdiv(x+ox,37)),53u);fillRect(g,{x+int(h%9u),yT+hh/9,12+int((h>>4)%18u),1},hl);if((h>>9)&1u)fillRect(g,{x+int(h%9u)+3,yT+hh/9+1,8,1},hm);}
  ditherRect(g,0,yB-hh/5,g.w,hh/5,dk,4);ditherRect(g,0,yB-hh/10,g.w,hh/10,dk,8);
  for(int x=-pmod(ox,53);x<g.w;x+=53){const uint32_t h=sh2(uint32_t(fdiv(x+ox,53)),57u);fillRect(g,{x+int(h%20u),yB-hh/6,6+int((h>>5)%10u),1},hm);}}
 // 輪の枠（132px ごと。太い輪が手前へふくらんで見えるよう、中ほどを明るく）と、枠の間のガラスの斜めの照り・ひび
 for(int n=fdiv(ox-20,132);n<=fdiv(ox+g.w,132);n++){const int x=n*132+30-ox;const uint32_t h=sh2(uint32_t(n+600),19u);
  for(int q=0;q<14;q++){px(g,x+34+q,yT+40-q,rgb565(96,160,200));px(g,x+38+q,yT+40-q,rgb565(48,100,146));px(g,x+84+q,yT+92-q,rgb565(48,100,146));}
  if(h%3u==0u){const int bx=x+50+int((h>>4)%50u),by=yT+30+int((h>>10)%60u);for(int a=0;a<7;a++){const float an=float(a)*.9f+float(h&7u)*.2f;const int L=6+int(sh2(h,uint32_t(a))%12u);wline(g,bx,by,bx+int(std::cos(an)*float(L)),by+int(std::sin(an)*float(L)),a&1?rgb565(120,180,214):rgb565(206,236,240));}
   for(int q=0;q<3;q++){const int dy=int(pmodf(tm*30.f+float(q)*23.f+float(h&31u),70.f));px(g,bx-2+q*2,by+dy,rgb565(150,208,226));}}   // 漏れる水
  fillRect(g,{x,yT-16,12,yB-yT+32},c[3]);fillRect(g,{x,yT-16,1,yB-yT+32},c[5]);fillRect(g,{x+1,yT-16,2,yB-yT+32},c[4]);fillRect(g,{x+9,yT-16,3,yB-yT+32},c[1]);fillRect(g,{x+11,yT-16,1,yB-yT+32},c[0]);
  ditherRect(g,x+3,yT+(yB-yT)/4,6,(yB-yT)/2,c[4],6);
  for(int y=yT-10;y<yB+14;y+=14){px(g,x+5,y,c[5]);px(g,x+5,y+1,c[0]);}
  fillRect(g,{x-3,yT-4,18,4},c[4]);fillRect(g,{x-3,yT-4,18,1},c[5]);fillRect(g,{x-3,yB,18,4},c[4]);fillRect(g,{x-3,yB+3,18,1},c[0]);
  D.hint(x,yT,1,yB-yT);
  if(h%2u==0u){const bool on=((int(tm*.8f)+int(h>>8))&7)!=0;fillRect(g,{x+3,yT-12,6,3},on?rgb565(196,248,238):rgb565(40,60,66));D.light(x+6,yT-11,rgb565(120,240,226),on?14:0,on?int(8+4*D.beat):2);}}
 D.hint(0,yT,g.w,1);D.hint(0,yB,g.w,1);
}
// 沈んだ連絡橋: 外の海。研究所の建物の影（灯りの残る窓・赤い標識灯）・折れた橋桁（トラス）と橋脚・垂れた鉄筋
inline void drawLabBridge(DunWall&D){
 Surface&g=D.g;const int ox=D.ox,oy=D.oy;const float tm=D.tm;
 const int gy=D.H/2+int((24.5f*TILE-D.ay)*.3f);
 labSea(g,D,gy,0,true);
 // 研究所の建物の影（視差 0.3）
 {const float pf=.3f;const int fx=int(std::floor(D.ax*pf))-D.W/2+D.xa;const uint16_t bc=rgb565(6,18,40),be=rgb565(12,32,62),wn=rgb565(3,10,24);
  for(int i=fdiv(fx-140,170);i<=fdiv(fx+g.w,170);i++){const uint32_t h=sh2(uint32_t(i+70),23u);if(h%4u==0u)continue;const int x=i*170+int((h>>4)%60u)-fx,bw=60+int((h>>10)%50u),bh=46+int((h>>16)%84u),y=gy-bh+6;
   fillRect(g,{x+bw,gy-34,170-bw,7},bc);fillRect(g,{x+bw,gy-34,170-bw,1},be);for(int q=x+bw+10;q<x+170;q+=22)fillRect(g,{q,gy-35,2,9},bc);   // 棟をつなぐ連絡管
   fillRect(g,{x,y,bw,bh+40},bc);fillRect(g,{x,y,bw,1},be);fillRect(g,{x,y,1,bh},be);
   if((h>>5)&1u){const int r=bw/4,dx=x+bw*2/3;for(int q=0;q<r;q+=2){const int ww=int(std::sqrt(float(r*r-q*q)));fillRect(g,{dx-ww,y-q-2,ww*2,2},bc);px(g,dx-ww,y-q-2,be);}fillRect(g,{dx-r/2,y-r,r,1},be);}   // 観測の丸屋根
   else{fillRect(g,{x+bw/3,y-10,bw/4,10},bc);fillRect(g,{x+bw/3,y-10,bw/4,1},be);}
   for(int wy=y+8;wy<gy-14;wy+=13)for(int wx=x+6;wx<x+bw-8;wx+=11){const uint32_t q=sh2(h,uint32_t(wx-x+wy*3-y*3));if(q%11u==0u){fillRect(g,{wx,wy,6,6},rgb565(30,110,110));px(g,wx+1,wy+1,rgb565(120,230,214));D.light(wx+3,wy+3,rgb565(60,200,190),5,5);}else fillRect(g,{wx,wy,6,6},wn);}
   if((h>>3)&1u){const int tx=x+bw/3+bw/8;fillRect(g,{tx,y-30,2,20},be);const bool on=pmodf(tm+float(i),2.2f)<.5f;if(on)px(g,tx,y-31,col().r);D.light(tx,y-31,col().r,on?12:0,on?13:2);}}}
 // 折れた橋桁（視差 0.55。上弦・下弦・斜材）。96px ごとの間が、所々で落ちている
 {const int vg=D.V(20.3f),yg=vg-oy;const uint16_t gc=rgb565(14,34,58),ge=rgb565(40,76,104),gd=rgb565(6,16,32);
  for(int n=fdiv(ox-96,96);n<=fdiv(ox+g.w,96);n++){const int x=n*96-ox;const uint32_t h=sh2(uint32_t(n+800),29u);const bool gone=h%4u==0u;const int sag=gone?0:int((h>>4)%3u);
   if(!gone){fillRect(g,{x,yg+sag,96,5},gc);fillRect(g,{x,yg+sag,96,1},ge);fillRect(g,{x,yg+26+sag,96,4},gc);fillRect(g,{x,yg+26+sag,96,1},ge);fillRect(g,{x,yg+30+sag,96,1},gd);
    for(int q=0;q<96;q+=24){fillRect(g,{x+q,yg+5+sag,3,21},gc);fillRect(g,{x+q,yg+5+sag,1,21},ge);wline(g,x+q+3,yg+5+sag,x+q+23,yg+25+sag,gc);wline(g,x+q+4,yg+5+sag,x+q+24,yg+25+sag,gd);}
    for(int q=6;q<96;q+=12){px(g,x+q,yg+2+sag,ge);}
    if((h>>8)%3u==0u){const int L=14+int((h>>11)%30u);for(int q=0;q<L;q++)px(g,x+40+int(std::lround(std::sin(tm*.9f+float(q)*.2f)*float(q)*.08f)),yg+30+q,gd);}
    if(pmod(n,3)==0)D.hint(x,yg+sag,96,1);}
   else{for(int e=0;e<2;e++){const int bx=e?x+92:x+2,dir=e?-1:1;for(int q=0;q<3;q++){const int L=8+int(sh2(h,uint32_t(q+e*5))%16u);wline(g,bx,yg+2+q*12,bx+dir*L,yg+2+q*12+L/2+q*2,gc);px(g,bx+dir*L,yg+2+q*12+L/2+q*2,ge);}}}
   if(pmod(n,2)==0){fillRect(g,{x+42,yg+30,12,g.h},gc);fillRect(g,{x+42,yg+30,1,g.h},ge);fillRect(g,{x+52,yg+30,2,g.h},gd);fillRect(g,{x+38,yg+30,20,5},gc);fillRect(g,{x+38,yg+30,20,1},ge);
    for(int y=yg+50;y<g.h;y+=34){fillRect(g,{x+43,y,10,1},gd);if(sh2(h,uint32_t(y+oy))%3u==0u)fillRect(g,{x+45,y+8,3,5},rgb565(18,60,60));}}}}
 // 手前の影（視差 0.8）: 垂れた索と、折れた鉄骨
 {const float pn=SHIP_PAR_NEAR;const int oxn=int(std::floor(D.ax*pn))-D.W/2+D.xa;const uint16_t c0=rgb565(3,8,18),c1=rgb565(10,24,42);
  for(int i=fdiv(oxn-40,300);i<=fdiv(oxn+g.w+40,300);i++){const uint32_t h=sh2(uint32_t(i+1400),17u);if(h%3u==0u)continue;const int x=i*300+50+int((h>>8)%180u)-oxn;
   if((h>>3)&1u){fillRect(g,{x,0,9,g.h},c0);fillRect(g,{x,0,1,g.h},c1);for(int y=-pmod(int(D.ay*pn),64);y<g.h;y+=64){wline(g,x,y,x+8,y+20,c1);fillRect(g,{x-3,y+30,15,3},c0);}}
   else{const int L=g.h*2/3+int((h>>12)%60u);for(int q=0;q<L;q++){const int xx=x+int(std::lround(std::sin(tm*.5f+float(q)*.04f+float(i))*float(q)*.05f));fillRect(g,{xx,q,2,1},c0);if(q%9==0)px(g,xx,q,c1);}}}}
}
// 手前の柱（視差 0.8）。本館・実験棟・連絡管
inline void drawLabNear(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const float pn=SHIP_PAR_NEAR;const int oxn=int(std::floor(D.ax*pn))-D.W/2+D.xa,oyn=int(std::floor(D.ay*pn))-D.H/2;
 const uint16_t c0=rgb565(kLabRamp[D.room][0][0]*2/3,kLabRamp[D.room][0][1]*2/3,kLabRamp[D.room][0][2]*2/3+2);
 for(int i=fdiv(oxn-30,290);i<=fdiv(oxn+g.w+30,290);i++){const uint32_t h=sh2(uint32_t(i+D.room*131+700),17u);if(h%4u==0u)continue;const int x=i*290+40+int((h>>8)%180u)-oxn;
  if(D.room==1&&(h>>3)%3u==0u){   // 垂れた配線の束
   for(int k=0;k<3;k++){const int L=g.h/2+int(sh2(h,uint32_t(k))%90u)-pmod(oyn,40);for(int q=0;q<L;q++){fillRect(g,{x+k*4+int(std::lround(std::sin(float(q)*.05f+float(k)+D.tm*.4f)*2.f)),q,2,1},c0);}}continue;}
  fillRect(g,{x,0,13,g.h},c0);fillRect(g,{x,0,1,g.h},c[2]);fillRect(g,{x+12,0,1,g.h},c[1]);
  for(int y=-pmod(oyn,128);y<g.h;y+=128){fillRect(g,{x-3,y,19,5},c0);fillRect(g,{x-3,y,19,1},c[2]);for(int q=0;q<13;q+=4)fillRect(g,{x+q,y+12,2,5},rgb565(70,58,20));}}
}
#include "dive3_dunwall45.h"   // 星船の格納庫（D4）・冬眠区画（D5）の奥の壁
#include "dive3_dunwall678.h"   // 結晶の書庫（D6）・落ちた軌道塔（D7）・核への回廊（D8）の奥の壁
inline void drawDunRoom(Surface&g,const Scenery&S,ShipWork&wk,int dun,int room,float tm,float ax,float ay,int W,int H,int xa){
 if(room<0||room>=SHIP_ROOMS)room=room<0?0:SHIP_ROOMS-1;const float p=SHIP_PAR;
 DunWall D{g,S,wk,room,W,H,xa,int(std::floor(ax*p))-W/2+xa,int(std::floor(ay*p))-H/2,tm,coreBeat(tm),ax,ay,{}};
 if(dun>=5){if(room>2&&dun!=6)room=2;D.room=room;drawLibRoom(D,dun);return;}
 if(dun==3){D.ramp(kHangarRamp[room]);drawHangarWall(D);drawHangarNear(D);return;}
 if(dun==4){if(room>2)room=2;D.room=room;D.ramp(kCryoRamp[room]);drawCryoWall(D);drawCryoNear(D);return;}
 if(dun==1){D.ramp(kCaveRamp[room]);if(room==2)drawCaveLake(D);else drawCave(D);return;}
 D.ramp(kLabRamp[room]);
 if(room==3){drawLabBridge(D);return;}
 if(room==2)drawLabTube(D);else{drawLabWall(D);if(room==0)drawLabWindows(D);}
 drawLabNear(D);
}
}
