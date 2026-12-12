// 丸い画面の弧の帯 arcBand（画素の並びを取っておく形）が、元の描き方 arcBandRaw と同じ画素になるか。
// 並びの使い回し・溢れたときの作り直し・半透明（重なった回数だけ混ぜる）・swapped を、ばらばらの引数で確かめる（2026-12-13）
#include "../src/dive3_round.h"
#include <cstdio>
#include <cstring>
#include <vector>
static int fails=0,checks=0;
#define CHECK(c,m) do{checks++;if(!(c)){printf("NG: %s\n",m);fails++;}}while(0)
int main(){
 using namespace v3;
 std::vector<uint16_t> A(RW*RH),B(RW*RH);uint32_t seed=12345;auto rnd=[&](int n){seed=seed*1103515245u+12345u;return int((seed>>8)%uint32_t(n));};
 for(int sw=0;sw<2;sw++){
  for(size_t i=0;i<A.size();i++)A[i]=B[i]=uint16_t(i*2654435761u>>13);
  Surface sa(A.data(),RW,RH,sw!=0),sb(B.data(),RW,RH,sw!=0);
  for(int it=0;it<600;it++){
   const int a0=rnd(360),a1=a0+rnd(150),r0=150+rnd(70),r1=r0+rnd(14);const uint16_t c=uint16_t(rnd(65536));const unsigned al=rnd(3)==0?16u:unsigned(1+rnd(15));
   const int rep=1+rnd(3);for(int k=0;k<rep;k++){arcBand(sa,a0,a1,r0,r1,c,al);arcBandRaw(sb,a0,a1,r0,r1,c,al);}   // 同じ弧を続けて（並びの使い回し）
   if(it%50==49)CHECK(!std::memcmp(A.data(),B.data(),A.size()*2),"arc pixels");
  }
  // 空気の弧と同じ引数（溝・満ち・つや・目盛りの帯・帰還ライン）を何コマも
  for(int f=0;f<200;f++){const int fa=200+(f*7)%139,fn=200+(f*3)%139;
   arcBand(sa,200,339,221,228,0x1234);arcBandRaw(sb,200,339,221,228,0x1234,16);
   arcBand(sa,200,fa,221,228,0x5678);arcBandRaw(sb,200,fa,221,228,0x5678,16);
   arcBand(sa,200,fa,226,228,0xFFFF,7);arcBandRaw(sb,200,fa,226,228,0xFFFF,7);
   for(int s0=200;s0<fn;s0+=7){arcBand(sa,s0,std::min(fn,s0+7),219,230,0x9abc);arcBandRaw(sb,s0,std::min(fn,s0+7),219,230,0x9abc,16);}
   arcBand(sa,fn-1,fn+1,213,237,0x0001);arcBandRaw(sb,fn-1,fn+1,213,237,0x0001,16);}
  CHECK(!std::memcmp(A.data(),B.data(),A.size()*2),"air arc frames");
 }
 // 空気の弧の最終の色（ArcFinal・2026-12-13）: (1) 弧の色は下の絵によらない (2) 取っておいた色で描いた絵は、毎回描いた絵と 1 画素も違わない
 for(int sw=0;sw<2;sw++){
  std::vector<uint16_t> P(RW*RH),Q(RW*RH),R1(RW*RH),R2(RW*RH);
  float fa=1.f,fn=.3f;int warn=0;uint64_t dep=0,cmpBad=0;int hitsBefore=int(gArcFinal.hits);
  for(int f=0;f<400;f++){
   if(rnd(4)==0){fa=std::max(0.f,fa-float(rnd(30))/1000.f);}if(rnd(3)==0)fn=std::min(1.f,std::max(0.f,fn+float(rnd(21)-10)/1000.f));if(rnd(40)==0)warn=rnd(3);
   for(size_t i=0;i<P.size();i++){const uint16_t b=uint16_t(rnd(65536));P[i]=Q[i]=b;R1[i]=uint16_t(rnd(65536));R2[i]=R1[i];}
   Surface sp(P.data(),RW,RH,sw!=0),sq(Q.data(),RW,RH,sw!=0),s1(R1.data(),RW,RH,sw!=0),s2(R2.data(),RW,RH,sw!=0);
   drawAirArcBands(sp,fa,fn,warn,true);drawAirArcBands(sq,fa,fn,warn,false);   // 取っておいた色（と作り直し）と、毎回描く
   if(P!=Q)cmpBad++;
   drawAirArcBands(s1,fa,fn,warn,false);   // 別の下の絵に描いて、取っておいた画素の色が同じか
   for(int i=0;i<gArcFinal.n;i++){const uint32_t p=gArcFinal.pos[i];if(R1[p]!=gArcFinal.colr[i])dep++;}
  }
  CHECK(cmpBad==0,"arc final == uncached");CHECK(dep==0,"arc final independent of background");CHECK(int(gArcFinal.hits)>hitsBefore,"arc final cache hits");
  printf("arcfinal sw=%d: hits=%u builds=%u n=%d bad=%llu dep=%llu\n",sw,gArcFinal.hits,gArcFinal.builds,gArcFinal.n,(unsigned long long)cmpBad,(unsigned long long)dep);
 }
 printf("arc: %d/%d\n",checks-fails,checks);return fails?1:0;
}
