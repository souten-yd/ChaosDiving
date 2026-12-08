#include "chaos/render_cache.hpp"
#include <cassert>
#include <iostream>
using namespace chaos;
int main(){
 TileCache<72> cache;Game g;g.start();auto t=drawTile(g,g.pos);
 assert(cache.changed(0,t)&&!cache.changed(0,t));assert(cache.changed(1,t));
 auto next=t;next[0]^=1;assert(cache.changed(0,next)&&!cache.changed(0,next));
 cache.clear();assert(cache.changed(0,next)&&cache.changed(1,t));
 assert(cache.changed(72,t));
 LastDraw<HudTop> top;HudTop a;assert(top.changed(a)&&!top.changed(a));a.air=99;assert(top.changed(a));top.clear();assert(top.changed(a));
 LastDraw<HudBottom> bottom;HudBottom b;b.hint="RETURN";assert(bottom.changed(b)&&!bottom.changed(b));b.warning=true;assert(bottom.changed(b));
 b.hint="OTHER";assert(bottom.changed(b));b.returning=true;assert(bottom.changed(b));b.region=3;assert(bottom.changed(b));
 // Compare actual tile requests over idle animation; exact cache cannot discard a changed tile.
 unsigned requests=0,transfers=0;
 cache.clear();auto view=camera(g.pos,roundView);
 for(unsigned frame=0;frame<40;frame++)for(int y=0;y<roundView.rows;y++)for(int x=0;x<roundView.cols;x++){
  auto tile=drawTile(g,(view.y+y)*W+view.x+x,kArt,frame);++requests;
  transfers+=cache.changed(y*roundView.cols+x,tile);
 }
 assert(transfers<requests&&transfers>=72);
 std::cout<<"render stationary full scan: requests="<<requests<<" transfers="<<transfers<<" skipped="<<requests-transfers<<" cache_bytes="<<sizeof(cache)<<"\n";
}
