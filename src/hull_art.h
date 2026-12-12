// 潜水艇の絵（コードで描く。船体 6 種）。工房・港・海図・潜水の出口で同じ絵を使う（v3::drawHull）。Arduino・M5 に依存しない。
// 色は src/screens_v3.h の Pal と同じ値（ART.md の全体パレット）。dark=設計図がまだ無い船体は影だけ。
#pragma once
// dive3_view.h の namespace v3 の中で読む（rect・disc・Surface の後）。単独では読まない。
struct HP{uint16_t K0,WH,C1,C2,LT,GY,WA,B3,GD,H1;};
inline uint16_t hexc(uint32_t v){return rgb565(uint8_t(v>>16),uint8_t(v>>8),uint8_t(v));}
inline const HP& hp(){static const HP p{hexc(0x050A1A),hexc(0xF2FFF4),hexc(0x38C9CB),hexc(0x81F5DB),hexc(0xFFD181),hexc(0x8FA3B8),hexc(0xFF685C),hexc(0x236CA0),hexc(0x56657E),hexc(0x232C55)};return p;}
inline void hullEllipse(Surface&g,int x0,int y0,int x1,int y1,uint16_t c){
 float cx=(x0+x1+1)/2.f,cy=(y0+y1+1)/2.f,rx=(x1-x0+1)/2.f,ry=(y1-y0+1)/2.f;
 for(int y=y0;y<=y1;y++){float t=(y+.5f-cy)/ry;float w=rx*std::sqrt(std::max(0.f,1-t*t));rect(g,int(std::lround(cx-w)),y,std::max(1,int(std::lround(w*2))),1,c);}
}
inline void drawHull(Surface&g,int hull,int cx,int cy,int s=1,bool dark=false){
 const HP P=hp();
 auto R=[&](int x,int y,int w,int h,uint16_t col){rect(g,cx+x*s,cy+y*s,w*s,h*s,col);};
 auto E=[&](int x0,int y0,int x1,int y1,uint16_t col){hullEllipse(g,cx+x0*s,cy+y0*s,cx+x1*s,cy+y1*s,col);};
 auto D=[&](int x,int y,int r,uint16_t col){disc(g,cx+x*s,cy+y*s,r*s,col);};
 auto K=[&](uint16_t col){return dark?P.H1:col;};   // 設計図がまだ無い艇体は影だけ
 switch(hull){
  case 0:{   // 小舟: 木の小さなボートに丸い窓の屋根
   E(-27,-3,27,12,P.K0);E(-26,-2,26,11,K(hexc(0xB98A4E)));R(-23,2,46,2,K(hexc(0xE3B777)));R(-24,7,48,1,K(hexc(0x8A6234)));
   E(-10,-15,10,1,P.K0);E(-9,-14,9,0,K(P.C1));R(-6,-11,4,2,K(P.WH));R(0,-24,1,10,K(P.GY));R(1,-24,5,3,K(P.WA));break;}
  case 1:{   // 漁船改・はくちょう: 白い船体と青い帯・船橋・白鳥の船首
   E(-31,-3,31,13,P.K0);E(-30,-2,30,12,K(P.WH));R(-27,5,54,2,K(P.C1));R(-27,8,54,1,K(P.B3));
   R(-10,-14,18,12,P.K0);R(-9,-13,16,10,K(hexc(0xDDE8F0)));R(-7,-11,4,4,K(P.C1));R(-1,-11,4,4,K(P.C1));R(1,-18,2,5,K(P.GY));
   R(25,-9,4,11,P.K0);R(26,-8,2,10,K(P.WH));D(28,-11,3,P.K0);D(28,-11,2,K(P.WH));R(30,-11,4,2,K(P.LT));break;}
  case 2:{   // エビ型探査艇: 赤橙の殻・腕・ソナーの皿
   E(-26,-9,24,9,P.K0);E(-25,-8,23,8,K(hexc(0xE8704A)));R(-20,-5,38,2,K(hexc(0xFFA27A)));R(-12,-8,2,16,K(hexc(0xB04A30)));R(-2,-8,2,16,K(hexc(0xB04A30)));R(8,-8,2,16,K(hexc(0xB04A30)));
   R(-34,-4,10,8,P.K0);R(-33,-3,8,6,K(hexc(0xC95A38)));R(22,-3,14,4,P.K0);R(23,-2,12,2,K(P.GY));R(34,-6,3,4,K(P.GY));R(34,1,3,4,K(P.GY));
   D(16,-5,2,P.WH);R(15,-5,2,2,P.K0);R(-2,-17,1,8,P.GY);E(-8,-20,5,-15,P.K0);E(-7,-19,4,-16,K(P.C2));break;}
  case 3:{   // マンタ型高速艇: 広い翼
   for(int y=-9;y<=9;y++){const int hw=34-(y<0?-y:y)*3;R(-hw-2,y,hw*2+4,1,P.K0);}
   for(int y=-8;y<=8;y++){const int hw=34-(y<0?-y:y)*3;R(-hw,y,hw*2,1,K(y<-2?hexc(0x3C8FE0):hexc(0x2563B5)));}
   R(-38,-1,8,2,K(P.C2));R(-40,0,6,1,K(P.WH));E(2,-6,18,2,P.K0);E(3,-5,17,1,K(P.C2));R(8,-5,3,2,K(P.WH));R(-14,-1,16,1,K(P.C1));break;}
  case 4:{   // 深海の鐘: 真鍮の釣り鐘形・窓・つり縄
   R(0,-25,1,8,K(P.GY));E(-17,-18,17,14,P.K0);E(-16,-17,16,13,K(hexc(0xC8A04A)));R(-14,-12,3,22,K(hexc(0xE6C877)));R(-19,10,38,4,P.K0);R(-18,11,36,2,K(hexc(0x8E6F2E)));
   D(0,-4,5,P.K0);D(0,-4,4,K(P.C1));R(-2,-6,2,2,K(P.WH));D(-24,-8,2,K(P.C2));D(-27,-15,1,K(P.C2));D(23,-10,2,K(P.C2));break;}
  default:{  // 星船の脱出艇: 銀と青緑の流線形・窓・光る噴射
   E(-30,-10,30,10,P.K0);E(-29,-9,29,9,K(hexc(0xA8DCEA)));R(-24,-1,48,2,K(P.C1));R(-26,4,40,1,K(P.GY));
   E(6,-8,24,2,P.K0);E(7,-7,23,1,K(P.C2));R(12,-6,4,2,K(P.WH));R(-32,-14,8,6,P.K0);R(-31,-13,6,4,K(hexc(0x5CB0C8)));R(-32,8,8,6,P.K0);R(-31,9,6,4,K(hexc(0x5CB0C8)));
   D(-33,0,4,K(P.LT));D(-33,0,2,K(P.WH));R(-44,-1,9,2,K(P.LT));R(-50,0,5,1,K(hexc(0xFFE9A8)));R(28,-2,3,4,K(P.GD));break;}
 }
}
// ---- 潜水中の仲間の小さな艇（WORLD_PLAN 4c・P4e）。港・工房の絵（drawHull）を 20〜28px に描き直したもの。右向きを描き、face<0 で左右反転。
// type: 0 小舟・1 はくちょう・2 エビ型・3 マンタ型・4 深海の鐘・5 星船の脱出艇（hull 番号と同じ）
inline void drawAlly(Surface&g,int type,int face,int cx,int cy,float tm,float wob=0){
 const HP P=hp();const int f=face>=0?1:-1;cy+=int(std::lround(std::sin(tm*3.f+wob)*1.2f));
 auto R=[&](int x,int y,int w,int h,uint16_t c){rect(g,f>0?cx+x:cx-x-w+1,cy+y,w,h,c);};
 switch(type){
  case 0:   // 小舟: 木の船体に丸い窓の屋根と旗
   R(-10,0,21,6,P.K0);R(-9,1,19,4,hexc(0xB98A4E));R(-8,2,17,1,hexc(0xE3B777));R(-9,5,19,1,hexc(0x8A6234));
   R(-3,-6,9,6,P.K0);R(-2,-5,7,4,P.C1);R(0,-4,2,2,P.WH);R(1,-12,1,6,P.GY);R(2,-12,4,2,P.WA);break;
  case 1:   // はくちょう: 白い船体・船橋・白鳥の首
   R(-12,0,25,6,P.K0);R(-11,1,23,4,P.WH);R(-11,3,23,1,P.C1);R(-11,5,23,1,P.B3);
   R(-5,-6,10,6,P.K0);R(-4,-5,8,4,hexc(0xDDE8F0));R(-3,-4,2,2,P.C1);R(0,-4,2,2,P.C1);R(0,-9,1,3,P.GY);
   R(10,-5,3,6,P.K0);R(11,-4,1,5,P.WH);R(10,-8,4,3,P.K0);R(11,-7,2,2,P.WH);R(14,-7,3,1,P.LT);break;
  case 2:   // エビ型: 赤橙の殻・腕・目
   R(-9,-2,19,7,P.K0);R(-8,-1,17,5,hexc(0xE8704A));R(-7,0,15,1,hexc(0xFFA27A));R(-4,-1,1,5,hexc(0xB04A30));R(0,-1,1,5,hexc(0xB04A30));R(4,-1,1,5,hexc(0xB04A30));
   R(-13,0,4,4,P.K0);R(-12,1,2,2,hexc(0xC95A38));R(10,-2,6,2,P.K0);R(11,-2,4,1,P.GY);R(10,3,6,2,P.K0);R(11,3,4,1,P.GY);R(6,-4,2,2,P.WH);R(7,-4,1,1,P.K0);R(7,-7,1,3,P.GY);break;
  case 3:{  // マンタ型: 広い翼
   for(int y=-5;y<=5;y++){const int hw=std::max(1,13-(y<0?-y:y)*2);R(-hw-1,y,hw*2+3,1,P.K0);}
   for(int y=-5;y<=5;y++){const int hw=std::max(0,13-(y<0?-y:y)*2);R(-hw,y,hw*2+1,1,y<-1?hexc(0x3C8FE0):hexc(0x2563B5));}
   R(-17,0,4,1,P.C2);R(2,-3,7,5,P.K0);R(3,-2,5,3,P.C2);R(5,-2,2,1,P.WH);break;}
  case 4:{  // 深海の鐘: 真鍮の釣り鐘
   static const int8_t W[9]={6,8,10,12,12,14,14,14,16};
   R(0,-16,1,6,P.GY);
   for(int i=0;i<9;i++){const int y=-10+i,w=W[i];R(-w/2-1,y,w+2,1,P.K0);R(-w/2,y,w,1,hexc(0xC8A04A));R(-w/2+1,y,2,1,hexc(0xE6C877));}
   R(-9,-1,19,3,P.K0);R(-8,0,17,1,hexc(0x8E6F2E));R(-2,-6,5,4,P.K0);R(-1,-5,3,2,P.C1);break;}
  default:{ // 星船の脱出艇: 銀と青緑の流線形・噴射
   R(-11,-3,23,7,P.K0);R(-10,-2,21,5,hexc(0xA8DCEA));R(-10,0,21,1,P.C1);R(2,-6,8,4,P.K0);R(3,-5,6,2,P.C2);R(5,-5,2,1,P.WH);
   R(-9,4,6,2,P.K0);R(-8,4,4,1,hexc(0x5CB0C8));R(-14,-2,3,5,P.K0);R(-17,-1,4,3,(int(tm*14)&1)?P.LT:hexc(0xFFE9A8));R(-21,0,4,1,hexc(0xFFE9A8));break;}
 }
}
