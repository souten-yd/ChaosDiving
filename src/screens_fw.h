// 潜水以外の新しい画面（src/screens_v3.h・screens2_v3.h）の firmware 側の結線。CoreS3 だけ（丸い画面は従来のまま）。
// dive_v3.h の後に main.cpp から include される（v2::C の canvas・Store・Presenter を使う）。
// 札・下地（spr_scr.cds・scr_*.cdl）は外の素材。取れないとき ready() が false になり、main.cpp は従来の英字の画面で描く（落ちない）。
// 描く先は潜水と同じ canvas。転送は Presenter（差分）。従来の画面（M5.Display へ直接）へ移るときは legacy() を呼び、戻るとき全面を送り直す。
#pragma once
#include "screens2_v3.h"
namespace scrfw {
using namespace engine;
enum class Id:uint8_t{Title,Harbor,Shop,Gear,Chart,Journal,NewFish,
 // 画面の作り直し 2（src/screens2_v3.h）
 Goals,Archive,Lab,Drone,Fishing,Specialty,Forecast,ResultPhase,Summary,StormConfirm};
struct Z_{
 s3::Ctx ctx;s3::UiState ui;s3::Ui2 u2;v3::View* nv=nullptr;bool tried=false,ok=false,ok2=false,onCanvas=false,title=false;
 const LayerView* bg[s3::BG_N]{};bool bgTried[s3::BG_N]{};uint64_t nfDone=0;int jingleNf=-1;
};
static Z_ Z;
inline bool onTitle(){return Z.title;}
inline const LayerView* bgOf(int id,void*){
 if(id<0||id>=s3::BG_N)return nullptr;
 if(!Z.bgTried[id]){Z.bgTried[id]=true;Z.bg[id]=v2::C.store.layer(s3::kBgFile[id]);}   // 1 回だけ取る（取れなければ単色の下地）
 return Z.bg[id];
}
inline bool wanted(){return !board::round&&v2::active();}
// 素材を 1 回だけ取りに行く。札が揃っていれば true
inline bool ready(){
 if(!wanted())return false;
 if(!Z.tried){
  Z.tried=true;auto&C=v2::C;Z.ctx.pl=C.store.sprites("spr_scr.cds");
  Z.nv=new v3::View();Z.nv->art.ui=C.store.sprites("spr_ui.cds");Z.nv->art.bind();Z.ctx.nv=Z.nv;Z.ctx.bg=bgOf;
  Z.ok=s3::ready(Z.ctx);Z.ok2=Z.ok&&s3::ready2(Z.ctx);   // ok2: 画面の作り直し 2 の札も揃っている（古い素材の組だと false → その画面だけ従来の英字）
  Serial.printf("[screens] plates=%d ui=%d ready=%d ready2=%d heap=%lu psram=%lu\n",Z.ctx.pl!=nullptr,Z.nv->art.ui!=nullptr,Z.ok,Z.ok2,(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getFreePsram());
 }
 return Z.ok;
}
inline bool ready2(){return ready()&&Z.ok2;}
// 従来の画面（M5.Display へ直接）へ移る。転送中の DMA を待ち、次に新しい画面へ戻るときは全面を送り直す
inline void legacy(){Z.onCanvas=false;v2::C.pres.settle();}
inline bool render(const chaos::Game&gm,Id id,int sound,bool speakerOK){
 auto&C=v2::C;C.pres.settle();
 if(C.inDive){v2::leave();v3fw::leave();}
 auto*b=(uint16_t*)C.canvas.getBuffer();if(!b)return false;
 if(!Z.onCanvas){C.pres.invalidate();Z.onCanvas=true;}
 Z.ui.sound=sound;Z.ui.soundOK=speakerOK;
 if(id==Id::NewFish){if(Z.jingleNf!=Z.ui.nfId){Z.jingleNf=Z.ui.nfId;if(sound&&speakerOK)v2::playNamed("sfx_jingle_newfish.cda",.8f,1);}}else Z.jingleNf=-1;   // 新しい魚の画面が出た時に 1 回（同じ画面の再描画では鳴らさない）Surface s(b,v2::cw,v2::ch,true);
 Surface s(b,v2::cw,v2::ch,true);
 switch(id){
  case Id::Title:s3::drawTitle(s,Z.ctx,gm);break;
  case Id::Harbor:s3::drawHarbor(s,Z.ctx,gm,Z.ui);break;
  case Id::Shop:s3::drawShop(s,Z.ctx,gm,Z.ui.shopArm);break;
  case Id::Gear:s3::drawGear(s,Z.ctx,gm,Z.ui);break;
  case Id::Chart:s3::drawChart(s,Z.ctx,gm,Z.ui);break;
  case Id::Journal:s3::drawJournal(s,Z.ctx,gm,Z.ui);break;
  case Id::NewFish:s3::drawNewFish(s,Z.ctx,Z.ui.nfId);break;
  case Id::Goals:s3::drawGoals(s,Z.ctx,gm,Z.u2);break;
  case Id::Archive:s3::drawArchive(s,Z.ctx,gm,Z.u2);break;
  case Id::Lab:s3::drawLab(s,Z.ctx,gm,Z.u2);break;
  case Id::Drone:s3::drawDrone(s,Z.ctx,gm,Z.u2);break;
  case Id::Fishing:s3::drawFishing(s,Z.ctx,gm,Z.u2);break;
  case Id::Specialty:s3::drawSpecialty(s,Z.ctx,gm);break;
  case Id::Forecast:s3::drawForecast(s,Z.ctx,gm);break;
  case Id::ResultPhase:s3::drawResultPhase(s,Z.ctx,gm,Z.u2);break;
  case Id::Summary:s3::drawSummary(s,Z.ctx,gm);break;
  case Id::StormConfirm:s3::drawStormConfirm(s,Z.ctx);break;
 }
 C.pres.push();return true;
}
}
