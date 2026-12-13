// 新しい潜水（include/chaos/dive3.hpp）の絵。試作 design/docs/redesign/v3/proto/index.html の draw() の移植。
// Arduino・M5 に依存せず、firmware（dive_v3.h）と host の PNG 書き出し（test/render_dive.cpp）で同じコードが動く。
// 画面は 320x240（CoreS3）。世界は潜水士を中央に固定して動く。半透明の重ねは 0..16 の重み（blend565）で行う。
// 素材が取れないときは手続きの形（岩の面・矩形）で動く（落ちない）。
#pragma once
#include <cmath>
#include <cstdio>
#include <cstring>
#include "chaos/dive3.hpp"
#include "chaos/darkness.hpp"
#include "engine/gfx.hpp"
#include "engine/layers.hpp"
#include "engine/store.hpp"
#include "engine/font5x7.hpp"
namespace v3 {
using namespace engine;
using dive3::Game;using dive3::State;using dive3::FS;using dive3::PK;using dive3::Kind;
// 他の名前空間（chaos）の名前と衝突しないよう、使う名前を 1 つずつ引く（using namespace は使わない）
using dive3::Fish;using dive3::Diver;using dive3::Pop;using dive3::Shot;using dive3::Aim;using dive3::AimMode;using dive3::PtrKind;using dive3::Result;using dive3::Spec;using dive3::Pt;
using dive3::SP;using dive3::T;using dive3::exitP;using dive3::ZONES;using dive3::WW;using dive3::WH;using dive3::COLS;using dive3::ROWS;using dive3::solid;using dive3::clampf;using dive3::hyp;
using dive3::BTN_X;using dive3::BTN_Y;using dive3::BTN_W;using dive3::BTN_H;using dive3::Aji;using dive3::Ika;using dive3::Tako;using dive3::Star;using dive3::L_NONE;
constexpr int SW=dive3::SW,SH=dive3::SH,TILE=dive3::TILE;
// ---- 色（ART.md のパレット）
struct Col{uint16_t w,g,s,r,i,c,t,b,k;};
inline const Col& col(){static const Col c{rgb565(0xEA,0xF8,0xF4),rgb565(0xFF,0xD1,0x81),rgb565(0x81,0xF5,0xDB),rgb565(0xFF,0x68,0x5C),rgb565(0x0B,0x17,0x32),rgb565(0xE9,0xD5,0xAA),rgb565(0x38,0xC9,0xCB),rgb565(0xCB,0xA6,0x6F),rgb565(0xF1,0x8C,0x7D)};return c;}
inline uint16_t colOf(char c){const Col&k=col();switch(c){case 'g':return k.g;case 's':return k.s;case 'r':return k.r;case 'i':return k.i;case 'c':return k.c;case 't':return k.t;case 'b':return k.b;case 'k':return k.k;default:return k.w;}}
inline unsigned A16(float a){return unsigned(a*16.f+.5f);}
// ---- ドットの図形（半透明 a は 0..16）
inline void px(Surface&s,int x,int y,uint16_t c,unsigned a=16){
 if(unsigned(x)>=unsigned(s.w)||unsigned(y-s.y0)>=unsigned(s.y1-s.y0))return;
 if(s.dry&&s.mark){if(a)s.put(x,y,c);return;}   // 印だけ付ける空描き（丸い画面の HUD の升）: 読んで混ぜない（put は印を付けて戻る）
 if(a>=16)s.put(x,y,c);else if(a)s.put(x,y,blend565(c,s.get(x,y),a));
}
inline void rect(Surface&s,int x,int y,int w,int h,uint16_t c,unsigned a=16){
 if(a>=16){fillRect(s,{x,y,w,h},c);return;}
 if(!a)return;Rect r=Rect::intersect({x,y,w,h},s.bounds());if(r.empty())return;if(s.mark){s.markRect(r.x,r.y,r.w,r.h);if(s.dry)return;}   // 行ごとに直接混ぜる（px を 1 画素ずつ呼ぶと HUD だけで 1 コマ 5ms・2026-12-12 実測）。計算は px と同じ blend565
 for(int j=r.y;j<r.y+r.h;j++){int xa=r.x,xb=r.x+r.w;if(!s.spanClip(j,0,xa,xb))continue;if(s.sub){uint16_t*q=s.rowS(j);if(!q)continue;for(int x=s.firstX(xa);x<xb;x+=2){uint16_t&o=q[s.ix(x)];o=s.swapped?swap16(blend565(c,swap16(o),a)):blend565(c,o,a);}continue;}   // 1 画素おきの面は偶数の画素を直に混ぜる
  uint16_t*p=s.row(j)+xa;const int nw=xb-xa;
  if(s.swapped)for(int i=0;i<nw;i++)p[i]=swap16(blend565(c,swap16(p[i]),a));else for(int i=0;i<nw;i++)p[i]=blend565(c,p[i],a);}
}
inline void disc(Surface&s,int cx,int cy,int r,uint16_t c,unsigned a=16,bool add=false){
 for(int y=std::max(-r,s.y0-cy);y<=std::min(r,s.y1-1-cy);y++){int w=int(std::floor(std::sqrt(float(r*r-y*y))));   // 帯の外の行は計算しない
  if(a>=16&&!add){fillRect(s,{cx-w,cy+y,w*2+1,1},c);continue;}
  int yy=cy+y;
  if(s.dry&&s.mark){s.markRect(cx-w,yy,w*2+1,1);continue;}   // 印だけ付ける空描き: 行ごとに印を付けて、読んで混ぜない
  for(int x=cx-w;x<=cx+w;x++){if(unsigned(x)>=unsigned(s.w))continue;uint16_t o=s.get(x,yy);s.put(x,yy,add?add565(c,o,a):blend565(c,o,a));}}
}
inline void glow(Surface&s,int cx,int cy,int r,uint16_t c,float a){unsigned a16=std::max(1u,A16(a));for(int i=4;i>=1;i--)disc(s,cx,cy,int(std::lround(r*i/4.f)),c,a16,true);}
inline void diamond(Surface&s,int cx,int cy,int r,uint16_t c){for(int y=std::max(-r,s.y0-cy);y<=std::min(r,s.y1-1-cy);y++){int w=int(std::lround((r-std::abs(y))*.7f));fillRect(s,{cx-w,cy+y,w*2+1,1},c);}}
// 中点の円（1px・破線可）。dash=0 で実線。ph は破線の位相
inline void circ(Surface&s,int cx,int cy,int r,uint16_t c,float dash=0,float ph=0,unsigned a=16){
 if(r<1){px(s,cx,cy,c,a);return;}
 int x=r,y=0,e=1-r;
 // 破線: JS と同じく (atan2*r+ph)/dash を整数へ（0 へ丸め）して &1
 auto pt2=[&](int X,int Y){if(!dash){px(s,X,Y,c,a);return;}int v=int((std::atan2(float(Y-cy),float(X-cx))*r+ph)/dash);if((v&1)==0)px(s,X,Y,c,a);};
 while(x>=y){pt2(cx+x,cy+y);pt2(cx-x,cy+y);pt2(cx+x,cy-y);pt2(cx-x,cy-y);pt2(cx+y,cy+x);pt2(cx-y,cy+x);pt2(cx+y,cy-x);pt2(cx-y,cy-x);y++;if(e<0)e+=2*y+1;else{x--;e+=2*(y-x)+1;}}
}
inline void panel(Surface&s,int x,int y,int w,int h,uint16_t border,float a=.88f){
 rect(s,x,y,w,h,col().i,A16(a));rect(s,x,y,w,1,border);rect(s,x,y+h-1,w,1,border);rect(s,x,y,1,h,border);rect(s,x+w-1,y,1,h,border);
}
// ---- 素材の参照
struct Ref{const SpriteSet*set=nullptr;int id=-1;bool ok()const{return set&&id>=0;}};
inline Ref findIn(const SpriteSet*s,const char*n){Ref r;if(s){int i=s->find(n);if(i>=0){r.set=s;r.id=i;}}return r;}
inline bool frameOf(const Ref&r,unsigned index,Frame&f){SpriteInfo si;if(!r.ok()||!r.set->sprite(unsigned(r.id),si)||!si.count)return false;return r.set->frame(si.first+index%si.count,f);}
inline unsigned countOf(const Ref&r){SpriteInfo si;return r.ok()&&r.set->sprite(unsigned(r.id),si)?si.count:0;}
// 回転・拡縮つきの 1 コマ（最近傍）。画素の置き方は blitFrame と同じ向き（x,y が原点）
// ---- 色替え（バイオームの地形・魚の色違い）。画素ごとに 3 回の表引き（biomes.hpp の Tint）。素材は変えず、描くときだけ変える
// 軽量化（2026-12-12）: 3 つの表を「元の色の成分ごと」に並べ替えて内蔵 RAM の小さな表（192B）にし、画素ごとの並べ替えと表引きを 3 回の足し合わせにする。
// 不透明で全体の濃さが 16 のときは、画素ごとの分岐をやめた速い道を通る
struct TintFast{uint16_t p[3][32];
 void from(const dive3::Tint&t){for(int k=0;k<3;k++)for(int v=0;v<32;v++)p[k][v]=0;for(int k=0;k<3;k++)for(int v=0;v<32;v++)p[t.sw[k]][v]|=t.lut[k][v];}
 uint16_t operator()(uint16_t c)const{return uint16_t(p[0][c>>11]|p[1][(c>>6)&31]|p[2][c&31]);}
};
// パレットの元（8bit の番号）の色替え。lut[番号] = 色替え後・出力の面のバイト順。表は呼び出しごとに 1 回（lc があれば同じ pal・tn の間は使い回す）
template<bool Sw> const uint16_t* palLutTint(const Src&src,const dive3::Tint&tn0,PalLut*lc,PalLut&tmp){
 PalLut*p=lc?lc:&tmp;
 if(p->pal!=src.pal||p->tint!=&tn0||p->sw!=Sw){
  TintFast tn;tn.from(tn0);
  for(int i=0;i<256;i++)p->v[i]=detail::fromHw<Sw>(tn(rd16(src.pal+i*2)));
  p->pal=src.pal;p->tint=&tn0;p->sw=Sw;
 }
 return p->v;
}
// 色替えの写しの行（2026-12-13）: Sub は 1 画素おきの面へ偶数の画素を直に書く（行の作業場の写し込み・書き戻しをしない＝PSRAM の行き来が半分）。d[x] は写し先の x（dx からの位置）
template<bool Sub> struct DRow{uint16_t*p=nullptr;uint16_t&operator[](int x)const{return p[x];}};
template<> struct DRow<true>{uint16_t*p=nullptr;int o=0;uint16_t&operator[](int x)const{return p[(x+o)>>1];}};
template<bool Sub> inline bool dRowAt(Surface&dst,int y,int dx,DRow<Sub>&d){
 if constexpr(Sub){d.p=dst.rowS(y);d.o=dx+dst.subOx;return d.p!=nullptr;}else{d.p=dst.row(y)+dx;return true;}
}
template<bool Sw,bool Sub=false> void blitTintPalT(Surface&dst,const Src&src,int sx,int sy,int w,int h,int dx,int dy,bool flip,unsigned ga,const dive3::Tint&tn0,PalLut*lc){
 int cx0=std::max(0,-dx),cy0=std::max(0,dst.y0-dy),cx1=std::min(w,dst.w-dx),cy1=std::min(h,dst.y1-dy);
 if(cx0>=cx1||cy0>=cy1)return;
 PalLut tmp;const uint16_t*lut=palLutTint<Sw>(src,tn0,lc,tmp);
 {const int kx0=cx0,kx1=cx1;for(int y=cy0;y<cy1;y++){int cx0=kx0,cx1=kx1;if(!dst.spanClip(dy+y,dx,cx0,cx1))continue;
  DRow<Sub> d;if(!dRowAt<Sub>(dst,dy+y,dx,d))continue;const int ST_=dst.stepX(),X0_=dst.firstX(dx+cx0)-dx;const uint8_t*sp=src.px+size_t(sy+y)*src.stride;
  if(!flip&&ga>=16&&src.opaque){const uint8_t*q=sp+sx;for(int x=X0_;x<cx1;x+=ST_)d[x]=lut[q[x]];continue;}
  for(int x=X0_;x<cx1;x+=ST_){
   const int sxx=flip?w-1-x:x;const unsigned i=sp[sx+sxx];
   if(!src.opaque&&i==src.keyIdx)continue;
   unsigned a=16;if(ga<16)a=a*ga>>4;
   if(a>=16)d[x]=lut[i];
   else if(a){const uint16_t o=detail::fromHw<Sw>(d[x]);d[x]=detail::fromHw<Sw>(blend565(detail::fromHw<Sw>(lut[i]),o,a));}
  }
 }}
}
template<bool Sw,bool Sub=false> void blitTintT(Surface&dst,const Src&src,int sx,int sy,int w,int h,int dx,int dy,bool flip,unsigned ga,const dive3::Tint&tn0){
 int cx0=std::max(0,-dx),cy0=std::max(0,dst.y0-dy),cx1=std::min(w,dst.w-dx),cy1=std::min(h,dst.y1-dy);
 if(cx0>=cx1||cy0>=cy1)return;
 TintFast tn;tn.from(tn0);   // タイル 1 枚ごとに組む（192 回の手間。表は小さいので内蔵 RAM のスタックに置ける）
 if(!flip&&ga>=16&&!src.alpha&&src.opaque){
  {const int kx0=cx0,kx1=cx1;for(int y=cy0;y<cy1;y++){int cx0=kx0,cx1=kx1;if(!dst.spanClip(dy+y,dx,cx0,cx1))continue;DRow<Sub> d;if(!dRowAt<Sub>(dst,dy+y,dx,d))continue;const int ST_=dst.stepX(),X0_=dst.firstX(dx+cx0)-dx;const uint16_t*q=reinterpret_cast<const uint16_t*>(src.px+(size_t(sy+y)*src.stride+sx)*2);
   if(uintptr_t(q)&1){for(int x=X0_;x<cx1;x+=ST_){const uint8_t*b=reinterpret_cast<const uint8_t*>(q+x);d[x]=detail::fromHw<Sw>(tn(uint16_t(b[0]|(b[1]<<8))));}continue;}
   for(int x=X0_;x<cx1;x+=ST_)d[x]=detail::fromHw<Sw>(tn(q[x]));}}
  return;
 }
 if(!flip&&ga>=16&&src.alpha&&!(uintptr_t(src.px)&1)){   // 半透明の網（4 ビット）つき・反転なし: 2 画素ずつ網を読む
  {const int kx0=cx0,kx1=cx1;for(int y=cy0;y<cy1;y++){int cx0=kx0,cx1=kx1;if(!dst.spanClip(dy+y,dx,cx0,cx1))continue;DRow<Sub> d;if(!dRowAt<Sub>(dst,dy+y,dx,d))continue;const int ST_=dst.stepX(),X0_=dst.firstX(dx+cx0)-dx;const uint16_t*q=reinterpret_cast<const uint16_t*>(src.px+(size_t(sy+y)*src.stride+sx)*2);const size_t nib0=size_t(sy+y)*src.stride+sx;
   for(int x=X0_;x<cx1;x+=ST_){const size_t k=nib0+x;unsigned v=src.alpha[k>>1];v=(k&1)?(v&15):(v>>4);if(!v)continue;
    const uint16_t c=tn(q[x]);if(v==15)d[x]=detail::fromHw<Sw>(c);else{const unsigned a=v+(v>>3);const uint16_t o=detail::fromHw<Sw>(d[x]);d[x]=detail::fromHw<Sw>(blend565(c,o,a));}}}}
  return;
 }
 {const int kx0=cx0,kx1=cx1;for(int y=cy0;y<cy1;y++){int cx0=kx0,cx1=kx1;if(!dst.spanClip(dy+y,dx,cx0,cx1))continue;
  DRow<Sub> d;if(!dRowAt<Sub>(dst,dy+y,dx,d))continue;const int ST_=dst.stepX(),X0_=dst.firstX(dx+cx0)-dx;const uint8_t*sp=src.px+(size_t(sy+y)*src.stride)*2;const size_t nib0=size_t(sy+y)*src.stride;
  for(int x=X0_;x<cx1;x+=ST_){
   const int sxx=flip?w-1-x:x;const uint8_t*q=sp+size_t(sx+sxx)*2;const uint16_t c0=uint16_t(q[0]|(q[1]<<8));unsigned a=16;
   if(src.alpha){const size_t k=nib0+sx+sxx;unsigned v=src.alpha[k>>1];v=(k&1)?(v&15):(v>>4);a=v+(v>>3);if(!a)continue;}
   else if(!src.opaque&&c0==src.key)continue;
   if(ga<16)a=a*ga>>4;const uint16_t c=tn(c0);
   if(a>=16)d[x]=detail::fromHw<Sw>(c);
   else if(a){const uint16_t o=detail::fromHw<Sw>(d[x]);d[x]=detail::fromHw<Sw>(blend565(c,o,a));}
  }
 }}
}
inline void blitRegionTint(Surface&dst,const Src&src,int sx,int sy,int w,int h,int dx,int dy,bool flip,unsigned ga,const dive3::Tint&tn,PalLut*lc=nullptr){
 if(!dst.px||!src.px||w<=0||h<=0)return;
 if(dst.mark){dst.markRect(dx,dy,w,h);if(dst.dry)return;}
 if(src.pal){if(dst.swapped)(dst.sub?blitTintPalT<true,true>:blitTintPalT<true,false>)(dst,src,sx,sy,w,h,dx,dy,flip,ga,tn,lc);else (dst.sub?blitTintPalT<false,true>:blitTintPalT<false,false>)(dst,src,sx,sy,w,h,dx,dy,flip,ga,tn,lc);return;}
 if(dst.swapped)(dst.sub?blitTintT<true,true>:blitTintT<true,false>)(dst,src,sx,sy,w,h,dx,dy,flip,ga,tn);else (dst.sub?blitTintT<false,true>:blitTintT<false,false>)(dst,src,sx,sy,w,h,dx,dy,flip,ga,tn);
}
inline void blitFrameTint(Surface&dst,const Frame&f,uint16_t key,int x,int y,bool flip,unsigned ga,const dive3::Tint&tn){
 Src s;s.px=f.px;s.alpha=f.alpha;s.stride=f.w;s.key=key;const int ox=flip?f.w-1-f.ox:f.ox;
 blitRegionTint(dst,s,0,0,f.w,f.h,x-ox,y-f.oy,flip,ga,tn);
}
// タイルの層（地形）を色替えで描く。drawLayer のタイルの枝と同じ並べ方（折り返しは地形では使わない）
// 区の境目の色の混ぜ: 境目から EdgeBlend px のあいだ、隣の区の色替えと混ぜる（境目でちょうど半々＝両側が同じ色に合う。奥へ向かって 0 へ）。lx0 = このタイルの区の左端からの px
constexpr int EdgeBlend=3*48;
template<bool Sw,bool Sub=false> void blitTintEdgeT(Surface&dst,const Src&src,int sx,int sy,int w,int h,int dx,int dy,const dive3::Tint&tn,const dive3::Tint*tl,const dive3::Tint*tr,int lx0,int zoneW){
 int cx0=std::max(0,-dx),cy0=std::max(0,dst.y0-dy),cx1=std::min(w,dst.w-dx),cy1=std::min(h,dst.y1-dy);
 if(cx0>=cx1||cy0>=cy1)return;
 {const int kx0=cx0,kx1=cx1;for(int y=cy0;y<cy1;y++){int cx0=kx0,cx1=kx1;if(!dst.spanClip(dy+y,dx,cx0,cx1))continue;
  DRow<Sub> d;if(!dRowAt<Sub>(dst,dy+y,dx,d))continue;const int ST_=dst.stepX(),X0_=dst.firstX(dx+cx0)-dx;const uint8_t*sp=src.px+(size_t(sy+y)*src.stride)*2;const size_t nib0=size_t(sy+y)*src.stride;
  for(int x=X0_;x<cx1;x+=ST_){
   const uint8_t*q=sp+size_t(sx+x)*2;const uint16_t c0=uint16_t(q[0]|(q[1]<<8));unsigned a=16;
   if(src.alpha){const size_t k=nib0+sx+x;unsigned v=src.alpha[k>>1];v=(k&1)?(v&15):(v>>4);a=v+(v>>3);if(!a)continue;}
   else if(!src.opaque&&c0==src.key)continue;
   uint16_t c=tn(c0);const int lx=lx0+sx+x;
   const dive3::Tint*nt=nullptr;int dist=0;if(tl&&lx<EdgeBlend){nt=tl;dist=lx;}else if(tr&&zoneW-1-lx<EdgeBlend){nt=tr;dist=zoneW-1-lx;}
   if(nt){const unsigned wq=unsigned((EdgeBlend-dist)*8/EdgeBlend);if(wq)c=blend565((*nt)(c0),c,wq);}   // wq 0..8（境目で 8＝半々）
   if(a>=16)d[x]=detail::fromHw<Sw>(c);
   else if(a){const uint16_t o=detail::fromHw<Sw>(d[x]);d[x]=detail::fromHw<Sw>(blend565(c,o,a));}
  }
 }}
}
// 区の境目（blitTintEdgeT）のパレット版。主の色替えは lut、隣の区の色は表の元の色から
template<bool Sw,bool Sub=false> void blitTintEdgePalT(Surface&dst,const Src&src,int sx,int sy,int w,int h,int dx,int dy,const dive3::Tint&tn0,const dive3::Tint*tl,const dive3::Tint*tr,int lx0,int zoneW,PalLut*lc){
 int cx0=std::max(0,-dx),cy0=std::max(0,dst.y0-dy),cx1=std::min(w,dst.w-dx),cy1=std::min(h,dst.y1-dy);
 if(cx0>=cx1||cy0>=cy1)return;
 PalLut tmp;const uint16_t*lut=palLutTint<Sw>(src,tn0,lc,tmp);
 {const int kx0=cx0,kx1=cx1;for(int y=cy0;y<cy1;y++){int cx0=kx0,cx1=kx1;if(!dst.spanClip(dy+y,dx,cx0,cx1))continue;
  DRow<Sub> d;if(!dRowAt<Sub>(dst,dy+y,dx,d))continue;const int ST_=dst.stepX(),X0_=dst.firstX(dx+cx0)-dx;const uint8_t*sp=src.px+size_t(sy+y)*src.stride;
  for(int x=X0_;x<cx1;x+=ST_){
   const unsigned i=sp[sx+x];
   if(!src.opaque&&i==src.keyIdx)continue;
   uint16_t c=detail::fromHw<Sw>(lut[i]);const int lx=lx0+sx+x;
   const dive3::Tint*nt=nullptr;int dist=0;if(tl&&lx<EdgeBlend){nt=tl;dist=lx;}else if(tr&&zoneW-1-lx<EdgeBlend){nt=tr;dist=zoneW-1-lx;}
   if(nt){const unsigned wq=unsigned((EdgeBlend-dist)*8/EdgeBlend);if(wq)c=blend565((*nt)(rd16(src.pal+i*2)),c,wq);}
   d[x]=detail::fromHw<Sw>(c);
  }
 }}
}
// ダンジョンの壁の帯（tile 312 以降）は、帯ごとの別ファイル（terrain_d1..d5.cdl の 78 枚）にある。dun[b]（b=0..4）から取る（読めていなければその枚は描かない）
inline bool dunTileSrc(const LayerView*const*dun,uint16_t t,Src&ts){
 const int b=t/dive3::BANK_SLOT-4,j=t%dive3::BANK_SLOT;if(!dun||b<0||b>=dive3::DUN_BANDS||!dun[b]||!dun[b]->px||dun[b]->tileCount<=j)return false;
 const LayerView&D=*dun[b];ts=layerSrc(D,j);return true;
}
// 色替えなしの色替え（等倍）。初めて呼ぶとき 1 度だけ作る（C++11 の関数内 static は初期化が安全）。beginDiveFrame が先に呼んでおくので、描く間に初期化は走らない
inline const dive3::Tint& identityTint(){static const dive3::Tint t=[]{dive3::Tint x;x.build(dive3::TintSpec{{0,1,2},{16,16,16},{0,0,0}});return x;}();return t;}
// 色替えなしで描く（ダンジョンの部屋と、入口の建物がある海の区）。tile 312 未満は drawLayer と同じ
inline void drawLayerDun(Surface&dst,const LayerView&L,const LayerView*const*dun,float camX,float camY){
 const Rect area=dst.bounds();if(area.empty())return;
 const int offX=int(camX*L.parX/256.f),offY=int(camY*L.parY/256.f)-L.offY;const int tw=L.w,th=L.h;
 PalLut lc,lcId;   // 描く呼び出しごと・描き手ごとのパレットの表（lc=この層・lcId=ダンジョンの建物の壁）。スタックに置くので 2 コアの帯でぶつからない
 const int c0=floorDivi(area.x+offX,tw),c1=floorDivi(area.x+area.w-1+offX,tw),r0=floorDivi(area.y+offY,th),r1=floorDivi(area.y+area.h-1+offY,th);
 for(int r=r0;r<=r1;r++)for(int c=c0;c<=c1;c++){
  const uint16_t t=L.tileAt(c,r);if(t==0xFFFF)continue;
  const bool dunT=t>=dive3::BANK_SLOT*4;Src ts;if(dunT){if(!dunTileSrc(dun,t,ts))continue;}else ts=layerSrc(L,t);
  const int dx=c*tw-offX,dy=r*th-offY;const Rect t0=Rect::intersect({dx,dy,tw,th},area);if(t0.empty())continue;
  blitRegion(dst,ts,t0.x-dx,t0.y-dy,t0.w,t0.h,t0.x,t0.y,false,16,false,dunT?&lcId:&lc);
 }
}
inline void drawLayerTint(Surface&dst,const LayerView&L,float camX,float camY,const dive3::Tint&tn,const dive3::Tint*tl=nullptr,const dive3::Tint*tr=nullptr,int zoneW=0,const LayerView*const*dun=nullptr){
 const Rect area=dst.bounds();if(area.empty())return;
 const int offX=int(camX*L.parX/256.f),offY=int(camY*L.parY/256.f)-L.offY;const int tw=L.w,th=L.h;
 PalLut lc,lcId;   // 描く呼び出しごと・描き手ごとのパレットの表（lc=この層・lcId=ダンジョンの建物の壁）。スタックに置くので 2 コアの帯でぶつからない
 const int c0=floorDivi(area.x+offX,tw),c1=floorDivi(area.x+area.w-1+offX,tw),r0=floorDivi(area.y+offY,th),r1=floorDivi(area.y+area.h-1+offY,th);
 for(int r=r0;r<=r1;r++)for(int c=c0;c<=c1;c++){
  const uint16_t t=L.tileAt(c,r);if(t==0xFFFF)continue;
  const bool dunT=t>=dive3::BANK_SLOT*4;Src ts;if(dunT){if(!dunTileSrc(dun,t,ts))continue;}else ts=layerSrc(L,t);
  const int dx=c*tw-offX,dy=r*th-offY;const Rect t0=Rect::intersect({dx,dy,tw,th},area);if(t0.empty())continue;
  if(t>=dive3::BANK_SLOT*4){blitRegionTint(dst,ts,t0.x-dx,t0.y-dy,t0.w,t0.h,t0.x,t0.y,false,16,identityTint(),&lcId);continue;}   // ダンジョンの建物（入口の洞・ビル・船体）の壁は海の色替えを受けない（どの海でも同じ色で目立つ）
  if((tl||tr)&&(c*tw<EdgeBlend||(c+1)*tw>zoneW-EdgeBlend)){   // 境目のタイル: 隣の区の色と混ぜる
   if(ts.pal){if(dst.swapped)(dst.sub?blitTintEdgePalT<true,true>:blitTintEdgePalT<true,false>)(dst,ts,t0.x-dx,t0.y-dy,t0.w,t0.h,t0.x,t0.y,tn,tl,tr,c*tw,zoneW,&lc);else (dst.sub?blitTintEdgePalT<false,true>:blitTintEdgePalT<false,false>)(dst,ts,t0.x-dx,t0.y-dy,t0.w,t0.h,t0.x,t0.y,tn,tl,tr,c*tw,zoneW,&lc);}
   else if(dst.swapped)(dst.sub?blitTintEdgeT<true,true>:blitTintEdgeT<true,false>)(dst,ts,t0.x-dx,t0.y-dy,t0.w,t0.h,t0.x,t0.y,tn,tl,tr,c*tw,zoneW);else (dst.sub?blitTintEdgeT<false,true>:blitTintEdgeT<false,false>)(dst,ts,t0.x-dx,t0.y-dy,t0.w,t0.h,t0.x,t0.y,tn,tl,tr,c*tw,zoneW);
  }else blitRegionTint(dst,ts,t0.x-dx,t0.y-dy,t0.w,t0.h,t0.x,t0.y,false,16,tn,&lc);
 }
}
inline int ffloor(float v){const int i=int(v);return (v<0.f&&float(i)!=v)?i-1:i;}
// 回転・拡大の描き方。軽量化（2026-12-12）: 外接円の四角でなく、絵の 4 隅を回した範囲だけを回し、画素ごとの割り算と floor の呼び出しをやめて
// 1 画素ごとの足し算にした（CoreS3 の潜水士 16.5ms → 下の実測）。写す元の画素の決め方（中心の座標・floor）は前と同じ
inline void blitXform(Surface&dst,const Frame&f,uint16_t key,int x,int y,bool flip,float rot,float sx,float sy,unsigned ga,const dive3::Tint*tn=nullptr){
 const float cs=std::cos(rot),sn=std::sin(rot);const float fx=flip?-sx:sx;if(fx==0||sy==0)return;
 // 絵の 4 隅（絵の座標 -ox..w-ox・-oy..h-oy）を画面へ移した範囲
 float mnx=1e9f,mxx=-1e9f,mny=1e9f,mxy=-1e9f;
 for(int k=0;k<4;k++){const float lx=((k&1)?float(f.w-f.ox):float(-f.ox))*fx,ly=((k&2)?float(f.h-f.oy):float(-f.oy))*sy;
  const float wx=cs*lx-sn*ly,wy=sn*lx+cs*ly;mnx=std::min(mnx,wx);mxx=std::max(mxx,wx);mny=std::min(mny,wy);mxy=std::max(mxy,wy);}
 const int x0=std::max(0,int(std::floor(x+mnx))-1),x1=std::min(dst.w,int(std::ceil(x+mxx))+1),y0=std::max(dst.y0,int(std::floor(y+mny))-1),y1=std::min(dst.y1,int(std::ceil(y+mxy))+1);
 if(x0>=x1||y0>=y1)return;
 const float ifx=1.f/fx,isy=1.f/sy,ax=cs*ifx,ay=-sn*isy;   // X が 1 進むときの lx・ly の増え方
 for(int Y=y0;Y<y1;Y++){
  const float dy=Y+.5f-y,dx=x0+.5f-x;float lx=(cs*dx+sn*dy)*ifx+f.ox,ly=(-sn*dx+cs*dy)*isy+f.oy;
  for(int X=x0;X<x1;X++,lx+=ax,ly+=ay){
   const int u=ffloor(lx),v=ffloor(ly);if(unsigned(u)>=unsigned(f.w)||unsigned(v)>=unsigned(f.h))continue;
   size_t i=size_t(v)*f.w+u;uint16_t c=uint16_t(f.px[i*2]|(f.px[i*2+1]<<8));unsigned a=16;
   if(f.alpha){unsigned q=f.alpha[i>>1];q=(i&1)?(q&15):(q>>4);a=q+(q>>3);}else if(c==key)continue;
   a=a*ga>>4;px(dst,X,Y,tn?(*tn)(c):c,a);
  }
 }
}
inline bool spr(Surface&dst,const Ref&r,unsigned index,float x,float y,bool flip=false,float rot=0,float sx=1,float sy=1,unsigned ga=16,const dive3::Tint*tn=nullptr){   // tn: 色替え（魚の色違い）。無ければ素材のまま
 Frame f;if(!frameOf(r,index,f))return false;int ix=int(std::lround(x)),iy=int(std::lround(y));if(tn&&tn->ident)tn=nullptr;
 if(rot==0&&sx==1&&sy==1){if(tn)blitFrameTint(dst,f,r.set->key(),ix,iy,flip,ga,*tn);else blitFrame(dst,f,r.set->key(),ix,iy,flip,ga);}else blitXform(dst,f,r.set->key(),ix,iy,flip,rot,sx,sy,ga,tn);
 return true;
}
}
#include "dive3_dun.h"   // スペシャルダンジョンの絵（DunArt を Art が持つので先に）
#include "dive3_decor.h"   // 景色（飾り・遠景・光の筋・粒）。px・spr・Ref を使うのでここで読む
#include "dive3_ship.h"    // 遺棄船の船内の景色（奥の壁・部屋ごとの影・光・非常灯の明かり・入口の船体の縁光）
namespace v3 {
// ---- 札・数字（spr_ui.cds）
enum U:uint8_t{U_NONE=0,U_full,U_matome,U_small,U_miss,U_pittari,U_fuiuchi,U_hoshi,U_rensa,U_kakushi,U_air,U_deta,   // dive3::Lab と同じ並び
 U_tide,U_tide_haze,U_kago,U_fujo,U_modoru,U_ato,U_rescue,U_kikan,U_aji,U_ika,U_tako,U_star,U_shard,U_total,U_bestchain,U_time,U_result,U_gyaku,U_auto,U_kanki,U_repair,U_COUNT};
static const char* const kUiName[U_COUNT]={"","l_full","l_matome","l_small","l_miss","l_pittari","l_fuiuchi","l_hoshi","l_rensa","l_kakushi","l_air","l_deta",
 "l_tide","l_tide_haze","l_kago","l_fujo","l_modoru","l_ato","l_rescue","l_kikan","l_aji","l_ika","l_tako","l_star","l_shard","l_total","l_bestchain","l_time","l_result","l_gyaku","l_auto","l_kanki","l_repair"};
struct Art{
 const SpriteSet *ui=nullptr,*diver=nullptr,*fish=nullptr,*props=nullptr,*main=nullptr,*fx=nullptr,*deco=nullptr;const LayerView *terrain=nullptr,*sea=nullptr;const LayerView *dunT[dive3::DUN_BANDS]={};   // deco: 飾りと遠景の影（spr_deco.cds。無ければ飾りなしで動く）
 DunArt dun;Ref lab[U_COUNT],num[4],mv[6],fi[4],core,beaconOn,beaconOff,uki,sushi[4],again;
 // 描き上がったドット絵（外の素材。取れないものは従来の円・回転の描き方へ戻る）
 Ref bShot[3],bPop[3],bWrap[3],ink;                  // 泡の弾・弾ける・包む輪（小・中・大）／イカの墨
 int fishMargin=200;                                 // 魚の絵・輪・光のにじみが置いた点から縦にはみ出す最大（bind で素材から決める。帯の外の魚を飛ばす判断に使う）
 Ref charge,dash;                                     // 潜水士のため（手先に泡）・ダッシュ
 Ref ajiSur,ikaSur,ikaTir,ikaJet,wrapF[4],starFade,takoHole;   // 魚の驚く・疲れる・噴射・包まれる（kind 順）・星ものの消えかけ・タコの穴と空の穴
 Ref tag[3][3],chip[4],slot,slotP,fill[3];            // かごの札（空・一杯・あふれる の 左・中・右）・チップ・空の枠・埋まる枠・埋まる光
 bool bubblesOk()const{return bShot[0].ok()&&bShot[1].ok()&&bShot[2].ok()&&bPop[0].ok()&&bPop[1].ok()&&bPop[2].ok()&&bWrap[0].ok()&&bWrap[1].ok()&&bWrap[2].ok();}
 bool tagOk()const{for(auto&t:tag)for(auto&r:t)if(!r.ok())return false;for(auto&c:chip)if(!c.ok())return false;return slot.ok()&&slotP.ok()&&fill[0].ok()&&fill[1].ok()&&fill[2].ok();}
 void bind(){
  for(int i=1;i<U_COUNT;i++)lab[i]=findIn(ui,kUiName[i]);
  const char*nn[4]={"n_w","n_g","n_r","n_big"};for(int i=0;i<4;i++)num[i]=findIn(ui,nn[i]);
  const char*mn[6]={"diver_swim","diver_idle","diver_bubble","diver_tired","diver_ascend","diver_hit"};
  for(int i=0;i<6;i++){mv[i]=findIn(diver,mn[i]);if(!mv[i].ok())mv[i]=findIn(main,mn[i]);}   // 全部入りが無いときは本体の予備（泳ぐ・止まる）
  for(int i=0;i<6;i++)if(!mv[i].ok())mv[i]=mv[1].ok()?mv[1]:mv[0];   // 無い動きは「止まる」（それも無ければ「泳ぐ」）
  const char*fn[4]={"fish_aji","fish_ika","fish_tako","fish_star"};
  for(int i=0;i<4;i++){fi[i]=findIn(fish,fn[i]);if(!fi[i].ok())fi[i]=findIn(main,fn[i]);}
  core=findIn(props,"sbub_core");beaconOn=findIn(props,"beacon_on");beaconOff=findIn(props,"beacon_off");uki=findIn(props,"uki");
  again=findIn(ui,"l_again");dun.bind(deco);
  const char*sn[4]={"sushi_aji","sushi_ika","sushi_tako","sushi_star"};for(int i=0;i<4;i++)sushi[i]=findIn(props,sn[i]);
  {const char*sz="sml";for(int i=0;i<3;i++){char n[16];snprintf(n,sizeof n,"b_shot_%c",sz[i]);bShot[i]=findIn(fx,n);snprintf(n,sizeof n,"b_pop_%c",sz[i]);bPop[i]=findIn(fx,n);snprintf(n,sizeof n,"b_wrap_%c",sz[i]);bWrap[i]=findIn(fx,n);}}
  ink=findIn(fx,"ink");charge=findIn(diver,"diver_charge");dash=findIn(diver,"diver_dash");
  ajiSur=findIn(fish,"f_aji_sur");ikaSur=findIn(fish,"f_ika_sur");ikaTir=findIn(fish,"f_ika_tir");ikaJet=findIn(fish,"f_ika_jet");
  {const char*wn[4]={"f_aji_wrap","f_ika_wrap","f_tako_wrap","f_star_wrap"};for(int i=0;i<4;i++)wrapF[i]=findIn(fish,wn[i]);}
  starFade=findIn(fish,"f_star_fade");takoHole=findIn(fish,"f_tako_hole");
  {const char*pt[3]={"a","m","b"};for(int st=0;st<3;st++)for(int k=0;k<3;k++){char n[16];snprintf(n,sizeof n,"bk_t%d_%s",st,pt[k]);tag[st][k]=findIn(ui,n);}}
  {const char*cn[4]={"bk_c_aji","bk_c_ika","bk_c_tako","bk_c_star"};for(int i=0;i<4;i++)chip[i]=findIn(ui,cn[i]);}
  slot=findIn(ui,"bk_slot");slotP=findIn(ui,"bk_slotp");{const char*fn2[3]={"bk_f6","bk_f14","bk_f22"};for(int i=0;i<3;i++)fill[i]=findIn(ui,fn2[i]);}
  {int e=0;auto ext=[&](const Ref&r){const unsigned n=countOf(r);for(unsigned q=0;q<n;q++){Frame fr;if(frameOf(r,q,fr))e=std::max(e,std::max(std::max(int(fr.oy),int(fr.h)-int(fr.oy)),std::max(int(fr.ox),int(fr.w)-int(fr.ox))));}};
   for(int i=0;i<4;i++){ext(fi[i]);ext(wrapF[i]);}for(int i=0;i<3;i++)ext(bWrap[i]);ext(core);ext(ajiSur);ext(ikaSur);ext(ikaTir);ext(ikaJet);ext(starFade);ext(takoHole);
   fishMargin=int(float(e)*1.3f)+110;}   // 拡大は 1.22 倍まで・置いた点からのずれ（タコの穴の底 +48・包む輪 31・核の光の上 +37）の余裕
 }
};
// ---- 段ごとの描く時間の計測（実機の t prof）。帯の作業場（BandCtx）ごとに数え、描き終えてから d3prof へ足し合わせる（core 0 の分も別に数えられる）
struct D3Prof{uint64_t us[12]{};uint32_t n=0;void add(const D3Prof&o){for(int i=0;i<12;i++)us[i]+=o.us[i];n+=o.n;}void clear(){*this=D3Prof{};}};
inline uint32_t (*d3clock)()=nullptr;
inline uint64_t terrTileUs=0;inline uint64_t worldUs[4]{};   // 世界の内訳（t prof の w0..w3）: 0 出口の光と縄・1 流れの粒・2 世界の外と水面の光・3 drawWorld の外（3 地形の箱の残り）   // 地形のタイルだけの時間（t prof の tl=・prof reset で 0）
inline D3Prof d3prof;   // 全部の帯の合計（mergeProf が足す）。描く間は誰も書かない
// ---- 帯の作業場。drawDiveBand を呼ぶ「描き手」（コア・タスク）ごとに 1 つ持ち、帯ごとに drawDiveBand へ渡す。描く途中に書く物は全部ここ（グローバルの static へ書かない）
// 2 つのコアが別々の帯を同時に描くときは、コアごとに別の BandCtx を渡す。BandCtx は PSRAM・ヒープに置く（約 5KB + 船内の画素の取り置き 65KB は初めて船内を描いたとき確保）
struct BandCtx{
 ShipWork ship;        // 船内の奥の光・形・非常灯の画素の取り置き
 BandScratch scratch;  // 帯の外の row() の捨て場と、その回数（stray。0 であるべき）
 D3Prof prof;          // この描き手が数えた段ごとの時間
};
// 場面の描画の持ち物（素材から作る物・揺れの乱数）
struct Kelp{float x,y,h,ph;bool gate,deepL;};   // deepL: 深場・星船の域の区（緑でなく青紫の藻にする）
struct View{
 Art art;Scenery sc;BandCtx bc0;   // bc0: 1 つの描き手で描くとき（drawDive・BandCtx を渡さない drawDiveBand）の作業場
 std::vector<Kelp> kelp;uint16_t shaft[88*150];bool shaftReady=false;
 // 画質の項目で省く物（ビット。2026-12-13 利用者「プリセット 3 種と各項目を変えられるカスタム」）。どれも見た目だけで、遊びの決まり・見える物（魚・地形・暗さ・墨・泡の弾け）は変えない
 enum Lite:uint8_t{LiteShafts=1,LiteWash=2,LiteFar=4,LiteDeco=8,LiteDrift=16};   // 光の筋・水の色・遠景（山並み・遠くの群れ・遠い光）・飾り（床と天井の飾り・海藻）・漂う粒（雪・深部の霞）
 uint8_t lite=0;
 uint32_t rs=12345;const void* kelpFor=nullptr;int kelpSerial=-1;int fcx=0,fcy=0;   // fcx・fcy: 1 コマの最初に決めるカメラ位置（揺れを含む。帯ごとに描いても同じ）

 dive3::Tint bt[dive3::BIOMES],ft[12],costumeT[8];bool tintReady=false;   // バイオームごとの地形の色替え・魚の色違い（biomes.hpp の表から 1 度だけ作る）
 // 帰り道の見た目だけに使う乱数（決まりの rnd とは別。揺れの向き）
 float frand(){rs=rs*1664525u+1013904223u;return float(rs>>8)/16777216.f;}
 void init(){
  if(!tintReady){for(int i=0;i<dive3::BIOMES;i++)bt[i].build(dive3::biomeDefs()[size_t(i)].tint);for(int i=0;i<12;i++)ft[i].build(dive3::fishTints()[size_t(i)]);{const dive3::TintSpec cs[8]={{{1,2,0},{26,17,16},{0,0,0}},{{2,1,0},{16,15,13},{0,0,0}},{{0,1,2},{10,11,12},{10,11,11}},{{2,0,1},{14,14,18},{0,0,0}},{{0,1,2},{12,15,16},{12,14,16}},{{2,0,1},{6,12,30},{0,2,6}},{{0,1,2},{14,11,10},{6,5,3}},{{2,1,0},{26,8,6},{2,0,0}}};for(int i=0;i<8;i++)costumeT[i].build(cs[i]);}tintReady=true;}   // 衣装 0 船長服（青緑→金）・1 洞窟探検服（橙＝R と B の入れ替え）・2 白衣スーツ（白く淡い）。tools/make_screen_assets.py の COSTUME_TINT と同じ値。衣装「白鳥丸の船長服」: 青緑のスーツを金へ（G・B・R の入れ替え）
  kelp.clear();   // 海藻: いま持っている区（連なりでは隣の区も）の床の上。座標は絶対（区 z は x=z*WW から）
  {const dive3::World&w=dive3::world();
   auto build=[&](const dive3::Seabed&z,int col0){
    if(z.layer<4)for(int r=1;r<dive3::ROWS-1;r++)for(int c=1;c<dive3::COLS-1;c++)if(!z.solid(c,r)&&z.solid(c,r+1)){
     const int ac=col0+c;int h=(ac*7919+r*104729)%11;bool gate=c==z.gateC&&r==z.gateR;
     if(h<5||gate)for(int i=0;i<(gate?9:1+h%3);i++)kelp.push_back({float(ac*TILE+(gate?3+i*5:8+(h*13+i*17)%32)),float((r+1)*TILE-2),float(gate?40+(i*7)%9:14+(h*5+i*9)%22),ac+i*1.7f,gate,z.layer>=2});
    }};
   build(dive3::seabedNow(),w.ca);if(w.b)build(*w.b,w.cb);}
  // 飾り（珊瑚・貝・結晶・つらら石など）: 持っている区の床と天井。層ごとの組み合わせは dive3_decor.h の kDeco
  {const dive3::World&w=dive3::world();sc.bind(art.deco);sc.items.clear();sc.build(dive3::seabedNow(),w.ca);if(w.b)sc.build(*w.b,w.cb);}
  // 出口の光（Bayer の点描。半透明は使わない）。透過色は 0xF81F
  if(shaftReady)return;
  static const int B4[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
  for(int y=0;y<150;y++)for(int x=0;x<88;x++){float v=(1-y/150.f)*(1-std::fabs(x-44.f)/44.f)*1.25f-.12f;uint16_t c=0xF81F;if(v*16>B4[y&3][x&3])c=v>.75f?col().s:col().t;shaft[y*88+x]=c;}
  shaftReady=true;
 }
};
inline void text5(Surface&s,int x,int y,const char*t,uint16_t c);
// ---- 数字（1 字 1 コマ。幅 9・送り 7／大は幅 14・送り 12）
inline int numCol(char c){switch(c){case 'w':return 0;case 'g':return 1;case 'r':return 2;default:return 0;}}
inline int numIndex(char c){if(c>='0'&&c<='9')return c-'0';switch(c){case '/':return 10;case 'm':return 11;case '+':return 12;case 'Y':return 13;case 'x':return 14;case '.':return 15;case ':':return 16;}return -1;}
inline int numWidth(const char*s,bool big=false){return int(std::strlen(s))*(big?12:7);}
// align 0=左 1=中 2=右。戻りは次の x
// k は拡大（丸い画面の結果の画面だけ 1 より大きい。1 のときは従来と同じ描き方）
// 整数を文字にする（snprintf の "%s%d%s" と同じ結果）。ESP32 の newlib の snprintf は 1 回数十 µs で、HUD は帯ごとに何度も呼ぶため（2026-12-13）
inline int fmtI(char*b,size_t n,const char*pre,long long v,const char*post=""){
 size_t k=0;auto put=[&](char c){if(k+1<n)b[k]=c;k++;};
 for(const char*q=pre?pre:"";*q;q++)put(*q);
 char t[24];int m=0;unsigned long long u=v<0?0ull-(unsigned long long)v:(unsigned long long)v;do{t[m++]=char('0'+u%10);u/=10;}while(u);
 if(v<0)put('-');while(m)put(t[--m]);
 for(const char*q=post?post:"";*q;q++)put(*q);
 if(n)b[k<n?k:n-1]=0;return int(k);
}
inline int fmtII(char*b,size_t n,long long a,long long c){int k=fmtI(b,n,"",a,"/");return k+fmtI(b+(size_t(k)<n?k:n-1),size_t(k)<n?n-k:1,"",c);}   // "%d/%d"
inline int num(Surface&g,View&V,const char*s,int x,int y,char colc='w',int align=0,bool big=false,float kk=1){
 const Ref&r=V.art.num[big?3:numCol(colc)];int adv=int(std::lround((big?12:7)*kk));int n=int(std::strlen(s));
 if(!r.ok()){   // 素材が取れないとき: 5x7 の字
  char t[24];int m=0;for(int k=0;k<n&&m<23;k++)t[m++]=s[k]=='x'?'x':s[k];t[m]=0;int w=m*6,x0=x-(align==1?w/2:align==2?w:0);text5(g,x0,y+4,t,colOf(colc));return x0+w;}
 int px_=int(std::lround(x-(align?n*adv/(align==1?2.f:1.f):0.f)));
 for(int k=0;k<n;k++){char c=s[k];
  if(c=='!'){rect(g,px_+2,y+2,3,8,col().r);rect(g,px_+2,y+12,3,3,col().r);rect(g,px_+3,y+3,1,6,col().w);}
  else{int i=numIndex(c);if(i>=0)spr(g,r,unsigned(i),px_-1,y,false,0,kk,kk);}   // 原点は左上
  px_+=adv;}
 return px_;
}
inline int numI(Surface&g,View&V,const char*pre,int v,int x,int y,char colc='w',int align=0,bool big=false,float kk=1){char b[24];fmtI(b,sizeof b,pre,v);return num(g,V,b,x,y,colc,align,big,kk);}
// 札（左上が (x,y)）。align 1=中 2=右。素材が無いときは何も描かない（0 を返す）
static const char* const kUiAscii[]={"","FULL","MATOME","SMALL","MISS","JUST","SNEAK","STAR!","CHAIN","SECRET","AIR","OUT!","CLEAR","HAZE","BAG","UP","BACK","AIR","RESCUE","SURFACE","AJI","IKA","TAKO","STAR","SHARD","TOTAL","BEST","TIME","RESULT","CURRENT","AUTO RETURN","HOME","FEE"};
inline int labRef(Surface&g,const Ref&r,int u,int x,int y,int align,float k){
 Frame f;
 if(!frameOf(r,0,f)){if(u<=0||u>=U_COUNT)return 0;int w=int(std::strlen(kUiAscii[u]))*6;text5(g,x-(align==1?w/2:align==2?w:0),y+2,kUiAscii[u],col().c);return w;}   // 札が取れないとき: 5x7 の英字
 spr(g,r,0,x-(align?f.w*k/(align==1?2.f:1.f):0.f),y,false,0,k,k);return int(std::lround(f.w*k));
}
inline int lab(Surface&g,View&V,int u,int x,int y,int align=0,float k=1){return labRef(g,V.art.lab[u],u,x,y,align,k);}
// 5x7 の字（札が無い・予備のとき）
inline void text5(Surface&s,int x,int y,const char*t,uint16_t c){
 for(int i=0;t[i];i++){char ch=t[i];if(ch<32||ch>126)ch='?';const uint8_t*gl=&kFont5x7[(ch-32)*5];
  for(int cx=0;cx<5;cx++)for(int cy=0;cy<7;cy++)if(gl[cx]>>cy&1){px(s,x+i*6+cx+1,y+cy+1,col().i);}
  for(int cx=0;cx<5;cx++)for(int cy=0;cy<7;cy++)if(gl[cx]>>cy&1)px(s,x+i*6+cx,y+cy,c);}
}
// ---- 世界の文字（ポップ）
inline void drawPop(Surface&g,View&V,const dive3::Pop&p,float x,float y){
 float k=p.t/p.max,yy=y-std::min(1.f,p.t*6)*10-k*8+(p.t<.08f?3:0);if(k>.8f&&(int(p.t*30)%2))return;
 int w=0;Frame lf;bool hasLab=p.label!=dive3::L_NONE;if(hasLab)w=frameOf(V.art.lab[p.label],0,lf)?lf.w:int(std::strlen(kUiAscii[p.label]))*6;
 if(p.txt[0]){   // 大きな数の短い字（+1.2K）: 数字は絵の字・単位の字は 5x7
  const bool big=p.big;const int adv=big?12:7;int nd=0;char unit=0;for(int i=0;p.txt[i];i++){if(p.txt[i]>='A'&&p.txt[i]<='Z')unit=p.txt[i];else nd++;}
  const int tw=nd*adv+(unit?7:0),x0=int(std::lround(x-tw/2.f)),iy=int(std::lround(yy));char dg[14];int m=0;for(int i=0;p.txt[i];i++)if(!(p.txt[i]>='A'&&p.txt[i]<='Z'))dg[m++]=p.txt[i];dg[m]=0;
  const int ex=num(g,V,dg,x0,iy,p.col=='g'?'g':'w',0,big);if(unit){const char u[2]={unit,0};text5(g,ex+1,iy+(big?5:1),u,col().g);}return;}
 char buf[24]="";if(p.hasNum)fmtI(buf,sizeof buf,p.pre,p.num);else if(p.pre)snprintf(buf,sizeof buf,"%s",p.pre);
 int tw=w+int(std::strlen(buf))*7,x0=int(std::lround(x-tw/2.f));int iy=int(std::lround(yy));
 if(hasLab)lab(g,V,p.label,x0,iy);
 if(buf[0])num(g,V,buf,x0+w+(w?2:0),iy-1,p.col=='g'?'g':p.col=='r'?'r':'w');
}
// ---- 魚
// 包む輪の大きさ（0 小・1 中・2 大）と輪の半径（絵の外周）。アジは小の輪からはみ出すので、アジ・イカ・タコは中、星ものは大
inline int ringSize(int fishSize){return fishSize>=3?2:1;}
static const int kRingR[3]={14,21,31};
// タコの穴: 地形の床（真下のマスが岩）に開ける。岩の色の盛り上がりと暗い口を描き、体の絵（台座なし）をその口に出入りさせる。
// 真下に岩が無い位置（試作の配置で浮いているもの）は穴を描かず従来の絵へ戻る（takoOnFloor）
inline bool takoOnFloor(const dive3::Fish&f){return solid(int(std::floor(f.hx/TILE)),int(std::floor(f.hy/TILE))+1);}
inline void drawTakoHole(Surface&g,const Art&A,const dive3::Fish&f,int cx,int cy,float tm){
 const bool shallow=int(f.hy/TILE)<=8+dive3::SEA_OFF;   // terrain.png の岩の色（浅い所は灰青・深い所は紺）
 const uint16_t body=rgb565(0x23,0x2c,0x55),lip=shallow?rgb565(0x3b,0x4a,0x6b):rgb565(0x3a,0x47,0x7c),hi=shallow?rgb565(0x56,0x65,0x7e):rgb565(0x5c,0x6c,0xa6),dk=shallow?rgb565(0x0b,0x17,0x32):rgb565(0x14,0x1a,0x36),mouth=rgb565(0x05,0x0a,0x1a);
 const int hx=int(f.hx)-cx,fy=(int(f.hy/TILE)+1)*TILE-cy;   // 床の上面の画面の y
 // 岩の盛り上がり（上辺は不揃い）。口の両わきを床から 1〜4 画素せり出す
 for(int dx=-16;dx<=16;dx++){int a=std::abs(dx),h=a>14?1:a>11?2:a>8?3:4;h-=(((dx*7+int(f.hx))&3)==0);if(h<1)continue;
  rect(g,hx+dx,fy-h,1,h+1,body);px(g,hx+dx,fy-h,((dx+int(f.hx))&3)?lip:hi);}
 rect(g,hx-13,fy-3,27,1,dk);rect(g,hx-14,fy-2,29,5,mouth);rect(g,hx-12,fy+3,25,1,mouth);rect(g,hx-13,fy-2,1,1,dk);rect(g,hx+13,fy-2,1,1,dk);   // 暗い口
 if(f.state==FS::Gone||f.state==FS::Wrap||f.state==FS::Fly)return;
 unsigned idx=0;
 if(f.state==FS::Hidden){
  if(f.out>=.5f)idx=4;else if(f.out>=.05f)idx=5;   // 引っこむ（驚いた顔→沈む）
  else if(!(std::fmod(tm*1.3f+f.hx,3.f)>.25f))return;   // まばたき（目を閉じた＝暗がりだけ）
 }
 else if(f.state==FS::Out)idx=f.warn>0?4u:f.out<.34f?1u:f.out<.67f?2u:3u;   // 出てくる・動きを見て驚く
 spr(g,A.takoHole,idx,hx,fy-22);   // 絵は 56x76・原点は中心。口の底（絵の行 62）を床の少し下へ
}
inline void drawFish(Surface&g,View&V,const Game&G,const dive3::Fish&f,int cx,int cy,float tm){
 if(f.state!=FS::Fly){   // 帯の外の魚は描かない（絵・輪・光のにじみは置いた点から fishMargin 以内。タコは穴の位置 hy も）
  const int M=V.art.fishMargin,ay=int(std::lround(f.y))-cy,ah=int(std::lround(f.hy))-cy;
  const bool outA=ay<g.y0-M||ay>g.y1+M,outH=f.kind!=Tako||ah<g.y0-M||ah>g.y1+M;if(outA&&outH)return;}
const Spec&sp=SP[f.kind];unsigned fr=unsigned(int(f.anim))%4;const Col&C=col();Art&A=V.art;
 const dive3::Tint*ftn=G.sea12&&V.tintReady?&V.ft[dive3::fishTintIndex(f.sp)]:nullptr;   // 魚の種ごとの色違い（連なりの海だけ）
 const bool newTako=f.kind==Tako&&A.takoHole.ok()&&takoOnFloor(f);
 if(newTako)drawTakoHole(g,A,f,cx,cy,tm);
 if(f.state==FS::Gone)return;
 auto SX=[&](float wx){return int(std::lround(wx))-cx;};auto SY=[&](float wy){return int(std::lround(wy))-cy;};
 const bool flip=f.kind==Ika?f.face>0:f.face<0;
 const bool wrapArt=A.wrapF[f.kind].ok()&&A.bubblesOk();
 if(f.state==FS::Fly){   // かごへ飛ぶ（画面のかごの位置へ）
  float k=f.st/T.flyT,e=k*k,tx=G.cam.x+G.vs.basketX,ty=G.cam.y+G.vs.basketY,mx=(f.fx+tx)/2,my=std::min(f.fy,ty)-30;
  float x=(1-e)*(1-e)*f.fx+2*(1-e)*e*mx+e*e*tx,y=(1-e)*(1-e)*f.fy+2*(1-e)*e*my+e*e*ty,s=1-k*.5f;
  int px_=int(std::lround(x))-cx,py_=int(std::lround(y))-cy;
  if(wrapArt){spr(g,A.wrapF[f.kind],2,px_,py_,flip,0,s,s);spr(g,A.bWrap[ringSize(sp.size)],unsigned(tm*24),px_,py_,false,0,s,s);}
  else{spr(g,A.fi[f.kind],fr,px_,py_,false,0,s,s,16,ftn);circ(g,px_,py_,std::max(3,int(std::lround(T.ringR[sp.size]*s))),f.kind==Star?C.w:C.s);}
  if(int(tm*40)%2)px(g,px_+4,py_+6,f.kind==Star?C.w:C.s);return;
 }
 if(f.kind==Tako){
  if(newTako){if(f.state!=FS::Wrap)return;}   // 体は穴の絵の中。包まれたときだけ出ている体（下の共通の描き方）
  else{
  int hx=int(f.hx)-cx,hy=int(f.hy)-cy;
  rect(g,hx-13,hy-5,26,7,rgb565(6,10,28));rect(g,hx-10,hy-8,20,3,rgb565(6,10,28));rect(g,hx-15,hy-4,2,6,rgb565(0x41,0x3A,0x72));rect(g,hx+13,hy-4,2,6,rgb565(0x41,0x3A,0x72));rect(g,hx-11,hy-9,22,1,rgb565(0x41,0x3A,0x72));
  if(f.state==FS::Hidden&&f.out<.05f){
   if(std::fmod(tm*1.3f+f.hx,3.f)>.25f){rect(g,hx-5,hy-4,2,2,C.g);rect(g,hx+3,hy-4,2,2,C.g);rect(g,hx-4,hy-4,1,1,C.i);rect(g,hx+4,hy-4,1,1,C.i);}
   return;
  }
  if(f.state!=FS::Wrap){   // 穴の上だけ見せる（穴の線で切る）
   Rect cr=Rect::intersect({hx-30,hy-60,60,61},g.bounds());
   if(!cr.empty()){Surface sub=g.view(cr);
    spr(sub,A.fi[Tako],fr,hx-cr.x,int(std::lround(f.hy+22-f.out*36-(f.warn>0?2:0)))-cy-cr.y,false,0,1,1,16,ftn);}
   return;
  }
  }
 }
 float sx=1,sy=1;unsigned ga=16;
 if(f.state==FS::Wrap&&f.st>=0){float k=f.st/T.wrapT;sx=1+std::sin(k*9)*.22f*(1-k);sy=1-std::sin(k*9)*.22f*(1-k);}
 // 状態に合う絵（無いものは従来の基本の絵）
 Ref rf=A.fi[f.kind];unsigned frm=fr;bool artTired=false,starArt=false;const bool wrapped=f.state==FS::Wrap&&f.st>=0&&wrapArt;
 if(wrapped){rf=A.wrapF[f.kind];frm=unsigned(std::min(2,int(f.st/T.wrapT*3)));}
 else if(f.kind==Aji&&f.state==FS::Scare&&A.ajiSur.ok()){rf=A.ajiSur;frm=unsigned(int(f.anim))%2;}   // 群れが驚いて逃げる
 else if(f.kind==Ika){
  if(f.state==FS::Windup&&A.ikaSur.ok()){rf=A.ikaSur;frm=unsigned(int(f.anim))%2;}      // 気づいた（「!」の間）
  else if(f.state==FS::Jet&&A.ikaJet.ok()){rf=A.ikaJet;frm=unsigned(int(f.anim))%4;}     // 噴射
  else if(f.state==FS::Tired&&A.ikaTir.ok()){rf=A.ikaTir;frm=unsigned(int(f.anim))%2;artTired=true;}   // 疲れてゆっくり沈む
 }
 else if(f.kind==Star&&!wrapped&&A.starFade.ok()){   // 消えかけ（0..2）・消えている（2）・戻る瞬間のきらめき（3）
  float cyc=std::fmod(f.ph,5.2f);
  if(f.ghost){rf=A.starFade;frm=2;starArt=true;}
  else if(f.ghostIn<1){rf=A.starFade;frm=unsigned(std::min(2,int((1-f.ghostIn)*3)));starArt=true;}
  else if(cyc<.35f&&f.ph>.5f){rf=A.starFade;frm=3;starArt=true;}
 }
 const bool tired=f.state==FS::Tired&&!artTired;
 if(f.kind==Star){float a=starArt?1.f:f.ghost?.28f:.45f+.55f*f.ghostIn;if(!f.ghost||f.state==FS::Wrap)glow(g,SX(f.x),SY(f.y),24+(int(tm*4)%2)*2,C.s,.07f);if(f.state==FS::Wrap)a=1;ga=A16(a);}
 if(G.wx==dive3::Wx::Haze&&hyp(f.x-G.d.x,f.y-G.d.y)>Game::FogHaze&&f.state!=FS::Wrap)ga=std::min(ga,6u);   // 霧: 遠い魚は霞む（見た目だけ。当たり判定は変えない）
 spr(g,rf,frm,f.x-cx,f.y-cy+(tired?2:0),flip,tired?.35f*(flip?-1:1):0,sx,sy,ga,wrapped?nullptr:ftn);
 if(tired&&(int(tm*4)%2)){rect(g,SX(f.x)-10,SY(f.y)-12,1,3,C.w);rect(g,SX(f.x)+9,SY(f.y)-14,1,3,C.w);}
 if(f.state==FS::Wrap&&f.st>=0){
  int fx=SX(f.x),fy=SY(f.y);
  if(wrapped){   // 包む輪の絵（輪は魚の大きさに合わせる）。ぴったりのときは金の縁を 1 本
   int rs=ringSize(sp.size);spr(g,A.bWrap[rs],unsigned(f.st*24),fx,fy,false,0,sx,sy);
   if(f.perfect)circ(g,fx,fy,kRingR[rs]+1,C.g);
   if(f.kind==Star)spr(g,A.core,unsigned(int(tm*10))%4,fx,fy-kRingR[rs]-6);
  }else{
  int r=int(std::lround(T.ringR[sp.size]+2+std::round(std::sin(f.st*40)*(1-f.st/T.wrapT)*3)));
  disc(g,fx,fy,r,f.kind==Star?C.w:C.s,A16(.22f));circ(g,fx,fy,r,f.kind==Star?C.w:C.s);circ(g,fx,fy,r+1,f.perfect?C.g:C.w,0,0,f.perfect?16u:8u);
  rect(g,int(std::lround(fx-r*.55f)),int(std::lround(fy-r*.6f)),3,1,C.w);rect(g,int(std::lround(fx-r*.7f)),int(std::lround(fy-r*.45f)),1,2,C.w);
  if(f.kind==Star)spr(g,A.core,unsigned(int(tm*10))%4,fx,fy-r-6);
  }
 }
}
// 潜水士の手先（ため 0..2 の絵。anchors.json の hand から原点 (48,24) を引いた値＝右向きのときの手先）。tools/test_v3_sprites.py が anchors.json と揃っていることを見張る
static const float kHand[3][2]={{40,-3},{32,-2},{21,-1}};
// 手先の画面の位置（向き・傾きを絵と同じに回す）
inline Pt handPos(const Diver&d,int frame,float x,float y){
 float lx=kHand[frame][0]*(d.face<0?-1.f:1.f),ly=kHand[frame][1],rot=d.tilt*d.face,cs=std::cos(rot),sn=std::sin(rot);
 return {x+cs*lx-sn*ly,y+sn*lx+cs*ly};
}
// 今のための段（1..3）。魚へ狙いを付けた自動の泡は決まった段、引いて放つ・長押しは溜めた時間で決まる
inline int chargeLevel(const Game&G,const Aim&a){return a.mode==AimMode::Auto?a.level:G.levelFor(a.t);}
inline void drawDiver(Surface&g,View&V,const Game&G,int cx,int cy,float tm){
const Diver&d=G.d;Art&A=V.art;float x=d.x,y=d.y+std::round(std::sin(tm*2.2f)*1.5f);int mi;unsigned fi;
 float bl=hyp(d.bx,d.by);
 const bool charging=d.aimOn&&d.aim.t>=T.tapMs&&d.fireT<=0,artCharge=charging&&A.charge.ok()&&A.bubblesOk(),artDash=bl>70&&A.dash.ok();
 Ref body;int level=1;
 if(G.state==State::Surface||G.state==State::Rescue||G.state==State::Auto){mi=4;fi=unsigned(int(d.anim))%6;}
 else if(d.bumpT>0){mi=5;fi=unsigned(std::min(2,int((.3f-d.bumpT)*10)));}
 else if(artCharge){mi=2;level=chargeLevel(G,d.aim);fi=unsigned(level-1);body=A.charge;}   // ため: 段ごとの姿。手先に泡を付ける（下）
 else if(d.fireT>0||(d.aimOn&&d.aim.t>=T.tapMs)){mi=2;fi=d.fireT>0?unsigned(std::min(5,2+int((.32f-d.fireT)*12))):unsigned(std::min(2,int(d.aim.t*6)));}
 else if(artDash){mi=0;fi=unsigned(int(tm*12))%2;body=A.dash;}   // ひと蹴りダッシュ
 else if(d.speed>16||bl>30){mi=0;fi=unsigned(int(tm*(8+d.speed/14+bl/10)))%8;}
 else if(G.warn){mi=3;fi=unsigned(int(tm*6))%6;}
 else{mi=1;fi=unsigned(int(tm*5))%6;}
 if(!body.ok())body=A.mv[mi];
 float dashS=(bl>90&&!artDash)?1.08f:1.f;
 if(bl>70)for(int i=1;i<=3;i++)spr(g,body,fi,x-cx-d.bx*.016f*i,y-cy-d.by*.016f*i,d.face<0,d.tilt*d.face,1,1,std::max(1u,A16(.22f-i*.05f)));   // 残像
 const dive3::Tint*ctn=(G.sea.costume<8&&V.tintReady)?&V.costumeT[G.sea.costume]:nullptr;   // 着ている衣装（0〜7。255 はふつうの潜水服。5 結晶の衣＝青白い結晶色・6 軌道の宇宙服＝白灰に橙の温み・7 核の光のスーツ＝暗紫）
 if(!spr(g,body,fi,x-cx,y-cy,d.face<0,d.tilt*d.face,dashS,1/dashS,16,ctn))rect(g,int(x-cx)-6,int(y-cy)-6,12,12,col().g);   // 素材が無いときの四角
 if(artCharge){   // 手先の泡（段ごとに小・中・大）。ぴったりの瞬間の縁・ため過ぎの点滅は従来どおり泡のまわり
  Pt h=handPos(d,int(fi),x-cx,y-cy);const Ref&bs=A.bShot[level-1];Frame bf;
  spr(g,bs,unsigned(tm*9),h.x,h.y);
  if(frameOf(bs,0,bf)){int r=bf.w/2+2;const Aim&a=d.aim;bool hold=a.mode==AimMode::Hold,just=false;
   if(d.aim.free)just=a.t-G.lvAt(level)<=T.perfectWin&&level>=2;else if(hold&&a.f)just=level==SP[a.f->kind].size&&a.t-G.lvAt(level)<=T.perfectWin;
   int hx=int(std::lround(h.x)),hy=int(std::lround(h.y));
   if(just)circ(g,hx,hy,r,col().g);
   if(a.t>G.ovr()-.45f&&(int(tm*20)%2))circ(g,hx,hy,r+2,col().r);}
 }
}
// ---- 世界
inline void drawTerrainFallback(Surface&g,int cx,int cy){
 const int c0=std::max(0,cx/TILE-1),c1=(cx+g.w)/TILE+1;   // 絶対の列（連なりの海では区をまたぐ）。solid は持っている区の外を岩として返す
 for(int r=std::max(0,cy/TILE);r<ROWS&&r*TILE-cy<g.h;r++)for(int c=c0;c<=c1;c++)if(solid(c,r)){
  int sx=c*TILE-cx,sy=r*TILE-cy;rect(g,sx,sy,TILE,TILE,rgb565(0x1c,0x2a,0x4a));
  if(!solid(c,r-1))rect(g,sx,sy,TILE,3,rgb565(0x4a,0x66,0x8a));if(!solid(c,r+1))rect(g,sx,sy+TILE-3,TILE,3,rgb565(0x0e,0x16,0x2c));
  if(!solid(c-1,r))rect(g,sx,sy,3,TILE,rgb565(0x34,0x4c,0x70));if(!solid(c+1,r))rect(g,sx+TILE-3,sy,3,TILE,rgb565(0x0e,0x16,0x2c));}
}
// 水面の光: 出口の真上から差す光。水面で一番明るく、上へ向かって光の筋のまま点描で薄れる（四角い明るい塊に見せない。丸い画面の枠になじむ）
inline void drawSurfaceLight(Surface&g,float tm,int cx,int cy,int wx0=2*TILE+3){
 const int yw=-cy;if(yw<=0)return;   // 水面の画面の y。空はこの上
 const int X0=wx0-cx,W=2*TILE-6,H=130;
 if(std::max(g.y0,yw-H)>=std::min(yw,g.y1))return;   // 帯が光の行にかからなければ、列の強さを作らない（帯ごとの決まった手間を減らす）
 float ray[2*TILE],edge[2*TILE];for(int i=0;i<W;i++){ray[i]=.55f+.3f*std::sin(i*.8f+tm*.7f)+.15f*std::sin(i*.31f-tm*.45f);edge[i]=std::min(1.f,std::min(i,W-1-i)/20.f);}   // 光の筋（列ごとの強さ）・左右の端もなだらかに
 const uint16_t lt=rgb565(0xbf,0xee,0xe4),ltv=g.swapped?swap16(lt):lt;const int ia=std::max(0,-X0),ib=std::min(W,g.w-X0);if(ia>=ib)return;
 // 軽量化（2026-12-13 StopWatch 実測: 水面の近くで 1 コマ約 13〜16ms）: 1 画素ずつ px（範囲の確かめ・読み・混ぜ・書き）を呼ばず、行へ直に混ぜる。値は px と同じ（高は前とバイト一致）
 for(int y=std::max(g.y0,yw-H);y<std::min(yw,g.y1);y++){
  uint16_t*r=g.sub?g.rowS(y):g.row(y);if(!r)continue;
  const float t=float(yw-y)/H,v=std::pow(1.f-t,1.8f);   // 水面 0 → 上 1。上へ向かって薄れる
  for(int i=ia;i<ib;i++){
   const int x=X0+i;if(g.sub&&g.skipX(x))continue;
   const float a=v*edge[i]*ray[i]*.85f;const unsigned a16=A16(a);if(!a16)continue;
   uint16_t&o=r[g.ix(x)];if(a16>=16)o=ltv;else{const uint16_t c=blend565(lt,g.swapped?swap16(o):o,a16);o=g.swapped?swap16(c):c;}
  }
 }
}
// ---- 水の色（バイオームごと）。奥の海・遠景・光の筋の上へ、区ごとの色を Bayer の網目で重ねる（書き込みだけ・画素を読まない）。水面より上は塗らない
constexpr int WashFade=240;   // 区の境目で水の色の網目が薄れる幅（px）
inline void drawWash(Surface&g,const Game&G,int cx,int cy,int circleR=0){
 if(!G.sea12)return;
 const int z0=std::max(0,int(std::floor(float(cx)/WW))),z1=std::min(G.nz-1,int(std::floor(float(cx+g.w-1)/WW)));
 for(int z=z0;z<=z1;z++){
  const int bi=G.zoneBio(z);if(bi<0)continue;const dive3::BiomeDef&B=dive3::biomeDefs()[size_t(bi)];if(!B.wash)continue;
  const int xa=std::max(0,int(float(z)*WW)-cx),xb=std::min(g.w,int(float(z+1)*WW)-cx);uint16_t c=rgb565(uint8_t((B.washRgb[0]*4+0x14*6)/10),uint8_t((B.washRgb[1]*4+0x38*6)/10),uint8_t((B.washRgb[2]*4+0x78*6)/10));if(g.swapped)c=swap16(c);   // 水は暗い青が土台。バイオームの色は 4 割まで
  const int lvl=(B.wash+3)/4;   // 16 段のうち 1〜2（およそ 6〜13%）。色は地形・飾り・粒で語らせる
  for(int y=std::max(g.y0,-cy);y<g.y1;y++){
   int ya=xa,yb=xb;if(circleR){const int dy=y-circleR,h2=circleR*circleR-dy*dy;if(h2<=0)continue;const int hw=int(std::sqrt(float(h2)));ya=std::max(xa,circleR-hw);yb=std::min(xb,circleR+hw);}
   if(!g.spanClip(y,0,ya,yb))continue;   // 丸い画面の見えない四隅（半分の面も）
   WRow row(g,y);if(row.skip())continue;const uint8_t*b=bayRow(g,y);
   for(int k=0;k<8;k++)if(float(b[k])<float(lvl)&&!g.skipX(k))for(int x=ya+((k-ya)&7);x<yb;x+=8){   // 軽量化: その列の Bayer の値が lvl 以上なら薄れても届かない（lv<=lvl）。全画素を回さない   // 区の境目は両側とも薄れて 0 へ（境目の縦の線を出さない。世界の端は薄れない）
    float lv=float(lvl);if(G.sea12){const int lx=x+cx-int(float(z)*WW);const int dl=z>0?lx:1<<20,dr=z+1<G.nz?int(WW)-1-lx:1<<20,dd=std::min(dl,dr);if(dd<WashFade)lv=lv*float(dd)/float(WashFade);}
    if(float(b[k])<lv)row.set(x,c);}
  }
 }
}
// 星船の外殻: 見張りの光（区を横へ往復する縦の帯。暗さの後に Bayer で重ねる）。当たった群れは驚く（決まりは Game::beamStep）
inline void drawBeam(Surface&g,const Game&G,float tm,int cx,int cy){
 if(!G.bfx.beam)return;const float bx=G.beamX()-float(cx);const int half=int(Game::BeamHalf);
 const uint16_t c0=G.sb.layer>=3?rgb565(0x9B,0xF0,0xFF):rgb565(0x81,0xF5,0xDB);const uint16_t v=g.swapped?swap16(c0):c0;
 for(int y=std::max(g.y0,-cy+8);y<g.y1;y++){const float wy=float(y+cy);if(wy>float((ROWS-1)*TILE))break;
  const uint8_t*b=bayRow(g,y);WRow row(g,y);if(row.skip())continue;const int tipw=half*(2+std::min(1.f,wy/float(8*TILE)))/3;   // 上は細く下は広い
  const int xa=std::max(0,int(bx)-tipw),xb=std::min(g.w,int(bx)+tipw);
  for(int x=g.firstX(xa);x<xb;x+=g.stepX()){const int e=std::min(x-(int(bx)-tipw),int(bx)+tipw-1-x),lv=e<6?e/2+1:4;if(b[x&7]<lv)row.set(x,v);}}
 (void)tm;
}
#include "hull_art.h"   // 潜水艇の絵（v3::drawHull は港・工房・海図。v3::drawAlly は潜水中の仲間の小さな艇）。rect・disc の後で読む
inline void drawWorld(Surface&g,View&V,const Game&G,int cx,int cy){
const Col&C=col();const float tm=G.time;Art&A=V.art;
 // 出口の光と浮き縄（絵は光→縄→目印の順）。出口は G.homeExit（連なりの海では出口のある区だけ。画面の近くにあるときだけ描く）
 const uint32_t wt0=d3clock?d3clock():0;const float ex=G.homeExit.x;const bool exitNear=ex>cx-120&&ex<cx+g.w+120;
 if(exitNear){
  if(V.shaftReady){Src sh;sh.px=reinterpret_cast<const uint8_t*>(V.shaft);sh.stride=88;sh.key=0xF81F;blitRegion(g,sh,0,0,88,150,int(ex)-44-cx,-cy);}
  for(int y=0;y<70;y+=6)rect(g,int(ex)+int(std::lround(std::sin(tm*1.5f+y*.08f)*2))-cx,y-cy,1,4,C.c);
  diamond(g,int(ex)+int(std::lround(std::sin(tm*1.5f+5.6f)*2))-cx,74-cy,4,C.g);
 }
 const uint32_t wt1=d3clock?d3clock():0;if(d3clock)worldUs[0]+=wt1-wt0;
 // 逆流（帯の泡の粒）。持っている区の分（絶対の座標へずらす）
 for(int zk=0;zk<2;zk++){const dive3::Seabed*z=zk==0?&G.sb:G.nbOn?&G.nb:nullptr;if(!z)continue;const float zo=G.zoneX(*z);
  for(auto&Cu:z->currents){float ex=Cu.vx,ey=Cu.vy;if(Cu.mode)dive3::curNow(Cu,G.time,ex,ey);
   if(Cu.mode==2){   // 重力の切れた区画（D4）: 粒がゆっくり円を描いて漂う
    const float h=Cu.y1-Cu.y0,w=Cu.x1-Cu.x0;if(zo+Cu.x1<cx-8||zo+Cu.x0>cx+g.w+8)continue;
    for(int i=0;i<std::min(90,24+int(w*h/2600.f));i++){const float a=tm*.7f+float(i)*1.7f,xx=zo+Cu.x0+4.f+std::fmod(float(i*53),std::max(8.f,w-8.f))+std::cos(a)*12.f,yy=Cu.y0+4.f+std::fmod(float(i*37),std::max(8.f,h-8.f))+std::sin(a*1.3f)*12.f;rect(g,int(xx)-cx,int(yy)-cy,1+i%2,1+i%2,i%3?C.s:C.w,A16(.65f));}
    continue;}
   if(ey==0)continue;   // 縦の流れ（熱水の噴出・海溝の下降流・昇降機）: 帯の中を泡が上下へ流れる
   const float h=Cu.y1-Cu.y0,w=Cu.x1-Cu.x0;if(zo+Cu.x1<cx-8||zo+Cu.x0>cx+g.w+8)continue;
   for(int i=0;i<(Cu.mode?std::min(80,20+int(w*h/3000.f)):26);i++){const float q=std::fmod(tm*(70+i%5*18)+i*37,h),yy=ey<0?Cu.y1-q:Cu.y0+q,xx=zo+Cu.x0+4.f+std::fmod(float(i*29),std::max(8.f,w-8.f))+std::sin(tm*3+i)*1.5f;
    rect(g,int(xx)-cx,int(yy)-cy,1+i%2,2+i%3,i%3?C.w:C.s,A16(.6f));}}
  for(auto&Cu:z->currents)for(int i=0;Cu.mode==0&&Cu.vy==0&&i<70;i++){
   float q=std::fmod(tm*(70+i%5*14)+i*53,Cu.x1-Cu.x0),pxx=zo+(Cu.vx<0?Cu.x1-q:Cu.x0+q);int py=int(Cu.y0+6+(i*29)%36);
   if(pxx<cx-8||pxx>cx+g.w)continue;rect(g,int(pxx)-cx,py+int(std::lround(std::sin(tm*3+i)*1.5f))-cy,2+i%3*2,1,i%3?C.s:C.w,i%3?A16(.55f):A16(.7f));}}
 if(d3clock)worldUs[1]+=d3clock()-wt1;
 // 岩（持っている区を並べて描く。連なりの海では隣の区が見える）
 {struct TlClock{uint32_t t0;TlClock():t0(d3clock?d3clock():0){}~TlClock(){if(d3clock)terrTileUs+=d3clock()-t0;}} tlc_;   // 地形のタイルだけの時間（t prof の tl=）
 if(A.terrain&&A.terrain->tiles&&A.terrain->tileCount>=dive3::BANK_SLOT*4){
  for(int zk=0;zk<2;zk++){const dive3::Seabed*z=zk==0?&G.sb:G.nbOn?&G.nb:nullptr;if(!z)continue;
   LayerView L=*A.terrain;L.map=reinterpret_cast<const uint8_t*>(z->tiles.data());const int zb=G.zoneBio(z->zone);
   const dive3::Tint*tl=nullptr,*tr=nullptr;const dive3::Tint&idT=identityTint();
   if(V.tintReady&&G.sea12){   // 隣の区の色替え（境目の数マスで混ぜる）
    auto nbT=[&](int zz)->const dive3::Tint*{if(zz<0||zz>=G.nz)return nullptr;const int b=G.zoneBio(zz);return b>=0?&V.bt[b]:&idT;};
    tl=nbT(z->zone-1);tr=nbT(z->zone+1);if((tl&&tl->ident)&&(tr&&tr->ident))tl=tr=nullptr;
    if(tl&&tl->ident&&(zb<0||V.bt[zb].ident))tl=nullptr;if(tr&&tr->ident&&(zb<0||V.bt[zb].ident))tr=nullptr;}
   bool dg=z->layer>=4;if(!dg)for(auto&o:z->items)if(o.kind==dive3::ObjKind::DunGate){dg=true;break;}   // 入口の建物か、ダンジョンの部屋: 壁の帯は別ファイル
   if(zb>=0&&V.tintReady&&(!V.bt[zb].ident||tl||tr))drawLayerTint(g,L,float(cx)-G.zoneX(*z),float(cy),V.bt[zb],tl,tr,int(WW),A.dunT);
   else if(V.tintReady&&(tl||tr))drawLayerTint(g,L,float(cx)-G.zoneX(*z),float(cy),idT,tl,tr,int(WW),A.dunT);
   else if(dg)drawLayerDun(g,L,A.dunT,float(cx)-G.zoneX(*z),float(cy));
   else drawLayer(g,L,float(cx)-G.zoneX(*z),float(cy));}   // バイオームの色替え   // 見た目の地図は海底から本体で作った RAM の配列（tileset の絵はそのまま使う）
 }else drawTerrainFallback(g,cx,cy);}
 const uint32_t wt3=d3clock?d3clock():0;
 // 世界の外（出口の柱だけ光る）。連なりの海の左右の端は、区 1 の左と区 12 の右だけ
 uint16_t outc=rgb565(0x10,0x1e,0x3a);const float worldW=G.sea12?float(G.nz)*WW:WW;
 rect(g,0,0,g.w,-cy,outc);rect(g,0,int(WH)-cy,g.w,g.h,outc);rect(g,-cx-200,0,200,g.h,outc);rect(g,int(worldW)-cx,0,g.w,g.h,outc);
 if(exitNear&&G.dun<0)drawSurfaceLight(g,tm,cx,cy,G.sea12?int(ex)-TILE+3:2*TILE+3);
 for(int i=0;i<12;i++)rect(g,(G.sea12?int(ex)-TILE+3:2*TILE+3)+i*8+int(std::lround(std::sin(tm*2+i)*2))-cx,-3-(i%3)-cy,6,2,C.w);
 if(d3clock)worldUs[2]+=d3clock()-wt3;
}
// ---- 深さの暗さとライト（計算は include/chaos/darkness.hpp）。画素ごとに 0..16 の暗さを決め、Bayer の網目で暗い色へ置き換える（書き込みだけ・画素を読まない）。
// 行ごとに周りの明るさ（深さ）を 1 回だけ引く。ライトの外・横の外の区間は暗さが一定なので、網目だけで埋める。丸い画面は円の外を飛ばす（circleR=半径）。
// 浅い行（周りが明るい）は何もしない＝浅場は今まで通りの速さ
inline void darkRun(const Surface&g,WRow&row,const uint8_t*b,int xa,int xb,int lvl,uint16_t v){   // b: bayRow の行。1 画素おきの面は偶数の画素だけ
 if(lvl<=0||xb<=xa)return;const int st=g.stepX();xa=g.firstX(xa);
 if(!row.sub){uint16_t*p=row.p;   // ふつうの面: 画素ごとの比べと分かれ道をやめる（網目は 8 画素で繰り返すので、塗る位置 o ごとに 8 画素おきに書く。書く画素は同じ。2026-12-14）
  if(lvl>=16){for(int x=xa;x<xb;x++)p[x]=v;return;}
  for(int o=0;o<8;o++){if(b[o]>=lvl)continue;int x=xa+((o-xa)&7);for(;x<xb;x+=8)p[x]=v;}return;}
 if(lvl>=16){for(int x=xa;x<xb;x+=st)row.set(x,v);return;}
 for(int x=xa;x<xb;x+=st)if(b[x&7]<lvl)row.set(x,v);
}
// ライトの中の行: 画素ごとの暗さ（lt.at と darkLevel）を表引きにする。dxx: 列ごとの楕円の横の距離の 2 乗（1 コマに 1 回）・lv: この行の段ごとの暗さ（行に 1 回）。結果は元の式と同じ
inline void darkLit(const Surface&g,WRow&row,const uint8_t*b,int a0,int a1,const int*dxx,int dy2,uint32_t k,const uint8_t*lv,int full,const uint16_t*vc,uint16_t v){
 for(int x=g.firstX(a0);x<a1;x+=g.stepX()){const uint32_t i=(uint32_t(dxx[x]+dy2)*k)>>16;const int lvl=i>=uint32_t(dive3::DARK_STEPS)?full:lv[i];if(lvl>b[x&7])row.set(x,vc?vc[x>>2]:v);}
}
// 同じ色の 4px 列をまとめて darkRun（遠景の影の行）
inline void darkRunVc(const Surface&g,WRow&row,const uint8_t*b,int xa,int xb,int lvl,const uint16_t*vc){
 if(lvl<=0||xb<=xa)return;
 for(int i=xa>>2;i*4<xb;){int j=i+1;while(j*4<xb&&vc[j]==vc[i])j++;darkRun(g,row,b,std::max(xa,i*4),std::min(xb,j*4),lvl,vc[i]);i=j;}
}
// ライトの行を 3 つの帯に分ける（段は距離の 2 乗の単調な関数なので、左右それぞれ二分探索で境目を引く）: 外（段が DARK_STEPS 以上 = 暗さ full）は darkRun・内（暗さ 0）は何もしない・間だけ画素ごと。
// 暗さは段について単調（lv は段が上がるほど大きい）。iLo: lv[i]>0 になる最初の段。T0/T1: その段・DARK_STEPS になる距離の 2 乗の下限（(d*k)>>16>=i と d>=ceil(i*65536/k) は同じ）
inline void darkLitBand(const Surface&g,WRow&row,const uint8_t*b,int a0,int a1,const int*dxx,int dy2,int lx,uint32_t k,const uint8_t*lv,int iLo,int full,const uint16_t*vc,uint16_t v){
 if(a1<=a0)return;
 if(!k){for(int x=g.firstX(a0);x<a1;x+=g.stepX()){const int lvl=lv[0];if(lvl>b[x&7])row.set(x,vc?vc[x>>2]:v);}return;}   // 光が極端に広い（k=0）: 段は全部 0（元の式と同じ）
 const int T0=int((((uint64_t(iLo))<<16)+k-1)/k)-dy2,T1=int((((uint64_t(dive3::DARK_STEPS))<<16)+k-1)/k)-dy2;   // dxx[x]>=T で段が上がる
 const int mx=std::min(a1,std::max(a0,lx));
 // 左（x が増えると dxx は減る）: dxx>=T1 の間が外・dxx>=T0 の間が間
 int lo=a0,hi=mx;while(lo<hi){int m=(lo+hi)>>1;if(dxx[m]>=T1)lo=m+1;else hi=m;}const int eL=lo;
 hi=mx;while(lo<hi){int m=(lo+hi)>>1;if(dxx[m]>=T0)lo=m+1;else hi=m;}const int mL=lo;
 // 右（x が増えると dxx は増える）: dxx<T0 の間が内・dxx<T1 の間が間
 lo=mx;hi=a1;while(lo<hi){int m=(lo+hi)>>1;if(dxx[m]<T0)lo=m+1;else hi=m;}const int mR=lo;
 hi=a1;while(lo<hi){int m=(lo+hi)>>1;if(dxx[m]<T1)lo=m+1;else hi=m;}const int eR=lo;
 if(vc){darkRunVc(g,row,b,a0,eL,full,vc);darkRunVc(g,row,b,eR,a1,full,vc);}else{darkRun(g,row,b,a0,eL,full,v);darkRun(g,row,b,eR,a1,full,v);}
 const int st=g.stepX();
 for(int pass=0;pass<2;pass++){const int s0=pass?mR:eL,s1=pass?eR:mL;
  if(!row.sub){uint16_t*p=row.p;
   if(vc){for(int x=s0;x<s1;x++)if(lv[(uint32_t(dxx[x]+dy2)*k)>>16]>b[x&7])p[x]=vc[x>>2];}
   else for(int x=s0;x<s1;x++)if(lv[(uint32_t(dxx[x]+dy2)*k)>>16]>b[x&7])p[x]=v;
   continue;}
  for(int x=g.firstX(s0);x<s1;x+=st){const int lvl=lv[(uint32_t(dxx[x]+dy2)*k)>>16];if(lvl>b[x&7])row.set(x,vc?vc[x>>2]:v);}}
}
inline void drawDarkness(Surface&g,const Game&G,int cx,int cy,float tm,int circleR=0,const Scenery*S=nullptr){
 const float dk=G.darkNow();
 if(dive3::ambient16(float(cy+g.h-1),dk)>=16)return;   // 画面の一番下まで明るい（浅場）
 const Diver&d=G.d;dive3::LightTable lt;const float R=G.fx.lightR*G.bfx.light*(1.f+.015f*std::sin(tm*6.f));lt.build(R,G.fx.lightPow);
 const int lx=int(std::lround(d.x))-cx+d.face*10,ly=int(std::lround(d.y))-cy-2,Ri=int(R*1.5f*1.25f),x0=lx-Ri,x1=lx+Ri+1;   // 外の端は 1.5R（後ろ側は楕円で 1.25 倍）
 const int darkBio=G.sea12?G.zoneBio(int(std::floor(clampf(G.d.x/WW,0,float(G.nz)-.01f)))):-1;const bool farTint=S&&S->farOn&&g.w<=FAR_COLS*4;uint16_t vcol[FAR_COLS];const int ncs=(g.w+3)/4;   // vcol: 4px 幅の列ごとの暗い色（遠景の影の所は少し明るい）
 int dxx[FAR_COLS*4];const bool tab=g.w<=FAR_COLS*4;if(tab)for(int x=0;x<g.w;x++){int dx=x-lx;dx=(dx*d.face>0)?dx*3/4:dx*5/4;dxx[x]=dx*dx;}   // 楕円の横の距離の 2 乗（列ごと・1 コマに 1 回）
 uint8_t lv[dive3::DARK_STEPS];int lvAmb=-1,iLo=dive3::DARK_STEPS;
 for(int y=g.y0;y<g.y1;y++){
  const float wy=float(y+cy);if(wy<0)continue;
  const int amb=dive3::ambient16(wy,dk);if(amb>=16)continue;
  dive3::Rgb dc=dive3::darkColor(wy);if(darkBio>=0){const int8_t*da=dive3::biomeDefs()[size_t(darkBio)].darkAdd;const float t=std::min(1.f,std::max(0.f,(wy/float(TILE)-5.f)/float(dive3::SEA_OFF+4)));   // バイオームの暗がりの色（深いほど強く）
   dc.r=uint8_t(std::min(255,std::max(0,dc.r+int(da[0]*t))));dc.g=uint8_t(std::min(255,std::max(0,dc.g+int(da[1]*t))));dc.b=uint8_t(std::min(255,std::max(0,dc.b+int(da[2]*t))));}
  uint16_t v=rgb565(dc.r,dc.g,dc.b);if(g.swapped)v=swap16(v);
  int xa=0,xb=g.w;if(circleR){int dy=y-circleR;int h2=circleR*circleR-dy*dy;if(h2<=0)continue;int hw=int(std::sqrt(float(h2)));xa=circleR-hw;xb=circleR+hw;}
  if(!g.spanClip(y,0,xa,xb))continue;
  WRow row(g,y);if(row.skip())continue;const int dy=y-ly,full=16-amb;
  const uint8_t*b=bayRow(g,y);
  // 遠景の影がある行（かなり暗い所だけ）: 影の所は暗い色を少し明るくする（暗がりが真っ黒の面にならず、遠い岩や塔の形がうっすら残る）。
  // 列は画面の 4px の升で見る（山並みごとの柱のずれ 0〜3px は暗がりでは見分けられないので無視して、行ごとの手間を列の数だけにする）
  if(farTint&&full>=9){
   int act[FAR_RANGES],na=0;for(int k=0;k<FAR_RANGES;k++)if(y<S->bot[k]&&y>=S->minTop[k])act[na++]=k;
   if(na){
    uint16_t vf=S->tintL==3?rgb565(dc.r+9,dc.g+6,dc.b+22):rgb565(dc.r+5,dc.g+10,dc.b+22);if(g.swapped)vf=swap16(vf);
    for(int i=0;i<ncs;i++){bool in=false;for(int a=0;a<na;a++)if(y>=S->top[act[a]][i]){in=true;break;}vcol[i]=in?vf:v;}
    const bool lit=!(dy*dy>=Ri*Ri||x1<=xa||x0>=xb);const int a0=lit?std::max(xa,x0):xb,a1=lit?std::min(xb,x1):xb;
    for(int i=xa>>2;i<ncs&&i*4<xb;){int j=i+1;while(j<ncs&&j*4<xb&&vcol[j]==vcol[i])j++;   // 同じ色の列をまとめて、ライトの外の左右を網目で埋める
     const int s0=std::max(xa,i*4),s1=std::min(xb,j*4);darkRun(g,row,b,s0,std::min(s1,a0),full,vcol[i]);darkRun(g,row,b,std::max(s0,a1),s1,full,vcol[i]);i=j;}
    const int dy2=dy*dy;
    if(tab&&a1>a0){if(lvAmb!=amb){for(int i=0;i<dive3::DARK_STEPS;i++)lv[i]=uint8_t(dive3::darkLevel(amb,lt.v[i]));iLo=0;while(iLo<dive3::DARK_STEPS&&lv[iLo]==0)iLo++;lvAmb=amb;}darkLitBand(g,row,b,a0,a1,dxx,dy2,lx,lt.k,lv,iLo,full,vcol,0);}
    else for(int x=g.firstX(a0);x<a1;x+=g.stepX()){int dx=x-lx;dx=(dx*d.face>0)?dx*3/4:dx*5/4;const int lvl=dive3::darkLevel(amb,lt.at(dx*dx+dy2));if(lvl>b[x&7])row.set(x,vcol[x>>2]);}
    continue;
   }
  }
  if(dy*dy>=Ri*Ri||x1<=xa||x0>=xb){darkRun(g,row,b,xa,xb,full,v);continue;}
  const int a0=std::max(xa,x0),a1=std::min(xb,x1);
  darkRun(g,row,b,xa,a0,full,v);darkRun(g,row,b,a1,xb,full,v);
  const int dy2=dy*dy;
  if(tab&&a1>a0){if(lvAmb!=amb){for(int i=0;i<dive3::DARK_STEPS;i++)lv[i]=uint8_t(dive3::darkLevel(amb,lt.v[i]));iLo=0;while(iLo<dive3::DARK_STEPS&&lv[iLo]==0)iLo++;lvAmb=amb;}darkLitBand(g,row,b,a0,a1,dxx,dy2,lx,lt.k,lv,iLo,full,nullptr,v);}
  else for(int x=g.firstX(a0);x<a1;x+=g.stepX()){int dx=x-lx;dx=(dx*d.face>0)?dx*3/4:dx*5/4;const int lvl=dive3::darkLevel(amb,lt.at(dx*dx+dy2));if(lvl>b[x&7])row.set(x,v);}   // dx: 向いている側へ伸びる楕円（懐中電灯）
 }
}
// 帰還ライン（空気がラインを切った）のとき、出口の向きを画面の端に矢印で示す。cxs,cys=画面の中心・rx,ry=中心から置く位置までの幅・高さ（丸い画面は円）
inline void arrowTri(Surface&g,float x,float y,float dx,float dy,int len,float hw,uint16_t c){
 for(int i=0;i<=len;i++){float w=hw*(1.f-float(i)/len);for(float u=-w;u<=w;u+=1.f)rect(g,int(std::lround(x+dx*i-dy*u))-1,int(std::lround(y+dy*i+dx*u))-1,2,2,c);}
}
inline void drawHomeArrow(Surface&g,View&V,const Game&G,float tm,float cxs,float cys,float rx,float ry,bool round){
 if(G.state!=State::Dive||G.warn<2)return;
 float dx=G.homeDx,dy=G.homeDy,L=hyp(dx,dy);if(L<.01f)return;dx/=L;dy/=L;
 if(G.bfx.compass){const float a=.9f*std::sin(tm*1.7f)+.5f*std::sin(tm*4.3f);const float cs=std::cos(a),sn=std::sin(a);const float nx=dx*cs-dy*sn,ny=dx*sn+dy*cs;dx=nx;dy=ny;}   // 磁石の岩場: 羅針が狂う
 float sc=round?rx:std::min(dx!=0?rx/std::fabs(dx):1e9f,dy!=0?ry/std::fabs(dy):1e9f);
 float x=cxs+dx*sc,y=cys+dy*sc;const bool on=int(tm*6)%2==0;const Col&C=col();
 arrowTri(g,x-dx*8,y-dy*8,dx,dy,18,11.f,C.i);arrowTri(g,x-dx*6,y-dy*6,dx,dy,14,8.f,on?C.w:C.r);arrowTri(g,x-dx*4,y-dy*4,dx,dy,10,5.f,C.r);
 lab(g,V,U_kanki,int(x-dx*30)-10,int(y-dy*30)-6);
}
inline void drawKelp(Surface&g,View&V,float tm,int cx,int cy,bool gate){

 for(auto&k:V.kelp)if(k.gate==gate&&k.x>cx-10&&k.x<cx+g.w+10&&int(k.y)-cy-int(k.h)-4<g.y1&&int(k.y)-cy>=g.y0-4){bool deep=k.deepL||k.y>dive3::deepY();
  for(int j=0;j<int(k.h);j+=2){int sw=int(std::lround(std::sin(tm*1.6f+k.ph+j*.14f)*(j/k.h)*4));
   uint16_t c1=j%6<3?(deep?rgb565(0x2b,0x5f,0x7a):rgb565(0x3f,0x9a,0x5a)):(deep?rgb565(0x41,0x3A,0x72):rgb565(0x23,0x6c,0x4a));
   rect(g,int(k.x)+sw-cx,int(k.y)-j-2-cy,2,2,c1);
   if(j%8==4)rect(g,int(k.x)+sw+(j%16?2:-2)-cx,int(k.y)-j-2-cy,2,1,deep?rgb565(0x8B,0x70,0xBE):rgb565(0x70,0xB9,0x6A));}}
}
inline void drawBubbleShot(Surface&g,const Art&A,const dive3::Shot&s,int cx,int cy,float tm){
 const Col&C=col();int sx=int(std::lround(s.x))-cx,sy=int(std::lround(s.y))-cy;
 if(A.bShot[s.level-1].ok()){spr(g,A.bShot[s.level-1],unsigned(tm*10+s.t*10),sx,sy);return;}
 int r=3+s.level*2+(int(tm*20)%2);
 circ(g,sx,sy,r,s.level==3?C.w:C.s);disc(g,sx,sy,r-1,C.w,A16(.35f));px(g,sx-2,sy-2,C.w);px(g,sx-1,sy-2,C.w);if(s.level==3)diamond(g,sx,sy,3,C.w);
}
// かごの札（絵）。枠が 8 より多いときは札の中ほどを繰り返して左へ伸ばす。xr=右端・yTop=枠の上端。戻りは左端の x（絵が取れないときは -1）
// 状態: 空=cream の枠／一杯=金の枠／あふれる（一杯で入らなかった直後）=赤い枠と草の蓋。入った直後は入った魚の枠が白→金に光る
inline int drawBasketTag(Surface&g,View&V,const Game&G,int xr,int yTop,float tm,int bump=0){
 Art&A=V.art;if(!A.tagOk())return -1;
 const int n=std::max(8,G.cap),extra=(n-8)*8,x0=xr-(98+extra),y=yTop-6+bump;
 const int st=G.overT>0?2:G.used()>=G.cap?1:0;const unsigned fr=st==2?unsigned(tm*10)%2:0u;
 spr(g,A.tag[st][0],fr,x0,y);for(int i=0;i<extra/8;i++)spr(g,A.tag[st][1],fr,x0+31+i*8,y);spr(g,A.tag[st][2],fr,x0+31+extra,y);
 const int sx0=x0+31,cy=yTop+5+bump;int slot=0,last=0;
 for(auto&c:G.cargo){last=slot;spr(g,A.chip[c.kind],0,sx0+slot*8,cy);slot+=SP[c.kind].slots;}
 for(int i=slot;i<n;i++)spr(g,(i<slot+G.pending&&(int(tm*12)%2))?A.slotP:A.slot,0,sx0+i*8,cy);
 if(G.fillT>0&&!G.cargo.empty()){int ns=SP[G.cargo.back().kind].slots;spr(g,A.fill[ns==1?0:ns==2?1:2],G.fillT>.15f?0u:1u,sx0+last*8-1,cy-1);}
 return x0;
}
// ---- 仲間の艇・爆雷・群れの塊（暗さの後。艇の小さな灯りは暗がりで見える）
inline uint32_t hash32(uint32_t a,uint32_t b){uint32_t h=a*2654435761u^(b+0x9e3779b9u)*40503u;h^=h>>15;h*=0x2c1b3c6du;h^=h>>12;return h;}
inline void drawAllies(Surface&g,View&V,const Game&G,int cx,int cy,float tm){
 const Col&C=col();const Art&A=V.art;auto SX=[&](float wx){return int(std::lround(wx))-cx;};auto SY=[&](float wy){return int(std::lround(wy))-cy;};
 const float rm=G.fx.ally.rangeMul;
 for(auto&m:G.mines){const int x=SX(m.x),y=SY(m.y);if(x<-12||y<-12||x>g.w+12||y>g.h+12)continue;
  const bool burn=m.fuse>=0.f,bl=burn?(int(tm*26)&1):(int(tm*2.f+m.x*.01f)&1);
  disc(g,x,y,6,C.i);disc(g,x,y,5,rgb565(0x8a,0x9a,0xb0));disc(g,x,y,3,rgb565(0x5a,0x68,0x7c));rect(g,x-1,y-9,2,3,C.w);rect(g,x-1,y+6,2,3,C.w);rect(g,x-9,y-1,3,2,C.w);rect(g,x+6,y-1,3,2,C.w);
  rect(g,x-1,y-1,3,3,bl?C.r:C.w);if(burn)circ(g,x,y,8+int(tm*40)%6,C.r,2,tm*10);}
 for(size_t i=0;i<G.allies.size();i++){const dive3::Ally&a=G.allies[i];const int x=SX(a.x),y=SY(a.y);if(x<-40||y<-40||x>g.w+40||y>g.h+40)continue;
  const float dk=G.allyDark(a);
  if(G.fx.ally.lightR>0&&dk>.05f)disc(g,x,y,int(G.fx.ally.lightR*(.7f+.3f*dk)),C.g,2,true);   // 暗い所では艇の小さな灯りが見える
  else if(dk>.05f)disc(g,x,y,12,C.g,2,true);
  if(a.type==4&&a.mode==1){const float k=std::fmod(a.beam,2.6f)/1.6f;const int r=int(std::lround(dive3::ALLY_RNG[4]*rm*(1.f-k*.9f)));circ(g,x,y,std::max(6,r),C.g,3,tm*20,A16(.7f*(1-k*.5f)));disc(g,x,y,10,C.g,3,true);}   // 光の脈: 外から中へ縮む輪
  if(a.type==5&&a.mode==2){const int bx=SX(a.px),by=SY(a.py);const float k=clampf(a.beam/.7f,0,1);
   for(int yy=y+6;yy<by+8;yy+=2){const float t=float(yy-(y+6))/float(std::max(1,by+8-(y+6)));const int hw=int(2+t*(26.f*std::sqrt(rm))*(.6f+.4f*k));rect(g,x-hw,yy,hw*2+1,1,C.s,A16(.18f+.1f*k));}
   rect(g,x-1,y+6,3,std::max(1,by-y),C.w,A16(.5f));}   // 光線: 艇から群れへ広がる円錐
  if(a.type==1&&a.mode==2){for(int j=0;j<7;j++){const int nx=x+a.dir*(13+j),ny=y-7+j*3;px(g,nx,ny,C.s);px(g,nx+a.dir,ny,C.s);if(j&1)px(g,nx,ny+1,C.w);}}   // 網
  drawAlly(g,a.type,a.face,x,y,tm,float(i)*1.7f);}
 for(auto&c:G.clumps){const float k=c.t/c.max;const int x=SX(c.x),y=SY(c.y-k*16.f);const int mag=std::min(4,int(std::log10(double(std::max<uint64_t>(1,c.n)))));const int rad=9+mag*3,icons=std::min(10,3+mag*2);
  disc(g,x,y,rad+5,C.s,2,true);const unsigned al=std::max(1u,A16(1.f-k*k));
  for(int q=0;q<icons;q++){const uint32_t h=hash32(uint32_t(q),uint32_t(c.n));const int dx=int(h%uint32_t(rad*3+1))-rad*3/2,dy=int((h>>10)%uint32_t(rad+1))-rad/2+(((int(tm*8)+q)%6)<3?0:1);
   if(dx*dx/6+dy*dy>rad*rad/2+8)continue;if(A.fi[c.kind].ok())spr(g,A.fi[c.kind],unsigned(tm*8+q),x+dx,y+dy,(h&1u)!=0,0,.6f,.6f,al);else rect(g,x+dx,y+dy,3,2,C.t,al);}}
}
// 全部（世界→HUD→文字）。cam は G.cam（潜水士を中央）。揺れは V の乱数
// 取った数（画面の魚の数 × 群れ倍率）。増えるたびに字が大きく弾み、勢いよく数が追いつく。単位の字（K M B T）は 5x7
inline void drawCountHud(Surface&g,View&V,const Game&G,float tm,int x,int y){
 const uint64_t n=uint64_t(G.shownCount+.5);if(n==0&&G.cargo.empty())return;const Col&C=col();const bool bump=G.countBump>0.f;
 char b[16];dive3::fmtCount(n,b,sizeof b);int nd=0;char unit=0;for(int i=0;b[i];i++){if(b[i]>='A'&&b[i]<='Z')unit=b[i];else nd++;}char dg[16];int m=0;for(int i=0;b[i];i++)if(!(b[i]>='A'&&b[i]<='Z'))dg[m++]=b[i];dg[m]=0;
 const int adv=bump?12:7,w=nd*adv+(unit?8:0)+16;
 panel(g,x,y,w+4,bump?20:16,bump?C.g:C.c,.9f);const Ref&chip=V.art.chip[0];if(chip.ok())spr(g,chip,0,x+8,y+(bump?10:8));else diamond(g,x+8,y+8,3,C.s);
 const int ex=num(g,V,dg,x+16,y+(bump?4:1),bump?'g':'w',0,bump);if(unit){const char u[2]={unit,0};text5(g,ex+1,y+(bump?8:3),u,C.g);}
}
void drawHud(Surface&g,View&V,const Game&G,float tm);
void drawResult(Surface&g,View&V,const Game&G,float tm);
// 世界から赤い縁まで（HUD・結果の手前）。丸い画面（dive3_round.h）も同じ物を 346x346 の面へ描く
// 段ごとの描く時間（実機の t prof）。d3clock を板が入れたときだけ測る
struct D3Mark{D3Prof*p;uint32_t t=0;int i=0;explicit D3Mark(D3Prof&pp):p(&pp){}void m(){if(!d3clock)return;uint32_t now=d3clock();if(i>0)p->us[i-1]+=now-t;t=now;++i;}};
// 描き終えた帯の作業場の計測を d3prof へ足して 0 に戻す（全部の描き手が描き終えてから 1 つのスレッドで呼ぶ）
inline void mergeProf(BandCtx&bc){d3prof.add(bc.prof);bc.prof.clear();}
// ---- 帯ごとの描画（CoreS3: 画面を横長の帯に分け、1 本を DMA で送りながら次の帯を描く）
// 1 コマに 1 回だけ進める状態（揺れの乱数 V.frand・世界の束ね・海藻の作り直し）は beginDiveFrame に分けてある。
// 使い方: beginDiveFrame(V,G) を 1 コマに 1 回呼び、そのあと帯を 1 本ずつ drawDiveBand（帯は順不同でよい。1 本ずつ全部描くと drawDive と 1 画素も違わない）
// 2 つのコアで別々の帯を同時に描くとき: beginDiveFrame を 1 つのコアで呼び終えてから、コアごとに別の BandCtx を渡して drawDiveBand を呼ぶ。描く間は V・G・世界（bindWorld）を誰も書かない。
//   描く途中にグローバルや V へ書く物はない（遠景の柱・揺れの乱数・世界の束ね・色替えの表は beginDiveFrame が先に作る。船内の光・計測・捨て場は BandCtx）。両方が描き終えてから次のコマの準備（beginDiveFrame・update）
// w・h: 描く面全体の幅・高さ（帯でなく画面全体。遠景の計算に使う）
inline void beginDiveFrame(View&V,const Game&G,int w=SW,int h=SH){
 (void)col();(void)identityTint();   // 関数内 static は初めて呼ぶときに作られる。描く間に（2 つのコアが同時に）初めて呼ばないよう先に作る
 G.bindWorld();if(V.kelpFor!=&G.sb||V.kelpSerial!=G.zoneSerial){V.init();V.kelpFor=&G.sb;V.kelpSerial=G.zoneSerial;}   // 海底・持っている区が変わったら、海底から決まる飾り（海藻）を作り直す
 int shx=0,shy=0;if(G.shake>0){shx=int((V.frand()-.5f)*2*G.shake);shy=int((V.frand()-.5f)*2*G.shake);}
 V.fcx=int(std::lround(G.cam.x))+shx;V.fcy=int(std::lround(G.cam.y))+shy;
 if(G.dun<0)prepareFar(V.sc,G,V.fcx,V.fcy,w,h);   // 遠景の画面全体の計算は 1 コマに 1 回（船内は遠景を描かない・前の値のまま）
}
// 世界から赤い縁まで。面 g の帯（g.y0..g.y1）だけを描く。beginDiveFrame の後に呼ぶ
inline Pt drawSceneBand(Surface&g,View&V,BandCtx&bc,const Game&G,bool border){
 D3Mark PM(bc.prof);PM.m();
const Col&C=col();const float tm=G.time;const Diver&d=G.d;Art&A=V.art;
 const int cx=V.fcx,cy=V.fcy;
 auto SX=[&](float wx){return int(std::lround(wx))-cx;};auto SY=[&](float wy){return int(std::lround(wy))-cy;};
 float deep=clampf((d.y-(dive3::SEA_OFF+7)*TILE)/130.f,0,1);
 // 奥の海は 1 枚。深さで下へずらす（半透明の重ねは使わない）
 {int sw_=A.sea?A.sea->w-g.w:80,sh_=A.sea?A.sea->h-g.h:320;const float wwAll=G.sea12?float(G.nz)*WW:WW;// 2 画素ずつずらす: 奥の海の絵は市松の網目で色をぼかしている。1 画素ずれると網目の明暗が入れ替わり、泳ぐと 1 コマごとに背景全体が明滅して見えた（2026-12-13 両機種。利用者の報告）
  auto even=[](float v,int m){int q=2*int(std::lround(v*float(m)*.5f));return q>m?q-2:q;};
  int bx=-even(clampf(G.cam.x/(wwAll-g.w),0,1),sw_),by=-even(clampf(G.cam.y/(WH-g.h),0,1),sh_);
  if(G.dun>=0){drawShipBack(g,V.sc,bc.ship,G,tm,cx,cy);}   // 船内: 海の背景でなく、船体の奥の壁（視差つき。素材が無くても壁と肋材は出る）
  else if(A.sea){Src s=layerSrc(*A.sea);s.opaque=true;
   if(!(V.lite&View::LiteFar)&&V.sc.seaNg>0&&V.sc.seaNg*32>=g.w&&V.sc.seaH==g.h){   // 遠景の柱が後で上塗りする行は描かない（32px の組ごと。行は beginDiveFrame の prepareFar が決める。絵は同じ。2026-12-14）
    const int ng=V.sc.seaNg;std::bitset<480> some;for(int k=0;k<ng;k++)some|=V.sc.seaCov[k];   // some: どれかの組で描かない行。それ以外の行は全幅で写す（細い写しは行ごとの手間が増える）
    const int ya=std::max(0,g.y0),yb=std::min(g.h,g.y1);
    for(int y=ya;y<yb;){const bool sk=some[size_t(y)];int e=y+1;while(e<yb&&some[size_t(e)]==sk)++e;
     if(!sk)blitRegion(g,s,-bx,y-by,g.w,e-y,0,y);
     else for(int k=0;k<ng;){const auto&ck=V.sc.seaCov[k];   // この行の帯 [y,e) を組ごとに: 描かない行を除いた続きを写す（同じ形の隣の組はつなげる）
      int m=k+1;while(m<ng&&V.sc.seaCov[m]==ck)++m;const int X0=k*32,X1=std::min(g.w,m*32);
      for(int r=y;r<e;){const bool c=ck[size_t(r)];int q=r+1;while(q<e&&ck[size_t(q)]==c)++q;if(!c)blitRegion(g,s,X0-bx,r-by,X1-X0,q-r,X0,r);r=q;}
      k=m;}
     y=e;}}
   else blitRegion(g,s,0,0,A.sea->w,A.sea->h,bx,by);}else vGradient(g,g.full(),rgb565(0x0e,0x2a,0x52),rgb565(0x04,0x0a,0x20));}
 PM.m();   // 0 奥の海
 // 奥行き: 遠景の山並みと影（視差）→ 遠くの群れ → 水面からの光の筋。どれも地形の下
 if(G.dun<0){if(!(V.lite&View::LiteFar)){drawFar(g,V.sc,G,tm,cx,cy);drawFarLife(g,V.sc,G,tm,cx,cy);}if(!(V.lite&View::LiteShafts))drawShafts(g,G,tm,cx,cy);}   // 船内は海の景色・光の筋を描かない
 PM.m();   // 1 遠景
 drawJelly(g,G,tm,cx,cy,false);
 if(!(V.lite&View::LiteWash))drawWash(g,G,cx,cy,g.w>400?g.w/2:0);   // バイオームの水の色
 PM.m();   // 2 水の色
 drawWorld(g,V,G,cx,cy);PM.m();   // 3 地形
  drawDunBack(g,V.art.dun,G,tm,cx,cy);
 if(!(V.lite&View::LiteDeco)){drawDeco(g,V.sc,G,tm,cx,cy,false);   // 床と天井の飾り（光らない物）・床から立つ泡
  drawKelp(g,V,tm,cx,cy,false);}
 if(!(V.lite&View::LiteDrift))drawSnow(g,G,tm,cx,cy);PM.m();   // 4 飾り・海藻
 // 魚（星の魚は暗い所でも見えるよう、暗さの後で描く）→ 暗さ → 光る物（星灯標・星のかけら・星の魚）。暗さはライト（潜水士の周り）の外を暗くする
 for(auto&f:G.fish)if(f.kind!=Star)drawFish(g,V,G,f,cx,cy,tm);
 if(G.dun>=0)shipPoolsSave(g,V.sc,bc.ship,tm,cx,cy);else bc.ship.npool=0;   // 非常灯の周りの画素を、暗さの前に取っておく
 PM.m();   // 5 魚
 drawDarkness(g,G,cx,cy,tm,g.w>400?g.w/2:0,&V.sc);
 if(G.dun>=0){shipPoolsRestore(g,V.sc,bc.ship,tm);drawShipGlow(g,bc.ship,G,tm,cx,cy);}else drawGateRims(g,G,tm,cx,cy);   // 船内: 非常灯の明かりと奥の光／海: 入口の船体の縁光
 PM.m();   // 6 暗さ
 // 暗がりでも見える景色: 光る結晶・茸・苔・星船の光る六角、遠い回路の光、夜光の粒と遠くの目
 drawDunGlow(g,V.art.dun,G,tm,cx,cy);if(G.dun<0&&!(V.lite&View::LiteFar))drawFarLights(g,V.sc,G,tm,cx,cy);if(!(V.lite&View::LiteDeco))drawDeco(g,V.sc,G,tm,cx,cy,true);drawJelly(g,G,tm,cx,cy,true);drawDarkLife(g,G,tm,cx,cy);drawBeam(g,G,tm,cx,cy);
 PM.m();   // 7 光る物
 // 星灯標（空気だまり）
 for(auto&b:G.beacons){int bx=SX(b.x),by=SY(b.y);if(by-160>=g.y1||by+40<g.y0)continue;   // 帯の外（絵・光は by-34 を中心に ±80px 以内）
  if(b.on){glow(g,bx,by-61,26+int(std::lround(std::sin(tm*3)*2)),C.s,.09f);spr(g,A.beaconOn,unsigned(int(tm*6))%4,bx,by-34);}
  else{if(!spr(g,A.beaconOff,0,bx,by-34))rect(g,bx-4,by-60,8,26,rgb565(0x60,0x70,0x80));if(int(tm*2)%2)circ(g,bx,by-61,12,C.w,3,tm*10,A16(.5f));}}
 // 星灯標（区 3・6・9。灯すと海に記録される）: 空気の灯標の絵に、金の光と浮かぶ星を足す。暗がりでも見えるよう暗さの後で描く
 for(auto&l:G.lamps){int bx=SX(l.x),by=SY(l.y);if(bx<-60||bx>g.w+60||by-200>=g.y1||by+40<g.y0)continue;   // 帯の外（星・光は by-98 を中心に ±50px 以内）
  const float pulse=std::sin(tm*3+l.x);
  if(l.on){glow(g,bx,by-61,40+int(std::lround(pulse*3)),C.g,.11f);spr(g,A.beaconOn,unsigned(int(tm*6))%4,bx,by-34);}
  else{if(!spr(g,A.beaconOff,0,bx,by-34))rect(g,bx-4,by-60,8,26,rgb565(0x60,0x70,0x80));if(int(tm*2)%2)circ(g,bx,by-61,14,C.g,3,tm*10,A16(.6f));}
  const int sy=by-98+int(std::lround(std::sin(tm*2+l.x)*3));diamond(g,bx,sy,l.on?7:5,l.on?C.g:rgb565(0x8a,0x7a,0x4a));if(l.on)diamond(g,bx,sy,3,C.w);
  rect(g,bx-12,by-3,25,3,l.on?C.g:rgb565(0x8a,0x7a,0x4a));}   // 台座の金の帯
 // 星のかけら
 for(auto&s:G.shards)if(!s.got){int y=SY(s.y)+int(std::lround(std::sin(s.t*3)*2)),x=SX(s.x);if(y-10>=g.y1||y+6<g.y0)continue;diamond(g,x,y,3,C.s);px(g,x-1,y-1,C.w);if(int(s.t*2)%5==0)px(g,x+3,y-4,C.w);}
 for(auto&f:G.fish)if(f.kind==Star)drawFish(g,V,G,f,cx,cy,tm);
 drawAllies(g,V,G,cx,cy,tm);   // 仲間の艇・爆雷・群れの塊
 // 狙いの輪（必要な大きさ＝破線／今の泡＝実線）
 const bool artC=d.aimOn&&d.aim.t>=T.tapMs&&d.fireT<=0&&A.charge.ok()&&A.bubblesOk();
 if(d.aimOn&&d.aim.f&&!d.aim.free){
  const Aim&a=d.aim;const Fish&f=*a.f;int need=int(T.ringR[SP[f.kind].size]),fx=SX(f.x),fy=SY(f.y);
  circ(g,fx,fy,need+3,C.w,3,tm*14);
  if(a.t>=T.tapMs||a.mode==AimMode::Auto){
   int lv=a.mode==AimMode::Auto?a.level:G.levelFor(a.t);float tt=a.mode==AimMode::Auto?1.f:clampf((a.t-G.lvAt(lv))/((lv<3?G.lvAt(lv+1):G.ovr())-G.lvAt(lv)),0,1);int r=int(std::lround(T.ringR[lv]+3+tt*3));
   bool perfect=a.mode==AimMode::Hold&&lv==SP[f.kind].size&&a.t-G.lvAt(lv)<=T.perfectWin;
   circ(g,fx,fy,r,perfect?C.w:lv<SP[f.kind].size?C.t:C.g);
   if(perfect){circ(g,fx,fy,r+1,C.g);static const int U4[4][2]={{1,0},{-1,0},{0,1},{0,-1}};for(auto&u:U4)rect(g,int(std::lround(fx+u[0]*(r+4)))-(u[0]?1:0),int(std::lround(fy+u[1]*(r+4)))-(u[1]?1:0),u[0]?3:1,u[1]?3:1,C.w);}
   if(a.mode==AimMode::Hold&&lv>=2)circ(g,fx,fy,int(T.area[lv]*G.fx.areaMul),C.g,2,-tm*10,A16(.5f));   // まとめ捕りの範囲
   if(!artC){int hx=SX(d.x+d.face*32),hy=SY(d.y-2);circ(g,hx,hy,2+lv*2+(int(tm*16)%2),C.s);px(g,hx,hy,C.w);}   // 手先の泡は絵（drawDiver）
   if(a.t>G.ovr()-.45f&&(int(tm*20)%2))circ(g,fx,fy,r+2,C.r);
  }
 }
 if(d.aimOn&&d.aim.free){
  const Aim&a=d.aim;int lv=G.levelFor(a.t);float L=hyp(a.dx,a.dy);if(L==0)L=1;float ux=a.dx/L,uy=a.dy/L;
  int hx=SX(d.x+ux*24),hy=SY(d.y+uy*14-2);float R=T.reach[lv]*G.fx.reachMul;bool just=a.t-G.lvAt(lv)<=T.perfectWin&&lv>=2;
  bool lensOn=false;float ex=hx+ux*R,ey=hy+uy*R;   // lens: 結晶の照準器（D6）。あれば直線でなく、壁で跳ね返る道（G.shotPath）を点線で描く
  if(G.fx.lens){dive3::Pt pts[64];const int np=G.shotPath(a.dx,a.dy,lv,pts,64);
   if(np>=2){lensOn=true;const uint16_t c1=just?C.w:C.g,c2=just?C.w:rgb565(255,246,176);bool bounced=false;float pdx=0,pdy=0;const float o=std::fmod(tm*40,8.f);float run=0;
    for(int i=1;i<np;i++){const float x0=float(SX(pts[i-1].x)),y0=float(SY(pts[i-1].y)),x1=float(SX(pts[i].x)),y1=float(SY(pts[i].y));const float L=hyp(x1-x0,y1-y0);if(L<.5f)continue;const float ddx=(x1-x0)/L,ddy=(y1-y0)/L;
     if(i>1&&ddx*pdx+ddy*pdy<.97f){bounced=true;const int bx=int(std::lround(x0)),by=int(std::lround(y0));circ(g,bx,by,3,C.w);px(g,bx,by,C.w);}   // 跳ね返り点に小さな輪
     pdx=ddx;pdy=ddy;
     for(float s2=o;s2<L;s2+=8){if(!bounced&&run+s2<14)continue;rect(g,int(std::lround(x0+ddx*s2)),int(std::lround(y0+ddy*s2)),2,2,bounced?c2:c1);}
     run+=L;ex=x1;ey=y1;}}}
  if(!lensOn){for(float q=14+std::fmod(tm*40,8.f);q<R;q+=8){int ps=q>R-16?2:1;rect(g,int(std::lround(hx+ux*q)),int(std::lround(hy+uy*q)),ps,ps,just?C.w:C.g);}}
  if(!artC){int r=3+lv*2+(int(tm*16)%2);int bx=int(std::lround(hx+ux*8)),by=int(std::lround(hy+uy*8));disc(g,bx,by,r,C.s,A16(.3f));circ(g,bx,by,r,just?C.w:C.s);if(just)circ(g,bx,by,r+2,C.g);
   if(a.t>G.ovr()-.45f&&(int(tm*20)%2))circ(g,bx,by,r+3,C.r);}   // 手先の泡・ぴったり・ため過ぎは絵（drawDiver）
  if(lv>=2)circ(g,lensOn?int(std::lround(ex)):SX(d.x+ux*R),lensOn?int(std::lround(ey)):SY(d.y+uy*R),int(T.area[lv]*G.fx.areaMul),C.g,2,-tm*10,A16(.55f));
 }
 // 行き先の点線
 if(!d.path.empty()&&d.hasTgt&&G.state==State::Dive&&!d.aimOn){
  float px_=d.x,py_=d.y,o=std::fmod(tm*30,8.f);
  for(auto&wp:d.path){float L=hyp(wp.x-px_,wp.y-py_);for(float s=o;s<L;s+=8)px(g,int(std::lround(px_+(wp.x-px_)*s/L))-cx,int(std::lround(py_+(wp.y-py_)*s/L))-cy,C.w,A16(.55f));o=0;px_=wp.x;py_=wp.y;}
  int tx=SX(d.tgt.x),ty=SY(d.tgt.y);static const int U4[4][2]={{-1,-1},{1,-1},{-1,1},{1,1}};
  for(auto&u:U4){px(g,tx+u[0]*5,ty+u[1]*5,C.w);px(g,tx+u[0]*4,ty+u[1]*5,C.w);px(g,tx+u[0]*5,ty+u[1]*4,C.w);}
 }
 PM.m();   // 8 灯標・星の魚・仲間・狙い
 drawDiver(g,V,G,cx,cy,tm);PM.m();   // 9 潜水士
 if(!(V.lite&View::LiteDeco))drawKelp(g,V,tm,cx,cy,true);PM.m();   // 10 手前の海藻
 for(auto&s:G.shotsLive)drawBubbleShot(g,A,s,cx,cy,tm);
 // 粒
 for(auto&p:G.parts){float k=p.life/p.max;int x=SX(p.x),y=SY(p.y);
  switch(p.k){
   case PK::Bub:if(p.r<=1)px(g,int(p.x)-cx,int(p.y)-cy,C.w,A16(.8f));else circ(g,x,y,int(p.r),C.w,0,0,k>.7f?A16(.4f):A16(.85f));break;
   case PK::Spark:{int r=k>.6f?1:int(p.r);rect(g,int(p.x)-cx,int(p.y)-cy,r,r,colOf(p.col));break;}
   case PK::Ring:circ(g,x,y,int(std::lround(p.r0+(p.r1-p.r0)*(1-(1-k)*(1-k)))),colOf(p.col),k>.5f?2.f:0.f);break;
   case PK::Pop:{int sz=int(p.r);if(A.bPop[sz].ok())spr(g,A.bPop[sz],unsigned(std::min(3,int(k*4))),x,y);   // 弾ける 4 コマ
    else circ(g,x,y,int(std::lround(p.r0+(p.r1-p.r0)*(1-(1-k)*(1-k)))),colOf(p.col),k>.5f?2.f:0.f);break;}
   case PK::Ink:if(A.ink.ok()){   // 墨: 大きな雲（最初の 1 つ）は 4 コマで広がって薄れる・ほかは小さい雲を薄れさせる
     if(p.r>=5)spr(g,A.ink,unsigned(std::min(3,int(k*4))),x,y);else spr(g,A.ink,0u,x,y,false,0,1,1,std::max(1u,A16(.8f*(1-k))));}
    else disc(g,x,y,int(std::lround(p.r+std::round(k*4))),C.i,A16(.7f*(1-k)));break;}}
 // 星霞の粒（深部）
 if(deep>0&&!(V.lite&View::LiteDrift))for(int i=0;i<40;i++){float xx=std::fmod(std::fmod(i*97+tm*(3+i%4),float(g.w))+g.w,float(g.w)),yy=std::fmod(std::fmod(i*61-tm*(5+i%3),float(g.h))+g.h,float(g.h));
  int sz=1+(i%7==0);rect(g,int(xx),int(yy),sz,sz,i%3?rgb565(0x8B,0x70,0xBE):C.s,A16(.7f*deep));}
 for(auto&p:G.pops)if(!p.screen)drawPop(g,V,p,p.x-cx,p.y-cy);
 if(G.flash>0)rect(g,0,0,g.w,g.h,C.w,std::min(16u,A16(G.flash*.7f)));
 if(border&&G.warn&&G.state==State::Dive){float a2=(G.warn==2?.28f:.14f)*(.6f+.4f*std::sin(tm*(G.warn==2?10:5)));unsigned a=A16(a2);
  rect(g,0,0,SW,3,C.r,a);rect(g,0,SH-3,SW,3,C.r,a);rect(g,0,0,3,SH,C.r,a);rect(g,SW-3,0,3,SH,C.r,a);}
 PM.m();if(d3clock&&g.y0==0)++bc.prof.n;   // 11 粒・霞（コマ数は最初の帯だけで数える）
 return {float(cx),float(cy)};
}
inline Pt drawScene(Surface&g,View&V,const Game&G,bool border){beginDiveFrame(V,G,g.w,g.h);const Pt r=drawSceneBand(g,V,V.bc0,G,border);if(d3clock)mergeProf(V.bc0);return r;}
// 面 g の帯だけを描く（beginDiveFrame の後）。全部の帯を描くと drawDive と同じ絵になる
inline void drawDiveBandWith(Surface&g,View&V,BandCtx&bc,const Game&G){
const Col&C=col();const float tm=G.time;const Diver&d=G.d;Art&A=V.art;
 Pt c0=drawSceneBand(g,V,bc,G,true);int cx=int(c0.x),cy=int(c0.y);
 auto SX=[&](float wx){return int(std::lround(wx))-cx;};auto SY=[&](float wy){return int(std::lround(wy))-cy;};
 if(G.state==State::Dive||G.state==State::Surface||G.state==State::Rescue||G.state==State::Auto)drawHud(g,V,G,tm);
 if(G.state==State::Dive||G.state==State::Auto)drawDunHud(g,V.art.dun,G);
 drawHomeArrow(g,V,G,tm,160,120,128,88,false);
 for(auto&p:G.pops)if(p.screen)drawPop(g,V,p,p.sx,p.sy);
 for(auto&r:G.ripples)circ(g,int(r.x),int(r.y),int(3+r.t*50),C.w,0,0,r.t>.18f?A16(.4f):16u);
 if(G.state==State::Rescue){spr(g,A.uki,unsigned(int(tm*8))%4,SX(d.x)+26,SY(d.y)-34+std::sin(tm*6)*2);panel(g,96,100,128,26,C.r);lab(g,V,U_rescue,160,104,1);}
 if(G.state==State::Auto){panel(g,84,92,152,44,C.g);lab(g,V,U_auto,160,99,1);{char b[16];fmtII(b,sizeof b,G.autoKept,G.autoKept+G.autoLost);num(g,V,b,160,116,'g',1);}   // 自動帰還: 持ち帰る数/かごの数
  for(int i=0;i<5;i++)rect(g,SX(d.x)-d.face*(30+i*7)-2,SY(d.y)+int(std::lround(std::sin(tm*20+i)*3)),4,2,i&1?C.g:C.w,A16(.9f-i*.15f));}   // 推進器の炎
 if(G.state==State::Surface){rect(g,0,0,SW,SH,C.w,std::min(16u,A16(clampf(G.endT/1.5f,0,1)*.85f)));lab(g,V,U_kikan,160,104,1);}
 if(G.state==State::Result)drawResult(g,V,G,tm);
}
// 帯の指定つき: band は画面全体（高さ band.h）のうち y0..y1 の行だけを持つ面（px は y0 の行の先頭）。band の y0・y1 をここで決める
inline void drawDiveBand(Surface&g,View&V,const Game&G){drawDiveBandWith(g,V,V.bc0,G);if(d3clock)mergeProf(V.bc0);}   // 1 つの描き手（V.bc0）で描く。計測はすぐ d3prof へ
inline void drawDiveBand(Surface&band,View&V,const Game&G,int y0,int y1){band.y0=y0;band.y1=y1;drawDiveBandWith(band,V,V.bc0,G);if(d3clock)mergeProf(V.bc0);}
// 2 つのコアが別々の帯を同時に描くとき。bc は描き手（コア）ごとに別の物。帯の外の row() の捨て場も bc のもの（bc.scratch.stray が 0 であること）。計測は bc.prof（描き終えてから mergeProf）
inline void drawDiveBand(Surface&band,View&V,const Game&G,int y0,int y1,BandCtx&bc){band.y0=y0;band.y1=y1;band.scr=&bc.scratch;drawDiveBandWith(band,V,bc,G);}
// 全画面（今までどおり）。1 コマに 1 回の準備 + 画面全体を 1 本の帯として描く
inline void drawDive(Surface&g,View&V,const Game&G){beginDiveFrame(V,G,g.w,g.h);drawDiveBand(g,V,G);}
// ---- HUD（深さ・潮・空気の帯・かご・売値・連鎖・浮上）
inline void drawHud(Surface&g,View&V,const Game&G,float tm){
const Col&C=col();const Diver&d=G.d;int warn=G.warn;
 panel(g,24,4,34,18,C.c);{char b[16];fmtI(b,sizeof b,"",int(d.y/TILE*5+6),"m");num(g,V,b,54,5,'w',2);}
 panel(g,62,4,50,18,C.c);lab(g,V,d.y>dive3::deepY()?U_tide_haze:U_tide,87,5,1);
 if(G.sea12){panel(g,116,4,40,18,C.c);char b[12];fmtII(b,sizeof b,G.sb.zone+1,G.nz);num(g,V,b,136,5,'w',1);}   // 連なりの海: いまの区 / 区の数
 // 空気の帯（下から帰りの斜線）
 {const int X=5,Y=22,H=198,W=12;panel(g,X,Y,W+2,H+2,warn?C.r:C.c,.92f);
  int ah=int(std::lround(H*clampf(G.air/G.fx.airMax,0,1))),nh=std::min(H,int(std::lround(H*G.need/G.fx.airMax)));
  rect(g,X+1,Y+1+H-ah,W,ah,warn==2?C.r:C.t);rect(g,X+1,Y+1+H-ah,W,1,C.w,A16(.55f));rect(g,X+2,Y+1+H-ah,2,std::min(ah,40),C.w,A16(.55f));
  {Rect clip=Rect::intersect({X+1,Y+1+H-nh,W,nh},g.bounds());Surface sub=g.view(clip);
   if(!clip.empty()){rect(sub,0,0,clip.w,clip.h,C.i,A16(.72f));
    for(int i=-W;i<nh+W;i+=5)for(int j=0;j<W;j++)rect(sub,j,(Y+H-i-j+(warn?(int(tm*6)%5):0))-clip.y,1,2,warn?C.r:C.g);}}
  for(int i=1;i<10;i++)rect(g,X+1,Y+1+int(std::lround(H*i/10.f)),3,1,C.i,A16(.5f));
  {const int ly=Y+1+H-nh;const uint16_t lc=warn==2?C.r:C.g;   // 帰還ライン: 帰りに要る空気の高さ（距離・かご・装備で動く）。バーの外へはみ出す太い線と「帰還」の札
   rect(g,X-3,ly-1,W+8,1,C.i);rect(g,X-3,ly,W+8,2,lc);rect(g,X-3,ly+2,W+8,1,C.i);rect(g,X-3,ly-3,3,7,lc);
   lab(g,V,U_kanki,X+W+5,ly-6);}
  if(warn&&(int(tm*4)%2)){int yy=Y+H-nh-20;for(int i=0;i<9;i++)rect(g,22+8-i,yy+i,i*2+1,1,C.r);rect(g,30,yy+3,1,3,C.w);rect(g,30,yy+7,1,1,C.w);lab(g,V,U_ato,22,yy+10);numI(g,V,"",std::max(0,int(G.air-G.need+3)),48,yy+9,'r');}}
 // かご（枠の数だけ目盛り。入ると跳ねる）
 {int bump=G.basketBump>0?int(std::lround(std::sin(G.basketBump*30)*2)):0,bx=218,by=4+bump;const int tx=drawBasketTag(g,V,G,316,4,tm,bump);const bool art=tx>=0;if(art)bx=tx;
  if(!art){panel(g,bx,by,98,18,G.used()>=G.cap?C.g:C.c);lab(g,V,U_kago,bx+4,by+1);
  int slot=0;for(auto&c:G.cargo)for(int i=0;i<SP[c.kind].slots;i++){uint16_t cc=c.kind==Star?C.w:c.kind==Aji?C.t:C.k;rect(g,bx+31+slot*8,by+5,6,8,cc);rect(g,bx+31+slot*8,by+5,6,1,rgb565(255,255,255),A16(.45f));if(i<SP[c.kind].slots-1)rect(g,bx+37+slot*8,by+8,2,2,cc);slot++;}
  for(int i=slot;i<G.cap;i++){uint16_t cc=i<slot+G.pending&&(int(tm*12)%2)?C.g:C.c;unsigned a=i<slot+G.pending&&(int(tm*12)%2)?16u:A16(.35f);
   rect(g,bx+31+i*8,by+5,6,1,cc,a);rect(g,bx+31+i*8,by+12,6,1,cc,a);rect(g,bx+31+i*8,by+5,1,8,cc,a);rect(g,bx+36+i*8,by+5,1,8,cc,a);}
  bool hasStar=false;for(auto&c:G.cargo)if(c.kind==Star)hasStar=true;if(hasStar&&(int(tm*3)%2))diamond(g,bx-6,by+9,4,C.w);}
  for(auto&r:G.released){float x=bx+30-r.t*90-r.i*8,y=by+20+r.t*60+std::sin(r.t*14)*4;spr(g,V.art.fi[r.kind],unsigned(int(tm*12))%4,x,y,r.kind!=Ika,0,1,1,std::max(1u,A16(1-r.t)));}}
 // 売値と連鎖
 panel(g,262,24,54,16,C.b,.8f);numI(g,V,"Y",G.score,313,24,'g',2);
 drawCountHud(g,V,G,tm,26,24);
 if(G.chain>=2){lab(g,V,U_rensa,232,43);numI(g,V,"x",G.chain,272,42,'g');rect(g,232,58,int(std::lround(60*clampf(G.chainT/T.chainWin,0,1))),2,C.g);}
 if(G.inCurrent){lab(g,V,U_gyaku,160,26,1);for(int i=0;i<3;i++){int dir=G.inCurrent->vx<0?-1:1,ax=160+dir*(i*7+(int(tm*20)%7)-10);rect(g,ax,46,4,1,C.s);rect(g,ax,45,1,3,C.s);}}
 // たまの印（長押しのとき指の位置）
 if(G.ptr.on&&G.ptr.kind==PtrKind::Charge){int x0=int(G.ptr.x0),y0=int(G.ptr.y0);rect(g,x0-3,y0,7,1,C.w);rect(g,x0,y0-3,1,7,C.w);}
 // 浮上（右下・0.3 秒押し続け）
 {const float bx=BTN_X,by=BTN_Y,bw=BTN_W,bh=BTN_H;bool hot=warn>0,on=G.returning;int B_X=int(bx),B_Y=int(by),B_W=int(bw),B_H=int(bh);
  panel(g,B_X,B_Y,B_W,B_H,hot?C.r:on?C.g:C.c,.92f);rect(g,B_X+3,B_Y+3,B_W-6,1,C.b);rect(g,B_X+3,B_Y+B_H-4,B_W-6,1,C.b);rect(g,B_X+3,B_Y+3,1,B_H-6,C.b);rect(g,B_X+B_W-4,B_Y+3,1,B_H-6,C.b);
  int up=on?(int(tm*8)%4):hot?(int(tm*5)%2)*2:0;for(int i=0;i<13;i++)rect(g,B_X+B_W/2-i,B_Y+9+i-up,i*2+1,1,hot?C.r:C.g);
  lab(g,V,on?U_modoru:U_fujo,B_X+B_W/2,B_Y+30,1);
  if(G.ptr.on&&G.ptr.kind==PtrKind::Btn)rect(g,B_X+4,B_Y+B_H-8,int(std::lround((B_W-8)*clampf((G.real-G.ptr.t0)/T.btnHold,0,1))),3,C.g);}
}
// ---- 結果（試作の result()）。出口の押下で次へ
inline void drawResult(Surface&g,View&V,const Game&G,float tm){
const Col&C=col();Result R=G.result();float t=G.endT;
 rect(g,0,0,SW,SH,C.i,A16(.86f));panel(g,14,8,292,224,C.c,.6f);rect(g,18,12,284,1,C.b);rect(g,18,227,284,1,C.b);
 lab(g,V,R.autoReturned?U_auto:R.rescued?U_rescue:U_result,160,16,1);
 if(R.autoReturned){char b[16];fmtII(b,sizeof b,R.autoKept,R.autoKept+R.autoLost);num(g,V,b,236,16,'g',1);}   // 上の行は「自動帰還 5/6」だけ（修理代は合計の上の行）
 int y=44,i=0,shown=0;static const int kU[4]={U_aji,U_ika,U_tako,U_star};
 for(int k=0;k<4;k++)if(R.n[k]){
  if(t>.3f+i*.28f){spr(g,V.art.sushi[k],0,44,y+4);lab(g,V,kU[k],70,y-2);numI(g,V,"x",R.n[k],128,y-3);numI(g,V,"Y",R.val[k],290,y-3,'g',2);shown+=R.val[k];}
  y+=30;i++;}
 if(t>.3f+i*.28f){diamond(g,44,y+6,5,C.s);lab(g,V,U_shard,70,y-2);numI(g,V,"x",R.shards,150,y-3);int rest=R.score-shown;numI(g,V,"Y",rest>0?rest:0,290,y-3,'g',2);}
 y+=22;float t2=.6f+i*.28f;
 if(R.autoReturned&&t>t2){lab(g,V,U_repair,34,y+32);numI(g,V,"Y",R.repair,290,y+31,'r',2);}   // 修理代 −¥42（合計の下の別の行）
 if(t>t2){rect(g,30,y,260,1,C.b);lab(g,V,U_total,34,y+8);int sc=int(std::lround(R.score*clampf((t-t2)/.8f,0,1)));numI(g,V,"Y",sc,290,y+2,'w',2,true);}
 if(t>t2+.9f){lab(g,V,U_bestchain,34,190);numI(g,V,"x",R.bestChain,100,189,'g');lab(g,V,U_time,150,190);numI(g,V,"",int(R.time),180,189);
  for(int s=0;s<3;s++){bool on=s<R.stars;diamond(g,232+s*22,197,8,on?C.g:rgb565(0x41,0x3A,0x72));if(on)diamond(g,232+s*22,197,4,C.w);}}
 if(t>t2+1.4f&&(int(tm*2)%2==0)){text5(g,136,210,"TAP",C.g);diamond(g,126,214,3,C.s);diamond(g,176,214,3,C.s);}
}
}
