#pragma once
#include <cstdint>
#include <cmath>
#include "generated_audio.h"
namespace chaos {
enum class Track:uint8_t {Harbor,Dive,Fishing,Drone,Storm,Sales,Silent};
enum class Cue:uint8_t {Capture,Beacon,Record,Warning,FishCaught,FishMissed,Reward,Unlock,None};
constexpr unsigned TrackCount=6,CueCount=8,TrackBytes=18,CueBytes=5,AudioBytes=TrackCount*TrackBytes+CueCount*CueBytes;
static_assert(sizeof(kAudio)==AudioBytes,"audio size mismatch");
struct SoundNote {bool changed=false;uint8_t midi=0;uint16_t duration=0;};
inline float frequency(uint8_t midi){return 440.f*std::pow(2.f,(int(midi)-69)/12.f);}
class Sequencer {
 const uint8_t* data_;
 Track track_=Track::Silent;Cue cue_=Cue::None;
 uint32_t musicStart_=0,fxStart_=0,lastMusic_=0xffffffffu,lastFx_=0xffffffffu;
 static uint16_t step(const uint8_t*p){return uint16_t(p[0])|(uint16_t(p[1])<<8);}
 static SoundNote at(const uint8_t*p,uint32_t elapsed,unsigned length,bool repeat,uint32_t& last){
  uint16_t ms=step(p);if(ms<80||ms>1000)return {};
  uint32_t i=elapsed/ms;
  if(!repeat&&i>=length){if(last==length)return {};last=length;return {true,0,0};}
  if(i==last)return {};last=i;
  auto n=p[2+i%length];uint16_t remaining=ms-elapsed%ms;
  return {true,n,uint16_t(remaining*4/5)};
 }
 public:
 explicit Sequencer(const uint8_t*data=kAudio):data_(data){}
 bool select(Track t,uint32_t now){if(t==track_)return false;track_=t;musicStart_=now;lastMusic_=0xffffffffu;return true;}
 void trigger(Cue c,uint32_t now){if(c==Cue::None)return;cue_=c;fxStart_=now;lastFx_=0xffffffffu;}
 void reset(uint32_t now){track_=Track::Silent;cue_=Cue::None;musicStart_=fxStart_=now;lastMusic_=lastFx_=0xffffffffu;}
 SoundNote music(uint32_t now){if(track_==Track::Silent)return {};return at(data_+unsigned(track_)*TrackBytes,now-musicStart_,16,true,lastMusic_);}
 SoundNote effect(uint32_t now){if(cue_==Cue::None)return {};auto n=at(data_+TrackCount*TrackBytes+unsigned(cue_)*CueBytes,now-fxStart_,3,false,lastFx_);if(lastFx_==3)cue_=Cue::None;return n;}
};
}
