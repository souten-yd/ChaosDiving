// 星船の格納庫（D4）・冬眠区画（D5）の奥の壁。dive3_dunwall.h の中から読み込む（DunWall・sign35・wline・vn1 を使う）。
// 絵は全部コードの矩形と点（素材は増やさない）。決まり（当たり・仕掛け・報酬）にはかかわらない見た目だけの層。
//  D4 … 六角でなく大きな装甲板の壁（板ごとに濃淡・継ぎ目・鋲）。発光の継ぎ目と配線・通気格子・警告の縞・番号の札。格納庫は梁のトラスと大扉、管制塔は星空の窓と計器の灯、
//       発着台は水の中に立つ発射塔の影と脈打つ警告灯、小型艇の残骸は折れた肋材・垂れる配線・火花。非常灯は橙で脈打つ。手前（視差 0.8）に支柱。
//  D5 … 霜の付いた化粧板の壁（1 段ごとに継ぎ目がずれる）。カプセルの窓（眠る人影・状態灯）・冷却管（霜の帯・結露）・冷たい白の非常灯の脈動。冷凍機の部屋は大きな冷却塔と回る送風機、
//       医務室は診察台・心拍のモニタ・生体ゲルの槽。霧は網目の濃さをゆっくり揺らして出す。手前に霜の付いた配管の柱。
// 計算量: 矩形と点だけ（遺棄船の機関室と同じ桁）。
#pragma once
//（冷凍機が止まっているかは ShipWork::freezerOff。グローバルに持たない）
//   // 冷凍機が止まっているか（drawDunBack が毎フレーム立てる。止まると送風機が止まり、灯りが消えて、霧が薄くなる）
static const uint8_t kHangarRamp[4][6][3]={
 {{8,12,20},{14,20,32},{22,31,47},{34,46,66},{52,68,92},{96,118,146}},
 {{9,10,22},{15,17,34},{24,26,50},{36,40,70},{54,60,98},{98,106,154}},
 {{4,10,24},{7,17,38},{11,26,54},{17,38,74},{28,56,102},{58,96,146}},
 {{9,10,14},{16,17,22},{26,26,32},{40,40,48},{60,60,70},{100,96,104}}};
static const uint8_t kCryoRamp[3][6][3]={
 {{22,38,54},{34,56,76},{52,82,106},{82,118,142},{132,168,188},{206,230,240}},
 {{16,30,50},{26,48,74},{42,74,106},{68,108,144},{114,154,184},{190,222,238}},
 {{18,40,46},{30,62,70},{48,90,98},{74,124,130},{120,166,170},{192,228,226}}};
// 黄と黒の警告の縞（45 度）。(x,y) 左上・w×h
inline void hazardBand(Surface&g,int x,int y,int w,int h,uint16_t a,uint16_t b){fillRect(g,{x,y,w,h},b);for(int q=-h;q<w;q+=8)for(int k=0;k<h;k++){const int xx=q+k;if(xx>=0&&xx<w)fillRect(g,{x+xx,y+k,std::min(4,w-xx),1},a);}}
inline void drawHangarWall(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const int room=D.room,ox=D.ox,oy=D.oy;const float tm=D.tm;const int PW=64,PH=48;
 const uint16_t cy=rgb565(56,201,203),cyH=rgb565(129,245,219),vi=rgb565(120,90,200),am=rgb565(255,150,60),ye=rgb565(232,196,56),bk=rgb565(24,22,26);
 fillRect(g,g.bounds(),c[1]);
 if(room==2){   // 発着台: 水の中。深さの帯・光の筋・発射塔の影・脈打つ警告灯
  for(int y=0;y<g.h;y+=12){const float t=clampf(float(y+oy)/900.f,0.f,1.f);fillRect(g,{0,y,g.w,12},((y/12+fdiv(oy,12))&1)?c[1]:c[2]);if(t>.0f)ditherRect(g,0,y,g.w,12,c[0],int(t*5.f));}
  for(int i=fdiv(ox-60,150);i<=fdiv(ox+g.w+200,150);i++){const uint32_t h=sh2(uint32_t(i+9),31u);if(h%3u==0u)continue;const int x0=i*150+int(h%80u)-ox;   // 斜めの光の筋
   for(int y=0;y<g.h;y+=3)fillRect(g,{x0+y/3,y,6+int((h>>6)%8u),1},c[3]);}
  ditherRect(g,0,0,g.w,g.h,c[0],2);
  for(int i=fdiv(ox-100,420);i<=fdiv(ox+g.w+100,420);i++){const uint32_t h=sh2(uint32_t(i+400),17u);const int x=i*420+int(h%160u)-ox,top=40-oy+int((h>>8)%60u),bw=44+int((h>>12)%20u);   // 発射塔（格子の影）
   if(h%5u==0u)continue;fillRect(g,{x,top,6,g.h},c[0]);fillRect(g,{x+bw,top,6,g.h},c[0]);fillRect(g,{x+1,top,1,g.h},c[3]);fillRect(g,{x+bw+1,top,1,g.h},c[3]);
   for(int y=top;y<g.h;y+=40){wline(g,x+6,y,x+bw,y+40,c[0]);wline(g,x+bw,y,x+6,y+40,c[0]);fillRect(g,{x,y,bw+6,3},c[0]);fillRect(g,{x,y,bw+6,1},c[2]);}
   fillRect(g,{x-8,top-6,bw+22,6},c[0]);fillRect(g,{x-8,top-6,bw+22,1},c[3]);
   const bool on=pmodf(tm*1.1f+float(h&15u)*.3f,1.5f)<.6f;fillRect(g,{x+bw/2,top-14,5,8},on?rgb565(255,96,70):rgb565(90,28,30));if(on){ditherRect(g,x+bw/2-18,top-30,41,40,rgb565(120,34,40),3);D.light(x+bw/2+2,top-10,rgb565(255,90,70),20,12);}   // 脈打つ警告灯
   D.hint(x,std::max(0,top),6,g.h);D.hint(x+bw,std::max(0,top),6,g.h);}
  for(int i=0;i<18;i++){const uint32_t h=sh2(uint32_t(i),77u);const int x=int(pmodf(float(h%600u)-tm*3.f-float(ox)*.2f,float(g.w+40)))-20,y=int((h>>10)%uint32_t(g.h));px(g,x,y,c[5]);}   // 漂う粒
  return;}
 // ---- 装甲板の壁（格納庫・管制塔・残骸）
 for(int n=fdiv(ox,PW);n<=fdiv(ox+g.w,PW);n++)for(int m=fdiv(oy,PH);m<=fdiv(oy+g.h,PH);m++){
  const int x=n*PW-ox,y=m*PH-oy;const uint32_t h=sh2(uint32_t(n+room*57),uint32_t(m*13+7));const int k=int(h%22u);
  if((h>>5)%4u==0u)fillRect(g,{x,y,PW,PH},c[2]);else if((h>>5)%4u==1u)ditherRect(g,x,y,PW,PH,c[2],5);
  fillRect(g,{x,y,PW,1},c[3]);fillRect(g,{x,y,1,PH},c[3]);fillRect(g,{x,y+PH-1,PW,1},c[0]);fillRect(g,{x+PW-1,y,1,PH},c[0]);
  for(int q=0;q<4;q++)px(g,x+3+(q&1)*(PW-7),y+3+(q>>1)*(PH-7),c[4]);   // 鋲
  if(k<2){for(int q=0;q<6;q++)fillRect(g,{x+10,y+9+q*5,PW-20,2},c[0]),fillRect(g,{x+10,y+11+q*5,PW-20,1},c[3]);}   // 通気格子
  else if(k<4)ditherRect(g,x+6,y+6,PW-12,PH-12,c[0],4);
  else if(k<7){const bool vio=(h>>9)&1u;const uint16_t gc=vio?vi:cy;fillRect(g,{x,y+PH/2,PW,2},c[0]);fillRect(g,{x,y+PH/2,PW,1},gc);   // 発光の継ぎ目（配線の節と灯り）
   for(int q=0;q<3;q++)fillRect(g,{x+8+q*20,y+PH/2-2,3,5},c[0]),px(g,x+9+q*20,y+PH/2,vio?rgb565(220,200,255):cyH);
   D.light(x+PW/2,y+PH/2,gc,10,int(5+4*D.beat));D.hint(x,y+PH/2,PW,1);}
  else if(k==7)hazardBand(g,x+4,y+PH-12,PW-8,8,ye,bk);
  else if(k==8){const char*lb[4]={"H-3","B-12","DOCK","FUEL"};fillRect(g,{x+8,y+10,PW-16,13},c[0]);fillRect(g,{x+8,y+10,PW-16,1},c[4]);sign35(g,x+12,y+14,lb[(h>>8)&3u],(h>>12)&1u?am:cyH);}
  else if(k==9){const uint16_t wc[4]={rgb565(220,70,60),rgb565(70,190,120),rgb565(70,140,230),rgb565(240,200,60)};   // 配線の束
   for(int q=0;q<4;q++){const int yy=y+10+q*4;fillRect(g,{x,yy,PW,3},c[0]);fillRect(g,{x,yy,PW,1},wc[q]);}fillRect(g,{x+PW/2-3,y+6,7,PH-12},c[4]);fillRect(g,{x+PW/2-3,y+6,1,PH-12},c[5]);}
  else if(k==10&&room==3){fillRect(g,{x+6,y+8,PW-12,PH-16},rgb565(3,4,6));for(int q=0;q<5;q++){const uint32_t qq=sh2(h,uint32_t(q));wline(g,x+8+int(qq%48u),y+8,x+8+int((qq>>8)%48u),y+PH-8,(qq>>16)&1u?c[4]:am);}}   // 剥がれた板と中の配線（残骸）
 }
 // 梁のトラス（192px ごと）。格納庫と管制塔
 if(room!=3)for(int m=fdiv(oy,192);m<=fdiv(oy+g.h,192);m++){const int y=m*192-oy+150;fillRect(g,{0,y,g.w,10},c[3]);fillRect(g,{0,y,g.w,1},c[5]);fillRect(g,{0,y+9,g.w,1},c[0]);fillRect(g,{0,y+10,g.w,3},c[0]);
  for(int x=-pmod(ox,32);x<g.w;x+=32){wline(g,x,y+13,x+16,y+31,c[2]);wline(g,x+16,y+31,x+32,y+13,c[2]);}fillRect(g,{0,y+31,g.w,2},c[2]);D.hint(0,y,g.w,1);}
 if(room==0){   // 格納庫: 大扉（縁が発光）・床の誘導灯の列
  for(int n=fdiv(ox-40,340);n<=fdiv(ox+g.w,340);n++){const uint32_t h=sh2(uint32_t(n+700),19u);if(h%3u==0u)continue;const int x=n*340+30-ox;
   for(int m=fdiv(oy,192);m<=fdiv(oy+g.h,192);m++){const int y=m*192-oy+14;fillRect(g,{x,y,112,128},c[0]);fillRect(g,{x+4,y+4,104,124},c[1]);for(int q=0;q<8;q++)ditherRect(g,x+4,y+4+q*15,104,15,c[0],q);   // 大扉（下ほど明るい）
    fillRect(g,{x-3,y-3,118,3},cy);fillRect(g,{x-3,y-3,3,134},c[4]);fillRect(g,{x+112,y-3,3,134},c[4]);fillRect(g,{x+56,y+4,2,124},c[0]);
    D.light(x+56,y,cy,26,int(8+6*D.beat));D.hint(x-3,y-3,118,3);}}}
 if(room==1){   // 管制塔: 星空の窓と計器の灯
  for(int n=fdiv(ox-40,288);n<=fdiv(ox+g.w,288);n++){const int x=n*288+24-ox;
   for(int m=fdiv(oy,192);m<=fdiv(oy+g.h,192);m++){const int y=m*192-oy+22,w=176,hh=104;fillRect(g,{x-4,y-4,w+8,hh+8},c[4]);fillRect(g,{x,y,w,hh},rgb565(4,6,18));
    for(int q=0;q<36;q++){const uint32_t qq=sh2(uint32_t(n*9+m),uint32_t(q+3));const int sx=x+2+int(qq%uint32_t(w-4)),sy=y+2+int((qq>>8)%uint32_t(hh-4));const bool tw=(qq>>20)%3u==0u&&int(tm*2.f+float(q))%3==0;px(g,sx,sy,tw?c[5]:(qq>>16)&1u?rgb565(150,170,220):rgb565(70,86,140));}
    disc(g,x+w-46,y+hh-6,34,rgb565(20,26,62));disc(g,x+w-52,y+hh-12,32,rgb565(6,9,26));   // 遠い星の弧
    for(int q=0;q<14;q++)px(g,x+6+q,y+hh-4-q,rgb565(70,90,160));fillRect(g,{x+w/2,y,3,hh},c[3]);fillRect(g,{x,y+hh,w,1},c[0]);
    D.hint(x-4,y-4,w+8,4);D.hint(x-4,y-4,4,hh+8);D.light(x+w/2,y+hh/2,rgb565(90,110,200),22,6);
    fillRect(g,{x-8,y+hh+10,w+16,20},c[0]);fillRect(g,{x-8,y+hh+10,w+16,1},c[4]);   // 計器の台
    for(int q=0;q<10;q++){const bool on=((int(tm*(.8f+float(q%4)*.3f))+q+n)&3)!=0;const uint16_t lc=q%3==0?col().r:q%3==1?col().g:col().s;fillRect(g,{x+2+q*17,y+hh+16,8,5},on?lc:c[2]);if(on&&q%2==0)D.light(x+6+q*17,y+hh+18,lc,0,9);}}}}
 if(room==3){   // 小型艇の残骸: 折れた肋材・垂れる配線・火花
  for(int n=fdiv(ox-60,150);n<=fdiv(ox+g.w+60,150);n++){const uint32_t h=sh2(uint32_t(n+900),23u);const int x=n*150-ox+int(h%50u);
   for(int k2=0;k2<5;k2++){const int xx=x+k2*3;wline(g,xx,0,xx+60,g.h,c[k2<2?0:3]);}   // 肋材（斜め）
   if(h%3u==0u){for(int q=0;q<3;q++){int xx=x+30+q*5;for(int yy=0;yy<60+int((h>>5)%80u);yy++){xx+=int(sh2(h,uint32_t(yy+q*90))%3u)-1;if(yy%3==0)px(g,xx+int(std::lround(std::sin(tm*.9f+float(yy)*.06f)*2.f)),yy,q==1?am:c[4]);}}}   // 垂れる配線
   if(h%4u==1u){const int ph=int(tm*3.f+float(h&31u))%6;if(ph<2){const int sx=x+20,sy=60+int((h>>9)%80u);for(int q=0;q<6;q++){const uint32_t qq=sh2(h,uint32_t(q+ph*7));px(g,sx+int(qq%11u)-5,sy+int((qq>>5)%9u)-4,q&1?ye:c[5]);}D.light(sx,sy,ye,10,11);}}}}
 // 非常灯（橙の脈動。灯ごとに間がずれる）
 for(int n=fdiv(ox-30,256);n<=fdiv(ox+g.w+30,256);n++){const uint32_t h=sh2(uint32_t(n+room*31),33u);if(h%4u==3u)continue;const int x=n*256+50+int(h%100u)-ox,y=24-(oy>0?oy%192:oy%192);
  if(room==3&&(h&1u))continue;const float ph=pmodf(tm*.8f+float((h>>8)&15u)*.17f,1.6f);const float pul=ph<.7f?std::sin(ph/.7f*3.14159f):0.f;
  const int yy=(room==2)?0:24+((fdiv(oy,192)+1)*192-oy)%192-192;(void)y;
  fillRect(g,{x-6,yy,12,7},c[0]);fillRect(g,{x-6,yy,12,1},c[4]);fillRect(g,{x-4,yy+2,8,4},pul>.2f?rgb565(255,150,60):rgb565(96,50,24));
  if(pul>.2f){ditherRect(g,x-26,yy+8,52,26,rgb565(90,46,20),3);ditherRect(g,x-14,yy+8,28,14,rgb565(130,70,26),int(2+pul*3.f));}
  D.light(x,yy+4,am,int(10+pul*14),int(2+pul*12));}
}
inline void drawHangarNear(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const float pn=SHIP_PAR_NEAR;const int oxn=int(std::floor(D.ax*pn))-D.W/2+D.xa,oyn=int(std::floor(D.ay*pn))-D.H/2;
 const uint16_t c0=rgb565(kHangarRamp[D.room][0][0]*2/3,kHangarRamp[D.room][0][1]*2/3,kHangarRamp[D.room][0][2]*2/3+2),ye=rgb565(232,196,56),bk=rgb565(24,22,26);
 for(int i=fdiv(oxn-30,310);i<=fdiv(oxn+g.w+30,310);i++){const uint32_t h=sh2(uint32_t(i+D.room*131+800),17u);if(h%4u==0u)continue;const int x=i*310+50+int((h>>8)%190u)-oxn;
  fillRect(g,{x,0,15,g.h},c0);fillRect(g,{x,0,1,g.h},c[2]);fillRect(g,{x+14,0,1,g.h},c[1]);   // 支柱
  for(int y=-pmod(oyn,160);y<g.h;y+=160){fillRect(g,{x-3,y,21,5},c0);fillRect(g,{x-3,y,21,1},c[2]);hazardBand(g,x,y+40,15,12,ye,bk);}}
}
inline void drawCryoWall(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const int room=D.room,ox=D.ox,oy=D.oy;const float tm=D.tm;const int PW=48,PH=32;const bool off=D.wk.freezerOff;
 const uint16_t tl=rgb565(90,230,215),tlH=rgb565(180,250,240),gel=rgb565(110,230,120),gelD=rgb565(40,110,60),fr=rgb565(222,240,248),frD=rgb565(150,190,214);
 fillRect(g,g.bounds(),c[1]);
 for(int m=fdiv(oy,PH);m<=fdiv(oy+g.h,PH);m++){const int y=m*PH-oy;const int sh=int(sh2(uint32_t(m),uint32_t(room+3))%PW);   // 1 段ごとに継ぎ目がずれる化粧板
  for(int n=fdiv(ox-sh,PW);n<=fdiv(ox-sh+g.w,PW);n++){const int x=n*PW+sh-ox;const uint32_t h=sh2(uint32_t(n+room*41),uint32_t(m*17+5));
   const int sd=int(h%5u);fillRect(g,{x,y,PW,PH},sd==0?c[2]:sd==1?c[0]:c[1]);fillRect(g,{x,y,PW,1},c[3]);fillRect(g,{x,y,1,PH},c[3]);fillRect(g,{x,y+PH-1,PW,1},c[0]);fillRect(g,{x+PW-1,y,1,PH},c[0]);
   if((h>>6)%3u==0u){ditherRect(g,x+1,y+PH-9,PW-2,8,fr,3);ditherRect(g,x+1,y+PH-4,PW-2,3,fr,6);}   // 下の縁の霜
   if((h>>9)%7u==0u){for(int a=0;a<6;a++){const float an=float(a)*1.0472f;wline(g,x+24,y+14,x+24+int(std::cos(an)*8.f),y+14+int(std::sin(an)*8.f),fr);}px(g,x+24,y+14,col().w);}   // 雪の結晶
  }}
 // 冷却管（192px ごとに 2 本。霜の帯と結露）
 for(int m=fdiv(oy,192);m<=fdiv(oy+g.h,192);m++)for(int q=0;q<2;q++){const int y=m*192-oy+(q?160:24);fillRect(g,{0,y,g.w,7},c[3]);fillRect(g,{0,y,g.w,1},c[5]);fillRect(g,{0,y+6,g.w,1},c[0]);fillRect(g,{0,y+7,g.w,2},c[0]);
  for(int x=-pmod(ox,56);x<g.w;x+=56){fillRect(g,{x+10,y-2,9,11},c[4]);fillRect(g,{x+10,y-2,9,1},c[5]);ditherRect(g,x+8,y-2,13,11,fr,4);   // 継ぎ手と霜
   const uint32_t h=sh2(uint32_t(fdiv(x+ox,56)+m*5),uint32_t(q+60));if(h%3u==0u){const int dy=int(pmodf(tm*30.f+float(h&63u),60.f));if(dy<40)px(g,x+14,y+9+dy,tlH);}}
  D.hint(0,y,g.w,2);}
 if(room==0)for(int n=fdiv(ox-40,96);n<=fdiv(ox+g.w,96);n++){   // 廊下: カプセルの窓の列
  const int x=n*96+34-ox;const uint32_t h=sh2(uint32_t(n+500),9u);if(h%5u==0u)continue;
  for(int m=fdiv(oy,192);m<=fdiv(oy+g.h,192);m++){const int y=m*192-oy+52,w=28,hh=60;
   fillRect(g,{x-3,y-3,w+6,hh+6},c[4]);fillRect(g,{x-3,y-3,w+6,1},c[5]);fillRect(g,{x-3,y+hh+2,w+6,1},c[0]);
   for(int q=0;q<hh;q++)fillRect(g,{x,y+q,w,1},rgb565(30+q/3,100+q/2,112+q/2));   // ガラスの青緑（下ほど明るい）
   if((h>>4)%4u!=0u){const uint16_t sc=rgb565(14,36,46);disc(g,x+w/2,y+18,6,sc);fillRect(g,{x+w/2-5,y+24,11,28},sc);fillRect(g,{x+w/2-8,y+30,5,16},sc);fillRect(g,{x+w/2+4,y+30,5,16},sc);}   // 眠る人影（空のカプセルもある）
   ditherRect(g,x,y+hh-18,w,18,fr,5);ditherRect(g,x,y+hh-8,w,8,fr,9);for(int q=0;q<4;q++)px(g,x+3+q*6,y+3+(q&1),tlH);
   const bool on=off?((int(tm*1.5f)+n)&7)==0:(int(tm*.8f+float(h&7u))&1)==0;fillRect(g,{x+w/2-2,y+hh+5,5,3},on?(off?col().r:gel):c[0]);if(on)D.light(x+w/2,y+hh+6,off?col().r:gel,0,9);
   D.light(x+w/2,y+hh/2,tl,off?10:20,off?3:7);D.hint(x-3,y-3,w+6,2);}}
 if(room==1)for(int n=fdiv(ox-100,384);n<=fdiv(ox+g.w+100,384);n++){   // 冷凍機の部屋: 大きな冷却塔（送風機・霜）
  const int x=n*384+90-ox;for(int m=fdiv(oy,192);m<=fdiv(oy+g.h,192);m++){const int y=m*192-oy+10,w=92;
   fillRect(g,{x,y,w,170},c[0]);fillRect(g,{x+3,y+3,w-6,164},c[2]);for(int q=0;q<9;q++){fillRect(g,{x+3,y+10+q*18,w-6,2},c[3]);fillRect(g,{x+3,y+12+q*18,w-6,1},c[0]);}
   ditherRect(g,x+3,y+3,w-6,164,fr,off?2:4);fillRect(g,{x,y,w,2},c[5]);fillRect(g,{x,y,2,170},c[4]);
   const int fx=x+w/2,fy=y+52;disc(g,fx,fy,26,c[0]);disc(g,fx,fy,23,c[1]);const float an=off?1.0f:tm*(5.f+float(n&1));   // 送風機（止まると回らない）
   for(int b=0;b<4;b++){const float a=an+float(b)*1.5708f;wline(g,fx,fy,fx+int(std::cos(a)*21.f),fy+int(std::sin(a)*21.f),c[4]);wline(g,fx+1,fy,fx+1+int(std::cos(a)*21.f),fy+int(std::sin(a)*21.f),c[3]);}
   disc(g,fx,fy,4,c[5]);circ(g,fx,fy,26,off?c[3]:tl,0,0);D.light(fx,fy,off?rgb565(255,90,70):tl,off?10:24,off?4:int(7+5*D.beat));D.hint(x,y,w,2);
   fillRect(g,{x+10,y+104,w-20,8},off?rgb565(90,28,30):tl);fillRect(g,{x+10,y+104,w-20,1},off?rgb565(150,50,50):tlH);   // 状態の帯
  }}
 if(room==2)for(int n=fdiv(ox-40,160);n<=fdiv(ox+g.w,160);n++){   // 医務室: 診察台・モニタ・生体ゲルの槽
  const int x=n*160+20-ox;const uint32_t h=sh2(uint32_t(n+600),11u);for(int m=fdiv(oy,192);m<=fdiv(oy+g.h,192);m++){const int yb=m*192-oy+170;
   if(h%3u==0u){fillRect(g,{x,yb-22,64,6},c[4]);fillRect(g,{x,yb-22,64,1},c[5]);fillRect(g,{x+4,yb-16,4,16},c[0]);fillRect(g,{x+56,yb-16,4,16},c[0]);fillRect(g,{x+6,yb-28,22,6},fr);fillRect(g,{x+6,yb-28,22,1},c[5]);}   // 診察台と枕
   else if(h%3u==1u){const int mx=x+8,my=yb-96;fillRect(g,{mx,my,52,38},c[0]);fillRect(g,{mx,my,52,1},c[4]);fillRect(g,{mx+3,my+3,46,32},rgb565(6,22,18));   // 心拍のモニタ
    int pyv=my+20;for(int q=0;q<46;q++){const float t2=pmodf(float(q)*.13f-tm*1.6f,2.2f);const int dy=t2<.15f?-12:t2<.3f?8:t2<.45f?-3:0;const int yy=pyv+(off?0:dy);px(g,mx+3+q,yy,gel);if(q>0&&dy!=0&&!off)px(g,mx+3+q,yy+(dy<0?3:-3),gelD);}
    D.light(mx+26,my+19,gel,0,int(off?3:8));D.hint(mx,my,52,1);fillRect(g,{mx+24,my+38,4,60},c[0]);}
   else{const int tx=x+10,ty=yb-120;fillRect(g,{tx-3,ty-4,40,8},c[4]);fillRect(g,{tx-3,ty-4,40,1},c[5]);fillRect(g,{tx-3,ty+118,40,8},c[4]);   // 生体ゲルの槽
    for(int q=0;q<114;q++)fillRect(g,{tx,ty+4+q,34,1},rgb565(26+q/6,92+q/2,56+q/5));fillRect(g,{tx+2,ty+4,2,114},rgb565(180,250,190));
    for(int q=0;q<5;q++){const float t3=pmodf(tm*.3f+float(q)*.2f+float(h&7u)*.1f,1.f);px(g,tx+6+q*6+int(std::lround(std::sin(tm+float(q))*2.f)),ty+116-int(t3*108.f),rgb565(200,255,200));}
    D.light(tx+17,ty+60,gel,24,int(7+3*std::sin(tm*1.3f)));D.hint(tx-3,ty-4,40,1);}}}
 // 非常灯（冷たい白の脈動。止まると青く弱く）
 for(int n=fdiv(ox-30,220);n<=fdiv(ox+g.w+30,220);n++){const uint32_t h=sh2(uint32_t(n+room*23),33u);if(h%5u==4u)continue;const int x=n*220+40+int(h%110u)-ox;
  const float ph=pmodf(tm*.7f+float((h>>8)&15u)*.2f,2.f);const float pul=off?.15f:(ph<.9f?std::sin(ph/.9f*3.14159f):0.f);const int yy=((fdiv(oy,192)+1)*192-oy)%192-192+30;
  fillRect(g,{x-7,yy,14,6},c[0]);fillRect(g,{x-7,yy,14,1},c[5]);fillRect(g,{x-5,yy+2,10,3},pul>.2f?rgb565(210,240,255):rgb565(60,86,110));
  if(pul>.2f){ditherRect(g,x-24,yy+7,48,24,rgb565(60,100,130),3);ditherRect(g,x-12,yy+7,24,12,rgb565(100,150,184),int(2+pul*3.f));}D.light(x,yy+3,rgb565(190,230,255),int(8+pul*14),int(2+pul*11));}
 // 霧（網目の濃さがゆっくり揺れる。冷凍機が止まると薄い）
 {const int lv=int((off?.5f:1.5f)+(off?.5f:1.f)*std::sin(tm*.4f));for(int y=0;y<g.h;y+=40){const float t=std::sin(tm*.3f+float(y+oy)*.02f);ditherRect(g,0,y,g.w,24,fr,std::max(0,lv+int(t*1.5f)));}}
}
inline void drawCryoNear(DunWall&D){
 Surface&g=D.g;const uint16_t*c=D.c;const float pn=SHIP_PAR_NEAR;const int oxn=int(std::floor(D.ax*pn))-D.W/2+D.xa,oyn=int(std::floor(D.ay*pn))-D.H/2;
 const uint16_t c0=rgb565(kCryoRamp[D.room][0][0]*2/3,kCryoRamp[D.room][0][1]*2/3,kCryoRamp[D.room][0][2]*2/3+2),fr=rgb565(222,240,248);
 for(int i=fdiv(oxn-30,300);i<=fdiv(oxn+g.w+30,300);i++){const uint32_t h=sh2(uint32_t(i+D.room*131+950),17u);if(h%4u==0u)continue;const int x=i*300+40+int((h>>8)%190u)-oxn;
  fillRect(g,{x,0,13,g.h},c0);fillRect(g,{x,0,1,g.h},c[3]);fillRect(g,{x+12,0,1,g.h},c[1]);ditherRect(g,x,0,13,g.h,fr,2);   // 霜の付いた冷却管の柱
  for(int y=-pmod(oyn,128);y<g.h;y+=128){fillRect(g,{x-3,y,19,5},c0);fillRect(g,{x-3,y,19,1},c[4]);ditherRect(g,x-4,y-4,21,12,fr,6);}}
}

