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
 uint64_t started=0,seed=0,clockAnchor=0;
 uint8_t rules=0,level=0,biome=0;bool paused=false,backup=false;
};
struct Reward {std::array<uint8_t,3> fish{};uint8_t parts=0,rooms=0,obstacle=255;};
inline uint32_t elapsed(const Mission&m,uint64_t now){
 if(!m.active||m.duration>2)return 0;
 uint64_t delta=!m.paused&&validClock(m.clockAnchor)&&validClock(now)&&now>=m.clockAnchor?now-m.clockAnchor:0;
 return uint32_t(std::min<uint64_t>(durations[m.duration],uint64_t(m.elapsed)+delta));
}
inline void observeMission(Mission&m,uint64_t now){
 if(!m.active||m.paused||!validClock(now))return;
 if(!validClock(m.clockAnchor)){m.clockAnchor=now;return;}
 if(now<m.clockAnchor)return;
 m.elapsed=elapsed(m,now);m.clockAnchor=now;
}
inline void pauseMission(Mission&m,uint64_t now){if(m.active&&!m.paused){observeMission(m,now);m.paused=true;}}
inline void resumeMission(Mission&m,uint64_t now){
 if(!m.active||!m.paused)return;
 m.paused=false;m.clockAnchor=validClock(now)?std::max(now,m.clockAnchor):0;
}
inline unsigned obstacleAt(const Mission&m,int room){
 auto v=random64(m.seed^random64(room+1));
 if(!m.rules)return v%4;
 // Primary habitat biases half of rooms towards its typical obstacle.
 constexpr uint8_t bias[]={0,2,1,0,2,2,1,2,3,1,0,3};
 return ((v>>16)&1)?bias[m.biome%12]:v%4;
}
inline unsigned recommendedOmit(const Mission&m){
 std::array<unsigned,4> counts{};for(int i=0;i<8;i++)++counts[obstacleAt(m,i)];
 return unsigned(std::min_element(counts.begin(),counts.end())-counts.begin());
}
inline Reward simulate(const Mission&m,uint64_t now){
 Reward out;if(!m.active||m.duration>2||m.excluded>3)return out;
 int steps=int(uint64_t(elapsed(m,now))*8/durations[m.duration]);int durability=2+(m.rules?m.level:0);bool backup=m.rules>=2&&m.backup;
 for(int i=0;i<steps;i++){
  auto v=random64(m.seed^random64(i+1));int obstacle=int(obstacleAt(m,i));
  if(obstacle==m.excluded){if(backup)backup=false;else if(--durability<=0){out.obstacle=uint8_t(obstacle);break;}}
  out.rooms++;
  if(m.mode==1){constexpr int caps[]={3,7,16};out.parts+=uint8_t(m.rules>=2?caps[m.duration]*(i+1)/8-caps[m.duration]*i/8:1+((v>>12)%2));}
  else {int known[3],count=0;for(int k=0;k<3;k++)if(m.known&(1<<k))known[count++]=k;
   if(count){constexpr int caps[]={4,12,24};int amount=m.rules?caps[m.duration]*(i+1)/8-caps[m.duration]*i/8:1+m.duration;out.fish[known[(v>>8)%count]]+=uint8_t(amount);}
  }
 }
 return out;
}
inline bool finished(const Mission&m,uint64_t now){return m.active&&m.duration<=2&&(elapsed(m,now)>=durations[m.duration]||simulate(m,now).obstacle!=255);}
}
