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
inline void harbor(Banner& b,unsigned rep,bool storm,unsigned frame=0,const uint8_t*a=kArt){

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
 b.rect(13,22,61,17,C_WD);
 for(int x=16;x<74;x+=7)b.rect(x,23,1,15,C_WL);b.rect(15,24,57,12,C_WK);
 for(int y=0;y<8;y++)b.rect(8+y*2,14+y,71-y*4,1,y%2?C_H1:C_TL);
 b.rect(21,25,14,10,C_LT);b.rect(43,25,23,11,C_CR);
 b.rect(43,30,23,6,C_NV);b.rect(53,30,2,6,C_G1);
 b.rect(17,26,2,8,C_WD);b.rect(32,26,2,8,C_WD);
 b.rect(76,28,22,11,C_H2);
 // Small harbor lanterns and moored skiff.
 for(int x=4;x<160;x+=26){b.rect(x,34,2,5,C_WK);b.dot(x,33,C_LT);}
 b.rect(111,35,32,3,C_WD);b.rect(114,38,26,2,C_WK);b.rect(123,31,9,4,C_CR);b.dot(133,31,C_C2);b.rect(79,31,16,2,C_C1);
 b.sprite(82,23,a,ART_UKI);
 for(unsigned i=0;i<1+rep/10;i++){int x=15+int(i)*16;b.rect(x,22,3,6,C_LT);b.dot(x+1,23,C_WH);}
 if(rep>=10){b.rect(14,12,53,3,C_G1);b.rect(28,26,28,6,C_NV);b.rect(30,27,24,1,C_C2);}
 if(rep>=20){b.rect(76,19,21,7,C_CR);b.rect(78,20,17,3,C_LT);b.sprite(4,25,a,ART_GUEST_A);}
 if(rep>=30){b.rect(34,5,18,8,C_H0);b.rect(36,6,14,5,C_C2);b.sprite(58,24,a,ART_GUEST_B);}
 if(storm){for(int i=0;i<15;i++){int x=(i*17+int(frame)*3)%160,y=(i*11+int(frame)*2)%50;b.line(x,y,x-3,y+5,C_GY);}b.line(138,2,130,12,C_WH);b.line(130,12,138,12,C_WH);b.line(138,12,127,22,C_C2);}
 return;
}
inline void droneBanner(Banner& b,unsigned rooms,unsigned frame,const uint8_t*a=kArt){
b.data.fill(C_H0);
 for(int x=0;x<160;x+=20){b.rect(x,0,4,52,C_H2);b.rect(x+1,5,2,9,C_C1);b.rect(x+1,35,2,8,C_G1);}
 b.rect(0,0,160,4,C_H3);b.rect(0,48,160,4,C_H3);
 int px=12+int(std::min(rooms,8u))*13;
 for(int y=18;y<38;y++)for(int x=px+12;x<px+40;x++)if(abs(y-28)<(x-px)/3&&((x+y+int(frame))%4==0))b.dot(x,y,C_B4);
 b.sprite(px,18+(frame%2),a,ART_UKI);
 return;
}
inline void fishingBanner(Banner& b,unsigned progress,unsigned frame,const uint8_t*a=kArt,bool buoy=false,unsigned fish=0,FishingPhase phase=FishingPhase::Reeling,unsigned available=7,unsigned selected=0){

 for(int y=0;y<52;y++)for(int x=0;x<160;x++)b.dot(x,y,y<13?C_D0:y<25?C_D1:((x+y*7+frame)%31<3?C_C1:C_B3));
 if(!buoy){b.rect(0,22,46,4,C_WD);b.rect(8,26,3,26,C_WK);b.rect(37,26,3,26,C_WK);}else{b.rect(4,21,42,5,C_H2);b.rect(13,13,24,8,C_G1);b.rect(24,4,3,9,C_C1);b.rect(21,3,9,4,C_C2);b.rect(8,26,34,3,C_WA);}
 if(phase!=FishingPhase::Idle){
  int bx=104,by=25+int(frame%2)+(phase==FishingPhase::Bite?4:0);
  b.line(40,18,79,8,C_CR);b.line(79,8,bx+2,by+4,C_WH);b.rect(bx,by,5,8,C_WA);b.rect(bx,by+5,5,3,C_WH);
  if(phase==FishingPhase::Bite){b.line(97,by-4,101,by-1,C_LT);b.line(112,by-1,116,by-4,C_LT);b.rect(105,by-8,3,5,C_LT);}
 }
 if(phase==FishingPhase::Reeling)b.sprite(100-int(std::min(progress,100u)/5),22,a,speciesSprite(fish));
 else for(unsigned slot=0;slot<3;slot++)if(available&(1u<<slot)){
  int x=55+int(slot)*32+int((frame+slot*3)%7)-3,y=31+int((frame/3+slot)%3);
  for(int j=-2;j<=2;j++)for(int i=-6;i<=6;i++)if(i*i+5*j*j<=36)b.dot(x+i,y+j,C_B1);
  b.line(x-6,y,x-10,y-3,C_B1);b.line(x-6,y,x-10,y+3,C_B1);
  if(slot==selected){b.line(x-9,y-5,x-5,y-5,C_C2);b.line(x+5,y-5,x+9,y-5,C_C2);}
 }
 return;
}

enum class ResultPhase:uint8_t{Sales,Storm,Rescue,Summary,Discovery};
constexpr ResultPhase resultPhase(End end,uint32_t ms,bool skip=false,bool discovery=false){
 if(skip)return ResultPhase::Summary;
 if(end==End::Lost)return ms<1200?ResultPhase::Rescue:ms<2400?ResultPhase::Storm:ResultPhase::Summary;
 if(end==End::Storm)return ms<1600?ResultPhase::Sales:discovery&&ms<3000?ResultPhase::Discovery:ms<(discovery?4600u:3200u)?ResultPhase::Storm:ResultPhase::Summary;
 return end==End::Returned?(ms<1600?ResultPhase::Sales:discovery&&ms<3000?ResultPhase::Discovery:ResultPhase::Summary):ResultPhase::Summary;
}
inline void discoveryBanner(Banner&b,uint64_t fish,unsigned relic,unsigned records,unsigned frame,const uint8_t*a=kArt){
 b.data.fill(C_H0);
 for(int y=0;y<52;y++)for(int x=0;x<160;x++){int dx=x-80,dy=y-26,d=dx*dx+dy*dy;if(d>400&&d<550)b.dot(x,y,C_P1);if((x*17+y*13+frame)%71==0)b.dot(x,y,C_C1);}
 b.rect(23,40,114,4,C_G1);b.rect(32,44,96,3,C_H2);
 if(relic){for(int y=7;y<37;y++)for(int x=65;x<95;x++)if(abs(x-80)+abs(y-22)<14)b.dot(x,y,abs(x-80)+abs(y-22)>10?C_G1:C_P3);b.dot(80,22,C_WH);}
 else if(records){b.rect(68,8,24,30,C_G1);b.rect(71,11,18,18,C_H2);for(int i=0;i<3;i++)b.rect(74,14+i*5,12-i*2,2,C_C2);}
 else{unsigned n=0;for(unsigned id=0;id<SpeciesCount&&n<5;id++)if(fish&speciesBit(id)){b.sprite(28+int(n)*22,17+int((n+frame)%2),a,speciesSprite(id));++n;}}
}
// Render committed sale results only; no campaign state mutation.
inline void salesBanner(Banner& b,const std::array<uint8_t,4>& sold,unsigned rep,unsigned frame,const uint8_t*a=kArt,const std::array<uint8_t,SpecialtyCount>&special={}){
b.data.fill(C_WK);
 b.rect(0,0,160,8,C_NV);b.rect(0,8,160,2,C_G1);
 for(int x=0;x<160;x+=20){b.rect(x,10,18,24,C_WD);b.rect(x+1,11,16,22,C_WL);}
 for(int x=8;x<153;x+=28){b.rect(x,12,18,9,C_H0);b.rect(x+2,14,14,1,C_C1);b.rect(x+2,17,7,1,C_LT);}
 for(int x=4;x<160;x+=30){b.rect(x,0,5,6,C_LT);b.dot(x+2,3,C_WH);}
 b.rect(0,43,160,9,C_G0);for(int x=0;x<160;x+=16)b.line(x,44,x-6,51,C_WK);
 unsigned total=0;for(auto n:sold)total+=n;
 unsigned served=std::min(total,(frame+1)*2),seats=std::min(9u,6+rep/10);
 constexpr unsigned dishes[]={ART_SUSHI_AJI,ART_SUSHI_TAI,ART_SUSHI_TAKO,ART_SUSHI_STAR};
 b.sprite(72,9,a,ART_UKI);
 for(unsigned j=0;j<seats;j++){int x=4+int(j)*17;b.rect(x+3,39,10,5,C_H2);if(j<total)b.sprite(x,24+(j%2),a,j%2?ART_GUEST_B:ART_GUEST_A);}
 b.rect(0,31,160,4,C_CR);b.rect(0,35,160,4,C_WD);
 unsigned i=0;for(unsigned k=0;k<4;k++)for(unsigned n=0;n<sold[k]&&i<served;n++,i++){int x=4+int(i)*17;unsigned dish=dishes[k];for(unsigned s=0;s<SpecialtyCount;s++)if(specialties[s].family==k&&n<special[s])dish=s==0?ART_SUSHI_MAGURO:ART_SUSHI_IKA;b.sprite(x,20,a,dish);if(i+1==served){b.dot(x+13,21,C_C2);b.dot(x+12,19,C_WH);}}
 return;
}
inline void stormBanner(Banner& b,unsigned rep,unsigned frame,const uint8_t*a=kArt){
 harbor(b,rep,true,frame,a);int phase=int(frame%8);
 for(int y=0;y<33;y++)for(int x=94;x<160;x++){int dx=x-127,dy=(y-15)*2,d=dx*dx+dy*dy,rr=17+phase*2;if(d>=rr*rr-rr&&d<=rr*rr+rr&&((x+y+phase)%3))b.dot(x,y,phase%2?C_P2:C_C1);}
 for(int x=0;x<160;x++)b.dot(x,40+((x+phase*4)%17<8?0:2),C_B4);
 return;
}
inline void rescueBanner(Banner& b,unsigned frame,const uint8_t*a=kArt){
b.data.fill(C_B2);
 for(int y=0;y<52;y++)for(int x=0;x<160;x++){if(y<8)b.dot(x,y,C_B4);else if((x+y*5+int(frame))%43==0)b.dot(x,y,C_C1);}
 b.rect(46,7,68,7,C_G1);b.rect(54,14,52,4,C_H2);
 int y=35-int(std::min(frame,7u))*3;b.line(80,16,80,y+5,C_GY);b.sprite(72,y,a,ART_DIVER);b.sprite(96,y,a,ART_UKI);return;
}

#ifndef ARDUINO
inline Banner harbor(unsigned rep,bool storm,unsigned frame=0,const uint8_t*a=kArt){Banner b;harbor(b,rep,storm,frame,a);return b;}
inline Banner droneBanner(unsigned rooms,unsigned frame,const uint8_t*a=kArt){Banner b;droneBanner(b,rooms,frame,a);return b;}
inline Banner fishingBanner(unsigned progress,unsigned frame,const uint8_t*a=kArt){Banner b;fishingBanner(b,progress,frame,a);return b;}
inline Banner salesBanner(const std::array<uint8_t,4>&sold,unsigned rep,unsigned frame,const uint8_t*a=kArt){Banner b;salesBanner(b,sold,rep,frame,a);return b;}
inline Banner stormBanner(unsigned rep,unsigned frame,const uint8_t*a=kArt){Banner b;stormBanner(b,rep,frame,a);return b;}
inline Banner rescueBanner(unsigned frame,const uint8_t*a=kArt){Banner b;rescueBanner(b,frame,a);return b;}
#endif
}
