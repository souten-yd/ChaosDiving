// 潜水以外の画面（題・港・店・工房・海図・図鑑・新しい魚）の絵。CoreS3（320x240）だけ。
// 見本は design/docs/redesign/v3/screens/cores3_01〜06・09（作り方 tools/make_screens.py）。枠の座標・色・文字の位置は見本と同じ。
// Arduino・M5 に依存せず、firmware（screens_fw.h）と host の PNG 書き出し（test/render_screens.cpp）で同じコードが動く。
// 日本語は前もって札（assets/v2/scr の PNG → spr_scr.cds）にしてあり、名前で引く（P）。数字は潜水と同じ spr_ui.cds の数字の札。
// 札・下地が取れないときは ready() が false になり、呼び出し側は従来の画面へ戻る（落ちない）。
#pragma once
#include <cmath>
#include "dive3_view.h"
#include "chaos/game.hpp"
#include "chaos/screen_hits.hpp"
#include "chaos/workshop_rows.hpp"
#include "chaos/scenefx.hpp"
#include "chaos/settings.hpp"
namespace s3 {
using namespace engine;
// ---- 色（ART.md の全体パレット）
struct Pal{uint16_t K0,K1,CR,G1,LT,WH,C1,C2,WA,NV,H1,H2,H3,P0,P1,P2,P3,GY,B2,B3,TL,GD;};
inline uint16_t hex(uint32_t v){return rgb565(uint8_t(v>>16),uint8_t(v>>8),uint8_t(v));}
inline const Pal& pal(){static const Pal p{hex(0x050A1A),hex(0x0B1732),hex(0xFFF1C9),hex(0xCBA66F),hex(0xFFD181),hex(0xF2FFF4),hex(0x38C9CB),hex(0x81F5DB),hex(0xFF685C),hex(0x27306B),
 hex(0x232C55),hex(0x3A477C),hex(0x5C6CA6),hex(0x241A4A),hex(0x4A349A),hex(0x8A6BE8),hex(0xC4B0FF),hex(0x8FA3B8),hex(0x17407A),hex(0x236CA0),hex(0x3B4A6B),hex(0x56657E)};return p;}
enum Bg{BG_TITLE,BG_HARBOR,BG_SHOP,BG_GEAR,BG_CHART,BG_JOURNAL,BG_NEWFISH,BG_FISH,BG_STORM,BG_N};   // FISH・STORM は画面の作り直し 2（src/screens2_v3.h）
static const char* const kBgFile[BG_N]={"scr_title.cdl","scr_harbor.cdl","scr_shop.cdl","scr_gear.cdl","scr_chart.cdl","scr_journal.cdl","scr_newfish.cdl","scr_fish.cdl","scr_storm.cdl"};
// 一枚絵の動き・天気・時間帯（include/chaos/scenefx.hpp）。画面の呼び出し側が、動かす画面（題・港・店・嵐の確認）のときだけ入れる（無ければ今までの下地）
struct FxCtx{chaos::scenefx::State*st=nullptr;chaos::scenefx::Env env;uint32_t tMs=0;};
inline int fxSceneOf(int bg){return bg==BG_TITLE?chaos::scenefx::S_TITLE:bg==BG_HARBOR?chaos::scenefx::S_HARBOR:bg==BG_SHOP?chaos::scenefx::S_SHOP:bg==BG_FISH?chaos::scenefx::S_FISH:bg==BG_STORM?chaos::scenefx::S_STORM:-1;}
inline int fxBgOf(int scene){using namespace chaos::scenefx;return scene==S_TITLE?BG_TITLE:scene==S_HARBOR?BG_HARBOR:scene==S_SHOP?BG_SHOP:scene==S_FISH?BG_FISH:BG_STORM;}
// 描く道具の入れ物（素材は呼び出し側が持つ）
struct Ctx{
 const SpriteSet* pl=nullptr;            // spr_scr.cds（札・小さな絵）
 v3::View* nv=nullptr;                   // 数字（spr_ui.cds の n_w・n_g・n_r）
 const LayerView*(*bg)(int,void*)=nullptr;void* user=nullptr;   // 下地（Bg）を返す。無ければ nullptr
 const FxCtx* fx=nullptr;                // 動く下地（開いている画面の分だけ）。無ければ今までの下地
 const SpriteSet* gf=nullptr;            // spr_gfx.cds（設定の画面の札）。外の素材。無ければ港の札は今までの「音」で、押すと音を切り替える
};
struct UiState{int gearSel=0,gearPage=0,jPage=0,jSel=-1,sound=1,nfId=0,shopArm=-1;uint64_t gain=0;uint32_t pulseMs=0;/*桁が増えてからの時間（ms。0=強調なし）*/uint32_t chartIdx=0;bool chartScan=false;bool soundOK=true;};
inline bool ready(const Ctx&c){return c.pl&&c.pl->find("tl_main")>=0&&c.pl->find("h_shop")>=0&&c.pl->find("sb00")>=0&&c.pl->find("is_aji")>=0;}
// ---- 札
inline bool plateFrame(const Ctx&c,const char*n,Frame&f){
 if(!c.pl)return false;int i=c.pl->find(n);SpriteInfo si;if(i<0||!c.pl->sprite(unsigned(i),si)||!si.count)return false;return c.pl->frame(si.first,f);
}
inline int pw(const Ctx&c,const char*n){Frame f;return plateFrame(c,n,f)?f.w:0;}
inline int ph(const Ctx&c,const char*n){Frame f;return plateFrame(c,n,f)?f.h:0;}
inline void blitPlate(Surface&g,const Ctx&c,const Frame&f,int x,int y,bool flip=false,unsigned ga=16){
 Src s;s.px=f.px;s.alpha=f.alpha;s.stride=f.w;s.key=c.pl->key();blitRegion(g,s,0,0,f.w,f.h,x,y,flip,ga);
}
// 札を (x,y)=左上へ。align 1=x が中心・2=x が右端。戻りは幅
inline int T(Surface&g,const Ctx&c,const char*n,int x,int y,int align=0){
 Frame f;if(!plateFrame(c,n,f))return 0;blitPlate(g,c,f,x-(align==1?f.w/2:align==2?f.w:0),y);return f.w;
}
// 小さな絵を中心（cx,cy）へ（見本の put: bbox の中心）
inline void put(Surface&g,const Ctx&c,const char*n,int cx,int cy,bool flip=false){
 Frame f;if(!plateFrame(c,n,f))return;blitPlate(g,c,f,int(cx-f.w/2.0),int(cy-f.h/2.0),flip);
}
// ---- 数字（コンマも出す。¥ は Y・× は x）。inkTop は見本の文字の上端（数字の札の高さは 16・字の上端は 4 下）
inline int numW(const char*s){int w=0;for(;*s;s++)w+=(*s==','||*s=='.')?4:(*s=='+'||*s=='Y')?8:7;return w;}   // + と ¥ は幅 8（¥ の絵は 9 画素幅で、次の数字に触れないように）
inline int snum(Surface&g,const Ctx&c,const char*s,int x,int inkTop,char colc='w',int align=0){
 int w=numW(s);int x0=x-(align==1?w/2:align==2?w:0);int y=inkTop-4;
 for(int i=0;s[i];i++){
  if(s[i]==','){v3::rect(g,x0+1,y+12,2,2,v3::colOf(colc));v3::px(g,x0,y+14,v3::colOf(colc));x0+=4;continue;}
  if(s[i]=='.'){v3::rect(g,x0+1,y+12,2,2,v3::colOf(colc));x0+=4;continue;}
  if(s[i]=='+'){uint16_t k=v3::colOf(colc);v3::rect(g,x0,y+8,6,2,k);v3::rect(g,x0+2,y+6,2,6,k);x0+=8;continue;}   // 数字と同じ太さ（2 画素）の十字。数字の字の高さ（y+3〜y+14）の真ん中
  char t[2]={s[i],0};v3::num(g,*c.nv,t,x0,y,colc,0);x0+=s[i]=='Y'?8:7;
 }
 return w;
}
inline int snumI(Surface&g,const Ctx&c,const char*pre,int v,int x,int inkTop,char colc='w',int align=0,bool comma=true){
 char b[24],d[16];snprintf(d,sizeof d,"%d",v);int n=int(std::strlen(d));int m=0;
 for(const char*q=pre?pre:"";*q;q++)b[m++]=*q;
 for(int i=0;i<n;i++){if(comma&&i&&(n-i)%3==0)b[m++]=',';b[m++]=d[i];}b[m]=0;return snum(g,c,b,x,inkTop,colc,align);
}
// お金・値段・経験の短い数（全画面の共通・numfmt.hpp）。pre は "Y" "+Y" "x" など。10000 未満はそのまま・以上は 1.2万・35億。戻りは幅
inline int bigW(const Ctx&c,const char*pre,uint64_t v){auto s=chaos::shortNum(v);char n[8];snprintf(n,sizeof n,"fu_%d",s.unit);return numW(pre)+numW(s.text)+(s.unit?pw(c,n)+1:0);}
inline int snumBig(Surface&g,const Ctx&c,const char*pre,uint64_t v,int x,int y,char col='g',int align=0){
 auto s=chaos::shortNum(v);char n[8];snprintf(n,sizeof n,"fu_%d",s.unit);const int w=bigW(c,pre,v);int x0=x-(align==1?w/2:align==2?w:0);
 char t[24];snprintf(t,sizeof t,"%s%s",pre,s.text);snum(g,c,t,x0,y,col);if(s.unit)T(g,c,n,x0+numW(t)+1,y);return w;
}
// 2 倍の数字（匹数を大きく見せる）。1 字ずつ 1 倍で小さな面へ描いて 2 画素ずつに拡げる。色は colc。戻りは幅
inline int snumW2(const char*s){int w=0;for(;*s;s++)w+=*s=='.'?8:14;return w;}
inline int snum2(Surface&g,const Ctx&c,const char*s,int x,int inkTop,char colc='g'){
 int x0=x;const uint16_t k=v3::colOf(colc);const int y=inkTop-5;
 for(int i=0;s[i];i++){
  if(s[i]=='.'){v3::rect(g,x0+2,y+24,4,4,k);x0+=8;continue;}
  char t[2]={s[i],0};v3::num(g,*c.nv,t,x0,y,colc,0,false,2.0f);x0+=14;}
 return x0-x;
}
// 「○匹」を大きく（数は 2 倍・「匹」の札つき）。右端 xr に合わせる。戻りは幅
inline int hikiBig(Surface&g,const Ctx&c,uint64_t v,int xr,int inkTop,char colc='g'){
 auto sn=chaos::shortNum(v);char n[8];snprintf(n,sizeof n,"fu_%d",sn.unit);const int wn=pw(c,"fs_n"),wu=sn.unit?pw(c,n)+1:0,w1=snumW2(sn.text),total=w1+wu+4+wn;const int x0=xr-total;
 snum2(g,c,sn.text,x0,inkTop,colc);if(sn.unit)T(g,c,n,x0+w1+1,inkTop);T(g,c,"fs_n",x0+w1+wu+4,inkTop+4);return total;
}
// ---- 枠・図形
inline void outline(Surface&g,int x,int y,int w,int h,uint16_t c){v3::rect(g,x,y,w,1,c);v3::rect(g,x,y+h-1,w,1,c);v3::rect(g,x,y,1,h,c);v3::rect(g,x+w-1,y,1,h,c);}
// 見本の panel: 矩形 (x0,y0)-(x1-1,y1-1)。inner があれば 3px 内側にもう 1 本
inline void box(Surface&g,int x0,int y0,int x1,int y1,uint16_t border,uint16_t fill,int inner=-1){
 v3::rect(g,x0,y0,x1-x0,y1-y0,fill);outline(g,x0,y0,x1-x0,y1-y0,border);
 if(inner>=0)outline(g,x0+3,y0+3,x1-x0-6,y1-y0-6,uint16_t(inner));
}
inline void ellipseFill(Surface&g,int x0,int y0,int x1,int y1,uint16_t c){
 float cx=(x0+x1+1)/2.f,cy=(y0+y1+1)/2.f,rx=(x1-x0+1)/2.f,ry=(y1-y0+1)/2.f;
 for(int y=y0;y<=y1;y++){float t=(y+.5f-cy)/ry;float w=rx*std::sqrt(std::max(0.f,1-t*t));v3::rect(g,int(std::lround(cx-w)),y,std::max(1,int(std::lround(w*2))),1,c);}
}
inline void line(Surface&g,int x0,int y0,int x1,int y1,uint16_t c){
 int dx=std::abs(x1-x0),sx=x0<x1?1:-1,dy=-std::abs(y1-y0),sy=y0<y1?1:-1,e=dx+dy;
 for(;;){v3::px(g,x0,y0,c);if(x0==x1&&y0==y1)break;int e2=2*e;if(e2>=dy){e+=dy;x0+=sx;}if(e2<=dx){e+=dx;y0+=sy;}}
}
// 動く下地が開いていて、この下地の画面ならそれで描く（丸い画面は 466x466 の面・外へ伸ばすのもこの中）。描けたら true
inline bool drawFxBg(Surface&g,const Ctx&c,int id,bool round){
 if(!c.fx||!c.fx->st||!c.fx->st->ready())return false;int sc=fxSceneOf(id);if(sc<0||c.fx->st->id!=sc)return false;
 if(g.w<(round?466:320)||g.h<(round?466:240))return false;
 chaos::scenefx::draw(g,*c.fx->st,c.fx->env,c.fx->tMs,round);return true;
}
inline void drawBg(Surface&g,const Ctx&c,int id,uint16_t fallback){
 if(drawFxBg(g,c,id,false))return;
 const LayerView*L=c.bg?c.bg(id,c.user):nullptr;
 if(L&&L->w==320&&L->h==240&&!L->tiles)drawLayer(g,*L,0,0);else fillRect(g,g.bounds(),fallback);
}
// ---- 設定の札（spr_gfx.cds）。札の名前は include/chaos/settings.hpp と src/settings_v3.h が持つ（試験 tools/test_gfx_plates.py が突き合わせる）
inline bool plateFrameG(const Ctx&c,const char*n,Frame&f){
 if(!c.gf)return false;int i=c.gf->find(n);SpriteInfo si;if(i<0||!c.gf->sprite(unsigned(i),si)||!si.count)return false;return c.gf->frame(si.first,f);
}
inline bool setReady(const Ctx&c){return c.gf&&c.gf->find(chaos::gfxset::kPlSet)>=0;}   // 港の札を「設定」にしてよいか（束が読めている）
inline void blitPlateG(Surface&g,const Ctx&c,const Frame&f,int x,int y){Src s;s.px=f.px;s.alpha=f.alpha;s.stride=f.w;s.key=c.gf->key();blitRegion(g,s,0,0,f.w,f.h,x,y,false,16u);}
// 設定の札を (x,y)=左上へ。align 1=x が中心・2=x が右端。戻りは幅
inline int TG(Surface&g,const Ctx&c,const char*n,int x,int y,int align=0){
 Frame f;if(!plateFrameG(c,n,f))return 0;blitPlateG(g,c,f,x-(align==1?f.w/2:align==2?f.w:0),y);return f.w;
}
inline int pwG(const Ctx&c,const char*n){Frame f;return plateFrameG(c,n,f)?f.w:0;}
// 見本の chip: 高さ 18。文字は中央
inline void chip(Surface&g,const Ctx&c,int x,int y,int w,const char*plate,uint16_t border,int=0){
 box(g,x,y,x+w,y+18,border,pal().K1);Frame f;if(plateFrame(c,plate,f))blitPlate(g,c,f,x+(w-f.w)/2,y+(18-f.h)/2);
}
inline void chipHit(Surface&g,const Ctx&c,const chaos::HitBox&b,const char*plate,uint16_t border){chip(g,c,b.x,b.y,b.w,plate,border);}
inline void chipHitG(Surface&g,const Ctx&c,const chaos::HitBox&b,const char*plate,uint16_t border){   // 札が設定の束の chip
 box(g,b.x,b.y,b.x+b.w,b.y+18,border,pal().K1);Frame f;if(plateFrameG(c,plate,f))blitPlateG(g,c,f,b.x+(b.w-f.w)/2,b.y+(18-f.h)/2);
}
// 所持金の札。短い単位で（1.2万・35億）。桁が増えた直後（pulseMs が 0 でない間）は金の縁が点滅して光る
inline void coinChip(Surface&g,const Ctx&c,const chaos::HitBox&b,uint64_t coins,uint32_t pulseMs=0){
 const bool hot=pulseMs>0&&pulseMs<1400;const bool on=hot&&((pulseMs/140)%2==0);
 box(g,b.x,b.y,b.x+b.w,b.y+18,on?pal().WH:hot?pal().LT:pal().G1,on?pal().NV:pal().K1);
 if(hot)for(int i=0;i<6;i++){const int rx=b.x+b.w/2+int((i-2.5f)*(b.w/6.f)),ry=b.y-2-int((pulseMs/70+i*2)%5);v3::px(g,rx,ry,pal().LT);}   // 上へ昇る光の粒
 snumBig(g,c,"Y",coins,b.x+b.w/2,b.y+3,'g',1);
}
inline void footer(Surface&g,const Ctx&c){
 v3::rect(g,0,206,320,34,pal().K1);v3::rect(g,0,206,320,1,pal().G1);T(g,c,"sh_back",8,214);
}
inline void header(Surface&g){box(g,0,0,320,24,pal().G1,pal().K1);}
// ---- 題
inline void drawTitle(Surface&g,const Ctx&c,const chaos::Game&gm){
 const Pal&P=pal();drawBg(g,c,BG_TITLE,P.K0);
 T(g,c,"tl_sub",160,4,1);T(g,c,"tl_main",160,180,1);
 box(g,96,213,224,235,P.LT,P.K1);T(g,c,"tl_tap",160,216,1);
 T(g,c,"tl_ver",6,222);int w=T(g,c,"tl_day",314,222,2);snumI(g,c,"",gm.permanent.day,314-w-3,222,'w',2,false);
}
// ---- 釣りと港で共有する札（短い数・素材の小さな絵と並び・この海の残り）
// ---- 数（64bit）。短い単位（1.2万・35万）。y は数字の字の上端
inline int shortW(const Ctx&c,uint64_t v){auto s=chaos::fish2::shortNum(v);char n[8];snprintf(n,sizeof n,"fu_%d",s.unit);return numW(s.text)+(s.unit?pw(c,n)+1:0);}
inline int snumShort(Surface&g,const Ctx&c,uint64_t v,int x,int y,char col='g',int align=0){
 auto s=chaos::fish2::shortNum(v);char n[8];snprintf(n,sizeof n,"fu_%d",s.unit);int w=numW(s.text)+(s.unit?pw(c,n)+1:0);int x0=x-(align==1?w/2:align==2?w:0);
 snum(g,c,s.text,x0,y,col);if(s.unit)T(g,c,n,x0+numW(s.text)+1,y);return w;
}
// 素材の小さな絵（9 画素・コードで描く）。k: 0 星船合金（銀の角）・1 データ結晶（青緑のひし形）・2 冷却材（水色のしずく）・3 生体ゲル（緑のかたまり）・4 部品（金の歯車）
inline void matIcon(Surface&g,int k,int cx,int cy){
 const Pal&P=pal();
 switch(k){
  case 0:v3::rect(g,cx-4,cy-4,9,9,P.K0);v3::rect(g,cx-3,cy-3,7,7,P.GY);v3::rect(g,cx-3,cy-3,7,2,P.WH);v3::rect(g,cx-1,cy,3,3,P.H3);break;
  case 1:v3::diamond(g,cx,cy,5,P.K0);v3::diamond(g,cx,cy,4,P.C1);v3::diamond(g,cx,cy,2,P.WH);break;
  case 2:v3::disc(g,cx,cy+1,4,P.K0);v3::disc(g,cx,cy+1,3,hex(0x6FB8F0));v3::rect(g,cx-1,cy-4,2,3,hex(0x6FB8F0));v3::px(g,cx-1,cy,P.WH);break;
  case 3:v3::disc(g,cx,cy,4,P.K0);v3::disc(g,cx,cy,3,hex(0x7CE08A));v3::px(g,cx-1,cy-1,P.WH);v3::px(g,cx+1,cy+1,hex(0xCFFFD6));break;
  default:v3::disc(g,cx,cy,4,P.K0);v3::disc(g,cx,cy,3,P.LT);v3::rect(g,cx-1,cy-1,3,3,P.K0);break;
 }
}
// 素材（と部品）の並び。右端 xr から左へ詰める。0 の種類は出さない。戻りは幅
inline int matCells(Surface&g,const Ctx&c,int xr,int y,const std::array<uint16_t,4>&m,int parts,bool showZero){
 int x=xr,w=0;
 for(int i=4;i>=0;i--){int v=i==4?parts:int(m[size_t(i)]);if(!v&&!showZero)continue;char n[8];snprintf(n,sizeof n,"%d",std::min(v,9999));int cw=9+3+numW(n)+7;x-=cw;w+=cw;matIcon(g,i,x+4,y+5);snum(g,c,n,x+13,y,'w');}
 return w;
}
inline int matChipW(const std::array<uint16_t,4>&m,int parts){int tot=0;for(int i=0;i<5;i++){int v=i==4?parts:int(m[size_t(i)]);if(!v)continue;char n[8];snprintf(n,sizeof n,"%d",std::min(v,9999));tot+=9+3+numW(n)+7;}return tot?tot+5:0;}
// 素材の札（箱つき・左端 x0）。素材が何も無ければ描かない。戻りは幅
inline int matChipAt(Surface&g,const Ctx&c,int x0,int y,const std::array<uint16_t,4>&m,int parts){
 const Pal&P=pal();int tot=matChipW(m,parts);if(!tot)return 0;box(g,x0,y,x0+tot,y+18,P.G1,P.K1);matCells(g,c,x0+tot-1,y+4,m,parts,false);return tot;
}
inline void matChip(Surface&g,const Ctx&c,int cx,int y,const std::array<uint16_t,4>&m,int parts){matChipAt(g,c,cx-matChipW(m,parts)/2,y,m,parts);}
// 港の「釣り」の札の上に出す、この海の残り（短い単位。0 なら印だけ）
inline void fishLeftTag(Surface&g,const Ctx&c,const chaos::HitBox&b,uint64_t left){
 const Pal&P=pal();int y=b.y-20;box(g,b.x,y,b.x+b.w,y+18,left?P.G1:P.LT,P.K1);int wl=pw(c,"h_left");int wn=left?shortW(c,left):0;int w=wl+(left?4+wn:0);int x=b.x+(b.w-w)/2;
 T(g,c,"h_left",x,y+3);if(left)snumShort(g,c,left,x+wl+4,y+3,'g');else{T(g,c,"fs_empty",b.x+b.w/2,y+3,1);}
}
// 港の「釣り」の札の上（この海の残りの上）に出す、留守の間の釣果（ウキの群れ）。受け取るのは釣りの画面
inline void awayTag(Surface&g,const Ctx&c,const chaos::HitBox&b,uint64_t fish){
 const Pal&P=pal();if(!fish)return;int wl=pw(c,"h_away"),wn=shortW(c,fish),wk=pw(c,"fs_n");int w=wl+4+wn+2+wk+10;int x=std::min(b.x+b.w-w,300),y=b.y-40;
 box(g,x,y,x+w,y+18,P.LT,P.K1,P.G1);int xx=x+5;T(g,c,"h_away",xx,y+3);xx+=wl+4;snumShort(g,c,fish,xx,y+3,'g');xx+=wn+2;T(g,c,"fs_n",xx,y+3);
}
// スキルツリーの入口の札（港の上）。「スキル」と、星の記憶（ひし形と数）があればその数。買えるマスがあれば縁が光る
inline void treeChip(Surface&g,const Ctx&c,const chaos::HitBox&b,const chaos::Game&gm){
 const Pal&P=pal();bool any=false;for(int i=1;i<chaos::sk::NodeCount&&!any;i++)any=gm.canBuyNode(i);
 box(g,b.x,b.y,b.x+b.w,b.y+18,any?P.LT:P.G1,P.K1);
 char mm[12];const auto ms=chaos::shortNum(gm.permanent.memories);snprintf(mm,sizeof mm,"%s",ms.text);
 const int wd=pw(c,"h_tree"),wm=numW(mm)+(ms.unit?pw(c,"fu_1")+1:0),tot=wd+(gm.permanent.memories?8+9+wm:0);int x=b.x+(b.w-tot)/2;
 T(g,c,"h_tree",x,b.y+3);x+=wd;
 if(gm.permanent.memories){x+=8;v3::diamond(g,x+3,b.y+9,4,P.C2);x+=9;snum(g,c,mm,x,b.y+3,'w');if(ms.unit){char n[8];snprintf(n,sizeof n,"fu_%d",ms.unit);T(g,c,n,x+numW(mm)+1,b.y+3);}}
}
// ---- 港
inline void menuButton(Surface&g,const Ctx&c,const chaos::HitBox&b,const char*label,const char*icon,bool hot,bool badge){
 const Pal&P=pal();box(g,b.x,b.y,b.x+b.w,b.y+b.h,hot?P.LT:P.CR,hot?P.NV:P.K1,hot?P.G1:-1);
 put(g,c,icon,b.x+b.w/2,b.y+b.h/2-7);T(g,c,label,b.x+b.w/2,b.y+b.h-17,1);
 if(badge){int cx=b.x+b.w-8,cy=b.y+1;v3::disc(g,cx,cy,5,P.WA);v3::circ(g,cx,cy,5,P.WH);v3::rect(g,b.x+b.w-9,b.y-2,2,5,P.WH);v3::px(g,b.x+b.w-9,b.y+4,P.WH);}
}
inline const char* tidePlate(const chaos::Game&gm,int set){   // set 0=港の札・1=海図の札・2=海図の説明
 static const char* const N[3][3]={{"h_tclear","h_thaze","h_tcur"},{"c_tclear","c_thaze","c_tcur"},{"c_ttclear","c_tthaze","c_ttcur"}};
 if(set==0&&gm.permanent.day==7)return "h_tstorm";   // 7 日目は嵐（潮でなく）
 return N[set][int(chaos::tide(gm.permanent))];
}
inline uint16_t tideColor(const chaos::Game&gm){const Pal&P=pal();if(gm.permanent.day==7)return P.WA;auto t=chaos::tide(gm.permanent);return t==chaos::Tide::Clear?P.C1:t==chaos::Tide::Haze?P.P2:P.LT;}
inline bool anyStock(const chaos::Game&gm){for(int k=0;k<4;k++)if(k!=gm.permanent.excluded&&gm.permanent.stock[k])return true;return false;}
inline void drawHull(Surface&g,int hull,int cx,int cy,int s=1,bool dark=false);   // 絵は工房の段（下）
// 港の水面に停まる潜水艇（乗っている船体。半分水に浸かる＝下の札に隠れる）。さざ波は時間で動かさない（重くしない）
inline void harborSub(Surface&g,const chaos::Game&gm,int cx,int cy){
 const Pal&P=pal();const int h=gm.outfit().hull;
 drawHull(g,h,cx,cy,1);
 v3::rect(g,cx-34,cy+9,22,1,P.B3);v3::rect(g,cx+10,cy+11,26,1,P.B3);v3::rect(g,cx-20,cy+13,14,1,P.C1);v3::rect(g,cx+16,cy+14,12,1,P.C1);
}
// スペシャルダンジョンの踏破の印（D1〜D8 の 8 つのひし形。D1 白鳥丸・D2 鳴き洞・D3 旧・海洋研究所・D4 星船の格納庫・D5 冬眠区画・D6 結晶の書庫・D7 落ちた軌道塔・D8 核への回廊）。1 つでも集めたときだけ。初踏破したダンジョンのひし形が点く。幅 kDunChipW
constexpr int kDunChipW=100;
inline void dunChip(Surface&g,const Ctx&c,const chaos::Game&gm,int x,int y){
 const auto&p=gm.permanent;if(!p.dunCleared&&!p.costumes&&!p.blueprints&&!p.suitParts)return;const Pal&P=pal();
 box(g,x,y,x+kDunChipW,y+18,P.CR,P.K1);T(g,c,"dn_h",x+6,y+3);
 for(int i=0;i<chaos::DunLootCount;i++){const bool own=(p.dunCleared>>i&1)!=0;const int cx=x+34+i*8;v3::diamond(g,cx,y+9,3,own?P.LT:P.H2);if(own)v3::diamond(g,cx,y+9,1,P.WH);}
}
inline void drawHarbor(Surface&g,const Ctx&c,const chaos::Game&gm,const UiState&u){
 using namespace chaos::scr;const Pal&P=pal();drawBg(g,c,BG_HARBOR,P.K1);harborSub(g,gm,62,174);
 coinChip(g,c,hCoins,gm.permanent.coins,u.pulseMs);treeChip(g,c,hSkill,gm);chipHit(g,c,hExit,"h_exit",P.CR);chipHit(g,c,hTide,tidePlate(gm,0),P.CR);v3::diamond(g,114,13,5,tideColor(gm));
 chipHit(g,c,hGear,"h_gear",P.CR);chipHit(g,c,hBook,"h_book",P.CR);
 if(setReady(c))chipHitG(g,c,hSound,chaos::gfxset::kPlSet,P.CR);   // 「設定」（押すと設定の画面）。束が無いときは今までの「音」の札
 else{const char*sn=!u.soundOK&&u.sound?"h_sndx":u.sound==0?"h_snd0":u.sound==1?"h_snd1":"h_snd2";chipHit(g,c,hSound,sn,P.CR);}
 if(u.gain>0){box(g,hGain.x,hGain.y,hGain.x+hGain.w,hGain.y+18,P.G1,P.K1);snumBig(g,c,"+Y",u.gain,hGain.x+hGain.w/2,hGain.y+3,'g',1);}
 menuButton(g,c,hShop,"h_shop","ih_sushi",false,anyStock(gm));
 menuButton(g,c,hDive,"h_dive","ih_diver",true,false);
 menuButton(g,c,hFish,"h_fish","ih_aji",false,false);
 fishLeftTag(g,c,hFish,gm.fishSeaLeft());awayTag(g,c,hFish,gm.permanent.fishAwayFish);if(u.gain<=0)matChipAt(g,c,4,26,gm.permanent.mats,0);   // 釣り F2: この海の残り（釣りの札の上）と素材（上の段の空き）
 menuButton(g,c,hUki,"h_uki","ih_uki",false,gm.permanent.rewardReady);dunChip(g,c,gm,4,70);
 if(gm.permanent.mission.active){   // 派遣中: 見つけた部屋の数をウキの札の下へ
  auto r=chaos::simulate(gm.permanent.mission,gm.now);char b[16];snprintf(b,sizeof b,"%u/8",unsigned(r.rooms));snum(g,c,b,hUki.x+hUki.w/2,hUki.y+hUki.h-6,'g',1);
 }
}
// ---- 店（今夜の 3 皿）
struct Dishes{int k[3];int n=0;};
inline Dishes dishes(const chaos::Game&gm){Dishes d;for(int k=0;k<4&&d.n<3;k++)if(k!=gm.permanent.excluded)d.k[d.n++]=k;return d;}
inline const char* kindKey(int k){static const char* const N[4]={"aji","ika","tako","star"};return N[k&3];}
// arm: 「外す?」の確認中の皿（種類 0〜3・無ければ -1）。研究で 4 皿目が出てから（chooseExcluded が許す間だけ）
inline bool canExclude(const chaos::Game&gm){return gm.permanent.research;}
inline void drawShop(Surface&g,const Ctx&c,const chaos::Game&gm,int arm=-1){
 using namespace chaos::scr;const Pal&P=pal();drawBg(g,c,BG_SHOP,hex(0x5E3229));
 T(g,c,"sh_title",160,6,1);coinChip(g,c,sCoins,gm.permanent.coins);
 {box(g,sRep.x,sRep.y,sRep.x+sRep.w,sRep.y+18,P.CR,P.K1);T(g,c,"sh_rep",sRep.x+6,sRep.y+3);int stars=(gm.permanent.reputation+9)/10;for(int i=0;i<3;i++)v3::diamond(g,sRep.x+40+i*9,sRep.y+9,3,i<stars?P.LT:P.H3);}
 chipHit(g,c,sSpec,"sh_spec",P.CR);T(g,c,"sh_tonight",160,40,1);
 Dishes d=dishes(gm);
 for(int i=0;i<d.n;i++){
  int k=d.k[i];bool hot=gm.permanent.signature==k,ask=arm==k&&canExclude(gm);int x=sCard(i).x;char nm[16];
  box(g,x,62,x+92,150,ask?P.WA:hot?P.LT:P.CR,P.K1,ask?P.WA:hot?P.G1:-1);ellipseFill(g,x+18,96,x+74,110,P.H1);
  char ic[16];snprintf(ic,sizeof ic,"is_%s",kindKey(k));put(g,c,ic,x+46,90);
  snprintf(nm,sizeof nm,hot?"sd%dh":"sd%d",k);T(g,c,nm,x+46,114,1);
  snumI(g,c,"Y",chaos::price(k),x+8,131,'g');snumI(g,c,"x",gm.permanent.stock[k],x+84,131,'w',2);
  if(ask)T(g,c,"sh_off",x+46,64,1);else if(hot)T(g,c,"sh_sign",x+46,64,1);
 }
 box(g,12,156,206,200,P.P2,P.K1);v3::diamond(g,26,178,7,P.P2);v3::diamond(g,26,178,3,P.C2);
 {int w=T(g,c,"sh_req",40,160);char nm[16];snprintf(nm,sizeof nm,"sd%d",std::min<int>(gm.permanent.request,3));T(g,c,nm,40+w+4,160);
  int w2=T(g,c,"sh_rew",40,178);snumBig(g,c,"Y",gm.requestRewardNow(),40+w2+4,178,'g');}
 box(g,sOpen.x,sOpen.y,sOpen.x+sOpen.w,sOpen.y+sOpen.h,P.LT,P.NV,P.G1);T(g,c,"sh_open",sOpen.x+sOpen.w/2,169,1);
 footer(g,c);T(g,c,arm>=0&&canExclude(gm)?"sh_hint2":canExclude(gm)?"sh_hint3":"sh_hint",160,214,1);
 {int total=0;for(int i=0;i<d.n;i++)total+=gm.permanent.stock[d.k[i]];char b[12];snprintf(b,sizeof b,"%d",total);
  int ws=pw(c,"sh_stock"),wd=pw(c,"sh_dish"),wn=numW(b);int x=312-(ws+4+wn+4+wd);T(g,c,"sh_stock",x,214);snum(g,c,b,x+ws+4,214,'w');T(g,c,"sh_dish",x+ws+4+wn+4,214);}
}
// ---- 潜水艇の絵（コードで描く。船体 6 種。cx,cy=中心・s=倍率）。港に停まる・工房の艇体の頁・海図の「下ろす」で使う
inline void drawHull(Surface&g,int hull,int cx,int cy,int s,bool dark){v3::drawHull(g,hull,cx,cy,s,dark);}
// 素材の札（要る物）。右へ詰めず左端 x0 から。足りない種類は赤。戻りは幅
inline int needChip(Surface&g,const Ctx&c,int x0,int y,const chaos::Need&n,const chaos::Game&gm){
 const Pal&P=pal();int w=0;for(int i=0;i<5;i++){const int v=i==4?n.parts:n.mats[size_t(i)];if(!v)continue;char b[8];snprintf(b,sizeof b,"%d",std::min(v,9999));w+=9+3+numW(b)+7;}
 if(!w)return 0;box(g,x0,y,x0+w+5,y+18,P.G1,P.K1);int x=x0+3;
 for(int i=0;i<5;i++){const int v=i==4?n.parts:n.mats[size_t(i)];if(!v)continue;const int have=i==4?gm.permanent.parts:gm.permanent.mats[size_t(i)];
  char b[8];snprintf(b,sizeof b,"%d",std::min(v,9999));matIcon(g,i,x+4,y+9);snum(g,c,b,x+13,y+4,have>=v?'w':'r');x+=9+3+numW(b)+7;}
 return w+5;
}
// 要る物の札（左の欄・幅 w に折り返す）。足りない種類は赤。戻りは高さ
inline int needBox(Surface&g,const Ctx&c,int x0,int y,int w,const chaos::Need&n,const chaos::Game&gm){
 const Pal&P=pal();int cx[6],cy[6],k=0,x=4,line=0;int vals[6],ids[6];
 for(int i=0;i<5;i++){const int v=i==4?n.parts:n.mats[size_t(i)];if(!v)continue;char b[8];snprintf(b,sizeof b,"%d",std::min(v,9999));const int cw=9+3+numW(b)+7;if(x+cw>w-2&&x>4){x=4;++line;}cx[k]=x;cy[k]=line;vals[k]=v;ids[k]=i;x+=cw;++k;}
 if(!k)return 0;const int h=(line+1)*14+4;box(g,x0,y,x0+w,y+h,P.G1,P.K1);
 for(int j=0;j<k;j++){const int i=ids[j];const int have=i==4?gm.permanent.parts:gm.permanent.mats[size_t(i)];char b[8];snprintf(b,sizeof b,"%d",std::min(vals[j],9999));
  matIcon(g,i,x0+cx[j]+4,y+9+cy[j]*14);snum(g,c,b,x0+cx[j]+13,y+4+cy[j]*14,have>=vals[j]?'w':'r');}
 return h;
}
// 工房の行の札の名前（頁ごと）。b に作る
inline const char* wsName(int page,const chaos::WsRow&r,bool hot,char*b,size_t n){
 if(page==2)snprintf(b,n,r.st==chaos::WsState::Unknown?"hn_u":hot?"hn%dh":"hn%d",r.id);
 else if(page==3)snprintf(b,n,hot?"pk%dh":"pk%d",r.id);
 else if(page==4)snprintf(b,n,hot?"su%dh":"su%d",r.id);
 else if(page==7)snprintf(b,n,r.st==chaos::WsState::Unknown?"cw_u":hot?"sx%dh":"sx%d",r.id);   // スーツの改良: 持っていれば部品の名前・無ければ「？？？」
 else if(r.st==chaos::WsState::Unknown)snprintf(b,n,"cw_u");
 else snprintf(b,n,hot?"cw%dh":"cw%d",r.id==255?0:r.id+1);
 return b;
}
inline const char* wsEff(int page,const chaos::WsRow&r,char*b,size_t n){
 if(page==2)snprintf(b,n,r.st==chaos::WsState::Unknown?"he_u":"he%d",r.id);
 else if(page==3)snprintf(b,n,r.st==chaos::WsState::NoSlot?"pk_no":"pe%d",r.id);
 else if(page==4)snprintf(b,n,"ue%d",r.id);
 else if(page==7)snprintf(b,n,r.st==chaos::WsState::Unknown?"sw%d":"sf%d",r.id);   // 持っていれば効果・無ければどのダンジョンで手に入るか
 else snprintf(b,n,r.st==chaos::WsState::Unknown?"ce_u":"ce%d",r.id==255?0:r.id+1);
 return b;
}
inline const char* wsButton(int page,const chaos::WsRow&r){
 using chaos::WsState;
 if(r.st==WsState::Unknown)return "g_unk";if(r.st==WsState::NoSlot)return "g_noslot";if(r.st==WsState::Maxed)return "g_mx2";
 if(page==2)return r.st==WsState::Ready?"g_build":r.st==WsState::Short?"g_short":r.st==WsState::Own?"g_ride":"g_riding";
 if(page==7)return "g_have";   // スーツの改良は見せるだけ（持っていれば「持っています」）
 if(page==5||page==6)return r.st==WsState::Own?"g_wear":"g_worn";
 return r.st==WsState::Ready?"g_up":"g_short";
}
inline bool wsCan(const chaos::WsRow&r){using chaos::WsState;return !r.passive&&(r.st==WsState::Ready||r.st==WsState::Own);}   // 押して働く（頁 7 の「持っている」は見せるだけ）
// 工房の頁送り（◀ n/6 ▶。触りは図鑑と同じ jPrev・jNext）
inline void gearPager(Surface&g,const Ctx&c,int page){
 char b[24];snprintf(b,sizeof b,"%d/%d",page-chaos::WsFirst+1,chaos::WsPages-chaos::WsFirst);int wl=pw(c,"j_prev"),wr=pw(c,"j_next"),wn=numW(b);int x=160-(wl+6+wn+6+wr)/2;
 T(g,c,"j_prev",x,214);snum(g,c,b,x+wl+6,214,'g');T(g,c,"j_next",x+wl+6+wn+6,214);
}
// ---- 工房・装備（潜水の装備 9 種を 2 ページに。順は rig.hpp の rigAt。選んだ行の「強くする」で上げる）。3 ページ目から先は drawWorkshopSub
inline void drawWorkshopSub(Surface&g,const Ctx&c,const chaos::Game&gm,const UiState&u);
inline void drawGear(Surface&g,const Ctx&c,const chaos::Game&gm,const UiState&u){drawWorkshopSub(g,c,gm,u);}   // 工房は 艇体・艇の部品・スーツ・衣装 だけ（装備 9 部品はスキルツリーへ）
// ---- 工房・潜水艇（艇体・艇の部品）・スーツ・衣装。1 頁 6 行まで（gRow6）。選んだ行の下に「要る物」の札・左に絵と数・「つくる／のる／強くする／着る」
inline void drawWorkshopSub(Surface&g,const Ctx&c,const chaos::Game&gm,const UiState&u){
 using namespace chaos::scr;using namespace chaos;const Pal&P=pal();drawBg(g,c,BG_GEAR,hex(0x141A36));
 const int page=std::max(u.gearPage,chaos::WsFirst),n=wsRowCount(page),sel=std::clamp(u.gearSel,0,n-1);
 header(g);T(g,c,wsTitlePlate(page),8,4);chipHit(g,c,gLab,"g_lab",P.CR);
 {char b[12];snprintf(b,sizeof b,"%u",unsigned(gm.permanent.parts));int wp=pw(c,"g_parts"),wn=numW(b);int x=312-(wp+4+wn);T(g,c,"g_parts",x,4);snum(g,c,b,x+wp+4,4,'w');}
 const WsRow rs=wsRow(gm,page,sel);char nm[16],ef[16];
 // 左: 絵（選んだ行）・数 2 行・要る物
 box(g,8,26,118,86,P.CR,P.K1);
 if(page==2||page==3){const int h=page==2?rs.id:gm.outfit().hull;drawHull(g,h,63,52,1,page==2&&rs.st==WsState::Unknown);v3::rect(g,16,72,94,1,P.H2);}
 else if(page==4||page==7)put(g,c,"i_diver",63,56);
 else{char dv[12];snprintf(dv,sizeof dv,"i_diver_c%d",rs.id);put(g,c,rs.id>=0&&rs.id<chaos::CostumeCount?dv:"i_diver",63,56);}
 box(g,8,90,118,122,P.CR,P.K1);
 if(page==2){
  if(rs.st==WsState::Unknown){T(g,c,"hs_u1",14,92);T(g,c,"hs_u2",14,106);}
  else{char b[12];int x;
   (void)b;(void)x;snprintf(nm,sizeof nm,"hm%da",rs.id);T(g,c,nm,14,92);snprintf(nm,sizeof nm,"hm%db",rs.id);T(g,c,nm,14,106);}   // 仲間としての動き（2 行）
 }else if(page==3){
  const Outfit o=gm.outfit();char b[12];int x=14;x+=T(g,c,"hs_slot",x,92)+4;int cnt=0;for(int k=0;k<PartKinds;k++)if((hullDef(o.hull).slots>>k)&1u)++cnt;snprintf(b,sizeof b,"%d",cnt);snum(g,c,b,x,93,'w');
  snprintf(nm,sizeof nm,"pt%d",rs.lv);x=14;x+=T(g,c,"hs_now",x,106)+4;T(g,c,nm,x,106);
 }else if(page==4){
  snprintf(nm,sizeof nm,"sp%d",rs.id);T(g,c,nm,14,92);snprintf(nm,sizeof nm,"sg%d",rs.id);T(g,c,nm,14,106);
 }else if(page==7){
  char b[12];int x=14;x+=T(g,c,"hs_part",x,92)+4;int own=0;for(int k=0;k<WsSuitPartRows;k++)if((gm.permanent.suitParts>>wsSuitPartOf(k))&1u)++own;snprintf(b,sizeof b,"%d/%d",own,WsSuitPartRows);snum(g,c,b,x,93,'g');
  T(g,c,"hs_partn",14,106);
 }else{
  char b[12];int x=14;x+=T(g,c,"hs_cos",x,92)+4;int own=0;for(int k=0;k<CostumeCount;k++)if((gm.permanent.costumes>>k)&1u)++own;snprintf(b,sizeof b,"%d/%d",own,CostumePlanned);snum(g,c,b,x,93,'g');
  T(g,c,"hs_cosn",14,106);
 }
 if(rs.showNeed)needBox(g,c,8,126,110,rs.need,gm);
 // 行
 for(int i=0;i<n;i++){
  const auto b=gRow6(i);const WsRow r=wsRow(gm,page,i);const bool hot=i==sel;const bool unk=r.st==WsState::Unknown;
  box(g,b.x,b.y,b.x+b.w,b.y+b.h,hot?P.LT:unk?P.H2:P.CR,hot?P.NV:P.K1);
  T(g,c,wsName(page,r,hot,nm,sizeof nm),b.x+6,b.y);T(g,c,wsEff(page,r,ef,sizeof ef),b.x+6,b.y+14);
  if((page==3||page==4)&&r.mx>0&&r.st!=WsState::NoSlot)for(int j=0;j<r.mx;j++){v3::rect(g,b.x+66+j*11,b.y+5,8,6,j<r.lv?P.C1:P.H1);outline(g,b.x+66+j*11,b.y+5,8,6,P.K0);}
  const int rx=b.x+b.w-5;
  switch(r.st){
   case WsState::Ready:case WsState::Short:{const uint64_t cc=gm.needCoinsNow(r.need);snumBig(g,c,"Y",cc,rx,b.y+5,gm.permanent.coins>=cc?'g':'r',2);break;}
   case WsState::Own:T(g,c,page>=5?"ws_has":"ws_own",rx,b.y+6,2);break;
   case WsState::Ride:T(g,c,"ws_ride",rx,b.y+6,2);break;
   case WsState::Worn:T(g,c,"ws_worn",rx,b.y+6,2);break;
   case WsState::Maxed:T(g,c,"g_mx",rx,b.y+6,2);break;
   case WsState::NoSlot:break;
   default:break;
  }
 }
 {const bool can=wsCan(rs);box(g,gUp.x,gUp.y,gUp.x+gUp.w,gUp.y+gUp.h,can?P.LT:P.CR,can?P.NV:P.K1,can?P.G1:-1);T(g,c,wsButton(page,rs),63,170,1);}
 footer(g,c);gearPager(g,c,page);
}
// ---- 海図（12 区の海。いまの区は chartIdx（0..11）。◀▶ で区を切り替え。訪れた区だけ地形の縮図・灯した星灯標・見つけた星を示す）
inline uint32_t chartClamp(const chaos::Game&,uint32_t i){return i>=uint32_t(chaos::SeaZones)?uint32_t(chaos::SeaZones-1):i;}
inline const dive3::Seabed& chartZone(const chaos::Game&gm,int zone){   // 縮図の元（出入りの時と同じ生成。ヒープに 1 つだけ持つ）
 static std::unique_ptr<dive3::Seabed> cache;static uint64_t seed=0;static int z=-1;
 const uint64_t sd=chaos::seaSeedOf(gm.permanent);
 if(!cache||seed!=sd||z!=zone){cache.reset(new dive3::Seabed(dive3::generateSeaZone(sd,zone)));seed=sd;z=zone;}
 return *cache;
}
inline int chartLayerPlate(int zone){return dive3::layerOfZone(zone);}
inline const char* chartBioPlate(const chaos::Game&gm,int zone,char*b,size_t n){snprintf(b,n,"z_b%d",dive3::zoneBiome(chaos::seaSeedOf(gm.permanent),zone));return b;}   // 区のバイオーム名の札（海のシードから）
// 縮図 1 枚（cw×ch 画素の格子）。岩・水・星灯標・星・出口。訪れていない区は暗く塗って返す（false）
inline bool drawZoneMini(Surface&g,const Pal&P,const chaos::Game&gm,int zone,int ox,int oy,int cw,int ch){
 using namespace dive3;
 const bool seenZ=(gm.permanent.seaVisited>>zone)&1u;
 if(!seenZ){v3::rect(g,ox,oy,COLS*cw,ROWS*ch,P.K0);return false;}
 const Seabed&sb=chartZone(gm,zone);const int lay=layerOfZone(zone);
 for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++){const int x=ox+c*cw,y=oy+r*ch;
  if(sb.solid(c,r)){v3::rect(g,x,y,cw,ch,lay>=2?P.H1:P.TL);if(r>0&&!sb.solid(c,r-1))v3::rect(g,x,y,cw,1,lay>=2?P.H3:P.GD);}
  else v3::rect(g,x,y,cw,ch,r<4?P.B3:r<8?P.B2:P.P0);}
 if(zone==0){const int x=ox+sb.exitCol*cw+cw/2;v3::diamond(g,x,oy+3,3,P.LT);}
 for(auto&o:sb.items)if(o.kind==ObjKind::Star){const bool got=(gm.permanent.seaStars>>zone)&1u;v3::diamond(g,ox+int(o.c*float(cw)),oy+int(o.r*float(ch)),got?5:4,got?P.C2:P.H3);}
 if(sb.lamp&&sb.shaftCol>=0){const bool lit=chaos::lampLit(gm.permanent,zone);const int x=ox+int(sb.lampPos.x/TILE*float(cw)),y=oy+int(sb.lampPos.y/TILE*float(ch));
  v3::diamond(g,x,y-5,lit?6:4,lit?P.LT:P.H3);v3::circ(g,x,y-5,8,lit?P.LT:P.H3);v3::rect(g,x,y-ROWS*0,1,1,P.WA);
  v3::rect(g,ox+(sb.shaftCol-1)*cw,oy,2*cw,y-oy-6,lit?P.C2:P.H2);}   // 浮上口（灯標の真上へ水面まで）
 return true;
}
// ソナー（艇の部品）が付いていれば、ダンジョンの入口がある区が海図に出る（訪れていなくても）。D1〜D7 の入口（海ごとに 1〜2 つ）と、どの海にも 1 つある D8（核への回廊・dunAll）まで
// 戻りはその区の入口のダンジョンの番号（無ければ -1。D1〜D7 を先に返す）
inline int sonarDun(const chaos::Game&gm,int zone){
 if(chaos::partTierEff(gm.outfit(),chaos::PK_SONAR)<1)return -1;dive3::DunPlan pl[3];const int n=dive3::dunAll(chaos::seaSeedOf(gm.permanent),pl);
 for(int k=0;k<n;k++)if(pl[k].zone==zone&&pl[k].id<dive3::DUN_D8)return pl[k].id;
 for(int k=0;k<n;k++)if(pl[k].zone==zone)return pl[k].id;
 return -1;
}
inline bool sonarEntrance(const chaos::Game&gm,int zone){return sonarDun(gm,zone)>=0;}
// 入口の印（海図の帯の下）。D8 は嵐の日だけ開く別の入口なので色を変える（紫の縁に暗い芯）
inline void sonarMark(Surface&g,int cx,int cy,int dun){const Pal&P=pal();if(dun==dive3::DUN_D8){v3::diamond(g,cx,cy,4,P.P3);v3::diamond(g,cx,cy,2,P.P1);}else v3::diamond(g,cx,cy,3,P.WA);}
inline void drawChart(Surface&g,const Ctx&c,const chaos::Game&gm,const UiState&u=UiState()){
 using namespace chaos::scr;using namespace chaos;const Pal&P=pal();drawBg(g,c,BG_CHART,P.K1);
 const int zone=int(chartClamp(gm,u.chartIdx));char nm[16];const bool seenZ=(gm.permanent.seaVisited>>zone)&1u;
 header(g);T(g,c,"c_title",8,4);
 {int x=44;x+=snumI(g,c,"",zone+1,x,5,'w',0,false)+3;T(g,c,"z_kuno",x,5);}
 snprintf(nm,sizeof nm,"z_l%d",chartLayerPlate(zone));chipHit(g,c,cScan,nm,P.CR);chip(g,c,258,3,58,tidePlate(gm,1),P.C1);
 box(g,18,30,302,127,P.CR,P.K0);const int CW=7,CH=3,OX=20,OY=33;
 const bool real=drawZoneMini(g,P,gm,zone,OX,OY,CW,CH);if(!real)T(g,c,"z_unv",160,72,1);
 for(int i=0;i<SeaZones;i++){const int x=22+i*23;const bool vis=(gm.permanent.seaVisited>>i)&1u;   // 12 区の帯
  v3::rect(g,x,121,19,5,i==zone?P.LT:vis?P.CR:P.H2);
  {const int sd=sonarDun(gm,i);if(sd>=0)sonarMark(g,x+9,131,sd);}   // ソナーが見つけたダンジョンの入口（D8 は紫）
  if(chaos::lampLit(gm.permanent,i))v3::diamond(g,x+9,119,2,P.LT);
  if(i==chaos::startZone(gm.permanent))v3::rect(g,x,127-1,19,1,P.C2);}
 {char bn[12];const int w=T(g,c,chartBioPlate(gm,zone,bn,sizeof bn),24,134);const int sd=sonarDun(gm,zone);if(sd>=0)T(g,c,sd==dive3::DUN_D8?"z_sonar8":"z_sonar",24+w+8,134);}   // ソナー: ダンジョンの入口がある区
 box(g,18,152,200,200,P.CR,P.K1);
 {int x=24;x+=T(g,c,"c_seen",x,156)+4;char b[16];snprintf(b,sizeof b,"%d/%d",chaos::bitCount(gm.permanent.speciesSeen&chaos::DiveSpeciesMask),chaos::DiveSpeciesCount);x+=snum(g,c,b,x,156,'w')+4;T(g,c,"c_species",x,156);}
 {int x=24;x+=T(g,c,"z_lamp",x,172)+4;char b[16];snprintf(b,sizeof b,"%d/3",chaos::bitCount(gm.permanent.seaLamps));x+=snum(g,c,b,x,172,'g')+10;
  x+=T(g,c,"z_star",x,172)+4;snprintf(b,sizeof b,"%d/%d",chaos::bitCount(gm.permanent.seaStars),SeaZones);snum(g,c,b,x,172,'c');}
 if(chaos::lampIndexOf(zone)>=0&&seenZ&&!chaos::lampLit(gm.permanent,zone))T(g,c,"z_nolamp",24,186);
 else T(g,c,tidePlate(gm,2),24,186);
 const bool ok=chaos::validStart(gm.permanent,zone);
 if(ok){box(g,cGo.x,cGo.y,cGo.x+cGo.w,cGo.y+cGo.h,P.LT,P.NV,P.G1);T(g,c,"c_from",255,158,1);T(g,c,"c_dive",255,176,1);}
 else{box(g,cGo.x,cGo.y,cGo.x+cGo.w,cGo.y+cGo.h,P.H2,P.K1);T(g,c,"z_nogo",255,166,1);}
 footer(g,c);
 {char b[24];snprintf(b,sizeof b,"%d/%d",zone+1,SeaZones);int wl=pw(c,"j_prev"),wr=pw(c,"j_next"),wn=numW(b);int x=160-(wl+6+wn+6+wr)/2;
  T(g,c,"j_prev",x,214);snum(g,c,b,x+wl+6,214,'g');T(g,c,"j_next",x+wl+6+wn+6,214);}
}
// ---- 図鑑
inline int journalPages(){return (chaos::SpeciesCount+chaos::scr::kJournalPerPage-1)/chaos::scr::kJournalPerPage;}
inline bool seen(const chaos::Game&gm,int id){return id>=0&&id<chaos::SpeciesCount&&(gm.permanent.speciesSeen&chaos::speciesBit(unsigned(id)));}
inline int selectedSpecies(const chaos::Game&gm,const UiState&u){
 using namespace chaos::scr;int first=u.jPage*kJournalPerPage;if(u.jSel>=first&&u.jSel<first+kJournalPerPage&&u.jSel<chaos::SpeciesCount)return u.jSel;
 for(int i=0;i<kJournalPerPage&&first+i<chaos::SpeciesCount;i++)if(seen(gm,first+i))return first+i;return first;
}
// 図鑑: その種が捕れるバイオーム名（biomes.hpp の魚の表から。入り切る数だけ）。列の終わり xmax を超えたら止める
inline void journalBiomes(Surface&g,const Ctx&c,int sp,int x,int y,int xmax){
 const uint32_t m=dive3::speciesBiomes(sp);char nm[12];
 for(int b=0;b<dive3::BIOMES;b++)if(m>>b&1u){snprintf(nm,sizeof nm,"z_b%d",b);const int w=pw(c,nm);if(x+w>xmax)break;T(g,c,nm,x,y);x+=w+4;}
}
// 特別枠（異星の生き物 50〜53）の印: 4 方向に尖る小さな星（9x9）。図鑑の札の隅・詳細の隅に置く。col=縁の光・core=芯
inline bool isAlien(int id){return id>=int(chaos::AlienFirst)&&id<int(chaos::AlienFirst+chaos::AlienCount);}
inline void alienStar(Surface&g,int cx,int cy,uint16_t col,uint16_t core){
 v3::rect(g,cx,cy-4,1,9,col);v3::rect(g,cx-4,cy,9,1,col);v3::diamond(g,cx,cy,2,col);v3::rect(g,cx,cy,1,1,core);
}
inline void drawJournal(Surface&g,const Ctx&c,const chaos::Game&gm,const UiState&u){
 using namespace chaos::scr;const Pal&P=pal();drawBg(g,c,BG_JOURNAL,P.K1);
 header(g);T(g,c,"j_title",8,4);chipHit(g,c,jMap,"j_map",P.CR);chipHit(g,c,jRec,"j_rec",P.CR);chipHit(g,c,jHelp,"j_help",P.CR);
 {int found=chaos::bitCount(gm.permanent.speciesSeen&chaos::SpeciesMask);char b[16];snprintf(b,sizeof b,"%d/%d",found,chaos::SpeciesCount);int wp=pw(c,"j_species"),wn=numW(b);int x=312-(wp+3+wn);snum(g,c,b,x,4,'g');T(g,c,"j_species",x+wn+3,4);}
 int sel=selectedSpecies(gm,u),first=u.jPage*kJournalPerPage;
 for(int i=0;i<kJournalPerPage;i++){
  int id=first+i;if(id>=chaos::SpeciesCount)break;auto b=jCard(i);bool known=seen(gm,id),hot=id==sel;int kind=chaos::species[id].kind;
  box(g,b.x,b.y,b.x+b.w,b.y+b.h,hot?P.LT:known?P.CR:P.H2,hot?P.NV:P.K1);
  char ic[16];snprintf(ic,sizeof ic,"%s_%s",known?"if":"ig",kindKey(kind));put(g,c,ic,b.x+37,b.y+24);
  char nm[16];snprintf(nm,sizeof nm,"sn%02d",id);if(known)T(g,c,nm,b.x+37,b.y+41,1);else T(g,c,"j_unk",b.x+37,b.y+41,1);
  if(isAlien(id))alienStar(g,b.x+b.w-7,b.y+7,known?P.C2:P.H3,known?P.WH:P.H2);   // 特別枠の印（未発見でも出す）
 }
 box(g,6,156,314,202,P.P2,P.K1);
 if(sel<chaos::SpeciesCount&&seen(gm,sel)){
  int kind=chaos::species[sel].kind;char nm[16];put(g,c,kind==3?"if_star1":(snprintf(nm,sizeof nm,"if_%s",kindKey(kind)),nm),40,179);
  snprintf(nm,sizeof nm,"sn%02d",sel);T(g,c,nm,76,159);snprintf(nm,sizeof nm,"jk%d",kind);{int wk=T(g,c,nm,76,174);if(isAlien(sel)){T(g,c,"jx_find",76+wk+8,174);alienStar(g,306,164,P.C2,P.WH);}else journalBiomes(g,c,sel,76+wk+8,174,312);}
  snprintf(nm,sizeof nm,"jz%d",std::clamp(int(chaos::species[sel].size)-1,0,2));int w=T(g,c,nm,76,187);
  if(sel<chaos::DiveSpeciesCount){snprintf(nm,sizeof nm,"jw%d",int(chaos::swimStyle(unsigned(sel))));T(g,c,nm,76+w+8,187);}
 }else T(g,c,"j_none",76,174);
 footer(g,c);
 {int pages=journalPages();char b[24];snprintf(b,sizeof b,"%d/%d",u.jPage+1,pages);int wl=pw(c,"j_prev"),wr=pw(c,"j_next"),wn=numW(b);int total=wl+6+wn+6+wr,x=160-total/2;
  T(g,c,"j_prev",x,214);snum(g,c,b,x+wl+6,214,'g');T(g,c,"j_next",x+wl+6+wn+6,214);}
 T(g,c,"j_goal",312,214,2);
}
// ---- 新しい魚（初めて捕った種）
inline void drawNewFish(Surface&g,const Ctx&c,int id){
 const Pal&P=pal();drawBg(g,c,BG_NEWFISH,P.P0);
 for(int a=0;a<360;a+=30){float ca=std::cos(a*3.14159265f/180),sa=std::sin(a*3.14159265f/180);line(g,int(160+ca*62),int(100+sa*62),int(160+ca*86),int(100+sa*86),P.C2);}
 v3::circ(g,160,100,52,P.C2);v3::circ(g,160,100,51,P.C1,0,0,8);v3::rect(g,160-29,100-31,3,1,P.WH);v3::rect(g,160-36,100-23,1,2,P.WH);
 int kind=chaos::species[std::clamp(id,0,chaos::SpeciesCount-1)].kind;char nm[16];snprintf(nm,sizeof nm,"ix_%s",kindKey(kind));put(g,c,nm,160,100);
 T(g,c,kind==3?"nf_star":"nf_first",160,10,1);
 box(g,60,166,260,208,P.P2,P.K1,P.G1);snprintf(nm,sizeof nm,"sb%02d",std::clamp(id,0,chaos::SpeciesCount-1));T(g,c,nm,160,170,1);
 {char a[16],b[16];snprintf(a,sizeof a,"nk%d",kind);snprintf(b,sizeof b,"nz%d",std::clamp(int(chaos::species[id].size)-1,0,2));
  int w1=pw(c,a),w2=pw(c,b),wd=pw(c,"nf_dot");int total=w1+6+wd+6+w2,x=160-total/2;T(g,c,a,x,188);T(g,c,"nf_dot",x+w1+6,188);T(g,c,b,x+w1+6+wd+6,188);}
 T(g,c,"nf_reg",160,220,1);
}
}
