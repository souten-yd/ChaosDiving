// 結晶の書庫（D6）・落ちた軌道塔（D7）・核への回廊（D8）の奥の壁。dive3_dunwall.h の中から読み込む（DunWall・wline・vn1・ditherRect を使う）。
// 絵は全部コードの矩形と点（素材は増やさない）。決まり（当たり・仕掛け・報酬）にはかかわらない見た目だけの層。D4・D5（dive3_dunwall45.h）と同じ枠組み: 視差 0.55 の壁＋奥（0.3 以下）＋手前（0.8）の 3 層・光は D.light・暗がりに残す形は D.hint。
//  D6 … 書庫の塔＝高い書架が立ち上がる吹き抜け。書架の本の背・結晶が書架へ食い込む脈（脈打つ）・奥に結晶の柱。閲覧の間＝石のアーチの列と吊りランタンの暖色の光の輪（ゆらぐ）・奥に本棚の列。
//        結晶の温室＝ガラスの骨組み（照りの斜線）の向こうに結晶の林が青白く交互に脈打つ・手前に大きな結晶の影。
//  D7 … 塔の先端＝裂けた尖塔の骨組み（トラスと折れた板）の向こうに暗い海と星（またたく・遠い波）・折れ口の赤い警告灯。居住区＝装甲板の壁に細長い窓の列（内側の暖色灯・部屋の影が奥で視差）。
//        発電区画＝巨大なタービンの影（羽根が回る）と黄の電光の走り（8Hz で形が変わる）。千切れたケーブル＝垂れ下がる太いケーブルの束（揺れる）と切れ口の火花・奥にもう 1 層の細いケーブル。
//  D8 … 回廊＝肉の管の壁（細胞の濃淡・肋の輪）に走る血管の発光（シアンと金。光の玉が脈で流れる）。核の外郭＝殻の内側の膜（六角の細胞）と骨の肋が遠くの核へ向かう・核の光が脈で遠くに膨らむ。
//        信号の間＝丸い広間の奥に核の信号の環が外へ広がる（環ごとに明るさが落ちる）・壁の肉の肋。
// 計算量: 矩形・点・細い線だけ（D5 の壁と同じ桁。半透明の重ねは使わず、光のにじみは網目）。
#pragma once
static const uint8_t kLibRamp[3][6][3]={
 {{8,10,28},{16,22,52},{28,38,80},{46,62,120},{78,104,170},{150,186,240}},   // 書庫の塔: 青紫の闇
 {{18,11,12},{34,22,20},{52,36,28},{78,56,40},{110,80,58},{166,124,88}},    // 閲覧の間: 古い木と石の暖色
 {{6,16,36},{12,30,62},{20,48,92},{34,76,130},{64,118,176},{140,200,236}}};   // 結晶の温室: ガラスの青
static const uint8_t kTwrRamp[4][6][3]={
 {{4,6,14},{9,13,27},{17,23,43},{32,41,64},{60,71,98},{126,136,158}},       // 塔の先端: 暗い海の青灰
 {{12,10,11},{24,20,21},{38,32,32},{58,51,50},{88,78,72},{134,120,106}},    // 居住区: 暖かい灰
 {{8,10,12},{16,20,24},{28,34,40},{45,53,61},{70,80,90},{114,124,132}},     // 発電区画: 鋼
 {{8,8,12},{16,16,22},{28,28,37},{44,44,57},{67,67,82},{106,106,124}}};     // 千切れたケーブル: 紫がかった鋼
static const uint8_t kCorRamp[3][6][3]={
 {{18,6,22},{32,10,37},{50,16,55},{75,24,78},{106,36,106},{154,66,152}},    // 回廊: 赤紫の肉
 {{16,5,14},{30,9,26},{49,14,39},{73,20,55},{104,30,75},{150,58,104}},      // 核の外郭: 赤みの殻
 {{10,4,24},{20,8,45},{34,12,69},{55,18,99},{84,28,134},{132,58,178}}};     // 信号の間: 深い紫
// 円の形の網目のにじみ（半透明を使わない光）。lvl は ditherRect と同じ 0..16
inline void dHalo(Surface&g,int cx,int cy,int r,uint16_t c,int lvl){for(int y=std::max(-r,g.y0-cy);y<=std::min(r,g.y1-1-cy);y++){   // 帯の外の行は計算しない
 const int w=int(std::sqrt(float(r*r-y*y)));ditherRect(g,cx-w,cy+y,w*2+1,1,c,lvl);}}
inline float dPul(float tm,uint32_t h,float sp){return .5f+.5f*std::sin(tm*sp+float(h&255u)*.05f);}
// 視差 p の壁の原点（面の座標へ）
inline int wOx(const DunWall&D,float p){return int(std::floor(D.ax*p))-D.W/2+D.xa;}
inline int wOy(const DunWall&D,float p){return int(std::floor(D.ay*p))-D.H/2;}
// 縦長の結晶（柱）。(x,yb) は根元の中央・w 幅・h 高さ。左の面は明・右は暗・中央に稜線。先は 4 段で細る
inline void crystalPillar(Surface&g,int x,int yb,int w,int h,uint16_t cl,uint16_t cd,uint16_t ch){
 const int bh=h>8?h-8:1;fillRect(g,{x-w/2,yb-bh,w/2,bh},cl);fillRect(g,{x,yb-bh,w-w/2,bh},cd);fillRect(g,{x,yb-bh,1,bh},ch);
 for(int k=0;k<4;k++){const int ww=std::max(1,w-k*(w/4+1));fillRect(g,{x-ww/2,yb-bh-k-1,ww/2,1},cl);fillRect(g,{x,yb-bh-k-1,ww-ww/2,1},cd);}
 px(g,x,yb-h,ch);
}
// 石積みの壁（レンガ。段ごとに半分ずれる）。pw×ph・濃淡は 1 枚ごと
inline void brickBg(DunWall&D,int ox,int oy,int pw,int ph,int seed,int toneLo=1){
 Surface&g=D.g;const uint16_t*c=D.c;
 for(int m=fdiv(oy,ph);m<=fdiv(oy+g.h,ph);m++){const int sh=(m&1)*pw/2;
  for(int n=fdiv(ox-sh,pw);n<=fdiv(ox-sh+g.w,pw);n++){const uint32_t h=sh2(uint32_t(n+seed),uint32_t(m*11+3));const int x=n*pw+sh-ox,y=m*ph-oy;
   fillRect(g,{x,y,pw,ph},c[toneLo]);const int k=int(h%7u);if(k<5)ditherRect(g,x+1,y+1,pw-2,ph-2,c[toneLo+1],2+k*2);
   fillRect(g,{x,y,pw,1},c[toneLo+2]);fillRect(g,{x,y+ph-1,pw,1},c[0]);fillRect(g,{x+pw-1,y,1,ph},c[0]);
   if((h>>6)%17u==0u)for(int q=0;q<6;q++)px(g,x+4+int(sh2(h,uint32_t(q))%uint32_t(pw-8)),y+3+int(sh2(h,uint32_t(q+9))%uint32_t(ph-5)),c[0]);}}   // 石の欠け
}
// 書架 1 つ。x 左・w 幅・yb 床の y・tiers 段。tier の高さは 26。本の背（色違い・高さ違い・抜け・傾き）・結晶が食い込む段（cry>0: 段ごとに 1/cry の確率）・脇に梯子
inline void libShelf(DunWall&D,int x,int yb,int w,int tiers,uint32_t h,int cry){
 Surface&g=D.g;const uint16_t*c=D.c;const int TH=26;const float tm=D.tm;
 static const uint16_t bk[8]={rgb565(138,56,48),rgb565(150,104,62),rgb565(66,92,160),rgb565(66,128,108),rgb565(118,80,140),rgb565(170,140,78),rgb565(190,176,150),rgb565(96,54,40)};
 const int top=yb-tiers*TH;if(top>g.h||yb<0)return;
 fillRect(g,{x,top,w,tiers*TH},c[0]);
 const int t0=std::max(0,(-top)/TH-1),t1=std::min(tiers,(g.h-top)/TH+2);
 for(int t=t0;t<t1;t++){const int ty=yb-(t+1)*TH;const uint32_t th=sh2(h,uint32_t(t*7+3));
  const int tier_h=TH-3;int bx=x+4;
  while(bx<x+w-7){const uint32_t bh=sh2(th,uint32_t(bx));const int bw=3+int(bh%4u),bhh=11+int((bh>>4)%12u);
   if((bh>>9)%10u==0u){bx+=bw+2;continue;}
   const uint16_t bc=(bh>>12)%5u==0u?c[3]:bk[(bh>>14)%8u];const bool lean=(bh>>20)%11u==0u;
   if(lean){wline(g,bx,ty+tier_h,bx+7,ty+tier_h-bhh+2,bc);wline(g,bx+1,ty+tier_h,bx+8,ty+tier_h-bhh+2,bc);}
   else{fillRect(g,{bx,ty+tier_h-bhh,bw,bhh},bc);px(g,bx,ty+tier_h-bhh,c[5]);fillRect(g,{bx+bw-1,ty+tier_h-bhh,1,bhh},c[0]);if((bh>>17)&1u)fillRect(g,{bx,ty+tier_h-bhh+3,bw,1},rgb565(220,190,110));if((bh>>18)%5u==0u)fillRect(g,{bx,ty+tier_h-5,bw,1},rgb565(220,190,110));}
   bx+=bw+((bh>>22)%3u==0u?1:0);}
  if(cry>0&&int(th%uint32_t(cry))==0){const int cx=x+10+int((th>>6)%uint32_t(std::max(1,w-26)));const float pl=dPul(tm,th,2.2f);
   const uint16_t cl=pl>.5f?rgb565(200,232,255):rgb565(140,190,248),cd=rgb565(52,92,188);crystalPillar(g,cx,ty+tier_h,7,18+int((th>>9)%12u),cl,cd,rgb565(244,252,255));crystalPillar(g,cx+6,ty+tier_h,5,11,cd,rgb565(34,58,130),cl);
   dHalo(g,cx+3,ty+tier_h-12,16,rgb565(40,80,160),int(2+pl*3.f));D.light(cx,ty+tier_h-12,rgb565(120,180,255),14,int(5+7*pl));}
  fillRect(g,{x,ty+TH-3,w,3},c[3]);fillRect(g,{x,ty+TH-3,w,1},c[4]);fillRect(g,{x,ty+TH,w,1},c[0]);}
 fillRect(g,{x-4,top-3,5,tiers*TH+3},c[3]);fillRect(g,{x-4,top-3,1,tiers*TH+3},c[5]);fillRect(g,{x+w-1,top-3,5,tiers*TH+3},c[2]);fillRect(g,{x+w+4,top-3,1,tiers*TH+3},c[0]);
 fillRect(g,{x-4,top-6,w+9,4},c[3]);fillRect(g,{x-4,top-6,w+9,1},c[5]);D.hint(x-4,top-6,w+9,1);D.hint(x-4,0,1,g.h);D.hint(x+w+4,0,1,g.h);
 if((h>>5)&1u){const int lx=x+w+9;for(int y=std::max(0,top);y<yb&&y<g.h;y++){px(g,lx,y,c[4]);px(g,lx+6,y,c[3]);if(y%7==0)fillRect(g,{lx,y,7,1},c[3]);}}   // 梯子
}
// 書庫の塔・閲覧の間・結晶の温室
inline void drawLibraryWall(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const int room=D.room,W=g.w;const float tm=D.tm;
 const uint16_t cl=rgb565(130,186,255),ch=rgb565(232,246,255),cd=rgb565(50,90,180);
 const int oxf=wOx(D,.28f),oyf=wOy(D,.28f),ox=D.ox,oy=D.oy,gyW=D.V(25.8f)-oy,gyF=int(25.8f*TILE*.28f)-oyf;   // gyW・gyF: 壁・奥の床の y（部屋の床の行 25.8）
 if(room==0){   // ---- 書庫の塔: 吹き抜け。奥に結晶の柱が脈打ち、書架の壁には所々に隙間がある
  fillRect(g,g.bounds(),c[0]);for(int y=0;y<g.h;y+=10)ditherRect(g,0,y,W,10,c[1],int(clampf(float(y+oy)/300.f,0.f,1.f)*10.f)+3);
  for(int i=fdiv(oxf-80,150);i<=fdiv(oxf+W+80,150);i++){const uint32_t h=sh2(uint32_t(i+60),11u);const int x=i*150+int(h%60u)-oxf,w=16+int((h>>6)%20u),hh=260+int((h>>10)%260u);   // 奥の結晶の柱（視差 0.28）
   const float pl=dPul(tm,h,1.3f);dHalo(g,x,gyF-hh/2,44,rgb565(26,46,110),int(2+pl*3.f));crystalPillar(g,x,gyF+30,w,hh,pl>.5f?rgb565(70,110,210):rgb565(54,86,170),rgb565(26,44,104),rgb565(130,170,240));
   crystalPillar(g,x+w,gyF+30,w/2+2,hh*2/3,rgb565(48,76,160),rgb565(22,38,92),rgb565(96,136,220));if(pl>.5f)D.light(x,gyF-hh/2,rgb565(90,140,240),30,int(4+pl*5));}
  for(int i=fdiv(ox-100,128);i<=fdiv(ox+W+100,128);i++){const uint32_t h=sh2(uint32_t(i+9),23u);if(h%4u==0u)continue;   // 書架の壁（中景）
   const int x=i*128-ox+int((h>>4)%14u),tiers=9+int((h>>9)%8u);libShelf(D,x,gyW,86,tiers,h,2);}
  for(int i=fdiv(ox-60,256);i<=fdiv(ox+W+60,256);i++){const uint32_t h=sh2(uint32_t(i+21),71u);const int x=i*256+60+int((h>>3)%120u)-ox;   // 結晶の脈（昇る光の玉）
   int xx=x;const float ph=pmodf(tm*.45f+float(h&15u)*.1f,1.f);for(int y=gyW;y>-8;y-=2){xx+=int(sh2(h,uint32_t(y+9000))%3u)-1;px(g,xx,y,rgb565(70,120,220));if(int(float(gyW-y)/(float(gyW)+8.f)*100.f)==int(ph*100.f)){disc(g,xx,y,2,ch);dHalo(g,xx,y,9,rgb565(60,100,200),4);D.light(xx,y,cl,14,9);}}}
 }
 else if(room==1){   // ---- 閲覧の間: 石のアーチの列・吊りランタン・奥に本棚
  brickBg(D,ox,oy,40,20,300,1);
  const int CELL=192,PIER=22,R=(CELL-2*PIER)/2,spring=D.V(13.5f)-oy;
  for(int i=fdiv(ox-CELL,CELL);i<=fdiv(ox+W+CELL,CELL);i++){const int x0=i*CELL-ox,cxm=x0+CELL/2;const uint32_t h=sh2(uint32_t(i+40),13u);
   for(int y=std::max(0,spring-R);y<g.h;y++){const int dy=spring-y;const int hw=dy>0?int(std::sqrt(float(std::max(0,R*R-dy*dy)))):R;if(hw<=0)continue;   // 開口部の中身（奥の本棚・暗い闇）
    const int ww=hw*2;fillRect(g,{cxm-hw,y,ww,1},c[0]);}
   const int bt=int(spring-R),oxm=wOx(D,.3f);   // 奥の本棚（視差 0.3）
   for(int m=0;m<12;m++){const int sy=spring-R+10+m*24;if(sy>g.h)break;if(sy<-24)continue;const int dyc=spring-(sy+10);const int hw=dyc>0?int(std::sqrt(float(std::max(0,R*R-dyc*dyc))))-6:R-3;if(hw<10)continue;
    fillRect(g,{cxm-hw,sy+20,hw*2,3},c[2]);for(int b=-hw;b<hw;b+=5){const uint32_t bh=sh2(uint32_t(b+(oxm+x0)/5+m*31),uint32_t(i&3));if(bh%4u==0u)continue;const int bhh=9+int(bh%11u);fillRect(g,{cxm+b+((oxm%5)),sy+20-bhh,3,bhh},bh%3u==0u?c[3]:c[2]);}}
   for(int y=std::max(0,spring-R-8);y<g.h;y++){const int dy=spring-y;const int hw=dy>0?int(std::sqrt(float(std::max(0,R*R-dy*dy)))):R;if(hw<=0)continue;   // アーチの縁（石の帯）
    const int e=y<spring?9:0;if(e){fillRect(g,{cxm-hw-e,y,e,1},c[4]);fillRect(g,{cxm+hw,y,e,1},c[3]);px(g,cxm-hw-e,y,c[5]);}}
   fillRect(g,{x0,spring,PIER,g.h},c[3]);fillRect(g,{x0,spring,3,g.h},c[5]);fillRect(g,{x0+PIER-3,spring,3,g.h},c[0]);for(int y=spring+30;y<g.h;y+=46){fillRect(g,{x0-3,y,PIER+6,5},c[4]);fillRect(g,{x0-3,y,PIER+6,1},c[5]);}   // 柱と帯
   D.hint(x0,spring,PIER,g.h);D.hint(cxm-R,spring-2,R*2,1);
   if(h%3u!=0u){const int lx=cxm+int(h%30u)-15,sw=int(std::lround(std::sin(tm*.7f+float(h&15u))*3.f)),ly=spring-int(R*.6f)+int((h>>6)%40u);   // 吊りランタン
    for(int y=0;y<ly;y+=3)px(g,lx+sw*y/(ly+1),y,c[4]);const int fl=int(tm*6.f+float(h&7u))%4;
    fillRect(g,{lx+sw-5,ly,11,13},c[0]);fillRect(g,{lx+sw-4,ly+1,9,11},rgb565(250,190,100));fillRect(g,{lx+sw-4,ly+1,9,2},rgb565(255,232,176));fillRect(g,{lx+sw-6,ly-3,13,3},c[4]);fillRect(g,{lx+sw-6,ly-3,13,1},c[5]);
    dHalo(g,lx+sw,ly+7,38+fl,rgb565(110,64,28),2);dHalo(g,lx+sw,ly+7,22,rgb565(190,116,50),3);D.light(lx+sw,ly+7,rgb565(255,198,112),24+fl,int(7+fl));}}
 }
 else{   // ---- 結晶の温室: ガラスの骨組みの向こうの結晶の林
  fillRect(g,g.bounds(),c[0]);for(int y=0;y<g.h;y+=10)ditherRect(g,0,y,W,10,c[1],int(clampf(float(y+oy)/500.f,0.f,1.f)*8.f)+4);
  for(int i=fdiv(oxf-80,100);i<=fdiv(oxf+W+80,100);i++){const uint32_t h=sh2(uint32_t(i+500),17u);if(h%6u==0u)continue;const int x=i*100+int(h%50u)-oxf;   // 結晶の林（奥）。群ごとに脈の位相が違う
   const float pl=dPul(tm,h,1.6f);const uint16_t lc=pl>.66f?rgb565(170,222,255):pl>.33f?rgb565(110,170,244):rgb565(76,126,214),dc=rgb565(32,60,144);const int hh=80+int((h>>8)%170u);
   crystalPillar(g,x,gyF+30,16+int((h>>5)%9u),hh,lc,dc,ch);crystalPillar(g,x+15,gyF+30,10,hh*2/3,dc,rgb565(20,36,98),lc);crystalPillar(g,x-12,gyF+30,9,hh/2,lc,dc,ch);
   dHalo(g,x,gyF+30-hh/2,30,rgb565(36,76,150),int(2+pl*4.f));D.hint(x-4,gyF+30-hh,10,hh);if(pl>.4f)D.light(x,gyF+30-hh+6,rgb565(130,200,255),18,int(4+pl*9));}
  for(int n=fdiv(ox,96);n<=fdiv(ox+W,96);n++){const int x=n*96-ox;fillRect(g,{x,0,6,g.h},c[3]);fillRect(g,{x,0,1,g.h},c[5]);fillRect(g,{x+5,0,1,g.h},c[0]);fillRect(g,{x+2,0,1,g.h},c[4]);D.hint(x,0,1,g.h);}   // ガラスの骨組み: 縦の枠
  for(int m=fdiv(oy,120);m<=fdiv(oy+g.h,120);m++){const int y=m*120-oy;fillRect(g,{0,y,W,6},c[3]);fillRect(g,{0,y,W,1},c[5]);fillRect(g,{0,y+6,W,1},c[0]);fillRect(g,{0,y+2,W,1},c[4]);D.hint(0,y,W,1);   // 横の桁
   for(int n=fdiv(ox,96);n<=fdiv(ox+W,96);n++){const uint32_t qh=sh2(uint32_t(n+800),uint32_t(m+3));const int x=n*96-ox+8,sy=y+14+int(qh%30u);for(int q=0;q<22;q++){px(g,x+q+int((qh>>5)%30u),sy+22-q,q%4==0?c[5]:c[4]);if(q%2==0)px(g,x+q+3+int((qh>>5)%30u),sy+22-q,c[3]);}}}   // ガラスの照り（斜めの筋）
  for(int n=fdiv(ox,96);n<=fdiv(ox+W,96);n++)for(int m=fdiv(oy,120);m<=fdiv(oy+g.h,120);m++){const uint32_t qh=sh2(uint32_t(n+900),uint32_t(m+7));if(qh%5u)continue;const int x=n*96-ox+50,y=m*120-oy+40;for(int q=0;q<6;q++){const float a=float(q)*1.0472f+float(qh&7u)*.2f;wline(g,x,y,x+int(std::cos(a)*float(8+int(qh>>8)%10)),y+int(std::sin(a)*float(8+int(qh>>8)%10)),c[4]);}}   // ガラスのひび
 }
}
inline void drawLibraryNear(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const float pn=SHIP_PAR_NEAR;const int oxn=wOx(D,pn),oyn=wOy(D,pn);
 const uint16_t c0=rgb565(kLibRamp[D.room][0][0],kLibRamp[D.room][0][1],kLibRamp[D.room][0][2]+2),c1=c[2];
 for(int i=fdiv(oxn-60,330);i<=fdiv(oxn+g.w+60,330);i++){const uint32_t h=sh2(uint32_t(i+D.room*97+1500),17u);if(h%3u==0u)continue;const int x=i*330+30+int((h>>8)%200u)-oxn;
  if(D.room==2){const int w=16+int((h>>4)%14u),hh=g.h/2+int((h>>12)%120u);const int yb=g.h+30;   // 手前の大きな結晶の影
   fillRect(g,{x,yb-hh,w,hh},c0);fillRect(g,{x,yb-hh,2,hh},c1);fillRect(g,{x+w/2-3,yb-hh-6,w/2+6,6},c0);fillRect(g,{x+w/2,yb-hh-10,w/4+2,4},c0);}
  else{fillRect(g,{x,0,13,g.h},c0);fillRect(g,{x,0,1,g.h},c1);fillRect(g,{x+12,0,1,g.h},c[0]);   // 手前の柱（書庫は太い書架の脚・閲覧の間は石の柱）
   for(int y=-pmod(oyn,150);y<g.h;y+=150){fillRect(g,{x-4,y,21,6},c0);fillRect(g,{x-4,y,21,1},c1);}}}
}
// ================= D7 落ちた軌道塔 =================
// 垂れるケーブル 1 本（上の端から長さ L まで。揺れる・太さ 4px）。(bx) は根元の x・yTop は根元の y。端に銅の切り口
inline void twrCable(DunWall&D,int bx,int yTop,int L,uint32_t h,int th,bool spark){
 Surface&g=D.g;const uint16_t*c=D.c;const float tm=D.tm;int lastx=bx;
 for(int y=0;y<L;y++){const int yy=yTop+y;if(yy<-2||yy>=g.h)continue;const int x=bx+int(std::lround(std::sin(tm*.8f+float(y)*.018f+float(h&15u))*float(y)*.05f));lastx=x;
  fillRect(g,{x,yy,th,1},c[2]);px(g,x,yy,c[4]);if(th>2)px(g,x+th-1,yy,c[0]);if(y%9==4)px(g,x+th/2,yy,c[5]);}
 const int ey=yTop+L;fillRect(g,{lastx-1,ey,th+2,3},rgb565(220,140,64));px(g,lastx,ey,rgb565(255,214,140));
 if(spark){const int ph=int(tm*9.f+float(h&31u))%7;if(ph<3){for(int q=0;q<7;q++){const uint32_t qq=sh2(h,uint32_t(q+ph*11));px(g,lastx+int(qq%13u)-6,ey+3+int((qq>>5)%12u),q&1?rgb565(255,240,160):rgb565(255,190,70));}wline(g,lastx+1,ey+3,lastx+int(sh2(h,uint32_t(ph))%9u)-4,ey+10,rgb565(255,250,200));D.light(lastx,ey+4,rgb565(255,214,90),16,12);}}
}
// 電光 1 本（A から B へ。8Hz で形が変わる黄の稲妻）
inline void twrArc(DunWall&D,int x0,int y0,int x1,int y1,uint32_t h,int seq){
 Surface&g=D.g;int px0=x0,py0=y0;const int N=9;const uint16_t ye=rgb565(255,226,84),wh=rgb565(255,252,214);
 for(int i=1;i<=N;i++){const uint32_t q=sh2(h,uint32_t(seq*13+i));const int nx=x0+(x1-x0)*i/N+(i<N?int(q%15u)-7:0),ny=y0+(y1-y0)*i/N+(i<N?int((q>>6)%15u)-7:0);
  wline(g,px0,py0,nx,ny,ye);px(g,nx,ny,wh);px(g,px0+1,py0,ye);px0=nx;py0=ny;}
 D.light((x0+x1)/2,(y0+y1)/2,ye,20,11);
}
inline void drawTowerWall(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const int room=D.room,W=g.w;const float tm=D.tm;const int ox=D.ox,oy=D.oy;
 const uint16_t am=rgb565(255,150,60),warm=rgb565(250,190,110),ye=rgb565(255,226,84);
 fillRect(g,g.bounds(),c[1]);
 if(room==0){   // ---- 塔の先端: 裂けた骨組みの向こうの暗い海と星
  const int oxs=wOx(D,.1f),oys=wOy(D,.1f),oxw=wOx(D,.22f),oyw=wOy(D,.22f),yh=int(19.f*TILE*.22f)-oyw;
  for(int y=0;y<g.h;y+=6){const float t=clampf(float(y-yh+200)/260.f,0.f,1.f);fillRect(g,{0,y,W,6},c[1]);ditherRect(g,0,y,W,6,c[2],int(t*12.f));}   // 空: 地平へ向かって明るくなる
  for(int k=0;k<110;k++){const uint32_t h=sh2(uint32_t(k+7),61u);const int sx=pmod(int(h%520u)-oxs,520),sy=pmod(int((h>>9)%340u)-oys,340);if(sx>=W||sy>=g.h)continue;
   const bool tw=(int(tm*1.6f)+k)%6==0;px(g,sx,sy,tw?c[5]:(h>>20)&1u?c[5]:c[4]);if(tw||(h>>22)%7u==0u){px(g,sx+1,sy,c[4]);px(g,sx-1,sy,c[4]);px(g,sx,sy+1,c[4]);px(g,sx,sy-1,c[4]);}}
  {const int pcx=560-oxs/2,pcy=120-oys;disc(g,pcx,pcy,64,c[3]);disc(g,pcx-16,pcy-8,60,c[1]);circ(g,pcx,pcy,70,c[3],0,0,8u);circ(g,pcx,pcy,74,c[2],0,0,6u);dHalo(g,pcx,pcy,90,c[2],2);}   // 遠い星（三日月と環）
  fillRect(g,{0,yh,W,g.h},c[0]);ditherRect(g,0,yh,W,10,c[3],6);ditherRect(g,0,yh+10,W,10,c[2],8);   // 暗い海（水平線の光る帯）
  for(int k=0;k<10;k++){const int y=yh+6+k*k*2+k*3;if(y>=g.h)break;for(int x=-pmod(oxw,22)-int(tm*5.f*float(k+1)*.3f)%22;x<W;x+=22)fillRect(g,{x,y,9+k,1},k&1?c[3]:c[2]);}
  fillRect(g,{0,yh,W,1},c[4]);D.hint(0,yh,W,1);
  for(int i=fdiv(ox-100,150);i<=fdiv(ox+W+100,150);i++){const uint32_t h=sh2(uint32_t(i+70),29u);const int x=i*150-ox;   // 骨組み: 縦の桁・X の筋交い・折れた板
   const bool broken=h%5u==0u;const int topy=broken?20+int((h>>5)%180u):-8;
   fillRect(g,{x,topy,10,g.h},c[3]);fillRect(g,{x,topy,2,g.h},c[5]);fillRect(g,{x+2,topy,2,g.h},c[4]);fillRect(g,{x+8,topy,2,g.h},c[1]);fillRect(g,{x+10,topy,1,g.h},c[0]);for(int y=topy+((-oy)%34+34)%34;y<g.h;y+=34)px(g,x+5,y,c[5]);   // 桁（リベット）
   if(broken){for(int q=0;q<6;q++)fillRect(g,{x-3+q*2,topy-3-int(sh2(h,uint32_t(q))%9u),3,9},c[3]);const bool on=pmodf(tm*1.2f+float(h&7u)*.2f,1.6f)<.6f;fillRect(g,{x,topy-14,12,7},c[0]);fillRect(g,{x+2,topy-13,8,5},on?rgb565(255,100,60):rgb565(100,32,26));if(on){dHalo(g,x+5,topy-10,24,rgb565(130,36,24),3);D.light(x+5,topy-10,rgb565(255,104,60),22,13);}}
   else if(h%3u==0u){const bool on=pmodf(tm*1.2f+float(h&7u)*.2f,1.6f)<.6f;if(on){fillRect(g,{x+2,topy+4,6,4},rgb565(255,100,60));D.light(x+5,topy+6,rgb565(255,104,60),14,9);}}
   if(!(h&8u)||broken){for(int q=0;q<g.h+170;q+=170){const int y=q-pmod(oy,170)+10;if(y<topy)continue;for(int k=0;k<3;k++){wline(g,x+10,y+k,x+150,y+130+k,c[3]);wline(g,x+150,y+k,x+10,y+130+k,c[2]);}fillRect(g,{x+10,y-3,140,6},c[3]);fillRect(g,{x+10,y-3,140,1},c[5]);fillRect(g,{x+10,y+3,140,1},c[0]);}}
   if((h>>3)%3u==0u){const int px0=x+24,py0=30+int((h>>9)%140u);fillRect(g,{px0,py0,80,66},c[2]);fillRect(g,{px0,py0,80,66},c[2]);for(int xx=0;xx<80;xx+=3)fillRect(g,{px0+xx,py0+66,3,int(sh2(h,uint32_t(xx))%16u)},c[2]);   // 折れた外板（ぎざぎざ）
    fillRect(g,{px0,py0,80,2},c[4]);fillRect(g,{px0,py0,2,66},c[3]);for(int q=0;q<4;q++)px(g,px0+6+q*22,py0+6,c[5]);for(int q=0;q<3;q++)wline(g,px0+10+q*26,py0+14,px0+22+q*26,py0+60,c[1]);D.hint(px0,py0,80,2);}}
 }
 else if(room==1){   // ---- 居住区: 装甲板の壁と細長い窓の列
  const int PW=64,PH=48;
  for(int n=fdiv(ox,PW);n<=fdiv(ox+W,PW);n++)for(int m=fdiv(oy,PH);m<=fdiv(oy+g.h,PH);m++){const int x=n*PW-ox,y=m*PH-oy;const uint32_t h=sh2(uint32_t(n+411),uint32_t(m*13+5));
   if((h>>5)%3u==0u)fillRect(g,{x,y,PW,PH},c[2]);else if((h>>5)%3u==1u)ditherRect(g,x,y,PW,PH,c[2],5);
   fillRect(g,{x,y,PW,1},c[3]);fillRect(g,{x,y,1,PH},c[3]);fillRect(g,{x,y+PH-1,PW,1},c[0]);fillRect(g,{x+PW-1,y,1,PH},c[0]);for(int q=0;q<4;q++)px(g,x+3+(q&1)*(PW-7),y+3+(q>>1)*(PH-7),c[4]);
   if((h>>9)%11u==0u){fillRect(g,{x+8,y+10,PW-16,12},c[0]);sign35(g,x+12,y+13,(h>>13)&1u?"C-12":"R-04",(h>>14)&1u?am:rgb565(190,200,210));}}
  const int WWd=16,WH=52,pitch=64;
  for(int n=fdiv(ox-20,pitch);n<=fdiv(ox+W+20,pitch);n++)for(int m=fdiv(oy,192);m<=fdiv(oy+g.h,192);m++){   // 窓の列（1 段 192px）
   const int x=n*pitch+24-ox,y=m*192-oy+46;const uint32_t h=sh2(uint32_t(n+90),uint32_t(m+9));const int st=int(h%10u);   // 0〜6 灯り・7〜8 暗い・9 割れ
   fillRect(g,{x-3,y-3,WWd+6,WH+6},c[4]);fillRect(g,{x-3,y-3,WWd+6,1},c[5]);fillRect(g,{x-3,y+WH+2,WWd+6,1},c[0]);
   const bool flick=(st<7&&h%13u==0u&&(int(tm*5.f+float(n))&3)==0);
   if(st<7&&!flick){for(int q=0;q<WH;q++)fillRect(g,{x,y+q,WWd,1},rgb565(150+q/2,92+q/2,40+q/4));   // 暖色の灯りの部屋（下ほど明るい）
    const int sh=pmod(int(D.ax*.14f),11)-5;const uint16_t sc=rgb565(40,22,14);   // 部屋の中の影（寝台・椅子）は窓の中で視差でずれる
    const int bx=x+4+std::max(-3,std::min(3,sh)),by=y+WH-12;if((h>>4)&1u){fillRect(g,{bx,by,9,5},sc);fillRect(g,{bx,by+5,1,7},sc);fillRect(g,{bx+8,by+5,1,7},sc);}else{fillRect(g,{bx+1,by-8,3,9},sc);fillRect(g,{bx,by,7,3},sc);fillRect(g,{bx,by+3,1,9},sc);fillRect(g,{bx+6,by+3,1,9},sc);}
    fillRect(g,{x,y,WWd,3},rgb565(96,54,28));fillRect(g,{x+WWd-3,y,3,WH},rgb565(120,70,34));dHalo(g,x+WWd/2,y+WH/2,36,rgb565(110,64,28),2);D.light(x+WWd/2,y+WH/2,warm,24,int(6+3*std::sin(tm*.9f+float(n))));}
   else if(st<9||flick){for(int q=0;q<WH;q++)fillRect(g,{x,y+q,WWd,1},rgb565(8+q/12,18+q/9,34+q/6));px(g,x+3,y+4,c[5]);if(st==8)for(int q=0;q<8;q++)px(g,x+2+q,y+9-q,c[4]);}   // 暗い窓（外の海の青）
   else{fillRect(g,{x,y,WWd,WH},c[0]);for(int q=0;q<5;q++){const uint32_t qq=sh2(h,uint32_t(q));wline(g,x+int(qq%16u),y+int((qq>>4)%10u),x+int((qq>>8)%16u),y+WH-int((qq>>12)%12u),c[4]);}}   // 割れた窓
   D.hint(x-3,y-3,WWd+6,1);D.hint(x-3,y-3,1,WH+6);}
  for(int m=fdiv(oy,192);m<=fdiv(oy+g.h,192);m++){const int y=m*192-oy+150;hazardBand(g,0,y,W,8,am,rgb565(30,24,22));fillRect(g,{0,y-2,W,2},c[0]);fillRect(g,{0,y+8,W,1},c[4]);D.hint(0,y,W,1);}   // 橙の警告帯
 }
 else if(room==2){   // ---- 発電区画: タービンの影と電光
  {const int PW=64,PH=48;for(int n=fdiv(ox,PW);n<=fdiv(ox+W,PW);n++)for(int m=fdiv(oy,PH);m<=fdiv(oy+g.h,PH);m++){const uint32_t h=sh2(uint32_t(n+2100),uint32_t(m*13+5));const int x=n*PW-ox,y=m*PH-oy;if((h>>5)%3u==0u)fillRect(g,{x,y,PW,PH},c[2]);else if((h>>5)%3u==1u)ditherRect(g,x,y,PW,PH,c[2],6);fillRect(g,{x,y,PW,1},c[3]);fillRect(g,{x,y,1,PH},c[3]);fillRect(g,{x,y+PH-1,PW,1},c[0]);fillRect(g,{x+PW-1,y,1,PH},c[0]);px(g,x+3,y+3,c[4]);px(g,x+PW-4,y+3,c[4]);}}   // 背の装甲板
  for(int n=fdiv(wOx(D,.3f)-60,170);n<=fdiv(wOx(D,.3f)+W+60,170);n++){const uint32_t h=sh2(uint32_t(n+2000),5u);const int x=n*170-wOx(D,.3f);fillRect(g,{x,0,14,g.h},c[0]);fillRect(g,{x+14,0,2,g.h},c[2]);for(int y=-pmod(wOy(D,.3f),90);y<g.h;y+=90)fillRect(g,{x-6,y,26,6},c[0]);(void)h;}   // 奥の桁
  for(int n=fdiv(ox-140,300);n<=fdiv(ox+W+140,300);n++){const uint32_t h=sh2(uint32_t(n+2400),7u);const int xc=n*300+130-ox,yc=D.V(16.f)-oy;   // タービン（視差 0.55）
   fillRect(g,{xc-96,yc-112,192,224},c[2]);fillRect(g,{xc-96,yc-112,192,2},c[4]);fillRect(g,{xc-96,yc-112,2,224},c[3]);fillRect(g,{xc+94,yc-112,2,224},c[0]);for(int q=0;q<4;q++)px(g,xc-90+(q&1)*180,yc-106+(q>>1)*212,c[5]);
   const int R=66;disc(g,xc,yc,R+4,c[0]);disc(g,xc,yc,R,c[1]);circ(g,xc,yc,R+4,c[4]);circ(g,xc,yc,R,c[3]);const float an=tm*(1.5f+float(h&3u)*.15f)*((h>>3)&1u?1.f:-1.f);
   for(int b=0;b<8;b++){const float a=an+float(b)*.7854f;const int bx=xc+int(std::cos(a)*float(R-4)),by=yc+int(std::sin(a)*float(R-4));wline(g,xc,yc,bx,by,c[3]);wline(g,xc+1,yc,bx+1,by,c[4]);wline(g,xc,yc+1,bx,by+1,c[0]);
    const float a2=a+.22f;wline(g,bx,by,xc+int(std::cos(a2)*float(R-18)),yc+int(std::sin(a2)*float(R-18)),c[2]);}
   disc(g,xc,yc,10,c[4]);disc(g,xc,yc,6,c[2]);px(g,xc-2,yc-2,c[5]);D.hint(xc-96,yc-112,192,2);D.hint(xc-96,yc+110,192,2);
   const int py0=yc+R+16;fillRect(g,{xc-96,py0,192,10},c[3]);fillRect(g,{xc-96,py0,192,1},c[5]);   // 下の導管と表示灯
   for(int q=0;q<6;q++){const bool on=((int(tm*(.7f+float(q)*.2f))+q+n)&3)!=0;fillRect(g,{xc-80+q*30,py0+3,6,4},on?(q&1?ye:rgb565(255,120,60)):c[0]);if(on&&q%2==0)D.light(xc-77+q*30,py0+5,q&1?ye:rgb565(255,120,60),0,9);}
   const bool arc=pmodf(tm*.8f+float(h&15u)*.31f,2.1f)<.55f;   // 電光（タービンの上の端子から下の導管へ走る）
   if(arc){const int seq=int(tm*9.f);twrArc(D,xc-30,yc-112,xc+20,yc-66,h,seq);twrArc(D,xc+20,yc-66,xc+60,yc-30,h+1,seq);}
   if(((h>>5)&3u)==0u){const int seq=int(tm*9.f);if(pmodf(tm*.6f+float(h&7u),1.7f)<.4f)twrArc(D,xc-96,py0+5,xc-132,py0+40+int(h%30u),h+5,seq);}}
 }
 else{   // ---- 千切れたケーブル: 垂れる太いケーブルの束
  {const int oxf=wOx(D,.3f),oyf=wOy(D,.3f);fillRect(g,g.bounds(),c[0]);for(int y=0;y<g.h;y+=10)ditherRect(g,0,y,W,10,c[1],int(clampf(float(y+oy)/300.f,0.f,1.f)*9.f)+4);
   for(int n=fdiv(oxf-40,70);n<=fdiv(oxf+W+40,70);n++){const uint32_t h=sh2(uint32_t(n+3100),3u);if(h%3u==0u)continue;const int x=n*70+int(h%30u)-oxf;const int L=140+int((h>>8)%260u);   // 奥の細いケーブル（視差 0.3）
    int xx=x;for(int y=0;y<L;y++){xx=x+int(std::lround(std::sin(tm*.5f+float(y)*.03f+float(h&15u))*float(y)*.04f));fillRect(g,{xx,y,3,1},c[3]);px(g,xx,y,c[4]);}fillRect(g,{xx-1,L,5,2},rgb565(150,96,48));}}
  const int PW=64,PH=48;   // 壁の装甲板（所々で外れている）
  for(int n=fdiv(ox,PW);n<=fdiv(ox+W,PW);n++)for(int m=fdiv(oy,PH);m<=fdiv(oy+g.h,PH);m++){const uint32_t h=sh2(uint32_t(n+3300),uint32_t(m*13+5));if(h%5u<2u)continue;const int x=n*PW-ox,y=m*PH-oy;
   fillRect(g,{x,y,PW,PH},c[2]);if((h>>5)%3u==0u)ditherRect(g,x,y,PW,PH,c[3],4);fillRect(g,{x,y,PW,1},c[4]);fillRect(g,{x,y,1,PH},c[3]);fillRect(g,{x,y+PH-1,PW,1},c[0]);fillRect(g,{x+PW-1,y,1,PH},c[0]);for(int q=0;q<4;q++)px(g,x+3+(q&1)*(PW-7),y+3+(q>>1)*(PH-7),c[5]);
   if((h>>9)%7u==0u)hazardBand(g,x+4,y+PH-12,PW-8,8,rgb565(255,150,60),rgb565(28,24,24));}
  for(int i=fdiv(ox-60,130);i<=fdiv(ox+W+60,130);i++){const uint32_t h=sh2(uint32_t(i+3500),13u);const int x=i*130+int((h>>4)%40u)-ox;const int L=140+int((h>>9)%280u);const int nstr=3+int((h>>13)%2u);const int yr=D.V(5.f)-oy-4;   // ケーブルの束（視差 0.55）
   for(int s2=0;s2<nstr;s2++){const uint32_t sh_=sh2(h,uint32_t(s2+1));twrCable(D,x+s2*7,yr,L-int(sh_%50u),sh_,6,s2==0&&(h&1u)==0u);}
   fillRect(g,{x-4,yr-12,nstr*7+8,12},c[0]);fillRect(g,{x-4,yr-12,nstr*7+8,2},c[4]);for(int q=0;q<nstr;q++)px(g,x+q*7+3,yr-6,c[5]);D.hint(x-4,yr-12,nstr*7+8,2);
   if((h>>16)%3u==0u){const bool on=pmodf(tm*1.4f+float(h&7u)*.2f,1.8f)<.6f;fillRect(g,{x+nstr*3,yr+L/2,7,6},on?rgb565(255,110,50):rgb565(96,34,22));if(on)D.light(x+nstr*3+3,yr+L/2+3,rgb565(255,110,50),16,10);}}
 }
}
inline void drawTowerNear(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const float pn=SHIP_PAR_NEAR;const int oxn=wOx(D,pn),oyn=wOy(D,pn);
 const uint16_t c0=rgb565(kTwrRamp[D.room][0][0]*2/3,kTwrRamp[D.room][0][1]*2/3,kTwrRamp[D.room][0][2]*2/3+2);
 for(int i=fdiv(oxn-30,310);i<=fdiv(oxn+g.w+30,310);i++){const uint32_t h=sh2(uint32_t(i+D.room*131+1800),17u);if(h%4u==0u)continue;const int x=i*310+50+int((h>>8)%190u)-oxn;
  if(D.room==3){const int L=g.h/2+int((h>>12)%100u);for(int y=std::max(0,g.y0);y<std::min(L,g.y1);y++){const int xx=x+int(std::lround(std::sin(D.tm*.4f+float(y)*.02f+float(i))*float(y)*.05f));fillRect(g,{xx,y,7,1},c0);if(y%11==5)px(g,xx+1,y,c[2]);}continue;}   // 手前の太いケーブルの影
  fillRect(g,{x,0,14,g.h},c0);fillRect(g,{x,0,1,g.h},c[2]);fillRect(g,{x+13,0,1,g.h},c[1]);   // 手前の梁の影
  for(int y=-pmod(oyn,170);y<g.h;y+=170){fillRect(g,{x-3,y,20,5},c0);fillRect(g,{x-3,y,20,1},c[2]);if(D.room==2)for(int q=0;q<14;q+=3)fillRect(g,{x+q,y+10,2,10},rgb565(70,60,20));}}
}
// ================= D8 核への回廊 =================
// 肉の壁の地（なめらかな濃淡の斑・襞・小さな隆起）。8px の格子へ 2 次元の値ノイズ風の濃さを網目で置く
inline void fleshBg(DunWall&D,int cell,int seed){
 Surface&g=D.g;const uint16_t*c=D.c;const int ox=D.ox,oy=D.oy;fillRect(g,g.bounds(),c[1]);const int B=8;
 for(int m=fdiv(oy+g.y0,B);m<=fdiv(oy+g.y1-1,B);m++)for(int n=fdiv(ox,B);n<=fdiv(ox+g.w,B);n++){const int x=n*B-ox,y=m*B-oy;   // 帯にかかる行の升だけ
  const float v=vn1(n*B+int(vn1(m*B,70,uint32_t(seed+1))*90.f),58,uint32_t(seed))*.55f+vn1(m*B+int(vn1(n*B,80,uint32_t(seed+2))*50.f),44,uint32_t(seed+3))*.45f;
  const int l=int(v*v*14.f);if(l>0)ditherRect(g,x,y,B,B,c[2],l);if(v>.72f)ditherRect(g,x,y,B,B,c[3],int((v-.72f)*40.f));else if(v<.22f)ditherRect(g,x,y,B,B,c[0],int((.22f-v)*40.f));}
 for(int k=0;k<4;k++){const uint32_t h=sh2(uint32_t(k+seed),9u);const int yb=int(h%uint32_t(g.h+120))-60;if(yb+15<g.y0||yb-16>=g.y1)continue;   // 襞の y は yb±13（px は y-1 まで）
  for(int x=0;x<g.w;x+=2){const int y=yb+int(std::lround(std::sin(float(x+ox)*.018f+float(k))*10.f+std::sin(float(x+ox)*.05f)*3.f));px(g,x,y,c[0]);px(g,x,y-1,c[3]);}}   // 襞
 for(int n=fdiv(ox,cell*3);n<=fdiv(ox+g.w,cell*3);n++)for(int m=fdiv(oy+g.y0-cell*3-8,cell*3);m<=fdiv(oy+g.y1+8,cell*3);m++){const uint32_t h=sh2(uint32_t(n+seed),uint32_t(m*7+3));if(h%3u)continue;const int x=n*cell*3-ox+int((h>>4)%uint32_t(cell*3)),y=m*cell*3-oy+int((h>>10)%uint32_t(cell*3));
  const int r=3+int((h>>16)%4u);disc(g,x,y,r,c[2]);disc(g,x-1,y-1,r-1,c[3]);px(g,x-r/2,y-r/2,c[4]);fillRect(g,{x,y+r-1,r,1},c[0]);}   // 隆起（左上が明るい。升の中の y から -6..+7 までに描く）
}
// 肉の輪（管の肋）。x 中心・幅 w。上下へ張り出して曲がる（管の断面の輪が奥行きで見える）
inline void fleshRib(DunWall&D,int x,int w,int bend,uint16_t body,uint16_t hi,uint16_t sh){
 Surface&g=D.g;const int mid=g.h/2;
 for(int y=g.y0-g.y0%3;y<g.y1;y+=3){const float t=float(y-mid)/float(mid);const int dx=int(t*t*float(bend));fillRect(g,{x-w/2-dx,y,w,3},body);fillRect(g,{x-w/2-dx,y,2,3},hi);fillRect(g,{x+w/2-dx-2,y,2,3},sh);}
}
// 発光の血管 1 本（画面を横切る。パケット＝明るい玉が流れる）。y0 基準・amp 振れ・spd 流れる速さ・gold: 金（無ければシアン）
inline void fleshVein(DunWall&D,int ox,int y0,int amp,uint32_t h,float spd,bool gold){
 Surface&g=D.g;const float tm=D.tm;const uint16_t dim=gold?rgb565(120,84,28):rgb565(20,100,112),mid=gold?rgb565(230,170,60):rgb565(48,200,206),hi=gold?rgb565(255,236,160):rgb565(190,255,250);
 if(y0+int(float(amp)*1.4f)+70<g.y0||y0-int(float(amp)*1.4f)-70>=g.y1)return;   // 血管の y は y0±1.4amp。光の半径 18 の余裕を見て離れた帯では何もしない
 float prevU=0;int prevY=y0;
 for(int x=0;x<g.w;x+=2){const int wx=x+ox;const int y=y0+int(std::lround(std::sin(float(wx)*.021f+float(h&15u))*float(amp)+std::sin(float(wx)*.057f+float(h>>4&15u))*float(amp)*.4f));
  const float u=pmodf(float(wx)*.0042f-tm*spd,1.f);fillRect(g,{x,std::min(y,prevY),2,std::abs(y-prevY)+1},dim);
  if(u<.16f){const float k=1.f-u/.16f;fillRect(g,{x,y-1,2,3},k>.6f?hi:mid);if(k>.8f)px(g,x,y-2,hi);}
  else if(u>.9f)fillRect(g,{x,y,2,2},mid);
  if(u>prevU+.5f||(u<.03f&&prevU>.9f))D.light(x,y,gold?rgb565(255,200,80):rgb565(80,240,240),18,12);
  prevU=u;prevY=y;}
}
inline void drawCoreWall(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const int room=D.room,W=g.w;const float tm=D.tm;const int ox=D.ox,oy=D.oy;
 const uint16_t gold=rgb565(255,196,80),cy_=rgb565(80,236,236);
 if(room==0){   // ---- 回廊: 肉の管
  fleshBg(D,14,300);
  {const int oxf=wOx(D,.3f);for(int i=fdiv(oxf-60,240);i<=fdiv(oxf+W+60,240);i++){const uint32_t h=sh2(uint32_t(i+60),9u);fleshRib(D,i*240-oxf+int(h%30u),30,70,c[0],c[2],rgb565(4,0,6));}}   // 奥の輪（暗い）
  for(int i=fdiv(ox-40,150);i<=fdiv(ox+W+40,150);i++){const uint32_t h=sh2(uint32_t(i+80),9u);const int x=i*150+int(h%40u)-ox;fleshRib(D,x,16,40,c[3],c[4],c[0]);D.hint(x-10,0,2,g.h);}   // 手前の輪（明るい肋）
  for(int v=0;v<5;v++){const uint32_t h=sh2(uint32_t(v+700),3u);fleshVein(D,ox,D.V(6.f)-oy+v*int(D.V(4.2f)-D.V(0.f)),10+v*2,h,.22f+float(v)*.05f,v&1);}   // 血管の発光（5 本）
  for(int i=fdiv(ox-30,110);i<=fdiv(ox+W+30,110);i++){const uint32_t h=sh2(uint32_t(i+900),11u);if(h%3u)continue;const int x=i*110+int(h%60u)-ox,y=int((h>>8)%uint32_t(std::max(1,g.h)));   // 光る脈の節（神経節）
   const float pl=dPul(tm,h,2.f);disc(g,x,y,5,c[3]);disc(g,x,y,3,pl>.5f?gold:rgb565(160,100,40));px(g,x-1,y-1,rgb565(255,240,190));if(pl>.5f)dHalo(g,x,y,14,rgb565(110,60,30),3);D.light(x,y,gold,12,int(3+pl*6));}
 }
 else if(room==1){   // ---- 核の外郭: 殻の内側の膜と、遠くの核の光
  fillRect(g,g.bounds(),c[0]);
  {const int cw=46;for(int m=fdiv(oy,cw)-1;m<=fdiv(oy+g.h,cw)+1;m++)for(int n=fdiv(ox,cw)-1;n<=fdiv(ox+W,cw)+1;n++){const uint32_t h=sh2(uint32_t(n+500),uint32_t(m+11));   // 膜の細胞（泡のような丸い細胞が詰まる。位置と大きさがずれる）
    const int x=n*cw+cw/2+int(h%15u)-7-ox+(m&1)*cw/2,y=m*cw+cw/2+int((h>>5)%15u)-7-oy,r=21+int((h>>10)%8u);
    if(y-31>=g.y1||y+31<g.y0)continue;   // 細胞の絵は中心から半径 r+1(<=29) 以内
    disc(g,x,y,r+1,c[0]);disc(g,x,y,r-1,(h&3u)==0u?c[2]:c[1]);ditherRect(g,x-r/2,y-r/2,r,r,c[2],int(3+(h>>3)%6u));disc(g,x+2,y+3,r-6,c[1]);
    for(int q=0;q<r;q+=2)px(g,x-int(std::sqrt(float(std::max(0,(r-2)*(r-2)-q*q)))),y-q,c[3]);   // 左上の縁の照り
    if((h>>12)%4u==0u){const float pl=dPul(tm,h,1.7f);disc(g,x,y,6,c[3]);disc(g,x,y,3,pl>.5f?rgb565(255,150,170):c[4]);px(g,x-2,y-2,c[5]);}}}
  {const int ccx=int(float(W)/2+(960.f-D.ax)*.2f)-D.xa+D.xa,ccy=int(float(D.H)/2+(640.f-D.ay)*.2f);const float b=D.beat;   // 遠い核の光（脈で膨らむ）。面の左端は xa
   const int cxs=int(float(D.W)/2+(960.f-D.ax)*.2f)-D.xa;(void)ccx;
   dHalo(g,cxs,ccy,int(90+20*b),rgb565(90,24,52),1);dHalo(g,cxs,ccy,int(56+14*b),rgb565(150,44,84),2);dHalo(g,cxs,ccy,int(30+8*b),rgb565(230,110,136),4);disc(g,cxs,ccy,int(12+4*b),rgb565(255,214,200));disc(g,cxs,ccy,6,col().w);D.light(cxs,ccy,rgb565(255,120,150),40,int(8+7*b));
   for(int k=0;k<9;k++){const float a=float(k)*.698f+.2f;const int x1=cxs+int(std::cos(a)*520.f),y1=ccy+int(std::sin(a)*520.f),x0=cxs+int(std::cos(a)*30.f),y0=ccy+int(std::sin(a)*30.f);   // 骨の肋（核から放射）
    wline(g,x0,y0,x1,y1,c[4]);wline(g,x0+1,y0,x1+1,y1,c[3]);wline(g,x0+2,y0,x1+2,y1,c[0]);wline(g,x0-1,y0,x1-1,y1,c[5]);}}
  for(int i=fdiv(ox-30,120);i<=fdiv(ox+W+30,120);i++){const uint32_t h=sh2(uint32_t(i+1300),7u);if(h%3u==0u)continue;const int x=i*120+int(h%50u)-ox;fleshVein(D,ox,D.V(14.f)-oy+int((h>>8)%90u)-45,9,h,.26f,(h>>5)&1u);}
 }
 else{   // ---- 信号の間: 丸い広間・奥の信号の環
  fillRect(g,g.bounds(),c[0]);for(int y=0;y<g.h;y+=14)ditherRect(g,0,y,W,14,c[1],int(clampf(float(y+oy)/520.f,0.f,1.f)*7.f)+2);
  const int cxs=int(float(D.W)/2+(960.f-D.ax)*.3f)-D.xa,ccy=int(float(D.H)/2+(660.f-D.ay)*.3f);
  for(int k=0;k<5;k++){const float rr=pmodf(tm*24.f+float(k)*40.f,200.f);const float f=1.f-rr/200.f;const uint16_t cc=f>.75f?c[5]:f>.5f?c[4]:f>.25f?c[3]:c[2];const int R=int(rr)+14;
   circ(g,cxs,ccy,R,cc);circ(g,cxs,ccy,R+1,f>.5f?c[4]:c[2]);if(f>.55f){for(int q=0;q<12;q++){const float a=float(q)*.5236f+tm*.3f;px(g,cxs+int(std::cos(a)*float(R)),ccy+int(std::sin(a)*float(R)),cy_);}}}
  dHalo(g,cxs,ccy,40,rgb565(60,24,110),3);disc(g,cxs,ccy,12,c[4]);disc(g,cxs,ccy,8,c[5]);disc(g,cxs,ccy,3,col().w);D.light(cxs,ccy,rgb565(170,120,255),44,int(8+6*D.beat));
  for(int i=0;i<8;i++){const float a=tm*.5f+float(i)*.7854f;const int x0=cxs+int(std::cos(a)*22.f),y0=ccy+int(std::sin(a)*22.f);fillRect(g,{x0-1,y0-1,3,3},cy_);}   // 回る信号の目盛
  for(int i=fdiv(ox-60,180);i<=fdiv(ox+W+60,180);i++){const uint32_t h=sh2(uint32_t(i+1700),5u);fleshRib(D,i*180+int(h%40u)-ox,22,60,c[2],c[3],c[0]);}   // 広間の肉の肋
  for(int v=0;v<3;v++){const uint32_t h=sh2(uint32_t(v+1900),3u);fleshVein(D,ox,D.V(20.f)-oy+v*40-30,8,h,.2f+float(v)*.04f,v==1);}
 }
}
inline void drawCoreNear(DunWall&D){
 Surface&g=D.g;const float pn=SHIP_PAR_NEAR;const int oxn=wOx(D,pn),oyn=wOy(D,pn);(void)oyn;
 const uint16_t c0=rgb565(kCorRamp[D.room][0][0]*2/3,kCorRamp[D.room][0][1]*2/3,kCorRamp[D.room][0][2]*2/3+2),c1=D.c[2];
 for(int i=fdiv(oxn-30,260);i<=fdiv(oxn+g.w+30,260);i++){const uint32_t h=sh2(uint32_t(i+D.room*131+2200),17u);if(h%3u==0u)continue;const int x=i*260+30+int((h>>8)%170u)-oxn;   // 手前の垂れた肉の房（暗い影・先が脈打つ）
  const int L=g.h/3+int((h>>12)%100u);for(int y=std::max(0,g.y0);y<std::min(L,g.y1);y++){const int xx=x+int(std::lround(std::sin(D.tm*.5f+float(y)*.035f+float(i))*float(y)*.06f));const int ww=std::max(2,9-y/20);fillRect(g,{xx-ww/2,y,ww,1},c0);if(y%7==3)px(g,xx-ww/2,y,c1);}
  const int ex=x+int(std::lround(std::sin(D.tm*.5f+float(L)*.035f+float(i))*float(L)*.06f));disc(g,ex,L+2,4,c0);px(g,ex-1,L+1,c1);}
}
inline void drawLibRoom(DunWall&D,int dun){
 if(dun==5){D.ramp(kLibRamp[D.room]);drawLibraryWall(D);drawLibraryNear(D);}
 else if(dun==6){D.ramp(kTwrRamp[D.room]);drawTowerWall(D);drawTowerNear(D);}
 else{D.ramp(kCorRamp[D.room]);drawCoreWall(D);drawCoreNear(D);}
}
