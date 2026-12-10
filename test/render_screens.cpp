// 潜水以外の新しい画面を PPM に書き出す host の道具（firmware と同じ src/screens_v3.h を使う）。目で確かめるためのもので、試験ではない。
// 使い方: render_screens <pack の置き場> <出力の置き場> [場面 ...]   場面: title harbor shop gear chart journal newfish（省略で全部）
// 出力は <場面>.ppm。見本との並べ比較は tools/compare_screens.py。
#include <cstdlib>
#include <cstring>
#include "engine_common.hpp"
#include "../src/screens_v3.h"
using namespace engine;
static std::vector<Blob> blobs;
static SpriteSet plates,uiSet;static LayerView layers[s3::BG_N];static bool layerOk[s3::BG_N];static std::string packDir;
static const SpriteSet* loadSprites(SpriteSet&s,const char*n){std::string p=packDir+"/"+n;if(!exists(p))return nullptr;blobs.push_back(loadFile(p));return s.parse(blobs.back().data(),blobs.back().size())?&s:nullptr;}
static const LayerView* bgOf(int id,void*){
 if(id<0||id>=s3::BG_N)return nullptr;if(!layerOk[id]){std::string p=packDir+"/"+s3::kBgFile[id];if(!exists(p))return nullptr;blobs.push_back(loadFile(p));layerOk[id]=layers[id].parse(blobs.back().data(),blobs.back().size());}
 return layerOk[id]?&layers[id]:nullptr;
}
static void writePpm(const std::string&path,const std::vector<uint16_t>&buf,int w,int h){
 FILE*o=fopen(path.c_str(),"wb");fprintf(o,"P6\n%d %d\n255\n",w,h);
 for(int i=0;i<w*h;i++){uint16_t v=buf[i];uint8_t p3[3]={uint8_t((v>>11)<<3|(v>>13)),uint8_t(((v>>5)&63)<<2|((v>>9)&3)),uint8_t((v&31)<<3|((v>>2)&7))};fwrite(p3,1,3,o);}
 fclose(o);
}
int main(int argc,char**argv){
 if(argc<3){fprintf(stderr,"usage: render_screens <pack> <out> [scene...]\n");return 2;}
 packDir=argv[1];std::string out=argv[2];
 s3::Ctx C;C.pl=loadSprites(plates,"spr_scr.cds");static v3::View V;V.art.ui=loadSprites(uiSet,"spr_ui.cds");V.art.bind();C.nv=&V;C.bg=bgOf;
 if(!s3::ready(C)){fprintf(stderr,"spr_scr.cds が読めない／札が足りない\n");return 1;}
 std::vector<std::string> want;for(int i=3;i<argc;i++)want.push_back(argv[i]);
 if(want.empty())want={"title","harbor","shop","gear","chart","journal","newfish"};
 for(auto&n:want){
  chaos::Game gm;auto&p=gm.permanent;p.coins=1280;p.day=2;s3::UiState u;u.gearSel=1;
  std::vector<uint16_t> buf(320*240,0);Surface s(buf.data(),320,240,false);
  if(n=="title"){p.day=3;s3::drawTitle(s,C,gm);}
  else if(n=="harbor"){p.stock[0]=6;s3::drawHarbor(s,C,gm,u);}
  else if(n=="shop"){p.research=true;p.excluded=2;p.signature=3;p.reputation=20;p.request=2;p.stock[0]=6;p.stock[1]=2;p.stock[3]=1;s3::drawShop(s,C,gm);}
  else if(n=="gear"){p.parts=7;p.gear={2,1,1,0};s3::drawGear(s,C,gm,u);}
  else if(n=="chart"){p.speciesSeen=0xF;s3::drawChart(s,C,gm);}
  else if(n=="journal"){p.speciesSeen=0xF;u.jSel=3;s3::drawJournal(s,C,gm,u);}
  else if(n=="newfish"){s3::drawNewFish(s,C,3);}
  // 見本に無い状態（新しい遊び始め・最大・後ろのページ）。表示が崩れないかを目で見る
  else if(n=="shop_new"){p.coins=0;s3::drawShop(s,C,gm);}
  else if(n=="gear_max"){p.parts=0;p.coins=30;p.gear={2,2,2,2};u.gearSel=3;s3::drawGear(s,C,gm,u);}
  else if(n=="journal_p7"){p.speciesSeen=(uint64_t(1)<<49)|(uint64_t(1)<<48)|1;u.jPage=6;s3::drawJournal(s,C,gm,u);}
  else if(n=="harbor_gain"){p.coins=123456;p.day=7;p.mission.active=false;u.gain=905;u.sound=0;s3::drawHarbor(s,C,gm,u);}
  else if(n=="newfish_aji"){s3::drawNewFish(s,C,0);}
  else{fprintf(stderr,"unknown scene %s\n",n.c_str());return 2;}
  writePpm(out+"/"+n+".ppm",buf,320,240);printf("wrote %s/%s.ppm\n",out.c_str(),n.c_str());
 }
}
