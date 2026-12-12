#pragma once
#include "game.hpp"
#include <cstddef>
namespace chaos {
using LegacyRecord=std::array<uint8_t,33>;
using RecordV2=std::array<uint8_t,48>;
using RecordV3=std::array<uint8_t,106>;
using RecordV4=std::array<uint8_t,117>;
using RecordV5=std::array<uint8_t,135>;
using RecordV6=std::array<uint8_t,140>;
using RecordV7=std::array<uint8_t,145>;
using RecordV8=std::array<uint8_t,157>;
using RecordV9=std::array<uint8_t,170>;
using RecordV10=std::array<uint8_t,175>;
using RecordV11=std::array<uint8_t,192>;
using RecordV12=std::array<uint8_t,199>;
using RecordV13=std::array<uint8_t,206>;
using RecordV14=std::array<uint8_t,236>;
using RecordV15=std::array<uint8_t,249>;   // V15: 潜水の装備 rig（9 段）を足した
using RecordV16=std::array<uint8_t,259>;   // V16: 海（12 区）の記録（訪れた区・星を捕った区・灯した星灯標・出発点）を足した
using RecordV17=std::array<uint8_t,288>;   // V17: 釣り F2（この海の魚の残り・釣り尽くした記録・素材 4 種・寄せ餌の段）を足した
using RecordV18=std::array<uint8_t,313>;   // V18: 釣り F3（星船の技術の段・ウキの群れが最後に数えた時刻・留守の間の釣果）を足した
using RecordV19=std::array<uint8_t,419>;   // V19: スキル・経験・星の記憶・64bit のお金（インフレ感 6c）を足した
using RecordV20=std::array<uint8_t,436>;   // V20: スペシャルダンジョン（入った・取った宝箱・踏破・衣装・設計図の欠片・スーツの改良部品・読んだ記録）を足した
template<class R> inline void put(R&r,int off,uint64_t v,int n){for(int i=0;i<n;i++)r[off+i]=uint8_t(v>>(8*i));}
template<class R> inline uint64_t get(const R&r,int off,int n){uint64_t v=0;for(int i=0;i<n;i++)v|=uint64_t(r[off+i])<<(8*i);return v;}
inline uint32_t checksum(const uint8_t*p,size_t n){uint32_t crc=0xffffffffu;while(n--){crc^=*p++;for(int i=0;i<8;i++)crc=(crc>>1)^(0xedb88320u & (0u-(crc&1u)));}return ~crc;}
inline RecordV3 encodeV3(const Campaign&c,uint32_t gen){RecordV3 r{};put(r,0,0x33445643,4);put(r,4,gen,4);put(r,8,c.seed,8);put(r,16,c.epoch,4);put(r,20,std::min<uint64_t>(c.coins,0xffffffffu),4);put(r,24,c.best,4);r[28]=c.day;put(r,29,c.beacon,4);for(int i=0;i<4;i++)put(r,33+2*i,c.stock[i],2);r[41]=c.excluded;r[42]=c.discovered;r[43]=c.research;
 r[44]=c.worldVersion;for(int i=0;i<4;i++)r[45+i]=c.gear[i];put(r,49,c.parts,2);put(r,51,c.serial,4);
 const auto&m=c.mission;r[55]=m.active;r[56]=m.mode;r[57]=m.duration;r[58]=m.excluded;r[59]=m.known;put(r,60,m.epoch,4);put(r,64,m.region,4);put(r,68,m.serial,4);put(r,72,m.elapsed,4);put(r,76,m.started,8);put(r,84,m.seed,8);
 r[92]=c.rewardReady;for(int i=0;i<3;i++)r[93+i]=c.pending.fish[i];r[96]=c.pending.parts;r[97]=c.pending.rooms;r[98]=c.pending.obstacle;
 put(r,102,checksum(r.data(),102),4);return r;}
template<class R> inline void common(const R&r,Campaign&c,uint32_t&gen){c=Campaign{};gen=get(r,4,4);c.seed=get(r,8,8);c.epoch=get(r,16,4);c.coins=get(r,20,4);c.best=get(r,24,4);c.day=r[28];}
inline bool decode(const LegacyRecord&r,Campaign&c,uint32_t&gen){if(get(r,0,4)!=0x31445643||get(r,29,4)!=checksum(r.data(),29)||r[28]<1||r[28]>7)return false;common(r,c,gen);c.worldVersion=1;return true;}
template<class R> inline bool extended(const R&r,Campaign&next,uint32_t&n){
 if(r[28]<1||r[28]>7||r[41]>3||r[42]>15||r[43]>1||(!r[43]&&r[41]!=3))return false;
 common(r,next,n);next.beacon=get(r,29,4);if(next.beacon!=0&&(!hasBeacon(next.beacon)||next.beacon>next.best))return false;
 for(int i=0;i<4;i++){next.stock[i]=get(r,33+i*2,2);if(next.stock[i]>999)return false;}next.excluded=r[41];next.discovered=r[42];next.research=r[43];return true;}
inline bool decode(const RecordV2&r,Campaign&c,uint32_t&gen){Campaign next;uint32_t n;if(get(r,0,4)!=0x32445643||get(r,44,4)!=checksum(r.data(),44)||!extended(r,next,n))return false;next.worldVersion=1;next.epochBest=next.beacon;next.speciesSeen=next.discovered;next.signature=next.excluded==0?1:0;c=next;gen=n;return true;}
inline bool decode(const RecordV3&r,Campaign&c,uint32_t&gen){Campaign next;uint32_t n;if(get(r,0,4)!=0x33445643||get(r,102,4)!=checksum(r.data(),102)||!extended(r,next,n)||r[44]<1||r[44]>4||r[55]>1||r[92]>1)return false;
 next.worldVersion=r[44];for(int i=0;i<4;i++){if(r[45+i]>2)return false;next.gear[i]=r[45+i];}next.rig=dive3::rigFromLegacy(next.gear);next.parts=get(r,49,2);next.serial=get(r,51,4);if(next.parts>999)return false;
 auto&m=next.mission;m.active=r[55];m.mode=r[56];m.duration=r[57];m.excluded=r[58];m.known=r[59];m.epoch=get(r,60,4);m.region=get(r,64,4);m.serial=get(r,68,4);m.elapsed=get(r,72,4);m.started=get(r,76,8);m.seed=get(r,84,8);
 if(m.mode>1||m.duration>2||m.excluded>3||m.known>7||m.elapsed>durations[m.duration])return false;
 if(m.active&&(!validClock(m.started)||m.epoch!=next.epoch||!hasBeacon(m.region)||m.region>next.beacon||m.serial!=next.serial||(!m.mode&&!m.known)||r[92]))return false;
 if(m.active)m.clockAnchor=std::min<uint64_t>(ClockMax-1,m.started+m.elapsed);
 next.rewardReady=r[92];for(int i=0;i<3;i++){if(r[93+i]>24)return false;next.pending.fish[i]=r[93+i];}next.pending.parts=r[96];next.pending.rooms=r[97];next.pending.obstacle=r[98];
 if(next.pending.parts>16||next.pending.rooms>8||(next.pending.obstacle>3&&next.pending.obstacle!=255))return false;
 next.epochBest=next.beacon;next.speciesSeen=next.discovered;next.signature=next.excluded==0?1:0;c=next;gen=n;return true;}
inline RecordV4 encodeV4(const Campaign&c,uint32_t gen){
 RecordV4 r{};auto previous=encodeV3(c,gen);std::copy(previous.begin(),previous.end(),r.begin());
 put(r,106,c.biomesSeen,2);put(r,108,c.epochBest,4);r[112]=c.reputation;put(r,113,checksum(r.data(),113),4);return r;
}
inline bool decode(const RecordV4&r,Campaign&c,uint32_t&gen){
 if(get(r,113,4)!=checksum(r.data(),113))return false;
 RecordV3 previous{};std::copy_n(r.begin(),previous.size(),previous.begin());Campaign next;uint32_t n;
 if(!decode(previous,next,n))return false;
 next.biomesSeen=get(r,106,2);next.epochBest=get(r,108,4);next.reputation=r[112];
 if(next.biomesSeen>=4096||next.epochBest<next.beacon||next.epochBest>next.best||next.reputation>30)return false;
 next.speciesSeen=next.discovered;next.signature=next.excluded==0?1:0;c=next;gen=n;return true;
}
inline RecordV5 encodeV5(const Campaign&c,uint32_t gen){
 RecordV5 r{};auto p=encodeV4(c,gen);std::copy(p.begin(),p.end(),r.begin());
 put(r,117,c.speciesSeen&0xffffu,4);for(int i=0;i<4;i++)put(r,121+2*i,c.premium[i],2);
 r[129]=c.signature;r[130]=c.request;put(r,131,checksum(r.data(),131),4);return r;
}
inline bool decode(const RecordV5&r,Campaign&c,uint32_t&gen){
 if(get(r,131,4)!=checksum(r.data(),131))return false;
 RecordV4 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 next.speciesSeen=get(r,117,4);if(next.speciesSeen>=(1u<<LegacySpeciesCount))return false;
 for(int i=0;i<4;i++){next.premium[i]=get(r,121+2*i,2);if(next.premium[i]>next.stock[i])return false;}
 next.signature=r[129];next.request=r[130];if(next.signature>3||next.signature==next.excluded||next.request>2)return false;
 c=next;gen=n;return true;
}
inline RecordV6 encodeV6(const Campaign&c,uint32_t gen){
 RecordV6 r{};auto p=encodeV5(c,gen);std::copy(p.begin(),p.end(),r.begin());r[135]=c.records;put(r,136,checksum(r.data(),136),4);return r;
}
inline bool decode(const RecordV6&r,Campaign&c,uint32_t&gen){
 if(get(r,136,4)!=checksum(r.data(),136)||r[135]>7)return false;
 RecordV5 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;
 if(!decode(p,next,n))return false;next.records=r[135];c=next;gen=n;return true;
}
inline RecordV7 encodeV7(const Campaign&c,uint32_t gen){
 RecordV7 r{};auto p=encodeV6(c,gen);std::copy(p.begin(),p.end(),r.begin());r[140]=c.tech;put(r,141,checksum(r.data(),141),4);return r;
}
inline bool decode(const RecordV7&r,Campaign&c,uint32_t&gen){
 if(get(r,141,4)!=checksum(r.data(),141))return false;
 RecordV6 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;
 if(!decode(p,next,n)||!validTech(r[140],next.records,next.research))return false;
 next.tech=r[140];c=next;gen=n;return true;
}
inline RecordV8 encodeV8(const Campaign&c,uint32_t gen){
 RecordV8 r{};auto p=encodeV7(c,gen);std::copy(p.begin(),p.end(),r.begin());put(r,145,c.speciesSeen,8);put(r,153,checksum(r.data(),153),4);return r;
}
inline bool decode(const RecordV8&r,Campaign&c,uint32_t&gen){
 if(get(r,153,4)!=checksum(r.data(),153))return false;
 RecordV7 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 uint64_t seen=get(r,145,8);if((seen&~SpeciesMask)||(seen&0xffffu)!=next.speciesSeen)return false;
 next.speciesSeen=seen;c=next;gen=n;return true;
}
inline RecordV9 encodeV9(const Campaign&c,uint32_t gen){
 RecordV9 r{};auto p=encodeV8(c,gen);std::copy(p.begin(),p.end(),r.begin());
 for(int i=0;i<SpecialtyCount;i++){put(r,157+i*2,c.specialtyStock[i],2);put(r,161+i*2,c.specialtyPremium[i],2);}
 r[165]=c.specialtyEnabled;put(r,166,checksum(r.data(),166),4);return r;
}
inline bool decode(const RecordV9&r,Campaign&c,uint32_t&gen){
 if(get(r,166,4)!=checksum(r.data(),166)||r[165]>3)return false;
 RecordV8 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 for(int i=0;i<SpecialtyCount;i++){next.specialtyStock[i]=get(r,157+i*2,2);next.specialtyPremium[i]=get(r,161+i*2,2);if(next.specialtyStock[i]>999||next.specialtyPremium[i]>next.specialtyStock[i])return false;}
 next.specialtyEnabled=r[165];c=next;gen=n;return true;
}
inline RecordV10 encodeV10(const Campaign&c,uint32_t gen){
 RecordV10 r{};auto p=encodeV9(c,gen);std::copy(p.begin(),p.end(),r.begin());r[170]=c.fished;put(r,171,checksum(r.data(),171),4);return r;
}
inline bool decode(const RecordV10&r,Campaign&c,uint32_t&gen){
 if(get(r,171,4)!=checksum(r.data(),171)||r[170]>63)return false;
 RecordV9 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n)||(!next.beacon&&(r[170]&56)))return false;
 next.fished=r[170];c=next;gen=n;return true;
}
inline RecordV11 encodeV11(const Campaign&c,uint32_t gen){
 RecordV11 r{};auto p=encodeV10(c,gen);std::copy(p.begin(),p.end(),r.begin());
 const auto&m=c.mission;r[175]=c.droneLevel;r[176]=std::min<uint8_t>(1,m.rules);r[177]=m.level;r[178]=m.biome;r[179]=m.paused;
 put(r,180,m.clockAnchor,8);put(r,188,checksum(r.data(),188),4);return r;
}
inline bool decode(const RecordV11&r,Campaign&c,uint32_t&gen){
 if(get(r,188,4)!=checksum(r.data(),188)||r[175]>2||r[176]>1||r[177]>r[175]||r[178]>=BiomeCount||r[179]>1)return false;
 RecordV10 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 auto&m=next.mission;next.droneLevel=r[175];m.rules=r[176];m.level=r[177];m.biome=r[178];m.paused=r[179];m.clockAnchor=get(r,180,8);
 if((m.clockAnchor&&!validClock(m.clockAnchor))||(!m.active&&(m.rules||m.level||m.biome||m.paused||m.clockAnchor))||(!m.rules&&(m.level||m.biome)))return false;
 c=next;gen=n;return true;
}
inline RecordV12 encodeV12(const Campaign&c,uint32_t gen){
 RecordV12 r{};auto p=encodeV11(c,gen);std::copy(p.begin(),p.end(),r.begin());r[192]=c.droneModules;r[193]=c.mission.rules;r[194]=c.mission.backup;put(r,195,checksum(r.data(),195),4);return r;
}
inline bool decode(const RecordV12&r,Campaign&c,uint32_t&gen){
 if(get(r,195,4)!=checksum(r.data(),195)||r[192]>15||r[193]>2||r[194]>1)return false;
 RecordV11 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 auto&m=next.mission;if(std::min<uint8_t>(1,r[193])!=m.rules||(!m.active&&(r[193]||r[194]))||(r[194]&&(r[193]!=2||!(r[192]&(1u<<m.excluded)))))return false;
 next.droneModules=r[192];m.rules=r[193];m.backup=r[194];c=next;gen=n;return true;
}
inline RecordV13 encodeV13(const Campaign&c,uint32_t gen){
 RecordV13 r{};auto p=encodeV12(c,gen);std::copy(p.begin(),p.end(),r.begin());r[199]=c.relics;put(r,200,c.goalsClaimed,2);put(r,202,checksum(r.data(),202),4);return r;
}
inline bool decode(const RecordV13&r,Campaign&c,uint32_t&gen){
 if(get(r,202,4)!=checksum(r.data(),202)||r[199]>=1u<<RelicCount||(get(r,200,2)&~GoalMask))return false;
 RecordV12 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 next.relics=r[199];next.goalsClaimed=get(r,200,2);
 if(next.goalsClaimed&~goalEligibleMask(next))return false;
 c=next;gen=n;return true;
}
// V14: 釣りの強化の段（糸と針・市場）・釣りのお金・累計（釣りの大改修 F1）。古い保存は段 0・お金 0 で読む
inline RecordV14 encodeV14(const Campaign&c,uint32_t gen){
 RecordV14 r{};auto p=encodeV13(c,gen);std::copy(p.begin(),p.end(),r.begin());r[206]=c.fishLine;r[207]=c.fishMarket;put(r,208,c.fishGold,8);put(r,216,c.fishEarned,8);put(r,224,c.fishCaught,8);put(r,232,checksum(r.data(),232),4);return r;
}
inline bool decode(const RecordV14&r,Campaign&c,uint32_t&gen){
 if(get(r,232,4)!=checksum(r.data(),232)||r[206]>6||r[207]>6)return false;
 RecordV13 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 uint64_t gold=get(r,208,8),earned=get(r,216,8);if(gold>earned)return false;
 next.fishLine=r[206];next.fishMarket=r[207];next.fishGold=gold;next.fishEarned=earned;next.fishCaught=get(r,224,8);c=next;gen=n;return true;
}
// V15: 潜水の装備の段（rig・9 個 1 バイト）。古い保存（V14 以前）は旧い gear[4] から換算した段で読む（rigFromLegacy: フィン→推進・泡発生器→泡の節約・かご→かご・耐圧殻→呼吸器）
inline RecordV15 encodeV15(const Campaign&c,uint32_t gen){
 RecordV15 r{};auto p=encodeV14(c,gen);std::copy(p.begin(),p.end(),r.begin());
 for(int i=0;i<dive3::R_COUNT;i++)r[236+i]=c.rig[size_t(i)];put(r,245,checksum(r.data(),245),4);return r;
}
inline bool decode(const RecordV15&r,Campaign&c,uint32_t&gen){
 if(get(r,245,4)!=checksum(r.data(),245))return false;
 for(int i=0;i<dive3::R_COUNT;i++)if(r[236+i]>dive3::rigMax(i))return false;
 RecordV14 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 for(int i=0;i<dive3::R_COUNT;i++)next.rig[size_t(i)]=r[236+i];c=next;gen=n;return true;
}
// V16: 海（12 区）の記録。訪れた区（12bit）・星を捕った区（12bit・訪れた区の中）・灯した星灯標（bit0〜2＝区 3・6・9。灯した区は訪れている）・次の潜水の出発点（0=港・2/5/8=灯した星灯標）。古い保存（V15 以前）は全部 0＝まだ潜っていない海で読む
inline RecordV16 encodeV16(const Campaign&c,uint32_t gen){
 RecordV16 r{};auto p=encodeV15(c,gen);std::copy(p.begin(),p.end(),r.begin());
 put(r,249,c.seaVisited,2);put(r,251,c.seaStars,2);r[253]=c.seaLamps;r[254]=c.seaStart;put(r,255,checksum(r.data(),255),4);return r;
}
inline bool decode(const RecordV16&r,Campaign&c,uint32_t&gen){
 if(get(r,255,4)!=checksum(r.data(),255))return false;
 const uint64_t visited=get(r,249,2),stars=get(r,251,2);const uint8_t lamps=r[253],start=r[254];
 if(visited>=4096||(stars&~visited)||lamps>=8)return false;
 for(int k=0;k<3;k++)if(((lamps>>k)&1u)&&!((visited>>lampZoneOf(k))&1u))return false;
 if(start>=SeaZones||(start!=0&&!(lampIndexOf(start)>=0&&((lamps>>lampIndexOf(start))&1u))&&!((visited>>start)&1u)))return false;   // 灯した星灯標か、訪れた区（潜水艇 V21 が下ろした区）。潜水艇で下ろせる区かどうかは V21 の decode が確かめる
 RecordV15 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 next.seaVisited=uint16_t(visited);next.seaStars=uint16_t(stars);next.seaLamps=lamps;next.seaStart=start;c=next;gen=n;return true;
}
// V17: 釣りの F2。この海の魚の残り（fishSeaEpoch=有効な海・Total・Left）・この海は釣り尽くした（0/1）・釣り尽くした海の数・称号・素材 4 種・寄せ餌の段。古い保存（V16 以前）は「まだ引いていない海（epoch 不一致→総数を引き直す）・素材 0・寄せ餌 0」で読む
inline RecordV17 encodeV17(const Campaign&c,uint32_t gen){
 RecordV17 r{};auto p=encodeV16(c,gen);std::copy(p.begin(),p.end(),r.begin());
 put(r,259,c.fishSeaEpoch,4);put(r,263,c.fishSeaTotal,4);put(r,267,c.fishSeaLeft,4);r[271]=c.fishSeaCleared;put(r,272,c.fishSeasCleared,2);r[274]=c.fishTitles;
 for(int i=0;i<4;i++)put(r,275+2*i,c.mats[size_t(i)],2);r[283]=c.fishBait;put(r,284,checksum(r.data(),284),4);return r;
}
inline bool decode(const RecordV17&r,Campaign&c,uint32_t&gen){
 if(get(r,284,4)!=checksum(r.data(),284))return false;
 const uint64_t epochTag=get(r,259,4),total=get(r,263,4),left=get(r,267,4),cleared=r[271],seasCleared=get(r,272,2),titles=r[274],bait=r[283];
 if(total>fish2::SeaTotalMax||left>total||cleared>1||titles>1||bait>fish2::MaxLevel||seasCleared<cleared||(cleared&&left!=0)||(titles&&!seasCleared))return false;
 std::array<uint16_t,4> mats{};for(int i=0;i<4;i++){mats[size_t(i)]=uint16_t(get(r,275+2*i,2));if(mats[size_t(i)]>fish2::MatMax)return false;}
 RecordV16 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 next.fishSeaEpoch=uint32_t(epochTag);next.fishSeaTotal=uint32_t(total);next.fishSeaLeft=uint32_t(left);next.fishSeaCleared=uint8_t(cleared);next.fishSeasCleared=uint16_t(seasCleared);next.fishTitles=uint8_t(titles);next.mats=mats;next.fishBait=uint8_t(bait);c=next;gen=n;return true;
}
// V18: 釣りの F3。星船の技術の段（0〜6）・ウキの群れが最後に数えた時刻（機器の時計・秒。0=まだ）・留守の間の釣果（受け取り待ちの匹数とお金）。古い保存（V17 以前）は段 0・時刻 0・釣果 0 で読む。
// 受け取り待ちの釣果はウキの群れ（段 2）を持つときだけある（持たないのに釣果があれば壊れた記録）
inline RecordV18 encodeV18(const Campaign&c,uint32_t gen){
 RecordV18 r{};auto p=encodeV17(c,gen);std::copy(p.begin(),p.end(),r.begin());
 r[288]=c.fishStar;put(r,289,c.fishSeenAt,8);put(r,297,c.fishAwayFish,4);put(r,301,c.fishAwayCoins,8);put(r,309,checksum(r.data(),309),4);return r;
}
inline bool decode(const RecordV18&r,Campaign&c,uint32_t&gen){
 if(get(r,309,4)!=checksum(r.data(),309))return false;
 const uint8_t star=r[288];const uint64_t seen=get(r,289,8),awayFish=get(r,297,4),awayCoins=get(r,301,8);
 if(star>fish2::MaxLevel||(seen&&!validClock(seen))||((awayFish||awayCoins)&&star<2))return false;
 RecordV17 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 next.fishStar=star;next.fishSeenAt=seen;next.fishAwayFish=uint32_t(awayFish);next.fishAwayCoins=awayCoins;c=next;gen=n;return true;
}
// V19: スキル・経験・星の記憶（転生）・64bit のお金（WORLD_PLAN 6c）。
// 313: coins（64bit。V3 の 4 バイトは 0xffffffff で頭打ちの写しとして残し、食い違えば壊れた記録）・321: xp（積み上げ経験）・329: seaEarned（この海の稼ぎ）・337: memories（星の記憶）・341: seasDone・345: respecs・349: skill[sk::SkillCount]（2 バイトずつ）・415: checksum。
// 古い保存（V18 以前）は 経験 0・スキル 0・星の記憶 0・お金は 4 バイトの値のまま で読む。
constexpr int SkillOff=349,RecordEnd=SkillOff+2*sk::legacy::SkillCount;
static_assert(RecordEnd+4==419,"V19 の大きさ（スキルを足したら Record の大きさと journal を直す）");
inline RecordV19 encodeV19(const Campaign&c,uint32_t gen){
 RecordV19 r{};auto p=encodeV18(c,gen);std::copy(p.begin(),p.end(),r.begin());
 put(r,313,c.coins,8);put(r,321,c.xp,8);put(r,329,c.seaEarned,8);put(r,337,c.memories,4);put(r,341,c.seasDone,4);put(r,345,c.respecs,4);
 for(int i=0;i<sk::legacy::SkillCount;i++)put(r,SkillOff+2*i,c.skill[size_t(i)],2);put(r,RecordEnd,checksum(r.data(),RecordEnd),4);return r;
}
inline bool decode(const RecordV19&r,Campaign&c,uint32_t&gen){
 if(get(r,RecordEnd,4)!=checksum(r.data(),RecordEnd))return false;
 const uint64_t coins=get(r,313,8),xp=get(r,321,8),earned=get(r,329,8),memories=get(r,337,4),seas=get(r,341,4),respecs=get(r,345,4);
 if(get(r,20,4)!=std::min<uint64_t>(coins,0xffffffffu)||xp>sk::legacy::xpMax()||memories>sk::MemoryMax||(memories&&!seas))return false;
 sk::legacy::Levels lv{};for(int i=0;i<sk::legacy::SkillCount;i++)lv[size_t(i)]=uint16_t(get(r,SkillOff+2*i,2));
 if(!sk::legacy::validLevels(lv,uint32_t(memories),sk::legacy::levelOf(xp)))return false;
 RecordV18 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 next.coins=coins;next.xp=xp;next.seaEarned=earned;next.memories=uint32_t(memories);next.seasDone=uint32_t(seas);next.respecs=uint32_t(respecs);next.skill=lv;c=next;gen=n;return true;
}
// V20: スペシャルダンジョン（WORLD_PLAN 4・4e）。419: 入ったダンジョン（この海。bit=番号）・420: 取った宝箱（この海。2 バイト）・422: 踏破したダンジョン（永続）・423: 着ている衣装（255=なし）・
// 424: 衣装（2）・426: 設計図の欠片（2）・428: スーツの改良部品（2）・430: 読んだ記録（2）。古い保存（V19 以前）は全部 0 で読む（海は未踏・衣装なし）。
constexpr int DunOff=419,DunEnd=DunOff+13;
static_assert(DunEnd+4==436,"V20 の大きさ（ダンジョンの項目を足したら Record の大きさと journal を直す）");
inline RecordV20 encodeV20(const Campaign&c,uint32_t gen){
 RecordV20 r{};auto p=encodeV19(c,gen);std::copy(p.begin(),p.end(),r.begin());
 r[DunOff]=c.dunEntered;put(r,DunOff+1,c.dunLooted,2);r[DunOff+3]=c.dunCleared;r[DunOff+4]=c.costumeWorn;put(r,DunOff+5,c.costumes,2);put(r,DunOff+7,c.blueprints,2);put(r,DunOff+9,c.suitParts,2);put(r,DunOff+11,c.dunNotes,2);
 put(r,DunEnd,checksum(r.data(),DunEnd),4);return r;
}
inline bool decode(const RecordV20&r,Campaign&c,uint32_t&gen){
 if(get(r,DunEnd,4)!=checksum(r.data(),DunEnd))return false;
 const uint8_t entered=r[DunOff],cleared=r[DunOff+3],worn=r[DunOff+4];const uint64_t looted=get(r,DunOff+1,2),costumes=get(r,DunOff+5,2),bp=get(r,DunOff+7,2),suit=get(r,DunOff+9,2),notes=get(r,DunOff+11,2);
 if(entered>=(1u<<DunLootCount)||cleared>=(1u<<DunLootCount)||looted>=(1ull<<(DunLootCount*2))||costumes>=(1ull<<CostumeCount)||bp>=(1ull<<BlueprintCount)||suit>=(1ull<<SuitPartCount)||notes>=(1ull<<DunNoteCount))return false;
 if(worn!=255&&(worn>=CostumeCount||!((costumes>>worn)&1u)))return false;
 for(int k=0;k<DunLootCount;k++)if(((looted>>(k*2))&1u)&&!((cleared>>k)&1u))return false;   // 最奥の宝を取った海なら、そのダンジョンは踏破している
 if((costumes||bp||suit)&&!cleared)return false;                                              // 看板の報酬は踏破してから
 RecordV19 p{};std::copy_n(r.begin(),p.size(),p.begin());Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 next.dunEntered=entered;next.dunLooted=uint16_t(looted);next.dunCleared=cleared;next.costumeWorn=worn;next.costumes=uint16_t(costumes);next.blueprints=uint16_t(bp);next.suitParts=uint16_t(suit);next.dunNotes=uint16_t(notes);c=next;gen=n;return true;
}
// V21: 潜水艇とスーツ（WORLD_PLAN 4c・4d・8 の P4b）。432: 建造した船体（bit=船体の番号 1〜5）・433: 乗っている船体（0〜5）・434: 部品の段（6 枠・1 バイトずつ 0..3）・440: スーツの段（5 枠・0..3）。
// 古い保存（V20 以前）は船体なし（小舟）・部品 0・スーツ 0 で読む（衣装の着ている番号は V20 から）。
constexpr int SubOff=432,SubEnd=SubOff+13;
static_assert(SubEnd+4==449,"V21 の大きさ（潜水艇の項目を足したら Record の大きさと journal を直す）");
using RecordV21=std::array<uint8_t,449>;
inline RecordV21 encodeV21(const Campaign&c,uint32_t gen){
 RecordV21 r{};auto p=encodeV20(c,gen);std::copy(p.begin(),p.begin()+DunEnd,r.begin());   // V20 の中身（検査の値は取り除く）
 r[SubOff]=c.subBuilt;r[SubOff+1]=c.subHull;for(int i=0;i<PartKinds;i++)r[SubOff+2+i]=c.subParts[size_t(i)];for(int i=0;i<SuitSlots;i++)r[SubOff+8+i]=c.suit[size_t(i)];
 put(r,SubEnd,checksum(r.data(),SubEnd),4);return r;
}
inline bool decode(const RecordV21&r,Campaign&c,uint32_t&gen){
 if(get(r,SubEnd,4)!=checksum(r.data(),SubEnd))return false;
 const uint8_t built=r[SubOff],hull=r[SubOff+1];
 if((built&1u)||built>=(1u<<HullCount)||hull>=HullCount||(hull&&!((built>>hull)&1u)))return false;   // 小舟（0）は常にある。乗る船体は建造済み
 std::array<uint8_t,PartKinds> parts{};std::array<uint8_t,SuitSlots> suit{};
 for(int i=0;i<PartKinds;i++){parts[size_t(i)]=r[SubOff+2+i];if(parts[size_t(i)]>PartTiers)return false;}
 for(int i=0;i<SuitSlots;i++){suit[size_t(i)]=r[SubOff+8+i];if(suit[size_t(i)]>SuitLevels)return false;}
 RecordV20 p{};std::copy_n(r.begin(),DunEnd,p.begin());put(p,DunEnd,checksum(p.data(),DunEnd),4);   // V20 の検査の値を付け直して読む
 Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 for(int h=1;h<HullCount;h++)if(((built>>h)&1u)&&!((next.blueprints>>(h-1))&1u))return false;   // 建てた船体は設計図がある
 next.subBuilt=built;next.subHull=hull;next.subParts=parts;next.suit=suit;
 if(next.seaStart!=0&&!validStart(next,next.seaStart))next.seaStart=uint8_t(deepestLamp(next));   // 出発点は港か灯した星灯標だけ。0.8.x までの「潜水艇が下ろす区」は、灯した最も深い星灯標（無ければ港）へ戻す（保存の形は V22 のまま）
 c=next;gen=n;return true;
}
// V22: スキルツリー（お金で買う 1 枚の地図・WORLD_PLAN 6c 改定・P4d）。445〜: マスの段（skilltree_data.hpp の並び・1 バイトずつ）・551: 検査。
// 本体は V21 と同じ並びで、旧い経験・段・点・振り直し・5 本の木・工房の 9 部品・釣りの強化の段・釣りのお金は 0（釣りの枝の段だけ、ツリーから出した値を写す＝V18 の「留守の釣果はウキの群れがある時だけ」の検査を通すため。読む時は写しとツリーが合っているか確かめる）。
// 古い保存（V21 以前）は読んだ後に migrateToTree が: 工房の 9 部品と釣りの 4 本の木の段を「同じ効果のマスを買った扱い」にし・使っていた点を相当のお金へ戻し・釣りのお金を所持金へ足し・経験と段を捨てる。
constexpr int TreeOff=SubEnd,TreeEnd=TreeOff+sk::NodeCount;
static_assert(TreeEnd+4==565,"V22 の大きさ（マスを足したら Record の大きさと journal を直す。足すのは後ろだけ）");
using RecordV22=std::array<uint8_t,TreeEnd+4>;
// ---- 移行（V21 以前 → ツリー）。効果が同じマスだけを買った扱いにする（親の「分かれ道」は効果の無いマスなので、同じ値のまま）
inline void migrateToTree(Campaign&c){
 sk::Levels t{};sk::setRigLevels(t,c.rig);sk::setFishChains(t,c.fishLine,c.fishMarket,c.fishBait,c.fishStar);sk::grantAncestors(t);
 const int oldLevel=sk::legacy::levelOf(c.xp);
 c.coins=sk::addSat(c.coins,sk::addSat(c.fishGold,sk::legacy::refundCoins(sk::legacy::spent(c.skill),oldLevel)));
 c.tree=t;c.xp=0;c.respecs=0;c.skill={};c.rig={};c.fishLine=c.fishMarket=c.fishBait=c.fishStar=0;c.fishGold=0;
}
inline RecordV22 encodeV22(const Campaign&c,uint32_t gen){
 Campaign t=c;t.xp=0;t.respecs=0;t.skill={};t.rig={};t.fishGold=0;
 const auto fl=sk::computeFx(c.tree).fishLv;t.fishLine=fl.line;t.fishMarket=fl.market;t.fishBait=fl.bait;t.fishStar=fl.star;   // 写し（ツリーから出す）
 if(t.fishEarned<t.fishGold)t.fishEarned=t.fishGold;
 RecordV22 r{};auto p=encodeV21(t,gen);std::copy(p.begin(),p.begin()+SubEnd,r.begin());
 for(int i=0;i<sk::NodeCount;i++)r[size_t(TreeOff+i)]=c.tree[size_t(i)];
 put(r,TreeEnd,checksum(r.data(),TreeEnd),4);return r;
}
inline bool decode(const RecordV22&r,Campaign&c,uint32_t&gen){
 if(get(r,TreeEnd,4)!=checksum(r.data(),TreeEnd))return false;
 RecordV21 p{};std::copy_n(r.begin(),SubEnd,p.begin());put(p,SubEnd,checksum(p.data(),SubEnd),4);   // V21 の検査の値を付け直して読む
 Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 if(next.xp||next.respecs||next.fishGold||next.skill!=sk::legacy::Levels{}||next.rig!=dive3::RigLevels{})return false;   // 旧い項目は V22 では 0
 sk::Levels t{};for(int i=0;i<sk::NodeCount;i++)t[size_t(i)]=r[size_t(TreeOff+i)];
 if(!sk::validLevels(t,sk::Ctx{next.memories,next.biomesSeen,next.blueprints}))return false;
 const auto fl=sk::computeFx(t).fishLv;
 if(next.fishLine!=fl.line||next.fishMarket!=fl.market||next.fishBait!=fl.bait||next.fishStar!=fl.star)return false;
 next.fishLine=next.fishMarket=next.fishBait=next.fishStar=0;next.tree=t;c=next;gen=n;return true;
}
// V23: ダンジョン 8 つ（D6 結晶の書庫・D7 落ちた軌道塔・D8 核への回廊）。読んだ記録が 24 本（8x3）になり、V20 の 2 バイトに入らない。V22 の本体の後ろに 1 バイト（記録の上位 8 ビット）を足す
// 図鑑の特別枠（異星の生き物 4 種・番号 50〜53）は V8 以来 8 バイトの speciesSeen の bit 50〜53（形は変わらない）。V22 以前の保存は記録の上位 8 ビットが 0（未読）で読む
constexpr int NotesHiOff=TreeEnd;
static_assert(NotesHiOff+1+4==566,"V23 の大きさ（足すのは後ろだけ。journal を直す）");
using Record=std::array<uint8_t,NotesHiOff+1+4>;
inline Record encode(const Campaign&c,uint32_t gen){
 Campaign t=c;t.dunNotes&=0xFFFFu;auto p=encodeV22(t,gen);
 Record r{};std::copy(p.begin(),p.begin()+TreeEnd,r.begin());r[NotesHiOff]=uint8_t((c.dunNotes>>16)&0xFFu);
 put(r,NotesHiOff+1,checksum(r.data(),NotesHiOff+1),4);return r;
}
inline bool decode(const Record&r,Campaign&c,uint32_t&gen){
 if(get(r,NotesHiOff+1,4)!=checksum(r.data(),NotesHiOff+1))return false;
 RecordV22 p{};std::copy_n(r.begin(),TreeEnd,p.begin());put(p,TreeEnd,checksum(p.data(),TreeEnd),4);
 Campaign next;uint32_t n;if(!decode(p,next,n))return false;
 if(next.dunNotes>>16)return false;next.dunNotes|=uint32_t(r[NotesHiOff])<<16;
 if(next.dunNotes>=(1u<<DunNoteCount))return false;
 c=next;gen=n;return true;
}
}
