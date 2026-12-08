#pragma once
// スプライトの再生。コマごとの時間（ms）で進める。speed で全体の速さ、once/pingpong に対応。
#include "gfx.hpp"
namespace engine {
struct Animator{
 const SpriteSet* set=nullptr;int sprite=-1;SpriteInfo info{};
 uint32_t timeInFrame=0;uint16_t index=0;int8_t dir=1;bool finished=false;float speed=1.f;
 bool play(const SpriteSet&s,int id,bool restart=false){
  if(!restart&&set==&s&&sprite==id)return true;
  SpriteInfo si;if(id<0||!s.sprite(unsigned(id),si))return false;
  set=&s;sprite=id;info=si;index=0;timeInFrame=0;dir=1;finished=false;return true;
 }
 bool play(const SpriteSet&s,const char*name,bool restart=false){return play(s,s.find(name),restart);}
 void update(uint32_t dtMs){
  if(!set||sprite<0||finished||info.count==0)return;
  uint32_t t=timeInFrame+uint32_t(float(dtMs)*speed);
  for(int guard=0;guard<64;guard++){
   Frame f;if(!set->frame(info.first+index,f))return;uint32_t ms=f.ms?f.ms:1;
   if(t<ms){timeInFrame=t;return;}
   if(info.count==1){if(info.loop==1){finished=true;timeInFrame=ms;}else timeInFrame=t%ms;return;}
   t-=ms;
   if(info.loop==2){if(dir>0&&index+1>=info.count)dir=-1;else if(dir<0&&index==0)dir=1;index=uint16_t(index+dir);}
   else if(index+1<info.count)index++;
   else if(info.loop==1){finished=true;timeInFrame=ms;return;}
   else index=0;
  }
  timeInFrame=0; // 何秒も止まっていた（64 コマ以上進む）ときは先頭の時間へ
 }
 bool current(Frame&f)const{return set&&sprite>=0&&set->frame(info.first+index,f);}
 void draw(Surface&s,int x,int y,bool flip=false,unsigned alpha=16,bool additive=false)const{Frame f;if(current(f))blitFrame(s,f,set->key(),x,y,flip,alpha,additive);}
};
}
