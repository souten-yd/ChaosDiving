#include "chaos/guide.hpp"
#include <cassert>
#include <cstring>
using namespace chaos;
int main(){
 Guide g;assert(!g.active&&!g.advance()&&!g.back());assert(autoGuide(false,false)&&!autoGuide(true,false)&&!autoGuide(false,true));
 g.open();assert(g.active&&g.page==0&&!g.back());
 for(unsigned i=0;i<GuideCount;i++){
  assert(std::strlen(guidePages[i].title)<=22);
  for(auto l:guidePages[i].lines)assert(std::strlen(l)<=49);
  if(i+1<GuideCount){assert(!g.advance()&&g.page==i+1);assert(g.back()&&g.page==i);assert(!g.advance());}
  else assert(g.advance()&&!g.active);
 }
 g.open();g.skip();assert(!g.active);g.open();assert(g.active&&g.page==0);
}
