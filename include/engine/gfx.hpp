#pragma once
// 軟件描画の基礎。Surface は RGB565 の面。M5GFX の canvas（16bit）は 2 バイトを入れ替えて持つので swapped=true で使う。
// 型は template<bool Swap> に分けてあり、画素ごとの分岐はない。host 試験は swapped=false/true の両方で同じ結果を確かめる。
#include <algorithm>
#include <cstdint>
#include <cstring>
#include "format.hpp"
namespace engine {
struct Rect{
 int x=0,y=0,w=0,h=0;
 bool empty()const{return w<=0||h<=0;}
 int area()const{return empty()?0:w*h;}
 bool operator==(const Rect&o)const{return x==o.x&&y==o.y&&w==o.w&&h==o.h;}
 static Rect unite(const Rect&a,const Rect&b){if(a.empty())return b;if(b.empty())return a;int x0=std::min(a.x,b.x),y0=std::min(a.y,b.y),x1=std::max(a.x+a.w,b.x+b.w),y1=std::max(a.y+a.h,b.y+b.h);return {x0,y0,x1-x0,y1-y0};}
 static Rect intersect(const Rect&a,const Rect&b){int x0=std::max(a.x,b.x),y0=std::max(a.y,b.y),x1=std::min(a.x+a.w,b.x+b.w),y1=std::min(a.y+a.h,b.y+b.h);return x1>x0&&y1>y0?Rect{x0,y0,x1-x0,y1-y0}:Rect{};}
};
inline uint16_t rgb565(uint8_t r,uint8_t g,uint8_t b){return uint16_t(((r>>3)<<11)|((g>>2)<<5)|(b>>3));}
inline uint16_t swap16(uint16_t v){return uint16_t((v<<8)|(v>>8));}
// a は 0..16（16 で src のみ）。5-6-5 のまま 4bit 重みで混ぜる（予備の乗算 3 回）
inline uint16_t blend565(uint16_t src,uint16_t dst,unsigned a){
 if(a>=16)return src;if(a==0)return dst;
 uint32_t s=(src|(uint32_t(src)<<16))&0x07E0F81Fu,d=(dst|(uint32_t(dst)<<16))&0x07E0F81Fu;
 uint32_t r=((s*a+d*(16-a))>>4)&0x07E0F81Fu;return uint16_t(r|(r>>16));
}
inline uint16_t add565(uint16_t src,uint16_t dst,unsigned a){ // 加算合成（光の粒）。a は 0..16
 unsigned r=(dst>>11)+(((src>>11)*a)>>4),g=((dst>>5)&63)+((((src>>5)&63)*a)>>4),b=(dst&31)+(((src&31)*a)>>4);
 return uint16_t((std::min(r,31u)<<11)|(std::min(g,63u)<<5)|std::min(b,31u));
}
struct Surface{
 uint16_t* px=nullptr;int w=0,h=0,stride=0;bool swapped=false;
 Surface()=default;
 Surface(uint16_t*p,int w_,int h_,bool sw=false,int stride_=0):px(p),w(w_),h(h_),stride(stride_?stride_:w_),swapped(sw){}
 uint16_t* row(int y){return px+size_t(y)*stride;}
 const uint16_t* row(int y)const{return px+size_t(y)*stride;}
 uint16_t get(int x,int y)const{uint16_t v=row(y)[x];return swapped?swap16(v):v;}
 void put(int x,int y,uint16_t c){if(x>=0&&y>=0&&x<w&&y<h)row(y)[x]=swapped?swap16(c):c;}
 Rect bounds()const{return {0,0,w,h};}
};
inline void fillRect(Surface&s,Rect r,uint16_t c){
 r=Rect::intersect(r,s.bounds());if(r.empty())return;uint16_t v=s.swapped?swap16(c):c;
 for(int y=r.y;y<r.y+r.h;y++){uint16_t*p=s.row(y)+r.x;for(int x=0;x<r.w;x++)p[x]=v;}
}
inline uint8_t lerp8(int a,int b,int i,int n){return uint8_t(a+(b-a)*i/(n?n:1));}
// 縦のグラデーション（上 c0 → 下 c1）
inline void vGradient(Surface&s,Rect r,uint16_t c0,uint16_t c1){
 r=Rect::intersect(r,s.bounds());if(r.empty())return;
 int r0=c0>>11,g0=(c0>>5)&63,b0=c0&31,r1=c1>>11,g1=(c1>>5)&63,b1=c1&31;
 for(int y=0;y<r.h;y++){uint16_t c=uint16_t((lerp8(r0,r1,y,r.h-1)<<11)|(lerp8(g0,g1,y,r.h-1)<<5)|lerp8(b0,b1,y,r.h-1));fillRect(s,{r.x,r.y+y,r.w,1},c);}
}
// 元画像の一部（sx,sy,w,h）を (dx,dy) へ。key/alpha/不透明。flip は横反転。ga は全体の不透明度 0..16。
struct Src{
 const uint8_t* px=nullptr;const uint8_t* alpha=nullptr;int stride=0;uint16_t key=kDefaultKey;bool opaque=false;
};
namespace detail {
template<bool Sw> inline uint16_t fromHw(uint16_t v){return Sw?swap16(v):v;}
template<bool Sw> void blitT(Surface&dst,const Src&src,int sx,int sy,int w,int h,int dx,int dy,bool flip,unsigned ga,bool additive){
 // クリップ
 int cx0=std::max(0,-dx),cy0=std::max(0,-dy),cx1=std::min(w,dst.w-dx),cy1=std::min(h,dst.h-dy);
 if(cx0>=cx1||cy0>=cy1)return;
 for(int y=cy0;y<cy1;y++){
  uint16_t*d=dst.row(dy+y)+dx;const uint8_t*sp=src.px+(size_t(sy+y)*src.stride)*2;
  size_t nib0=size_t(sy+y)*src.stride;
  if(src.opaque&&!src.alpha&&ga>=16&&!flip&&!additive){
   if(!Sw){std::memcpy(d+cx0,sp+size_t(sx+cx0)*2,size_t(cx1-cx0)*2);}
   else{   // 軽量化（2026-12-12）: 2 画素ずつ 32 ビットで読んで上下のバイトを入れ替える（1 バイトずつ読むと CoreS3 の海の背景 1 枚で約 9ms）
    uint16_t*o=d+cx0;const uint8_t*qb=sp+size_t(sx+cx0)*2;int n=cx1-cx0;
    if(!(uintptr_t(qb)&1)&&((uintptr_t(o)^uintptr_t(qb))&2)==0){
     const uint16_t*q=reinterpret_cast<const uint16_t*>(qb);
     if(uintptr_t(o)&2){*o++=__builtin_bswap16(*q++);--n;}
     uint32_t*o32=reinterpret_cast<uint32_t*>(o);const uint32_t*q32=reinterpret_cast<const uint32_t*>(q);const int m=n>>1;
     for(int i=0;i<m;i++){const uint32_t w2=q32[i];o32[i]=((w2&0x00FF00FFu)<<8)|((w2>>8)&0x00FF00FFu);}
     if(n&1)o[n-1]=__builtin_bswap16(q[n-1]);
    }else if(!(uintptr_t(qb)&1)&&!(uintptr_t(o)&3)&&n>=2){   // 写し先が 4 の倍数・元が 2 ずれ（背景を奇数 px ずらしたとき）: 揃った 32 ビットを 2 つ読んで組む
     const uint32_t*q32=reinterpret_cast<const uint32_t*>(qb-2);uint32_t*o32=reinterpret_cast<uint32_t*>(o);const int m=n>>1;uint32_t prev=q32[0];
     for(int i=0;i<m;i++){const uint32_t nx=q32[i+1];const uint32_t w2=(prev>>16)|(nx<<16);o32[i]=((w2&0x00FF00FFu)<<8)|((w2>>8)&0x00FF00FFu);prev=nx;}
     if(n&1){const uint16_t*q=reinterpret_cast<const uint16_t*>(qb);o[n-1]=__builtin_bswap16(q[n-1]);}
    }else for(int x=cx0;x<cx1;x++){const uint8_t*q=sp+size_t(sx+x)*2;d[x]=swap16(uint16_t(q[0]|(q[1]<<8)));}
   }
   continue;
  }
  for(int x=cx0;x<cx1;x++){
   int sxx=flip?w-1-x:x;const uint8_t*q=sp+size_t(sx+sxx)*2;uint16_t c=uint16_t(q[0]|(q[1]<<8));unsigned a=16;
   if(src.alpha){size_t k=nib0+sx+sxx;unsigned v=src.alpha[k>>1];v=(k&1)?(v&15):(v>>4);a=v+(v>>3);if(!a)continue;} // 0..15 → 0..16
   else if(!src.opaque&&c==src.key)continue;
   if(ga<16)a=a*ga>>4;
   if(additive){uint16_t o=fromHw<Sw>(d[x]);d[x]=fromHw<Sw>(add565(c,o,a));}
   else if(a>=16)d[x]=fromHw<Sw>(c);
   else if(a){uint16_t o=fromHw<Sw>(d[x]);d[x]=fromHw<Sw>(blend565(c,o,a));}
  }
 }
}
}
inline void blitRegion(Surface&dst,const Src&src,int sx,int sy,int w,int h,int dx,int dy,bool flip=false,unsigned ga=16,bool additive=false){
 if(!dst.px||!src.px||w<=0||h<=0)return;
 if(dst.swapped)detail::blitT<true>(dst,src,sx,sy,w,h,dx,dy,flip,ga,additive);
 else detail::blitT<false>(dst,src,sx,sy,w,h,dx,dy,flip,ga,additive);
}
// スプライトの 1 コマを原点（ox,oy）が (x,y) に来るように描く
inline void blitFrame(Surface&dst,const Frame&f,uint16_t key,int x,int y,bool flip=false,unsigned ga=16,bool additive=false){
 Src s;s.px=f.px;s.alpha=f.alpha;s.stride=f.w;s.key=key;
 int ox=flip?f.w-1-f.ox:f.ox;
 blitRegion(dst,s,0,0,f.w,f.h,x-ox,y-f.oy,flip,ga,additive);
}
}
