#pragma once
#include "game.hpp"
namespace chaos {
using Record=std::array<uint8_t,33>;
inline void put(Record&r,int off,uint64_t v,int n){for(int i=0;i<n;i++)r[off+i]=uint8_t(v>>(8*i));}
inline uint64_t get(const Record&r,int off,int n){uint64_t v=0;for(int i=0;i<n;i++)v|=uint64_t(r[off+i])<<(8*i);return v;}
inline uint32_t checksum(const uint8_t*p,size_t n){uint32_t crc=0xffffffffu;while(n--){crc^=*p++;for(int i=0;i<8;i++)crc=(crc>>1)^(0xedb88320u & (0u-(crc&1u)));}return ~crc;}
inline Record encode(const Campaign&c,uint32_t gen){Record r{};put(r,0,0x31445643,4);put(r,4,gen,4);put(r,8,c.seed,8);put(r,16,c.epoch,4);put(r,20,c.coins,4);put(r,24,c.best,4);r[28]=c.day;put(r,29,checksum(r.data(),29),4);return r;}
inline bool decode(const Record&r,Campaign&c,uint32_t&gen){if(get(r,0,4)!=0x31445643||get(r,29,4)!=checksum(r.data(),29)||r[28]<1||r[28]>7)return false;gen=get(r,4,4);c.seed=get(r,8,8);c.epoch=get(r,16,4);c.coins=get(r,20,4);c.best=get(r,24,4);c.day=r[28];return true;}
}
