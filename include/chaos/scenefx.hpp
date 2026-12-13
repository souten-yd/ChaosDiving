// 一枚絵（題・港・店・嵐・沖）の動き・天気・時間帯の本体の描画。
// 参照描画は tools/scenefx/sfx.py（設計 docs/redesign/v3/scenefx/SCENEFX.md）。同じ整数の式で書き、host の試験（test/test_scenefx.cpp）が
// tools/scenefx/golden.json の 18 条件と同じ CRC32 を出すことで、式が揃っていることを確かめる。
// Arduino・M5 に依存しない（firmware と host が同じコード）。
//
// 使い方: 画面を開いたとき begin() で組（色×領域）の番号の表を作り、毎コマ draw() を下地の代わりに呼ぶ（この後に札を描く）。
//   CoreS3: 面は 320x240・round=false。丸い画面: 面は 466x466・round=true（外へ伸ばすのもこの中）。
// 気を付けた点（設計書 10 章）: 負の数の右シフトは切り下げ（算術シフト）・割り算は負にならない数にだけ使い、負になりうる所は floorDiv を使う・
//   乱数 hsh は 32bit 符号なし・565 への変換は切り捨て。
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include "scenefx_data.hpp"
#include "engine/format.hpp"
#include "engine/gfx.hpp"
namespace chaos{
namespace scenefx{
using engine::Surface;
// ---- 小さな絵の名前（assets/v2/fx/sx_*.png・束 scr_fx.cds）。並びは SP_*
enum Sp:uint8_t{SP_CLOUD0,SP_GULL0=3,SP_GULLF0=6,SP_WALKA0=9,SP_WALKB0=13,SP_UMBRELLA=17,SP_LANTERN,SP_FLAG0,SP_DRY0=24,SP_BOAT=28,SP_MOON,SP_BUBBLE0,SP_WCAP0=32,SP_COUNT=35};
inline constexpr const char* kSpName[SP_COUNT]={"sx_cloud_0","sx_cloud_1","sx_cloud_2","sx_gull_0","sx_gull_1","sx_gull_2","sx_gullf_0","sx_gullf_1","sx_gullf_2",
 "sx_walka_0","sx_walka_1","sx_walka_2","sx_walka_3","sx_walkb_0","sx_walkb_1","sx_walkb_2","sx_walkb_3","sx_umbrella","sx_lantern",
 "sx_flag_0","sx_flag_1","sx_flag_2","sx_flag_3","sx_flag_4","sx_dry_0","sx_dry_1","sx_dry_2","sx_dry_3","sx_boat","sx_moon","sx_bubble_0","sx_bubble_1","sx_wcap_0","sx_wcap_1","sx_wcap_2"};
inline constexpr const char* kFxPackFile="scr_fx.cds";   // scr_ で始まるので releaseScreens が手放す
struct SprRef{const uint8_t*px=nullptr;int w=0,h=0;uint16_t key=0xF81F;};
// ---- 整数の道具
inline uint32_t xs32(uint32_t x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
inline uint32_t hsh(uint32_t a,uint32_t b=0,uint32_t c=0){uint32_t x=a*0x9E3779B1u+b*0x85EBCA6Bu+c*0xC2B2AE35u+1u;return xs32(xs32(xs32(x|1u)));}
inline int floorDiv(int a,int b){int q=a/b;return (a%b!=0&&((a<0)!=(b<0)))?q-1:q;}
inline int posMod(int a,int n){int m=a%n;return m<0?m+n:m;}
inline int clampi(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
inline int lerpI(int a,int b,int w){return a+(((b-a)*w)>>8);}
inline int lerp2(int a,int b,int k){return (a*(256-k)+b*k)>>8;}
inline int sin8(int64_t i){return kSin8[i&255];}
struct C3{int r,g,b;};
inline C3 hx(uint32_t v){return {int((v>>16)&255),int((v>>8)&255),int(v&255)};}
inline uint16_t p565(C3 c){return uint16_t(((c.r>>3)<<11)|((c.g>>2)<<5)|(c.b>>3));}
inline C3 u565(uint16_t v){int r=v>>11,g=(v>>5)&63,b=v&31;return {r<<3|r>>2,g<<2|g>>4,b<<3|b>>2};}
inline C3 mix3(C3 a,C3 b,int t){return {(a.r*(256-t)+b.r*t)>>8,(a.g*(256-t)+b.g*t)>>8,(a.b*(256-t)+b.b*t)>>8};}
// ---- 時間帯と天気
struct Env{int minute=-1;uint8_t weather=0;uint32_t seed=1;int8_t forceTod=-1;};   // minute<0 は画面の既定の時間帯（日本時間の分 0..1439）
// 分 → (前, 次, 混ぜ具合 0..256)。境の時刻から kTodBlendMin 分かけて移る
inline void todState(int minute,int&a,int&b,int&k){
 int cur=3;for(int i=0;i<4;i++)if(minute>=kTodStartMin[i])cur=i;if(minute<kTodStartMin[0])cur=3;
 int st=kTodStartMin[cur],prev=(cur+3)&3;
 if(st<=minute&&minute<st+kTodBlendMin){a=prev;b=cur;k=(minute-st)*256/kTodBlendMin;}else{a=b=cur;k=0;}
}
inline uint8_t weatherOf(int day,int tide){return day==7?uint8_t(W_STORM):uint8_t(tide==0?W_CLEAR:tide==1?W_FOG:W_RAIN);}   // tide: 0=Clear 1=Haze 2=Current
// 時刻（UTC の秒）→ 日本時間の分 0..1439。時計が合っていない（epoch が小さい）ときは -1
inline int minuteOfUtc(uint64_t utcSec,bool valid){if(!valid)return -1;return int(((utcSec+9*3600)/60)%1440);}
struct Ec{   // 描くための条件（Env から決まる）
 const Wx*w=nullptr;int weather=0,ta=0,tb=0,tk=0,lamp=0,night=0,dawn=0,wind0=0;uint32_t seed=1;
 int wind(int64_t t)const{return clampi(wind0+((sin8(t>>5)*(wind0>>2))>>7),0,255);}
 C3 todmix(const uint32_t*tbl)const{return mix3(hx(tbl[ta]),hx(tbl[tb]),tk);}
};
inline Ec makeEc(const Scene&sc,const Env&e){
 Ec c;c.weather=sc.forceWeather>=0?sc.forceWeather:e.weather&3;c.w=&kWx[c.weather];c.seed=e.seed;
 if(e.forceTod>=0){c.ta=c.tb=e.forceTod&3;c.tk=0;}
 else if(e.minute<0){c.ta=c.tb=sc.defaultTod;c.tk=0;}
 else todState(e.minute%1440,c.ta,c.tb,c.tk);
 c.lamp=std::max(lerp2(kTodLamp[c.ta],kTodLamp[c.tb],c.tk),int(c.w->lamp));
 c.night=lerp2(c.ta==3?256:0,c.tb==3?256:0,c.tk);c.dawn=lerp2(c.ta==0?256:0,c.tb==0?256:0,c.tk);
 c.wind0=clampi(c.w->wind+int(hsh(e.seed,77)%24),0,255);return c;
}
// ---- 色の変換（時間帯 → 天気 → 稲光）。1 色ずつ。表を作る時と小さな絵を描く時に使う
inline C3 grade1(C3 rgb,int region,int tod,const Scene*sc,int c565){
 if(sc&&c565>=0){int f=-1;for(int i=0;i<sc->nRemap;i++){const Remap&m=sc->remap[i];if(m.region==region&&m.src565==c565)f=i;}
  if(f>=0&&((sc->remap[f].has>>tod)&1))return hx(sc->remap[f].dst[tod]);}
 const int16_t*g=sc?sc->grade[tod][region]:kGradeDefault[tod][region];
 return {clampi(((rgb.r*g[0])>>6)+g[3],0,255),clampi(((rgb.g*g[1])>>6)+g[4],0,255),clampi(((rgb.b*g[2])>>6)+g[5],0,255)};
}
inline C3 weather1(C3 rgb,int region,int tod,const Ec&env,const Scene*sc){
 if(region==R_FIX||(sc&&!sc->weatherTint))return rgb;
 const Wx&w=*env.w;int k=(region==R_SKY||region==R_CLOUD||region==R_SUN)?w.kSky:(region==R_GLOW||region==R_NEON)?0:w.kOther;
 if(k)rgb=mix3(rgb,hx(w.mix[tod]),k);
 if(region!=R_GLOW&&region!=R_NEON&&w.mul!=64)rgb={rgb.r*w.mul>>6,rgb.g*w.mul>>6,rgb.b*w.mul>>6};
 return rgb;
}
inline C3 colorFor(C3 rgb,int region,const Ec&env,const Scene*sc,int flash,int c565,int pulse){
 C3 ca=weather1(grade1(rgb,region,env.ta,sc,c565),region,env.ta,env,sc);
 if(env.tk)ca=mix3(ca,weather1(grade1(rgb,region,env.tb,sc,c565),region,env.tb,env,sc),env.tk);
 if(region==R_NEON&&pulse!=64)ca={clampi(ca.r*pulse>>6,0,255),clampi(ca.g*pulse>>6,0,255),clampi(ca.b*pulse>>6,0,255)};
 if(flash&&region!=R_FIX)ca=mix3(ca,hx(kFlashColor),flash*((region==R_SKY||region==R_CLOUD)?kFlashKSky:kFlashKOther)>>8);
 return ca;
}
constexpr int kHazeN=8;
// ---- 開いている画面 1 枚ぶんの状態
struct State{
 int id=-1;uint8_t*cls=nullptr;               // 320*240 の組の番号（PSRAM）
 uint16_t c565[256]{};uint8_t reg[256]{};int nClass=0;
 SprRef spr[SP_COUNT];bool haveSpr=false;
 // 表の作り直しの鍵と、作った表
 uint64_t tabKey=~uint64_t(0);uint16_t tab[256]{},lit[256]{};
 uint16_t hazeTab[kHazeN+1][256]{},hazeLit[kHazeN+1][256]{};bool hazeOk=false;uint64_t hazeKey=~uint64_t(0);
 int16_t hz[240]{};bool hasHaze=false;C3 hcol{0,0,0};
 bool ready()const{return cls!=nullptr;}
 int regionAt(int x,int y)const{return reg[cls[y*320+x]];}
};
// 小さな絵の束（scr_fx.cds）から名前で引く。無い絵は描かない
inline void bindSprites(State&st,const engine::SpriteSet*fx){
 st.haveSpr=false;for(auto&s:st.spr)s=SprRef{};
 if(!fx||!fx->valid())return;int ok=0;
 for(int i=0;i<SP_COUNT;i++){int k=fx->find(kSpName[i]);engine::SpriteInfo si;engine::Frame f;if(k<0||!fx->sprite(unsigned(k),si)||!si.count||!fx->frame(si.first,f))continue;st.spr[i]={f.px,f.w,f.h,fx->key()};++ok;}
 st.haveSpr=ok==SP_COUNT;
}
// 画面を開いたとき 1 回。bg は 320x240 の下地（scr_*.cdl）。alloc で組の番号の表（76,800 バイト）を取る。
// 取れない・下地の大きさが違う・組が 256 を超えるときは false（呼び出し側は今の下地のまま描く）。patch（旗・干物を消す点）はここで打つ
inline bool begin(State&st,int id,const engine::LayerView&bg,void*(*alloc)(size_t)){
 if(id<0||id>=S_COUNT||bg.w!=320||bg.h!=240||bg.tiles||!bg.px||!alloc)return false;
 const Scene&sc=kScenes[id];uint8_t*cls=static_cast<uint8_t*>(alloc(320*240));if(!cls)return false;
 // patch を位置の順に（高々 128 点）
 int pidx[128];int np=std::min(sc.nPatch,128);for(int i=0;i<np;i++)pidx[i]=i;
 auto ppos=[&](int i){return sc.patch[i].y*320+sc.patch[i].x;};
 for(int i=1;i<np;i++){int v=pidx[i],j=i-1;while(j>=0&&ppos(pidx[j])>ppos(v)){pidx[j+1]=pidx[j];j--;}pidx[j+1]=v;}
 int pi=0;st.nClass=0;int16_t hashTab[1024];for(auto&h:hashTab)h=-1;
 const uint8_t*r=sc.regionRle;int pos=0;bool over=false;
 for(int i=0;i+1<sc.nRle&&pos<320*240;i+=2){
  int region=r[i],n=r[i+1]+1;
  for(int k=0;k<n&&pos<320*240;k++,pos++){
   uint16_t v=bg.pixelAt(size_t(pos));
   while(pi<np&&ppos(pidx[pi])<pos)pi++;
   if(pi<np&&ppos(pidx[pi])==pos)v=sc.patch[pidx[pi]].c565;
   uint32_t key=uint32_t(v)*16+uint32_t(region);uint32_t h=(key*2654435761u)>>22;int idx=0;
   for(;;){int e=hashTab[h];
    if(e<0){if(st.nClass>=256){over=true;break;}idx=st.nClass++;st.c565[idx]=v;st.reg[idx]=uint8_t(region);hashTab[h]=int16_t(idx);break;}
    if(st.c565[e]==v&&st.reg[e]==region){idx=e;break;}
    h=(h+1)&1023;}
   cls[pos]=uint8_t(idx);
  }
 }
 if(over||pos!=320*240){return false;}   // 取った表は呼び出し側が free する（st.cls には入れない）
 st.cls=cls;st.id=id;st.tabKey=st.hazeKey=~uint64_t(0);return true;
}
inline void end(State&st,void(*release)(void*)){if(st.cls&&release)release(st.cls);st.cls=nullptr;st.id=-1;}
// ---- 色の表
inline void buildTables(State&st,const Scene&sc,const Ec&env,int flash,int pulse){
 for(int i=0;i<st.nClass;i++){
  int region=st.reg[i];C3 o=u565(st.c565[i]);C3 c=colorFor(o,region,env,&sc,flash,st.c565[i],pulse);st.tab[i]=p565(c);
  C3 warm{clampi(o.r*72>>6,0,255),o.g*58>>6,o.b*40>>6};
  bool plain=region==R_FIX||region==R_SKY||region==R_CLOUD||region==R_GLOW||region==R_NEON;
  st.lit[i]=p565(plain?c:mix3(c,warm,150));
 }
}
inline void buildHaze(State&st){
 for(int l=0;l<=kHazeN;l++)for(int i=0;i<st.nClass;i++){
  if(l==0){st.hazeTab[0][i]=st.tab[i];st.hazeLit[0][i]=st.lit[i];continue;}
  int k=kFogK[st.reg[i]]*l>>3;
  st.hazeTab[l][i]=p565(mix3(u565(st.tab[i]),st.hcol,k));st.hazeLit[l][i]=p565(mix3(u565(st.lit[i]),st.hcol,k));
 }
}
// 霧・朝靄の強さを絵の行ごとに（1/16 段・0..128）。霧でも朝でもなければ hasHaze=false。clipY より下は 0
inline void hazeRows(State&st,const Scene&sc,const Ec&env,int64_t t){
 st.hasHaze=false;if(sc.indoor)return;
 const Prof*prof;int np,lvl;C3 col;bool mist;
 if(env.w->fog){prof=sc.fog;np=sc.nFog;lvl=256;col=env.todmix(env.w->mix);mist=false;}
 else if(env.weather==W_CLEAR&&env.dawn>0){prof=sc.mist;np=sc.nMist;lvl=env.dawn;col=hx(kMistColor);mist=true;}
 else return;
 if(np<=0)return;
 int wind=env.wind(t);std::memset(st.hz,0,sizeof st.hz);
 for(int y=0;y<std::min(240,int(sc.clipY));y++){
  int base;
  if(y<prof[0].y)base=mist?0:prof[0].dens*16;
  else if(y>=prof[np-1].y)base=mist?0:prof[np-1].dens*16;
  else{int i=0;while(i+1<np&&!(prof[i].y<=y&&y<prof[i+1].y))i++;
   base=prof[i].dens*16+floorDiv((prof[i+1].dens-prof[i].dens)*16*(y-prof[i].y),prof[i+1].y-prof[i].y);}
  if(base<=0)continue;
  int w=(sin8(y*5+((t*(6+(wind>>3)))>>6))*40+sin8(y*13-((t*5)>>6)+80)*20)>>7;
  st.hz[y]=int16_t(clampi((base+w)*lvl>>9,0,kHazeN*16));
 }
 st.hasHaze=true;st.hcol=col;
}
// ---- 描く
// 窓（下地の一部の行だけを、好きな y に置いて描く。釣りの空・水平線）: oy=絵の 0 行目を置く画面の y・y0..y1=描く絵の行（0..240）。無ければ今まで通り全面
struct Win{int oy=0,y0=0,y1=240;bool plain=false;};   // plain=下地（時間帯・天気の色・海のゆらぎ）だけ描き、雲・鳥・星・雨などの動くものは描かない（窓の上を埋める元の行を作る）
struct Fr{
 Surface&g;State&st;const Scene&sc;const Ec&env;int64_t t;bool round;int W,H,ox,oy,cy;int flash=0,flS=0;uint32_t flH=0;int clipLo=-1000000,clipHi=1000000;int ry0=0,ry1=240;
 Fr(Surface&g_,State&st_,const Scene&sc_,const Ec&e_,int64_t t_,bool r):g(g_),st(st_),sc(sc_),env(e_),t(t_),round(r),W(r?466:320),H(r?466:240),ox(r?sc_.ox:0),oy(r?sc_.oy:0),cy(sc_.clipY){}
 int regionAt(int x,int y)const{int sy=y-oy;if(sy>=240)return R_FIX;sy=clampi(sy,0,239);return st.regionAt(clampi(x-ox,0,319),sy);}
 uint16_t rd(int x,int y)const{return g.get(x,y);}
 void wr(int x,int y,uint16_t c){g.row(y)[x]=g.swapped?engine::swap16(c):c;}
 void put(int x,int y,uint16_t c,uint32_t mask=0){if(x<0||y<0||x>=W||y>=H||x>=g.w||y>=g.h||y<clipLo||y>=clipHi)return;if(mask&&!((mask>>regionAt(x,y))&1))return;wr(x,y,c);}
 // 小さな絵。色は領域 region の決まりで変換（1 枚 8 色ほどなので色ごとに 1 回）。霧の日は描く行の段で寄せる
 void blit(int si,int x,int y,int region,bool flip=false,uint32_t mask=0,int fl=0){
  const SprRef&s=st.spr[si];if(!s.px)return;
  int cv[24],cl[24];uint16_t cc[24];int nc=0;
  for(int j=0;j<s.h;j++)for(int i=0;i<s.w;i++){
   int sx=flip?s.w-1-i:i;const uint8_t*q=s.px+(size_t(j)*s.w+sx)*2;uint16_t v=uint16_t(q[0]|(q[1]<<8));if(v==s.key)continue;
   int l=0;if(st.hasHaze){int yy=y+j-oy;if(yy<240)l=(st.hz[clampi(yy,0,239)]+8)>>4;}
   int f=-1;for(int k=0;k<nc;k++)if(cv[k]==v&&cl[k]==l){f=k;break;}
   uint16_t c;
   if(f>=0)c=cc[f];
   else{C3 co=colorFor(u565(v),region,env,nullptr,fl,-1,64);if(l)co=mix3(co,st.hcol,kFogK[region]*l>>3);c=p565(co);if(nc<24){cv[nc]=v;cl[nc]=l;cc[nc]=c;nc++;}}
   put(x+i,y+j,c,mask);
  }
 }
};
constexpr uint32_t kMaskSky=(1u<<R_SKY)|(1u<<R_CLOUD)|(1u<<R_SUN),kMaskWater=(1u<<R_SEA)|(1u<<R_GLINT),kMaskObj=1u<<R_OBJ,kMaskSea=1u<<R_SEA,kMaskSkyOnly=1u<<R_SKY;
constexpr uint8_t kB4Row[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
// 下地を組の表で塗る。海のゆらぎ・暖簾・人の小さな動き・灯りの溜まりは「どの画素を読むか」を変えるだけ
inline void baseLayer(Fr&fr){
 State&st=fr.st;const Scene&sc=fr.sc;const Ec&env=fr.env;int64_t t=fr.t;int wind=env.wind(t);
 struct Pool{int cx,cy,rx,ry,lv,fl;bool flick;};Pool pools[8];int np=0;
 if(env.lamp>0)for(int i=0;i<sc.nFx&&np<8;i++){const Fx&e=sc.fx[i];if(e.kind!=FX_POOL)continue;
  pools[np++]={e.a[0],e.a[1],e.a[2],e.a[3],e.a[4],int(hsh(uint32_t(i),uint32_t(t/120))%3),e.a[5]!=0};}
 const uint16_t*tab=st.hasHaze?nullptr:st.tab;
 int16_t sxr[320],syr[320];const bool sw=fr.g.swapped;
 for(int y=fr.ry0;y<fr.ry1;y++){
  if(fr.oy+y<0||fr.oy+y>=fr.g.h)continue;   // 窓の外（画面の上下）の行は描かない
  for(int x=0;x<320;x++){sxr[x]=int16_t(x);syr[x]=int16_t(y);}
  for(int fi=0;fi<sc.nFx;fi++){
   const Fx&e=sc.fx[fi];
   switch(e.kind){
    case FX_SHIMMER:case FX_WOBBLE:case FX_NUDGE:case FX_DRIFT:case FX_HEAVE:break;
    default:continue;}
   int x0=e.a[0],y0=e.a[1],x1=e.a[2],y1=e.a[3];if(y<y0||y>=y1)continue;
   if(e.kind==FX_SHIMMER){
    int amp=lerpI(e.a[4],e.a[5],wind),spd=lerpI(e.a[6],e.a[7],wind);
    int ph=int((y*37+((t*spd)>>6))&255),ph2=int((y*11-((t*spd)>>7)+90)&255);
    for(int x=x0;x<x1;x++){int dx=(kSin8[ph]*amp+kSin8[ph2]*(amp>>1)+1024)>>11;int nx=clampi(x+dx,x0,x1-1);
     bool ok=((kMaskWater>>st.regionAt(nx,y))&1)&&((kMaskWater>>st.regionAt(x,y))&1);sxr[x]=int16_t(ok?nx:x);}
   }else if(e.kind==FX_WOBBLE){   // 上で留めた布。下ほど大きく横へ（風で大きく・風下へ傾く）
    int w=wind;int amp=lerpI(e.a[4],e.a[5],w),spd=lerpI(e.a[6],e.a[7],w),h=y1-y0;int d=(y-y0+1)*256/h;
    for(int x=x0;x<x1;x++){int ph=int((((t*spd)>>6)-y*4-(x>>4)*40)&255);int dx=((kSin8[ph]*amp+127*((e.a[8]*w)>>8))*d+(1<<18))>>19;sxr[x]=int16_t(clampi(x-dx,x0,x1-1));}
   }else if(e.kind==FX_NUDGE){   // 決まった間だけ 1 画素ずらす（人の傾き・浮きの上下）
    if((t+e.a[8])%e.a[6]<e.a[7])for(int x=x0;x<x1;x++){sxr[x]=int16_t(clampi(x-e.a[4],x0,x1-1));syr[x]=int16_t(clampi(y-e.a[5],y0,y1-1));}
   }else if(e.kind==FX_DRIFT){   // 嵐の雲: 帯ごとにゆっくり横へ（空の画素だけ）
    int ph=int((((y/e.a[5])*53)+(t>>5))&255);
    for(int x=x0;x<x1;x++){int dx=(kSin8[ph]*e.a[4]+64)>>7;int nx=clampi(x+dx,x0,x1-1);
     bool ok=st.regionAt(nx,y)==R_SKY&&st.regionAt(x,y)==R_SKY;sxr[x]=int16_t(ok?nx:x);}
   }else{   // heave: 波の線。列ごとに上下へ（うねり）
    int amp=lerpI(e.a[4],e.a[5],wind);
    for(int x=x0;x<x1;x++){int dy=(kSin8[(x*3+(t>>3))&255]*amp+kSin8[(x*7-(t>>2))&255]*(amp>>1)+64)>>7;syr[x]=int16_t(clampi(y+dy,y0,y1-1));}
   }
  }
  // 霧・朝靄: 行ごとの段で霧へ寄せた表を引く。段の境目（端数 4/16..12/16）だけ Bayer の網目で隣の段となじませる
  uint16_t*dst=fr.g.row(fr.oy+y)+fr.ox;int lev[320];int base=0,dth=0;
  if(st.hasHaze){int f=st.hz[y];base=f>>4;dth=clampi(((f&15)-4)*2,0,16);}
  for(int x=0;x<320;x++){
   uint8_t C=st.cls[syr[x]*320+sxr[x]];uint16_t v;
   if(st.hasHaze){int l=std::min(kHazeN,base+(kB4Row[syr[x]&3][x&3]<dth?1:0));lev[x]=l;v=st.hazeTab[l][C];}
   else{lev[x]=0;v=tab[C];}
   dst[x]=sw?engine::swap16(v):v;
  }
  // 灯りの溜まり（Bayer の網目で lit の表へ）
  for(int pi=0;pi<np;pi++){
   const Pool&p=pools[pi];if(y<p.cy-p.ry||y>p.cy+p.ry)continue;
   int dyv=((y-p.cy)*(y-p.cy)*256)/(p.ry*p.ry);int xa=std::max(0,p.cx-p.rx),xb=std::min(320,p.cx+p.rx+1);
   for(int x=xa;x<xb;x++){
    int d=((x-p.cx)*(x-p.cx)*256)/(p.rx*p.rx)+dyv;if(d>=256)continue;
    int lv=(((256-d)*p.lv>>8)*env.lamp>>8)-(p.flick?p.fl:(p.fl>>1));
    if(kB4Row[y&3][x&3]<lv){uint8_t C=st.cls[syr[x]*320+sxr[x]];uint16_t v=st.hasHaze?st.hazeLit[lev[x]][C]:st.lit[C];dst[x]=sw?engine::swap16(v):v;}
   }
  }
 }
}
// 丸い画面: 置いた絵を外へ伸ばす（src/screens_round.h の bgR と同じ式）。色の変換を済ませた絵から作るので、時間帯・天気にそのまま付いてくる
inline void extendRound(Fr&fr){   // 2026-12-13: 同じ絵のまま速く（StopWatch の題・港で 1 回 約 65ms。帯の平均は 7 行の和を足し引き・上下は行を写す・画素は行のポインタへ）
 const Scene&sc=fr.sc;const int ox=fr.ox,oy=fr.oy,W=466;Surface&g=fr.g;const int y0=std::max(0,oy),y1=std::min(W,oy+240),n=y1-y0;const C3 dk{5,10,26};const bool sw=g.swapped;
 auto RD=[sw](const uint16_t*r,int x)->uint16_t{return sw?engine::swap16(r[x]):r[x];};
 auto WV=[sw](uint16_t c)->uint16_t{return sw?engine::swap16(c):c;};
 for(int side=0;side<2;side++){
  const int ex=side?ox+319:ox,bx=side?304:0,w=side?W-(ox+320):ox;if(w<=0||n<=0)continue;
  int t2s[W];for(int d=1;d<=w;d++)t2s[d]=d*80/w;
  auto rowSum=[&](int yy,long&r,long&gg,long&b){const uint16_t*q=g.row(yy);for(int x=0;x<16;x++){C3 p=u565(RD(q,ox+bx+x));r+=p.r;gg+=p.g;b+=p.b;}};
  long sr=0,sg=0,sb=0;for(int k=0;k<=std::min(n-1,3);k++)rowSum(y0+k,sr,sg,sb);
  for(int i=0;i<n;i++){
   if(i>0){if(i+3<=n-1)rowSum(y0+i+3,sr,sg,sb);if(i-4>=0){long r=0,gg=0,b=0;rowSum(y0+i-4,r,gg,b);sr-=r;sg-=gg;sb-=b;}}
   const int y=y0+i,lo=std::max(0,i-3),hi=std::min(n-1,i+3)+1;const int cnt=(hi-lo)*16;
   uint16_t*row=g.row(y);const C3 band{int(sr/cnt),int(sg/cnt),int(sb/cnt)},edge=u565(RD(row,side?ox+319:ox));
   for(int d=1;d<=w;d++){
    int m=std::min(d,8)*32;C3 c{(edge.r*(256-m)+band.r*m)>>8,(edge.g*(256-m)+band.g*m)>>8,(edge.b*(256-m)+band.b*m)>>8};
    const int t2=t2s[d];c={(c.r*(256-t2)+dk.r*t2)>>8,(c.g*(256-t2)+dk.g*t2)>>8,(c.b*(256-t2)+dk.b*t2)>>8};
    row[side?ex+d:ex-d]=WV(p565(c));
   }
  }
 }
 if(y0>0){
  if(sc.hasTop){
   const C3 z=[&]{C3 ca=weather1(hx(sc.top[fr.env.ta]),R_SKY,fr.env.ta,fr.env,nullptr);return fr.env.tk?mix3(ca,weather1(hx(sc.top[fr.env.tb]),R_SKY,fr.env.tb,fr.env,nullptr),fr.env.tk):ca;}();
   uint16_t src[W];{const uint16_t*q=g.row(y0);for(int x=0;x<W;x++)src[x]=RD(q,x);}
   for(int y=0;y<y0;y++){int t2=(y0-y)*192/y0;uint16_t*row=g.row(y);uint16_t lastIn=0,lastOut=0;bool have=false;
    for(int x=0;x<W;x++){const uint16_t v=src[x];if(!have||v!=lastIn){C3 r=u565(v);lastOut=WV(p565({(r.r*(256-t2)+z.r*t2)>>8,(r.g*(256-t2)+z.g*t2)>>8,(r.b*(256-t2)+z.b*t2)>>8}));lastIn=v;have=true;}row[x]=lastOut;}}
  }else{const uint16_t*q=g.row(y0);for(int y=0;y<y0;y++)std::memcpy(g.row(y),q,size_t(W)*2);}
 }
 if(y1<W){
  if(sc.below>=0){const uint16_t v=WV(p565(hx(uint32_t(sc.below))));for(int y=y1;y<W;y++){uint16_t*row=g.row(y);for(int x=0;x<W;x++)row[x]=v;}}
  else{const uint16_t*q=g.row(y1-1);for(int y=y1;y<W;y++)std::memcpy(g.row(y),q,size_t(W)*2);}
 }
}
inline void drawFx(Fr&fr){
 const Scene&sc=fr.sc;const Ec&env=fr.env;const State&st=fr.st;int64_t t=fr.t;int wind=env.wind(t);const int W=fr.W,H=fr.H,ox=fr.ox,oy=fr.oy;const int flash=fr.flash;
 const uint32_t seed=env.seed;const bool rnd=fr.round;
 for(int ei=0;ei<sc.nFx;ei++){
  const Fx&e=sc.fx[ei];
  switch(e.kind){
   case FX_STARS:{
    if(!(env.night>0&&(env.weather==W_CLEAR||env.weather==W_FOG)))break;
    int y1=e.a[3];int n=e.a[4]*(rnd?2:1);int xa=rnd?0:e.a[0],xb=rnd?W:e.a[2],ya=rnd?0:e.a[1];
    for(int i=0;i<n;i++){
     uint32_t h=hsh(seed,uint32_t(300+ei),uint32_t(i));int x=xa+int(h%uint32_t(xb-xa)),y=ya+int((h>>12)%uint32_t(y1+oy-ya));
     if(hsh(uint32_t(i),uint32_t(t>>9),5)%6==0||int(((h>>24)*256)>>8)>((env.night*(env.weather==W_CLEAR?2:1))>>1))continue;
     fr.put(x,y,p565(hx(kStarColor[(h>>20)%3==0?0:1])),1u<<R_SKY);
    }
    break;}
   case FX_MOON:if(env.night>128&&(env.weather==W_CLEAR||env.weather==W_FOG))fr.blit(SP_MOON,ox+e.a[0],oy+e.a[1],R_GLOW,false,kMaskSky);break;
   case FX_BEAM:{   // 灯台の光: 左右へゆっくり振れる三角。ここだけ画素ごとに色を混ぜる（多くて 600 画素）
    if(env.lamp<128)break;
    int len=e.a[2];int L=(sin8(t>>4)*len)>>7;int cx=ox+e.a[0],cy=oy+e.a[1];int sgn=L>=0?1:-1;C3 cream=hx(0xFFF1C9);int aL=L<0?-L:L;
    const uint32_t m=kMaskSky|kMaskWater|(1u<<R_LAND);
    for(int dd=3;dd<aL;dd++){int hh=dd>>3;int kk=110-dd*80/len;
     for(int yy=cy-hh;yy<=cy+hh;yy++){int x=cx+sgn*dd;
      if(x>=0&&x<W&&yy>=0&&yy<H&&yy>=fr.clipLo&&yy<fr.clipHi&&((m>>fr.regionAt(x,yy))&1))fr.wr(x,yy,p565(mix3(u565(fr.rd(x,yy)),cream,kk)));}}
    break;}
   case FX_CLOUDS:{
    int n=env.w->clouds+(env.weather==W_CLEAR?int(hsh(seed,41)%2):0);if(rnd)n=n*3/2;int span=W+120;
    for(int i=0;i<n;i++){
     uint32_t h=hsh(seed,500,uint32_t(i));int sp=env.weather<2?int((h>>4)%3):2-(i%2)*2;
     int spd=(3+((wind*40)>>8))*(4+i%3);int x=int((int64_t(h%uint32_t(span))+((t*spd)>>12))%span)-60;
     int yb=e.a[0]+int((h>>12)%uint32_t(e.a[1]-e.a[0]));int y=oy+yb-(rnd?30*(i%2):0);
     fr.blit(SP_CLOUD0+sp,x,y,R_CLOUD,false,kMaskSky,flash);
    }
    break;}
   case FX_GULLS:{
    int n=env.w->gulls;n=env.night>128?0:n+(env.dawn>128?2:0);int span=W+80;int base=int((t*(22+(wind>>4)))>>10);
    for(int i=0;i<n;i++){
     uint32_t h=hsh(seed,600,uint32_t(i));bool nearG=i<e.a[2];
     int x=span-40-(int(h%90)+i*37+base*(nearG?5:3)/4)%span;
     int y=oy+e.a[0]+int((h>>10)%uint32_t(e.a[1]-e.a[0]))+((sin8((t>>4)+i*50)*(2+(wind>>6)))>>6);
     int ph=int(((t+i*170)/130)%8);static const uint8_t seq[8]={0,1,2,1,0,1,1,1};
     int f=hsh(uint32_t(i),uint32_t((t+i*170)/1040))%3?seq[ph]:1;
     fr.blit((nearG?SP_GULL0:SP_GULLF0)+f,x,y,R_OBJ,false,nearG?0:kMaskSky);
    }
    break;}
   case FX_BOAT:{
    int x=ox+e.a[0]-int((t>>8)%e.a[2]);int y=oy+e.a[1]+((sin8(t>>3)*(1+(wind>>6))+64)>>7);
    fr.blit(SP_BOAT,x,y-6,R_OBJ);
    if(env.lamp>=128){fr.put(x+11,y-3,p565(hx(0xFFD181)));fr.put(x+11,y-4,p565(hx(0xFFF1C9)));}
    break;}
   case FX_ANIM:{
    int f,base;
    if(e.a[3]==0){int per=300-((wind*200)>>8);f=(wind<28&&hsh(7,uint32_t(t/900))%3)?0:1+int((t/per)%4);base=SP_FLAG0;}   // 風が弱いと垂れる。強いほど速くはためく
    else{int per=520-wind;static const uint8_t s0[4]={0,1,0,3},s1[4]={1,2,1,0},s2[4]={2,1,2,2};const uint8_t*sq=wind<100?s0:wind<200?s1:s2;f=sq[(t/per)%4];base=SP_DRY0;}   // 干物: 風下へ揺れる
    fr.blit(base+f,ox+e.a[0],oy+e.a[1],e.a[4],false,0,flash);
    break;}
   case FX_WALKER:{
    if(env.weather==W_STORM)break;
    int ey=e.a[0],xa=e.a[1],xb=e.a[2],speed=e.a[3],period=e.a[4];int cyc=int(t/period);uint32_t h=hsh(seed,700,uint32_t(cyc));
    static const uint8_t presentT[4]={4,4,4,1};
    if(int(h%4)<presentT[env.tb]){
     int tt=int(t%period),span=xb-xa,pos=(tt*speed)>>10;
     if(pos<span){
      bool left=((uint32_t(cyc)+seed)&1)!=0;int x=ox+(left?xb-pos:xa+pos),y=oy+ey-16;
      fr.blit(((h>>5)&1?SP_WALKB0:SP_WALKA0)+(tt/170)%4,x,y,R_OBJ,left,0,flash);
      if(env.weather==W_RAIN)fr.blit(SP_UMBRELLA,x-2,y-6,R_OBJ,false,0,flash);
      else if(env.lamp>=128)fr.blit(SP_LANTERN,x+(left?-3:9),y+8,R_GLOW);
     }
    }
    break;}
   case FX_BUBBLES:{   // 泡やのしゃぼん玉: 昼と夕・晴れと霧だけ
    if(!(env.weather<2&&(env.tb==T_DAY||env.tb==T_DUSK)))break;
    int n=e.a[2];
    for(int i=0;i<n;i++){
     const int life=4200;int64_t tt=t+int64_t(i)*(life/n);int a=int(tt%life);uint32_t g=uint32_t(tt/life);uint32_t h=hsh(seed,uint32_t(800+i),g);
     int x=ox+e.a[0]+int(h%9)+((a*(4+(wind>>2)))>>10)+((sin8(a>>3)*3)>>7);int y=oy+e.a[1]-((a*13)>>10)-int((h>>8)%6);
     if(a<life-250)fr.blit(SP_BUBBLE0+int((h>>4)&1),x,y,R_GLINT);
    }
    break;}
   case FX_DIVEBUBBLES:{   // 潜水士の泡: 水面まで上がる
    int n=e.a[3];
    for(int i=0;i<n;i++){
     const int life=2600;int64_t tt=t+int64_t(i)*(life/n);int a=int(tt%life);uint32_t g=uint32_t(tt/life);uint32_t h=hsh(seed,uint32_t(850+ei*9+i),g);
     int x=ox+e.a[0]+int(h%7)-3+((sin8((a>>2)+i*60)*2)>>7);int y=oy+e.a[1]-a*(e.a[1]-e.a[2])/life;
     if(y>oy+e.a[2])fr.blit(SP_BUBBLE0+(a<life/2?1:int((h>>4)&1)),x-1,y-1,R_NEON);
    }
    break;}
   case FX_WCAP:{   // 白波: 風が強いときだけ、海の画素の上に
    if(wind<120)break;
    int x0=e.a[0],y0=e.a[1],x1=e.a[2],y1=e.a[3];int n=e.a[4]*(wind-90)/80;
    for(int i=0;i<n;i++){
     const int life=900;int64_t tt=t+int64_t(i)*211;int a=int(tt%life);uint32_t g=uint32_t(tt/life);uint32_t h=hsh(seed,uint32_t(900+ei*31+i),g);
     int x=ox+x0+int(h%uint32_t(x1-x0-12))+((a*20)>>10);int y=oy+y0+int((h>>10)%uint32_t(y1-y0));
     fr.blit(SP_WCAP0+a*3/life,x,y,R_SEA,false,kMaskWater,flash);
    }
    break;}
   default:break;
  }
 }
 (void)st;(void)H;
}
// 雨・しぶき・稲妻（霧と朝靄は baseLayer が色の表で出す）。絵の中の y が clipY より上だけ（下の操作の場所へは描かない）。横は画面いっぱい
inline void drawWeather(Fr&fr){
 const Scene&sc=fr.sc;const Ec&env=fr.env;int64_t t=fr.t;const int W=fr.W,ox=fr.ox,oy=fr.oy;const int ybot=std::min(fr.H,oy+fr.cy);int wind=env.wind(t);
 if(sc.indoor||ybot<=0)return;
 if(fr.flash&&fr.flS<2){   // 稲妻（光り始めの 2 段だけ）: 上から折れ線。空の画素の上にだけ
  int x=30+int((fr.flH>>8)%uint32_t(W-60)),y=0;uint16_t col=p565(hx(0xF2FFF4));uint32_t hh=fr.flH;
  while(y<ybot){
   hh=xs32(hh);int nx=x+int(hh%7)-3;
   for(int i=0;i<5;i++){
    int xx=nx>=x?x+(nx-x)*i/4:x-(x-nx)*i/4;
    if(!((kMaskSky>>fr.regionAt(xx,y))&1)){y=ybot;break;}
    fr.put(xx,y,col);fr.put(xx+1,y,col);y++;
   }
   x=nx;
  }
 }
 int n=env.w->rain;
 if(n){
  n=n*(W*ybot)/(320*180);uint16_t col=p565(env.todmix(kRainColor));int slope=(wind*10)>>8,ln=5+(wind>>6),Hf=ybot+16,Wf=W+160;
  for(int i=0;i<n;i++){
   uint32_t h=hsh(env.seed,1000,uint32_t(i));int vy=230+int((h>>8)%120)+wind/2;
   int y=int((int64_t((h>>16)%uint32_t(Hf))+((t*vy)>>10))%Hf)-8;int x0=posMod(int(h%uint32_t(Wf))+((y*slope)>>4),Wf)-150;
   for(int j=0;j<ln;j++){int yy=y-j,xx=x0-((j*slope)>>4);if(yy>=0&&yy<ybot&&((j&1)==0||j<3))fr.put(xx,yy,col);}
  }
  if(sc.nSplash>0){   // しぶき: 地面・水面の決まった行に点
   int m=n/5;
   for(int i=0;i<m;i++){
    uint32_t h=hsh(env.seed,uint32_t(1100+i),uint32_t(t/110));const Row&r=sc.splash[h%uint32_t(sc.nSplash)];int xa=r.x0,xb=r.x1;
    if(fr.round&&xa==0)xa=-ox;if(fr.round&&xb==320)xb=W-ox;
    int x=ox+xa+int((h>>6)%uint32_t(xb-xa)),y=oy+r.y;fr.put(x,y-1,col);fr.put(x-1,y,col);fr.put(x+1,y,col);
   }
  }
 }
}
// 1 コマ。下地の代わりに呼ぶ（この後に札・ボタンを描く）。g は CoreS3 なら 320x240・丸い画面なら 466x466（round=true）。tMs は画面を開いてからの ms でなくてよい（任意の単調な時刻）
// win を渡すと、絵の y0..y1 行だけを画面の oy に置いて描く（丸い画面の外への伸ばしはしない。呼び出し側が左右・上を埋める）。nullptr なら全面（golden の 18 条件はこちら）
// 測り（診断・t scrprof）: clock を入れると段ごとの時間を足す。0=表と霞・1=下地・2=丸い画面の外への伸ばし・3=効果と天気
inline uint32_t(*clock)()=nullptr;inline uint64_t profUs[4]{};
// 段の合間に呼ぶ（機器では音の待ち行列を満たす。下地の描きが長い画面で、loop が音の錠を持つ間に音が途切れないように・2026-12-14）。nullptr なら呼ばない
inline void(*midHook)()=nullptr;
inline void draw(Surface&g,State&st,const Env&env0,uint32_t tMs,bool round,const Win*win=nullptr){
 if(!st.ready())return;
 const Scene&sc=kScenes[st.id];const Ec env=makeEc(sc,env0);const int64_t t=tMs;
 if(g.w<(round?466:320)||g.h<(round?466:240))return;
 Fr fr(g,st,sc,env,t,round);
 if(win){fr.oy=win->oy;fr.ry0=clampi(win->y0,0,240);fr.ry1=clampi(win->y1,fr.ry0,240);fr.clipLo=win->oy+fr.ry0;fr.clipHi=win->oy+fr.ry1;}
 // 稲光（嵐だけ）: window_ms ごとに 1 回、種で決まった時刻から levels の順に光る
 if(env.weather==W_STORM){
  int win=int(t/kFlashWindowMs);uint32_t h=hsh(env.seed,911,uint32_t(win));const int n=int(sizeof kFlashLevels/sizeof kFlashLevels[0]),slots=kFlashWindowMs/kFlashStepMs;
  int start=int(h%uint32_t(slots-n)),s=int((t%kFlashWindowMs)/kFlashStepMs)-start;fr.flash=(s>=0&&s<n)?kFlashLevels[s]:0;fr.flS=s;fr.flH=h;
 }
 if(sc.indoor&&fr.flash)fr.flash>>=1;
 int per=0;for(int i=0;i<sc.nFx;i++)if(sc.fx[i].kind==FX_NEON){per=sc.fx[i].a[0];break;}
 int pulse=per?52+(((sin8((t*256/per)&255))+127)*28/254):64;
 const uint32_t q0=clock?clock():0;
 hazeRows(st,sc,env,t);
 uint64_t key=uint64_t(env.ta)|uint64_t(env.tb)<<2|uint64_t(env.tk)<<4|uint64_t(env.weather)<<13|uint64_t(fr.flash)<<15|uint64_t(pulse)<<24|uint64_t(st.id)<<32|uint64_t(st.hasHaze)<<40;
 if(key!=st.tabKey){buildTables(st,sc,env,fr.flash,pulse);st.tabKey=key;st.hazeKey=~uint64_t(0);}
 if(st.hasHaze&&st.hazeKey!=key){buildHaze(st);st.hazeKey=key;}
 const uint32_t q1=clock?clock():0;
 baseLayer(fr);if(midHook)midHook();
 const uint32_t q2=clock?clock():0;
 if(round&&!win){extendRound(fr);if(midHook)midHook();}
 const uint32_t q3=clock?clock():0;
 if(!(win&&win->plain)){drawFx(fr);drawWeather(fr);}
 if(clock){profUs[0]+=q1-q0;profUs[1]+=q2-q1;profUs[2]+=q3-q2;profUs[3]+=clock()-q3;}
}
}
}
