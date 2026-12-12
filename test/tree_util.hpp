#pragma once
// スキルツリーの試験の道具（買わずに段を置く・祖先を付ける・買う）。
#include "chaos/game.hpp"
#include "chaos/save.hpp"
namespace tt {
using namespace chaos;
inline void own(Game&g,int node,int lv=-1){   // マスを「買った扱い」にする（祖先は 1 段ずつ）。lv=-1 で上限
 auto&t=g.permanent.tree;t[size_t(node)]=uint8_t(lv<0?sk::def(node).maxLv:lv);for(int a=sk::def(node).parent;a>0;a=sk::def(a).parent)if(!t[size_t(a)])t[size_t(a)]=1;
}
inline void setFishLv(Game&g,int line,int market,int bait,int star){   // -1 は今のまま
 const auto f=g.skillFx().fishLv;auto&t=g.permanent.tree;
 sk::setFishChains(t,line<0?f.line:line,market<0?f.market:market,bait<0?f.bait:bait,star<0?f.star:star);sk::grantAncestors(t);
}
inline bool buy(Game&g,int node){const Scene s=g.scene;g.scene=Scene::Skills;const bool ok=g.buyNode(node);g.scene=s;return ok;}
}
