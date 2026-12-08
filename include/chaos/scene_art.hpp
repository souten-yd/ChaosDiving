#pragma once
#include "art.hpp"
namespace chaos {
// Small indexed canvas. Same implementation is used by host previews and firmware.
template<int Width,int Height> struct PixelScene{
 std::array<uint8_t,Width*Height> data{};
 void dot(int x,int y,uint8_t c){if(x>=0&&x<Width&&y>=0&&y<Height)data[y*Width+x]=c;}
 void rect(int x,int y,int w,int h,uint8_t c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)dot(x+i,y+j,c);}
 void line(int x0,int y0,int x1,int y1,uint8_t c){int dx=abs(x1-x0),dy=-abs(y1-y0),sx=x0<x1?1:-1,sy=y0<y1?1:-1,e=dx+dy;while(true){dot(x0,y0,c);if(x0==x1&&y0==y1)break;int t=2*e;if(t>=dy){e+=dy;x0+=sx;}if(t<=dx){e+=dx;y0+=sy;}}}
 void sprite(int x,int y,const uint8_t*a,unsigned off){for(int j=0;j<16;j++)for(int i=0;i<16;i++)if(a[off+j*16+i]!=255)dot(x+i,y+j,a[off+j*16+i]);}
};
using Banner=PixelScene<160,52>;
inline Banner harbor(unsigned rep,bool storm,unsigned frame=0,const uint8_t*a=kArt){
 Banner b;
 for(int y=0;y<52;y++)for(int x=0;x<160;x++){
  int hill=24+(x/13%3)-int((x<72?72-x:0)/12);
  uint8_t c=y<14?(storm?C_P0:C_D0):y<30?(storm?C_P1:C_D1):y<40?C_B4:C_B3;
  if(y>=hill&&y<34&&x<80)c=y==hill?C_AL:C_AD;
  if(y>=34&&((x+frame*2+y*7)%23<4))c=C_C1;
  b.dot(x,y,c);
 }
 // Distant fallen star ring, pier, tile roof and lit sushi counter.
 for(int y=2;y<28;y++)for(int x=103;x<151;x++){int dx=x-127,dy=(y-15)*2;int d=dx*dx+dy*dy;if(d>=390&&d<=500)b.dot(x,y,C_H3);if(d>=420&&d<=448)b.dot(x,y,C_C2);}
 b.rect(0,39,160,5,C_WD);b.rect(0,39,160,1,C_G1);
 for(int x=3;x<160;x+=12)b.rect(x,44,2,8,C_WK);
 b.rect(13,22,61,17,C_WD);b.rect(15,24,57,12,C_WK);
 for(int y=0;y<8;y++)b.rect(8+y*2,14+y,71-y*4,1,y%2?C_H1:C_TL);
 b.rect(21,25,14,10,C_LT);b.rect(43,25,23,11,C_CR);
 b.rect(43,30,23,6,C_NV);b.rect(53,30,2,6,C_G1);
 b.rect(17,26,2,8,C_WD);b.rect(32,26,2,8,C_WD);
 b.rect(76,28,22,11,C_H2);b.rect(79,31,16,2,C_C1);
 b.sprite(82,23,a,ART_UKI);
 for(unsigned i=0;i<1+rep/10;i++){int x=15+int(i)*16;b.rect(x,22,3,6,C_LT);b.dot(x+1,23,C_WH);}
 if(storm){for(int i=0;i<15;i++){int x=(i*17+int(frame)*3)%160,y=(i*11+int(frame)*2)%50;b.line(x,y,x-3,y+5,C_GY);}b.line(138,2,130,12,C_WH);b.line(130,12,138,12,C_WH);b.line(138,12,127,22,C_C2);}
 return b;
}
inline Banner droneBanner(unsigned rooms,unsigned frame,const uint8_t*a=kArt){
 Banner b;b.data.fill(C_H0);
 for(int x=0;x<160;x+=20){b.rect(x,0,4,52,C_H2);b.rect(x+1,5,2,9,C_C1);b.rect(x+1,35,2,8,C_G1);}
 b.rect(0,0,160,4,C_H3);b.rect(0,48,160,4,C_H3);
 int px=12+int(std::min(rooms,8u))*13;
 for(int y=18;y<38;y++)for(int x=px+12;x<px+40;x++)if(abs(y-28)<(x-px)/3&&((x+y+int(frame))%4==0))b.dot(x,y,C_B4);
 b.sprite(px,18+(frame%2),a,ART_UKI);
 return b;
}
inline Banner fishingBanner(unsigned progress,unsigned frame,const uint8_t*a=kArt){
 Banner b;
 for(int y=0;y<52;y++)for(int x=0;x<160;x++)b.dot(x,y,y<13?C_D0:y<25?C_D1:((x+y*7+frame)%31<3?C_C1:C_B3));
 b.rect(0,22,46,4,C_WD);b.rect(8,26,3,26,C_WK);b.rect(37,26,3,26,C_WK);
 b.line(40,18,79,8,C_CR);b.line(79,8,106,29,C_WH);b.rect(104,25+(frame%2),5,8,C_WA);b.rect(104,30+(frame%2),5,3,C_WH);
 b.sprite(100-int(std::min(progress,100u)/5),35,a,ART_AJI);
 return b;
}
}
