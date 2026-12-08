#pragma once
#include <array>
#include <cstdint>
namespace chaos {
inline constexpr std::array<uint32_t,14> perfBounds={1000,2000,5000,10000,16000,25000,33000,50000,75000,100000,150000,250000,500000,1000000};
struct Timing{
 uint64_t sum=0;uint32_t count=0,maximum=0;
 std::array<uint32_t,perfBounds.size()+1> bins{};
 void add(uint32_t us){if(count==0xffffffffu)return;++count;sum+=us;if(us>maximum)maximum=us;unsigned i=0;while(i<perfBounds.size()&&us>perfBounds[i])++i;++bins[i];}
 uint32_t mean()const{return count?uint32_t(sum/count):0;}
 uint32_t p95()const{if(!count)return 0;uint64_t threshold=(uint64_t(count)*95+99)/100,seen=0;for(unsigned i=0;i<bins.size();i++){seen+=bins[i];if(seen>=threshold)return i<perfBounds.size()?perfBounds[i]:maximum;}return maximum;}
};
enum Metric:uint8_t{Draw,World,TileDraw,Hud,BannerDraw,Simulation,Save,Audio,TouchWork,LoopWork,MetricCount};
inline constexpr const char* metricNames[]={"scene","world","tile","hud","banner","simulation","save","audio","touch_work","loop_work"};
struct Performance {std::array<Timing,MetricCount> stats{};uint32_t tiles=0,fullWorlds=0,tileRequests=0,tileSkipped=0,hudSkipped=0;uint64_t pixelBytes=0;void clear(){*this=Performance{};}};
}
