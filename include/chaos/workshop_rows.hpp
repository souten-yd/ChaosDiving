// 工房の新しい頁（P4b）の行の中身。CoreS3（src/screens_v3.h）と丸い画面（src/screens_round.h）と触り（src/main.cpp）が同じ表を見る。
// 頁: 2=艇体（潜水艇）／3=艇の部品／4=スーツ／5=衣装（ふつう＋衣装 0〜4）／6=衣装の続き（5〜7）／7=スーツの改良（改良部品 6 つ。持っているかを見せるだけ）。2〜7 は 1 頁 6 行まで（HitBox は gRow6）。
// 決まり（建てる・強くする・着る）は Game（game.hpp）の buildHull・rideHull・upgradePart・upgradeSuit・wear。ここは「いまどう見せるか・押したら何をするか」だけ。
#pragma once
#include "game.hpp"
namespace chaos {
constexpr int WsPages=8,WsRows6=6,WsFirst=2;   // 頁 0・1（装備 9 部品）はスキルツリーへ移った。工房の最初の頁は 2
enum class WsState:uint8_t{None,Unknown,NoSlot,Ready,Short,Own,Ride,Maxed,Worn};   // 行の状態（Unknown=設計図・衣装がまだ手に入っていない＝「？」）
struct WsRow{
 WsState st=WsState::None;int lv=0,mx=0;   // 段（部品・スーツ）
 Need need;bool afford=false;bool showNeed=false;
 int id=0;                                  // 船体の番号・部品の種類・スーツの枠・衣装の番号（255=ふつう）・スーツの改良部品の番号（kSuitParts）
 bool passive=false;                        // 押しても何も起きない行（頁 7: 持っているかを見せるだけ）
};
// 頁 7（スーツの改良）の行 → 改良部品の番号（kSuitParts）。冷却材の被膜・防衛の盾・姿勢制御・核の共鳴器・結晶の照準器・重力の錨（船長の手袋・反響ソナーの兜は頁 4 のスーツの枠）
constexpr int WsSuitPartRows=6;
constexpr int wsSuitPartOf(int row){return row==0?3:row==1?2:row==2?6:row==3?7:row==4?4:5;}
// 衣装の頁（5・6）の行 → 衣装の番号。-1=ふつう（頁 5 の先頭）
constexpr int wsCostumeOf(int page,int row){return page==5?row-1:row+5;}
inline int wsRowCount(int page){return page==2||page==3||page==5||page==7?6:page==6?3:5;}
inline WsRow wsRow(const Game&g,int page,int row){
 WsRow r;
 if(page==2){   // 艇体: 小舟 + 5 つ
  r.id=row;if(row==0){r.st=g.permanent.subHull==0?WsState::Ride:WsState::Own;return r;}
  if(row>=HullCount)return r;
  if(g.hullBuilt(row))r.st=g.permanent.subHull==row?WsState::Ride:WsState::Own;
  else if(!g.hasBlueprint(row))r.st=WsState::Unknown;
  else{r.need=hullDef(row).need;r.showNeed=true;r.afford=g.canPay(r.need);r.st=r.afford?WsState::Ready:WsState::Short;}
 }else if(page==3){   // 部品: 6 枠
  r.id=row;if(row<0||row>=PartKinds)return r;r.lv=g.partTier(row);r.mx=g.partCap();
  if(!g.partFits(row)){r.st=WsState::NoSlot;return r;}
  if(r.lv>=r.mx){r.st=WsState::Maxed;return r;}
  r.need=partNeed(row,r.lv+1);r.showNeed=true;r.afford=g.canPay(r.need);r.st=r.afford?WsState::Ready:WsState::Short;
 }else if(page==4){   // スーツ: 5 枠
  r.id=row;if(row<0||row>=SuitSlots)return r;r.lv=g.suitLevel(row);r.mx=SuitLevels;
  if(g.suitLevel(row)>=SuitLevels){r.st=WsState::Maxed;return r;}
  r.need=suitNeed(row,g.suitLevel(row)+1);r.showNeed=true;r.afford=g.canPay(r.need);r.st=r.afford?WsState::Ready:WsState::Short;
 }else if(page==5||page==6){   // 衣装: 頁 5=ふつう + 衣装 0〜4／頁 6=衣装 5〜7。持っていなければ「？」
  const int ci=wsCostumeOf(page,row);r.id=ci<0?255:ci;
  if(ci<0)r.st=g.permanent.costumeWorn==255?WsState::Worn:WsState::Own;
  else if(ci<CostumeCount&&((g.permanent.costumes>>ci)&1u))r.st=g.permanent.costumeWorn==ci?WsState::Worn:WsState::Own;
  else r.st=WsState::Unknown;
 }else if(page==7){   // スーツの改良: 持っていれば Own（見せるだけ）・無ければ「？」
  if(row<0||row>=WsSuitPartRows)return r;r.id=wsSuitPartOf(row);r.passive=true;
  r.st=(g.permanent.suitParts>>r.id)&1u?WsState::Own:WsState::Unknown;
 }
 return r;
}
// 「押す」ボタンの押したときの働き。戻りは 実行した（保存が要る）か
inline bool wsAct(Game&g,int page,int row){
 const WsRow r=wsRow(g,page,row);
 switch(page){
  case 2:if(r.st==WsState::Ready)return g.buildHull(r.id);if(r.st==WsState::Own)return g.rideHull(r.id);return false;
  case 3:return r.st==WsState::Ready&&g.upgradePart(r.id);
  case 4:return r.st==WsState::Ready&&g.upgradeSuit(r.id);
  case 5:case 6:return r.st==WsState::Own&&g.wear(r.id);
  default:return false;
 }
}
// 見出しの札の名前（pages）
inline const char* wsTitlePlate(int page){static const char*const N[WsPages]={"g_title","g_title","g_tp2","g_tp3","g_tp4","g_tp5","g_tp6","g_tp7"};return N[page<0||page>=WsPages?0:page];}
}
