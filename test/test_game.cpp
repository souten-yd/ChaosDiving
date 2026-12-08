#include "chaos/game.hpp"
#include "chaos/save.hpp"
#include <cassert>
#include <iostream>
using namespace chaos;
int main(){
 for(uint64_t s=0;s<1000;s++){Campaign c;c.seed=s;for(uint32_t i=0;i<100;i++){auto r=generate(c,i),r2=generate(c,i);assert(r.solid==r2.solid&&r.secondary==r2.secondary&&r.facilityCell==r2.facilityCell&&r.facility==r2.facility);if(r.secondary<BiomeCount)assert(r.secondary!=r.biome);if(r.facilityCell>=0)assert(!r.solid[r.facilityCell]);auto d=distances(r,ENTRY);assert(d[EXIT]==W-1);if(hasBeacon(i))assert(d[BeaconCell]>=0);for(int p=0;p<N;p++)if(!r.solid[p])assert(d[p]>=0);for(auto f:r.fish)assert(f.cell>=0&&!r.solid[f.cell]&&f.cell!=r.facilityCell&&(!hasBeacon(i)||f.cell!=BeaconCell));}}
 Game g;for(int i=1;i<=7;i++){assert(g.permanent.day==i);g.start();g.goHome();g.tick();assert(g.scene==Scene::Result);g.next();}assert(g.permanent.epoch==1&&g.permanent.day==1);
 g.start();g.air=1;g.tick();assert(g.outcome==End::Lost&&g.permanent.epoch==2);
 g.next();g.start();g.tap(EXIT);for(int i=0;i<20;i++)g.tick();assert(g.region==1);g.goHome();int reserve=g.reserve();int air=g.air;while(g.scene==Scene::Dive)g.tick();assert(g.outcome==End::Returned&&air>=reserve);assert(g.permanent.best==1);
 g.next();g.start();g.region=100000;g.map=generate(g.permanent,g.region);g.pos=EXIT;g.target=EXIT;g.tick();assert(g.region==100001);assert(g.reserve()>g.air);
 g.next();Game revisit;revisit.start();auto f=revisit.map.fish[0];revisit.tap(f.cell);while(revisit.target>=0)revisit.tick();assert(revisit.cargo==1&&!revisit.present(0));revisit.tap(EXIT);while(revisit.region==0)revisit.tick();revisit.tap(ENTRY);revisit.tick();assert(revisit.region==0&&!revisit.present(0));
 auto rec=encode(g.permanent,5);Campaign c;uint32_t n;assert(decode(rec,c,n)&&n==5&&c.epoch==g.permanent.epoch);rec[12]^=1;assert(!decode(rec,c,n));
 Game b; b.start();for(int region=1;region<=3;region++){b.tap(EXIT);for(int t=0;t<30&&b.region<uint32_t(region);t++)b.tick();assert(b.region==uint32_t(region));}
 b.tap(BeaconCell);while(b.target>=0)b.tick();assert(b.anchor==3);assert(b.permanent.beacon==0);b.goHome();while(b.scene==Scene::Dive)b.tick();assert(b.permanent.beacon==3&&b.permanent.best==3);
 b.next();b.start();assert(b.region==3&&b.anchor==3);b.tap(ENTRY);b.tick();assert(b.region==3&&b.anchor==3);b.tap(EXIT);for(int t=0;t<20;t++)b.tick();assert(b.region==4);int rr=b.reserve();b.air=rr;b.goHome();while(b.scene==Scene::Dive)b.tick();assert(b.outcome==End::Returned);
 b.next();b.start();b.air=1;b.tick();assert(b.outcome==End::Lost&&b.permanent.beacon==0);
 Game economy;economy.start();economy.haul={2,2,2,1};economy.finish(false);assert(economy.permanent.research&&(economy.permanent.discovered&8));assert(economy.permanent.coins>0);assert(economy.permanent.stock[3]==0);
 economy.next();economy.openMenu();assert(economy.chooseExcluded(0));economy.next();economy.openFishing();economy.cast();int kind=economy.fishingKind;auto stock=economy.permanent.stock[kind];auto day=economy.permanent.day;economy.assist=true;for(int i=0;i<240&&economy.fishingTick>=0;i++)economy.fishTick();assert(economy.fishingCaught);assert(economy.permanent.stock[kind]==stock+1);assert(economy.permanent.day==day);economy.fishTick();assert(economy.permanent.stock[kind]==stock+1);
 economy.next();economy.openMenu();auto coins=economy.permanent.coins;assert(economy.market(kind));assert(economy.permanent.coins==coins+price(kind));
 auto record=encode(economy.permanent,9);Campaign loaded;assert(decode(record,loaded,n)&&n==9&&loaded.stock==economy.permanent.stock&&loaded.research&&loaded.excluded==0);
 LegacyRecord legacy{};put(legacy,0,0x31445643,4);put(legacy,4,8,4);put(legacy,8,123,8);put(legacy,20,77,4);legacy[28]=6;put(legacy,29,checksum(legacy.data(),29),4);assert(decode(legacy,loaded,n)&&n==8&&loaded.coins==77&&loaded.day==6&&loaded.beacon==0&&!loaded.research);
 Game d;d.permanent.beacon=3;d.permanent.best=3;d.permanent.epochBest=3;d.permanent.discovered=1;d.permanent.speciesSeen=1;d.permanent.coins=200;d.openDrone();
 assert(!d.dispatch(1,0,3));d.observeClock(1800000000);assert(d.dispatch(1,0,3));auto ms=d.permanent.mission;assert(!d.dispatch(1,0,3));
 d.observeClock(ms.started+150);auto p1=simulate(d.permanent.mission,d.now);d.observeClock(ms.started-100);assert(simulate(d.permanent.mission,d.now).rooms==p1.rooms);
 auto dr=encode(d.permanent,11);Campaign dc;assert(decode(dr,dc,n)&&dc.mission.active&&dc.mission.elapsed==150);
 Game resumed(dc);resumed.openDrone();resumed.observeClock(ms.started+28800);assert(resumed.settle());assert(!resumed.settle());assert(resumed.permanent.rewardReady);auto parts=resumed.permanent.pending.parts;assert(resumed.claim()&&!resumed.claim());assert(resumed.permanent.parts==parts);
 resumed.next();resumed.openWorkshop();assert(resumed.upgrade(0));assert(resumed.permanent.gear[0]==1&&resumed.cost()==2);
 Game storm;storm.permanent.beacon=3;storm.permanent.best=3;storm.permanent.epochBest=3;storm.permanent.day=7;storm.permanent.discovered=1;storm.permanent.speciesSeen=1;storm.openDrone();storm.observeClock(1800000000);assert(storm.dispatch(0,0,2));storm.next();storm.start();storm.observeClock(1800000150);storm.goHome();storm.tick();assert(storm.outcome==End::Storm&&!storm.permanent.mission.active&&storm.permanent.rewardReady&&storm.permanent.beacon==0);auto saved=encode(storm.permanent,12);assert(decode(saved,dc,n)&&dc.rewardReady);
 RecordV2 v2{};put(v2,0,0x32445643,4);v2[28]=1;v2[41]=3;put(v2,44,checksum(v2.data(),44),4);assert(decode(v2,dc,n)&&dc.worldVersion==1);
 for(int k=0;k<4;k++){Game upgrade;upgrade.permanent.parts=4;upgrade.permanent.coins=1000;upgrade.openWorkshop();assert(upgrade.upgrade(k)&&upgrade.upgrade(k)&&!upgrade.upgrade(k));upgrade.next();upgrade.start();assert(upgrade.air==upgrade.airMax());}
 std::array<bool,BiomeCount> seen{};Campaign world;for(uint32_t i=0;i<1000;i++)seen[generate(world,i).biome]=true;for(bool v:seen)assert(v);
 // Test exact reserve return from every reachable cell of a generated region.
 for(uint32_t i=0;i<60;i++){Game h;h.start();h.region=i;h.map=generate(h.permanent,i);h.anchor=i;h.farthest=i;
  for(int p=0;p<N;p++)if(!h.map.solid[p]&&p!=ENTRY){Game k=h;k.pos=p;k.air=k.reserve();k.goHome();for(int n=0;n<40&&k.scene==Scene::Dive;n++)k.tick();assert(k.outcome==End::Returned);}
 }
 Game book;book.start();book.visited=0x0fff;book.haul={3,3,3,0};book.finish(false);assert(book.permanent.biomesSeen==0x0fff&&book.permanent.reputation==1);
 book.next();book.permanent.day=7;book.start();book.finish(false);assert(book.permanent.biomesSeen==0x0fff&&book.permanent.epochBest==0);
 auto bookRecord=encode(book.permanent,77);assert(decode(bookRecord,dc,n)&&dc.biomesSeen==0x0fff&&n==77);bookRecord[106]^=1;assert(!decode(bookRecord,dc,n));
 auto legacy3=encodeV3(book.permanent,76);assert(decode(legacy3,dc,n)&&dc.biomesSeen==0&&n==76);
 Game risky;risky.start();auto f0=risky.map.fish[0];risky.pos=f0.cell;risky.air=1+risky.captureCost(f0.kind);risky.tap(f0.cell);risky.tick();assert(risky.cargo==0&&risky.riskyFish==f0.cell);risky.goHome();assert(risky.riskyFish==-1);
 // Gesture locks a stable ID; undersized or cancelled bubbles never consume capture air.
 Game gestures;gestures.start();int fish=0;int q=gestures.map.fish[fish].cell;gestures.map.fish[fish].kind=2;
 assert(gestures.beginBubble(q));for(int i=0;i<25;i++)gestures.swim();assert(gestures.map.fish[fish].cell==q);
 int beforeAir=gestures.air;assert(!gestures.releaseBubble(300));assert(gestures.air==beforeAir&&gestures.smallBubble&&gestures.cargo==0);
 assert(gestures.beginBubble(q));gestures.cancelBubble();assert(!gestures.releaseBubble(1000)&&gestures.air==beforeAir);
 assert(gestures.beginBubble(q));assert(gestures.releaseBubble(700));assert(gestures.targetFish==fish);
 for(int i=0;i<40&&gestures.target>=0;i++)gestures.tick();assert(gestures.cargo==1&&!gestures.present(fish));
 Game swimmers;swimmers.start();auto twin=swimmers;auto initial=swimmers.map.fish;bool any=false;
 for(int i=0;i<200;i++){swimmers.swim();twin.swim();for(int j=0;j<FishCount;j++){int p=swimmers.map.fish[j].cell;assert(p==twin.map.fish[j].cell&&p%W>0&&p%W<W-1&&!swimmers.map.solid[p]&&p!=swimmers.pos);for(int k=j+1;k<FishCount;k++)assert(p!=swimmers.map.fish[k].cell);any|=p!=initial[j].cell;}}
 assert(any);
 Game empty;empty.start();int move=4*W+1;for(auto& f:empty.map.fish)if(f.cell==move)f.cell=4*W+2;
 empty.tap(move);assert(empty.targetFish==-1);empty.tick();assert(empty.cargo==0);
 // Stable catalogue IDs and habitats. Catch quality persists only on safe return.
 uint64_t all=0;for(uint32_t i=0;i<2000;i++){Campaign c;auto r=generate(c,i);for(auto f:r.fish){assert(f.speciesId<SpeciesCount&&f.kind==species[f.speciesId].kind);all|=speciesBit(f.speciesId);}}assert(all==DiveSpeciesMask);
 Game quality;quality.start();quality.haul={2,0,0,0};quality.premiumHaul={1,0,0,0};quality.speciesHaul=1u<<4;quality.finish(false);
 assert(quality.permanent.speciesSeen&(1u<<4));assert(!(quality.permanent.speciesSeen&1));assert(quality.requestDone&&quality.permanent.request==1);
 quality.next();quality.openMenu();assert(quality.chooseSignature(1));assert(!quality.chooseExcluded(1));quality.permanent.research=true;quality.permanent.discovered|=8;quality.permanent.speciesSeen|=8;assert(quality.chooseExcluded(1));assert(quality.permanent.signature!=quality.permanent.excluded);
 quality.deposit(2,true);auto qcoins=quality.permanent.coins;assert(quality.market(2));assert(quality.permanent.coins==qcoins+price(2)+price(2)/2);
 quality.deposit(0,true);auto qrec=encode(quality.permanent,99);assert(decode(qrec,dc,n)&&dc.premium==quality.permanent.premium&&dc.speciesSeen==quality.permanent.speciesSeen&&dc.signature==quality.permanent.signature);
 auto old4=encodeV4(quality.permanent,98);assert(decode(old4,dc,n)&&dc.speciesSeen==dc.discovered&&dc.premium[0]==0);
 qrec[121]^=1;assert(!decode(qrec,dc,n));
 // Terminal acquisition is transactional and cannot duplicate rewards across storms.
 Game lore;lore.start();lore.region=2;lore.farthest=2;lore.map=generate(lore.permanent,2);lore.pos=RecordCell;
 assert(lore.recordAvailable());assert(lore.fishAt(RecordCell)<0);lore.tap(RecordCell);lore.tick();assert(lore.recordHaul==1&&!lore.recordAvailable()&&lore.permanent.records==0);
 lore.finish(true);assert(lore.permanent.records==0&&lore.permanent.parts==0);
 lore.next();lore.start();lore.region=2;lore.farthest=2;lore.map=generate(lore.permanent,2);lore.pos=RecordCell;lore.tap(RecordCell);lore.tick();lore.finish(false);
 assert(lore.permanent.records==1&&lore.permanent.parts==2&&lore.newRecords==1);
 Region chart;assert(lore.chartRegion(2,chart)&&chart.solid==generate(lore.permanent,2).solid);assert(!lore.chartRegion(3,chart));
 lore.next();lore.permanent.day=7;lore.start();lore.region=2;lore.map=generate(lore.permanent,2);lore.pos=RecordCell;assert(!lore.recordAvailable());lore.tap(RecordCell);lore.tick();lore.finish(false);
 assert(lore.permanent.records==1&&lore.permanent.parts==2&&lore.permanent.epochBest==0&&!lore.chartRegion(2,chart));
 auto lr=encode(lore.permanent,100);assert(decode(lr,dc,n)&&dc.records==1&&n==100);lr[135]^=1;assert(!decode(lr,dc,n));
 auto v5=encodeV5(lore.permanent,99);assert(decode(v5,dc,n)&&dc.records==0&&dc.parts==2);
 // New generator activates only at an epoch boundary; old maps retain their layout.
 Campaign legacyWorld;legacyWorld.worldVersion=2;auto oldWorld=encode(legacyWorld,110);assert(decode(oldWorld,dc,n)&&dc.worldVersion==2);
 for(uint32_t i=0;i<100;i++){auto r=generate(legacyWorld,i);assert(r.secondary==255&&r.facility==Facility::None);}
 Game migration(legacyWorld);migration.start();migration.finish(true);assert(migration.permanent.worldVersion==4);
 auto currentWorld=encode(migration.permanent,111);assert(decode(currentWorld,dc,n)&&dc.worldVersion==4);
 bool compound=false,archive=false,salvage=false;uint32_t salvageRegion=0;
 for(uint32_t i=4;i<500;i++){auto r=generate(legacyWorld,i);auto fresh=generate(Campaign{},i);if(fresh.secondary<BiomeCount){compound=true;assert(localBiome(fresh,0)==fresh.biome&&localBiome(fresh,W-1)==fresh.secondary);}
  if(fresh.facility==Facility::Archive)archive=true;if(fresh.facility==Facility::Salvage){salvage=true;salvageRegion=i;}
  auto d=distances(fresh,ENTRY);if(fresh.facilityCell>=0)assert(d[fresh.facilityCell]>=0);
 }
 assert(compound&&archive&&salvage);
 Game cache;cache.start();cache.region=cache.farthest=salvageRegion;cache.map=generate(cache.permanent,salvageRegion);cache.pos=cache.map.facilityCell;
 assert(cache.facilityAvailable()&&cache.fishAt(cache.pos)<0);cache.tap(cache.pos);cache.tick();assert(cache.facilityParts==2&&!cache.facilityAvailable());assert(!cache.collectFacility());cache.map=generate(cache.permanent,salvageRegion);assert(!cache.facilityAvailable());
 cache.finish(false);assert(cache.permanent.parts==2);cache.next();cache.start();cache.region=salvageRegion;cache.map=generate(cache.permanent,salvageRegion);cache.pos=cache.map.facilityCell;assert(cache.collectFacility());cache.finish(true);assert(cache.permanent.parts==2);
 // Technology unlocks are guarded, atomic with the existing save, and survive reset.
 Game lab;lab.permanent.coins=2000;lab.permanent.parts=40;lab.openWorkshop();lab.openLab();
 assert(!lab.unlockTech(BubbleLens));lab.permanent.records=1;
 assert(!lab.unlockTech(PressureMesh));assert(lab.unlockTech(BubbleLens));assert(!lab.unlockTech(BubbleLens));
 assert(lab.permanent.coins==1920&&lab.permanent.parts==38&&lab.captureCost(0)==10);
 assert(lab.unlockTech(MenuLens));assert(!lab.unlockTech(SalvageScan));
 lab.permanent.records=7;assert(!lab.unlockTech(PressureMesh));lab.permanent.research=true;
 assert(lab.unlockTech(PressureMesh)&&lab.unlockTech(RequestLink)&&lab.unlockTech(SalvageScan)&&lab.unlockTech(ArchiveDecode));
 assert(lab.requestReward()==20&&lab.permanent.tech==63);
 auto techRecord=encode(lab.permanent,112);assert(decode(techRecord,dc,n)&&dc.tech==63&&n==112);
 auto old6=encodeV6(lab.permanent,113);assert(decode(old6,dc,n)&&dc.tech==0&&dc.records==7);
 techRecord[140]=128;put(techRecord,141,checksum(techRecord.data(),141),4);assert(!decode(techRecord,dc,n));
 lab.next();lab.start();lab.region=lab.anchor=salvageRegion;lab.map=generate(lab.permanent,salvageRegion);lab.pos=lab.map.facilityCell;
 assert(lab.collectFacility()&&lab.facilityParts==3);
 lab.finish(true);assert(lab.permanent.tech==63);
 // Hazard research must match the actual return model on all reachable cells.
 for(uint32_t i=0;i<30;i++){Game h(lab.permanent);h.start();h.region=h.anchor=i;h.map=generate(h.permanent,i);
  for(int p=0;p<N;p++)if(!h.map.solid[p]&&p!=ENTRY){Game k=h;k.pos=p;k.air=k.reserve();k.goHome();for(int q=0;q<40&&k.scene==Scene::Dive;q++)k.tick();assert(k.outcome==End::Returned);}
 }
 Game poor;poor.permanent.records=7;poor.openWorkshop();poor.openLab();assert(!poor.unlockTech(BubbleLens)&&poor.permanent.tech==0);
 Game pricing;pricing.permanent.tech=1u<<MenuLens;pricing.deposit(0);assert(pricing.takePrice(0,true)==13);
 // Expanded IDs use 64-bit discovery; old worlds keep their exact original species distribution.
 Campaign legacySpecies;legacySpecies.worldVersion=3;
 for(uint32_t i=0;i<500;i++){auto r=generate(legacySpecies,i);for(auto f:r.fish)assert(f.speciesId<LegacySpeciesCount);}
 Game expanded;expanded.start();expanded.speciesHaul=speciesBit(47)|speciesBit(32)|speciesBit(0);expanded.haul={1,0,0,2};expanded.finish(false);
 assert(expanded.permanent.speciesSeen==(speciesBit(47)|speciesBit(32)|speciesBit(0)));
 auto expandedSave=encode(expanded.permanent,120);assert(decode(expandedSave,dc,n)&&dc.speciesSeen==expanded.permanent.speciesSeen);
 auto old7=encodeV7(expanded.permanent,119);assert(decode(old7,dc,n)&&dc.speciesSeen==1);
 expandedSave[151]=128;put(expandedSave,153,checksum(expandedSave.data(),153),4);assert(!decode(expandedSave,dc,n));
 expanded.next();expanded.start();expanded.speciesHaul=speciesBit(46);expanded.finish(true);assert(!(expanded.permanent.speciesSeen&speciesBit(46))&&(expanded.permanent.speciesSeen&speciesBit(47)));
 // Specialty fish are separate stock, share the family quota and never sell twice.
 Game sushi;sushi.start();sushi.specialtyHaul={2,1};sushi.specialtyHigh={1,0};sushi.speciesHaul=speciesBit(4)|speciesBit(5);
 sushi.finish(false);assert(sushi.specialtySold[0]>0&&sushi.permanent.stock[0]==0&&sushi.permanent.stock[2]==0);
 assert(sushi.permanent.specialtyStock[0]+sushi.specialtySold[0]==2);
 assert(sushi.permanent.specialtyStock[1]+sushi.specialtySold[1]==1);
 assert(sushi.sold[0]==sushi.specialtySold[0]&&sushi.sold[2]==sushi.specialtySold[1]);
 assert(sushi.requestDone);
 sushi.next();sushi.openMenu();assert(sushi.toggleSpecialty(0)&&!sushi.specialtyOn(0));
 sushi.depositSpecialty(0,true);auto saleCoins=sushi.permanent.coins;assert(sushi.marketSpecialty(0));assert(sushi.permanent.coins==saleCoins+42);
 sushi.depositSpecialty(1,true);auto specialtyRecord=encode(sushi.permanent,121);assert(decode(specialtyRecord,dc,n)&&dc.specialtyStock==sushi.permanent.specialtyStock&&dc.specialtyPremium==sushi.permanent.specialtyPremium&&dc.specialtyEnabled==2);
 auto old8=encodeV8(sushi.permanent,120);assert(decode(old8,dc,n)&&dc.specialtyStock[0]==0&&dc.specialtyStock[1]==0&&dc.specialtyEnabled==3&&dc.stock==sushi.permanent.stock);
 put(specialtyRecord,161,1000,2);put(specialtyRecord,166,checksum(specialtyRecord.data(),166),4);assert(!decode(specialtyRecord,dc,n));
 Game disabled;disabled.permanent.specialtyEnabled=0;disabled.start();disabled.specialtyHaul={1,1};disabled.finish(false);assert(disabled.permanent.specialtyStock[0]==1&&disabled.permanent.specialtyStock[1]==1&&disabled.specialtySold[0]==0);
 disabled.next();disabled.start();disabled.specialtyHaul={1,1};disabled.finish(true);assert(disabled.permanent.specialtyStock[0]==1&&disabled.permanent.specialtyStock[1]==1);
 // The tide is stable for an entire game day and doesn't change terrain.
 Campaign sea;sea.day=1;auto calm=generate(sea,8);assert(tide(sea)==Tide::Clear);sea.day=2;assert(tide(sea)==Tide::Haze);sea.day=3;assert(tide(sea)==Tide::Current);assert(generate(sea,8).solid==calm.solid);
 for(uint32_t i=0;i<20;i++){Game h(sea);h.start();h.region=i;h.anchor=i;h.map=generate(h.permanent,i);
  for(int p=0;p<N;p++)if(!h.map.solid[p]&&p!=ENTRY){Game k=h;k.pos=p;k.air=k.reserve();k.goHome();for(int q=0;q<40&&k.scene==Scene::Dive;q++)k.tick();assert(k.outcome==End::Returned);}
 }
 Game angler;angler.openFishing();assert(!angler.selectSite(1));assert(angler.fishingRemaining()==3);angler.assist=true;
 for(int i=0;i<3;i++){angler.cast();assert(angler.fishingTick>=0);for(int j=0;j<240&&angler.fishingTick>=0;j++)angler.fishTick();assert(angler.fishingCaught);}
 assert(angler.permanent.fished==7&&angler.fishingRemaining()==0);angler.cast();assert(angler.fishingTick<0);
 auto fishedSave=encode(angler.permanent,132);assert(decode(fishedSave,dc,n)&&dc.fished==7);
 Game resumedAngler(dc);resumedAngler.openFishing();assert(resumedAngler.fishingRemaining()==0);
 resumedAngler.next();resumedAngler.permanent.beacon=resumedAngler.permanent.best=resumedAngler.permanent.epochBest=3;
 resumedAngler.openFishing();assert(resumedAngler.selectSite(1)&&resumedAngler.fishingRemaining()==3);
 resumedAngler.permanent.day=3;resumedAngler.assist=true;resumedAngler.cast();int id=resumedAngler.fishingSpecies;assert(id>=16&&species[id].kind!=3);
 for(int j=0;j<240&&resumedAngler.fishingTick>=0;j++)resumedAngler.fishTick();
 assert(resumedAngler.fishingCaught&&(resumedAngler.permanent.speciesSeen&speciesBit(id))&&resumedAngler.permanent.fished==15);
 resumedAngler.next();resumedAngler.start();resumedAngler.goHome();resumedAngler.tick();assert(resumedAngler.permanent.fished==0);
 auto v9=encodeV9(angler.permanent,131);assert(decode(v9,dc,n)&&dc.fished==0);
 fishedSave[170]=64;put(fishedSave,171,checksum(fishedSave.data(),171),4);assert(!decode(fishedSave,dc,n));
 // New expedition snapshots, destination constraints, upgrades and manual-dive pause.
 Game uki;uki.permanent.beacon=uki.permanent.best=uki.permanent.epochBest=9;uki.permanent.coins=400;uki.permanent.parts=12;uki.permanent.speciesSeen=7;uki.openDrone();uki.observeClock(1800000000);
 assert(!uki.dispatch(1,0,0,4)&&!uki.dispatch(1,0,0,12));
 assert(uki.upgradeDrone()&&uki.upgradeDrone()&&!uki.upgradeDrone());
 assert(uki.permanent.coins==100&&uki.permanent.parts==3);
 auto preview=uki.planMission(0,0,0,3);assert(uki.dispatch(0,0,recommendedOmit(preview),3));
 auto snap=uki.permanent.mission;assert(snap.region==3&&snap.level==2&&snap.rules==2&&!uki.upgradeDrone());
 uki.observeClock(1800000100);assert(uki.permanent.mission.elapsed==100);
 uki.next();uki.start();assert(uki.permanent.mission.paused);uki.observeClock(1800000400);assert(uki.permanent.mission.elapsed==100);
 auto paused=encode(uki.permanent,140);assert(decode(paused,dc,n)&&dc.mission.paused&&dc.mission.level==2);
 Game rebooted(dc);rebooted.observeClock(1800000900);assert(rebooted.permanent.mission.elapsed==100);
 resumeMission(rebooted.permanent.mission,rebooted.now);rebooted.observeClock(1800000950);assert(rebooted.permanent.mission.elapsed==150);
 rebooted.observeClock(1800000900);assert(rebooted.permanent.mission.elapsed==150);
 rebooted.observeClock(1800000960);assert(rebooted.permanent.mission.elapsed==160);
 rebooted.observeClock(1800002000);assert(rebooted.settle());rebooted.openDrone();assert(rebooted.claim()&&!rebooted.claim());
 auto legacyMission=encodeV10(uki.permanent,139);assert(decode(legacyMission,dc,n)&&dc.droneLevel==0&&dc.mission.rules==0&&!dc.mission.paused);
 paused[175]=3;put(paused,188,checksum(paused.data(),188),4);assert(!decode(paused,dc,n));
 for(unsigned duration=0;duration<3;duration++)for(unsigned biome=0;biome<12;biome++){
  Mission plan=snap;plan.duration=duration;plan.biome=biome;plan.excluded=recommendedOmit(plan);plan.elapsed=durations[duration];plan.clockAnchor=0;
  auto out=simulate(plan,0);int sum=out.fish[0]+out.fish[1]+out.fish[2];assert(sum<=(duration==0?4:duration==1?12:24)&&out.rooms<=8);
  Mission basic=plan;basic.level=0;assert(out.rooms>=simulate(basic,0).rooms);
 }
 // Coastal reward is tied to a real haul and a safe return; no empty-dive or death farming.
 Game coast;coast.start();coast.cargo=3;coast.haul[0]=3;coast.finish(false);assert(coast.coastalParts==1&&coast.permanent.parts==1);
 coast.finish(false);assert(coast.permanent.parts==1);
 coast.next();coast.start();coast.finish(false);assert(coast.coastalParts==0&&coast.permanent.parts==1);
 coast.next();coast.start();coast.cargo=3;coast.finish(true);assert(coast.coastalParts==0&&coast.permanent.parts==1);
 coast.next();coast.start();coast.cargo=3;coast.farthest=3;coast.finish(false);assert(coast.coastalParts==0&&coast.permanent.parts==1);
 assert(Game::upgradeCost(1)==180&&Game::upgradeParts(1)==3);
 Game mod;mod.permanent.beacon=mod.permanent.best=mod.permanent.epochBest=3;mod.permanent.coins=1000;mod.permanent.parts=32;mod.openDrone();mod.observeClock(1800000000);
 assert(mod.upgradeModule(0)&&!mod.upgradeModule(0)&&mod.upgradeModule(3)&&!mod.upgradeModule(4));
 assert(mod.permanent.droneModules==9&&mod.permanent.coins==640&&mod.permanent.parts==16);
 assert(mod.dispatch(1,0,0,3)&&mod.permanent.mission.backup&&!mod.upgradeModule(1));
 auto upgraded=encode(mod.permanent,151);assert(decode(upgraded,dc,n)&&dc.droneModules==9&&dc.mission.backup&&dc.mission.rules==2);
 auto legacy11=encodeV11(mod.permanent,150);assert(decode(legacy11,dc,n)&&dc.droneModules==0&&!dc.mission.backup&&dc.mission.rules==1);
 upgraded[194]=2;put(upgraded,195,checksum(upgraded.data(),195),4);assert(!decode(upgraded,dc,n));
 bool improved=false;
 for(unsigned seed=0;seed<100;seed++)for(unsigned duration=0;duration<3;duration++){
  Mission plan=mod.permanent.mission;plan.seed=seed;plan.duration=duration;plan.elapsed=durations[duration];plan.clockAnchor=0;
  auto with=simulate(plan,0);plan.backup=false;auto without=simulate(plan,0);
  assert(with.rooms>=without.rooms&&with.parts>=without.parts&&with.parts<=(duration==0?3:duration==1?7:16));
  improved|=with.rooms>without.rooms;
  plan.rules=1;auto legacyReward=simulate(plan,0);unsigned expectedLegacy=0;for(unsigned room=0;room<legacyReward.rooms;room++)expectedLegacy+=1+((random64(plan.seed^random64(room+1))>>12)%2);assert(legacyReward.parts==expectedLegacy);
 }
 assert(improved);
 // Manual bite timing, automatic assist, exclusive species, and durable one-time catches.
 Game fishing;fishing.openFishing();fishing.cast();assert(fishing.fishingPhase==FishingPhase::Waiting);
 auto before=fishing.permanent.fished;assert(!fishing.hookFish()&&fishing.fishingTick<0&&fishing.permanent.fished==before);
 fishing.cast();while(fishing.fishingPhase==FishingPhase::Waiting)fishing.fishTick();assert(fishing.fishingPhase==FishingPhase::Bite);
 for(int j=0;j<14;j++)fishing.fishTick();assert(fishing.fishingPhase==FishingPhase::Idle&&fishing.permanent.fished==before);
 fishing.cast();while(fishing.fishingPhase==FishingPhase::Waiting)fishing.fishTick();assert(fishing.hookFish()&&fishing.fishingPhase==FishingPhase::Reeling&&!fishing.hookFish());
 for(int j=0;j<180&&fishing.fishingTick>=0;j++)fishing.fishTick(fishing.tension<55);
 assert(fishing.fishingCaught&&fishing.permanent.fished==1);
 fishing.next();fishing.permanent.beacon=fishing.permanent.best=fishing.permanent.epochBest=3;fishing.openFishing();
 for(int site=0;site<2;site++){
  assert(fishing.selectSite(site));int exclusive=-1;
  for(int j=0;j<3;j++)if(fishing.shadowSpecies(site,j)==(site?BuoyExclusive:PierExclusive))exclusive=j;
  assert(exclusive>=0);
  if(fishing.fishingAvailable(site,exclusive)){assert(fishing.selectShadow(exclusive));fishing.assist=true;fishing.cast();for(int j=0;j<240&&fishing.fishingTick>=0;j++)fishing.fishTick();assert(fishing.fishingCaught);}
  assert(fishing.permanent.speciesSeen&speciesBit(site?BuoyExclusive:PierExclusive));assert(!fishing.fishingAvailable(site,exclusive));
 }
 auto exclusiveSave=encode(fishing.permanent,155);assert(decode(exclusiveSave,dc,n)&&dc.speciesSeen==fishing.permanent.speciesSeen&&dc.fished==fishing.permanent.fished);
 for(unsigned seed=0;seed<64;seed++){Campaign c;c.seed=seed;Game a(c);a.permanent.beacon=3;for(int site=0;site<2;site++){unsigned exclusive=0;for(int j=0;j<3;j++)exclusive+=a.shadowSpecies(site,j)==(site?BuoyExclusive:PierExclusive);assert(exclusive==1);}}
 // Distinct behavior preferences and safety across the twelve local habitats.
 Region arena;int p=4*W+8;
 assert(swimPreference(arena,SwimStyle::Cruise,p,p+1,ENTRY,-1,0,Tide::Clear)>swimPreference(arena,SwimStyle::Cruise,p,p+W,ENTRY,-1,0,Tide::Clear));
 assert(swimPreference(arena,SwimStyle::Skittish,p,p+1,p-1,-1,0,Tide::Clear)>swimPreference(arena,SwimStyle::Skittish,p,p-1,p-1,-1,0,Tide::Clear));
 assert(swimPreference(arena,SwimStyle::School,p,p+1,ENTRY,p+3,0,Tide::Clear)>swimPreference(arena,SwimStyle::School,p,p-1,ENTRY,p+3,0,Tide::Clear));
 arena.solid[p+W*2]=1;assert(swimPreference(arena,SwimStyle::Crawl,p,p+W,ENTRY,-1,0,Tide::Clear)>swimPreference(arena,SwimStyle::Crawl,p,p-W,ENTRY,-1,0,Tide::Clear));
 assert(swimPeriod(4,2,Tide::Clear)<swimPeriod(4,9,Tide::Clear));assert(swimPeriod(3,9,Tide::Current)<swimPeriod(3,9,Tide::Clear));
 unsigned styles=0;for(int id=0;id<DiveSpeciesCount;id++)styles|=1u<<unsigned(swimStyle(id));assert(styles==63);
 unsigned checks=0;for(unsigned seed=0;seed<12;seed++)for(unsigned sector=0;sector<48;sector++){
  Campaign c;c.seed=seed;c.day=3;Game a(c);a.start();a.region=sector;a.map=generate(c,sector);auto twin=a;
  int locked=a.map.fish[0].cell;assert(a.beginBubble(locked)&&twin.beginBubble(locked));
  for(int n=0;n<60;n++){a.swim();twin.swim();assert(a.map.fish[0].cell==locked);
   for(int i=0;i<FishCount;i++){int q=a.map.fish[i].cell;assert(q==twin.map.fish[i].cell&&q>=0&&q<N&&!a.map.solid[q]&&q%W>0&&q%W<W-1&&q!=a.pos&&q!=a.map.facilityCell&&(!hasBeacon(sector)||q!=BeaconCell)&&(recordId(sector)<0||q!=RecordCell));
    for(int j=i+1;j<FishCount;j++)assert(q!=a.map.fish[j].cell);
   }++checks;
  }
 }
 std::cout<<"ecology: "<<checks<<" deterministic swim steps across 576 regions\n";
 // Fixed tank and finite beacon refills, independent of upgrades.
 Game oxygen;oxygen.permanent.gear[3]=2;oxygen.start();assert(oxygen.air==AirMax&&oxygen.airMax()==AirMax);
 oxygen.region=oxygen.anchor=3;oxygen.map=generate(oxygen.permanent,3);oxygen.pos=BeaconCell;oxygen.air=100;
 assert(oxygen.refillAir()&&oxygen.air==100+Game::AirRefill&&!oxygen.refillAir());
 oxygen.region=oxygen.anchor=6;oxygen.map=generate(oxygen.permanent,6);assert(oxygen.refillAir()&&oxygen.airUsed==2);
 oxygen.region=oxygen.anchor=9;oxygen.map=generate(oxygen.permanent,9);assert(!oxygen.refillAir());
 assert((AirMax+Game::AirRefillLimit*Game::AirRefill)*200<=240000);
 oxygen.goHome();assert(!oxygen.refillAir());
 Game forecast;forecast.permanent.stock={6,3,4,0};forecast.permanent.specialtyStock={2,1};auto beforeForecast=encode(forecast.permanent,1);
 auto prediction=forecast.forecast();assert(encode(forecast.permanent,1)==beforeForecast);forecast.sellHaul();assert(forecast.sold==prediction.sold&&forecast.specialtySold==prediction.specialty&&forecast.lastValue==prediction.coins);
 Game survey;survey.start();auto scan=survey.scan(survey.map);assert(scan.unknown>0&&scan.unknown<=FishCount&&scan.rare==survey.map.fish[FishCount-1].speciesId&&!scan.rareKnown);
 survey.speciesHaul=speciesBit(scan.rare);survey.finish(false);assert(survey.newSpecies==speciesBit(scan.rare));survey.next();survey.start();survey.speciesHaul=speciesBit(scan.rare);survey.finish(false);assert(survey.newSpecies==0);
 // Stream 1000 consecutive regions without keeping a world-sized cache; reverse order agrees.
 Campaign stream;std::array<uint64_t,1000> hashes{};
 auto hashRegion=[](const Region&r){uint64_t h=0;for(auto x:r.solid)h=mix(h^x);for(auto f:r.fish)h=mix(h^uint64_t(f.cell*64+f.speciesId));return mix(h^r.biome^uint64_t(r.secondary)<<8);};
 for(unsigned i=0;i<hashes.size();i++){auto r=generate(stream,i);assert(distances(r,ENTRY)[EXIT]==W-1);hashes[i]=hashRegion(r);}
 for(unsigned i=hashes.size();i-->0;)assert(hashes[i]==hashRegion(generate(stream,i)));
 std::cout<<"1000 streamed regions and fixed oxygen/forecast checks passed\n";
 std::cout<<"100000 regions and lifecycle checks passed\n";
}
