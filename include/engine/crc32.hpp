#pragma once
#include <cstddef>
#include <cstdint>
namespace engine {
inline uint32_t crc32(const void*data,size_t n,uint32_t crc=0){
 auto*p=static_cast<const uint8_t*>(data);crc=~crc;
 for(size_t i=0;i<n;i++){crc^=p[i];for(int k=0;k<8;k++)crc=(crc>>1)^(0xedb88320u&uint32_t(-int32_t(crc&1)));}
 return ~crc;
}
}
