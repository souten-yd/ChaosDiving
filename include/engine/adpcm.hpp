#pragma once
// IMA-ADPCM（標準。ブロックごとに予測値と index を持つので、どのブロックからでも読み始められる＝ループ・シークが軽い）
#include <cstddef>
#include <cstdint>
namespace engine {
namespace ima {
inline constexpr int16_t kStep[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
inline constexpr int8_t kIndex[16]={-1,-1,-1,-1,2,4,6,8,-1,-1,-1,-1,2,4,6,8};
inline int clampIndex(int i){return i<0?0:i>88?88:i;}
inline int16_t clamp16(int v){return v<-32768?-32768:v>32767?32767:int16_t(v);}
struct State{int pred=0,index=0;};
inline int16_t decodeNibble(State&s,unsigned nib){
 int step=kStep[s.index],diff=step>>3;
 if(nib&1)diff+=step>>2;if(nib&2)diff+=step>>1;if(nib&4)diff+=step;
 s.pred=clamp16(nib&8?s.pred-diff:s.pred+diff);s.index=clampIndex(s.index+kIndex[nib]);return int16_t(s.pred);
}
inline unsigned encodeNibble(State&s,int sample){
 int step=kStep[s.index],diff=sample-s.pred;unsigned nib=0;
 if(diff<0){nib=8;diff=-diff;}
 if(diff>=step){nib|=4;diff-=step;}step>>=1;
 if(diff>=step){nib|=2;diff-=step;}step>>=1;
 if(diff>=step)nib|=1;
 decodeNibble(s,nib);return nib; // 復号側と同じ状態を保つ
}
}
// 1 ブロック（blockBytes）を out（spb サンプル）へ。spb=(blockBytes-4)*2+1
inline unsigned adpcmDecodeBlock(const uint8_t*blk,unsigned blockBytes,int16_t*out){
 ima::State s;s.pred=int16_t(blk[0]|(blk[1]<<8));s.index=ima::clampIndex(blk[2]);
 unsigned n=0;out[n++]=int16_t(s.pred);
 for(unsigned i=4;i<blockBytes;i++){out[n++]=ima::decodeNibble(s,blk[i]&15);out[n++]=ima::decodeNibble(s,blk[i]>>4);}
 return n;
}
// 試験・ホスト用の符号化（実機では使わない）。in の先頭 spb サンプルを 1 ブロックへ。足りなければ最後の値で埋める。
inline void adpcmEncodeBlock(const int16_t*in,size_t available,unsigned blockBytes,uint8_t*blk,int indexHint=0){
 unsigned spb=(blockBytes-4)*2+1;ima::State s;s.pred=available?in[0]:0;s.index=indexHint;
 blk[0]=uint8_t(s.pred&255);blk[1]=uint8_t((s.pred>>8)&255);blk[2]=uint8_t(s.index);blk[3]=0;
 auto at=[&](unsigned i)->int{return available?(i<available?in[i]:in[available-1]):0;};
 for(unsigned i=1;i<spb;i+=2){unsigned lo=ima::encodeNibble(s,at(i)),hi=ima::encodeNibble(s,at(i+1));blk[4+(i-1)/2]=uint8_t(lo|(hi<<4));}
}
}
