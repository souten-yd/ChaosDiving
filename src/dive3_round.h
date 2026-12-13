// 新しい潜水の丸い画面（StopWatch 466x466）の絵。見本: design/docs/redesign/v3/screens/stopwatch_02_dive・03_result。
// 方式: 素材を拡大せず 1 倍のまま（見本の潜水士は 85px＝素材の大きさ）、決まり（dive3.hpp）は 466x466 の画面を見る（VIEW_ROUND）。
//       世界・魚・泡・波紋は dive3_view.h の drawScene() で丸い面へそのまま描き、その上へ空気の弧・深さ・潮・かご・浮上の札を重ねる。
// 拡大しない理由: 非整数の拡大（1.35 倍）は画素の幅が不揃いになり、ドット絵が崩れる。面を 2 枚（世界と丸い面）持つ必要も無くなる（メモリと描画時間が減る）。
// Arduino・M5 に依存せず、firmware（dive_v3.h）と host の PNG 書き出し（test/render_v3.hpp）で同じコードが動く。
#pragma once
#include "dive3_view.h"
#include <algorithm>
#include <cstring>
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif
#include <new>
namespace v3 {
constexpr int RW=466,RH=466,RC=233;   // 丸い画面の大きさ・中心
constexpr float kPi=3.14159265f;
// 円の弧の帯（角度は 12 時から時計回りの度）。半径 r0..r1（含む）。a は 0..16
// std::lround(float) と同じ値（0 から遠い方へ丸める）。|v|<2^23 で厳密（v-t は float で誤差なく表せる）。
// ESP32 の lroundf はソフトの呼び出しで、空気の弧は 1 コマに約 4 万回呼んでいた（丸い画面の HUD 24.6ms の大半・2026-12-13）
inline int roundAway(float v){int t=int(v);const float d=v-float(t);if(d>=.5f)++t;else if(d<=-.5f)--t;return t;}
// 弧の帯の画素の並びを取っておく（2026-12-13 StopWatch: 空気の弧は 1 画素ずつ PSRAM の面の別の行へ書き、HUD 16ms のうち 13ms を使っていた）。
// 1 回の arcBand の中では全部の画素に同じ色・同じ濃さを混ぜるので、画素を行の順に並べ替え、重なった回数だけ混ぜても結果は元と同じ（不透明なら 1 回）。
// 並びは (a0,a1,r0,r1) で決まり、空気が 1 度減ったときだけ作り直す。丸い画面（466x466 の全面）の描画は 1 つのコアだけが呼ぶ
struct ArcPixCache{
 // 1 コマの弧は 25 本前後（溝・満ち・つや・目盛りの帯 最大 20・帰還ライン）で約 1.35 万画素。溢れると毎コマ作り直しになる（kEnt 24 のとき起きていた）
 static constexpr int kPool=24576,kEnt=48;uint32_t*pool=nullptr;int used=0;   // 96KB。静的に置くと本体の版では内蔵 RAM（DRAM）に入って溢れるので、初めて使うときに PSRAM から取る
uint32_t tick=0,flushes=0,builds=0;
 struct E{int a0=0,a1=0,r0=0,r1=0,off=0,n=0;uint32_t last=0;bool on=false;}e[kEnt];
};
inline ArcPixCache gArcPix;
inline void arcBandRaw(Surface&g,int a0,int a1,int r0,int r1,uint16_t c,unsigned a){
 if(a1<=a0)return;
 float step=0.7f/float(r1)*180.f/kPi;
 for(float ang=float(a0);ang<=float(a1);ang+=step){float sn=std::sin(ang*kPi/180.f),cs=-std::cos(ang*kPi/180.f);
  for(int r=r0;r<=r1;r++)px(g,roundAway(RC+sn*r),roundAway(RC+cs*r),c,a);}
}
// 並びを作る（画素の位置 y*RW+x を下位 18 ビット、重なりの回数を上位へ）。入らなければ -1
inline int arcPixBuild(int a0,int a1,int r0,int r1){
 auto&P=gArcPix;
 const float step=0.7f/float(r1)*180.f/kPi;size_t raw=0;for(float ang=float(a0);ang<=float(a1);ang+=step)raw+=size_t(r1-r0+1);
 if(raw>size_t(ArcPixCache::kPool))return -1;
 if(!P.pool){
#ifdef ESP_PLATFORM
  P.pool=(uint32_t*)heap_caps_malloc(sizeof(uint32_t)*ArcPixCache::kPool,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
  P.pool=new(std::nothrow) uint32_t[ArcPixCache::kPool];
#endif
  if(!P.pool)return -1;}   // 取れなければ並びを使わず 1 画素ずつ描く
 int slot=-1;for(int i=0;i<ArcPixCache::kEnt;i++)if(!P.e[i].on){slot=i;break;}
 if(slot<0||P.used+int(raw)>ArcPixCache::kPool){for(auto&x:P.e)x.on=false;P.used=0;slot=0;++P.flushes;}   // 溢れたら全部捨てて作り直す（flushes: 診断）
 uint32_t*q=P.pool+P.used;size_t m=0;
 for(float ang=float(a0);ang<=float(a1);ang+=step){float sn=std::sin(ang*kPi/180.f),cs=-std::cos(ang*kPi/180.f);
  for(int r=r0;r<=r1;r++){const int x=roundAway(RC+sn*r),y=roundAway(RC+cs*r);if(unsigned(x)<unsigned(RW)&&unsigned(y)<unsigned(RH))q[m++]=uint32_t(y*RW+x);}}
 std::sort(q,q+m);size_t k=0;for(size_t i=0;i<m;){size_t j=i;while(j<m&&q[j]==q[i])j++;q[k++]=q[i]|(uint32_t(j-i)<<18);i=j;}
 ++P.builds;auto&E=P.e[slot];E.a0=a0;E.a1=a1;E.r0=r0;E.r1=r1;E.off=P.used;E.n=int(k);E.on=true;P.used+=int(k);return slot;
}
inline void arcBand(Surface&g,int a0,int a1,int r0,int r1,uint16_t c,unsigned a=16){
 if(a1<=a0)return;
 if(g.w!=RW||g.y0!=0||g.y1!=RH){arcBandRaw(g,a0,a1,r0,r1,c,a);return;}   // 丸い画面の全面のときだけ並びを使う
 auto&P=gArcPix;int slot=-1;for(int i=0;i<ArcPixCache::kEnt;i++){const auto&E=P.e[i];if(E.on&&E.a0==a0&&E.a1==a1&&E.r0==r0&&E.r1==r1){slot=i;break;}}
 if(slot<0)slot=arcPixBuild(a0,a1,r0,r1);
 if(slot<0){arcBandRaw(g,a0,a1,r0,r1,c,a);return;}
 P.e[slot].last=++P.tick;const uint32_t*q=P.pool+P.e[slot].off;const int n=P.e[slot].n;
 for(int i=0;i<n;i++){const uint32_t v=q[i],pos=v&0x3FFFFu;const int y=int(pos/RW),x=int(pos-uint32_t(y)*RW);
  if(a>=16){px(g,x,y,c,a);continue;}for(uint32_t t=v>>18;t;t--)px(g,x,y,c,a);}
}
// 丸い画面で見える横の範囲（Surface::span）。中心 (233,233)・半径 233 の円に、外側へ 1px の余り。円の外の行は空
inline const int16_t* roundSpan(){
 static int16_t t[2*RH];static bool made=false;
 if(!made){for(int y=0;y<RH;y++){const float dy=float(y)+.5f-233.f;if(dy*dy>=233.f*233.f){t[2*y]=t[2*y+1]=0;continue;}
   const float w=std::sqrt(233.f*233.f-dy*dy);t[2*y]=int16_t(std::max(0,int(std::floor(233.f-w))-1));t[2*y+1]=int16_t(std::min(RW,int(std::ceil(233.f+w))+1));}
  made=true;}
 return t;
}
// ---- 画質「中・軽」（2026-12-13 利用者の決定 A1・同日改め）: 世界を 1 画素おきに HW x HW（233）の入れ物へ描き、丸い面（466）へ 2 倍に広げてから HUD を 466 で重ねる。見える範囲と潜水士の大きさは高と同じ
// StopWatch の 1 コマは PSRAM の帯域で決まる（docs: perf-checklist 16〜20 章）。世界の画素が 1/4 になり、広げる書き込みは 1 画素 1 回だけ
constexpr int HW=233;
inline uint64_t roundProfUs[3]{};   // 丸い画面の計測（d3clock のとき）: 0=2 倍に広げる・1=HUD と世界の上の物（t prof）
// 1 画素おきの面（2026-12-13 利用者「世界を広く・潜水士もその分小さく」）: HW x HW の入れ物を、座標は丸い面（RW x RH）のまま 1 画素おきに描く面にする。
// 見える範囲・決まりの視野は VIEW_ROUND のまま（大きさも 466 と同じ）。等倍の絵の偶数の画素だけを描いた物になる
inline Surface subSurface(uint16_t*buf,bool sw,bool useSpan=true){Surface s(buf,RW,RH,sw,HW);s.sub=true;if(useSpan)s.span=roundSpan();return s;}
// ---- 画質「中・軽」の CoreS3 相当（2026-12-13 利用者の決定）: 世界を CW x CW（311）のふつうの面へ等倍で描き、丸い面（466）へ 1.5 倍に広げる（最近傍）。
// 見える範囲は CoreS3（320）とほぼ同じで、潜水士・魚は高の 1.5 倍に見える。1.5 倍は網目（2 画素）が 3 画素で繰り返すので、2 画素ずつずらす奥の海はちらつかない
constexpr int CW=311;
inline bool isC3(const Surface&s){return !s.sub&&s.w==CW;}
inline const uint16_t* c3X(){static uint16_t t[RW];static bool made=false;if(!made){for(int x=0;x<RW;x++)t[x]=uint16_t(x*2/3);made=true;}return t;}   // 丸い面の列 → 311 の列
inline int c3Y(int Y){return Y*2/3;}
// 311 の面で見える横の範囲（丸い面の roundSpan を写した物）
inline const int16_t* c3Span(){
 static int16_t t[2*CW];static bool made=false;
 if(!made){const int16_t*r=roundSpan();for(int y=0;y<CW;y++){t[2*y]=int16_t(CW);t[2*y+1]=0;}
  // なめらかな 1.5 倍（c3SmoothRow）は x=3k+1 で列 2k+1、Y=3q+1 で行 2q+1 も読む。その画素も描く範囲に入れる（入れないと、円の縁で描いていない画素を混ぜた。2026-12-13 レビュー）。最近傍の絵は変わらない
  for(int Y=0;Y<RH;Y++){const int a=r[2*Y],b=r[2*Y+1];if(a>=b)continue;const int lo=a*2/3,hi=std::min(CW-1,(b-1)*2/3+((b-1)%3==1?1:0))+1;
   for(int y:{c3Y(Y),Y%3==1?std::min(CW-1,2*(Y/3)+1):-1}){if(y<0)continue;t[2*y]=int16_t(std::min<int>(t[2*y],lo));t[2*y+1]=int16_t(std::max<int>(t[2*y+1],hi));}}
  for(int y=0;y<CW;y++)if(t[2*y]>=t[2*y+1])t[2*y]=t[2*y+1]=0;made=true;}
 return t;
}
// 画質「高」（2026-12-13 利用者「高はなめらかに伸ばす」）: 1.5 倍の 3 画素のうち真ん中を、両隣の 2 画素の平均にする（縦も同じ）。段々が消えて少しぼやける
inline bool c3Smooth=false;
inline uint16_t avg565(uint16_t x,uint16_t y){return uint16_t((x&y)+(((x^y)&0xF7DEu)>>1));}
inline uint16_t avg565s(uint16_t a,uint16_t b){if(a==b)return a;return __builtin_bswap16(avg565(__builtin_bswap16(a),__builtin_bswap16(b)));}   // 送る形（上下の 8 ビットが入れ替わった RGB565）の平均
// 丸い面の行 Y の [x0,x1) を、311 の面 H（行の幅 CW・送る形）からなめらかに 1.5 倍して out へ
inline void c3SmoothRow(uint16_t*out,int Y,int x0,int x1,const uint16_t*H,bool sw=true){
 const int q=Y/3,r=Y-q*3;const uint16_t*a=H+size_t(std::min(CW-1,2*q+(r==2)))*CW;const uint16_t*b=r==1?H+size_t(std::min(CW-1,2*q+1))*CW:nullptr;
 auto A=[sw](uint16_t p,uint16_t q){return sw?avg565s(p,q):avg565(p,q);};auto S=[&](int i){return b?A(a[i],b[i]):a[i];};
 for(int x=x0;x<x1;x++){const int k=x/3,m=x-k*3;const int i=std::min(CW-1,2*k+(m==2));out[x-x0]=m==1?A(S(i),S(std::min(CW-1,i+1))):S(i);}
}
inline Surface c3Surface(uint16_t*buf,bool sw,bool useSpan=true){Surface s(buf,CW,CW,sw);if(useSpan)s.span=c3Span();return s;}
inline const uint16_t* halfRow(const Surface&s,int Y){if(isC3(s))return s.row(c3Y(Y));return s.sub?s.px+size_t(Y>>1)*s.stride:s.row(Y>>1);}   // 丸い面の行 Y に当たる入れ物の行
// 半分の面 src（HW x HW）を丸い面 dst（RW x RH）へ 2 倍に広げる（最近傍）。dst.span があれば見える範囲だけ書く（左右は偶数へ広げる）。
// 1 画素を 32 ビットで 2 つ書く（PSRAM への書き込みの数を半分に）
inline void upscale2(Surface&dst,const Surface&src){   // src の帯（src.y0..y1）の分だけ（dst の 2*y0..2*y1 の行。sub の面は y0..y1 がそのまま丸い面の行）
 if(isC3(src)){const uint16_t*X=c3X();for(int Y=0;Y<RH;Y++){int a=0,b=RW;if(dst.span){a=dst.span[2*Y];b=dst.span[2*Y+1];if(a>=b)continue;}uint16_t*d=dst.row(Y);if(c3Smooth){c3SmoothRow(d+a,Y,a,b,src.px,src.swapped);continue;}const uint16_t*s=halfRow(src,Y);for(int x=a;x<b;x++)d[x]=s[X[x]];}return;}   // CoreS3 相当: 1.5 倍
 const int ya=src.sub?src.y0:2*src.y0,yb=src.sub?src.y1:2*src.y1;
 for(int Y=ya;Y<yb&&Y<RH;Y++){int a=0,b=RW;if(dst.span){a=dst.span[2*Y];b=dst.span[2*Y+1];if(a>=b)continue;a&=~1;b=std::min(RW,(b+1)&~1);}
  const uint16_t*s=halfRow(src,Y);uint16_t*d=dst.row(Y);
  if((reinterpret_cast<uintptr_t>(d)&3)==0){uint32_t*d32=reinterpret_cast<uint32_t*>(d+a);for(int x=a;x<b;x+=2){const uint32_t v=s[x>>1];*d32++=v|(v<<16);}}
  else for(int x=a;x<b;x++)d[x]=s[x>>1];}
}
inline Pt arcPt(float deg,float r){return {RC+std::sin(deg*kPi/180.f)*r,RC-std::cos(deg*kPi/180.f)*r};}
// ---- 空気の弧: 左の弧（下の端 200 度 → 上の端 339 度）。下から空気が満ちる。帰りに要る分は下から金と青の目盛りの帯
constexpr float kAirA0=200,kAirA1=339;
// 空気の弧の最終の色を取っておく（2026-12-13 StopWatch: 弧は 1 コマに約 1.35 万画素を書き、HUD の大半）。
// 弧の画素は必ずどれかの不透明な帯（溝・帰りの目盛り・帰還ライン）に塗られ、半透明のつやは満ちの帯の画素の中だけ（同じ角度・同じ外の半径で、内の半径が大きい）。
// だから弧を描き終えた色は、下の絵（海・地形）によらず、弧の呼び出しの並び（角度・半径・色・濃さ）だけで決まる。並びが前のコマと同じなら、取っておいた色を 1 画素 1 回だけ書く。
// 「帰還」の札と 1 割の刻みは弧の上に重なるので、今までどおり後から描く（順も同じ）
struct ArcFinal{
 struct Call{int16_t a0,a1,r0,r1;uint16_t c;uint8_t a;bool operator==(const Call&o)const{return a0==o.a0&&a1==o.a1&&r0==o.r0&&r1==o.r1&&c==o.c&&a==o.a;}};
 static constexpr int kCalls=32,kPix=16384;Call last[kCalls];int nLast=-1;bool sw=false;
 uint32_t*pos=nullptr;uint16_t*colr=nullptr;int n=0;uint32_t hits=0,builds=0;   // pos・colr は初めて使うときに PSRAM から（静的に置くと本体の版の DRAM を使う）
};
inline ArcFinal gArcFinal;
// 弧の作り置き（並び 96KB・色 64KB＋32KB）を手放す。潜水を出るとき（v3fw::leave）に呼ぶ。潜水の中で初めて使うときに取るので、PSRAM の真ん中に残ると
// 港の札（spr_scr 2.3MB）の一続きの空きを割る（2026-12-14 StopWatch 0.9.17: 潜水の後に before=1.77MB・plates=0）。次の潜水で取り直す（作り直しは数コマ）
inline void releaseArcCaches(){
 auto&P=gArcPix;auto&F=gArcFinal;
#ifdef ESP_PLATFORM
 if(P.pool)heap_caps_free(P.pool);if(F.pos)heap_caps_free(F.pos);if(F.colr)heap_caps_free(F.colr);
#else
 delete[] P.pool;delete[] F.pos;delete[] F.colr;
#endif
 P.pool=nullptr;P.used=0;for(auto&e:P.e)e=ArcPixCache::E{};F.pos=nullptr;F.colr=nullptr;F.n=0;F.nLast=-1;
}
// 弧だけ（取っておいた色を使う）。fa・fn は 0..1、warn は 0..2。戻り値は帰還ラインの角度
inline float drawAirArcBands(Surface&g,float fa,float fn,int warn,bool useCache=true){
 const Col&C=col();
 ArcFinal::Call calls[ArcFinal::kCalls];int nc=0;
 auto AB=[&](int a0,int a1,int r0,int r1,uint16_t c,unsigned a=16){if(a1<=a0)return;if(nc<ArcFinal::kCalls)calls[nc]={int16_t(a0),int16_t(a1),int16_t(r0),int16_t(r1),c,uint8_t(a)};++nc;};
 AB(int(kAirA0),int(kAirA1),221,228,rgb565(0x1a,0x2a,0x52),16);   // 空の溝
 const float span=kAirA1-kAirA0;
 uint16_t fill=warn==2?C.r:C.t;
 AB(int(kAirA0),int(kAirA0+span*fa),221,228,fill);
 AB(int(kAirA0),int(kAirA0+span*fa),226,228,C.w,A16(.45f));   // 外側のつや
 // 帰りに要る分（下から）: 7 度ごとに金と青を交互に（警告の間は赤と金）
 {int n=int(span*fn/7.f+.999f);for(int i=0;i<n;i++){float s0=kAirA0+i*7,s1=std::min(kAirA0+span*fn,s0+7);
   uint16_t c=(i&1)?(warn?C.r:C.t):C.g;if(s0<kAirA0+span*fa||warn)AB(int(s0),int(s1),219,230,c);}}
 const float la=kAirA0+span*fn;AB(int(la)-1,int(la)+1,213,237,C.i);AB(int(la),int(la)+1,215,235,warn==2?C.r:C.g);   // 帰還ライン（距離・かご・装備で動く）
 auto&F=gArcFinal;
 if(g.dry&&g.mark&&g.w==RW&&g.y0==0&&g.y1==RH){   // 印だけ取る道: 弧の画素の並び（gArcPix）から升に印を付ける（1 画素ずつ px を呼ばない）
  const int mcols=g.markCols();bool ok=true;
  for(int i=0;i<std::min(nc,ArcFinal::kCalls)&&ok;i++){const auto&k=calls[i];int slot=-1;auto&P=gArcPix;for(int e=0;e<ArcPixCache::kEnt;e++){const auto&E=P.e[e];if(E.on&&E.a0==k.a0&&E.a1==k.a1&&E.r0==k.r0&&E.r1==k.r1){slot=e;break;}}
   if(slot<0)slot=arcPixBuild(k.a0,k.a1,k.r0,k.r1);if(slot<0){ok=false;break;}
   const uint32_t*q=P.pool+P.e[slot].off;uint32_t last=~0u;for(int t=0;t<P.e[slot].n;t++){const uint32_t pos=q[t]&0x3FFFFu;const int y=int(pos/RW),x=int(pos-uint32_t(y)*RW);const uint32_t ti=uint32_t((y/Surface::kMarkH)*mcols+x/Surface::kMarkW);if(ti!=last){g.mark[ti]=1;last=ti;}}}
  if(ok)return la;}
 const bool full=useCache&&!g.mark&&!g.dry&&g.w==RW&&g.h==RH&&g.stride==RW&&g.y0==0&&g.y1==RH&&nc<=ArcFinal::kCalls;   // 印を取るとき（dry）は 1 画素ずつの道（px が印を立てる）
 bool same=full&&F.nLast==nc&&F.sw==g.swapped&&F.n>0;for(int i=0;same&&i<nc;i++)same=calls[i]==F.last[i];
 if(same){++F.hits;for(int i=0;i<F.n;i++)g.px[F.pos[i]]=F.colr[i];}
 else{
  const int m=std::min(nc,ArcFinal::kCalls);for(int i=0;i<m;i++){const auto&k=calls[i];arcBand(g,k.a0,k.a1,k.r0,k.r1,k.c,k.a);}
  if(full){F.nLast=-1;F.n=0;   // 描いた画素（並びの和）の色を読んで取っておく。並びが取れない弧があれば取っておかない
   if(!F.pos){
#ifdef ESP_PLATFORM
    F.pos=(uint32_t*)heap_caps_malloc(sizeof(uint32_t)*ArcFinal::kPix,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);F.colr=(uint16_t*)heap_caps_malloc(sizeof(uint16_t)*ArcFinal::kPix,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
    F.pos=new(std::nothrow) uint32_t[ArcFinal::kPix];F.colr=new(std::nothrow) uint16_t[ArcFinal::kPix];
#endif
   }
   bool ok=F.pos&&F.colr;int n=0;auto&P=gArcPix;
   for(int i=0;ok&&i<m;i++){const auto&k=calls[i];int slot=-1;for(int e=0;e<ArcPixCache::kEnt;e++){const auto&E=P.e[e];if(E.on&&E.a0==k.a0&&E.a1==k.a1&&E.r0==k.r0&&E.r1==k.r1){slot=e;break;}}
    if(slot<0){ok=false;break;}
    if(n+P.e[slot].n>ArcFinal::kPix){std::sort(F.pos,F.pos+n);n=int(std::unique(F.pos,F.pos+n)-F.pos);if(n+P.e[slot].n>ArcFinal::kPix){ok=false;break;}}   // 弧の帯は重なる（溝・中身・つや・帰りの分）。足す前に重なりをまとめる（深い所で帰りの分が弧の全長に広がると、重なりを数えたまま 16384 を超え、毎コマ描き直していた。2026-12-13）
    const uint32_t*q=P.pool+P.e[slot].off;for(int t=0;t<P.e[slot].n;t++)F.pos[n++]=q[t]&0x3FFFFu;}
   if(ok){std::sort(F.pos,F.pos+n);n=int(std::unique(F.pos,F.pos+n)-F.pos);for(int i=0;i<n;i++)F.colr[i]=g.px[F.pos[i]];
    F.n=n;F.nLast=nc;F.sw=g.swapped;for(int i=0;i<m;i++)F.last[i]=calls[i];++F.builds;}
  }
 }
 return la;
}
inline void drawAirArc(Surface&g,View&V,const Game&G,float tm){
 const Col&C=col();const float span=kAirA1-kAirA0;
 const float la=drawAirArcBands(g,clampf(G.air/G.fx.airMax,0,1),clampf(G.need/G.fx.airMax,0,1),G.warn);
 {Pt lp=arcPt(la,205);lab(g,V,U_kanki,int(lp.x)-24,int(lp.y)-6);}   // 「帰還」の札
 for(int i=1;i<10;i++){float ang=kAirA0+span*i/10.f;Pt p=arcPt(ang,225);rect(g,int(p.x)-1,int(p.y)-1,3,3,C.i,A16(.55f));}   // 1 割ごとの刻み
}
// ---- かご: 右上の弧（26 度 → 91 度）に枠の数だけ四角。入った分は色つき（アジ＝青・イカとタコ＝桃・星もの＝白）
inline void drawBasketArc(Surface&g,const Game&G,float tm){
 const Col&C=col();int cap=G.cap;if(cap<2)return;
 int bump=G.basketBump>0?int(std::lround(std::sin(G.basketBump*30)*2)):0;
 std::vector<uint16_t> filled;for(auto&c:G.cargo)for(int i=0;i<SP[c.kind].slots;i++)filled.push_back(c.kind==Star?C.w:c.kind==Aji?C.t:C.k);
 bool full=G.used()>=cap;
 for(int i=0;i<cap;i++){
  Pt p=arcPt(26+65.f*i/float(cap-1),216+bump);int x=int(std::lround(p.x))-5,y=int(std::lround(p.y))-5;
  bool on=i<int(filled.size()),pend=!on&&i<int(filled.size())+G.pending&&(int(tm*12)%2);
  if(on){rect(g,x,y,11,11,filled[i]);rect(g,x,y,11,1,rgb565(255,255,255),A16(.45f));}
  else{uint16_t c=pend?C.g:full?C.g:C.w;unsigned a=pend?16u:A16(.9f);rect(g,x,y,11,1,c,a);rect(g,x,y+10,11,1,c,a);rect(g,x,y,1,11,c,a);rect(g,x+10,y,1,11,c,a);if(pend)rect(g,x+3,y+3,5,5,C.g);}
 }
 bool hasStar=false;for(auto&c:G.cargo)if(c.kind==Star)hasStar=true;
 if(hasStar&&(int(tm*3)%2)){Pt p=arcPt(14,214);diamond(g,int(p.x),int(p.y),5,C.w);}
}
// かごの札: 右上（円の内側）。絵が取れないときは上の弧
inline void drawBasketRound(Surface&g,View&V,const Game&G,float tm){
 int bump=G.basketBump>0?int(std::lround(std::sin(G.basketBump*30)*2)):0;
 if(drawBasketTag(g,V,G,380,66,tm,bump)<0)drawBasketArc(g,G,tm);
}
// ---- 上の札（深さ・潮）・連鎖・逆流・浮上の札
// 警告の赤い縁（r=226〜232 の輪を 7 本、circ で混ぜたのと同じ画素・同じ回数）。画素の並びと重なりの回数を 1 回だけ作って取っておき、
// 毎コマは混ぜるだけにする（中点法の計算・範囲の確かめ・1 画素ずつの呼び出しを省く。深く潜ると毎コマ出る・2026-12-13）
struct RingPt{int16_t x,y;uint8_t n;};
inline const std::vector<RingPt>& warnRingPts(){
 static std::vector<RingPt> v;if(!v.empty())return v;
 std::vector<uint32_t> raw;   // (y<<16)|x を、circ と同じ順で（重なりも数える）
 for(int r=226;r<=232;r++){int x=r,y=0,e=1-r;auto P=[&](int X,int Y){if(X>=0&&Y>=0)raw.push_back(uint32_t(Y)<<16|uint32_t(X));};
  while(x>=y){P(RC+x,RC+y);P(RC-x,RC+y);P(RC+x,RC-y);P(RC-x,RC-y);P(RC+y,RC+x);P(RC-y,RC+x);P(RC+y,RC-x);P(RC-y,RC-x);y++;if(e<0)e+=2*y+1;else{x--;e+=2*(y-x)+1;}}}
 std::sort(raw.begin(),raw.end());
 for(size_t i=0;i<raw.size();){size_t j=i;while(j<raw.size()&&raw[j]==raw[i])j++;v.push_back({int16_t(raw[i]&0xFFFF),int16_t(raw[i]>>16),uint8_t(j-i)});i=j;}
 return v;
}
inline void warnRing(Surface&g,uint16_t c,unsigned a){
 if(!a)return;
 for(const RingPt&p:warnRingPts()){
  if(unsigned(p.x)>=unsigned(g.w)||unsigned(p.y-g.y0)>=unsigned(g.y1-g.y0))continue;
  if(g.mark&&g.dry){g.put(p.x,p.y,0);continue;}
  uint16_t v=g.get(p.x,p.y);for(int k=0;k<p.n;k++)v=a>=16?c:blend565(c,v,a);g.put(p.x,p.y,v);}
}
// 警告の赤い縁の濃さ（0 なら描かない）
inline unsigned warnAlpha(const Game&G){if(!G.warn||G.state!=State::Dive)return 0;const int warn=G.warn;const float tm=G.time;return A16((warn==2?.4f:.2f)*(.6f+.4f*std::sin(tm*(warn==2?10:5))));}
// 警告の縁を世界の面（CoreS3 相当の 311）へ描く（2026-12-13 利用者の決定 B）: 広げた後の中心が丸い面の半径 225.5〜232.5 に入る画素を 1 回だけ混ぜる。
// HUD の升に入らないので、升を広げる分と HUD を重ねる分が減る（縁は 1.5 倍の段になり、空気の弧の下に入る）
inline bool ringOnWorld=false;
inline const std::vector<uint32_t>& warnRingC3Pts(){static std::vector<uint32_t> v;if(!v.empty())return v;
 for(int y=0;y<CW;y++)for(int x=0;x<CW;x++){const float X=(float(x)+.5f)*1.5f-.5f-float(RC),Y=(float(y)+.5f)*1.5f-.5f-float(RC);const float d=std::sqrt(X*X+Y*Y);if(d>=225.5f&&d<=232.5f)v.push_back(uint32_t(y)*CW+uint32_t(x));}
 return v;}
inline void warnRingC3(Surface&w,uint16_t c,unsigned a){if(!a)return;for(uint32_t q:warnRingC3Pts()){const int y=int(q/CW),x=int(q-uint32_t(y)*CW);if(unsigned(y-w.y0)>=unsigned(w.y1-w.y0))continue;w.put(x,y,blend565(c,w.get(x,y),a));}}
inline void drawHudRound(Surface&g,View&V,const Game&G,float tm){
 const Col&C=col();const Diver&d=G.d;int warn=G.warn;
 drawAirArc(g,V,G,tm);drawBasketRound(g,V,G,tm);
 lab(g,V,U_air,66,262);
 // 深さ・潮（見本: 中央の少し上に 2 枚並ぶ）
 panel(g,190,26,40,18,C.c);{char b[16];fmtI(b,sizeof b,"",int(d.y/TILE*5+6),"m");num(g,V,b,226,27,'w',2);}
 panel(g,234,26,52,18,C.c);lab(g,V,d.y>dive3::deepY()?U_tide_haze:U_tide,260,27,1);
 if(G.sea12){panel(g,146,26,40,18,C.c);char b[12];fmtII(b,sizeof b,G.sb.zone+1,G.nz);num(g,V,b,166,27,'w',1);}
 drawCountHud(g,V,G,tm,98,52);   // 取った数（勢いのある字）
 // 連鎖（右上）
 if(G.chain>=2){panel(g,300,90,76,18,C.g,.88f);int w=lab(g,V,U_rensa,304,92);numI(g,V,"x",G.chain,304+w+2,91,'g');rect(g,302,106,int(std::lround(72*clampf(G.chainT/T.chainWin,0,1))),2,C.g);}
 // 逆流
 if(G.inCurrent){lab(g,V,U_gyaku,RC,52,1);for(int i=0;i<3;i++){int dir=G.inCurrent->vx<0?-1:1,ax=RC+dir*(i*7+(int(tm*20)%7)-10);rect(g,ax,72,4,1,C.s);rect(g,ax,71,1,3,C.s);}}
 // あと N（帰りの目盛りの上の端の内側）
 if(warn&&(int(tm*4)%2)){float fn=clampf(G.need/G.fx.airMax,0,1);Pt p=arcPt(kAirA0+(kAirA1-kAirA0)*fn,196);int w=lab(g,V,U_ato,int(p.x)-8,int(p.y)-6);numI(g,V,"",std::max(0,int(G.air-G.need+3)),int(p.x)-8+w+2,int(p.y)-7,'r');}
 // 浮上の札（下の中央・A/B のボタンでも同じ）。押し続けの進み具合の帯は札の下
 {const int B_X=204,B_Y=401,B_W=58,B_H=38;bool hot=warn>0,on=G.returning;
  panel(g,B_X,B_Y,B_W,B_H,hot?C.r:on?C.g:C.c,.92f);
  int up=on?(int(tm*8)%4):hot?(int(tm*5)%2)*2:0;uint16_t tc=hot?C.r:C.g;for(int i=0;i<9;i++)rect(g,B_X+B_W/2-i,B_Y+5+i-up,i*2+1,1,tc);
  lab(g,V,on?U_modoru:U_fujo,B_X+B_W/2,B_Y+17,1);
  float prog=-1;if(G.ptr.on&&G.ptr.kind==PtrKind::Btn)prog=(G.real-G.ptr.t0)/T.btnHold;else if(G.kb.on&&!G.kb.used)prog=(G.real-G.kb.t0)/T.btnHold;
  if(prog>=0)rect(g,B_X+4,B_Y+B_H-5,int(std::lround((B_W-8)*clampf(prog,0,1))),3,C.g);}
 // 赤い縁（警告。丸い枠のすぐ内側）
 if(!ringOnWorld)warnRing(g,C.r,warnAlpha(G));   // 世界の面へ描いたとき（CoreS3 相当）は描かない
}
// ---- 結果（見本 stopwatch_03_result）。出口の札を押す／A・B で次へ
inline void drawResultRound(Surface&g,View&V,const Game&G,float tm){
 const Col&C=col();Result R=G.result();float t=G.endT;const float K=1.35f;
 fillRect(g,g.bounds(),C.i);disc(g,RC,RC,176,rgb565(0x13,0x22,0x4a),A16(.55f));disc(g,RC,RC,110,rgb565(0x1a,0x2e,0x5e),A16(.35f));
 for(int r=228;r<=231;r++)circ(g,RC,RC,r,C.b,12,0);   // ふちの破線
 lab(g,V,R.autoReturned?U_auto:R.rescued?U_rescue:U_result,RC,40,1,K);
 if(R.autoReturned){char b[16];fmtII(b,sizeof b,R.autoKept,R.autoKept+R.autoLost);num(g,V,b,RC+68,41,'g',1);}   // 上の行は「自動帰還 5/6」だけ
 int rows=0;for(int k=0;k<4;k++)if(R.n[k])rows++;rows++;   // 魚の種類の行 + かけらの行
 int rowH=rows<=3?50:34,y0=rows<=3?77:76,i=0,shown=0;static const int kU[4]={U_aji,U_ika,U_tako,U_star};
 for(int k=0;k<4;k++)if(R.n[k]){int cy=y0+i*rowH+rowH/2;
  if(t>.3f+i*.28f){spr(g,V.art.sushi[k],0,128,cy-4,false,0,rows<=3?1.35f:1.f,rows<=3?1.35f:1.f);lab(g,V,kU[k],164,cy-11,0,K);numI(g,V,"x",R.n[k],252,cy-15,'w',0,false,K);numI(g,V,"Y",R.val[k],349,cy-15,'g',2,false,K);shown+=R.val[k];}
  i++;}
 {int cy=y0+i*rowH+rowH/2;if(t>.3f+i*.28f){diamond(g,138,cy,7,C.s);lab(g,V,U_shard,164,cy-11,0,K);numI(g,V,"x",R.shards,252,cy-15,'w',0,false,K);int rest=R.score-shown;numI(g,V,"Y",rest>0?rest:0,349,cy-15,'g',2,false,K);}i++;}
 int dv=y0+i*rowH+(rows<=3?23:12);float t2=.6f+i*.28f;
 if(R.autoReturned&&t>t2){lab(g,V,U_repair,118,dv+40,0,K);numI(g,V,"Y",R.repair,349,dv+38,'r',2,false,K);}   // 修理代 −¥42（合計の下の別の行）
 if(t>t2){rect(g,110,dv,247,1,C.b);lab(g,V,U_total,118,dv+14,0,K);int sc=int(std::lround(R.score*clampf((t-t2)/.8f,0,1)));numI(g,V,"Y",sc,349,dv+8,'w',2,true,1.5f);}
 if(t>t2+.9f){int y=dv+(R.autoReturned?64:53);int w=lab(g,V,U_bestchain,150,y);numI(g,V,"x",R.bestChain,150+w+4,y-1,'g');int x2=150+w+4+numWidth("x0")+10;lab(g,V,U_time,x2,y);numI(g,V,"",int(R.time),x2+34,y-1);
  for(int s=0;s<3;s++){bool on=s<R.stars;diamond(g,RC-28+s*28,dv+95,11,on?C.g:rgb565(0x41,0x3A,0x72));if(on)diamond(g,RC-28+s*28,dv+95,5,C.w);}}
 if(t>t2+1.4f){int by=dv+126;bool b=(int(tm*2)%2)==0;panel(g,RC-66,by,132,28,b?C.g:C.b,.95f);if(V.art.again.ok())labRef(g,V.art.again,0,RC,by+6,1,1);else text5(g,RC-9,by+10,"TAP",C.g);}   // 「タップでもう一度」（見本の「港へ帰る」の札はまだ無い）}
}
// ---- 画質「中・軽」の送り方（2026-12-13）: 丸い面 F へは HUD の升（16x8）だけを 2 倍に広げて HUD を描き、それ以外の升は送るときに半分の面から 2 倍にして作る（composeRow）。
// 世界を丸い面へ広げる PSRAM への書き込み（1 コマ約 15ms）が HUD の升の分だけになる。HUD の升は、HUD を書かずに印だけ取る道（Surface::dry）で決める
struct HudMask{static constexpr int NC=(RW+Surface::kMarkW-1)/Surface::kMarkW,NR=(RH+Surface::kMarkH-1)/Surface::kMarkH;uint8_t m[NR*NC];void clear(){std::fill(m,m+NR*NC,uint8_t(0));}void all(){std::fill(m,m+NR*NC,uint8_t(1));}};
// 印のある升だけ、半分の面 H を丸い面 F へ 2 倍に広げる（F.span の内側だけ）
inline void upscaleMarked(Surface&F,const Surface&H,const HudMask&M){
 constexpr int TW=Surface::kMarkW,TH=Surface::kMarkH;
 for(int Y=0;Y<RH;Y++){const uint8_t*mr=M.m+(Y/TH)*HudMask::NC;int a=0,b=RW;if(F.span){a=F.span[2*Y];b=F.span[2*Y+1];if(a>=b)continue;}
  const uint16_t*s=halfRow(H,Y);uint16_t*d=F.row(Y);
  if(isC3(H)){const uint16_t*X=c3X();for(int t=a/TW;t*TW<b;t++){if(!mr[t])continue;const int x0=std::max(a,t*TW),x1=std::min(b,(t+1)*TW);if(c3Smooth)c3SmoothRow(d+x0,Y,x0,x1,H.px,H.swapped);else for(int x=x0;x<x1;x++)d[x]=s[X[x]];}continue;}
  for(int t=a/TW;t*TW<b;t++){if(!mr[t])continue;const int x0=std::max(a,t*TW)&~1,x1=std::min(RW,std::min(b,(t+1)*TW)+1)&~1;for(int x=x0;x<x1;x+=2){const uint16_t v=s[x>>1];d[x]=v;d[x+1]=v;}}}
}
// 送る 1 行（行 Y の [x0,x1)）を out へ作る: 印のある升は F から、ほかは半分の面 H を 2 倍に。F・H は丸い面・半分の面の画素（行の幅 RW・HW）
inline void composeRow(uint16_t*out,int Y,int x0,int x1,const uint16_t*F,const uint16_t*H,const HudMask&M,bool c3=false,bool smooth=false){   // c3: H は CoreS3 相当の 311 の面（1.5 倍）
 constexpr int TW=Surface::kMarkW,TH=Surface::kMarkH;const uint8_t*mr=M.m+(Y/TH)*HudMask::NC;const uint16_t*fr=F+size_t(Y)*RW;
 if(c3){const uint16_t*hr=H+size_t(c3Y(Y))*CW;const uint16_t*X=c3X();
  for(int x=x0;x<x1;){const int t=x/TW,xe=std::min(x1,(t+1)*TW);if(mr[t]){std::memcpy(out+(x-x0),fr+x,size_t(xe-x)*2);x=xe;}else if(smooth){c3SmoothRow(out+(x-x0),Y,x,xe,H);x=xe;}else for(;x<xe;x++)out[x-x0]=hr[X[x]];}
  return;}
 const uint16_t*hr=H+size_t(Y>>1)*HW;
 for(int x=x0;x<x1;){const int t=x/TW,xe=std::min(x1,(t+1)*TW);
  if(mr[t]){std::memcpy(out+(x-x0),fr+x,size_t(xe-x)*2);x=xe;}else for(;x<xe;x++)out[x-x0]=hr[x>>1];}
}
// ---- 全部。out は丸い面（466x466）。half（HW x HW の面）を渡すと画質「中・軽」: 世界を half へ描いて out へ 2 倍に広げ、HUD は out へ 466 で重ねる。
// half は 1 画素おきの面（subSurface）: 決まり・座標は VIEW_ROUND のまま（見える範囲は高と同じ）。sub でない半分の面（拡大の形）は座標が半分として扱う（今は使わない）。
// 世界と HUD を分けて呼べる: drawWorldRound（世界・half なら half へ）→ drawOverlayRound（HUD。out へ）。mask を渡すと送りで作る形（composeRow）: HUD の升だけを広げる
inline Pt drawWorldRound(Surface&out,View&V,const Game&G,Surface*half){
 const Col&C=col();const float tm=G.time;const Diver&d=G.d;
 ringOnWorld=false;
 if(!half){return drawScene(out,V,G,false);}
 Pt c0=drawScene(*half,V,G,false);const int cx=int(c0.x),cy=int(c0.y);Surface&w=*half;   // 世界の物（救助の浮き・自動帰還の尾）と浮上の白みは半分の面へ
 if(G.state==State::Rescue)spr(w,V.art.uki,unsigned(int(tm*8))%4,int(std::lround(d.x))-cx+26,int(std::lround(d.y))-cy-34+std::sin(tm*6)*2);
 if(G.state==State::Auto)for(int i=0;i<5;i++)rect(w,int(std::lround(d.x))-cx-d.face*(30+i*7)-2,int(std::lround(d.y))-cy+int(std::lround(std::sin(tm*20+i)*3)),4,2,i&1?C.g:C.w,A16(.9f-i*.15f));
 if(G.state==State::Surface)rect(w,0,0,w.w,w.h,C.w,std::min(16u,A16(clampf(G.endT/1.5f,0,1)*.85f)));
 if(isC3(w)){ringOnWorld=true;warnRingC3(w,C.r,warnAlpha(G));}
 return c0;
}
inline void drawOverlayRound(Surface&out,View&V,const Game&G,float k,int cx,int cy,bool worldOnHalf=false){   // half: 決まりの座標が半分（2 倍の位置へ）。worldOnHalf: 世界の上の物は世界の面へ描いた
 const Col&C=col();const float tm=G.time;const Diver&d=G.d;const bool half=k!=1.f;   // k: 決まりの座標から丸い面への倍率（CoreS3 相当は 1.5）
 // 世界の上の物（指の印・波紋・売値の文字・救助）
 if(G.ptr.on&&G.ptr.kind==PtrKind::Charge){int x0=int(G.ptr.x0*k),y0=int(G.ptr.y0*k);rect(out,x0-3,y0,7,1,C.w);rect(out,x0,y0-3,1,7,C.w);}
 for(auto&p:G.pops)if(p.screen)drawPop(out,V,p,p.sx*k,p.sy*k);
 for(auto&r:G.ripples)circ(out,int(r.x*k),int(r.y*k),int((3+r.t*50)*k),C.w,0,0,r.t>.18f?A16(.4f):16u);
 if(!half&&!worldOnHalf&&G.state==State::Rescue)spr(out,V.art.uki,unsigned(int(tm*8))%4,int(std::lround(d.x))-cx+26,int(std::lround(d.y))-cy-34+std::sin(tm*6)*2);
 if(!half&&!worldOnHalf&&G.state==State::Surface)rect(out,0,0,RW,RH,C.w,std::min(16u,A16(clampf(G.endT/1.5f,0,1)*.85f)));
 if(G.state==State::Dive){drawHudRound(out,V,G,tm);drawDunHud(out,V.art.dun,G);}
 else{drawAirArc(out,V,G,tm);drawBasketRound(out,V,G,tm);}
 if(G.state==State::Rescue){panel(out,RC-64,170,128,26,C.r);lab(out,V,U_rescue,RC,174,1);}
 if(G.state==State::Auto){panel(out,RC-76,160,152,44,C.g);lab(out,V,U_auto,RC,167,1);char b[16];fmtII(b,sizeof b,G.autoKept,G.autoKept+G.autoLost);num(out,V,b,RC,184,'g',1);
  if(!half&&!worldOnHalf)for(int i=0;i<5;i++)rect(out,int(std::lround(d.x))-cx-d.face*(30+i*7)-2,int(std::lround(d.y))-cy+int(std::lround(std::sin(tm*20+i)*3)),4,2,i&1?C.g:C.w,A16(.9f-i*.15f));}
 drawHomeArrow(out,V,G,tm,RC,RC,170,170,true);
 if(G.state==State::Surface)lab(out,V,U_kikan,RC,200,1);
}
// mask: null なら世界を out へ全部広げる。渡すと HUD の升だけ広げ、mask に送りの形（composeRow）の印を残す（結果の画面は全部の升）
inline void drawDiveRound(Surface&out,View&V,const Game&G,Surface*half=nullptr,HudMask*mask=nullptr){
 if(G.state==State::Result){drawResultRound(out,V,G,G.time);if(mask)mask->all();return;}
 const Pt c0=drawWorldRound(out,V,G,half);const int cx=int(c0.x),cy=int(c0.y);const float hk=half&&!half->sub?float(RW)/float(half->w):1.f;   // hk: 決まりの座標から丸い面への倍率（CoreS3 相当 1.5・拡大の形 2）
 const uint32_t t0=d3clock?d3clock():0;
 if(half&&mask){mask->clear();{Surface m=out;m.mark=mask->m;m.dry=true;drawOverlayRound(m,V,G,hk,cx,cy,half!=nullptr);}const uint32_t td=d3clock?d3clock():0;upscaleMarked(out,*half,*mask);if(d3clock)roundProfUs[2]+=d3clock()-td;}   // HUD を書かずに升の印だけ取り、その升だけ広げる
 else if(half)upscale2(out,*half);
 const uint32_t t1=d3clock?d3clock():0;
 drawOverlayRound(out,V,G,hk,cx,cy,half!=nullptr);
 if(d3clock){roundProfUs[0]+=t1-t0;roundProfUs[1]+=d3clock()-t1;}
}
}
