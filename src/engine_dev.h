// engine v2 の実機側: 素材の読み出し口（launcher::assets）、転送（Presenter）、音の出力（M5.Speaker）、perf。
// 純粋な部分（形式・描画・動き・ミキサー・差分矩形）は include/engine/ にあり、host で試験される。ここは機種に触る薄い層だけ。
// 方式の下敷きは /data1tb/ChaosHead の Present.h・AudioBank.h（同じ 2 機種で実機測定済み）。
#pragma once
#include <Arduino.h>
#include <M5Unified.h>
#include <esp_heap_caps.h>
#include <new>
#include "launcher_assets.h"
#include "engine/store.hpp"
#include "engine/dirty.hpp"
#include "chaos/perf.hpp"
namespace edev {
// ---- 素材の読み出し口: SD → Wi-Fi → 本体 の選択は launcher::assets に任せる
// 読み口の錠: 曲を裏のタスクで取る（dive_v2.h の MusicFetch）ので、loop と裏が同時に launcher::assets を使わないよう 1 本ずつにする。
// 錠は裏のタスクを作る前に readerLockInit で作る（無ければ錠なし＝今までどおり loop だけが読む）
inline SemaphoreHandle_t readerMx=nullptr;
inline void readerLockInit(){if(!readerMx)readerMx=xSemaphoreCreateRecursiveMutex();}
// 読み口の錠を 0.1 秒以上待ったら、どのタスクが待ったかを出す（裏の取り寄せと loop の取り合いの切り分け・2026-12-14）
struct ReaderGuard{ReaderGuard(){if(readerMx){const uint32_t t0=millis();xSemaphoreTakeRecursive(readerMx,portMAX_DELAY);const uint32_t w=millis()-t0;if(w>=100)Serial.printf("[rdwait] %s %lums\n",pcTaskGetName(nullptr),(unsigned long)w);}}~ReaderGuard(){if(readerMx)xSemaphoreGiveRecursive(readerMx);}};
struct LauncherReader:engine::Reader{
 bool size(const char*p,uint32_t&n)override{ReaderGuard g;return launcher::assets::size(p,n);}
 bool read(const char*p,uint32_t off,void*out,size_t n)override{ReaderGuard g;return launcher::assets::read(p,off,out,n);}
 // 1=Wi-Fi。細かい読みが数百 ms かかるので、音楽はストリームせず場面の前に全部取る
 bool cheapRandomRead()const override{return launcher::assets::lastRoute()!=1;}
};
inline engine::Allocator psramAllocator(){
 return {[](size_t n)->void*{void*p=heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);return p?p:heap_caps_malloc(n,MALLOC_CAP_8BIT);},[](void*p){heap_caps_free(p);}};
}
// ---- 転送。canvas（RGB565・2 バイト入れ替え）を画面の (sx,sy) へ。
//   Full: pushSprite 1 回 / Diff: 前フレームの写し（PSRAM）と比べ、変わった矩形だけ
//   Dma : startWrite のまま発行して戻り、次の描画の前に waitDMA / Dbuf: 描画済みを PSRAM の転送用の写しへ memcpy して DMA（転送中に次を描ける）
//   DbufDiff: Dbuf の差分版（ChaosHead の CoreS3 実測で最良）
//   Flip: 面を 2 枚持ち、描き終えた面をそのまま DMA で送って、次のコマはもう 1 枚へ描く（Dbuf の写しが要らない。drawBuffer() へ描く。StopWatch の 466x466 で写し 434KB が約 50ms・2026-12-13）
enum class PresentMode:uint8_t{Full,Diff,Dma,Dbuf,DbufDiff,Flip};
inline const char* presentName(PresentMode m){return m==PresentMode::Diff?"diff":m==PresentMode::Dma?"dma":m==PresentMode::Dbuf?"dbuf":m==PresentMode::DbufDiff?"dbufdiff":m==PresentMode::Flip?"flip":"full";}
// Flip の送り出しを core 0 のタスクで行う（PSRAM の面は LovyanGFX が内蔵 RAM の小さな入れ物へ写しながら送り、呼んだコアが送り終わるまで待つ。
// StopWatch の 466x466 で約 38ms。別のコアで送れば、その間に core 1 がもう 1 枚の面へ次のコマを描ける。2026-12-13）
// span: 送る横の範囲（行 y の [span[2y], span[2y+1])。null なら全部）。丸い画面は見えない四隅を送らない（送りで読む PSRAM を減らす・2026-12-13）。
// 8 行ずつ、その中の一番広い範囲を窓にして送る（窓の左右は偶数: AMOLED は奇数の始点で崩れることがある）。送らない所は画面に前の絵が残る（見えない）
// dma: 窓を内蔵 RAM の 2 つの入れ物へ交互に写し、写した方を DMA で送りながら次を写す（LovyanGFX の PSRAM の面の送りは写しと送りが交互で待つ。2026-12-13 試し: t rdma）
struct AsyncSend{TaskHandle_t task=nullptr;M5Canvas* src=nullptr;int x=0,y=0;const int16_t* span=nullptr;volatile bool busy=false;uint32_t us=0,n=0;bool dma=false;uint16_t* io[2]{};
 // compose: 送る行を呼び手が作る（丸い画面の画質「中・軽」: HUD の升は面から、ほかは半分の面を 2 倍に。src の画素・出力・行・左右）。null なら面をそのまま写す
 void(*compose)(void*ctx,const uint16_t*src,uint16_t*out,int y,int x0,int x1)=nullptr;void*cctx=nullptr;
 bool ioAlloc(int W){if(io[0]&&io[1])return true;for(auto&b:io)if(!b)b=(uint16_t*)heap_caps_malloc(size_t(W)*8*2,MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);if(io[0]&&io[1])return true;ioFree();return false;}
 void ioFree(){for(auto&b:io){if(b)heap_caps_free(b);b=nullptr;}}
};
inline bool asyncSendDma(AsyncSend*a){
 const int W=a->src->width(),H=a->src->height();constexpr int kBlk=8;
 if(!a->ioAlloc(W)){a->dma=false;return false;}
 const uint16_t*px=(const uint16_t*)a->src->getBuffer();int k=0;
 for(int y0=0;y0<H;y0+=kBlk){const int y1=std::min(H,y0+kBlk);int x0=0,x1=W;
  if(a->span){x0=W;x1=0;for(int y=y0;y<y1;y++){if(a->span[2*y]<a->span[2*y+1]){x0=std::min(x0,int(a->span[2*y]));x1=std::max(x1,int(a->span[2*y+1]));}}if(x0>=x1)continue;x0&=~1;x1=std::min(W,(x1+1)&~1);}
  const int w=x1-x0;uint16_t*b=a->io[k];
  if(a->compose)for(int y=y0;y<y1;y++)a->compose(a->cctx,px,b+size_t(y-y0)*w,y,x0,x1);
  else for(int y=y0;y<y1;y++)std::memcpy(b+size_t(y-y0)*w,px+size_t(y)*W+x0,size_t(w)*2);   // 前の DMA が送っている間に、もう 1 つの入れ物へ写す
  M5.Display.waitDMA();M5.Display.pushImageDMA(a->x+x0,a->y+y0,w,y1-y0,reinterpret_cast<const lgfx::swap565_t*>(b));k^=1;}
 M5.Display.waitDMA();return true;
}
inline void asyncSendBody(void*arg){auto*a=static_cast<AsyncSend*>(arg);
 for(;;){ulTaskNotifyTake(pdTRUE,portMAX_DELAY);if(!a->busy)continue;
  const uint32_t t0=micros();M5.Display.startWrite();
  if((a->dma||a->compose)&&asyncSendDma(a)){}
  else if(a->span){const int W=a->src->width(),H=a->src->height();constexpr int kBlk=8;
   for(int y0=0;y0<H;y0+=kBlk){const int y1=std::min(H,y0+kBlk);int x0=W,x1=0;for(int y=y0;y<y1;y++){if(a->span[2*y]<a->span[2*y+1]){x0=std::min(x0,int(a->span[2*y]));x1=std::max(x1,int(a->span[2*y+1]));}}
    if(x0>=x1)continue;x0&=~1;x1=std::min(W,(x1+1)&~1);M5.Display.setClipRect(a->x+x0,a->y+y0,x1-x0,y1-y0);a->src->pushSprite(a->x,a->y);}
   M5.Display.clearClipRect();}
  else a->src->pushSprite(a->x,a->y);
  M5.Display.endWrite();a->us+=micros()-t0;++a->n;
  __asm__ __volatile__("memw":::"memory");a->busy=false;}}
class Presenter{
 AsyncSend as_;void(*nextCompose_)(void*,const uint16_t*,uint16_t*,int,int,int)=nullptr;void*nextCtx_=nullptr;
 M5Canvas* cv_=nullptr;M5Canvas shadowCanvas_{&M5.Display};uint8_t *prev_=nullptr,*shadow_=nullptr;int w_=0,h_=0,sx_=0,sy_=0;
 PresentMode mode_=PresentMode::Full;bool prevValid_=false,shadowValid_=false,dmaOpen_=false,flip_=false;
 public:
 engine::DiffOptions opts;chaos::Performance* perf=nullptr;
 void attach(M5Canvas&c,int w,int h,int sx,int sy){settle();release();cv_=&c;w_=w;h_=h;sx_=sx&~1;sy_=sy&~1;prevValid_=shadowValid_=false;}  // AMOLED は窓の始点が偶数でないと崩れることがあるので偶数へ
 PresentMode mode()const{return mode_;}
 bool overlaps()const{return mode_==PresentMode::Dbuf||mode_==PresentMode::DbufDiff||mode_==PresentMode::Flip;}
 // 次のコマを描く面。Flip のときは送っていない方の面（送っている面には書かない）。それ以外は canvas
 uint16_t* drawBuffer()const{if(mode_==PresentMode::Flip&&flip_&&shadow_)return (uint16_t*)shadow_;return cv_?(uint16_t*)cv_->getBuffer():nullptr;}
 // いま画面に送ってある面（試しの命令 t shot）。Flip のときは最後に送った方
 const uint16_t* shownBuffer()const{if(mode_==PresentMode::Flip&&shadow_)return flip_?(cv_?(const uint16_t*)cv_->getBuffer():nullptr):(const uint16_t*)shadow_;return cv_?(const uint16_t*)cv_->getBuffer():nullptr;}
 int screenX()const{return sx_;}
 int screenY()const{return sy_;}
 // 描画の前に呼ぶ（canvas へ書く前・SD に触る前）。DMA 転送中の canvas を壊さない
 bool sending()const{return dmaOpen_&&M5.Display.dmaBusy();}   // 送り出しの DMA がまだ動いている
 void settle(){while(as_.busy)vTaskDelay(1);if(dmaOpen_){M5.Display.waitDMA();M5.Display.endWrite();dmaOpen_=false;}}   // 別のタスクの送り出しも終わるまで待つ
 const int16_t* sendSpan=nullptr;   // 送る横の範囲（AsyncSend::span）
 void sendDma(bool on){settle();as_.dma=on;}
 // 次の 1 回の送り（Flip・別のタスク）の行を作る関数。送りの入れ物（内蔵 RAM 2 x 7.5KB）が取れないときは false（呼び手は使わない）
 bool composeReady(){return as_.ioAlloc(w_>0?w_:466);}
 void setCompose(void(*f)(void*,const uint16_t*,uint16_t*,int,int,int),void*ctx){nextCompose_=f;nextCtx_=ctx;}
 void sendBuffersFree(){settle();as_.ioFree();} bool sendDmaOn()const{return as_.dma;}
 uint32_t sendUs()const{return as_.us;} uint32_t sendN()const{return as_.n;} void sendReset(){as_.us=0;as_.n=0;}
 bool asyncSend=false;   // Flip の送り出しを core 0 のタスクで行う（StopWatch の丸い画面）
 bool startAsync(){if(as_.task)return true;return xTaskCreatePinnedToCore(asyncSendBody,"cdsend",4096,&as_,4,&as_.task,0)==pdPASS;}
 void release(){if(prev_){heap_caps_free(prev_);prev_=nullptr;}if(shadow_){shadowCanvas_.deleteSprite();heap_caps_free(shadow_);shadow_=nullptr;}}
 bool setMode(PresentMode m){
  settle();size_t bytes=size_t(w_)*h_*2;
  if(m==PresentMode::Diff&&!prev_){prev_=(uint8_t*)heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!prev_)return false;}
  if(m!=PresentMode::Diff&&prev_){heap_caps_free(prev_);prev_=nullptr;}
  bool wantShadow=m==PresentMode::Dbuf||m==PresentMode::DbufDiff||m==PresentMode::Flip;
  if(mode_==PresentMode::Flip&&m!=PresentMode::Flip&&!flip_&&shadow_&&cv_&&cv_->getBuffer())std::memcpy(cv_->getBuffer(),shadow_,bytes);   // Flip を抜けるとき、最後に描いた面が 2 枚目なら canvas へ写す（場面の切り替えの効果・港の画面は canvas の最後の絵を使う）
  if(wantShadow&&!shadow_){shadow_=(uint8_t*)heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!shadow_)return false;shadowCanvas_.setColorDepth(16);shadowCanvas_.setBuffer(shadow_,w_,h_,16);}
  if(!wantShadow&&shadow_){shadowCanvas_.deleteSprite();heap_caps_free(shadow_);shadow_=nullptr;}
  if(m==PresentMode::Flip&&shadow_)std::memset(shadow_,0,bytes);   // 2 枚目の初めの中身（丸い画面の外の角は描かないことがある）
  mode_=m;flip_=false;prevValid_=shadowValid_=false;return true;
 }
 void invalidate(){prevValid_=shadowValid_=false;}
 // 帯ごとの送り出し（2026-12-12）: 描く面の y0 から h 行を DMA で送って戻る。送っている間に、ほかの行（次の帯）を描いてよい。
 // 前の帯の転送が残っていれば、窓の設定の命令の前に LovyanGFX が待つ。最後の帯は送りかけのまま戻る（settle が待つ・SD に触る前）。
 // 面は内蔵 RAM で、バイトを入れ替えた RGB565（swap565）であること。差分の写し（shadow・prev）は使わないので無効にする
 void bandPush(const uint16_t*rows,int y0,int h){
  if(!cv_||h<=0)return;uint32_t t0=micros();
  if(!dmaOpen_){M5.Display.startWrite();dmaOpen_=true;}
  M5.Display.pushImageDMA(sx_,sy_+y0,w_,h,reinterpret_cast<const lgfx::swap565_t*>(rows));
  prevValid_=shadowValid_=false;
  if(perf){perf->presentBytes+=uint64_t(w_)*h*2;perf->stats[chaos::Present].add(micros()-t0);if(y0==0)++perf->presentFull;}
 }
 void push(){
  if(!cv_||!cv_->getBuffer())return;
  uint32_t t0=micros();const size_t bytes=size_t(w_)*h_*2;const uint16_t* cur=(const uint16_t*)cv_->getBuffer();
  engine::Rect rects[16];engine::DiffStats st;
  auto fullPush=[&](M5Canvas&src,bool dma){if(dma){M5.Display.startWrite();src.pushSprite(sx_,sy_);dmaOpen_=true;}else src.pushSprite(sx_,sy_);if(perf){++perf->presentFull;perf->presentBytes+=bytes;}};
  auto rectPush=[&](M5Canvas&src,const engine::Rect*r,int n,bool dma){
   if(dma)M5.Display.startWrite();
   for(int i=0;i<n;i++){M5.Display.setClipRect(sx_+r[i].x,sy_+r[i].y,r[i].w,r[i].h);src.pushSprite(sx_,sy_);if(perf)perf->presentBytes+=uint64_t(r[i].w)*r[i].h*2;}
   M5.Display.clearClipRect();if(dma)dmaOpen_=true;if(perf){++perf->presentDiff;perf->presentRects+=n;}
  };
  switch(mode_){
   case PresentMode::Full:fullPush(*cv_,false);break;
   case PresentMode::Dma:settle();fullPush(*cv_,true);break;
   case PresentMode::Dbuf:if(!shadow_){fullPush(*cv_,false);break;}settle();std::memcpy(shadow_,cur,bytes);fullPush(shadowCanvas_,true);break;
   case PresentMode::Flip:if(!shadow_){fullPush(*cv_,false);break;}settle();
    if(asyncSend&&startAsync()){as_.src=flip_?&shadowCanvas_:cv_;as_.x=sx_;as_.y=sy_;as_.span=sendSpan;as_.compose=nextCompose_;as_.cctx=nextCtx_;nextCompose_=nullptr;__asm__ __volatile__("memw":::"memory");as_.busy=true;xTaskNotifyGive(as_.task);if(perf){++perf->presentFull;perf->presentBytes+=bytes;}}
    else fullPush(flip_?shadowCanvas_:*cv_,true);
    flip_=!flip_;break;   // 描き終えた面を送り、次はもう 1 枚へ
   case PresentMode::Diff:{
    if(prev_&&prevValid_){int n=engine::diffRects(cur,(const uint16_t*)prev_,w_,h_,w_,rects,opts,&st);if(perf)perf->dirtyTiles+=st.dirtyTiles;
     if(n==0){if(perf)++perf->presentSkipped;break;}
     if(n>0){rectPush(*cv_,rects,n,false);for(int i=0;i<n;i++)for(int r=rects[i].y;r<rects[i].y+rects[i].h;r++)std::memcpy(prev_+(size_t(r)*w_+rects[i].x)*2,(const uint8_t*)cur+(size_t(r)*w_+rects[i].x)*2,size_t(rects[i].w)*2);break;}}
    fullPush(*cv_,false);if(prev_){std::memcpy(prev_,cur,bytes);prevValid_=true;}break;}
   case PresentMode::DbufDiff:{
    if(!shadow_){fullPush(*cv_,false);break;}settle();
    if(shadowValid_){int n=engine::diffRects(cur,(const uint16_t*)shadow_,w_,h_,w_,rects,opts,&st);if(perf)perf->dirtyTiles+=st.dirtyTiles;
     if(n==0){if(perf)++perf->presentSkipped;break;}
     if(n>0){for(int i=0;i<n;i++)for(int r=rects[i].y;r<rects[i].y+rects[i].h;r++)std::memcpy(shadow_+(size_t(r)*w_+rects[i].x)*2,(const uint8_t*)cur+(size_t(r)*w_+rects[i].x)*2,size_t(rects[i].w)*2);
      rectPush(shadowCanvas_,rects,n,true);break;}}
    std::memcpy(shadow_,cur,bytes);fullPush(shadowCanvas_,true);shadowValid_=true;break;}
  }
  if(perf)perf->stats[chaos::Present].add(micros()-t0);
 }
};
// ---- 音の出力: Mixer を 2048 サンプル（32kHz で 64ms）ずつ M5.Speaker のチャンネルへ。キューは 2 つまで。
struct AudioOut{
 static constexpr size_t kBlock=2048;static constexpr int kBufs=4;static constexpr uint8_t kChannel=2;static constexpr uint32_t kRate=32000;
 int16_t* buf=nullptr;unsigned slot=0;uint32_t blocks=0,gaps=0;bool hadQueue=false;
 bool begin(){
  if(buf)return true;
  buf=(int16_t*)heap_caps_malloc(kBufs*kBlock*2,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);if(!buf)buf=(int16_t*)heap_caps_malloc(kBufs*kBlock*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(buf)std::memset(buf,0,kBufs*kBlock*2);return buf!=nullptr;
 }
 // loop() から毎回。黙っている間は何もしない（スピーカーを起こさない）
 void pump(engine::Mixer&m,chaos::Performance*perf){
  if(!buf)return;
  if(m.idle()){hadQueue=false;return;}
  uint32_t t0=micros();
  for(int i=0;i<3;i++){
   size_t q=M5.Speaker.isPlaying(kChannel);
   if(q>=2)break;
   if(q==0&&hadQueue)++gaps;      // 空になってから補充した = 途切れた
   m.render(buf+slot*kBlock,kBlock);
   if(!M5.Speaker.playRaw(buf+slot*kBlock,kBlock,kRate,false,1,kChannel,false))break;
   slot=(slot+1)%kBufs;hadQueue=true;++blocks;
  }
  if(perf)perf->stats[chaos::Mix].add(micros()-t0);
 }
 void stop(){M5.Speaker.stop(kChannel);hadQueue=false;}
};
}
