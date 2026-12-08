#pragma once
// 背景の層（視差スクロール・タイル）。カメラの世界座標から、層ごとの速さ（q8.8: 256=等倍）で画面へ。
#include "gfx.hpp"
namespace engine {
inline int floorDivi(int a,int b){int q=a/b;return (a%b!=0&&((a<0)!=(b<0)))?q-1:q;}
inline int posMod(int a,int b){int m=a%b;return m<0?m+b:m;}
// タイル層の i 番のタイル（地形など、描く場所を呼び出し側が決めるとき）
inline Src tileSrc(const LayerView&L,unsigned i){Src s;s.stride=L.w;s.key=L.key;s.opaque=L.mode==ModeOpaque;s.px=L.px+size_t(i)*L.w*L.h*2;s.alpha=L.alpha?L.alpha+size_t(i)*L.w*L.h/2:nullptr;return s;}
// 層 1 枚を面全体へ。camX/camY は世界座標（px・小数 OK）。画像は wrap の指定に従い繰り返す。
inline void drawLayer(Surface&dst,const LayerView&L,float camX,float camY,Rect clip={0,0,1<<20,1<<20}){
 Rect area=Rect::intersect(dst.bounds(),clip);if(area.empty())return;
 int offX=int(camX*L.parX/256.f),offY=int(camY*L.parY/256.f)-L.offY;
 Src s;s.px=L.px;s.alpha=L.alpha;s.key=L.key;s.opaque=L.mode==ModeOpaque;
 if(!L.tiles){
  s.stride=L.w;
  int yEnd=area.y+area.h,xEnd=area.x+area.w;
  for(int y=area.y;y<yEnd;){
   int iy=y+offY;
   if(L.wrapY())iy=posMod(iy,L.h);
   else if(iy<0){y+=-iy;continue;}
   else if(iy>=L.h)break;
   int rows=std::min(L.h-iy,yEnd-y);
   int x=area.x,ix=x+offX;
   if(L.wrapX())ix=posMod(ix,L.w);
   else if(ix<0){x+=-ix;ix=0;}
   while(x<xEnd){
    if(ix>=L.w){if(!L.wrapX())break;ix=0;}
    int w=std::min(L.w-ix,xEnd-x);
    blitRegion(dst,s,ix,iy,w,rows,x,y);
    x+=w;ix+=w;
   }
   y+=rows;
  }
  return;
 }
 // タイル: 1 枚ずつ。tile i の画素は px+i*w*h*2、alpha は i*w*h ニブル目から
 s.stride=L.w;int tw=L.w,th=L.h;
 int c0=floorDivi(area.x+offX,tw),c1=floorDivi(area.x+area.w-1+offX,tw);
 int r0=floorDivi(area.y+offY,th),r1=floorDivi(area.y+area.h-1+offY,th);
 for(int r=r0;r<=r1;r++)for(int c=c0;c<=c1;c++){
  int cc=L.wrapX()?posMod(c,L.cols):c,rr=L.wrapY()?posMod(r,L.rows):r;
  uint16_t t=L.tileAt(cc,rr);if(t==0xFFFF)continue;
  Src ts=s;ts.px=L.px+size_t(t)*tw*th*2;ts.alpha=L.alpha?L.alpha+size_t(t)*tw*th/2:nullptr; // tw*th が偶数であること（ツールが保証）
  int dx=c*tw-offX,dy=r*th-offY;
  Rect t0=Rect::intersect({dx,dy,tw,th},area);if(t0.empty())continue;
  blitRegion(dst,ts,t0.x-dx,t0.y-dy,t0.w,t0.h,t0.x,t0.y);
 }
}
}
