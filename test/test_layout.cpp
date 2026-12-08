#include "chaos/layout.hpp"
#include "chaos/perf.hpp"
#include "chaos/art.hpp"
#include <cassert>
using namespace chaos;
int main(){
 constexpr MenuLayout core{false},round{true};
 for(int y=-40;y<280;y++){
  assert(core.mapY(y)==y&&core.unmapY(y)==y);
  for(int p=round.mapY(y);p<round.mapY(y+1);p++)assert(round.unmapY(p)==y);
 }
 // all button corners inside the safe disk, and touch coordinates round trip
 for(auto b:roundHarbor){
  assert(b.box.h>=42);
  for(int x:{b.box.x,b.box.x+b.box.w-1})for(int y:{b.box.y,b.box.y+b.box.h-1}){
   assert(safeCircle(x,round.mapY(y)));
   assert(harborHit(x,round.unmapY(round.mapY(y)))==b.action);
  }
 }
 assert(harborHit(160,110)==HarborAction::None);
 for(int x:{0,319})for(int y:{0,239})assert(safeCircle(x,round.mapY(y)));
 Timing t;assert(!t.count&&!t.p95());for(int i=0;i<95;i++)t.add(900);for(int i=0;i<5;i++)t.add(100000);
 assert(t.count==100&&t.p95()==1000&&t.maximum==100000&&t.mean()==5855);
 t.add(2000000);assert(t.maximum==2000000);Timing slow;slow.add(2000000);assert(slow.p95()==2000000);
 Performance p;p.stats[TileDraw].add(50);p.tiles++;p.clear();assert(!p.tiles&&!p.stats[TileDraw].count);
}
