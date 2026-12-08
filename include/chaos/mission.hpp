#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
namespace chaos {
constexpr uint32_t durations[]={300,3600,28800};
constexpr uint64_t ClockMin=1735689600ULL,ClockMax=4102444800ULL;
inline bool validClock(uint64_t now){return now>=ClockMin&&now<ClockMax;}
inline uint64_t random64(uint64_t v){v+=0x9e3779b97f4a7c15ULL;v=(v^(v>>30))*0xbf58476d1ce4e5b9ULL;v=(v^(v>>27))*0x94d049bb133111ebULL;return v^(v>>31);}
struct Mission {
 bool active=false;
 uint8_t mode=0,duration=0,excluded=3,known=0;
 uint32_t epoch=0,region=0,serial=0,elapsed=0;
 uint64_t started=0,seed=0;
};
struct Reward {std::array<uint8_t,3> fish{};uint8_t parts=0,rooms=0,obstacle=255;};
inline uint32_t elapsed(const Mission&m,uint64_t now){
 if(!m.active||m.duration>2)return 0;
 uint64_t delta=validClock(now)&&now>=m.started?now-m.started:0;
 return uint32_t(std::min<uint64_t>(durations[m.duration],std::max<uint64_t>(delta,m.elapsed)));
}
inline Reward simulate(const Mission&m,uint64_t now){
 Reward out;if(!m.active||m.duration>2||m.excluded>3)return out;
 int steps=int(uint64_t(elapsed(m,now))*8/durations[m.duration]);int durability=2;
 for(int i=0;i<steps;i++){
  auto v=random64(m.seed^random64(i+1));int obstacle=int(v%4);
  if(obstacle==m.excluded&&--durability<=0){out.obstacle=uint8_t(obstacle);break;}
  out.rooms++;
  if(m.mode==1){out.parts+=uint8_t(1+((v>>12)%2));}
  else {int known[3],count=0;for(int k=0;k<3;k++)if(m.known&(1<<k))known[count++]=k;
   if(count)out.fish[known[(v>>8)%count]]+=uint8_t(1+m.duration);
  }
 }
 return out;
}
inline bool finished(const Mission&m,uint64_t now){return m.active&&(elapsed(m,now)>=durations[m.duration]||simulate(m,now).obstacle!=255);}
}
