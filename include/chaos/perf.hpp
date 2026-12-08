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
enum Metric:uint8_t{Draw,World,TileDraw,Hud,BannerDraw,Simulation,Save,Audio,TouchWork,LoopWork,Compose,Particles,Present,Mix,Stream,FrameInterval,MetricCount};
inline constexpr const char* metricNames[]={"scene","world","tile","hud","banner","simulation","save","audio","touch_work","loop_work","compose","particles","present","mix","stream","frame_interval"};
static_assert(sizeof(metricNames)/sizeof(metricNames[0])==MetricCount,"metric names");
struct Performance {
 std::array<Timing,MetricCount> stats{};uint32_t tiles=0,fullWorlds=0,tileRequests=0,tileSkipped=0,hudSkipped=0;uint64_t pixelBytes=0;
 // engine v2: 30fps の目標に対する遅れたフレームと、転送の内訳（転送方式の比較に使う）
 uint32_t frames=0,slow33=0,slow50=0,presentFull=0,presentDiff=0,presentRects=0,presentSkipped=0,dirtyTiles=0;uint64_t presentBytes=0;
 void frame(uint32_t intervalUs){stats[FrameInterval].add(intervalUs);++frames;if(intervalUs>33400)++slow33;if(intervalUs>50000)++slow50;}
 uint32_t fpsX10()const{auto m=stats[FrameInterval].mean();return m?uint32_t(10000000ull/m):0;}
 void clear(){*this=Performance{};}
};
}
