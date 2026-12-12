#pragma once
#include "game.hpp"
#include "generated_art.h"
namespace chaos {
using Tile=std::array<uint8_t,256>;
struct Viewport {int x,y,cols,rows;};
constexpr Viewport coreView{0,32,10,5};
constexpr Viewport roundView{-32,24,12,6}; // relative to centered 320x240 UI
constexpr int ViewW=10,ViewH=5;
struct Camera {int x=0,y=0;};
inline Camera camera(int p,Viewport v=coreView){return {std::clamp(p%W-(v.cols-1)/2,0,W-v.cols),std::clamp(p/W-(v.rows-1)/2,0,H-v.rows)};}
inline int screenCell(Camera c,int x,int y,Viewport v=coreView){if(x<v.x||x>=v.x+32*v.cols||y<v.y||y>=v.y+32*v.rows)return -1;return (c.y+(y-v.y)/32)*W+c.x+(x-v.x)/32;}
inline uint16_t artColor(const uint8_t*a,int n){return uint16_t(a[n*2])|(uint16_t(a[n*2+1])<<8);}
inline void stamp(Tile&t,const uint8_t*a,unsigned off){for(int p=0;p<256;p++)if(a[off+p]!=255)t[p]=a[off+p];}
inline unsigned speciesSprite(unsigned id){constexpr unsigned offsets[SpeciesCount]={ART_AJI,ART_TAI,ART_TAKO,ART_STAR,ART_MAGURO,ART_IKA,ART_ICE_FISH,ART_VENT_SHRIMP,ART_SAND_FISH,ART_BONE_FISH,ART_KELP_FISH,ART_TRENCH_FISH,ART_MAGNET_FISH,ART_HOSHIEI,ART_CORE_FISH,ART_DUCT_CRAB,ART_SARDINE,ART_FLATFISH,ART_REEF_WRASSE,ART_KELP_EEL,ART_LEAF_DRAGON,ART_LANTERN_SQUID,ART_WRECK_GOBY,ART_GEAR_LOBSTER,ART_PRISM_JELLY,ART_GLASS_TETRA,ART_FROST_RAY,ART_ICE_CRAB,ART_VENT_WORM,ART_EMBER_FISH,ART_FOSSIL_EEL,ART_BONE_RAY,ART_DUNE_SOLE,ART_SAND_LOBSTER,ART_FLUX_JELLY,ART_COMPASS_FISH,ART_DUCT_SHRIMP,ART_CIRCUIT_EEL,ART_ABYSS_ANGLER,ART_GHOST_SQUID,ART_CORE_MEDUSA,ART_SOLAR_RAY,ART_MOON_FISH,ART_STAR_NAUTILUS,ART_HARBOR_SHRIMP,ART_CORAL_BREAM,ART_MIRROR_KOI,ART_DEEP_ORBIT,ART_GOLDEN_KISU,ART_RING_BREAM,ART_PRISM_JELLY,ART_GHOST_SQUID,ART_CORE_MEDUSA,ART_STAR_NAUTILUS};return offsets[id<SpeciesCount?id:0];}
// Fixed, low-contrast habitat silhouettes in world coordinates. No per-frame
// background invalidation, extra assets, physics, or collision changes.
inline uint8_t habitatDetail(unsigned b,int x,int y,uint8_t c){
 switch(b){
 case 0: if(y<42&&(x+y/3)%67==0)return C_C1;break;
 case 1: {int stem=x%37-18+(y/6)%5-2;if(y>55&&(stem==0||((y%13)<3&&abs(stem)<5)))return C_AL;break;}
 case 2: if(y>24&&y<110&&((x%78==7&&y%12<9)||(y%37==8&&x%78<19)))return C_H3;break;
 case 3: {int dx=x%57-28,dy=y%41-20;if(abs(dx)+abs(dy)==9)return C_P1;if(dx==0&&dy==0)return C_P3;break;}
 case 4: if(y<48&&abs(x%36-18)<(48-y)/9&&y%4==0)return C_D1;break;
 case 5: if(y>95&&x%58>25&&x%58<32&&((y+x)%9)<2)return C_OD;break;
 case 6: if(y>45&&y<110&&((x%26==4&&y%32<20)||(y%32==19&&x%26<8)))return C_G0;break;
 case 7: if(y>80&&(y+(x%52)/5)%17==0)return C_G1;break;
 case 8: if((x+y)%47==0&&y%20<9)return C_P3;break;
 case 9: if(y%42==7&&x%64<42)return C_H3;if(x%64==42&&y%42<8)return C_GD;break;
 case 10: if(y>40&&x%53==((y/9)%4)+11&&y%17<3)return C_H2;break;
 case 11: {int dx=x%88-44,dy=y-72,d=dx*dx+dy*dy;if(d>=420&&d<=470)return C_H3;if(d>=180&&d<=200)return C_C1;break;}
 }
 return c;
}
inline Tile drawTile(const Game&g,int cell,const uint8_t*a=kArt,unsigned frame=0,bool left=false){
 Tile t{};int cx=cell%W,cy=cell/W;auto seed=mix(uint64_t(cell)^mix(g.region)^mix(g.permanent.epoch));
 constexpr uint8_t water[12]={C_B3,C_AD,C_B2,C_P0,C_B4,C_H0,C_GD,C_G0,C_P1,C_H1,C_K1,C_H0};
 constexpr uint8_t rocks[12]={C_TL,C_TL,C_H2,C_P1,C_D1,C_OD,C_G0,C_G1,C_H2,C_H2,C_H1,C_GD};
 constexpr uint8_t lights[12]={C_C1,C_AL,C_C1,C_P3,C_WH,C_OR,C_CR,C_LT,C_P2,C_C2,C_B3,C_C2};
 const auto biome=localBiome(g.map,cell);const auto seaTide=tide(g.permanent);
 bool rock=g.map.solid[cell];bool ledge=rock&&cy>0&&!g.map.solid[cell-W];
 for(int y=0;y<16;y++)for(int x=0;x<16;x++){
  uint8_t c;
  if(rock){
   c=rocks[biome];
   if((x+3*(y/6)+(seed&7))%11==0||((y+int(seed%5))%7==0&&x%11<7))c=C_K1;
   else if(((x/3+y/4+seed)&3)==0)c=C_H3;
   if(ledge&&y<2)c=lights[biome];
   // Layered edges and inset shadow give the tiny terrain more visual depth.
   if(ledge&&y==2)c=C_H2;
   if(cy+1<H&&!g.map.solid[cell+W]&&y>=14)c=y==15?C_K1:C_H2;
   if(cx>0&&!g.map.solid[cell-1]&&x==0)c=C_H3;
   if(cx+1<W&&!g.map.solid[cell+1]&&x==15)c=C_K1;
   if((biome==2||biome>=8)&&y==10&&x>=4&&x<=11)c=lights[biome];
   if(biome==4&&x==y)c=C_WH;
   if(biome==5&&y>=11&&x%5==0)c=C_OR;
  }else{
   c=biome==0?(cy<3?C_B4:cy<6?C_B3:C_B2):biome==1?(cy<5?C_AD:C_B2):biome==2?(cy<4?C_B2:C_H1):water[biome];
   if(biome>=3&&((x+int(seed%7))%13==0&&y%6==0))c=lights[biome];
   if(biome==0&&cy<5&&(cx*16+x-(cy*16+y)/3+256)%43<3)c=cy<3?C_C1:C_B4;
   if(biome==2&&((cx*16+x)%53<2||(cy*16+y)%47==0))c=C_B3;
   // Decorative structures in world coordinates. Collision and hazard costs stay unchanged.
   int wx=cx*16+x,wy=cy*16+y;
   if(biome==2||biome==9||biome==11){
    int dx=wx%112-56,dy=wy-72,d=dx*dx+dy*dy;
    if(d>=1250&&d<=1530)c=C_H2;
    if(d>=1370&&d<=1410)c=lights[biome];
    if(wx%56<3&&wy%32<24)c=C_H1;
    if((wx+8)%56<2&&wy%32<4)c=C_C1;
   }else if(biome==4||biome==3){
    int q=wx%43-21;if(wy>86&&abs(q)<(wy-86)/4)c=biome==4?C_B3:C_P1;
    if(wy>86&&q==0)c=lights[biome];
   }else if(biome==6){int dx=wx%96-48,dy=wy-76,d=dx*dx+dy*dy;if(d>1600&&d<1820&&wy<100)c=C_GD;}
   else if(biome==8&&((wx+wy/2)%51)<2&&wy%18<12)c=C_P2;
   c=habitatDetail(biome,wx,wy,c);
   if(y==13&&x==int(seed%12))c=C_GY;
   if(cy+1<H&&g.map.solid[cell+W]&&cx>0&&cx<W-1){
    int stem=4+int(seed%7);
    if(y>6&&((x==stem+(y%4==0))||(y>10&&x==stem+2)))c=lights[biome];
    if(biome==0){
     int base=4+int(seed%6),height=4+int(seed%5);
     if(y>=15-height&&((x==base)||(y>=12&&x==base-2)||(y>=10&&y<=13&&x==base+2)))c=C_PK;
     if(y==15-height&&x==base)c=C_CR;
     if(y==12&&x==base-2)c=C_CR;
    }
   }
  }
  // Haze reduces background contrast, never the foreground fish or controls.
  if(!rock&&seaTide==Tide::Haze&&((x+y+int(seed%4))%7==0))c=C_H2;
  t[y*16+x]=c;
 }
 if(!rock){
  if(tideDrag(g.map,cell,seaTide)>0){for(int x=0;x<16;x+=7){t[2*16+x]=C_C1;t[3*16+x+1]=C_C1;t[4*16+x]=C_C1;}}
  if(hazard(g.map,cell)>0){for(int x=0;x<16;x+=4){t[15*16+x]=C_WA;t[14*16+x+1]=C_G1;}}
  for(int i=0;i<FishCount;i++)if(g.present(i)&&g.map.fish[i].cell==cell){
   stamp(t,a,speciesSprite(g.map.fish[i].speciesId));}
  if(cell==EXIT||(cell==ENTRY&&g.region>g.anchor)){
   for(int y=4;y<12;y++){int x=cell==EXIT?8+std::min(y-4,11-y):7-std::min(y-4,11-y);t[y*16+x]=C_C2;t[y*16+x+(cell==EXIT?-1:1)]=C_C1;}
  }
  if(hasBeacon(g.region)&&cell==BeaconCell){
   for(int y=5;y<14;y++)for(int x=5;x<11;x++)if(y>=11||x==7||x==8)t[y*16+x]=C_G1;
   for(int y=1;y<7;y++)for(int x=4;x<12;x++)if((x-8)*(x-8)+(y-4)*(y-4)<=10)t[y*16+x]=g.region<=g.anchor?C_C2:C_P2;
   t[4*16+8]=C_WH;
   if(g.canRefill()){t[11*16+3]=C_C1;t[10*16+3]=C_WH;t[8*16+4]=C_C1;}
  }
  if(cell==g.map.facilityCell){
   // Distinct salvage chest / archive terminal silhouette; dark once recovered.
   bool active=g.facilityAvailable();uint8_t glow=active?C_C2:C_H2;
   if(g.map.facility==Facility::Salvage){
    for(int y=6;y<13;y++)for(int x=2;x<14;x++)t[y*16+x]=(y==6||y==12||x==2||x==13)?C_G1:C_H1;
    for(int x=4;x<12;x++)t[8*16+x]=glow;t[10*16+8]=C_LT;
   }else{
    for(int y=3;y<14;y++)for(int x=4;x<12;x++)t[y*16+x]=(x==4||x==11||y==13)?C_G1:C_H0;
    for(int y=5;y<10;y++)for(int x=6;x<10;x++)t[y*16+x]=glow;
    t[11*16+7]=C_WH;
   }
  }
  if(cell==RecordCell&&g.recordAvailable()){
   // Brass terminal with luminous diamond and two data contacts.
   for(int y=4;y<14;y++)for(int x=3;x<13;x++)if(y>=12||x==3||x==12)t[y*16+x]=C_G1;
   for(int y=3;y<=11;y++)for(int x=4;x<=12;x++)if(abs(x-8)+abs(y-7)<=4)t[y*16+x]=C_P3;
   for(int y=5;y<=9;y++)for(int x=6;x<=10;x++)if(abs(x-8)+abs(y-7)<=2)t[y*16+x]=C_C2;
   t[7*16+8]=C_WH;t[13*16+5]=C_C1;t[13*16+10]=C_C1;
  }
  if(cell==g.target||cell==g.bubble||cell==g.riskyFish){
   for(int y=0;y<16;y++)for(int x=0;x<16;x++){int d=(x-8)*(x-8)+(y-8)*(y-8);if(d>=43&&d<=58&&((x+y)%3||cell==g.bubble))t[y*16+x]=cell==g.riskyFish?C_WA:C_WH;}
  }
  if(g.selectedFish>=0&&g.present(g.selectedFish)&&g.map.fish[g.selectedFish].cell==cell){
   int radius=3+g.chargeLevel;int need=g.fishSize(g.selectedFish)+3;
   for(int y=0;y<16;y++)for(int x=0;x<16;x++){int d=(x-8)*(x-8)+(y-8)*(y-8);
    if(d>=need*need-need&&d<=need*need+need&&((x+y)%2==0))t[y*16+x]=C_G1;
    if(d>=radius*radius-radius&&d<=radius*radius+radius)t[y*16+x]=g.chargeLevel>=need-3?C_C2:C_WH;
   }
  }
  if(cell==g.pos){
   unsigned off=frame%2?ART_DIVER_SWIM:ART_DIVER;
   for(int y=0;y<16;y++)for(int x=0;x<16;x++){auto pixel=a[off+y*16+(left?15-x:x)];if(pixel!=255)t[y*16+x]=pixel;}
   if(frame%4==1)t[2*16+(left?13:2)]=C_C1;
   if(frame%4==2)t[1*16+(left?12:3)]=C_WH;
  }
 }
 return t;
}
}
