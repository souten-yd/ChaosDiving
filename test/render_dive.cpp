// 潜水画面の 1 フレームを PPM に書き出す host の道具（firmware と同じ src/dive_scene.h を使う）。目で確かめるためのもので、試験ではない。
// 新しい潜水: render_dive <pack> <出力.ppm> v3 <swim|aimB|charge|multi|fly|ika|lowair|star|tako|secret|beacon|current|result|surface>
// 使い方: render_dive <pack の置き場> <出力.ppm> <cores3|stopwatch> [region|rocky|star] [cell=-1:中ほど] [frames=40] [空気=省略で満タン] [frames=40]
#include <cstdlib>
#include <cstring>
#include "engine_common.hpp"
#include "chaos/art.hpp"
#include "../src/dive_scene.h"
#include "../src/dive_hud.h"
#include "render_v3.hpp"
using namespace v2;
static std::vector<Blob> blobs;
static const uint8_t* keep(const std::string&p){blobs.push_back(loadFile(p));return blobs.back().data();}
int main(int argc,char**argv){
 if(argc<4){fprintf(stderr,"usage\n");return 2;}
 if(argc>4&&!strcmp(argv[3],"v3")){const char*m=argc>5?argv[5]:"";const bool r=!strncmp(m,"round",5),c=!strncmp(m,"core",4);const char*n=r?m+5:c?m+4:"";return render_v3(argv[1],argv[2],argv[4],r,*n?int(strtol(n,nullptr,0)):0);}   // round・round1（中）・round2（軽）・round0x23（カスタムの項目）・core2（CoreS3 の軽）   // 新しい潜水（src/dive3_view.h）。場面名は test/render_v3.hpp
 std::string dir=argv[1];bool round=!strcmp(argv[3],"stopwatch");
 std::string rs=argc>4?argv[4]:"3";uint32_t region=0;
 {chaos::Game t;t.start();int best=-1;
  for(uint32_t r=1;r<200&&(rs=="rocky"||rs=="star");r++){auto m=chaos::generate(t.permanent,r);int sc=0;
   if(rs=="rocky"){for(int i=0;i<chaos::N;i++)sc+=m.solid[i];}else{for(auto&f:m.fish)sc+=(f.kind==3)?1000:0;sc-=int(r);}
   if(sc>best){best=sc;region=r;}}
  if(rs!="rocky"&&rs!="star")region=uint32_t(atoi(rs.c_str()));}int cell=argc>5?atoi(argv[5]):-1;int frames=argc>6?atoi(argv[6]):40;
 const int cx0=round?-32:0,cy0=round?-74:0,cw=round?384:320,ch=round?342:240;
 Scene C;static SpriteSet main_,dv,fh,pr,hz;static LayerView wide;
 auto spr=[&](SpriteSet&s,const char*n)->const SpriteSet*{std::string p=dir+"/"+n;if(!exists(p))return nullptr;size_t i=blobs.size();keep(p);return s.parse(blobs[i].data(),blobs[i].size())?&s:nullptr;};
 {std::string p=dir+"/tiles.cdl";static LayerView tl;if(exists(p)){size_t i=blobs.size();keep(p);if(tl.parse(blobs[i].data(),blobs[i].size()))C.tiles=&tl;}}
 C.main=spr(main_,"spr_main.cds");C.dv=spr(dv,"spr_diver.cds");C.fh=spr(fh,"spr_fish.cds");C.pr=spr(pr,"spr_props.cds");C.hz=spr(hz,"spr_hazard.cds");
 {std::string p=dir+(round?"/bg_wide_r.cdl":"/bg_wide.cdl");if(exists(p)){size_t i=blobs.size();keep(p);if(wide.parse(blobs[i].data(),blobs[i].size()))C.wide=&wide;}}
 for(int i=0;i<int(Move::Count);i++)C.move[i]=findSprite(C,kMoveNames[i]);
 const char*fn[4]={"fish_aji","fish_ika","fish_tako","fish_star"};for(int i=0;i<4;i++)C.fish[i]=findSprite(C,fn[i]);
 {const char*hn[12]={"","hz_kelp","hz_debris","hz_crystal","hz_ice","hz_vent","hz_crack","hz_urchin","hz_magnet","hz_duct","hz_depth","hz_core"};for(int i=0;i<12;i++)C.hzBiome[i]=hn[i][0]?findSprite(C,hn[i]):Ref{};C.hzCur[0]=findSprite(C,"hz_current1");C.hzCur[1]=findSprite(C,"hz_current2");}
 C.beaconOff=findSprite(C,"beacon_off");C.beaconOn=findSprite(C,"beacon_on");C.bubbleRing=findSprite(C,"bubble_ring");C.holo=findSprite(C,"holo_sign");
 chaos::Game g;if(argc>8)g.permanent.day=uint32_t(atoi(argv[8]));g.start();g.region=region;g.map=chaos::generate(g.permanent,region);
 if(cell<0){int bd=1<<30;for(int i=0;i<chaos::N;i++){if(g.map.solid[i])continue;int dx=i%chaos::W-chaos::W/2,dy=i/chaos::W-chaos::H/2;int d=dx*dx+dy*dy;if(d<bd){bd=d;cell=i;}}}
 if(cell==-2)cell=chaos::W+1;
 g.pos=cell;g.bubble=-1;
 C.vx=0;C.vy=0;C.vw=cw;C.vh=ch;
 C.cam.minX=0;C.cam.minY=0;C.cam.maxX=float(chaos::W*kCell-C.vw);C.cam.maxY=float(chaos::H*kCell-C.vh);C.cam.smoothTime=0.16f;C.cam.lookahead=float(S(10));
 C.pool.rng=Rng(uint32_t(region)*2654435761u+1);
 std::vector<uint16_t> buf(size_t(cw)*ch,rgb565(24,24,32));Surface full(buf.data(),cw,ch,false);
 bool left=false;for(int f=0;f<frames;f++)sceneFrame(C,full,1000+uint32_t(f)*33,g,left,unsigned(f));
 if(round)maskRound(full,192,194,228);
 HudModel hm=hudModel(g);hm.air=argc>7?atoi(argv[7]):hm.air;drawHud(full,hm,round,1000);if(round)airArc(full,192,194,hm,1000);
 FILE*o=fopen(argv[2],"wb");fprintf(o,"P6\n%d %d\n255\n",cw,ch);
 for(int i=0;i<cw*ch;i++){uint16_t v=buf[i];uint8_t px[3]={uint8_t((v>>11)<<3|(v>>13)),uint8_t(((v>>5)&63)<<2|((v>>9)&3)),uint8_t((v&31)<<3|((v>>2)&7))};fwrite(px,1,3,o);}
 fclose(o);printf("wrote %s (%dx%d) cam=(%d,%d) view=%dx%d fish0 cell=%d\n",argv[2],cw,ch,C.camX,C.camY,C.vw,C.vh,g.map.fish[0].cell);
}
