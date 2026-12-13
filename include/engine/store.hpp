#pragma once
// 素材の入れ物。道の順は「外（SD→Wi-Fi。launcher::assets が選ぶ）→ 本体の予備」。
// 外の素材は目録（CDM2）の大きさ・CRC と照合し、合わなければ（または無ければ・予算を超えるなら）本体の予備へ落とす。
// 予備にも無ければ nullptr を返す（呼び出し側は手続きの絵・無音で動く）。落ちない。
#include <algorithm>
#include <cstdlib>
#include <utility>
#include <cstring>
#include "mixer.hpp"
#include "layers.hpp"
namespace engine {
struct Allocator{void*(*alloc)(size_t)=nullptr;void(*release)(void*)=nullptr;};
inline Allocator heapAllocator(){return {[](size_t n)->void*{return std::malloc(n);},[](void*p){std::free(p);}};}
// 本体へ埋め込んだ表（launcher::assets::Builtin と同じ形）
struct BuiltinFile{const char*path;const uint8_t*data;uint32_t size;};
class MemReader:public Reader{
 const BuiltinFile* t_=nullptr;size_t n_=0;
 public:
 MemReader()=default;MemReader(const BuiltinFile*t,size_t n):t_(t),n_(n){}
 const BuiltinFile* find(const char*p)const{while(*p=='/')p++;for(size_t i=0;i<n_;i++)if(!std::strcmp(t_[i].path,p))return &t_[i];return nullptr;}
 bool size(const char*p,uint32_t&n)override{auto*f=find(p);if(!f)return false;n=f->size;return true;}
 bool read(const char*p,uint32_t off,void*out,size_t n)override{auto*f=find(p);if(!f||uint64_t(off)+n>f->size)return false;std::memcpy(out,f->data+off,n);return true;}
};
enum class Route:uint8_t{None,External,Builtin};
struct StoreStats{uint32_t released=0,externalOk=0,builtinUsed=0,failed=0,crcMismatch=0,sizeMismatch=0,overBudget=0,streams=0;size_t used=0;char lastFail[29]{};};
struct ClipHandle{ClipInfo info;BlockProvider* blocks=nullptr;Route route=Route::None;bool streamed=false;};
class Store{
 struct Entry{char path[29]{};Kind kind=Kind::Sprite;bool used=false,streamed=false;Route route=Route::None;const uint8_t* data=nullptr;uint8_t* owned=nullptr;uint32_t size=0;
  SpriteSet ss;LayerView lv;ClipInfo ci;MemBlocks mb;StreamBlocks sb;uint8_t* ring=nullptr;uint32_t* tags=nullptr;uint32_t acct=0;};   // acct: stats.used へ足した量（手放すとき引く）
 public:
 // 診断: 持っている項目ごとに f(名前, 持ち物の先頭, 持ち物の大きさ, 輪の先頭) を呼ぶ（PSRAM の塊と突き合わせる。t heapmap）
 template<class F> void each(F f)const{for(const auto&e:e_)if(e.used)f(e.path,(const void*)e.owned,size_t(e.acct),(const void*)e.ring);}
 private:
 static constexpr int kMax=88;   // 新しい潜水の効果音 47・音楽 9・潜水と画面の素材 18 ほど（1 つの電源入れで全部読むと 72 前後）
 Entry e_[kMax];Reader* ext_=nullptr;MemReader* bi_=nullptr;Allocator al_;size_t budget_=0;
 Manifest extM_,biM_;uint8_t* extMData_=nullptr;uint32_t queued_[16]{};int queueN_=0;const char* queuePaths_[16]{};
 public:
 StoreStats stats;unsigned ringBlocks=32;bool verifyStream=false;
 // 効果音は、確保できる一番大きい塊がこれより少なくなるなら読まない（鳴らないだけ。潜水の Game・海底など要る物の分を残す）。freeFn が無ければ見ない
 size_t (*freeFn)()=nullptr;size_t keepFreeSfx=0,keepFreeAll=0;   // keepFreeAll: どの素材も、これより空きを減らすなら読まない（絵は無ければ代わりの描き方）
 bool externalManifest()const{return extM_.count()>0;}
 uint32_t packVersion()const{return extM_.count()?extM_.packVersion():biM_.packVersion();}
 // 外の読み出し口・本体の表・確保関数・使ってよい予算（バイト）
 void init(Reader*ext,MemReader*builtin,Allocator a,size_t budget){ext_=ext;bi_=builtin;al_=a;budget_=budget;}
 // 目録を読む。外が無い・壊れていれば本体の目録だけで動く
 void begin(const char*manifestPath="manifest2.bin"){
  extM_=Manifest{};biM_=Manifest{};
  if(bi_){auto*f=bi_->find(manifestPath);if(f)biM_.parse(f->data,f->size);}
  uint32_t n=0;
  if(ext_&&ext_->size(manifestPath,n)&&n>=16&&n<=16+40*512){
   uint8_t*buf=(uint8_t*)al_.alloc(n);
   if(buf&&ext_->read(manifestPath,0,buf,n)&&extM_.parse(buf,n))extMData_=buf;
   else{extM_=Manifest{};if(buf)al_.release(buf);}
  }
 }
 void clear(){for(auto&e:e_){if(e.owned)al_.release(e.owned);if(e.ring)al_.release(e.ring);if(e.tags)al_.release(e.tags);e=Entry{};}stats.used=0;queueN_=0;}
 ~Store(){clear();if(extMData_)al_.release(extMData_);}
 // 取った素材を手放す（場面の切り替えで使わなくなった物。予算を空ける）。
 // 外から取った物（RAM を使う物）だけ手放す。本体内蔵（Route::Builtin）は RAM を使わないので残す。手放した物を指すポインタ・ClipHandle は
 // 使えなくなる＝呼び出し側が先に忘れること。Mixer が読んでいる間の音は手放さない（Mixer::uses で確かめてから）。手放したら true
 bool release(const char*path){for(auto&e:e_)if(e.used&&!std::strncmp(e.path,path,28)&&e.route==Route::External){drop(e);return true;}return false;}
 // 名前の先頭が prefix の物をすべて手放す。手放した数を返す
 int releasePrefix(const char*prefix){int n=0;size_t k=std::strlen(prefix);for(auto&e:e_)if(e.used&&e.route==Route::External&&!std::strncmp(e.path,prefix,k)){drop(e);++n;}return n;}
 // 取ってある音の読み出し口（無ければ nullptr）。Mixer::uses と組み合わせて、鳴り終えてから手放す
 const BlockProvider* blocksOf(const char*path)const{for(auto&e:e_)if(e.used&&(e.kind==Kind::Sfx||e.kind==Kind::Music)&&!std::strncmp(e.path,path,28))return e.streamed?(const BlockProvider*)&e.sb:(const BlockProvider*)&e.mb;return nullptr;}
 bool holds(const char*path)const{for(auto&e:e_)if(e.used&&!std::strncmp(e.path,path,28))return true;return false;}
 // ---- 裏で取る（Wi-Fi など読みが遅い口）。読む間に loop を止めないための 2 段（2026-12-14: StopWatch で曲の取り込み 0.2〜0.7 秒、音が止まっていた）。
 // 1) fetchPlan（loop）: 丸ごと読む物で、まだ持っていず、外の目録にあり大きさが合い、予算と空きに収まるなら true（大きさ n・照合 crc）。
 //    音楽のストリーム（安い読み口）は丸ごと読まないので false（今までどおり clip が先頭だけ読む）
 // 2) 呼び出し側が allocRaw(n) の入れ物へ reader() で読み、crc32 を確かめる（裏のタスク。Store のほかの物には触らない）
 // 3) adopt（loop）: 入れ物を受け取って登録する。失敗したら入れ物を手放して false。以後 clip・sprites などは読まずに見つける
 bool fetchPlan(const char*path,Kind want,uint32_t&n,uint32_t&crc){
  if(holds(path)||!ext_||!externalManifest())return false;
  ManifestEntry m;if(!extM_.find(path,m)||m.kind!=want)return false;
  if(want==Kind::Music&&m.stream()&&ext_->cheapRandomRead())return false;
  uint32_t sz=0;if(!ext_->size(path,sz)||sz!=m.size)return false;
  if(stats.used+sz>budget_)return false;
  if(freeFn&&freeFn()<sz+(want==Kind::Sfx?keepFreeSfx:keepFreeAll))return false;
  bool slot=false;for(auto&e:e_)if(!e.used){slot=true;break;}if(!slot)return false;
  n=sz;crc=m.crc;return true;
 }
 void* allocRaw(size_t n){return al_.alloc(n);}
 void releaseRaw(void*p){if(p)al_.release(p);}
 Reader* reader()const{return ext_;}
 bool adopt(const char*path,Kind want,uint8_t*buf,uint32_t n){
  ManifestEntry m;Entry*slot=nullptr;for(auto&e:e_)if(!e.used){slot=&e;break;}
  if(holds(path)||!slot||!extM_.find(path,m)||m.kind!=want||m.size!=n){al_.release(buf);return false;}
  Entry tmp;std::strncpy(tmp.path,path,28);tmp.kind=want;
  if(!parseAll(tmp,buf,n,false)){al_.release(buf);return false;}
  tmp.owned=buf;tmp.data=buf;tmp.size=n;tmp.acct=n;stats.used+=n;commit(slot,tmp,Route::External);return true;
 }
 const SpriteSet* sprites(const char*path){Entry*e=get(path,Kind::Sprite);return e?&e->ss:nullptr;}
 const LayerView* layer(const char*path){Entry*e=get(path,Kind::Layer);return e?&e->lv:nullptr;}
 bool clip(const char*path,ClipHandle&h){
  ManifestEntry me;if(!lookup(path,me)||(me.kind!=Kind::Sfx&&me.kind!=Kind::Music)){fail(path);return false;}
  Entry*e=get(path,me.kind);if(!e)return false;
  h.info=e->ci;h.route=e->route;h.streamed=e->streamed;h.blocks=e->streamed?(BlockProvider*)&e->sb:(BlockProvider*)&e->mb;return true;
 }
 // ストリーム中のものを少しずつ読む（loop() から毎回）。読んだブロック数を返す
 unsigned pump(unsigned maxBlocks=8){unsigned n=0;for(auto&e:e_)if(e.used&&e.streamed)n+=e.sb.pump(maxBlocks);return n;}
 unsigned streamMisses()const{unsigned n=0;for(auto&e:e_)if(e.used&&e.streamed)n+=e.sb.misses;return n;}
 // 場面の始まりに、要る素材を 1 つずつ読む（Wi-Fi は 1 つが数百 ms。呼び出しの合間に進捗の絵を出せる）
 void enqueue(const char*path){if(queueN_<16)queuePaths_[queueN_++]=path;}
 bool loadNext(){ // まだ残りがあれば true
  if(!queueN_)return false;const char*p=queuePaths_[0];for(int i=1;i<queueN_;i++)queuePaths_[i-1]=queuePaths_[i];--queueN_;
  ManifestEntry me;if(lookup(p,me))get(p,me.kind);return queueN_>0;
 }
 private:
 void drop(Entry&e){if(e.owned)al_.release(e.owned);if(e.ring)al_.release(e.ring);if(e.tags)al_.release(e.tags);stats.used=stats.used>=e.acct?stats.used-e.acct:0;++stats.released;e=Entry{};}
 bool lookup(const char*path,ManifestEntry&m)const{return (extM_.count()&&extM_.find(path,m))||biM_.find(path,m);}
 Entry* get(const char*path,Kind want){
  for(auto&e:e_)if(e.used&&e.kind==want&&!std::strncmp(e.path,path,28))return &e;
  ManifestEntry me;if(!lookup(path,me)||me.kind!=want)return fail(path);
  Entry*slot=nullptr;for(auto&e:e_)if(!e.used){slot=&e;break;}
  if(!slot)return fail(path);
  Entry tmp;std::strncpy(tmp.path,path,28);tmp.kind=want;
  if(externalManifest()&&ext_){ManifestEntry xe;if(extM_.find(path,xe)&&xe.kind==want&&tryExternal(tmp,xe)){commit(slot,tmp,Route::External);return slot;}}
  ManifestEntry be;
  if(bi_&&biM_.find(path,be)&&be.kind==want&&tryBuiltin(tmp,be)){commit(slot,tmp,Route::Builtin);return slot;}
  return fail(path);
 }
 Entry* fail(const char*path){++stats.failed;std::strncpy(stats.lastFail,path,28);return nullptr;}
 void commit(Entry*slot,Entry&t,Route r){
  *slot=std::move(t);slot->used=true;slot->route=r;
  // 中の参照（MemBlocks など）は slot の上で作り直す
  fixup(*slot);if(r==Route::External)++stats.externalOk;else ++stats.builtinUsed;
 }
 void fixup(Entry&e){
  if(e.kind==Kind::Sprite)e.ss.parse(e.data,e.size,false);
  else if(e.kind==Kind::Layer)e.lv.parse(e.data,e.size,false);
  else if(!e.streamed)e.mb=MemBlocks(e.data,e.ci);
  else e.sb.open(ext_,e.path,e.ci,e.ring,e.tags,ringBlocks);
 }
 bool parseAll(Entry&e,const uint8_t*d,uint32_t n,bool crc){
  switch(e.kind){
   case Kind::Sprite:{SpriteSet s;return s.parse(d,n,crc);}
   case Kind::Layer:{LayerView l;return l.parse(d,n,crc);}
   default:return ClipInfo::parse(d,n,e.ci,crc);
  }
 }
 bool tryBuiltin(Entry&e,const ManifestEntry&m){
  auto*f=bi_->find(e.path);if(!f||f->size!=m.size)return false;
  if(!parseAll(e,f->data,f->size,true))return false;
  e.data=f->data;e.size=f->size;return true;
 }
 bool tryExternal(Entry&e,const ManifestEntry&m){
  if(!(e.kind==Kind::Music&&m.stream())){   // 丸ごと読む物は、目録の大きさで先に予算と空きを見る（読み口に触らない。裏で曲・壁の絵を取っている間に loop が読み口を待たない＝音が途切れない。結果は今までと同じ: 大きさが違えば下で落ちる）
   if(stats.used+m.size>budget_){++stats.overBudget;return false;}
   if(freeFn&&freeFn()<m.size+(e.kind==Kind::Sfx?keepFreeSfx:keepFreeAll)){++stats.overBudget;return false;}}
  uint32_t n=0;if(!ext_->size(e.path,n)){return false;}
  if(n!=m.size){++stats.sizeMismatch;return false;}
  if(e.kind==Kind::Music&&m.stream()&&ext_->cheapRandomRead()){ // ストリーム: 先頭だけ読み、輪を確保
   uint8_t h[kAudioHeader];
   if(!ext_->read(e.path,0,h,sizeof h)||!ClipInfo::header(h,sizeof h,e.ci)||e.ci.dataOff+e.ci.dataBytes!=n)return false;
   size_t ring=size_t(ringBlocks)*e.ci.blockBytes+size_t(ringBlocks)*4;if(stats.used+ring>budget_){++stats.overBudget;return false;}
   if(freeFn&&freeFn()<ring+keepFreeAll){++stats.overBudget;return false;}
   if(verifyStream&&!verifyWhole(e.path,n,m.crc))return false;
   e.ring=(uint8_t*)al_.alloc(size_t(ringBlocks)*e.ci.blockBytes);e.tags=(uint32_t*)al_.alloc(size_t(ringBlocks)*4);
   if(!e.ring||!e.tags){if(e.ring)al_.release(e.ring);if(e.tags)al_.release(e.tags);e.ring=nullptr;e.tags=nullptr;return false;}
   e.streamed=true;e.size=n;e.data=nullptr;e.acct=uint32_t(ring);stats.used+=ring;++stats.streams;return true;
  }
  if(stats.used+n>budget_){++stats.overBudget;return false;}
  if(freeFn&&freeFn()<n+(e.kind==Kind::Sfx?keepFreeSfx:keepFreeAll)){++stats.overBudget;return false;}
  uint8_t*buf=(uint8_t*)al_.alloc(n);if(!buf)return false;
  if(!ext_->read(e.path,0,buf,n)){al_.release(buf);return false;}
  if(crc32(buf,n)!=m.crc){++stats.crcMismatch;al_.release(buf);return false;}
  if(!parseAll(e,buf,n,false)){al_.release(buf);return false;}
  e.owned=buf;e.data=buf;e.size=n;e.acct=n;stats.used+=n;return true;
 }
 bool verifyWhole(const char*path,uint32_t n,uint32_t want){
  uint8_t chunk[1024];uint32_t crc=0;for(uint32_t off=0;off<n;off+=sizeof chunk){size_t k=std::min<uint32_t>(sizeof chunk,n-off);if(!ext_->read(path,off,chunk,k))return false;crc=crc32(chunk,k,crc);}
  return crc==want;
 }
};
}
