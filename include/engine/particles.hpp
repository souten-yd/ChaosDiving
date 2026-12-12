#pragma once
// 粒子（泡・光の粒・砂煙）。固定長のプール（確保なし）。乱数は xorshift で、同じ種なら同じ動き（試験・実機で比べられる）。
#include <cmath>
#include "gfx.hpp"
#include "ease.hpp"
namespace engine {
struct Rng{
 uint32_t s=0x9E3779B9u;
 explicit Rng(uint32_t seed=1):s(seed?seed:1){}
 uint32_t next(){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
 float unit(){return float(next()>>8)/16777216.f;}
 float range(float a,float b){return a+(b-a)*unit();}
};
enum class PKind:uint8_t{Bubble,Glow,Dust,Spark};
struct Particle{
 float x=0,y=0,vx=0,vy=0,ax=0,ay=0,life=0,maxLife=0,size=1,grow=0,drag=0,phase=0,wobble=0;
 uint16_t color=0xFFFF;PKind kind=PKind::Bubble;bool alive=false;
};
struct EmitSpec{
 PKind kind=PKind::Bubble;float speedMin=8,speedMax=20,angleMin=-100,angleMax=-80; // 度。上向き=-90
 float lifeMin=1.2f,lifeMax=2.4f,sizeMin=1.5f,sizeMax=3.5f,grow=0,ay=-6,drag=0,wobble=0;uint16_t color=0xDF7F;
};
template<unsigned N> struct ParticlePool{
 Particle p[N];Rng rng{1};unsigned live=0,spawned=0,dropped=0;
 void clear(){for(auto&q:p)q.alive=false;live=0;}
 Particle* spawn(float x,float y,const EmitSpec&e){
  for(auto&q:p)if(!q.alive){
   float a=e.angleMin+(e.angleMax-e.angleMin)*rng.unit(),sp=rng.range(e.speedMin,e.speedMax),r=a*3.14159265f/180.f;
   q=Particle{};q.alive=true;q.x=x;q.y=y;q.vx=std::cos(r)*sp;q.vy=std::sin(r)*sp;q.ay=e.ay;q.drag=e.drag;
   q.maxLife=q.life=rng.range(e.lifeMin,e.lifeMax);q.size=rng.range(e.sizeMin,e.sizeMax);q.grow=e.grow;q.color=e.color;q.kind=e.kind;
   q.wobble=e.wobble;q.phase=rng.range(0,6.2831853f);++live;++spawned;return &q;
  }
  ++dropped;return nullptr;
 }
 void burst(float x,float y,const EmitSpec&e,unsigned n){for(unsigned i=0;i<n;i++)spawn(x,y,e);}
 void update(float dt){
  live=0;
  for(auto&q:p){
   if(!q.alive)continue;q.life-=dt;if(q.life<=0){q.alive=false;continue;}
   if(q.drag>0){float k=std::max(0.f,1.f-q.drag*dt);q.vx*=k;q.vy*=k;}
   q.vy+=q.ay*dt;q.vx+=q.ax*dt;q.phase+=dt*4.f;
   q.x+=(q.vx+(q.wobble?std::sin(q.phase)*q.wobble:0.f))*dt;q.y+=q.vy*dt;q.size+=q.grow*dt;++live;
  }
 }
 // 世界座標の粒子を、カメラ（cx,cy）を引いて描く。範囲外は描かない。
 void draw(Surface&s,float cx,float cy)const{
  for(auto&q:p){
   if(!q.alive)continue;int x=int(q.x-cx),y=int(q.y-cy);float t=q.life/q.maxLife;
   int r=std::max(1,int(q.size));if(x<-r||y<-r||x>=s.w+r||y>=s.h+r)continue;
   unsigned a=unsigned(std::clamp(t*2.f,0.f,1.f)*14.f)+2;  // 終わり際に薄くなる
   switch(q.kind){
    case PKind::Bubble:ring(s,x,y,r,q.color,a);break;
    case PKind::Glow:disc(s,x,y,r,q.color,a,true);break;
    case PKind::Dust:disc(s,x,y,r,q.color,a/2+1,false);break;
    case PKind::Spark:s.put(x,y,q.color);break;
   }
  }
 }
 private:
 static void px(Surface&s,int x,int y,uint16_t c,unsigned a,bool add){
  if(x<0||y<s.y0||x>=s.w||y>=s.y1)return;uint16_t o=s.get(x,y);s.put(x,y,add?add565(c,o,a):blend565(c,o,a));
 }
 static void disc(Surface&s,int cx,int cy,int r,uint16_t c,unsigned a,bool add){
  for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){int d=x*x+y*y;if(d>r*r)continue;
   unsigned aa=add?a*(r*r+1-d)/(r*r+1):a;px(s,cx+x,cy+y,c,std::max(1u,aa),add);}
 }
 static void ring(Surface&s,int cx,int cy,int r,uint16_t c,unsigned a){
  for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){int d=x*x+y*y;if(d>r*r||d<(r-1)*(r-1))continue;px(s,cx+x,cy+y,c,a,false);}
  if(r>=3)px(s,cx-r/2,cy-r/2,0xFFFF,a,false); // ハイライト
 }
};
}
