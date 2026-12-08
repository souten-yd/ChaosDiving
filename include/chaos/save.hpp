#pragma once
#include "game.hpp"
#include <cstddef>
namespace chaos {
using LegacyRecord=std::array<uint8_t,33>;
using Record=std::array<uint8_t,48>;
template<class R> inline void put(R&r,int off,uint64_t v,int n){for(int i=0;i<n;i++)r[off+i]=uint8_t(v>>(8*i));}
template<class R> inline uint64_t get(const R&r,int off,int n){uint64_t v=0;for(int i=0;i<n;i++)v|=uint64_t(r[off+i])<<(8*i);return v;}
inline uint32_t checksum(const uint8_t*p,size_t n){uint32_t crc=0xffffffffu;while(n--){crc^=*p++;for(int i=0;i<8;i++)crc=(crc>>1)^(0xedb88320u & (0u-(crc&1u)));}return ~crc;}
inline Record encode(const Campaign&c,uint32_t gen){Record r{};put(r,0,0x32445643,4);put(r,4,gen,4);put(r,8,c.seed,8);put(r,16,c.epoch,4);put(r,20,c.coins,4);put(r,24,c.best,4);r[28]=c.day;put(r,29,c.beacon,4);for(int i=0;i<4;i++)put(r,33+2*i,c.stock[i],2);r[41]=c.excluded;r[42]=c.discovered;r[43]=c.research;put(r,44,checksum(r.data(),44),4);return r;}
template<class R> inline void common(const R&r,Campaign&c,uint32_t&gen){c=Campaign{};gen=get(r,4,4);c.seed=get(r,8,8);c.epoch=get(r,16,4);c.coins=get(r,20,4);c.best=get(r,24,4);c.day=r[28];}
inline bool decode(const LegacyRecord&r,Campaign&c,uint32_t&gen){if(get(r,0,4)!=0x31445643||get(r,29,4)!=checksum(r.data(),29)||r[28]<1||r[28]>7)return false;common(r,c,gen);return true;}
inline bool decode(const Record&r,Campaign&c,uint32_t&gen){if(get(r,0,4)!=0x32445643||get(r,44,4)!=checksum(r.data(),44)||r[28]<1||r[28]>7||r[41]>3||r[42]>15||r[43]>1||(!r[43]&&r[41]!=3))return false;
 Campaign next;uint32_t n;common(r,next,n);next.beacon=get(r,29,4);if(next.beacon!=0&&(!hasBeacon(next.beacon)||next.beacon>next.best))return false;
 for(int i=0;i<4;i++){next.stock[i]=get(r,33+i*2,2);if(next.stock[i]>999)return false;}next.excluded=r[41];next.discovered=r[42];next.research=r[43];c=next;gen=n;return true;}
}
