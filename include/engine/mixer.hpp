#pragma once
// 音のミキサー。音楽 1 本（クロスフェード）＋効果音 6 声を 1 本のモノラルへ混ぜる。M5.Speaker への受け渡しは src/engine_device.h。
// 描画を止めないため、ストリーム読みは StreamBlocks::pump() で少しずつ（loop() から呼ぶ）。render() は読まず、足りなければ無音で待つ（underrun を数える）。
#include <algorithm>
#include <cstdint>
#include <cstring>
#include "adpcm.hpp"
#include "format.hpp"
namespace engine {
class BlockProvider{public:virtual ~BlockProvider()=default;virtual const uint8_t* block(uint32_t idx)=0;};
struct MemBlocks:BlockProvider{
 const uint8_t* data=nullptr;uint32_t blocks=0,blockBytes=0;
 MemBlocks()=default;
 MemBlocks(const uint8_t*d,const ClipInfo&c):data(d+c.dataOff),blocks(c.blocks()),blockBytes(c.blockBytes){}
 const uint8_t* block(uint32_t i)override{return i<blocks?data+size_t(i)*blockBytes:nullptr;}
};
// 素材の読み出し口（実機は launcher::assets、host 試験は偽物）
class Reader{public:virtual ~Reader()=default;virtual bool size(const char*path,uint32_t&n)=0;virtual bool read(const char*path,uint32_t off,void*out,size_t n)=0;
 virtual bool cheapRandomRead()const{return true;}}; // false = Wi-Fi など。ストリームせず先に全部取る
// 先読みの輪（FIFO）。block(idx) が来たら古い物を捨てる。無ければ want を覚え、pump() が読み直す。
class StreamBlocks:public BlockProvider{
 Reader* r_=nullptr;const char* path_=nullptr;ClipInfo ci_;uint8_t* ring_=nullptr;uint32_t* tags_=nullptr;unsigned cap_=0,head_=0,count_=0;int64_t want_=-1;
 uint32_t nextOf(uint32_t t)const{
  uint32_t lastBlock=(ci_.loopEnd?ci_.loopEnd-1:ci_.total-1)/ci_.spb;
  if(t==lastBlock)return ci_.loopEnd?ci_.loopStart/ci_.spb:0xFFFFFFFFu;
  return t+1<ci_.blocks()?t+1:0xFFFFFFFFu;
 }
 public:
 uint32_t readCalls=0,seeks=0,misses=0,errors=0;
 // ring: cap*blockBytes のバイト列、tags: cap 個の u32 を呼び出し側が用意する（PSRAM など）
 void open(Reader*r,const char*path,const ClipInfo&c,uint8_t*ring,uint32_t*tags,unsigned cap){r_=r;path_=path;ci_=c;ring_=ring;tags_=tags;cap_=cap;head_=count_=0;want_=0;readCalls=seeks=misses=errors=0;}
 unsigned buffered()const{return count_;}
 const uint8_t* block(uint32_t idx)override{
  while(count_&&tags_[head_]!=idx){head_=(head_+1)%cap_;--count_;}
  if(!count_){want_=idx;++misses;return nullptr;}
  return ring_+size_t(head_)*ci_.blockBytes;
 }
 // 1 回に最大 maxBlocks ブロックを読み足す。読んだ数を返す。
 unsigned pump(unsigned maxBlocks=8){
  if(!r_||!ring_)return 0;
  unsigned total=0;
  while(total<maxBlocks&&count_<cap_){
   uint32_t idx;
   if(count_==0){if(want_<0)return total;idx=uint32_t(want_);want_=-1;++seeks;}
   else{idx=nextOf(tags_[(head_+count_-1)%cap_]);if(idx==0xFFFFFFFFu)break;}
   // 連続して読める数（物理の輪の端・ファイルの端・ループの端で切る）
   unsigned tail=(head_+count_)%cap_,room=std::min(cap_-count_,cap_-tail),run=1;
   uint32_t lastBlock=(ci_.loopEnd?ci_.loopEnd-1:ci_.total-1)/ci_.spb;
   while(run<room&&total+run<maxBlocks&&idx+run<=lastBlock&&idx+run<ci_.blocks())run++;
   if(!r_->read(path_,ci_.dataOff+idx*ci_.blockBytes,ring_+size_t(tail)*ci_.blockBytes,size_t(run)*ci_.blockBytes)){++errors;want_=idx;return total;}
   ++readCalls;for(unsigned k=0;k<run;k++)tags_[(tail+k)%cap_]=idx+k;count_+=run;total+=run;
  }
  return total;
 }
};
// クリップを読み進める（ループ込み）
class ClipCursor{
 ClipInfo ci_;BlockProvider* bp_=nullptr;int16_t buf_[kMaxSamplesPerBlock];int64_t cur_=-1;uint32_t pos_=0;bool done_=true;
 public:
 uint32_t underruns=0;
 void start(const ClipInfo&c,BlockProvider*bp,uint32_t pos=0){ci_=c;bp_=bp;cur_=-1;pos_=pos;done_=false;underruns=0;}
 bool done()const{return done_;}
 uint32_t position()const{return pos_;}
 const BlockProvider* provider()const{return bp_;}
 size_t read(int16_t*out,size_t n,bool*under=nullptr){
  size_t got=0;if(under)*under=false;
  while(got<n&&!done_){
   uint32_t limit=ci_.loopEnd?ci_.loopEnd:ci_.total;
   if(pos_>=limit){if(ci_.loopEnd)pos_=ci_.loopStart;else{done_=true;break;}}
   uint32_t blk=pos_/ci_.spb,off=pos_%ci_.spb;
   if(int64_t(blk)!=cur_){
    const uint8_t*b=bp_->block(blk);if(!b){++underruns;if(under)*under=true;break;}
    if(ci_.codec==1)adpcmDecodeBlock(b,ci_.blockBytes,buf_);
    else for(unsigned i=0;i<ci_.spb;i++)buf_[i]=int16_t(b[i*2]|(b[i*2+1]<<8));
    cur_=blk;
   }
   size_t take=std::min<size_t>({n-got,size_t(ci_.spb-off),size_t(limit-pos_)});
   std::memcpy(out+got,buf_+off,take*2);got+=take;pos_+=uint32_t(take);
  }
  return got;
 }
};
class Voice{
 static constexpr int kBuf=256;
 ClipCursor cur_;int16_t buf_[kBuf+2];int len_=0,pos_=0;uint32_t step_=65536,frac_=0;int32_t gain_=0,target_=0,delta_=0;bool active_=false,stopAtZero_=false;
 public:
 uint8_t priority=0;uint32_t serial=0;
 bool active()const{return active_;}
 bool uses(const BlockProvider*bp)const{return active_&&cur_.provider()==bp;}
 bool stopping()const{return stopAtZero_;}
 uint32_t underruns()const{return cur_.underruns;}
 void start(const ClipInfo&c,BlockProvider*bp,uint32_t outRate,int32_t gainQ16,uint32_t fadeInMs){
  cur_.start(c,bp);step_=uint32_t((uint64_t(c.rate)<<16)/outRate);frac_=0;len_=pos_=0;active_=true;stopAtZero_=false;
  if(fadeInMs){gain_=0;ramp(gainQ16,fadeInMs,outRate);}else{gain_=target_=gainQ16;delta_=0;}
 }
 void ramp(int32_t targetQ16,uint32_t ms,uint32_t outRate){
  target_=targetQ16;int64_t n=int64_t(ms)*outRate/1000;
  if(n<=0){gain_=target_;delta_=0;return;}
  delta_=int32_t((int64_t(target_)-gain_)/n);if(delta_==0&&target_!=gain_)delta_=target_>gain_?1:-1;
 }
 void fadeOutAndStop(uint32_t ms,uint32_t outRate){ramp(0,ms,outRate);stopAtZero_=true;}
 void stop(){active_=false;}
 int32_t gain()const{return gain_;}
 void setTarget(int32_t q16,uint32_t ms,uint32_t outRate){if(q16!=target_)ramp(q16,ms,outRate);}
 // acc へ加算。underrun のときは残りを無音で待つ。
 void mix(int32_t*acc,size_t n){
  size_t i=0;
  while(i<n&&active_){
   while(pos_+1>=len_){
    int keep=pos_<len_?1:0;int skip=pos_>len_?pos_-len_:0;if(keep)buf_[0]=buf_[pos_];
    bool under=false;int got=int(cur_.read(buf_+keep,kBuf,&under));
    if(skip){if(got<=skip)got=0;else{std::memmove(buf_+keep,buf_+keep+skip,size_t(got-skip)*2);got-=skip;}}
    len_=keep+got;pos_=0;
    if(got==0){if(under)return;active_=false;return;}
   }
   int32_t s=(int32_t(buf_[pos_])*int32_t(65536-frac_)+int32_t(buf_[pos_+1])*int32_t(frac_))>>16;
   acc[i]+=int32_t((int64_t(s)*gain_)>>16);
   if(delta_){gain_+=delta_;if((delta_>0&&gain_>=target_)||(delta_<0&&gain_<=target_)){gain_=target_;delta_=0;}}
   if(stopAtZero_&&gain_==0&&delta_==0){active_=false;break;}
   frac_+=step_;pos_+=int(frac_>>16);frac_&=0xFFFF;++i;
  }
 }
};
struct MixerStats{uint32_t blocks=0,clipped=0,sfxStarted=0,sfxStolen=0,sfxDropped=0,musicUnderruns=0;int peak=0;};
class Mixer{
 public:
 static constexpr int kSfx=6;static constexpr size_t kMaxBlock=2048;
 uint32_t outRate=32000;float master=1.f,musicVol=0.6f,sfxVol=1.f,duckLevel=0.35f;uint32_t duckAttackMs=40,duckReleaseMs=350;
 MixerStats stats;
 void setRate(uint32_t r){outRate=r;}
 // 音楽の切り替え。古い方は oldFadeMs で消え、新しい方は fadeInMs で入る（クロスフェード）
 void playMusic(const ClipInfo&c,BlockProvider*bp,uint32_t fadeInMs=500,uint32_t oldFadeMs=500){
  if(music_[cur_].active())music_[cur_].fadeOutAndStop(oldFadeMs,outRate);
  cur_^=1;music_[cur_].start(c,bp,outRate,0,0);musicFadeMs_=fadeInMs;fresh_=true;
 }
 void stopMusic(uint32_t fadeMs=500){for(auto&v:music_)if(v.active())v.fadeOutAndStop(fadeMs,outRate);}
 void stopMusicNow(){for(auto&v:music_)v.stop();}   // フェードなしで止める（次の mix から曲の素材を読まない。呼ぶ側が音の錠を持つこと）
 bool musicPlaying()const{return music_[0].active()||music_[1].active();}
 // 声の番号（0..kSfx-1）。priority が高いと音楽が下がる（duck）。満杯なら優先度が同じ以下で最も古い声を奪う。奪えなければ -1。
 int playSfx(const ClipInfo&c,BlockProvider*bp,float gain=1.f,uint8_t priority=0){
  int slot=-1;for(int i=0;i<kSfx;i++)if(!sfx_[i].active()){slot=i;break;}
  if(slot<0){uint32_t oldest=0xFFFFFFFFu;for(int i=0;i<kSfx;i++)if(sfx_[i].priority<=priority&&sfx_[i].serial<oldest){oldest=sfx_[i].serial;slot=i;}
   if(slot<0){++stats.sfxDropped;return -1;}++stats.sfxStolen;}
  sfx_[slot].start(c,bp,outRate,q16(gain*sfxVol),0);sfx_[slot].priority=priority;sfx_[slot].serial=++serial_;++stats.sfxStarted;return slot;
 }

 // この読み出し口を鳴らしている声があるか（手放してよいかの確認）
 bool uses(const BlockProvider*bp)const{for(auto&v:music_)if(v.uses(bp))return true;for(auto&v:sfx_)if(v.uses(bp))return true;return false;}
 bool idle()const{return !musicPlaying()&&activeSfx()==0;}
 int activeSfx()const{int n=0;for(auto&v:sfx_)n+=v.active();return n;}
 void render(int16_t*out,size_t n){
  if(n>kMaxBlock)n=kMaxBlock;
  std::memset(acc_,0,n*sizeof(int32_t));
  bool duck=false;for(auto&v:sfx_)if(v.active()&&v.priority>0)duck=true;
  int32_t base=q16(musicVol*(duck?duckLevel:1.f));
  for(int i=0;i<2;i++){
   Voice&v=music_[i];if(!v.active())continue;
   if(i==cur_&&!v.stopping()){if(fresh_){v.ramp(base,musicFadeMs_,outRate);fresh_=false;}else v.setTarget(base,duck?duckAttackMs:duckReleaseMs,outRate);}
   v.mix(acc_,n);
  }
  for(auto&v:sfx_)if(v.active())v.mix(acc_,n);
  int32_t m=q16(master);
  for(size_t i=0;i<n;i++){
   int32_t s=int32_t((int64_t(acc_[i])*m)>>16);int a=s<0?-s:s;if(a>stats.peak)stats.peak=a;
   if(s>32767){s=32767;++stats.clipped;}else if(s<-32768){s=-32768;++stats.clipped;}
   out[i]=int16_t(s);
  }
  ++stats.blocks;stats.musicUnderruns=music_[0].underruns()+music_[1].underruns();
 }
 static int32_t q16(float v){return int32_t(v*65536.f+(v>=0?.5f:-.5f));}
 private:
 Voice music_[2],sfx_[kSfx];int cur_=0;bool fresh_=false;uint32_t musicFadeMs_=0,serial_=0;int32_t acc_[kMaxBlock];
};
}
