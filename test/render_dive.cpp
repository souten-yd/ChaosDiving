// 潜水画面の 1 フレームを PPM に書き出す host の道具（firmware と同じ src/dive_scene.h を使う）。目で確かめるためのもので、試験ではない。
// 使い方: render_dive <pack の置き場> <出力.ppm> <cores3|stopwatch> [region=3] [cell=0..199 潜水士の位置] [frames=40]
#include <cstdlib>
#include <cstring>
#include "engine_common.hpp"
#include "chaos/art.hpp"
#include "../src/dive_scene.h"
using namespace v2;
static std::vector<Blob> blobs;
static const uint8_t* keep(const std::string&p){blobs.push_back(loadFile(p));return blobs.back().data();}
int main(int argc,char**argv){
 if(argc<4){fprintf(stderr,"usage\n");return 2;}
 std::string dir=argv[1];bool round=!strcmp(argv[3],"stopwatch");
 uint32_t region=argc>4?atoi(argv[4]):3;int cell=argc>5?atoi(argv[5]):-1;int frames=argc>6?atoi(argv[6]):40;
 const int cx0=round?-32:0,cy0=round?-74:0,cw=round?384:320,ch=round?342:240;
 chaos::Viewport vp=round?chaos::Viewport{-32,24,12,6}:chaos::Viewport{0,32,10,5};
 Scene C;static SpriteSet main_,dv,fh,pr;static LayerView wide;
 auto spr=[&](SpriteSet&s,const char*n)->const SpriteSet*{std::string p=dir+"/"+n;if(!exists(p))return nullptr;size_t i=blobs.size();keep(p);return s.parse(blobs[i].data(),blobs[i].size())?&s:nullptr;};
 C.main=spr(main_,"spr_main.cds");C.dv=spr(dv,"spr_diver.cds");C.fh=spr(fh,"spr_fish.cds");C.pr=spr(pr,"spr_props.cds");
 {std::string p=dir+(round?"/bg_wide_r.cdl":"/bg_wide.cdl");if(exists(p)){size_t i=blobs.size();keep(p);if(wide.parse(blobs[i].data(),blobs[i].size()))C.wide=&wide;}}
 for(int i=0;i<int(Move::Count);i++)C.move[i]=findSprite(C,kMoveNames[i]);
 const char*fn[4]={"fish_aji","fish_ika","fish_tako","fish_star"};for(int i=0;i<4;i++)C.fish[i]=findSprite(C,fn[i]);
 C.beaconOff=findSprite(C,"beacon_off");C.beaconOn=findSprite(C,"beacon_on");C.bubbleRing=findSprite(C,"bubble_ring");C.holo=findSprite(C,"holo_sign");
 chaos::Game g;g.start();g.region=region;g.map=chaos::generate(g.permanent,region);
 if(cell<0)cell=g.map.fish[0].cell-1;
 g.pos=cell;g.bubble=-1;
 C.vx=vp.x-cx0;C.vy=vp.y-cy0;C.vw=vp.cols*kVpTile;C.vh=vp.rows*kVpTile;
 C.cam.minX=0;C.cam.minY=0;C.cam.maxX=float(chaos::W*kCell-C.vw);C.cam.maxY=float(chaos::H*kCell-C.vh);C.cam.smoothTime=0.16f;C.cam.lookahead=float(S(10));
 C.pool.rng=Rng(uint32_t(region)*2654435761u+1);
 std::vector<uint16_t> buf(size_t(cw)*ch,rgb565(24,24,32));Surface full(buf.data(),cw,ch,false);
 bool left=false;for(int f=0;f<frames;f++)sceneFrame(C,full,1000+uint32_t(f)*33,g,left,unsigned(f));
 FILE*o=fopen(argv[2],"wb");fprintf(o,"P6\n%d %d\n255\n",cw,ch);
 for(int i=0;i<cw*ch;i++){uint16_t v=buf[i];uint8_t px[3]={uint8_t((v>>11)<<3|(v>>13)),uint8_t(((v>>5)&63)<<2|((v>>9)&3)),uint8_t((v&31)<<3|((v>>2)&7))};fwrite(px,1,3,o);}
 fclose(o);printf("wrote %s (%dx%d) cam=(%d,%d) view=%dx%d fish0 cell=%d\n",argv[2],cw,ch,C.camX,C.camY,C.vw,C.vh,g.map.fish[0].cell);
}
