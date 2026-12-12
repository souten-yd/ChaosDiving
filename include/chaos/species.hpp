#pragma once
#include <cstdint>
namespace chaos {
// Stable IDs 0..3 are the original species. kind is the inventory/recipe family.
constexpr int LegacySpeciesCount=16,DiveSpeciesCount=48,SpeciesCount=54;
constexpr unsigned PierExclusive=48,BuoyExclusive=49,AlienFirst=50,AlienCount=4;   // 50〜53＝図鑑の特別枠（異星の生き物。D5 で 2 種・D8 で 2 種。ダンジョンの中でだけ見られる）
constexpr uint64_t DiveSpeciesMask=(uint64_t(1)<<DiveSpeciesCount)-1;
constexpr int JournalPages=(SpeciesCount+3)/4;
constexpr uint64_t speciesBit(unsigned id){return id<SpeciesCount?uint64_t(1)<<id:0;}
constexpr uint64_t SpeciesMask=(uint64_t(1)<<SpeciesCount)-1;
struct Species {const char* name;uint8_t kind,period,size;};
inline constexpr Species species[SpeciesCount]={
 {"AJI",0,4,1},{"TAI",1,6,2},{"TAKO",2,9,2},{"AKARI",3,7,3},
 {"MAGURO",0,3,3},{"IKA",2,5,2},{"ICE FISH",0,6,1},{"VENT SHRIMP",2,8,1},
 {"SAND FISH",1,7,2},{"BONE FISH",1,8,2},{"KELP FISH",0,5,1},{"TRENCH FISH",1,9,3},
 {"MAGNET FISH",3,5,3},{"HOSHIEI",3,8,3},{"CORE FISH",3,9,3},{"DUCT CRAB",2,10,2},
 {"SARDINE",0,3,1},
 {"FLATFISH",1,8,2},
 {"REEF WRASSE",1,5,2},
 {"KELP EEL",0,6,2},
 {"LEAF DRAGON",1,9,2},
 {"LANTERN SQUID",2,6,2},
 {"WRECK GOBY",0,7,1},
 {"GEAR LOBSTER",2,10,3},
 {"PRISM JELLY",3,8,2},
 {"GLASS TETRA",0,4,1},
 {"FROST RAY",1,8,3},
 {"ICE CRAB",2,10,2},
 {"VENT WORM",2,10,2},
 {"EMBER FISH",1,5,2},
 {"FOSSIL EEL",0,9,3},
 {"BONE RAY",1,9,3},
 {"DUNE SOLE",1,8,2},
 {"SAND LOBSTER",2,9,2},
 {"FLUX JELLY",3,7,2},
 {"COMPASS FISH",3,5,2},
 {"DUCT SHRIMP",2,7,1},
 {"CIRCUIT EEL",3,6,3},
 {"ABYSS ANGLER",1,10,3},
 {"GHOST SQUID",2,9,3},
 {"CORE MEDUSA",3,10,3},
 {"SOLAR RAY",3,8,3},
 {"MOON FISH",1,7,2},
 {"STAR NAUTILUS",3,10,3},
 {"HARBOR SHRIMP",2,7,1},
 {"CORAL BREAM",1,6,2},
 {"MIRROR KOI",0,5,2},
 {"DEEP ORBIT",3,9,3},
 {"GOLDEN KISU",0,5,1},{"RING BREAM",1,8,2},
 {"CRYO JELLY",3,8,1},{"DEEP SLEEPER",3,10,3},{"CORE LARVA",3,9,2},{"SIGNAL CHILD",3,10,3}
};
enum class SwimStyle:uint8_t{Cruise,School,Skittish,Crawl,Drift,Patrol};
inline constexpr SwimStyle swimStyles[DiveSpeciesCount]={
 SwimStyle::School,SwimStyle::Cruise,SwimStyle::Crawl,SwimStyle::Drift,
 SwimStyle::Skittish,SwimStyle::Cruise,SwimStyle::School,SwimStyle::Crawl,
 SwimStyle::Crawl,SwimStyle::Cruise,SwimStyle::School,SwimStyle::Patrol,
 SwimStyle::Patrol,SwimStyle::Drift,SwimStyle::Patrol,SwimStyle::Crawl,
 SwimStyle::School,SwimStyle::Crawl,SwimStyle::Skittish,SwimStyle::Cruise,
 SwimStyle::Drift,SwimStyle::Drift,SwimStyle::Skittish,SwimStyle::Crawl,
 SwimStyle::Drift,SwimStyle::School,SwimStyle::Cruise,SwimStyle::Crawl,
 SwimStyle::Crawl,SwimStyle::Skittish,SwimStyle::Patrol,SwimStyle::Cruise,
 SwimStyle::Crawl,SwimStyle::Crawl,SwimStyle::Drift,SwimStyle::Patrol,
 SwimStyle::Crawl,SwimStyle::Patrol,SwimStyle::Skittish,SwimStyle::Drift,
 SwimStyle::Drift,SwimStyle::Cruise,SwimStyle::School,SwimStyle::Drift,
 SwimStyle::Crawl,SwimStyle::Cruise,SwimStyle::School,SwimStyle::Patrol
};
constexpr SwimStyle swimStyle(unsigned id){return id<DiveSpeciesCount?swimStyles[id]:SwimStyle::Cruise;}
inline constexpr const char* swimName(SwimStyle s){
 switch(s){case SwimStyle::School:return "SCHOOL";case SwimStyle::Skittish:return "SHY";case SwimStyle::Crawl:return "BOTTOM";case SwimStyle::Drift:return "DRIFT";case SwimStyle::Patrol:return "PATROL";default:return "CRUISE";}
}
inline constexpr uint8_t habitat[12][5]={
 {0,1,2,0,1},{0,5,10,2,10},{1,2,15,4,15},{1,5,3,13,3},
 {0,6,1,6,4},{2,7,7,1,4},{1,9,2,9,4},{0,8,8,5,1},
 {0,12,12,4,1},{2,15,15,5,1},{4,11,11,9,2},{3,14,13,14,12}
};
inline constexpr uint8_t rareSpecies[12]={0,10,3,13,6,7,9,8,12,15,11,14};
inline constexpr uint8_t expandedHabitat[12][8]={
 {0,1,2,16,17,18,44,45},{0,5,10,19,20,21,46,18},
 {1,15,4,22,23,21,36,27},{3,13,24,25,42,43,46,21},
 {6,0,25,26,27,17,42,4},{7,2,28,29,23,44,40,4},
 {9,2,30,31,17,23,42,11},{8,0,32,33,16,17,44,19},
 {12,34,35,37,25,24,13,46},{15,36,37,22,23,5,27,35},
 {11,38,39,30,31,42,43,47},{14,40,41,47,43,34,37,13}
};
inline constexpr uint8_t expandedRare[12]={45,20,23,24,26,28,31,33,35,37,38,47};
inline uint8_t chooseSpecies(unsigned biome,unsigned slot,uint64_t random,bool expanded=false){
 if(!expanded)return slot==5?rareSpecies[biome]:habitat[biome][random%5];
 if(slot==5)return random%4==0?rareSpecies[biome]:expandedRare[biome];
 // retain original ordinary fish at 25% of ordinary slots
 return random%4==0?habitat[biome][(random>>8)%5]:expandedHabitat[biome][(random>>8)%8];
}
}
