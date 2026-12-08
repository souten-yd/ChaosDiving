#include "chaos/art.hpp"
#include "chaos/scene_art.hpp"
#include <cassert>
#include <fstream>
using namespace chaos;
int main(){
 Game g;g.start();
 for(int p=0;p<N;p++){auto c=camera(p,roundView);assert(screenCell(c,-32,24,roundView)==c.y*W+c.x);assert(screenCell(c,351,215,roundView)==(c.y+5)*W+c.x+11);assert(screenCell(c,352,215,roundView)==-1);}
 assert(drawTile(g,g.pos,kArt,0,false)!=drawTile(g,g.pos,kArt,1,false));
 auto writeBanner=[](const char* path,const Banner& b){std::ofstream f(path,std::ios::binary);f<<"P6\n160 52\n255\n";for(auto i:b.data){assert(i<=C_BK);auto col=artColor(kArt,i);unsigned char rgb[]={static_cast<unsigned char>(((col>>11)&31)*255/31),static_cast<unsigned char>(((col>>5)&63)*255/63),static_cast<unsigned char>((col&31)*255/31)};f.write(reinterpret_cast<char*>(rgb),3);}};
 assert(resultPhase(End::Returned,0)==ResultPhase::Sales&&resultPhase(End::Returned,1600)==ResultPhase::Summary);
 assert(resultPhase(End::Storm,1599)==ResultPhase::Sales&&resultPhase(End::Storm,1600)==ResultPhase::Storm&&resultPhase(End::Storm,3200)==ResultPhase::Summary);
 assert(resultPhase(End::Lost,1199)==ResultPhase::Rescue&&resultPhase(End::Lost,1200)==ResultPhase::Storm&&resultPhase(End::Lost,2400)==ResultPhase::Summary);
 assert(resultPhase(End::Storm,1,true)==ResultPhase::Summary);
 assert(resultPhase(End::Returned,1600,false,true)==ResultPhase::Discovery&&resultPhase(End::Returned,3000,false,true)==ResultPhase::Summary);
 assert(resultPhase(End::Storm,2999,false,true)==ResultPhase::Discovery&&resultPhase(End::Storm,3000,false,true)==ResultPhase::Storm&&resultPhase(End::Storm,4600,false,true)==ResultPhase::Summary);
 assert(resultPhase(End::Lost,1600,false,true)==ResultPhase::Storm);
 Banner discovery;discoveryBanner(discovery,speciesBit(4),0,0,2);writeBanner("biome-discovery-fish.ppm",discovery);auto fishDiscovery=discovery.data;discoveryBanner(discovery,0,1,0,2);assert(discovery.data!=fishDiscovery);writeBanner("biome-discovery-relic.ppm",discovery);assert(harbor(0,false).data!=harbor(30,false).data);
 std::array<uint8_t,4> sold={3,2,2,2};
 assert(salesBanner(sold,30,0).data!=salesBanner(sold,30,8).data);
 assert(stormBanner(30,0).data!=stormBanner(30,3).data);
 assert(rescueBanner(0).data!=rescueBanner(7).data);
 for(unsigned f=0;f<16;f++){for(auto p:salesBanner(sold,30,f).data)assert(p<=C_BK);for(auto p:stormBanner(30,f).data)assert(p<=C_BK);for(auto p:rescueBanner(f).data)assert(p<=C_BK);}
 writeBanner("biome-sales.ppm",salesBanner(sold,30,8));writeBanner("biome-storm-active.ppm",stormBanner(30,4));writeBanner("biome-rescue.ppm",rescueBanner(4));
 Banner buoy;fishingBanner(buoy,40,2,kArt,true,44);writeBanner("biome-buoy.ppm",buoy);
 Game tideArt; tideArt.start();int testCell=5*W+1;while(tideArt.map.solid[testCell]&&testCell<6*W-1)++testCell;
 auto normal=drawTile(tideArt,testCell);tideArt.permanent.day=2;assert(normal!=drawTile(tideArt,testCell));tideArt.permanent.day=3;assert(normal!=drawTile(tideArt,testCell));
 Banner specials;std::array<uint8_t,SpecialtyCount> special={2,2};salesBanner(specials,sold,30,8,kArt,special);
 assert(specials.data!=salesBanner(sold,30,8).data);writeBanner("biome-special-sushi.ppm",specials);
 // Contact sheet of exact packed sprites, not mockups.
 std::ofstream sheet("biome-species-sheet.ppm",std::ios::binary);sheet<<"P6\n192 80\n255\n";
 for(int row=0;row<5;row++)for(int y=0;y<16;y++)for(int col=0;col<12;col++)for(int x=0;x<16;x++){
  auto p=row*12+col<SpeciesCount?kArt[speciesSprite(row*12+col)+y*16+x]:255;assert(p==255||p<=C_BK);auto c=artColor(kArt,p==255?C_B1:p);
  unsigned char rgb[]={static_cast<unsigned char>(((c>>11)&31)*255/31),static_cast<unsigned char>(((c>>5)&63)*255/63),static_cast<unsigned char>((c&31)*255/31)};sheet.write(reinterpret_cast<char*>(rgb),3);
 }
 writeBanner("biome-harbor.ppm",harbor(0,false));writeBanner("biome-storm.ppm",harbor(30,true));writeBanner("biome-drone.ppm",droneBanner(4,1));writeBanner("biome-fishing.ppm",fishingBanner(25,0));
 Banner shadows,bite;fishingBanner(shadows,0,1,kArt,false,PierExclusive,FishingPhase::Idle,7,1);fishingBanner(bite,0,3,kArt,true,BuoyExclusive,FishingPhase::Bite,7,2);assert(shadows.data!=bite.data);writeBanner("biome-fishing-shadows.ppm",shadows);writeBanner("biome-fishing-bite.ppm",bite);
 // Preview an actual generated compound sector with a facility, using runtime renderer.
 Game compound;compound.start();bool found=false;
 for(uint32_t i=4;i<2000;i++){auto r=generate(compound.permanent,i);if(r.secondary<BiomeCount&&r.facilityCell>=0){compound.region=i;compound.map=r;compound.pos=4*W+9;found=true;break;}}
 assert(found);
 std::ofstream cf("biome-compound.ppm",std::ios::binary);cf<<"P6\n160 80\n255\n";
 auto cc=camera(compound.pos);
 for(int ty=0;ty<5;ty++)for(int py=0;py<16;py++)for(int tx=0;tx<10;tx++){auto tile=drawTile(compound,(cc.y+ty)*W+cc.x+tx);for(int x=0;x<16;x++){assert(tile[py*16+x]<=C_BK);auto col=artColor(kArt,tile[py*16+x]);unsigned char rgb[]={static_cast<unsigned char>(((col>>11)&31)*255/31),static_cast<unsigned char>(((col>>5)&63)*255/63),static_cast<unsigned char>((col&31)*255/31)};cf.write(reinterpret_cast<char*>(rgb),3);}}
 for(unsigned biome=0;biome<BiomeCount;biome++){
  unsigned detail=0;for(int y=0;y<160;y++)for(int x=0;x<320;x++)detail+=habitatDetail(biome,x,y,255)!=255;assert(detail>0);
  g.map.biome=biome;g.pos=4*W+5;auto c=camera(g.pos);
  assert(screenCell(c,0,32)==c.y*W+c.x);
  assert(screenCell(c,319,191)==(c.y+4)*W+c.x+9);
  assert(screenCell(c,320,191)==-1);
  std::ofstream f("biome-"+std::to_string(biome)+".ppm",std::ios::binary);
  f<<"P6\n160 80\n255\n";
  for(int ty=0;ty<5;ty++)for(int py=0;py<16;py++)for(int tx=0;tx<10;tx++){
   auto t=drawTile(g,(c.y+ty)*W+c.x+tx);
   for(int x=0;x<16;x++){auto col=artColor(kArt,t[py*16+x]);unsigned char rgb[]={static_cast<unsigned char>(((col>>11)&31)*255/31),static_cast<unsigned char>(((col>>5)&63)*255/63),static_cast<unsigned char>((col&31)*255/31)};f.write(reinterpret_cast<char*>(rgb),3);}
  }
  for(int p=0;p<N;p++){auto a=drawTile(g,p);assert(a==drawTile(g,p));for(auto i:a)assert(i<=C_BK);}
 }
}
