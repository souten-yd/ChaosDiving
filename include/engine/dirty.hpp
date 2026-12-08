#pragma once
// 差分の転送矩形。前フレームの写しと比べ、変わったタイル（既定 32×16）だけを少数の矩形にまとめる。
// 矩形 1 つの転送には固定の準備コストがあるので、「合わせた外接矩形が、別々より少し大きい程度」なら 1 つにまとめる。
#include <cstring>
#include "gfx.hpp"
namespace engine {
struct DiffOptions{
 int tileW=32,tileH=16;
 int setupPixels=1500;   // 矩形 1 つの準備を画素数に換算した値（実機の測定で決める。docs/ENGINE_V2.md）
 int fullPercent=80;     // 変わったタイルがこの % を超えたら全面を送る（-1 を返す）
 int maxRects=16;
};
struct DiffStats{int dirtyTiles=0,totalTiles=0,rects=0;};
// 戻り値: >=0 = out の矩形数（0 は変化なし） / -1 = 全面を送るほうが速い
// cur/prev は同じ寸法の RGB565（ストライドは画素単位。比較はバイト列そのまま）
inline int diffRects(const uint16_t*cur,const uint16_t*prev,int w,int h,int stride,Rect*out,const DiffOptions&o={},DiffStats*stats=nullptr){
 int tx=(w+o.tileW-1)/o.tileW,ty=(h+o.tileH-1)/o.tileH;int dirty=0;
 constexpr int kMaxBands=64;if(ty>kMaxBands)return -1;
 int first[kMaxBands],last[kMaxBands];
 for(int by=0;by<ty;by++){
  first[by]=last[by]=-1;int y0=by*o.tileH,y1=std::min(h,y0+o.tileH);
  for(int bx=0;bx<tx;bx++){
   int x0=bx*o.tileW,cw=std::min(o.tileW,w-x0);bool diff=false;
   for(int y=y0;y<y1&&!diff;y++)diff=std::memcmp(cur+size_t(y)*stride+x0,prev+size_t(y)*stride+x0,size_t(cw)*2)!=0;
   if(diff){if(first[by]<0)first[by]=bx;last[by]=bx;++dirty;}
  }
 }
 if(stats){stats->dirtyTiles=dirty;stats->totalTiles=tx*ty;}
 if(!dirty){if(stats)stats->rects=0;return 0;}
 if(dirty*100>tx*ty*o.fullPercent)return -1;
 Rect r[kMaxBands];int n=0;
 for(int by=0;by<ty;){
  if(first[by]<0){by++;continue;}
  int b1=by;while(b1+1<ty&&first[b1+1]==first[by]&&last[b1+1]==last[by])b1++;
  int x0=first[by]*o.tileW,x1=std::min(w,(last[by]+1)*o.tileW),y0=by*o.tileH,y1=std::min(h,(b1+1)*o.tileH);
  r[n++]={x0,y0,x1-x0,y1-y0};by=b1+1;
 }
 // 費用で貪欲に併合
 for(bool again=true;again&&n>1;){
  again=false;
  for(int i=0;i<n&&!again;i++)for(int j=i+1;j<n&&!again;j++){
   Rect u=Rect::unite(r[i],r[j]);
   if(u.area()<=r[i].area()+r[j].area()+o.setupPixels){r[i]=u;r[j]=r[n-1];--n;again=true;}
  }
 }
 if(n>o.maxRects)return -1;
 for(int i=0;i<n;i++)out[i]=r[i];
 if(stats)stats->rects=n;return n;
}
}
