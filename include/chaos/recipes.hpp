#pragma once
#include <cstdint>
namespace chaos {
constexpr int SpecialtyCount=2;
struct Specialty{const char* name;uint8_t family,price;};
inline constexpr Specialty specialties[SpecialtyCount]={{"MAGURO",0,28},{"IKA",2,34}};
constexpr int specialtyFor(unsigned id){return id==4?0:id==5||id==21||id==39?1:-1;}
}
