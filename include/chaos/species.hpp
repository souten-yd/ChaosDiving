#pragma once
#include <cstdint>
namespace chaos {
// Stable IDs 0..3 are the original species. kind is the inventory/recipe family.
constexpr int SpeciesCount=16;
struct Species {const char* name;uint8_t kind,period,size;};
inline constexpr Species species[SpeciesCount]={
 {"AJI",0,4,1},{"TAI",1,6,2},{"TAKO",2,9,2},{"AKARI",3,7,3},
 {"MAGURO",0,3,3},{"IKA",2,5,2},{"ICE FISH",0,6,1},{"VENT SHRIMP",2,8,1},
 {"SAND FISH",1,7,2},{"BONE FISH",1,8,2},{"KELP FISH",0,5,1},{"TRENCH FISH",1,9,3},
 {"MAGNET FISH",3,5,3},{"HOSHIEI",3,8,3},{"CORE FISH",3,9,3},{"DUCT CRAB",2,10,2}
};
inline constexpr uint8_t habitat[12][5]={
 {0,1,2,0,1},{0,5,10,2,10},{1,2,15,4,15},{1,5,3,13,3},
 {0,6,1,6,4},{2,7,7,1,4},{1,9,2,9,4},{0,8,8,5,1},
 {0,12,12,4,1},{2,15,15,5,1},{4,11,11,9,2},{3,14,13,14,12}
};
inline constexpr uint8_t rareSpecies[12]={0,10,3,13,6,7,9,8,12,15,11,14};
inline uint8_t chooseSpecies(unsigned biome,unsigned slot,uint64_t random){
 return slot==5?rareSpecies[biome]:habitat[biome][random%5];
}
}
