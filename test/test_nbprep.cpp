// 隣の区を裏で前もって作る（Game::startPrep・prepBody）の試験。
// 目的: 裏で作った区（地形・区の仕上げ・魚の置き場）を使っても、その場で作った区と全く同じ海と魚になる。
//       作っている途中で読む距離に入ったとき（待つ道）と、作り終えた後で読む道の両方。天気（晴れ・風雨・嵐）と出口の区（0・5）を変える。
// 根拠: 実機では隣の区を作る処理が境目の 1 コマで 40〜50ms かかる（docs/perf-checklist.md）。裏へ移しても遊びは変えない。
#include <cstdio>
#include <cstring>
#define private public
#include "chaos/dive3.hpp"
#undef private
using namespace dive3;
#define CHECK(c,msg) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);return 1;}}while(0)
// 遅れて走らせる係（実機の裏のタスクの代わり）: 預かった仕事は、次の歩みの頭か、待つ道で走る
static void(*pfn)(void*)=nullptr;static void*parg=nullptr;static int runs=0,waits=0;
static bool later(void(*fn)(void*),void*a){pfn=fn;parg=a;runs++;return true;}
static void flush(){if(pfn){auto f=pfn;pfn=nullptr;f(parg);}}
static void waitRun(){waits++;flush();}
static bool sameFish(const Fish&a,const Fish&b){return a.kind==b.kind&&a.x==b.x&&a.y==b.y&&a.sp==b.sp&&a.zone==b.zone&&a.school==b.school&&a.state==b.state&&a.anim==b.anim;}
static int sweep(uint64_t sea,int home,Wx wx,bool eager){
 SeaSpec sp;sp.seed=sea;sp.home=home;
 Game A(7,8,nullptr,3,1,1,nullptr,wx,nullptr,&sp),B(7,8,nullptr,3,1,1,nullptr,wx,nullptr,&sp);A.start();B.start();
 B.prepRun=later;B.prepWait=waitRun;
 // 出口の区から右の端まで泳ぎ、また左の端まで戻る（1 歩 = 1 マスの 1/3）
 auto step=[&](float x)->int{
  if(eager)flush();   // 作り終えた後で読む道（eager=false なら、読むときに待つ道）
  A.d.x=B.d.x=x;A.syncZones();B.syncZones();
  CHECK(A.sb.zone==B.sb.zone&&A.nbOn==B.nbOn,"いまの区と隣の区の有無が同じ");
  if(A.nbOn){CHECK(A.nb.zone==B.nb.zone&&A.nb.m==B.nb.m,"隣の区の地形が同じ");CHECK(A.nb.currents.size()==B.nb.currents.size(),"隣の区の流れが同じ");}
  CHECK(A.sb.m==B.sb.m,"いまの区の地形が同じ");
  CHECK(A.fish.size()==B.fish.size()&&A.schools.size()==B.schools.size()&&A.shards.size()==B.shards.size(),"魚・群れ・かけらの数が同じ");
  for(size_t i=0;i<A.fish.size();i++)CHECK(sameFish(A.fish[i],B.fish[i]),"魚が同じ");
  CHECK(A.rnd()==B.rnd(),"乱数の進みが同じ");
  return 0;};
 const float x0=home*WW+WW*.5f;
 for(float x=x0;x<ZONES*WW-TILE;x+=TILE/3.f)if(step(x))return 1;
 for(float x=ZONES*WW-TILE;x>TILE;x-=TILE/3.f)if(step(x))return 1;
 flush();return 0;
}
int main(){
 const Wx wxs[]={Wx::Clear,Wx::Rain,Wx::Storm};
 for(uint64_t k=1;k<=6;k++)for(int home:{0,5})for(Wx wx:wxs)for(bool eager:{true,false})
  if(sweep(mix64(k*7919),home,wx,eager)){std::printf("  sea=%llu home=%d wx=%d eager=%d\n",(unsigned long long)k,home,int(wx),int(eager));return 1;}
 CHECK(runs>100,"裏で作る仕事が走った");CHECK(waits>0,"待つ道も通った");
 std::printf("nbprep ok runs=%d waits=%d\n",runs,waits);return 0;
}
