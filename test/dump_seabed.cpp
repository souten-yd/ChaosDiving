// 海底の生成結果を JSON で書き出す見本用の道具（試験ではない）。tools/render_seabed.py が読んで、地形の tileset で全体図の PNG を作る。
// 使い方: dump_seabed hand | dump_seabed <海のシード...>   （区 0・日 1。各行が 1 つの JSON）
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../include/chaos/dive3.hpp"
using namespace dive3;
static void emit(const char*name,const Seabed&sb,int day){
 printf("{\"name\":\"%s\",\"seed\":%llu,\"layer\":%d,\"exit\":%d,\"rows\":[",name,(unsigned long long)sb.seed,sb.layer,sb.exitCol);
 for(int r=0;r<ROWS;r++){printf("%s\"",r?",":"");for(int c=0;c<COLS;c++)putchar(sb.m[size_t(r)*COLS+size_t(c)]);putchar('"');}
 printf("],\"tiles\":[");for(int i=0;i<COLS*ROWS;i++)printf("%s%d",i?",":"",sb.tiles[size_t(i)]==0xFFFF?-1:int(sb.tiles[size_t(i)]));
 printf("],\"items\":[");bool f=true;
 auto put=[&](const Placed&o){printf("%s{\"k\":%d,\"c\":%.3f,\"r\":%.3f,\"n\":%d,\"w\":%.1f,\"h\":%.1f,\"vx\":%.1f}",f?"":",",int(o.kind),o.c,o.r,o.n,o.w,o.h,o.vx);f=false;};
 for(auto&o:sb.items)put(o);for(auto&o:spawn(sb,defaultBiome(),day))put(o);
 printf("]}\n");
}
int main(int argc,char**argv){
 if(argc>1&&!strcmp(argv[1],"hand")){emit("hand",handmade(),1);return 0;}
 for(int i=1;i<argc;i++){   // <種> か <種>z<区 0..11>（12 区の海のその区。層の帯の絵になる）
  uint64_t sd=strtoull(argv[i],nullptr,10);const char*z=strchr(argv[i],'z');Seabed sb=z?generateSeaZone(sd,atoi(z+1)):generateZone(sd,0);emit(argv[i],sb,1);}
 return 0;
}
