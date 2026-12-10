// 新しい潜水の場面を PPM に書き出す host の道具（firmware と同じ src/dive3_view.h を使う）。目で確かめるためのもので、試験ではない。
// 使い方: render_dive <pack の置き場> <出力.ppm> v3 <場面> [round]   round で StopWatch の丸い画面（466x466）。場面: swim aimB charge multi fly ika lowair star tako secret beacon current result surface
#pragma once
#include "../src/dive3_view.h"
#include "../src/dive3_round.h"
#include "engine_common.hpp"
inline int render_v3(const std::string&dir,const char*out,const std::string&scene,bool round=false){
 using namespace dive3;using namespace engine;static std::vector<Blob> blobs;
 v3::View V;static SpriteSet ui,dv,fh,pr,mn;static LayerView ter,sea;
 auto spr=[&](SpriteSet&s,const char*n)->const SpriteSet*{std::string p=dir+"/"+n;if(!exists(p))return nullptr;blobs.push_back(loadFile(p));return s.parse(blobs.back().data(),blobs.back().size())?&s:nullptr;};
 auto lay=[&](LayerView&l,const char*n)->const LayerView*{std::string p=dir+"/"+n;if(!exists(p))return nullptr;blobs.push_back(loadFile(p));return l.parse(blobs.back().data(),blobs.back().size())?&l:nullptr;};
 V.art.ui=spr(ui,"spr_ui.cds");V.art.diver=spr(dv,"spr_diver.cds");V.art.fish=spr(fh,"spr_fish.cds");V.art.props=spr(pr,"spr_props.cds");V.art.main=spr(mn,"spr_main.cds");
 V.art.terrain=lay(ter,"terrain.cdl");V.art.sea=lay(sea,round?"bg_sea_r.cdl":"bg_sea.cdl");V.art.bind();V.init();
 Game G(7);if(round)G.setView(VIEW_ROUND);G.start();const float DT=1.f/60;const int ox=(G.vs.w-320)/2,oy=(G.vs.h-240)/2;   // 画面の大きさが違うとき、画面の座標で渡す物はずらす
 auto sim=[&](float sec){for(float t=0;t<sec;t+=DT){G.update(DT);G.events.clear();}};
 auto toS=[&](float x,float y){return Pt{x-G.cam.x,y-G.cam.y};};
 auto stop=[&](){G.d.path.clear();G.d.hasTgt=false;};
 auto aji=[&](int n){int k=0;for(auto&f:G.fish)if(f.kind==Aji&&k++==n)return &f;return (Fish*)nullptr;};
 const std::string&N=scene;
 if(N=="swim"){sim(1.5f);G.goTo(330,120);sim(.8f);}
 else if(N=="aimB"){sim(2.2f);G.goTo(420,150);G.down(200+ox,150+oy);G.move(230+ox,140+oy);sim(.6f);G.move(236+ox,138+oy);}
 else if(N=="charge"||N=="multi"||N=="fly"){sim(2.4f);Fish*f=aji(0);Pt s=toS(f->x,f->y);G.down(s.x,s.y);sim(.62f);if(N!="charge"){G.up(0,0);sim(N=="multi"?.42f:.78f);}}
 else if(N=="ika"){stop();G.d.x=9*48;G.d.y=3.5f*48;sim(.2f);G.goTo(11.2f*48,4.4f*48);sim(1.75f);}
 else if(N=="lowair"){stop();G.d.x=30*48;G.d.y=9.5f*48;G.cargo.push_back({Ika,90,false,false});G.cargo.push_back({Aji,30,false,false});G.cargo.push_back({Tako,120,false,false});G.score=240;sim(.6f);G.air=G.need+5;G.goTo(32*48,9.6f*48);sim(.5f);}
 else if(N=="star"){stop();G.d.x=31.4f*48;G.d.y=9.6f*48;G.air=60;G.cargo.push_back({Ika,90,false,false});G.cargo.push_back({Aji,30,false,false});G.score=120;sim(.6f);Fish*f=nullptr;for(auto&x:G.fish)if(x.kind==Star)f=&x;Pt s=toS(f->x,f->y);G.down(s.x,s.y);sim(1.02f);G.up(0,0);sim(.42f);G.flash=0;}
 else if(N=="tako"){stop();G.d.x=6.9f*48;G.d.y=8.0f*48;sim(2.6f);}
 else if(N=="secret"){stop();G.d.x=4.4f*48;G.d.y=5.5f*48;G.goTo(1.6f*48,5.6f*48);sim(2.0f);}
 else if(N=="beacon"){stop();G.d.x=17.5f*48;G.d.y=3.6f*48;G.air=48;G.goTo(19.3f*48,4.2f*48);sim(1.3f);}
 else if(N=="current"){stop();G.d.x=26.4f*48;G.d.y=6.5f*48;G.cargo.push_back({Star,400,false,false});G.cargo.push_back({Ika,90,false,false});G.score=490;G.toggleReturn();sim(1.6f);}
 else if(N=="result"){for(int v:{30,35,35})G.cargo.push_back({Aji,v,false,false});G.cargo.push_back({Ika,115,false,false});G.cargo.push_back({Star,600,false,false});G.score=815+90;G.shardCount=9;G.bestChain=4;G.time=96;G.state=State::Result;G.endT=9;}
 else if(N=="surface"){stop();G.d.x=EXIT_P.x;G.d.y=60;G.returning=true;sim(1.0f);}
 else if(N=="fly"){}
 int W=SW,H=SH;std::vector<uint16_t> buf;
 if(round){W=v3::RW;H=v3::RH;buf.assign(size_t(W)*H,0);Surface o(buf.data(),W,H,false);v3::drawDiveRound(o,V,G);}
 else{buf.assign(size_t(W)*H,0);Surface s(buf.data(),W,H,false);v3::drawDive(s,V,G);}
 if(round)for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=x+.5f-W/2.f,dy=y+.5f-H/2.f;if(dx*dx+dy*dy>(W/2.f)*(W/2.f))buf[size_t(y)*W+x]=0;}   // 丸い画面の外は無い画素
 FILE*o=fopen(out,"wb");fprintf(o,"P6\n%d %d\n255\n",W,H);
 for(int i=0;i<W*H;i++){uint16_t v=buf[i];uint8_t p3[3]={uint8_t((v>>11)<<3|(v>>13)),uint8_t(((v>>5)&63)<<2|((v>>9)&3)),uint8_t((v&31)<<3|((v>>2)&7))};fwrite(p3,1,3,o);}
 fclose(o);printf("wrote %s scene=%s%s fish=%zu cargo=%zu air=%.0f\n",out,N.c_str(),round?" round":"",G.fish.size(),G.cargo.size(),G.air);return 0;
}
