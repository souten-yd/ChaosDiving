#pragma once
#include <type_traits>
#include "save.hpp"
namespace chaos {
// Non-prefix envelope: a torn prefix of a new record must not decode as an old format.
using JournalV1=std::array<uint8_t,207>;
using JournalV2=std::array<uint8_t,214>;
using JournalV3=std::array<uint8_t,244>;
using JournalV4=std::array<uint8_t,257>;   // V4: 4 + RecordV15(249) + 4。海の記録の前＝海は未踏で読む
using JournalV5=std::array<uint8_t,267>;   // V5: 4 + RecordV16(259) + 4。釣りの残り・素材の前＝海の残りは引き直し・素材と寄せ餌は 0 で読む
using JournalV6=std::array<uint8_t,296>;   // V6: 4 + RecordV17(288) + 4。星船の技術の前＝段 0・時刻 0・釣果 0 で読む
using JournalV7=std::array<uint8_t,321>;   // V7: 4 + RecordV18(313) + 4。スキルの前＝経験 0・スキル 0・星の記憶 0 で読む
using JournalV8=std::array<uint8_t,427>;   // V8: 4 + RecordV19(419) + 4。ダンジョンの前＝海は未踏・衣装なしで読む
using JournalV9=std::array<uint8_t,444>;   // V9: 4 + RecordV20(436) + 4。潜水艇の前＝小舟・部品なし・スーツなしで読む
using JournalV10=std::array<uint8_t,457>;   // V10: 4 + RecordV21(449) + 4。スキルツリーの前＝旧いスキル・工房・釣りの強化の段をツリーへ移して読む（migrateToTree）
using JournalV11=std::array<uint8_t,573>;   // V11: 4 + RecordV22(565) + 4。ダンジョン 8 つの前（記録の上位 8 ビットは未読で読む）
using JournalRecord=std::array<uint8_t,574>;   // V12: 4 + Record(566) + 4。ダンジョン 8 つ（V23）。V3（244）は装備 rig の前＝旧い gear から換算して読む
constexpr uint32_t JournalMagicV1=0x314a4443,JournalMagicV2=0x324a4443,JournalMagicV3=0x334a4443,JournalMagicV4=0x344a4443,JournalMagicV5=0x354a4443,JournalMagicV6=0x364a4443,JournalMagicV7=0x374a4443,JournalMagicV8=0x384a4443,JournalMagicV9=0x394a4443,JournalMagicV10=0x3a4a4443,JournalMagicV11=0x3b4a4443,JournalMagic=0x3c4a4443;
inline JournalRecord encodeJournal(const Campaign&c,uint32_t generation){
 JournalRecord out{};put(out,0,JournalMagic,4);auto payload=encode(c,generation);
 std::copy(payload.begin(),payload.end(),out.begin()+4);
 put(out,570,checksum(out.data(),570),4);return out;
}
template<class R> inline bool decodeBytes(const uint8_t*bytes,size_t n,Campaign&c,uint32_t&g){
 if(n!=R{}.size())return false;R r{};std::copy_n(bytes,n,r.begin());if(!decode(r,c,g))return false;
 if constexpr(!std::is_same<R,Record>::value&&!std::is_same<R,RecordV22>::value)migrateToTree(c);   // V21 以前の保存は、読んだあとスキルツリーへ移す（旧い 9 部品・釣りの木・点→お金）
 return true;
}
inline bool decodeStored(const uint8_t*bytes,size_t n,Campaign&c,uint32_t&g){
 if(!bytes)return false;
 if(n==JournalRecord{}.size()){
  JournalRecord r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagic||get(r,570,4)!=checksum(r.data(),570))return false;
  return decodeBytes<Record>(bytes+4,Record{}.size(),c,g);
 }
 if(n==JournalV11{}.size()){
  JournalV11 r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagicV11||get(r,569,4)!=checksum(r.data(),569))return false;
  return decodeBytes<RecordV22>(bytes+4,RecordV22{}.size(),c,g);
 }
 if(n==JournalV10{}.size()){
  JournalV10 r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagicV10||get(r,453,4)!=checksum(r.data(),453))return false;
  return decodeBytes<RecordV21>(bytes+4,RecordV21{}.size(),c,g);
 }
 if(n==JournalV9{}.size()){
  JournalV9 r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagicV9||get(r,440,4)!=checksum(r.data(),440))return false;
  return decodeBytes<RecordV20>(bytes+4,RecordV20{}.size(),c,g);
 }
 if(n==JournalV8{}.size()){
  JournalV8 r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagicV8||get(r,423,4)!=checksum(r.data(),423))return false;
  return decodeBytes<RecordV19>(bytes+4,RecordV19{}.size(),c,g);
 }
 if(n==JournalV7{}.size()){
  JournalV7 r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagicV7||get(r,317,4)!=checksum(r.data(),317))return false;
  return decodeBytes<RecordV18>(bytes+4,RecordV18{}.size(),c,g);
 }
 if(n==JournalV6{}.size()){
  JournalV6 r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagicV6||get(r,292,4)!=checksum(r.data(),292))return false;
  return decodeBytes<RecordV17>(bytes+4,RecordV17{}.size(),c,g);
 }
 if(n==JournalV5{}.size()){
  JournalV5 r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagicV5||get(r,263,4)!=checksum(r.data(),263))return false;
  return decodeBytes<RecordV16>(bytes+4,RecordV16{}.size(),c,g);
 }
 if(n==JournalV4{}.size()){
  JournalV4 r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagicV4||get(r,253,4)!=checksum(r.data(),253))return false;
  return decodeBytes<RecordV15>(bytes+4,RecordV15{}.size(),c,g);
 }
 if(n==JournalV3{}.size()){
  JournalV3 r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagicV3||get(r,240,4)!=checksum(r.data(),240))return false;
  return decodeBytes<RecordV14>(bytes+4,RecordV14{}.size(),c,g);
 }
 if(n==JournalV2{}.size()){
  JournalV2 r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagicV2||get(r,210,4)!=checksum(r.data(),210))return false;
  return decodeBytes<RecordV13>(bytes+4,RecordV13{}.size(),c,g);
 }
 if(n==JournalV1{}.size()){
  JournalV1 r{};std::copy_n(bytes,n,r.begin());
  if(get(r,0,4)!=JournalMagicV1||get(r,203,4)!=checksum(r.data(),203))return false;
  return decodeBytes<RecordV12>(bytes+4,RecordV12{}.size(),c,g);
 }
 switch(n){
 case 566:return decodeBytes<Record>(bytes,n,c,g);
 case 565:return decodeBytes<RecordV22>(bytes,n,c,g);
 case 449:return decodeBytes<RecordV21>(bytes,n,c,g);
 case 436:return decodeBytes<RecordV20>(bytes,n,c,g);
 case 419:return decodeBytes<RecordV19>(bytes,n,c,g);
 case 313:return decodeBytes<RecordV18>(bytes,n,c,g);
 case 288:return decodeBytes<RecordV17>(bytes,n,c,g);
 case 259:return decodeBytes<RecordV16>(bytes,n,c,g);
 case 249:return decodeBytes<RecordV15>(bytes,n,c,g);
 case 236:return decodeBytes<RecordV14>(bytes,n,c,g);
 case 206:return decodeBytes<RecordV13>(bytes,n,c,g);
 case 199:return decodeBytes<RecordV12>(bytes,n,c,g);
 case 192:return decodeBytes<RecordV11>(bytes,n,c,g);
 case 175:return decodeBytes<RecordV10>(bytes,n,c,g);
 case 170:return decodeBytes<RecordV9>(bytes,n,c,g);
 case 157:return decodeBytes<RecordV8>(bytes,n,c,g);
 case 145:return decodeBytes<RecordV7>(bytes,n,c,g);
 case 140:return decodeBytes<RecordV6>(bytes,n,c,g);
 case 135:return decodeBytes<RecordV5>(bytes,n,c,g);
 case 117:return decodeBytes<RecordV4>(bytes,n,c,g);
 case 106:return decodeBytes<RecordV3>(bytes,n,c,g);
 case 48:return decodeBytes<RecordV2>(bytes,n,c,g);
 case 33:return decodeBytes<LegacyRecord>(bytes,n,c,g);
 default:return false;
 }
}
struct SaveSlot{bool present=false,valid=false;uint32_t generation=0;Campaign campaign{};};
inline SaveSlot inspectSlot(bool present,const uint8_t*data,size_t n){
 SaveSlot s;s.present=present;s.valid=present&&decodeStored(data,n,s.campaign,s.generation);return s;
}
inline bool newer(uint32_t a,uint32_t b){uint32_t delta=a-b;return delta!=0&&delta<0x80000000u;}
enum class LoadState:uint8_t{Fresh,Loaded,Recovered,Blocked};
struct SaveCursor{
 int active=-1;uint32_t generation=0;
 int destination()const{return active==0?1:0;}
 uint32_t next()const{return generation+1;}
 void committed(){active=destination();generation=next();}
};
struct LoadChoice{LoadState state=LoadState::Fresh;SaveCursor cursor{};};
inline LoadChoice chooseSlot(const SaveSlot&a,const SaveSlot&b){
 if(!a.valid&&!b.valid)return {a.present||b.present?LoadState::Blocked:LoadState::Fresh,{}};
 int i=b.valid&&(!a.valid||newer(b.generation,a.generation))?1:0;
 auto&s=i?b:a;auto&other=i?a:b;
 return {other.present&&!other.valid?LoadState::Recovered:LoadState::Loaded,{i,s.generation}};
}
}
