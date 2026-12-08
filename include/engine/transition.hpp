#pragma once
// 画面の切り替え。今の画面の上へ「覆い」を描く方式（2 枚目の画面は要らない）。
// cover フェーズで 0→1 に覆い、coveredNow() が true になった瞬間にシーンを切り替え、reveal フェーズで 1→0 に開く。
#include "gfx.hpp"
#include "ease.hpp"
namespace engine {
enum class Wipe:uint8_t{Fade,WipeLeft,WipeRight,WipeDown,IrisClose,Blinds};
struct Transition{
 Wipe kind=Wipe::Fade;uint16_t color=0;uint32_t coverMs=250,revealMs=250,t=0;bool active=false,switched=false;Ease e=Ease::InOutQuad;
 void start(Wipe k,uint32_t cover=250,uint32_t reveal=250,uint16_t c=0){kind=k;coverMs=cover;revealMs=reveal;color=c;t=0;active=true;switched=false;}
 // 0=見えている … 1=全部覆われた
 float level()const{
  if(!active)return 0;
  if(t<coverMs)return ease(e,float(t)/float(coverMs?coverMs:1));
  if(coverMs==0&&t==0)return 1;
  uint32_t u=t-coverMs;return 1.f-ease(e,float(u)/float(revealMs?revealMs:1));
 }
 void update(uint32_t dt){if(!active)return;t+=dt;if(t>=coverMs+revealMs){active=false;t=0;}}
 // 覆い切って切り替えのときだけ 1 回 true（呼び出し側はここでシーンを変える）
 bool coveredNow(){if(active&&!switched&&t>=coverMs){switched=true;return true;}return false;}
 bool busy()const{return active;}
 void draw(Surface&s)const{
  float L=level();if(L<=0.f)return;
  if(L>=0.999f){fillRect(s,s.bounds(),color);return;}
  switch(kind){
   case Wipe::Fade:{unsigned a=unsigned(L*16.f+.5f);if(a>=16)fillRect(s,s.bounds(),color);else for(int y=0;y<s.h;y++)for(int x=0;x<s.w;x++)s.put(x,y,blend565(color,s.get(x,y),a));break;}
   case Wipe::WipeLeft:fillRect(s,{0,0,int(L*s.w+.5f),s.h},color);break;
   case Wipe::WipeRight:{int w=int(L*s.w+.5f);fillRect(s,{s.w-w,0,w,s.h},color);break;}
   case Wipe::WipeDown:fillRect(s,{0,0,s.w,int(L*s.h+.5f)},color);break;
   case Wipe::Blinds:{int slat=16,fill=int(L*slat+.5f);for(int y=0;y<s.h;y+=slat)fillRect(s,{0,y,s.w,fill},color);break;}
   case Wipe::IrisClose:{
    float rmax=std::sqrt(float(s.w*s.w+s.h*s.h))/2.f,r=rmax*(1.f-L);float r2=r*r;int cx=s.w/2,cy=s.h/2;
    for(int y=0;y<s.h;y++){float dy=float(y-cy);float rem=r2-dy*dy;int half=rem>0?int(std::sqrt(rem)):-1;
     if(half<0){fillRect(s,{0,y,s.w,1},color);continue;}
     fillRect(s,{0,y,std::max(0,cx-half),1},color);fillRect(s,{cx+half+1,y,std::max(0,s.w-(cx+half+1)),1},color);}
    break;}
  }
 }
};
}
