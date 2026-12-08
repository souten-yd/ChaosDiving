#include "chaos/save_journal.hpp"
#include <cassert>
#include <iostream>
using namespace chaos;
int main(){
 Campaign c;c.coins=123;c.parts=8;auto old=encodeJournal(c,10);c.coins=456;auto fresh=encodeJournal(c,11);
 auto a=inspectSlot(true,old.data(),old.size()),b=inspectSlot(true,fresh.data(),fresh.size());
 auto choice=chooseSlot(a,b);assert(choice.state==LoadState::Loaded&&choice.cursor.active==1&&choice.cursor.destination()==0);
 // Every single-bit corruption and every strict truncation of the new record is rejected.
 unsigned flips=0;
 for(unsigned i=0;i<fresh.size();i++)for(unsigned bit=0;bit<8;bit++){
  auto corrupted=fresh;corrupted[i]^=1u<<bit;
  auto bad=inspectSlot(true,corrupted.data(),corrupted.size());assert(!bad.valid);
  auto recovered=chooseSlot(a,bad);assert(recovered.state==LoadState::Recovered&&recovered.cursor.active==0&&recovered.cursor.destination()==1);++flips;
 }
 for(unsigned n=0;n<fresh.size();n++)assert(!inspectSlot(true,fresh.data(),n).valid);
 auto bad=inspectSlot(true,nullptr,0);assert(chooseSlot(bad,bad).state==LoadState::Blocked);
 assert(chooseSlot({},{}).state==LoadState::Fresh);
 // Actual slots, not generation parity, determine the next write.
 auto legacy=encodeV12(c,100);auto mixed=chooseSlot(inspectSlot(true,legacy.data(),legacy.size()),bad);
 assert(mixed.cursor.active==0&&mixed.cursor.destination()==1&&mixed.cursor.next()==101);
 mixed.cursor.committed();assert(mixed.cursor.active==1&&mixed.cursor.generation==101);
 // A/B wraparound, tie and half-range ambiguity have deterministic selection.
 a.generation=0xffffffffu;b.generation=0;assert(chooseSlot(a,b).cursor.active==1);
 b.generation=a.generation;assert(chooseSlot(a,b).cursor.active==0);
 a.generation=0;b.generation=0x80000000u;assert(chooseSlot(a,b).cursor.active==0);
 SaveCursor wrap{1,0xffffffffu};assert(wrap.next()==0);wrap.committed();assert(wrap.generation==0&&wrap.active==0);
 // A failed write/readback leaves the cursor untouched; a fully written record
 // becomes visible at reboot even if its readback failed before the reboot.
 a=inspectSlot(true,old.data(),old.size());b=inspectSlot(true,fresh.data(),fresh.size());
 auto cursor=chooseSlot(a,{}).cursor;assert(cursor.destination()==1);
 assert(chooseSlot(a,b).cursor.generation==11&&cursor.generation==10);
 std::cout<<"journal: "<<flips<<" single-bit corruptions, "<<fresh.size()<<" truncations, slot recovery and wrap checks passed\n";
}
