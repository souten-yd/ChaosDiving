#include "chaos/audio.hpp"
#include <cassert>
#include <cmath>
using namespace chaos;
int main(){
 Sequencer s;assert(!s.music(0).changed);assert(s.select(Track::Harbor,1000));
 auto n=s.music(1000);assert(n.changed&&n.midi==60&&n.duration==200);
 assert(!s.music(1100).changed);assert(!s.select(Track::Harbor,1100));
 assert(s.music(1250).midi==64);assert(s.music(1750).midi==0);
 assert(s.music(5000).midi==60);
 // Late frames skip missed notes, no backlog.
 n=s.music(5799);assert(n.changed&&n.midi==0);assert(!s.music(5799).changed);
 s.trigger(Cue::Capture,6000);assert(s.effect(6000).midi==72);assert(s.effect(6090).midi==79);
 assert(s.effect(6180).midi==84);n=s.effect(6270);assert(n.changed&&n.midi==0);assert(!s.effect(6300).changed);
 s.trigger(Cue::Warning,6400);s.trigger(Cue::Record,6410);assert(s.effect(6410).midi==64);
 s.reset(6500);assert(!s.effect(6500).changed&&!s.music(6500).changed);
 // unsigned millis wrap
 s.select(Track::Dive,0xfffffff0u);assert(s.music(0xfffffff0u).midi==48);assert(s.music(0x167u).changed);
 assert(std::abs(frequency(69)-440.f)<0.1f);
 for(unsigned t=0;t<TrackCount;t++){s.reset(0);s.select(Track(t),0);for(unsigned ms=0;ms<9000;ms+=17){auto q=s.music(ms);if(q.changed&&q.midi)assert(q.midi>=36&&q.midi<=96&&q.duration<=800);}}
}
