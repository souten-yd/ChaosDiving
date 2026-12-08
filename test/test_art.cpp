#include "chaos/art.hpp"
#include <cassert>
#include <fstream>
using namespace chaos;
int main(){
 Game g;g.start();
 for(unsigned biome=0;biome<BiomeCount;biome++){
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
