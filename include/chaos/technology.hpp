#pragma once
#include <cstdint>
namespace chaos {
enum Tech:uint8_t{BubbleLens,PressureMesh,MenuLens,RequestLink,SalvageScan,ArchiveDecode,TechCount};
struct Technology {const char* name;const char* effect;uint8_t records,prior;bool star;uint16_t coins;uint8_t parts;};
inline constexpr Technology technologies[TechCount]={
 {"BUBBLE LENS","Capture air -2",1,0,false,80,2},
 {"PRESSURE MESH","Hazard air -1",3,1u<<BubbleLens,true,160,4},
 {"MENU LENS","Signature +10% base",1,0,false,80,2},
 {"REQUEST LINK","Request reward +8G",3,1u<<MenuLens,false,160,3},
 {"SALVAGE SCAN","Salvage +1 part",2,0,false,100,2},
 {"ARCHIVE DECODE","Archive +12G",7,1u<<SalvageScan,true,180,4}
};
inline bool techPrerequisites(unsigned k,uint8_t records,bool star,uint8_t owned){
 if(k>=TechCount)return false;const auto&t=technologies[k];
 return (records&t.records)==t.records&&(!t.star||star)&&(owned&t.prior)==t.prior;
}
inline bool validTech(uint8_t owned,uint8_t records,bool star){
 if(owned>=(1u<<TechCount))return false;
 for(unsigned i=0;i<TechCount;i++)if((owned&(1u<<i))&&!techPrerequisites(i,records,star,owned))return false;
 return true;
}
}
