#include "chaos/save_journal.hpp"
#include <cassert>
#include <iostream>
using namespace chaos;
int main(){
 unsigned dives=0,lost=0,storms=0,returns=0,ticks=0,reboots=0;
 for(uint64_t seed=0;seed<64;seed++){
  Campaign c;c.seed=seed;Game g(c);uint64_t rng=seed,clock=1800000000;uint32_t generation=0;
  auto rnd=[&](){rng=mix(rng);return rng;};
  for(unsigned day=0;day<56;day++){
   g.observeClock(clock);
   if(g.permanent.beacon){g.openDrone();if(g.permanent.rewardReady)g.claim();if(!g.permanent.mission.active)g.dispatch(1,rnd()%3,rnd()%4);g.next();}
   g.openWorkshop();for(int k=0;k<4;k++)g.upgrade(k);g.next();
   if(day%3==0){g.openFishing();g.castLine();for(int i=0;i<3000&&!g.fishIdle();i++){g.fishTick(i%60<30?-1:1);g.fishTap();}g.next();}
   g.start();++dives;
   for(unsigned i=0;i<3000&&g.scene==Scene::Dive;i++){
    if(!g.returning){
     if(day%9!=0&&(g.air<g.reserve()+80||g.cargo>=g.capacity()||i>100))g.goHome();
     else if(i%7==0){unsigned choice=rnd()%8;if(choice<6&&g.present(choice))g.tap(g.map.fish[choice].cell);else if(choice==6)g.tap(EXIT);else g.tap(rnd()%N);}
    }
    g.tick();++ticks;
    assert(g.pos>=0&&g.pos<N&&g.cargo>=0&&g.cargo<=g.capacity()&&g.air>=0&&g.region>=g.anchor);
    if(g.scene==Scene::Dive)assert(!g.map.solid[g.pos]);
   }
   assert(g.scene==Scene::Result);
   if(g.outcome==End::Lost)++lost;else if(g.outcome==End::Storm)++storms;else if(g.outcome==End::Returned)++returns;else assert(false);
   g.next();auto record=encodeJournal(g.permanent,++generation);Campaign restored;uint32_t n;
   assert(decodeStored(record.data(),record.size(),restored,n)&&n==generation);
   assert(encodeJournal(restored,n)==record);g=Game(restored);++reboots;clock+=300+rnd()%3600;
  }
 }
 assert(dives==3584&&lost+storms+returns==dives&&lost>0&&returns>0&&storms>0);
 std::cout<<"soak dives="<<dives<<" lost="<<lost<<" storms="<<storms<<" returned="<<returns<<" ticks="<<ticks<<" reloads="<<reboots<<"\n";
}
