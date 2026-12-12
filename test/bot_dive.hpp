#pragma once
// 潜水の操り手（test_balance.cpp と test_inflation.cpp が共用）。実際の tick/帰還/売上の決まりを動かし、試行は写しの上で確かめてから選ぶ（理想的な情報を持つ操り手で、人間の基準ではない）。
#include "chaos/game.hpp"
#include <algorithm>
#include <array>
using namespace chaos;
inline bool move(Game&g,int cell,unsigned& ticks,bool precise=false){
 Game trial=g;auto before=trial.region;int oldCargo=trial.cargo;
 if(precise){if(!trial.beginBubble(cell))return false;int size=trial.fishSize(trial.selectedFish);trial.releaseBubble(size==1?350:size==2?700:1000);}
 else trial.tap(cell);
 unsigned n=0;while(trial.scene==Scene::Dive&&trial.target>=0&&n<60){trial.tick();++n;}
 if(trial.scene!=Scene::Dive||trial.target>=0||trial.air<trial.reserve()+12)return false;
 if(cell==EXIT&&trial.region==before)return false;
 if(precise&&trial.cargo==oldCargo)return false;
 g=trial;ticks+=n;return true;
}
inline bool captureNearest(Game&g,unsigned& ticks){
 auto d=distances(g.map,g.pos);
 std::array<int,FishCount> ids{};for(int j=0;j<FishCount;j++)ids[j]=j;
 std::sort(ids.begin(),ids.end(),[&](int a,int b){return d[g.map.fish[a].cell]<d[g.map.fish[b].cell];});
 for(auto i:ids)if(g.present(i)&&move(g,g.map.fish[i].cell,ticks,true))return true;
 return false;
}
