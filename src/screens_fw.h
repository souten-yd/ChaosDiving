// 潜水以外の新しい画面（src/screens_v3.h・screens2_v3.h・丸い画面は screens_round.h）の firmware 側の結線。CoreS3（320x240）と StopWatch（丸い 466x466）。
// 丸い画面は潜水と同じ 466x466 の面（v3fw::roundBegin）へ描く。面が取れないときは新しい画面をやめ、従来の画面のまま遊ぶ。
// dive_v3.h の後に main.cpp から include される（v2::C の canvas・Store・Presenter を使う）。
// 札・下地（spr_scr.cds・scr_*.cdl）は外の素材。取れないとき ready() が false になり、main.cpp は従来の英字の画面で描く（落ちない）。
// 描く先は潜水と同じ canvas。転送は Presenter（差分）。従来の画面（M5.Display へ直接）へ移るときは legacy() を呼び、戻るとき全面を送り直す。
#pragma once
#include "settings_v3.h"
namespace scrfw {
using namespace engine;
enum class Id:uint8_t{Title,Harbor,Shop,Gear,Chart,Journal,NewFish,
 // 画面の作り直し 2（src/screens2_v3.h）
 Goals,Archive,Lab,Drone,Fishing,Specialty,Forecast,ResultPhase,Summary,StormConfirm,
 Guide,SaveFail,Skills,Settings};   // スキル・経験の結果（WORLD_PLAN 6c）   // 遊び方の案内・保存失敗
struct Z_{
 s3::Ctx ctx;s3::UiState ui;s3::Ui2 u2;v3::View* nv=nullptr;bool tried=false,ok=false,ok2=false,onCanvas=false,title=false;
 bool ttl=false,leavePending=false;   // ttl: 題の札（scr_ttl.cds）だけ揃い、港の札 spr_scr は裏で取っている。leavePending: 題を閉じたいが札を待っている（LOADING）
 const LayerView* bg[s3::BG_N]{};bool bgTried[s3::BG_N]{};uint64_t nfDone=0;int jingleNf=-1;
 // 動く下地（scenefx）。開いている画面 1 枚ぶん（組の番号の表 76,800 バイトを PSRAM に）。取れなければ今までの下地
 chaos::scenefx::State fx;s3::FxCtx fxc;const SpriteSet* fxSpr=nullptr;bool fxSprTried=false;uint32_t fxFail=0,lastFx=0;
};
static Z_ Z;
inline int lastId=-1;inline uint32_t renders=0;   // 最後に送った画面 id と送った回数（試しの命令 t ui）
inline bool onTitle(){return Z.title;}
inline const LayerView* bgOf(int id,void*){
 if(id<0||id>=s3::BG_N)return nullptr;
 if(!Z.bgTried[id]){Z.bgTried[id]=true;Z.bg[id]=v2::C.store.layer(s3::kBgFile[id]);}   // 1 回だけ取る（取れなければ単色の下地）
 return Z.bg[id];
}
// ---- 動く下地（題・港・店・嵐の確認）。画面を開いたとき 1 回 begin し、毎コマ scenefx::draw が下地の代わりに描く
inline void* fxAlloc(size_t n){void*p=heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);return p?p:heap_caps_malloc(n,MALLOC_CAP_8BIT);}
inline void fxFree(void*p){heap_caps_free(p);}
inline int fxSceneFor(int id){using namespace chaos::scenefx;return id==int(Id::Title)?S_TITLE:id==int(Id::Harbor)?S_HARBOR:id==int(Id::Shop)?S_SHOP:id==int(Id::StormConfirm)?S_STORM:id==int(Id::Fishing)?S_FISH:-1;}   // 釣りの沖（空と水平線）も動く下地。窓で上の行だけ描く（fishing_view.h）
inline void fxClose(){Z.ctx.fx=nullptr;chaos::scenefx::end(Z.fx,fxFree);}
// 画面 id を描く前に呼ぶ。動かす画面なら Z.ctx.fx を入れる（毎コマの時刻・天気もここで）。素材や表が取れなければ入れない（今までの下地）
inline void fxPrepare(const chaos::Game&gm,Id id){
 namespace sx=chaos::scenefx;int sc=fxSceneFor(int(id));
 if(sc<0||!(Z.ok||Z.ttl)){fxClose();return;}   // 題の札だけの間も題の下地は動かす   // 動かない画面へ移ったら表を手放す（PSRAM を返す）
 if(Z.fx.id!=sc){
  fxClose();if(Z.fxFail>>sc&1)return;
  const LayerView*L=bgOf(s3::fxBgOf(sc),nullptr);
  if(!L||!sx::begin(Z.fx,sc,*L,fxAlloc)){Z.fxFail|=1u<<sc;Serial.printf("[scenefx] begin failed scene=%d\n",sc);return;}
  if(!Z.fxSprTried){Z.fxSprTried=true;Z.fxSpr=v2::C.store.sprites(sx::kFxPackFile);}
  sx::bindSprites(Z.fx,Z.fxSpr);Serial.printf("[scenefx] scene=%d sprites=%d psram=%lu\n",sc,Z.fx.haveSpr,(unsigned long)ESP.getFreePsram());
 }
 const auto&p=gm.permanent;uint64_t ck=board::clock();auto&e=Z.fxc.env;
 e.minute=sx::minuteOfUtc(ck,chaos::validClock(ck));e.weather=sx::weatherOf(p.day,int(chaos::tide(p)));e.seed=uint32_t(chaos::mix(p.seed^(uint64_t(p.epoch)<<8)^p.day));
 Z.fxc.st=&Z.fx;Z.fxc.tMs=millis();Z.ctx.fx=&Z.fxc;Z.lastFx=Z.fxc.tMs;
}
// 動く下地を描き直す時か（CoreS3 は約 12fps・丸い画面は約 8fps）。動く画面が出ているときだけ true
inline bool fxDue(uint32_t now){return !Z.leavePending&&Z.ctx.fx&&now-Z.lastFx>=(board::round?125u:83u);}
// 潜水へ入る前に、画面の素材（下地・札）を手放す（予算 6MB のため）。持ち手を忘れ、次に画面へ戻ったとき ready() が取り直す
inline void unload(){
 v2::abandonFetch(v2::SF);Z.ttl=Z.leavePending=false;   // 題の札だけの間に潜る（試しの t dive）: 裏の札を手放す。scr_ttl.cds は下の releaseScreens
 fxClose();Z.fxSpr=nullptr;Z.fxSprTried=false;Z.fxFail=0;   // 小さな絵の束 scr_fx.cds は下の releaseScreens で手放す
 Z.ctx.pl=nullptr;Z.ctx.gf=nullptr;for(int i=0;i<s3::BG_N;i++){Z.bg[i]=nullptr;Z.bgTried[i]=false;}
 Z.tried=false;Z.ok=Z.ok2=false;
 residency::releaseScreens(v2::C.store);
}
// 潜水から画面へ戻る（従来の画面へも）: 潜水の素材を手放す
inline void endDive(){v2::leave();v3fw::leave();v3fw::unload();}
inline bool wanted(){return v2::active();}
inline uint32_t failAt=0,retryGap=30000;   // 札が揃わなかった時刻と、次に読み直すまでの間（30 秒から倍々に 8 分まで。揃えば 30 秒へ戻す）
inline bool titleFast=false;   // readyTitle の間だけ true
inline void showLoading(){M5.Display.fillScreen(0);M5.Display.setTextColor(0xFFFF,0);M5.Display.setTextDatum(middle_center);M5.Display.drawString("LOADING...",M5.Display.width()/2,M5.Display.height()/2);M5.Display.setTextDatum(top_left);}
// 素材を 1 回だけ取りに行く。札が揃っていれば true（題の札だけの間は false。題は readyTitle）
inline bool ready(){
 if(!wanted())return false;
 if(!Z.tried){
  if(board::round)showLoading();   // StopWatch は札（約 0.9MB）を Wi-Fi で取る
  Z.tried=true;auto&C=v2::C;if(C.inDive)endDive();   // 潜水の直後は場面が港・結果でも潜水の素材（約 2.4MB）と面が残っている。先に手放さないと spr_scr（2.3MB）の一続きの空きが無い（2026-12-13 StopWatch）
  // 丸い画面: 従来の面（384x342 と写し。潜水の後に roundEnd が空いた所の真ん中へ作り直す）を先に手放し、札（2.3MB）の一続きの空きを作る。
  // 札が取れたら render の roundBegin が 466x466 の面を取る。取れなければ従来の面を作り直す（従来の画面・潜水が使う）
  const bool freeCv=board::round&&!v3fw::D.roundCv&&C.canvas.getBuffer();
  if(board::round)v2::dropMusicNow();   // 潜水の曲が真ん中に残っていると札の一続きの空きが無い（起動後 1 回目の潜水の後に失敗していた）
  if(freeCv){C.pres.settle();C.pres.setMode(edev::PresentMode::Full);C.canvas.deleteSprite();}
  // ずっと残る物（View と spr_ui）を札より先に取る。札の後ろに取ると、潜水の前に札を手放しても跡が後ろの空きとつながらず、潜水の後に札（2.3MB）が入らなかった（2026-12-13 StopWatch の heapmap）
  if(!Z.nv)Z.nv=new v3::View();Z.nv->art.ui=C.store.sprites("spr_ui.cds");Z.nv->art.bind();Z.ctx.nv=Z.nv;Z.ctx.bg=bgOf;
  const size_t lb=heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);{const size_t keep=C.store.keepFreeAll;C.store.keepFreeAll=size_t(64)*1024;
   // 題を先に出す（StopWatch の Wi-Fi の道・2026-12-13）: spr_scr の入れ物を今までと同じ位置に取り、読むのは題を描いた後（kickPlates）。
   // 題の札は小さな束 scr_ttl.cds（約 13KB）から。条件に合わないとき・取れないときは今までどおり spr_scr をここで読む
   if(titleFast&&v2::planFetch(v2::SF,"cdscr","spr_scr.cds",engine::Kind::Sprite)){
    Z.ctx.gf=C.store.sprites(chaos::gfxset::kPack);Z.ctx.pl=C.store.sprites("scr_ttl.cds");Z.ttl=Z.ctx.pl!=nullptr;
    if(!Z.ttl){v2::abandonFetch(v2::SF);Z.ctx.pl=C.store.sprites("spr_scr.cds");}
   }else{Z.ctx.pl=C.store.sprites("spr_scr.cds");if(Z.ctx.pl)Z.ctx.gf=C.store.sprites(chaos::gfxset::kPack);}
   C.store.keepFreeAll=keep;}   // 設定の札（spr_gfx.cds・小さい）は札の直後に。取れなくても港の札が「音」のままになるだけ   // 札は画面に要る物。残す空きを潜水の必須の素材と同じ 64KB に（潜水の後は鳴り終わっていない音が真ん中に残ることがある）
  if(freeCv&&!Z.ctx.pl){v2::makeCanvas(false);if(!C.pres.setMode(edev::PresentMode::DbufDiff))C.pres.setMode(edev::PresentMode::Full);}
  if(Z.ttl){Z.ok=Z.ok2=false;Serial.printf("[screens] title-first ttl=1 psram_largest=%lu before=%lu\n",(unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM),(unsigned long)lb);return false;}
  Z.ok=s3::ready(Z.ctx);Z.ok2=Z.ok&&s3::ready2(Z.ctx);if(Z.ok){failAt=0;retryGap=30000;}else{if(failAt)retryGap=std::min<uint32_t>(retryGap*2,480000);failAt=millis()|1;}   // ok2: 画面の作り直し 2 の札も揃っている（古い素材の組だと false → その画面だけ従来の英字）
  Serial.printf("[screens] plates=%d ui=%d ready=%d ready2=%d heap=%lu psram=%lu psram_largest=%lu before=%lu\n",Z.ctx.pl!=nullptr,Z.nv->art.ui!=nullptr,Z.ok,Z.ok2,(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getFreePsram(),(unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM),(unsigned long)lb);
 }
 return Z.ok;
}
inline bool ready2(){return ready()&&Z.ok2;}
// 起動の題（setup から 1 回）: 題の札だけで題を出せれば true（Z.ttl）。描いたら kickPlates で港の札を裏で読み始め、loop の pump で受け取る
inline bool readyTitle(){titleFast=true;const bool r=ready();titleFast=false;return r||Z.ttl;}
inline void kickPlates(){if(Z.ttl)v2::kickFetch(v2::SF);}
// 港の札を受け取る（loop から毎周。潜水中は呼ばない）。描き直しが要るとき true
inline bool pump(){
 if(!Z.ttl||v2::SF.st<2||v2::SF.st==4)return false;__asm__ __volatile__("memw":::"memory");auto&C=v2::C;auto&F=v2::SF;
 const bool got=F.st==2&&C.store.adopt(F.path,engine::Kind::Sprite,F.buf,F.n);if(F.st!=2)C.store.releaseRaw(F.buf);   // adopt は失敗しても入れ物を手放す
 Serial.printf("[screens] plates bg %s %lu ms\n",got?"ok":"FAIL",(unsigned long)F.ms);F.buf=nullptr;F.st=0;Z.ttl=false;
 if(got){Z.ctx.pl=C.store.sprites("spr_scr.cds");C.store.release("scr_ttl.cds");}else{Z.ctx.pl=nullptr;C.store.release("scr_ttl.cds");}
 Z.ok=s3::ready(Z.ctx);Z.ok2=Z.ok&&s3::ready2(Z.ctx);if(Z.ok){failAt=0;retryGap=30000;}else{failAt=millis()|1;Z.title=false;}   // 取れなければ今の「札が揃わない」と同じ道（従来の画面・間を空けて読み直す）
 const bool leave=Z.leavePending;Z.leavePending=false;if(leave)Z.title=false;
 return leave||!Z.ok;
}
// 題を閉じる操作（触り・キー・設定）。港の札がまだなら LOADING を出して待ち、pump が取り終えたら閉じる。閉じてよければ true
inline bool leaveTitle(){if(!Z.ttl)return true;if(!Z.leavePending){Z.leavePending=true;v2::C.pres.settle();Z.onCanvas=false;showLoading();Serial.println("[screens] title leave: waiting plates");}return false;}
// 題以外を描く前に、まだ港の札を待っていれば取り終えるまで待つ（起動の場面が港でなかったとき・題の外へ場面が動いたとき）
inline void waitPlates(){if(!Z.ttl)return;Z.leavePending=true;v2::C.pres.settle();Z.onCanvas=false;showLoading();while(Z.ttl&&(v2::SF.st==1||v2::SF.st==4)){if(v2::SF.st==4)v2::kickFetch(v2::SF);vTaskDelay(pdMS_TO_TICKS(10));}pump();}
// 札が揃わず従来の画面に落ちたとき（起動の時に ControlDeck が止まっていた・空きが足りなかった）、間を空けて読み直す（30 秒・1 分・2 分…8 分。2.3MB を何度も取りに行かない）。港にいる間だけ main が呼ぶ。読み直したら true（呼び手が描き直す）
// 設定のボタンが押されたときは、待たずに読み直す（従来の画面の間はボタンが効かないため）
inline bool retryNow(){if(!Z.tried||Z.ok||!wanted()||v2::C.inDive)return false;Serial.println("[screens] retry (key)");Z.tried=false;return true;}
inline bool retryFailed(){if(!Z.tried||Z.ok||!failAt||!wanted()||v2::C.inDive||millis()-failAt<retryGap)return false;Serial.println("[screens] retry");Z.tried=false;return true;}
// 従来の画面（M5.Display へ直接）へ移る。転送中の DMA を待ち、次に新しい画面へ戻るときは全面を送り直す
inline void legacy(){Z.ctx.fx=nullptr;Z.onCanvas=false;v2::C.pres.settle();if(board::round&&v3fw::D.roundCv&&!v3fw::D.on)v3fw::roundEnd();}   // 丸い画面: 面を従来の大きさへ戻す（従来の潜水 v2 が使う）
struct ScrProf{uint64_t draw=0,push=0;uint32_t n=0;};inline ScrProf prof;   // 丸い画面の描き（draw）と送り（push）の時間（診断・t scrprof）
// 送る間は音の錠を外す（潜水の v3fw::frame と同じ）。外さないと、題・港の 1 周（描き＋送り 0.1〜0.2 秒）の間 core 0 が混ぜられず、
// 音の待ち行列（2 つ×64ms）が空になって題の曲が割れた（2026-12-14 利用者「タイトルで音割れる」）。試し: t amxpush 0/1
inline bool unlockPush=true;
// 描く直前に音の待ち行列を満たす（loop が錠を持っている間は core 0 が混ぜられない。待ち行列は 64〜128ms 先までなので、
// 描き（題で約 62ms）＋ほかの処理が 64ms を超えると空になり、題の曲が 2 ブロックに 1 回途切れていた。満たしてから描けば 128ms の余裕。2026-12-14）
inline bool prefillAudio=true;
inline void prefill(){auto&C=v2::C;if(prefillAudio&&C.audioReady)C.out.pump(C.mixer,C.pres.perf);}
inline void prefillHook(){chaos::scenefx::midHook=prefillAudio?+[]{prefill();}:nullptr;}
inline void pushUnlocked(){auto&C=v2::C;if(unlockPush)v2::audioUnlock();C.pres.push();if(unlockPush)v2::audioLock();}
inline bool render(const chaos::Game&gm,Id id,int sound,bool speakerOK){
 auto&C=v2::C;C.pres.settle();
 if(C.inDive)endDive();
 if(board::round&&!v3fw::D.roundCv){   // 丸い画面の面（466x466）。取れなければ新しい画面をやめる（以後は従来の画面・触りも従来）
  if(!v3fw::roundBegin()){v3fw::roundEnd();Z.ok=Z.ok2=false;Z.title=false;Serial.println("[screens] round canvas failed -> legacy");return false;}
  Z.onCanvas=false;}
 if(C.pres.mode()==edev::PresentMode::Flip){C.pres.asyncSend=false;if(!C.pres.setMode(edev::PresentMode::Dbuf))C.pres.setMode(edev::PresentMode::Full);}   // 潜水の Flip が残っていたら戻す（この画面は canvas へ描く）
 auto*b=(uint16_t*)C.canvas.getBuffer();if(!b)return false;
 if(!Z.onCanvas){C.pres.invalidate();Z.onCanvas=true;}
 Z.ui.sound=sound;Z.ui.soundOK=speakerOK;fxPrepare(gm,id);
 if(id==Id::NewFish){if(Z.jingleNf!=Z.ui.nfId){Z.jingleNf=Z.ui.nfId;if(sound&&speakerOK)v2::playNamed("sfx_jingle_newfish.cda",.8f,1);}}else Z.jingleNf=-1;   // 新しい魚の画面が出た時に 1 回（同じ画面の再描画では鳴らさない）Surface s(b,v2::cw,v2::ch,true);
 prefillHook();prefill();
 if(board::round){
  Surface s(b,v3::RW,v3::RH,true);const uint32_t tr0=micros();
  switch(id){
   case Id::Title:s3r::drawTitle(s,Z.ctx,gm);break;
   case Id::Harbor:s3r::drawHarbor(s,Z.ctx,gm,Z.ui);break;
   case Id::Shop:s3r::drawShop(s,Z.ctx,gm,Z.ui.shopArm);break;
   case Id::Gear:s3r::drawGear(s,Z.ctx,gm,Z.ui);break;
   case Id::Chart:s3r::drawChart(s,Z.ctx,gm,Z.ui);break;
   case Id::Journal:s3r::drawJournal(s,Z.ctx,gm,Z.ui);break;
   case Id::NewFish:s3r::drawNewFish(s,Z.ctx,Z.ui.nfId);break;
   case Id::Goals:s3r::drawGoals(s,Z.ctx,gm,Z.u2);break;
   case Id::Archive:s3r::drawArchive(s,Z.ctx,gm,Z.u2);break;
   case Id::Lab:s3r::drawLab(s,Z.ctx,gm,Z.u2);break;
   case Id::Drone:s3r::drawDrone(s,Z.ctx,gm,Z.u2);break;
   case Id::Fishing:s3r::drawFishing(s,Z.ctx,gm,Z.u2);break;
   case Id::Specialty:s3r::drawSpecialty(s,Z.ctx,gm);break;
   case Id::Forecast:s3r::drawForecast(s,Z.ctx,gm);break;
   case Id::ResultPhase:s3r::drawResultPhase(s,Z.ctx,gm,Z.u2);break;
   case Id::Summary:s3r::drawSummary(s,Z.ctx,gm);break;
   case Id::StormConfirm:s3r::drawStormConfirm(s,Z.ctx,gm);break;
   case Id::Guide:s3r::drawGuide(s,Z.ctx,Z.u2);break;
   case Id::SaveFail:s3r::drawSaveFail(s,Z.ctx,Z.u2);break;
   case Id::Skills:s3r::drawSkills(s,Z.ctx,gm,Z.u2);break;
   case Id::Settings:s3r::drawSettings(s,Z.ctx,Z.u2);break;
  }
  const uint32_t tr1=micros();lastId=int(id);++renders;pushUnlocked();prof.draw+=tr1-tr0;prof.push+=micros()-tr1;++prof.n;return true;
 }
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
  case Id::StormConfirm:s3::drawStormConfirm(s,Z.ctx,gm);break;
  case Id::Guide:s3::drawGuide(s,Z.ctx,Z.u2);break;
  case Id::SaveFail:s3::drawSaveFail(s,Z.ctx,Z.u2);break;
  case Id::Skills:s3::drawSkills(s,Z.ctx,gm,Z.u2);break;
  case Id::Settings:s3::drawSettings(s,Z.ctx,Z.u2);break;
 }
 lastId=int(id);++renders;pushUnlocked();return true;
}
}

// ---- 潜水の一時停止の上の設定の画面（main の divePaused）。潜水の面へ直に描く（港の札 spr_scr は潜水中は手放してあるので使わない。
//      下地は計算で描く物・数字は潜水中も残る spr_ui（Z.nv）・札は spr_gfx（39KB。開くときに読む）
namespace v3fw {
inline const engine::SpriteSet* pauseGf=nullptr;
inline bool pauseBegin(){
 if(!D.on||!D.g)return false;auto&C=v2::C;
 pauseGf=C.store.sprites(chaos::gfxset::kPack);
 if(!pauseGf||pauseGf->find(chaos::gfxset::kPlSet)<0){Serial.printf("[set] pause: gfx plates missing psram_largest=%lu\n",(unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));pauseGf=nullptr;return false;}
 if(D.keyA)D.g->keyUp(false);if(D.keyB)D.g->keyUp(true);D.keyA=D.keyB=false;   // 押していたキー・指を遊びから外す（止めている間に押しっぱなしにならない）
 if(D.down){D.g->up(D.lx,D.ly);D.down=false;}
 C.pres.settle();return true;}
inline void pauseDraw(const s3::Ui2&u){
 auto&C=v2::C;s3::Ctx dc;dc.nv=scrfw::Z.nv;dc.gf=pauseGf;
 C.pres.settle();C.pres.setCompose(nullptr,nullptr);
 if(board::round){auto*buf=C.pres.drawBuffer();if(!buf)return;Surface out(buf,v3::RW,v3::RH,true);s3r::drawSettings(out,dc,u);}
 else{auto*buf=(uint16_t*)C.canvas.getBuffer();if(!buf)return;Surface out(buf,v2::cw,v2::ch,true);s3::drawSettings(out,dc,u);C.pres.invalidate();}
 scrfw::pushUnlocked();scrfw::lastId=int(scrfw::Id::Settings);++scrfw::renders;}
inline void pauseEnd(uint32_t now){auto&C=v2::C;C.pres.settle();C.pres.invalidate();pauseGf=nullptr;D.last=now;}   // 続きから（止めていた間の時間は進めない）
}
