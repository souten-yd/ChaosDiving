#include "chaos/game.hpp"
#include "chaos/save.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace chaos;
// Runs the actual tick/return/sales/upgrade code. A trial action is simulated
// on a copy before choosing it; this is an ideal informed policy, not a human benchmark.
struct Totals{unsigned dives=0,lost=0,storms=0,ticks=0,fish=0,beacons=0,records=0,gear=0,drone=0,modules=0;uint64_t sales=0,parts=0;};
bool move(Game&g,int cell,unsigned& ticks,bool precise=false){
 Game trial=g;auto before=trial.region;int oldCargo=trial.cargo;
 if(precise){if(!trial.beginBubble(cell))return false;int size=trial.fishSize(trial.selectedFish);trial.releaseBubble(size==1?350:size==2?700:1000);}
 else trial.tap(cell);
 unsigned n=0;while(trial.scene==Scene::Dive&&trial.target>=0&&n<60){trial.tick();++n;}
 if(trial.scene!=Scene::Dive||trial.target>=0||trial.air<trial.reserve()+12)return false;
 if(cell==EXIT&&trial.region==before)return false;
 if(precise&&trial.cargo==oldCargo)return false;
 g=trial;ticks+=n;return true;
}
bool captureNearest(Game&g,unsigned& ticks){
 auto d=distances(g.map,g.pos);
 std::array<int,FishCount> ids{};for(int j=0;j<FishCount;j++)ids[j]=j;
 std::sort(ids.begin(),ids.end(),[&](int a,int b){return d[g.map.fish[a].cell]<d[g.map.fish[b].cell];});
 for(auto i:ids)if(g.present(i)&&move(g,g.map.fish[i].cell,ticks,true))return true;
 return false;
}
void harbor(Game&g,uint64_t& clock){
 g.observeClock(clock);
 if(g.permanent.beacon){
  g.openDrone();
  if(g.permanent.rewardReady)g.claim();
  if(!g.permanent.mission.active&&!g.permanent.rewardReady){
   auto plan=g.planMission(1,0,0,g.permanent.beacon);
   if(g.dispatch(1,0,g.recommendedModuleOmit(plan))){clock+=300;g.observeClock(clock);if(g.settle())g.claim();}
  }
  g.next();
 }
 g.openWorkshop();for(int k:{0,3,2,1})g.upgrade(k);g.next();
 bool maxGear=true;for(auto lv:g.permanent.gear)maxGear&=lv==2;
 if(maxGear&&g.permanent.beacon){g.openDrone();for(unsigned k=0;k<4;k++)g.upgradeModule(k);g.next();}
}
Totals simulatePolicy(uint64_t seed,bool deep){
 Campaign c;c.seed=seed;Game g(c);Totals out;uint64_t clock=1800000000;
 for(unsigned day=0;day<14;day++){
  harbor(g,clock);g.start();unsigned ticks=0;
  if(deep){
   // Try up to one new beacon per dive, picking up fixed story terminals en route.
   uint32_t goal=g.anchor+3;
   while(g.region<goal){
    if(g.recordAvailable())move(g,RecordCell,ticks);
    if(g.facilityAvailable())move(g,g.map.facilityCell,ticks);
    if(!move(g,EXIT,ticks))break;
   }
   if(hasBeacon(g.region)&&g.region>g.anchor)move(g,BeaconCell,ticks);
   if(g.recordAvailable())move(g,RecordCell,ticks);
   if(g.facilityAvailable())move(g,g.map.facilityCell,ticks);
  }
  while(g.cargo<g.capacity()&&captureNearest(g,ticks)){}
  int fish=g.cargo;g.goHome();for(unsigned i=0;g.scene==Scene::Dive&&i<3000;i++){g.tick();++ticks;}
  assert(g.scene==Scene::Result);++out.dives;out.ticks+=ticks;out.lost+=g.outcome==End::Lost;out.storms+=g.outcome==End::Storm;
  if(g.outcome!=End::Lost){out.fish+=fish;out.sales+=g.lastValue;}
  out.beacons=std::max(out.beacons,g.permanent.beacon);
  g.next();auto data=encode(g.permanent,day+1);Campaign restored;uint32_t n=0;assert(decode(data,restored,n)&&n==day+1);
  assert(restored.coins==g.permanent.coins&&restored.speciesSeen==g.permanent.speciesSeen);
  g=Game(restored);clock+=uint64_t(ticks)/5;
 }
 out.parts=g.permanent.parts;out.records=__builtin_popcount(unsigned(g.permanent.records));for(auto x:g.permanent.gear)out.gear+=x;out.drone=g.permanent.droneLevel;out.modules=__builtin_popcount(unsigned(g.permanent.droneModules));
 return out;
}
int main(){
 std::ofstream csv("balance.csv");assert(csv);csv<<"policy,seed,dives,lost,storms,ticks,fish,sales,beacon,records,gear,parts,modules\n";
 for(bool deep:{false,true}){
  Totals total;
  for(unsigned seed=0;seed<24;seed++){
   auto t=simulatePolicy(seed,deep);assert(t.dives==14&&t.lost==0&&t.storms==2&&t.fish>0&&t.sales>0);
   csv<<(deep?"deep":"coastal")<<','<<seed<<','<<t.dives<<','<<t.lost<<','<<t.storms<<','<<t.ticks<<','<<t.fish<<','<<t.sales<<','<<t.beacons<<','<<t.records<<','<<t.gear<<','<<t.parts<<','<<t.modules<<'\n';
   total.dives+=t.dives;total.lost+=t.lost;total.storms+=t.storms;total.ticks+=t.ticks;total.fish+=t.fish;total.sales+=t.sales;total.beacons+=t.beacons;total.records+=t.records;total.gear+=t.gear;total.parts+=t.parts;total.modules+=t.modules;
  }
  if(deep)assert(total.beacons>0&&total.records>0&&total.gear>0);else assert(total.gear>0);
  std::cout<<(deep?"deep":"coastal")<<" dives="<<total.dives<<" lost="<<total.lost<<" storms="<<total.storms<<" fish="<<total.fish<<" sales="<<total.sales<<" ticks="<<total.ticks<<" sum_peak_beacons="<<total.beacons<<" records="<<total.records<<" gear="<<total.gear<<" remaining_parts="<<total.parts<<" modules="<<total.modules<<"\n";
 }
}
