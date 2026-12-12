// 新しい潜水（dive3::Game）の結果を従来の Game（港・売上・図鑑・保存）へ移す。Arduino・M5 に依存しない。
#pragma once
#include <algorithm>
#include "game.hpp"
#include "dive3.hpp"
namespace chaos {
// 潜水の結果を従来の game へ移し、売上へ（finish）。戻りは game.scene==Result。firmware（src/dive_v3.h）と host の試験（test_inflation）が同じ道を使う
// 数の数え方: かごの 1 枠は n 匹ぶん（仲間・爆発・爆雷の束）。ここでは n だけを足す。群れ倍率（Game::earn・lastCatch）は売るとき 1 回だけ掛かる（二重に掛けない）
inline void finishDive3(Game&gm,const dive3::Game&g){
 gm.cargo=0;gm.stars=0;gm.value=0;gm.haul.fill(0);gm.premiumHaul.fill(0);gm.speciesHaul=0;
 for(auto&c:g.cargo){int k=int(c.kind);const int n=std::max(1,c.n);gm.haul[k]=uint8_t(std::min(255,int(gm.haul[k])+n));if(c.perfect&&gm.premiumHaul[k]<255)gm.premiumHaul[k]++;gm.cargo+=n;gm.stars+=(k==3?n:0);gm.value+=price(k)*n;
  if(c.dex)gm.speciesHaul|=speciesBit(unsigned(c.sp<chaos::DiveSpeciesCount&&chaos::species[c.sp].kind==k?c.sp:k));}   // 図鑑は潜水士に映った魚だけ（艇が画面の外で取った魚は載せない）。連なりの海では、バイオームの表で決まった種（biomes.hpp）。種の kind が魚の kind と違うとき（単独の地図）は kind の番号   // 魚の kind は 0 AJI・1 TAI（絵は ika）・2 TAKO・3 STAR（species の 0..3）
 if(!g.rescued)gm.speciesHaul|=uint64_t(g.alienSeen)<<AlienFirst;   // 異星の生き物（図鑑の特別枠）: 近くで見て、無事に帰ったとき
 gm.facilityCoins=uint16_t(std::min(60000,g.shardCount*10+g.secrets*50));   // 星のかけらと隠し部屋（区ごとに 1 つ）は直接の収入
 {auto&p=gm.permanent;   // 海の記録（訪れた区・星を捕った区・灯した星灯標）。海のリセット（嵐の帰還）では finish が全部消す
  p.seaVisited|=g.visitedMask;p.seaStars|=uint16_t(g.starMask&g.visitedMask);
  for(int k=0;k<3;k++)if(g.litNow&(1u<<chaos::lampZoneOf(k)))p.seaLamps|=uint8_t(1u<<k);
  p.seaStart=uint8_t(chaos::startZone(p));}
 {auto&p=gm.permanent;p.dunEntered|=g.dunEnteredNow;gm.dunGrant=chaos::DunGrant{};gm.dunGrantId=-1;   // スペシャルダンジョン: 入った記録は常に・宝と記録は無事に帰ったときだけ（Lost は中の獲物を失う）
  for(int k=0;k<dive3::DUN_COUNT;k++){const auto&r=g.runs[size_t(k)];if(!g.rescued&&(r.lootNow||r.notes)){auto gr=chaos::grantDungeon(p,k,r.lootNow,r.notes);if(gr.chests||gr.first){gm.dunGrant=gr;gm.dunGrantId=k;}}}}
 gm.farthest=uint32_t(g.deepest);gm.finish(false);
 if(g.autoReturned){auto&coins=gm.permanent.coins;coins-=std::min<uint64_t>(coins,std::max<uint64_t>(uint64_t(dive3::autoRepairFee(g.score)),gm.lastValue*15/100));}   // 修理代は売上の 15%（売値が桁で伸びても代償が軽くならない。下限は従来の点数の 15%）   // 自動帰還の修理代（海のリセットはしない＝finish(false)）
}
}
