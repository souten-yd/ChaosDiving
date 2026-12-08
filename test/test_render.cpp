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
 // Compare dirty updates against full render for every cell after real game transitions.
 unsigned checked=0;
 auto verify=[&](const Game&old,const Game&next,unsigned f0,unsigned f1,bool left0=false,bool left1=false){
  auto d=dirtyCells(diveVisual(old,f0,left0),diveVisual(next,f1,left1));
  for(int p=0;p<N;p++)if(drawTile(old,p,kArt,f0,left0)!=drawTile(next,p,kArt,f1,left1))assert(d.bits[p]);
  ++checked;
 };
 for(unsigned seed=0;seed<12;seed++){
  Campaign c;c.seed=seed;Game dive(c);dive.start();
  for(unsigned n=0;n<80&&dive.scene==Scene::Dive;n++){
   Game prev=dive;
   if(n%8==0){int i=n/8%FishCount;if(dive.present(i))dive.beginBubble(dive.map.fish[i].cell);}
   else if(n%8==1)dive.updateCharge(700);
   else if(n%8==2)dive.releaseBubble(700);
   else if(n%8==3)dive.tap(EXIT);
   else if(n%8==4)dive.cancelBubble();
   else if(n==79)dive.goHome();
   else dive.tick();
   if(dive.scene==Scene::Dive)verify(prev,dive,n%4,(n+1)%4);
  }
 }
 Game markers;markers.start();int f=markers.map.fish[0].cell;
 markers.riskyFish=f;Game changed=markers;changed.riskyFish=-1;verify(markers,changed,0,0);
 markers=changed;changed.riskyFish=f;verify(markers,changed,0,0);
 markers=changed;changed.goHome();verify(markers,changed,0,0);
 std::cout<<"dirty cells: "<<checked<<" transitions compared to full renderer\n";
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
