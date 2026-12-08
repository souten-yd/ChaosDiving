#include "chaos/game.hpp"
#include "chaos/save.hpp"
#include <cassert>
#include <iostream>
using namespace chaos;
int main(){
 for(uint64_t s=0;s<1000;s++){Campaign c;c.seed=s;for(uint32_t i=0;i<100;i++){auto r=generate(c,i),r2=generate(c,i);assert(r.solid==r2.solid);auto d=distances(r,ENTRY);assert(d[EXIT]==W-1);for(int p=0;p<N;p++)if(!r.solid[p])assert(d[p]>=0);for(auto f:r.fish)assert(f.cell>=0&&!r.solid[f.cell]);}}
 Game g;for(int i=1;i<=7;i++){assert(g.permanent.day==i);g.start();g.goHome();g.tick();assert(g.scene==Scene::Result);g.next();}assert(g.permanent.epoch==1&&g.permanent.day==1);
 g.start();g.air=1;g.tick();assert(g.outcome==End::Lost&&g.permanent.epoch==2);
 g.next();g.start();g.tap(EXIT);for(int i=0;i<20;i++)g.tick();assert(g.region==1);g.goHome();int reserve=g.reserve();int air=g.air;while(g.scene==Scene::Dive)g.tick();assert(g.outcome==End::Returned&&air>=reserve);assert(g.permanent.best==1);
 g.next();g.start();g.region=100000;g.map=generate(g.permanent,g.region);g.pos=EXIT;g.target=EXIT;g.tick();assert(g.region==100001);assert(g.reserve()>g.air);
 g.next();Game revisit;revisit.start();auto f=revisit.map.fish[0];revisit.tap(f.cell);while(revisit.target>=0)revisit.tick();assert(revisit.cargo==1&&!revisit.present(0));revisit.tap(EXIT);while(revisit.region==0)revisit.tick();revisit.tap(ENTRY);revisit.tick();assert(revisit.region==0&&!revisit.present(0));
 auto rec=encode(g.permanent,5);Campaign c;uint32_t n;assert(decode(rec,c,n)&&n==5&&c.epoch==g.permanent.epoch);rec[12]^=1;assert(!decode(rec,c,n));
 std::cout<<"100000 regions and lifecycle checks passed\n";
}
