// 潜水画面の重ね表示（純粋な部分）。Surface に描く。firmware（dive_v2.h）と host（test/render_dive.cpp）で同じコードが動く。
// 世界を全面に描き、その上に小さく重ねる（半透明の暗い板＋縁取りの文字）。毎フレーム描き直すので、下の絵が変わっても差分転送で崩れない。
#pragma once
#include <algorithm>
#include <cmath>
#include "engine/gfx.hpp"
#include "engine/font5x7.hpp"
#include "chaos/game.hpp"
namespace chaos{
inline const char* diveHint(const Game&game){
 if(game.selectedFish>=0)return "HOLD / RELEASE";
 if(game.smallBubble)return "BUBBLE TOO SMALL";
 if(game.riskyFish>=0)return "RISK: TAP AGAIN";
 if(game.air<=game.reserve())return "LOW RETURN AIR";
 if(tideDrag(game.map,game.pos,tide(game.permanent)))return "CURRENT DRAG";
 if(game.pos==BeaconCell&&game.canRefill())return "BEACON / AIR";
 if(game.pos==game.map.facilityCell&&!game.facilityAvailable())return "CACHE / RECOVERED";
 if(game.map.facility!=Facility::None&&game.facilityAvailable()){int id=relicId(game.map,game.region);if(id>=0&&!((game.permanent.relics|game.relicHaul)&(1u<<id)))return "RELIC / ARCHIVE";return facilityName(game.map.facility);}
 return biomeRisk[localBiome(game.map,game.pos)];
}
}
namespace v2 {
using namespace engine;
struct HudModel{int air=0,reserve=0,airMax=1,cargo=0,capacity=0,day=1,biome=0,tide=0;uint32_t region=0;bool returning=false,warning=false;const char*hint="";};
inline HudModel hudModel(const chaos::Game&g){
 HudModel m;m.air=g.air;m.airMax=g.airMax();m.reserve=g.reserve();m.cargo=g.cargo;m.capacity=g.capacity();m.day=int(g.permanent.day);
 m.biome=chaos::localBiome(g.map,g.pos);m.tide=int(chaos::tide(g.permanent));m.region=g.region;m.returning=g.returning;
 m.warning=g.riskyFish>=0||g.air<=m.reserve;m.hint=chaos::diveHint(g);return m;
}
// ---- 色（利用者の指定: 枠 #0B1732・中身は水色 → 少ないと橙 → 赤）
static const uint16_t kOutline=rgb565(11,23,50),kGaugeBack=rgb565(9,34,62);
static const uint16_t kTextMain=rgb565(234,248,244),kTextSub=rgb565(242,220,165),kTextWarn=rgb565(241,140,125);
inline int airPct(const HudModel&m){return std::clamp(m.air*100/std::max(1,m.airMax),0,100);}
inline uint16_t airColor(int pct){return pct>50?rgb565(80,220,255):pct>25?rgb565(255,160,40):rgb565(255,70,60);}
inline bool airBlink(int pct,uint32_t now){return pct<=25&&((now/250)&1);}   // 1/4 以下は点滅
// ---- 小さな描画の道具
inline void shade(Surface&s,Rect r,unsigned a16=11,uint16_t dark=kOutline){   // 半透明の暗い板（a16/16 だけ dark へ寄せる）
 r=Rect::intersect(r,s.bounds());if(r.empty())return;
 unsigned dr=(dark>>11)&31,dg=(dark>>5)&63,db=dark&31;
 for(int y=r.y;y<r.y+r.h;y++)for(int x=r.x;x<r.x+r.w;x++){
  uint16_t c=s.get(x,y);unsigned R=(c>>11)&31,G=(c>>5)&63,B=c&31;
  R=(R*(16-a16)+dr*a16)>>4;G=(G*(16-a16)+dg*a16)>>4;B=(B*(16-a16)+db*a16)>>4;
  s.put(x,y,uint16_t((R<<11)|(G<<5)|B));}
}
inline void glyph(Surface&s,int x,int y,char ch,uint16_t c,int size){
 if(ch<32||ch>126)ch='?';const uint8_t*g=&kFont5x7[(ch-32)*5];
 for(int cx=0;cx<5;cx++)for(int cy=0;cy<7;cy++)if(g[cx]>>cy&1)for(int dy=0;dy<size;dy++)for(int dx=0;dx<size;dx++)s.put(x+cx*size+dx,y+cy*size+dy,c);
}
// 文字（縁取りの影付き）。幅は 6*size/字
inline int textWidth(const char*t,int size=1){int n=0;while(t[n])++n;return n*6*size;}
inline void drawText(Surface&s,int x,int y,const char*t,uint16_t c,int size=1,bool shadow=true){
 if(shadow)for(int i=0;t[i];i++)glyph(s,x+i*6*size+1,y+1,t[i],kOutline,size);
 for(int i=0;t[i];i++)glyph(s,x+i*6*size,y,t[i],c,size);
}
inline void fishIcon(Surface&s,int x,int y){
 static const char* const k[7]={"....XXXX....","..XXXXXXXX.X",".XXXXXXXXXXX","XXOXXXXXXXXX",".XXXXXXXXXXX","..XXXXXXXX.X","....XXXX...."};
 for(int j=0;j<7;j++)for(int i=0;i<12;i++)if(k[j][i]!='.')s.put(x+i+1,y+j+1,kOutline);
 for(int j=0;j<7;j++)for(int i=0;i<12;i++)if(k[j][i]!='.')s.put(x+i,y+j,k[j][i]=='O'?kOutline:rgb565(243,201,76));
}
inline void gauge(Surface&s,int x,int y,int w,int h,const HudModel&m,uint32_t now){
 int pct=airPct(m);fillRect(s,{x,y,w,h},kOutline);fillRect(s,{x+1,y+1,w-2,h-2},kGaugeBack);
 int fw=(w-2)*pct/100;if(fw>0&&!airBlink(pct,now))fillRect(s,{x+1,y+1,fw,h-2},airColor(pct));
 int rp=int(std::min<int64_t>(100,int64_t(m.reserve)*100/std::max(1,m.airMax)));int rx=x+1+(w-2)*rp/100;   // 帰りに要る空気の目印
 fillRect(s,{rx,y,1,h},rgb565(242,220,165));
}
// 戻る印（触る場所）。キャンバス座標
inline Rect returnRect(bool round){return round?Rect{160,316,64,18}:Rect{256,218,60,18};}
inline void returnMark(Surface&s,const HudModel&m,bool round){
 Rect r=returnRect(round);shade(s,r,9);fillRect(s,{r.x,r.y,r.w,1},kOutline);fillRect(s,{r.x,r.y+r.h-1,r.w,1},kOutline);fillRect(s,{r.x,r.y,1,r.h},kOutline);fillRect(s,{r.x+r.w-1,r.y,1,r.h},kOutline);
 const char*t=m.returning?"...":"RETURN";drawText(s,r.x+(r.w-textWidth(t))/2,r.y+5,t,kTextSub);
}
// 空気の外周の弧（StopWatch）。中心 (cx,cy) はキャンバス座標。100 個の点
inline void airArc(Surface&s,int cx,int cy,const HudModel&m,uint32_t now,int radius=224){
 int air=airPct(m),res=int(std::min<int64_t>(100,int64_t(m.reserve)*100/std::max(1,m.airMax)));
 for(int i=0;i<100;i++){
  uint16_t c=i>=air?kOutline:(airBlink(air,now)?kOutline:(i<std::min(air,res)&&(i&1)?rgb565(242,220,165):airColor(air)));
  float th=(float(i)*2.6f+140.f)*3.14159265f/180.f;int x=cx+int(radius*std::cos(th)),y=cy+int(radius*std::sin(th));
  for(int dy=-3;dy<=3;dy++)for(int dx=-3;dx<=3;dx++)if(dx*dx+dy*dy<=9)s.put(x+dx,y+dy,c);
 }
}
// 丸い画面の外（四隅）は描かない。中心・半径はキャンバス座標
inline void maskRound(Surface&s,int cx,int cy,int r){
 for(int y=0;y<s.h;y++){int dy=y-cy;int rr=r*r-dy*dy;int half=rr>0?int(std::sqrt(float(rr))):-1;
  int x0=std::max(0,cx-half),x1=std::min(s.w,cx+half+1);if(half<0){x0=s.w;x1=0;}
  if(x0>0)fillRect(s,{0,y,x0,1},0);if(x1<s.w)fillRect(s,{x1,y,s.w-x1,1},0);}
}
inline void drawHud(Surface&s,const HudModel&m,bool round,uint32_t now){
 char b[48];const char*bio=chaos::biomeNames[std::min(m.biome,chaos::BiomeCount-1)];const char*tide=chaos::tideName(chaos::Tide(m.tide));
 uint16_t hc=m.warning?kTextWarn:kTextSub;int pct=airPct(m);
 if(!round){
  // 左上: 空気ゲージ 80x6＋数値・日 / 右上: かご / 左下: 場所・潮・ひとこと / 右下: 戻る
  shade(s,{2,2,94,26});gauge(s,5,5,80,6,m,now);
  snprintf(b,sizeof b,"O2 %d  D%d/7",pct,m.day);drawText(s,6,15,b,kTextMain);
  snprintf(b,sizeof b,"%d/%d",m.cargo,m.capacity);int w=12+4+textWidth(b);shade(s,{318-w-6,2,w+8,16});fishIcon(s,318-w-2,6);drawText(s,318-w+16,6,b,m.cargo>=m.capacity?kTextWarn:kTextMain);
  int hw=std::max(textWidth(m.hint),84)+8;shade(s,{2,212,hw,26});
  snprintf(b,sizeof b,"%s #%lu %s",bio,(unsigned long)m.region,tide);drawText(s,6,215,b,kTextMain);drawText(s,6,226,m.hint,hc);
  returnMark(s,m,false);
 }else{
  // 上の弦: 空気%・日・場所 / 下の弦: かご・ひとこと・戻る。空気の弧は外周
  int tw=std::max(textWidth("O2 100%  DAY 7/7"),textWidth("CORE FIELD #99999 CURRENT"))+8;
  shade(s,{(s.w-tw)/2,10,tw,26});
  snprintf(b,sizeof b,"O2 %d%%  DAY %d/7",pct,m.day);drawText(s,(s.w-textWidth(b))/2,13,b,kTextMain);
  snprintf(b,sizeof b,"%s #%lu %s",bio,(unsigned long)m.region,tide);drawText(s,(s.w-textWidth(b))/2,24,b,kTextSub);
  snprintf(b,sizeof b,"BAG %d/%d",m.cargo,m.capacity);int bw=std::max(textWidth(m.hint),12+4+textWidth(b))+8;shade(s,{(s.w-bw)/2,288,bw,26});
  fishIcon(s,(s.w-bw)/2+4,291);drawText(s,(s.w-bw)/2+20,291,b,m.cargo>=m.capacity?kTextWarn:kTextMain);drawText(s,(s.w-textWidth(m.hint))/2,302,m.hint,hc);
  returnMark(s,m,true);
 }
}
}
