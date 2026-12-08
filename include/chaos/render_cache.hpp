#pragma once
#include "art.hpp"
#include <cstring>
namespace chaos {
// Exact indexed pixels rather than hashes: never skip a different image.
template<unsigned Slots> struct TileCache{
 std::array<Tile,Slots> pixels{};
 std::array<bool,Slots> valid{};
 void clear(){valid.fill(false);}
 bool changed(unsigned slot,const Tile&t){
  if(slot>=Slots)return true;
  if(valid[slot]&&pixels[slot]==t)return false;
  pixels[slot]=t;valid[slot]=true;return true;
 }
};
// All foreground locations that may change without a camera/region change.
// Compare old and new snapshots, including fish removal, marker cancellation,
// record/facility state and the diver's animation. Each dirty cell occurs once.
struct DiveVisual{
 int pos=-1,target=-1,bubble=-1,risk=-1,selected=-1,record=-1,facility=-1;
 int charge=0,need=0;bool facilityActive=false,left=false,refill=false;
 unsigned frame=0;uint32_t region=0,anchor=0;
 std::array<int,FishCount> fish{};
};
inline DiveVisual diveVisual(const Game&g,unsigned frame,bool left){
 DiveVisual v;v.pos=g.pos;v.target=g.target;v.bubble=g.bubble;v.risk=g.riskyFish;
 if(g.present(g.selectedFish)){v.selected=g.map.fish[g.selectedFish].cell;v.charge=g.chargeLevel;v.need=g.fishSize(g.selectedFish);}
 v.record=g.recordAvailable()?RecordCell:-1;v.facility=g.map.facilityCell;v.facilityActive=g.facilityAvailable();
 v.refill=g.canRefill();v.region=g.region;v.anchor=g.anchor;v.frame=frame%4;v.left=left;
 for(int i=0;i<FishCount;i++)v.fish[i]=g.present(i)?g.map.fish[i].cell:-1;
 return v;
}
struct DirtyCells{
 std::array<bool,N> bits{};
 void add(int p){if(p>=0&&p<N)bits[p]=true;}
 void pair(int a,int b){if(a!=b){add(a);add(b);}}
};
inline DirtyCells dirtyCells(const DiveVisual&a,const DiveVisual&b){
 DirtyCells d;
 if(a.region!=b.region||a.anchor!=b.anchor){d.bits.fill(true);return d;}
 d.pair(a.pos,b.pos);if(a.frame!=b.frame||a.left!=b.left)d.add(b.pos);
 d.pair(a.target,b.target);d.pair(a.bubble,b.bubble);d.pair(a.risk,b.risk);
 d.pair(a.selected,b.selected);if(a.charge!=b.charge||a.need!=b.need)d.add(b.selected);
 d.pair(a.record,b.record);d.pair(a.facility,b.facility);
 if(a.facilityActive!=b.facilityActive)d.add(b.facility);
 if(a.refill!=b.refill)d.add(BeaconCell);
 for(int i=0;i<FishCount;i++)d.pair(a.fish[i],b.fish[i]);
 return d;
}
struct HudTop{
 int air=-1,cargo=-1,capacity=-1,day=-1,bar=-1,reserve=-1,biome=-1,tide=-1;
 uint32_t region=0;
 bool operator==(const HudTop&o)const{return air==o.air&&cargo==o.cargo&&capacity==o.capacity&&day==o.day&&bar==o.bar&&reserve==o.reserve&&biome==o.biome&&tide==o.tide&&region==o.region;}
};
struct HudBottom{
 int cargo=-1,capacity=-1,biome=-1,tide=-1;
 uint32_t region=0;
 bool returning=false,warning=false;
 const char* hint="";
 bool operator==(const HudBottom&o)const{return cargo==o.cargo&&capacity==o.capacity&&biome==o.biome&&tide==o.tide&&region==o.region&&returning==o.returning&&warning==o.warning&&std::strcmp(hint,o.hint)==0;}
};
template<class T> struct LastDraw{
 T previous{};bool valid=false;
 void clear(){valid=false;}
 bool changed(const T&v){if(valid&&previous==v)return false;previous=v;valid=true;return true;}
};
}
