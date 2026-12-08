#pragma once
// 緩急（easing）・tween・ばね・カメラ追従。標準ライブラリだけ（host 試験と firmware で同じ実装）。
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace engine {
enum class Ease:uint8_t{Linear,InQuad,OutQuad,InOutQuad,InCubic,OutCubic,InOutCubic,InSine,OutSine,InOutSine,InExpo,OutExpo,OutBack,OutElastic,OutBounce,Count};
inline float ease(Ease e,float t){
 t=std::clamp(t,0.f,1.f);
 constexpr float pi=3.14159265f;
 switch(e){
 case Ease::Linear:return t;
 case Ease::InQuad:return t*t;
 case Ease::OutQuad:return 1-(1-t)*(1-t);
 case Ease::InOutQuad:return t<.5f?2*t*t:1-std::pow(-2*t+2,2.f)/2;
 case Ease::InCubic:return t*t*t;
 case Ease::OutCubic:return 1-std::pow(1-t,3.f);
 case Ease::InOutCubic:return t<.5f?4*t*t*t:1-std::pow(-2*t+2,3.f)/2;
 case Ease::InSine:return 1-std::cos(t*pi/2);
 case Ease::OutSine:return std::sin(t*pi/2);
 case Ease::InOutSine:return -(std::cos(pi*t)-1)/2;
 case Ease::InExpo:return t==0?0:std::pow(2.f,10*t-10);
 case Ease::OutExpo:return t==1?1:1-std::pow(2.f,-10*t);
 case Ease::OutBack:{constexpr float c1=1.70158f,c3=c1+1;return 1+c3*std::pow(t-1,3.f)+c1*std::pow(t-1,2.f);}
 case Ease::OutElastic:{if(t==0||t==1)return t;constexpr float c4=2*pi/3;return std::pow(2.f,-10*t)*std::sin((t*10-.75f)*c4)+1;}
 case Ease::OutBounce:{constexpr float n1=7.5625f,d1=2.75f;
  if(t<1/d1)return n1*t*t;
  if(t<2/d1){t-=1.5f/d1;return n1*t*t+.75f;}
  if(t<2.5f/d1){t-=2.25f/d1;return n1*t*t+.9375f;}
  t-=2.625f/d1;return n1*t*t+.984375f;}
 default:return t;
 }
}
// 時間 dur(ms) で from→to。update(dtMs) は進めて現在値を返す。完了後は to のまま。
struct Tween{
 float from=0,to=0;uint32_t dur=0,t=0;Ease e=Ease::Linear;
 void start(float a,float b,uint32_t ms,Ease k=Ease::OutCubic){from=a;to=b;dur=ms;t=0;e=k;}
 bool done()const{return t>=dur;}
 float value()const{return dur==0||t>=dur?to:from+(to-from)*ease(e,float(t)/float(dur));}
 float update(uint32_t dtMs){t=std::min<uint32_t>(dur,t+dtMs);return value();}
};
// 減衰ばね（半陰的オイラー。dt が大きいときは小刻みに分けて発散を防ぐ）。
struct Spring{
 float x=0,v=0,target=0,stiffness=180,damping=18;
 void snap(float p){x=target=p;v=0;}
 void step(float dt){
  int n=std::max(1,int(std::ceil(dt/0.008f)));float h=dt/float(n);
  for(int i=0;i<n;i++){float a=stiffness*(target-x)-damping*v;v+=a*h;x+=v*h;}
 }
 bool settled(float eps=0.05f)const{return std::fabs(target-x)<eps&&std::fabs(v)<eps;}
};
// 臨界減衰（Unity の SmoothDamp 相当）。smoothTime は目標へ近づく目安の秒数。vel は呼び出し側が持つ。
inline float smoothDamp(float cur,float target,float&vel,float smoothTime,float dt){
 if(dt<=0)return cur;
 smoothTime=std::max(0.0001f,smoothTime);float omega=2.f/smoothTime,x=omega*dt;
 float expo=1.f/(1.f+x+0.48f*x*x+0.235f*x*x*x),change=cur-target,orig=target;
 float maxChange=1e9f;change=std::clamp(change,-maxChange,maxChange);target=cur-change;
 float temp=(vel+omega*change)*dt;vel=(vel-omega*temp)*expo;float out=target+(change+temp)*expo;
 if((orig-cur>0)==(out>orig)){out=orig;vel=(out-orig)/dt;}
 return out;
}
// カメラ追従。目標へなめらかに寄り、進行方向へ少し先読みし、範囲の外へは出ない。
struct CameraFollow{
 float x=0,y=0,vx=0,vy=0,smoothTime=0.18f,lookahead=0.f;
 float minX=-1e9f,minY=-1e9f,maxX=1e9f,maxY=1e9f;
 void snap(float px,float py){x=clampX(px);y=clampY(py);vx=vy=0;}
 float clampX(float v)const{return std::clamp(v,minX,maxX);}
 float clampY(float v)const{return std::clamp(v,minY,maxY);}
 // tx,ty: 目標（画面の左上の世界座標）。dirX/dirY: 進行方向 -1..1（先読み）
 void update(float tx,float ty,float dt,float dirX=0,float dirY=0){
  tx=clampX(tx+dirX*lookahead);ty=clampY(ty+dirY*lookahead);
  x=smoothDamp(x,tx,vx,smoothTime,dt);y=smoothDamp(y,ty,vy,smoothTime,dt);
 }
 bool settled(float eps=0.3f)const{return std::fabs(vx)<eps&&std::fabs(vy)<eps;}
};
}
