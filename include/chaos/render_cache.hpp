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
