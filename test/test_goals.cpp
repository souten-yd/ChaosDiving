#include "chaos/save_journal.hpp"
#include <cassert>
#include <iostream>
using namespace chaos;
int main(){
 // Find real archive facilities and exercise the collection/commit rules.
 unsigned seen=0;
 for(unsigned seed=0;seed<16;seed++)for(unsigned sector=4;sector<128;sector++){
  Campaign c;c.seed=seed;auto region=generate(c,sector);int id=relicId(region,sector);if(id<0)continue;
  seen|=1u<<id;Game g(c);g.start();g.region=g.anchor=g.farthest=sector-sector%3;g.region=sector;g.map=region;g.pos=region.facilityCell;
  assert(g.collectFacility()&&!g.collectFacility());assert(g.relicHaul==(1u<<id)&&g.permanent.relics==0);
  Game lost=g;lost.finish(true);assert(lost.permanent.relics==0&&lost.newRelics==0);
  g.finish(false);assert(g.permanent.relics==(1u<<id)&&g.newRelics==(1u<<id));
  auto save=encodeJournal(g.permanent,1);Campaign restored;uint32_t n;assert(decodeStored(save.data(),save.size(),restored,n)&&restored.relics==g.permanent.relics);
  // Repeated archive still pays the usual cache reward but not another relic.
  Game repeat(restored);repeat.start();repeat.region=sector;repeat.map=region;repeat.pos=region.facilityCell;assert(repeat.collectFacility()&&repeat.relicHaul==0);
 }
 assert(seen==7);
 // Exercise one real movement, cache arrival, and return from a generated sector.
 Game travel;travel.start();unsigned sector=4;
 for(;sector<128;sector++){auto region=generate(travel.permanent,sector);if(relicId(region,sector)>=0){travel.region=travel.farthest=sector;travel.anchor=sector-sector%3;travel.map=region;break;}}
 assert(sector<128);int id=relicId(travel.map,sector);
 travel.tap(travel.map.facilityCell);for(int i=0;i<60&&travel.target>=0&&travel.scene==Scene::Dive;i++)travel.tick();
 assert(travel.scene==Scene::Dive&&travel.relicHaul==(1u<<id));
 travel.goHome();for(int i=0;i<100&&travel.scene==Scene::Dive;i++)travel.tick();
 assert(travel.outcome==End::Returned&&travel.permanent.relics==(1u<<id));
 Game g;g.openJournal();g.openGoals();assert(!g.claimGoal(0)&&!g.claimGoal(99));
 g.permanent.best=3;assert(g.claimGoal(0)&&!g.claimGoal(0)&&g.permanent.coins==60&&g.permanent.parts==1);
 g.backToBook();assert(g.scene==Scene::Journal&&!g.claimGoal(0));g.openGoals();
 g.permanent.speciesSeen=SpeciesMask;g.permanent.biomesSeen=0xfff;g.permanent.records=7;g.permanent.relics=7;g.permanent.reputation=30;g.permanent.tech=63;g.permanent.research=true;g.permanent.discovered=8;
 for(unsigned i=1;i<GoalCount;i++)assert(g.claimGoal(i)&&!g.claimGoal(i));
 assert(g.permanent.goalsClaimed==GoalMask);
 auto latest=encodeJournal(g.permanent,99);Campaign restored;uint32_t n;assert(decodeStored(latest.data(),latest.size(),restored,n)&&n==99&&restored.goalsClaimed==GoalMask&&restored.relics==7);
 auto before=encodeV12(g.permanent,98);JournalV1 previous{};put(previous,0,JournalMagicV1,4);std::copy(before.begin(),before.end(),previous.begin()+4);put(previous,203,checksum(previous.data(),203),4);
 assert(decodeStored(previous.data(),previous.size(),restored,n)&&n==98&&restored.goalsClaimed==0&&restored.relics==0);
 auto invalid=encodeV13(g.permanent,100);invalid[199]=8;put(invalid,202,checksum(invalid.data(),202),4);assert(!decode(invalid,restored,n));
 Game locked;auto fake=encodeV13(locked.permanent,101);put(fake,200,1,2);put(fake,202,checksum(fake.data(),202),4);assert(!decode(fake,restored,n));
 std::cout<<"relics: all 3 types; goals: all "<<GoalCount<<" claims and migration verified\n";
}
