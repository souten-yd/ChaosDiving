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
 printf("arc: %d/%d\n",checks-fails,checks);return fails?1:0;
}
