// 潜水画面を engine v2 で描く最小の結線。ゲームの仕組み（game.hpp）には触れず、game の状態を読むだけ。
// main.cpp の static（game・pal・performance・viewport・PerfScope・hudImpl）の後に include する。見た目は仮素材。
// 素材が 1 つも取れなくても、手続きの形（矩形）で動く（予備の道）。
#pragma once
#include "engine_dev.h"
#define SCENE_PERF(name) PerfScope scenePerfTimer(name);
#include "dive_scene.h"
#include "dive_hud.h"
#include "generated_engine.h"
#include "engine/residency.hpp"
namespace v2 {
using namespace engine;
// 面（canvas）= 潜水画面の UI が占める範囲。UI 座標（320x240 の中央が基準）の左上と大きさ
constexpr int cx0=board::round?-32:0,cy0=board::round?-74:0,cw=board::round?384:320,ch=board::round?342:240;
// Cue（Capture,Beacon,Record,Warning,FishCaught,FishMissed,Reward,Unlock）に対応する効果音
// 素材が無い名前は playCue が false を返し、従来のトーンが鳴る（予備に入れていない音は外の道が使えるときだけ鳴る）
static const char* const kSfxNames[8]={"sfx_basket_in.cda","sfx_beacon_chime.cda","sfx_starbubble_resonance.cda","sfx_warn_near.cda","sfx_bubble_wrap.cda","sfx_bubble_miss.cda","sfx_starbubble_first.cda","sfx_beacon_ignite.cda"};
struct Ctx:Scene{
 edev::LauncherReader reader;MemReader builtinMem;Store store;Mixer mixer;edev::AudioOut out;M5Canvas canvas{&M5.Display};edev::Presenter pres; 
 bool enabled=true,ready=false,audioReady=false,inDive=false,canvasInternal=false;
 ClipHandle sfx[8];bool sfxOk[8]{};ClipHandle music;bool musicOk=false;const char* musicName=nullptr;char musicBuf[32]{},musicFail[32]{};residency::Retirer retired;
 int bands=4,bandTail=0,bandHead=0;uint8_t dual=2;uint32_t drawStack=16384;   // dual: 0 = core 1 が描く・1 = 両方のコアが帯を取り合う・2 = core 0 が全部描き core 1 は送る・ゲーム（既定。CoreS3 の実測で最速。シリアル dual N）・drawStack: core 0 の描くタスクのスタック（PSRAM）
   // 潜水を帯ごとに描いて送る本数（既定 3。CoreS3 の実測で 2〜4 本のうち最良。1 = 全画面を描いてから送る。シリアル bands N）・最後の帯の高さ（0 = 等分。細くすると最後の転送の待ちが短い。bandtail T）
 SemaphoreHandle_t amx=nullptr;TaskHandle_t atask=nullptr;   // 音の錠と、core 0 の音のタスク（下の startAudioTask）
};
static Ctx C;
// ---- 音を core 0 で混ぜる（2026-12-12 軽量化）。混ぜる・スピーカーへ渡す（AudioOut::pump）は core 0 のタスク、SD から読むのは今までどおり loop（store.pump）。
// 錠 C.amx: loop() は入口で取り、描く・送る間（v3fw::frame の中）だけ外す。mixer・store・M5.Speaker は錠を持つ側だけが触る。
// 音の待ち行列は 2 ブロック（128ms）あるので、描く・送る間（約 60ms）に混ぜれば途切れない。画面と SD の SPI には触らないので取り合いは無い
inline void audioLock(){if(C.amx)xSemaphoreTakeRecursive(C.amx,portMAX_DELAY);}
inline void audioUnlock(){if(C.amx)xSemaphoreGiveRecursive(C.amx);}
struct AudioGuard{AudioGuard(){audioLock();}~AudioGuard(){audioUnlock();}};
inline void audioTaskBody(void*){for(;;){audioLock();C.out.pump(C.mixer,C.pres.perf);audioUnlock();vTaskDelay(pdMS_TO_TICKS(8));}}
inline void startAudioTask(){
 if(C.atask||!C.audioReady)return;C.amx=xSemaphoreCreateRecursiveMutex();if(!C.amx)return;audioLock();   // setup の残りが終わるまで持つ（setup の最後で外す）
 if(xTaskCreatePinnedToCore(audioTaskBody,"cdaudio",4096,nullptr,5,&C.atask,0)!=pdPASS){C.atask=nullptr;vSemaphoreDelete(C.amx);C.amx=nullptr;}
 Serial.printf("[engine] audio task core0=%d\n",C.atask!=nullptr);
}
// ---- 起動
inline bool makeCanvas(bool internal){
 C.pres.settle();C.canvas.deleteSprite();C.canvas.setColorDepth(16);C.canvas.setPsram(!internal);
 void*p=C.canvas.createSprite(cw,ch);if(!p&&internal){C.canvas.setPsram(true);p=C.canvas.createSprite(cw,ch);internal=false;}
 if(!p)return false;C.canvasInternal=internal;
 C.pres.attach(C.canvas,cw,ch,board::ox()+cx0,board::oy()+cy0);return true;
}
inline void init(chaos::Performance*perf){
 C.pres.perf=perf;
 static_assert(sizeof(EngineFile)==sizeof(BuiltinFile),"layout");
 C.builtinMem=MemReader(reinterpret_cast<const BuiltinFile*>(kEngineFiles),kEngineFileCount);
 C.store.init(&C.reader,&C.builtinMem,edev::psramAllocator(),size_t(6)*1024*1024);C.store.begin();
 C.store.freeFn=[]()->size_t{return heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);};C.store.keepFreeSfx=size_t(640)*1024;C.store.keepFreeAll=size_t(256)*1024;   // 効果音より潜水の本体を先に（12/13: ELF で PSRAM が尽き Game の new が bad_alloc）
 C.audioReady=C.out.begin();M5.Speaker.setChannelVolume(edev::AudioOut::kChannel,255);C.mixer.outRate=edev::AudioOut::kRate;
 for(int i=0;i<8;i++)C.sfxOk[i]=C.store.clip(kSfxNames[i],C.sfx[i]);
 if(C.canvas.getBuffer()){C.ready=true;C.pres.attach(C.canvas,cw,ch,board::ox()+cx0,board::oy()+cy0);}   // reserveCanvas で先に取った面を使う
 else{size_t need=size_t(cw)*ch*2;bool internal=!board::round&&heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)>=need+90*1024;
  C.ready=makeCanvas(internal);}
 if(C.ready&&!C.pres.setMode(edev::PresentMode::DbufDiff))C.pres.setMode(edev::PresentMode::Full);
 Serial.printf("[engine] canvas=%s %dx%d ready=%d present=%s store=%s pack=v%lu sfx=%d%d%d%d\n",C.canvasInternal?"internal":"psram",cw,ch,C.ready,edev::presentName(C.pres.mode()),C.store.externalManifest()?"external":"builtin",(unsigned long)C.store.packVersion(),C.sfxOk[0],C.sfxOk[1],C.sfxOk[3],C.sfxOk[5]);
}
// 描く面を起動の最初（Wi-Fi・音の箱が内蔵 RAM を細切れにする前）に内蔵 RAM へ取る。PSRAM の面より描くのが速い（軽量化・2026-12-12）。
// 取れなければ何もしない（init が従来どおり PSRAM に取る）。残す余裕は Wi-Fi と音の分（実測で起動後に約 60KB を使う）
inline void reserveCanvas(){
 if(board::round||C.canvas.getBuffer())return;
 {uint32_t n=0;if(!launcher::assets::size("terrain.cdl",n)||launcher::assets::lastRoute()!=0)return;}   // 素材が SD から取れるときだけ（SD が無い＝Wi-Fi で取るので、その分の内蔵 RAM を残す・従来どおり）。launcher::assets::begin の後に呼ぶ
 const size_t need=size_t(cw)*ch*2;
 if(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<need+16*1024)return;
 C.canvas.setColorDepth(16);C.canvas.setPsram(false);if(C.canvas.createSprite(cw,ch))C.canvasInternal=true;
 Serial.printf("[engine] reserve canvas internal=%d largest_after=%u free_internal=%u\n",C.canvasInternal,unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)));
}
bool active(){return C.enabled&&C.ready;}
// ---- 場面の始まり・終わり
inline void enter(const chaos::Game&g,const chaos::Viewport&vp){
 C.pres.settle();
 C.main=C.store.sprites("spr_main.cds");C.fx=C.store.sprites("spr_fx.cds");C.far=C.store.layer("bg_far.cdl");C.mid=C.store.layer("bg_mid.cdl");C.tiles=C.store.layer("tiles.cdl");
 C.wide=C.store.layer(board::round?"bg_wide_r.cdl":"bg_wide.cdl");   // 面（CoreS3 320x240・StopWatch 384x342）に合わせて作った固定の背景
 C.dv=C.store.sprites("spr_diver.cds");C.fh=C.store.sprites("spr_fish.cds");C.pr=C.store.sprites("spr_props.cds");C.hz=C.store.sprites("spr_hazard.cds");
 for(auto&r:C.move)r=Ref{};for(auto&r:C.fish)r=Ref{};C.idGlow=-1;C.curMove=Move::Idle;C.hitUntil=0;C.lastRow=-1;C.movingUp=false;
 for(int i=0;i<int(Move::Count);i++)C.move[i]=findSprite(C,kMoveNames[i]);
 // 魚の種類 0..3 = AJI・TAI・TAKO・STAR。TAI の絵は無いので ika で代用
 const char*fn[4]={"fish_aji","fish_ika","fish_tako","fish_star"};for(int i=0;i<4;i++)C.fish[i]=findSprite(C,fn[i]);
 {const char*hn[12]={"","hz_kelp","hz_debris","hz_crystal","hz_ice","hz_vent","hz_crack","hz_urchin","hz_magnet","hz_duct","hz_depth","hz_core"};
  for(int i=0;i<12;i++)C.hzBiome[i]=hn[i][0]?findSprite(C,hn[i]):Ref{};C.hzCur[0]=findSprite(C,"hz_current1");C.hzCur[1]=findSprite(C,"hz_current2");}
 C.uki=findSprite(C,"uki");C.beaconOff=findSprite(C,"beacon_off");C.beaconOn=findSprite(C,"beacon_on");C.bubbleRing=findSprite(C,"bubble_ring");C.holo=findSprite(C,"holo_sign");
 if(C.fx)C.idGlow=C.fx->find("glow");
 C.vx=0;C.vy=0;C.vw=cw;C.vh=ch;   // 潜水の絵は面の全面（重ね表示は dive_hud.h）。vp は旧描画の視野で、ここでは使わない
 C.cam.minX=0;C.cam.minY=0;C.cam.maxX=float(chaos::W*kCell-C.vw);C.cam.maxY=float(chaos::H*kCell-C.vh);C.cam.smoothTime=0.16f;C.cam.lookahead=float(S(10));
 C.lastPos=-1;C.lastRegion=0xFFFFFFFFu;C.lastAnchor=0xFFFFFFFFu;C.pool.clear();C.pool.rng=Rng(uint32_t(g.region)*2654435761u+1);
 C.inDive=true;C.last=millis();
 if(auto*b=(uint16_t*)C.canvas.getBuffer()){Surface s(b,cw,ch,true);fillRect(s,s.bounds(),pal[11]);}
 C.pres.invalidate();C.tr.start(Wipe::Fade,0,350,0);
}
inline void leave(){C.inDive=false;C.pres.settle();}
// 従来の潜水の素材を手放す前に、持ち手（組・層・絵の参照）を忘れる。潜水の外でこれらは使われない
inline void forgetLegacy(){C.main=C.fx=C.dv=C.fh=C.pr=C.hz=nullptr;C.far=C.mid=C.tiles=C.wide=nullptr;for(auto&r:C.move)r=Ref{};for(auto&r:C.fish)r=Ref{};for(auto&r:C.hzBiome)r=Ref{};for(auto&r:C.hzCur)r=Ref{};C.uki=C.beaconOff=C.beaconOn=C.bubbleRing=C.holo=Ref{};C.idGlow=-1;}
// ---- 1 フレーム: 状態・合成（dive_scene.h）→ HUD → 転送
inline void frame(uint32_t now,const chaos::Game&g,bool&facingLeft,unsigned visual){
 PerfScope total(Draw);
 if(!C.pres.overlaps())C.pres.settle();
 auto*buf=(uint16_t*)C.canvas.getBuffer();if(!buf)return;
 Surface full(buf,cw,ch,true);
 uint32_t dtMs=sceneFrame(C,full,now,g,facingLeft,visual);
 // 4. 丸い画面の外は描かない → 重ね表示（毎フレーム。世界が変わると差分に出るので、表示の下の絵が変わっても崩れない）→ 画面切り替えの覆い
 if(board::round)maskRound(full,M5.Display.width()/2-C.pres.screenX(),M5.Display.height()/2-C.pres.screenY(),228);
 HudModel hm=hudModel(g);drawHud(full,hm,board::round,now);
 if(board::round)airArc(full,M5.Display.width()/2-C.pres.screenX(),M5.Display.height()/2-C.pres.screenY(),hm,now);
 hudToCanvas();   // 丸い画面で canvas の外の弧の点だけ画面へ直接
 C.tr.update(dtMs);C.tr.draw(full);
 C.pres.push();
}
// 戻る印の触る場所（UI 座標。指の太さぶん 4px 広げる）
inline chaos::HitBox returnHit(){Rect r=returnRect(board::round);return chaos::HitBox{r.x+cx0-4,r.y+cy0-4,r.w+8,r.h+8};}
// タッチ: 画面の (x,y)（UI 座標）→ 世界のセル。円滑なカメラの今の位置で当てる
inline int cellAt(int x,int y){
 int lx=x-cx0,ly=y-cy0;if(lx<0||ly<0||lx>=C.vw||ly>=C.vh)return -1;
 int wx=lx+C.camX,wy=ly+C.camY;int c=wx/kCell,r=wy/kCell;if(c<0||r<0||c>=chaos::W||r>=chaos::H)return -1;return r*chaos::W+c;
}
// ---- 音
bool playCue(chaos::Cue c){
 unsigned i=unsigned(c);if(i>=8||!C.audioReady||!C.sfxOk[i])return false;
 C.mixer.playSfx(C.sfx[i].info,C.sfx[i].blocks,1.f,c==chaos::Cue::Warning?1:0);return true;
}
// 場面ごとの音楽。want = 曲の名前（"bgm_harbor_day" など。pack の bgm_<名前>.cda）・nullptr = 鳴らさない（今の曲は消える）。
// 戻りは engine の音楽が鳴っている（または消えかけ）なら true＝古い音のトーンは黙る。曲が取れないとき（外の素材が無い）は false＝従来のトーンへ戻る。
// 切り替えはクロスフェード（Mixer が 2 本を重ねて、古い方を消す）。取れなかった名前は覚えて、毎ループ取りに行かない
// 今の曲を手放し待ちへ（鳴り終えたら audioTick が手放す）
inline void retireCurrent(){if(!C.musicName)return;char f[40];snprintf(f,sizeof f,"%s.cda",C.musicName);C.retired.retire(C.store,f);}
// 今の曲（と消えかけの曲）をすぐ止めて手放す。大きな素材の一続きの空きを作るため（丸い画面: 潜水の曲 408KB が PSRAM の真ん中に残ると港の札 2.3MB が入らない・2026-12-13）。
// 音の錠を持って呼ぶこと（loop の中）。次の場面の曲は musicTick が読み直す
// ---- 曲を裏のタスクで取る（2026-12-14）。Wi-Fi の道では曲（約 410KB）を丸ごと取る。loop の中で取ると 0.2〜0.7 秒 loop が止まり、
// その間 loop が音の錠を持ったままなので core 0 が混ぜられず、音が止まっていた。裏（core 1・loop と同じ優先度）で入れ物へ読み、照合まで済ませる。
// loop は前の曲を鳴らし続け、取れたら adopt して切り替える。Store のほかの物には裏は触らない（読み口だけ。読み口は edev::readerMx で 1 本ずつ）
// 裏で取る入れ物（曲は MF・ダンジョンの壁の絵は TF。2026-12-14 から 2 つ。読み口の錠で 1 本ずつ読む）
struct MusicFetch{TaskHandle_t task=nullptr;bool failed=false;volatile uint8_t st=0;/*0 空き・1 取っている・2 取れた・3 だめ・4 入れ物だけ取った（kickFetch で 1 へ）*/char path[40]{};uint8_t*buf=nullptr;uint32_t n=0,crc=0,t0=0,ms=0;};
inline MusicFetch MF,TF,SF;   // SF: 港・題の札 spr_scr（題を先に出すとき。screens_fw.h の readyTitle）
inline int fetchMode=1;   // 裏で取るタスクの形（試し: fetchmode N）。0 = core 1・譲らない／1 = core 1・Wi-Fi の受け取りの 4KB ごとに 1 tick 譲る／2 = core 0
inline void musicFetchBody(void*arg){MusicFetch&F=*static_cast<MusicFetch*>(arg);
 for(;;){ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
  // SD・本体: 32KB ずつ読む（読み口の錠は 1 回の read の間だけ持つ。合間に loop がほかの素材を読める）。
  // Wi-Fi: 32KB ごとに 1 回の HTTP の取り寄せになり、港では 1 回 70〜714ms かかって 410KB に 7〜9 秒かかった（0.9.19 StopWatch）。最初の 32KB で道を見て、Wi-Fi なら残りを 1 回で取る
  bool ok=F.buf&&C.store.reader();bool http=false;
  for(uint32_t off=0;ok&&off<F.n;){uint32_t k=std::min<uint32_t>(32768u,F.n-off);if(http)k=F.n-off;
   {edev::ReaderGuard g;launcher::assets::setYieldTask(fetchMode==1?xTaskGetCurrentTaskHandle():nullptr);ok=C.store.reader()->read(F.path,off,F.buf+off,k);launcher::assets::setYieldTask(nullptr);if(off==0)http=launcher::assets::lastRoute()==1;}   // 錠は再帰なので、読んだ道を同じ錠の中で見る
   off+=k;taskYIELD();}
  ok=ok&&engine::crc32(F.buf,F.n)==F.crc;
  F.ms=millis()-F.t0;__asm__ __volatile__("memw":::"memory");F.st=ok?2:3;}
}
inline bool startFetchTask(MusicFetch&F,const char*name,UBaseType_t prio=1,int core=-1){
 if(F.task)return true;if(F.failed)return false;edev::readerLockInit();if(!edev::readerMx){F.failed=true;return false;}
 const uint32_t ss=8192;
 StaticTask_t*tcb=(StaticTask_t*)heap_caps_malloc(sizeof(StaticTask_t),MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);   // 管理の部分は内蔵 RAM（ELF の static は PSRAM で FreeRTOS が止める）。タスクは消さないので 1 回だけ取る
 StackType_t*stk=(StackType_t*)heap_caps_malloc(ss,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 if(tcb&&stk)F.task=xTaskCreateStaticPinnedToCore(musicFetchBody,name,ss,&F,prio,stk,tcb,core>=0?core:(fetchMode==2?0:1));
 if(!F.task){F.failed=true;if(tcb)heap_caps_free(tcb);if(stk)heap_caps_free(stk);}Serial.printf("[engine] %s fetch task=%d\n",name,F.task!=nullptr);return F.task!=nullptr;
}
inline bool startMusicFetch(){return startFetchTask(MF,"cdmusic");}
// 裏で取り始める（loop から）。fetchPlan が通り、入れ物が取れたら true
inline bool beginFetch(MusicFetch&F,const char*name,const char*path,engine::Kind kind,UBaseType_t prio=1){
 // SD・本体の道（安い読み口）では裏で読まない: CoreS3 の SD は画面と同じ SPI で、読む前の SdSource::quiesce（M5.Display.endWrite）を裏のタスクが呼ぶと、表の持つ SPI の錠を裏が返して落ちる（2026-12-13 0.9.21・0.9.22 CoreS3 で潜水中に assert xTaskPriorityDisinherit）。表で読む（0.9.20 までと同じ）
 // Wi-Fi の道でも、SD のある機器は取った物を SD へ書き戻す（shim の chain.sink）ので同じく落ちうる。SD のある機器（CoreS3＝丸くない画面）では裏で取らない
 if(!board::round||(C.store.reader()&&C.store.reader()->cheapRandomRead()))return false;
 if(F.st)return false;uint32_t n=0,crc=0;if(C.store.holds(path)||!C.store.fetchPlan(path,kind,n,crc)||!startFetchTask(F,name,prio))return false;
 uint8_t*b=(uint8_t*)C.store.allocRaw(n);if(!b)return false;
 std::strncpy(F.path,path,sizeof F.path-1);F.buf=b;F.n=n;F.crc=crc;F.t0=millis();__asm__ __volatile__("memw":::"memory");F.st=1;xTaskNotifyGive(F.task);return true;
}
// 入れ物だけ先に取る（st=4。読み始めは kickFetch）。港の札 spr_scr を、今までと同じ PSRAM の位置に取ってから題を描くため（2026-12-13）。
// 門は beginFetch と同じ（丸い画面・安くない読み口）に、shim の backgroundSafe（SD へ書き戻さない）を足す
inline bool planFetch(MusicFetch&F,const char*name,const char*path,engine::Kind kind,UBaseType_t prio=1){
 if(!board::round||!launcher::assets::backgroundSafe()||(C.store.reader()&&C.store.reader()->cheapRandomRead()))return false;
 if(F.st)return false;uint32_t n=0,crc=0;if(C.store.holds(path)||!C.store.fetchPlan(path,kind,n,crc)||!startFetchTask(F,name,prio,0))return false;   // core 0 で取る（core 1 だと題の描きと取り合い、loop の 1 周が最大 0.81 秒に延びて短い押しを取りこぼした。core 0 で 0.2 秒・2026-12-14 StopWatch）
 uint8_t*b=(uint8_t*)C.store.allocRaw(n);if(!b)return false;
 std::strncpy(F.path,path,sizeof F.path-1);F.buf=b;F.n=n;F.crc=crc;__asm__ __volatile__("memw":::"memory");F.st=4;return true;
}
inline void kickFetch(MusicFetch&F){if(F.st!=4)return;F.t0=millis();__asm__ __volatile__("memw":::"memory");F.st=1;xTaskNotifyGive(F.task);}
// 取っている途中なら終わるまで待ち、取れた物は登録せずに手放す（大きな空きを作る直前に。loop から）
inline void abandonFetch(MusicFetch&F){
 if(!F.st)return;while(F.st==1)vTaskDelay(pdMS_TO_TICKS(5));__asm__ __volatile__("memw":::"memory");
 C.store.releaseRaw(F.buf);F.buf=nullptr;F.st=0;
}
inline void abandonMusicFetch(){abandonFetch(MF);}
inline void dropMusicNow(){abandonMusicFetch();C.mixer.stopMusicNow();retireCurrent();C.musicName=nullptr;C.retired.sweep(C.store,C.mixer);}
bool musicTick(const char* want,uint32_t fadeMs=700){
 if(!C.audioReady)return false;
 if(!want){if(MF.st>=2){__asm__ __volatile__("memw":::"memory");C.store.releaseRaw(MF.buf);MF.buf=nullptr;MF.st=0;}   // 曲の要らない場面: 取り終えた物は手放す
  if(C.musicName){C.mixer.stopMusic(500);retireCurrent();C.musicName=nullptr;}C.musicFail[0]=0;return C.mixer.musicPlaying();}
 if(C.musicName&&!std::strcmp(C.musicName,want))return true;
 if(!std::strcmp(C.musicFail,want))return C.mixer.musicPlaying();   // 取れなかった曲。トーンへ（消えかけの曲があればそのまま）
 char p[40];snprintf(p,sizeof p,"%s.cda",want);ClipHandle h;
 if(MF.st==1)return true;   // 裏で取っている間は、今の曲を鳴らし続ける（曲が無くても古い音のトーンは黙らせる＝取れるまでの間に鳴り出さない）
 if(MF.st){__asm__ __volatile__("memw":::"memory");const bool mine=!std::strcmp(MF.path,p);   // 取り終えた
  if(MF.st==2&&C.store.adopt(MF.path,engine::Kind::Music,MF.buf,MF.n)){Serial.printf("[music] %s %luB %lums（裏）\n",MF.path,(unsigned long)MF.n,(unsigned long)MF.ms);if(!mine)C.retired.retire(C.store,MF.path);}   // 欲しい曲が替わっていれば、取れた方は手放し待ちへ
  else{if(MF.st==3)C.store.releaseRaw(MF.buf);if(mine){std::strncpy(C.musicFail,want,sizeof C.musicFail-1);}}
  MF.buf=nullptr;MF.st=0;if(!std::strcmp(C.musicFail,want))return C.mixer.musicPlaying();}
 C.retired.cancel(p);
 {uint32_t n=0,crc=0;if(!C.store.holds(p)&&C.store.fetchPlan(p,engine::Kind::Music,n,crc)&&startMusicFetch()){   // 丸ごと取る道（Wi-Fi）は裏で
   uint8_t*b=(uint8_t*)C.store.allocRaw(n);
   if(b){std::strncpy(MF.path,p,sizeof MF.path-1);MF.buf=b;MF.n=n;MF.crc=crc;MF.t0=millis();__asm__ __volatile__("memw":::"memory");MF.st=1;xTaskNotifyGive(MF.task);return true;}}}
 if(!C.store.clip(p,h)){std::strncpy(C.musicFail,want,sizeof C.musicFail-1);return C.mixer.musicPlaying();}
 retireCurrent();   // 古い曲（今の曲と違うと上で確かめ済み）は消えかけ。鳴り終えたら手放す
 C.music=h;std::strncpy(C.musicBuf,want,sizeof C.musicBuf-1);C.musicName=C.musicBuf;C.mixer.playMusic(h.info,h.blocks,fadeMs,fadeMs);C.musicOk=true;C.musicFail[0]=0;return true;
}
// 名前で 1 回鳴らす（ジングルなど。pack の <file>）。素材が無ければ false
bool playNamed(const char* file,float gain=1.f,uint8_t priority=0){
 if(!C.audioReady)return false;ClipHandle h;if(!C.store.clip(file,h))return false;
 return C.mixer.playSfx(h.info,h.blocks,gain,priority)>=0;
}
void audioTick(bool soundOn){
 if(!soundOn){if(C.mixer.musicPlaying()||C.mixer.activeSfx()){C.mixer.stopMusic(60);}retireCurrent();C.musicName=nullptr;C.retired.sweep(C.store,C.mixer);return;}
 C.retired.sweep(C.store,C.mixer);if(!(C.inDive&&C.bands>1&&C.pres.sending()))C.store.pump(6);   // 潜水の帯の形で最後の帯を送っている間は SD を読まない（読むと送り終わりを約 10ms 待つ）。読むのは次のコマの始め（v3fw::frame）if(!C.atask)C.out.pump(C.mixer,C.pres.perf);   // タスクがあれば混ぜるのは core 0
}

// ---- 計測と操作（シリアル。docs/ENGINE_V2.md の「実機で測る」）
void printStats(){
 const auto&p=*C.pres.perf;auto&m=C.mixer.stats;auto&st=C.store.stats;
 Serial.printf("ENGINE on=%d ready=%d canvas=%s %dx%d present=%s fps_x10=%lu frames=%lu slow33=%lu slow50=%lu stress=%d\n",C.enabled,C.ready,C.canvasInternal?"internal":"psram",cw,ch,edev::presentName(C.pres.mode()),(unsigned long)p.fpsX10(),(unsigned long)p.frames,(unsigned long)p.slow33,(unsigned long)p.slow50,C.stress);
 Serial.printf("ENGINE_PRESENT full=%lu diff=%lu rects=%lu skipped=%lu dirty_tiles=%lu bytes=%llu\n",(unsigned long)p.presentFull,(unsigned long)p.presentDiff,(unsigned long)p.presentRects,(unsigned long)p.presentSkipped,(unsigned long)p.dirtyTiles,(unsigned long long)p.presentBytes);
 Serial.printf("ENGINE_AUDIO blocks=%lu gaps=%lu music_underruns=%lu stream_misses=%u clipped=%lu peak=%d sfx_started=%lu stolen=%lu dropped=%lu music=%s\n",(unsigned long)C.out.blocks,(unsigned long)C.out.gaps,(unsigned long)m.musicUnderruns,C.store.streamMisses(),(unsigned long)m.clipped,m.peak,(unsigned long)m.sfxStarted,(unsigned long)m.sfxStolen,(unsigned long)m.sfxDropped,C.musicName?C.musicName:"-");
 Serial.printf("ENGINE_STORE pack=v%lu external=%d ext_ok=%lu builtin=%lu failed=%lu crc_bad=%lu size_bad=%lu over_budget=%lu streams=%lu used=%lu last_fail=%s route=%d\n",(unsigned long)C.store.packVersion(),C.store.externalManifest(),(unsigned long)st.externalOk,(unsigned long)st.builtinUsed,(unsigned long)st.failed,(unsigned long)st.crcMismatch,(unsigned long)st.sizeMismatch,(unsigned long)st.overBudget,(unsigned long)st.streams,(unsigned long)st.used,st.lastFail,launcher::assets::lastRoute());
 Serial.printf("ENGINE_MEM heap=%lu largest=%lu psram=%lu psram_largest=%lu particles=%u\n",(unsigned long)ESP.getFreeHeap(),(unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned long)ESP.getFreePsram(),(unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM),C.pool.live);   // psram_largest: 一続きの最大の空き（大きな素材が読めるかはこれで決まる）
}
void resetStats(){C.mixer.stats=MixerStats{};C.out.blocks=C.out.gaps=0;}
// present full|diff|dma|dbuf|dbufdiff / engine on|off / canvas psram|internal / stress N / music dive|long|off / sfx N
void command(const char*c){
 char a[16]{};int n=0;
 if(!strcmp(c,"spicheck")){   // 送った絵を画面の GRAM から読み返し、描く面と画素で比べる（書き込みの速さで絵が壊れていないか）
  C.pres.settle();const int ox=C.pres.screenX(),oy=C.pres.screenY();const uint16_t*cv=(const uint16_t*)C.canvas.getBuffer();if(!cv){Serial.println("ERR");return;}
  static uint16_t row[320];long bad0=0,bad1=0,tot=0;auto*bus=M5.Display.getPanel()->getBus();const uint32_t wf=bus->getClock();bus->setClock(40000000);   // 読み返しの命令は 40MHz で送る（命令が壊れて食い違って見えるのを除く）
  for(int y=0;y<ch;y+=7){M5.Display.readRect(ox,oy+y,cw,1,row);for(int x=0;x<cw;x++){uint16_t v=cv[size_t(y)*cw+x];uint16_t sw=uint16_t((v>>8)|(v<<8));
    // 読み返しは 18 ビット→16 ビットで下の桁が落ちることがあるので、各色の上の桁で比べる
    auto near=[](uint16_t a,uint16_t b){return ((a^b)&0xF79E)==0;};if(!near(row[x],v))++bad0;if(!near(row[x],sw))++bad1;++tot;}}
  bus->setClock(wf);Serial.printf("SPICHECK write=%lu px=%ld diff_raw=%ld diff_swapped=%ld sample=%04x/%04x\n",(unsigned long)wf,tot,bad0,bad1,row[100],cv[size_t(((ch-1)/7)*7)*cw+100]);return;}
 if(sscanf(c,"fetchmode %d",&n)==1){fetchMode=std::clamp(n,0,2);Serial.printf("OK fetchmode=%d（次に作る裏のタスクから）\n",fetchMode);return;}
 if(sscanf(c,"bandhead %d",&n)==1){C.bandHead=std::clamp(n,0,120);Serial.printf("OK bandhead=%d\n",C.bandHead);return;}
 if(sscanf(c,"bandtail %d",&n)==1){C.bandTail=std::clamp(n,0,120);Serial.printf("OK bandtail=%d\n",C.bandTail);return;}
 if(sscanf(c,"dual %d",&n)==1){C.dual=uint8_t(std::clamp(n,0,2));C.pres.settle();Serial.printf("OK dual=%d\n",int(C.dual));return;}
 if(sscanf(c,"bands %d",&n)==1){C.bands=std::clamp(n,1,12);C.pres.settle();C.pres.invalidate();Serial.printf("OK bands=%d\n",C.bands);}
 else if(sscanf(c,"present %15s",a)==1){edev::PresentMode m=!strcmp(a,"diff")?edev::PresentMode::Diff:!strcmp(a,"dma")?edev::PresentMode::Dma:!strcmp(a,"dbuf")?edev::PresentMode::Dbuf:!strcmp(a,"dbufdiff")?edev::PresentMode::DbufDiff:edev::PresentMode::Full;
  Serial.println(C.pres.setMode(m)?"OK present":"ERR present (alloc)");}
 else if(sscanf(c,"engine %15s",a)==1){C.enabled=!strcmp(a,"on");Serial.println(C.enabled?"OK engine on":"OK engine off");if(!C.enabled)C.inDive=false; }
 else if(sscanf(c,"canvas %15s",a)==1){bool ok=makeCanvas(!strcmp(a,"internal"));C.pres.setMode(C.pres.mode());Serial.println(ok?"OK canvas":"ERR canvas");}
 else if(sscanf(c,"stress %d",&n)==1){C.stress=std::clamp(n,0,64);Serial.println("OK stress");}
 else if(sscanf(c,"music %15s",a)==1){C.mixer.stopMusic(100);C.musicName=nullptr;if(strcmp(a,"off")){const char*nm=!strcmp(a,"long")?"bgm_long.cda":"bgm_dive.cda";ClipHandle h;if(C.store.clip(nm,h)){C.music=h;C.musicName=nm;C.mixer.playMusic(h.info,h.blocks,300,300);Serial.println("OK music");}else Serial.println("ERR music");}else Serial.println("OK music off");}
 else if(sscanf(c,"sfx %d",&n)==1){Serial.println(playCue(chaos::Cue(std::clamp(n,0,7)))?"OK sfx":"ERR sfx");}
 else if(!strcmp(c,"help"))Serial.println("commands: perf | perf reset | present full|diff|dma|dbuf|dbufdiff | engine on|off | canvas psram|internal | stress N | music dive|long|off | sfx 0..7");
}
}
#include "dive_v3.h"
