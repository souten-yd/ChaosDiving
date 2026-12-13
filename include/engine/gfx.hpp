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
// 帯（バンド）: 面は「画面全体の高さ h のうち、y0 <= y < y1 の行だけがメモリにある」ことがある。座標は画面全体のまま（y は 0..h-1）。
// px は y0 の行の先頭を指す。全画面の面は y0=0・y1=h（今までと同じ）。帯を 2〜8 本に分けて描くと、1 本を DMA で送りながら次の帯を描ける。
// 帯の外の行へ row() を呼ぶと、別のメモリを壊さないよう捨て場の 1 行を返し、bandStray を増やす（試験はこれが 0 なのを確かめる）
// 2 つのコアが別々の帯を同時に描くときは、帯（コア）ごとに BandScratch を持たせて Surface::scr へ向ける（捨て場を共有しない）。向けない面は下の bandScratch・bandStray（1 スレッド用）
struct BandScratch{uint16_t row[1024];uint32_t stray=0;};
inline uint16_t bandScratch[1024];
inline uint32_t bandStray=0;
struct Surface{
 uint16_t* px=nullptr;int w=0,h=0,stride=0;bool swapped=false;int y0=0,y1=0;   // h: 画面全体の高さ（配置の計算に使う）。帯は y0..y1（y1 は含まない）
 BandScratch* scr=nullptr;   // 帯の外の row() の捨て場（null なら共有の bandScratch）。band・cols・view・window で引き継ぐ
 // 見える横の範囲（行 y の [span[2y], span[2y+1])。画面の y）。null なら全部。丸い画面（StopWatch）の四隅（約 21%）へ書かない（PSRAM への書き込みを減らす・2026-12-13）。
 // 範囲の内側の画素は span の有無で変わらない（外の画素は描かない＝前のまま）。大きな写し（blit・塗り）だけが見る。cols・view・window では外す（座標が変わるため）
 const int16_t* span=nullptr;
 bool spanClip(int y,int dx,int&a,int&b)const{if(!span)return true;a=std::max(a,int(span[2*y])-dx);b=std::min(b,int(span[2*y+1])-dx);return a<b;}
 // 書く所の印（丸い画面の画質「中・軽」の HUD・2026-12-13）。mark があれば、書く範囲の升（横 16・縦 8 画素）に 1 を立てる。dry なら書かずに印だけ。
 // 印は put・fillRect・半透明の rect・blit の入口で立てる（band はそのまま引き継ぐ。cols・view・window では外れる＝HUD の道では使わない）
 static constexpr int kMarkW=16,kMarkH=8;
 uint8_t* mark=nullptr;bool dry=false;
 int markCols()const{return (w+kMarkW-1)/kMarkW;}
 void markRect(int x,int y,int ww,int hh)const{const int xa=std::max(0,x),xb=std::min(w,x+ww),ya=std::max(y0,y),yb=std::min(y1,y+hh);if(xa>=xb||ya>=yb)return;const int nc=markCols();
  for(int ty=ya/kMarkH;ty<=(yb-1)/kMarkH;ty++)for(int tx=xa/kMarkW;tx<=(xb-1)/kMarkW;tx++)mark[ty*nc+tx]=1;}
 // 1 画素おきの面（sub。丸い画面の画質「中・軽」・2026-12-13 利用者「世界を広く描きたい（潜水士もその分小さく）」）:
 // 座標は等倍の面と同じ（w・h・y0・y1・span は等倍の座標）だが、メモリには偶数の行・偶数の列の画素だけがある（横 1/2・縦 1/2 に詰めた面。px は全体の (0,0)、stride は詰めた幅）。
 // 書く物は偶数の画素だけを書く（rowS・ix・skipX を使う）。等倍の絵を 1 画素おきに抜いた物と同じ絵になる（test_round_gfx）。
 // rowS を使わない古い書き方（row）は捨て場の行へ書く（メモリを壊さず、その物だけ描かれない。subStray で数える）。
 // window・view・cols は subOx・subOy（全体の座標とのずれ）を持つ
 bool sub=false;int subOx=0,subOy=0;
 // 網目（4x4 の Bayer）の当て方: 1 画素おきの面は 2x2 の升ごとに 1 つの値（粗い網目＝等倍で 2 倍の網目を描いた物の偶数の画素）。
 // 偶数の画素だけを等倍の網目で取ると値が 0〜3 の 4 つに偏り、暗さ・光の筋・水の色の網目が塗り潰しになる（2026-12-13 実測の絵）。coarseBay: 等倍の面で粗い網目（試験の基準）
 bool coarseBay=false;
 Surface()=default;
 Surface(uint16_t*p,int w_,int h_,bool sw=false,int stride_=0):px(p),w(w_),h(h_),stride(stride_?stride_:w_),swapped(sw),y0(0),y1(h_){}
 uint16_t* row(int y){if(sub||unsigned(y-y0)>=unsigned(y1-y0)){if(sub)++subStrayCount();if(scr){if(!sub)++scr->stray;return scr->row;}if(!sub)++bandStray;return bandScratch;}return px+size_t(y-y0)*stride;}
 const uint16_t* row(int y)const{if(sub||unsigned(y-y0)>=unsigned(y1-y0)){if(sub)++subStrayCount();if(scr){if(!sub)++scr->stray;return scr->row;}if(!sub)++bandStray;return bandScratch;}return px+size_t(y-y0)*stride;}
 static uint32_t& subStrayCount(){static uint32_t n=0;return n;}
 // 書く行（sub なら奇数の行は null）。x の画素は p[ix(x)]（sub は偶数の x だけ: skipX が真なら書かない）
 uint16_t* rowS(int y){if(!sub)return row(y);if(unsigned(y-y0)>=unsigned(y1-y0))return nullptr;const int Y=y+subOy;if(Y&1)return nullptr;return px+size_t(Y>>1)*stride;}
 const uint16_t* rowS(int y)const{return const_cast<Surface*>(this)->rowS(y);}
 int ix(int x)const{return sub?(x+subOx)>>1:x;}
 bool skipX(int x)const{return sub&&((x+subOx)&1);}
 int stepX()const{return sub?2:1;}
 int firstX(int a)const{return skipX(a)?a+1:a;}   // a 以上で最初に書く x
 uint16_t get(int x,int y)const{if(sub){const uint16_t*r=rowS(y);if(!r||skipX(x))return 0;const uint16_t v=r[ix(x)];return swapped?swap16(v):v;}uint16_t v=row(y)[x];return swapped?swap16(v):v;}
 void put(int x,int y,uint16_t c){if(x>=0&&y>=y0&&x<w&&y<y1){if(mark){mark[(y/kMarkH)*markCols()+x/kMarkW]=1;if(dry)return;}
  if(sub){if(skipX(x))return;uint16_t*r=rowS(y);if(r)r[ix(x)]=swapped?swap16(c):c;return;}row(y)[x]=swapped?swap16(c):c;}}
 Rect bounds()const{return {0,y0,w,y1-y0};}   // 描ける範囲（帯の中）。はみ出しの切り取りはこれで行う
 Rect full()const{return {0,0,w,h};}          // 画面全体（配置の基準。グラデーションなど、帯をまたいで同じ結果にする計算に使う）
 // 帯 a..b（画面の y）だけの面。座標は同じまま（元の帯の外へは出ない）
 Surface band(int a,int b)const{Surface s=*this;a=std::max(a,y0);b=std::min(b,y1);if(b<a)b=a;if(!sub)s.px=px+size_t(a-y0)*stride;s.y0=a;s.y1=b;return s;}
 // 横の範囲 xa..xb だけの面（座標は xa が 0 になる。縦は同じ）
 Surface cols(int xa,int xb)const{Surface s=*this;s.subOx+=xa;if(!sub)s.px=px+xa;s.w=xb-xa;s.span=nullptr;return s;}
 // 矩形 r（画面の座標。面の内側）の窓。座標は r の左上が (0,0) のまま（帯で切っても原点は動かない＝網目の位相などが全画面と同じ）。
 // 帯の外の行は y0..y1 の外として扱う。帯と重ならないときは y1<=y0（描く行が無い）
 Surface window(Rect r)const{if(sub){Surface s=*this;s.span=nullptr;s.mark=nullptr;s.subOx+=r.x;s.subOy+=r.y;s.w=r.w;s.h=r.h;s.y0=std::max(0,y0-r.y);s.y1=std::min(r.h,y1-r.y);if(s.y1<s.y0)s.y1=s.y0;return s;}
  Surface s;s.swapped=swapped;s.scr=scr;s.stride=stride;s.coarseBay=coarseBay;s.subOx=subOx+r.x;s.subOy=subOy+r.y;s.w=r.w;s.h=r.h;s.y0=std::max(0,y0-r.y);s.y1=std::min(r.h,y1-r.y);if(s.y1<s.y0)s.y1=s.y0;s.px=px+size_t(std::max(r.y,y0)-y0)*stride+r.x;return s;}
 // 矩形 r（画面の座標）だけの面。座標は r の左上が (0,0)。帯の外は切る
 Surface view(Rect r)const{r=Rect::intersect(r,bounds());if(sub){Surface s=*this;s.span=nullptr;s.mark=nullptr;if(r.empty()){s.w=0;s.h=0;s.y0=s.y1=0;return s;}s.subOx+=r.x;s.subOy+=r.y;s.w=r.w;s.h=r.h;s.y0=0;s.y1=r.h;return s;}
  Surface s;s.swapped=swapped;s.scr=scr;s.stride=stride;s.coarseBay=coarseBay;s.subOx=subOx+r.x;s.subOy=subOy+r.y;if(r.empty())return s;s.px=px+size_t(r.y-y0)*stride+r.x;s.w=r.w;s.h=r.h;s.y0=0;s.y1=r.h;return s;}
};
// 1 画素おきの面の 1 行を、等倍の座標のまま書くための作業場（2026-12-13）。p[x]（x は面の座標）へ書かせ、行の終わり（壊れるとき）に偶数の画素だけを面へ戻す。
// 始めに [xa,xb) の偶数の画素を面から読む（半透明の混ぜのため）。奇数の行は skip（呼び手は飛ばす）。sub でない面ではそのまま row(y)。1 つのスレッドだけで使う（丸い画面は core 1）
struct SubRow{
 Surface*s=nullptr;uint16_t*p=nullptr;uint16_t*ph=nullptr;int a=0,b=0;bool skip=false;
 static uint16_t* line(){static uint16_t L[1024];return L;}
 SubRow(Surface&d,int y,int xa,int xb,bool load=true){   // load=false: 範囲を全部上書きする（不透明の写し）ので面から読まない
  if(!d.sub){p=d.row(y);return;}
  ph=d.rowS(y);if(!ph||xa>=xb){skip=true;p=line();return;}
  s=&d;a=d.firstX(std::max(0,xa));b=std::min(std::min(xb,d.w),1024);p=line();if(load)for(int x=a;x<b;x+=2)p[x]=ph[d.ix(x)];
 }
 ~SubRow(){if(!s)return;for(int x=a;x<b;x+=2)ph[s->ix(x)]=p[x];}
 SubRow(const SubRow&)=delete;SubRow&operator=(const SubRow&)=delete;
};
// 網目の行（16 個。x&7 で引く）: 等倍は Bayer4[y&3] を並べた物（x&3 と同じ値）。sub・coarseBay は 2x2 の升ごとの値（全体の座標で位相を合わせる）
inline const uint8_t* bayRow(const Surface&s,int y){
 static uint8_t fine[4][16],coarse[8][16];static bool made=false;
 if(!made){static const uint8_t B[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};for(int j=0;j<4;j++)for(int i=0;i<16;i++)fine[j][i]=B[j][i&3];for(int j=0;j<8;j++)for(int i=0;i<16;i++)coarse[j][i]=B[(j>>1)&3][(i>>1)&3];made=true;}
 if(!s.sub&&!s.coarseBay)return fine[y&3];
 return coarse[(y+s.subOy)&7]+(s.subOx&7);
}
// 書くだけの行（読まない網目など）: 1 画素おきの面は偶数の画素だけを入れ物へ直に書く（SubRow のような写し込み・書き戻しをしない）。
// 等倍の面は row(y) そのもの。row.set(x,v)（x は面の座標）。skip() なら書く行が無い（1 画素おきの奇数の行・帯の外）
struct WRow{
 uint16_t*p=nullptr;int ox=0;bool sub=false;
 WRow(Surface&s,int y){if(!s.sub){p=s.row(y);return;}sub=true;p=s.rowS(y);ox=s.subOx;}
 bool skip()const{return !p;}
 void set(int x,uint16_t v){if(!sub){p[x]=v;return;}if((x+ox)&1)return;p[(x+ox)>>1]=v;}
};
// n 画素を v で埋める（32 ビットの書き込みで 2 画素ずつ。ESP32 では書き込みの回数が時間になる）
inline void fill16(uint16_t*p,int n,uint16_t v){
 if(n<=0)return;
 if(n<4){for(int i=0;i<n;i++)p[i]=v;return;}
 if(reinterpret_cast<uintptr_t>(p)&2u){*p++=v;--n;}
 typedef uint32_t __attribute__((may_alias,aligned(4))) U32A;   // 別名の規則に触れない 4 バイト境界の 32 ビット（Xtensa で s32i 1 回）
 const uint32_t w=uint32_t(v)|(uint32_t(v)<<16);const int m=n>>1;U32A*q=reinterpret_cast<U32A*>(p);
 for(int i=0;i<m;i++)q[i]=w;   // memcpy の形は Xtensa の gcc が 1 バイトずつ 4 回（s8i）に落とし、ふつうのループより遅かった（2026-12-13 に出力で確かめた）
 if(n&1)p[n-1]=v;
}
inline void fillRect(Surface&s,Rect r,uint16_t c){
 r=Rect::intersect(r,s.bounds());if(r.empty())return;if(s.mark){s.markRect(r.x,r.y,r.w,r.h);if(s.dry)return;}uint16_t v=s.swapped?swap16(c):c;
 if(s.sub){   // 偶数の行だけを歩き、偶数の画素は入れ物で隣り合うので続けて書く（遠景の 4px の柱は 1 コマに約 1600 回）
  int y=r.y;if((y+s.subOy)&1)++y;
  for(;y<r.y+r.h;y+=2){int a=r.x,b=r.x+r.w;if(!s.spanClip(y,0,a,b))continue;uint16_t*p=s.rowS(y);if(!p)continue;const int x0=s.firstX(a);if(x0>=b)continue;uint16_t*q=p+s.ix(x0);const int n=(b-x0+1)>>1;for(int k=0;k<n;k++)q[k]=v;}
  return;}
 if(s.span){for(int y=r.y;y<r.y+r.h;y++){int a=r.x,b=r.x+r.w;if(!s.spanClip(y,0,a,b))continue;fill16(s.row(y)+a,b-a,v);}return;}
 for(int y=r.y;y<r.y+r.h;y++)fill16(s.row(y)+r.x,r.w,v);
}
inline uint8_t lerp8(int a,int b,int i,int n){return uint8_t(a+(b-a)*i/(n?n:1));}
// 縦のグラデーション（上 c0 → 下 c1）。r は画面全体の中で決め、帯の外の行は計算しない（帯ごとに描いても全画面と同じ色になる）
inline void vGradient(Surface&s,Rect r,uint16_t c0,uint16_t c1){
 r=Rect::intersect(r,s.full());if(r.empty())return;const Rect rc=Rect::intersect(r,s.bounds());if(rc.empty())return;
 int r0=c0>>11,g0=(c0>>5)&63,b0=c0&31,r1=c1>>11,g1=(c1>>5)&63,b1=c1&31;
 for(int y=rc.y-r.y;y<rc.y-r.y+rc.h;y++){uint16_t c=uint16_t((lerp8(r0,r1,y,r.h-1)<<11)|(lerp8(g0,g1,y,r.h-1)<<5)|lerp8(b0,b1,y,r.h-1));fillRect(s,{r.x,r.y+y,r.w,1},c);}
}
// 元画像の一部（sx,sy,w,h）を (dx,dy) へ。key/alpha/不透明。flip は横反転。ga は全体の不透明度 0..16。
struct Src{
 const uint8_t* px=nullptr;const uint8_t* alpha=nullptr;int stride=0;uint16_t key=kDefaultKey;bool opaque=false;
 const uint8_t* pal=nullptr;uint8_t keyIdx=255;   // pal が non-null のとき px は 1 画素 1 バイトの番号（CDL2 mode 3・4）。pal は 256×u16 の RGB565。色キーは番号 keyIdx（opaque なら無し）。alpha は nullptr
};
// パレットの表（描く呼び出しごと・描き手ごとに 1 つ。スタックか呼び出し側の持ち物で、共有しない＝2 コアの別々の帯でぶつからない）。
// v[番号] = 出力の面のバイト順（swapped）まで焼いた RGB565（色替えがあれば色替え後）。pal・tint・sw が前と同じなら作り直さない
struct PalLut{uint16_t v[256];const uint8_t*pal=nullptr;const void*tint=nullptr;bool sw=false;};
// CDL2 の層（タイルなら tile 枚目）の Src。mode 0〜2 は 16bit・3〜4 は 8bit の番号＋表
inline Src layerSrc(const LayerView&L,size_t tile=0){
 Src s;s.stride=L.w;s.key=L.key;s.opaque=L.opaqueMode();const size_t n=size_t(L.w)*L.h;
 if(L.pal){s.pal=L.pal;s.keyIdx=L.keyIdx;s.px=L.px+tile*n;}
 else{s.px=L.px+tile*n*2;s.alpha=L.alpha?L.alpha+tile*n/2:nullptr;}
 return s;
}
namespace detail {
template<bool Sw> inline uint16_t fromHw(uint16_t v){return Sw?swap16(v):v;}
template<bool Sw> void blitT(Surface&dst,const Src&src,int sx,int sy,int w,int h,int dx,int dy,bool flip,unsigned ga,bool additive){
 // クリップ
 int cx0=std::max(0,-dx),cy0=std::max(0,dst.y0-dy),cx1=std::min(w,dst.w-dx),cy1=std::min(h,dst.y1-dy);
 if(cx0>=cx1||cy0>=cy1)return;
 if(dst.mark){dst.markRect(dx+cx0,dy+cy0,cx1-cx0,cy1-cy0);if(dst.dry)return;}
 if(dst.sub){   // 1 画素おきの面: 偶数の画素だけ（元は 1 画素おきに読む）
  for(int y=cy0;y<cy1;y++){int a=cx0,b=cx1;if(!dst.spanClip(dy+y,dx,a,b))continue;uint16_t*d=dst.rowS(dy+y);if(!d)continue;const uint8_t*sp=src.px+(size_t(sy+y)*src.stride)*2;const size_t nib0=size_t(sy+y)*src.stride;
   if(src.opaque&&!src.alpha&&ga>=16&&!flip&&!additive){for(int x=dst.firstX(dx+a)-dx;x<b;x+=2){const uint8_t*q=sp+size_t(sx+x)*2;d[dst.ix(dx+x)]=fromHw<Sw>(uint16_t(q[0]|(q[1]<<8)));}continue;}
   for(int x=dst.firstX(dx+a)-dx;x<b;x+=2){uint16_t&o=d[dst.ix(dx+x)];
    int sxx=flip?w-1-x:x;const uint8_t*q=sp+size_t(sx+sxx)*2;uint16_t c=uint16_t(q[0]|(q[1]<<8));unsigned al=16;
    if(src.alpha){size_t k=nib0+sx+sxx;unsigned v=src.alpha[k>>1];v=(k&1)?(v&15):(v>>4);al=v+(v>>3);if(!al)continue;}
    else if(!src.opaque&&c==src.key)continue;
    if(ga<16)al=al*ga>>4;
    if(additive){o=fromHw<Sw>(add565(c,fromHw<Sw>(o),al));}else if(al>=16)o=fromHw<Sw>(c);else if(al)o=fromHw<Sw>(blend565(c,fromHw<Sw>(o),al));}}
  return;}
 {const int kx0=cx0,kx1=cx1;for(int y=cy0;y<cy1;y++){int cx0=kx0,cx1=kx1;if(!dst.spanClip(dy+y,dx,cx0,cx1))continue;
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
 }}
}
// パレット（8bit の番号）の元を描く。画素のループは d[x]=lut[番号]。lc が null なら lut はこの呼び出しの 1 回だけ作る
template<bool Sw> const uint16_t* palLutFor(const Src&src,PalLut*lc,PalLut&tmp){
 PalLut*p=lc?lc:&tmp;
 if(p->pal!=src.pal||p->tint!=nullptr||p->sw!=Sw){
  for(int i=0;i<256;i++){const uint16_t c=rd16(src.pal+i*2);p->v[i]=Sw?swap16(c):c;}
  p->pal=src.pal;p->tint=nullptr;p->sw=Sw;
 }
 return p->v;
}
template<bool Sw> void blitPalT(Surface&dst,const Src&src,int sx,int sy,int w,int h,int dx,int dy,bool flip,unsigned ga,bool additive,PalLut*lc){
 int cx0=std::max(0,-dx),cy0=std::max(0,dst.y0-dy),cx1=std::min(w,dst.w-dx),cy1=std::min(h,dst.y1-dy);
 if(cx0>=cx1||cy0>=cy1)return;
 if(dst.mark){dst.markRect(dx+cx0,dy+cy0,cx1-cx0,cy1-cy0);if(dst.dry)return;}
 PalLut tmp;const uint16_t*lut=palLutFor<Sw>(src,lc,tmp);
 if(dst.sub){
  for(int y=cy0;y<cy1;y++){int a=cx0,b=cx1;if(!dst.spanClip(dy+y,dx,a,b))continue;uint16_t*d=dst.rowS(dy+y);if(!d)continue;const uint8_t*sp=src.px+size_t(sy+y)*src.stride;
   if(src.opaque&&ga>=16&&!flip&&!additive){for(int x=dst.firstX(dx+a)-dx;x<b;x+=2)d[dst.ix(dx+x)]=lut[sp[sx+x]];continue;}
   for(int x=dst.firstX(dx+a)-dx;x<b;x+=2){uint16_t&o=d[dst.ix(dx+x)];const int sxx=flip?w-1-x:x;const unsigned i=sp[sx+sxx];
    if(!src.opaque&&i==src.keyIdx)continue;unsigned al=16;if(ga<16)al=al*ga>>4;const uint16_t c=fromHw<Sw>(lut[i]);
    if(additive){o=fromHw<Sw>(add565(c,fromHw<Sw>(o),al));}else if(al>=16)o=lut[i];else if(al)o=fromHw<Sw>(blend565(c,fromHw<Sw>(o),al));}}
  return;}
 {const int kx0=cx0,kx1=cx1;for(int y=cy0;y<cy1;y++){int cx0=kx0,cx1=kx1;if(!dst.spanClip(dy+y,dx,cx0,cx1))continue;
  uint16_t*d=dst.row(dy+y)+dx;const uint8_t*sp=src.px+size_t(sy+y)*src.stride;
  if(src.opaque&&ga>=16&&!flip&&!additive){const uint8_t*q=sp+sx;for(int x=cx0;x<cx1;x++)d[x]=lut[q[x]];continue;}
  for(int x=cx0;x<cx1;x++){
   const int sxx=flip?w-1-x:x;const unsigned i=sp[sx+sxx];
   if(!src.opaque&&i==src.keyIdx)continue;
   unsigned a=16;if(ga<16)a=a*ga>>4;const uint16_t c=fromHw<Sw>(lut[i]);
   if(additive){uint16_t o=fromHw<Sw>(d[x]);d[x]=fromHw<Sw>(add565(c,o,a));}
   else if(a>=16)d[x]=lut[i];
   else if(a){uint16_t o=fromHw<Sw>(d[x]);d[x]=fromHw<Sw>(blend565(c,o,a));}
  }
 }}
}
}
inline void blitRegion(Surface&dst,const Src&src,int sx,int sy,int w,int h,int dx,int dy,bool flip=false,unsigned ga=16,bool additive=false,PalLut*lc=nullptr){
 if(!dst.px||!src.px||w<=0||h<=0)return;
 if(src.pal){if(dst.swapped)detail::blitPalT<true>(dst,src,sx,sy,w,h,dx,dy,flip,ga,additive,lc);else detail::blitPalT<false>(dst,src,sx,sy,w,h,dx,dy,flip,ga,additive,lc);return;}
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
