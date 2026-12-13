#include <cstring>
// 素材の形式の読み取り（Python が書いた物を C++ が読む往復）と、読み込みの道（外→本体の予備→無し）。壊れた入力で落ちないこと。
#include "engine_common.hpp"
#include <cstdlib>
using namespace engine;
static const char* kBuiltinFiles[]={"manifest2.bin","spr_main.cds","spr_fx.cds","bg_far.cdl","bg_mid.cdl","tiles.cdl","bgm_dive.cda","sfx_pop.cda","sfx_catch.cda","sfx_warn.cda","sfx_tap.cda"};
static std::vector<std::string> builtinList(){return {kBuiltinFiles,kBuiltinFiles+sizeof(kBuiltinFiles)/sizeof(kBuiltinFiles[0])};}
static void testFormat(){
 Blob m=loadFile(fixture("ext/manifest2.bin"));Manifest man;assert(man.parse(m.data(),m.size()));assert(man.count()==12&&man.packVersion()==1);
 // 目録の全項目: 実ファイルの大きさと CRC が合い、種類どおりに読める
 for(unsigned i=0;i<man.count();i++){
  ManifestEntry e;assert(man.entry(i,e));Blob f=loadFile(fixture(std::string("ext/")+e.path));
  assert(f.size()==e.size&&crc32(f.data(),f.size())==e.crc);
  switch(e.kind){
   case Kind::Sprite:{SpriteSet s;assert(s.parse(f.data(),f.size()));assert(s.spriteCount()>0);break;}
   case Kind::Layer:{LayerView l;assert(l.parse(f.data(),f.size()));break;}
   default:{ClipInfo c;assert(ClipInfo::parse(f.data(),f.size(),c,true));assert(c.role==(e.kind==Kind::Music?1:0));assert(e.stream()==(std::string(e.path)=="bgm_long.cda"));}
  }
 }
 ManifestEntry e;assert(man.find("bgm_long.cda",e)&&e.kind==Kind::Music&&e.stream());assert(!man.find("nope",e));
 // スプライト: 名前・コマ・原点・時間が入力どおり（placeholder の定義）
 Blob b=loadFile(fixture("ext/spr_main.cds"));SpriteSet s;assert(s.parse(b.data(),b.size())&&s.mode()==ModeKey&&s.key()==kDefaultKey);
 assert(s.spriteCount()==5&&s.find("diver_idle")==0&&s.find("fish_aji")>=0&&s.find("fish_star")>=0&&s.find("zzz")==-1);
 SpriteInfo si;assert(s.sprite(0,si)&&std::string(si.name)=="diver_idle"&&si.count==4&&si.loop==0);
 Frame f;assert(s.frame(si.first,f)&&f.w==24&&f.h==24&&f.ox==12&&f.oy==12&&f.ms==180&&f.alpha==nullptr);
 int aji=s.find("fish_aji");s.sprite(aji,si);assert(si.count==3&&si.loop==2);s.frame(si.first,f);assert(f.w==24&&f.h==16&&f.ox==12&&f.oy==8&&f.ms==140);
 int st=s.find("fish_star");s.sprite(st,si);assert(si.count==3);s.frame(si.first,f);assert(f.ms==140&&f.w==24); // MediaForge rgb565 の道
 // rgb565 の道: 透過色 0xF81F の画素が保たれる（左上は魚の外＝透過）
 assert(uint16_t(f.px[0]|(f.px[1]<<8))==kDefaultKey);
 // 色キーに化ける不透明画素は無い（不透明の画素を色キーと同じ値で書かない）。魚の中心は不透明
 { s.frame(si.first,f);uint16_t centre=uint16_t(f.px[(8*24+12)*2]|(f.px[(8*24+12)*2+1]<<8));assert(centre!=kDefaultKey); }
 // 4bit アルファの素材
 Blob fxb=loadFile(fixture("ext/spr_fx.cds"));SpriteSet fx;assert(fx.parse(fxb.data(),fxb.size())&&fx.mode()==ModeA4);int glow=fx.find("glow");SpriteInfo gi;fx.sprite(glow,gi);Frame gf;fx.frame(gi.first,gf);
 assert(gf.alpha!=nullptr&&gf.alpha==gf.px+gf.w*gf.h*2&&gi.count==4);
 uint8_t centre=gf.alpha[(8*16+8)/2];assert(centre!=0);uint8_t corner=gf.alpha[0]>>4;assert(corner==0); // 中心は濃く、角は透明
 // 壊れた入力: 1 ビット反転・全長の途中切り・不正な長さで、false を返し、落ちない（sanitizer でも）
 for(const char*name:{"spr_main.cds","spr_fx.cds","bg_far.cdl","tiles.cdl","sfx_pop.cda","manifest2.bin"}){
  Blob o=loadFile(fixture(std::string("ext/")+name));std::string n=name;
  for(size_t cut=0;cut<o.size();cut+=(cut<200?1:211)){
   std::vector<uint32_t> tmp((cut+3)/4+1);std::memcpy(tmp.data(),o.data(),cut);const uint8_t*d=reinterpret_cast<uint8_t*>(tmp.data());
   SpriteSet a;LayerView l;ClipInfo c;Manifest mm;
   bool ok=n.back()=='s'?a.parse(d,cut):n.back()=='l'?l.parse(d,cut):n.back()=='a'?ClipInfo::parse(d,cut,c,true):mm.parse(d,cut);
   assert(!ok); // 切れたものは通らない
  }
  for(size_t bit=0;bit<std::min<size_t>(o.size(),400)*8;bit+=7){
   Blob x=o;x.data()[bit/8]^=uint8_t(1<<(bit%8));SpriteSet a;LayerView l;ClipInfo c;Manifest mm;
   bool ok=n.back()=='s'?a.parse(x.data(),x.size()):n.back()=='l'?l.parse(x.data(),x.size()):n.back()=='a'?ClipInfo::parse(x.data(),x.size(),c,true):mm.parse(x.data(),x.size());
   if(n!="manifest2.bin"&&bit/8>=(n.back()=='l'?48:16)&&n.back()!='a')assert(!ok); // 本体の 1 ビットの反転は CRC で必ず検出される（スプライト・層）
   if(ok&&n.back()=='s'){Frame f2;for(unsigned i=0;i<a.frameCount();i++)a.frame(i,f2);}  // 通ったなら全コマを読んでも範囲内
  }
 }
 // 奇数アドレスは拒否（ESP32 で 16bit の整列が要る）
 { Blob o=loadFile(fixture("ext/spr_main.cds"));std::vector<uint8_t> odd(o.size()+2);std::memcpy(odd.data()+1,o.data(),o.size());SpriteSet a;
   assert((uintptr_t(odd.data()+1)&1)&&!a.parse(odd.data()+1,o.size()));}
 // 音のヘッダ: 範囲外のループ・ブロックの矛盾は拒否
 { Blob o=loadFile(fixture("ext/sfx_pop.cda"));ClipInfo c;assert(ClipInfo::header(o.data(),o.size(),c));assert(c.rate==16000&&c.codec==1&&c.spb==505&&c.blockBytes==256&&c.loopEnd==0&&c.role==0);
   Blob p=o;p.data()[20]=0xFF;p.data()[21]=0xFF;p.data()[22]=0xFF;assert(!ClipInfo::header(p.data(),p.size(),c)); // loopEnd > total
   p=o;p.data()[26]=3;assert(!ClipInfo::header(p.data(),p.size(),c));                                           // spb が blockBytes と合わない
   p=o;p.data()[8]=1;p.data()[9]=0;p.data()[10]=0;p.data()[11]=0;assert(!ClipInfo::header(p.data(),p.size(),c)); // 標本率が低すぎる
 }
}
static Store* mk(Store&st,Reader*ext,MemReader*bi,size_t budget=8u<<20){st.init(ext,bi,heapAllocator(),budget);st.begin();return &st;}
static void testStoreRoutes(){
 BuiltinSet bs(builtinList());MemReader bi(bs.table.data(),bs.table.size());ClipHandle h;
 { // 外が全部使える: 外から（8MB の予算）。長い曲はストリーム
  DirReader ext(fixture("ext"));Store st;mk(st,&ext,&bi);assert(st.externalManifest());
  auto*sp=st.sprites("spr_main.cds");assert(sp&&sp->find("fish_tai")>=0);assert(st.stats.externalOk==1&&st.stats.builtinUsed==0);
  assert(st.sprites("spr_main.cds")==sp&&st.stats.externalOk==1); // 2 回目は再読み込みしない
  auto*lw=st.layer("bg_wide.cdl");assert(lw&&lw->w==640&&lw->mode==ModeOpaque);
  assert(st.clip("bgm_long.cda",h)&&h.streamed&&h.route==Route::External&&h.info.loopEnd==h.info.total);assert(st.stats.streams==1&&st.stats.used<st.stats.used+1);
  assert(st.stats.used<400000+8192);     // ストリームは輪（8KB 前後）しか持たない
  for(int i=0;i<4;i++)st.pump(8);assert(h.blocks->block(0)!=nullptr);
  assert(st.clip("sfx_pop.cda",h)&&!h.streamed&&h.blocks->block(0)!=nullptr);
  assert(!st.sprites("tiles.cdl")&&st.layer("tiles.cdl")); // 種類が違えば拒否
  assert(!st.layer("no_such.cdl"));
 }
 { // Wi-Fi（細かい読みが高い道）は、ストリームせず全部取る
  DirReader ext(fixture("ext"));ext.cheap=false;Store st;mk(st,&ext,&bi);assert(st.clip("bgm_long.cda",h)&&!h.streamed&&h.route==Route::External);assert(st.stats.used>=268000);assert(h.blocks->block(0));
 }
 { // 裏で取る 2 段（fetchPlan → 読む・照合 → adopt）。目的: Wi-Fi で曲を丸ごと取る間に loop（と音の錠）を止めない（2026-12-14 StopWatch で音が 0.2〜0.7 秒止まった）。
   // 根拠: adopt した後の clip は、今までの clip（その場で丸ごと読む）と同じ中身・同じ予算の数え方になること。安い読み口のストリームは裏で取らない
  DirReader ext(fixture("ext"));ext.cheap=false;Store a;mk(a,&ext,&bi);Store b;mk(b,&ext,&bi);
  uint32_t n=0,crc=0;assert(a.fetchPlan("bgm_long.cda",Kind::Music,n,crc)&&n>=268000);
  uint8_t*buf=(uint8_t*)a.allocRaw(n);assert(buf&&a.reader()->read("bgm_long.cda",0,buf,n)&&engine::crc32(buf,n)==crc);
  assert(a.adopt("bgm_long.cda",Kind::Music,buf,n));assert(!a.fetchPlan("bgm_long.cda",Kind::Music,n,crc));   // 持っている物は取らない
  ClipHandle ha,hb;assert(a.clip("bgm_long.cda",ha)&&b.clip("bgm_long.cda",hb));
  assert(!ha.streamed&&ha.route==Route::External&&a.stats.used==b.stats.used&&ha.info.total==hb.info.total&&ha.info.blockBytes==hb.info.blockBytes);
  for(uint32_t k=0;k<ha.info.blocks()&&k<64;k++)assert(std::memcmp(ha.blocks->block(k),hb.blocks->block(k),ha.info.blockBytes)==0);
  uint8_t*bad=(uint8_t*)a.allocRaw(16);assert(!a.adopt("bgm_long.cda",Kind::Music,bad,16));   // 2 度目・大きさ違いは受け取らず、入れ物を手放す
  DirReader cheap(fixture("ext"));Store c;mk(c,&cheap,&bi);assert(!c.fetchPlan("bgm_long.cda",Kind::Music,n,crc));   // 安い読み口のストリームは今までどおり
 }
 { // 外が全部だめ → 本体の予備。予備に無い大きい素材は無し（落ちない）
  DirReader ext(fixture("ext"));ext.failAll=true;Store st;mk(st,&ext,&bi);assert(!st.externalManifest());
  assert(st.sprites("spr_main.cds")&&st.stats.builtinUsed==1&&st.stats.externalOk==0);
  assert(st.clip("sfx_tap.cda",h)&&h.route==Route::Builtin&&h.blocks->block(0));
  assert(!st.layer("bg_wide.cdl")&&!st.clip("bgm_long.cda",h)&&st.stats.failed==2);
  assert(std::string(st.stats.lastFail)=="bgm_long.cda");
 }
 { // 外の 1 ファイルが壊れている（CRC 不一致）→ そのファイルだけ本体の予備
  DirReader ext(fixture("ext"));ext.corrupt="spr_main.cds";Store st;mk(st,&ext,&bi);assert(st.sprites("spr_main.cds")&&st.stats.crcMismatch==1&&st.stats.builtinUsed==1);
  assert(st.layer("bg_far.cdl")&&st.stats.externalOk==1);
 }
 { // 外の大きさが目録と違う
  DirReader ext(fixture("ext"));ext.shrink="bg_far.cdl";Store st;mk(st,&ext,&bi);assert(st.layer("bg_far.cdl")&&st.stats.sizeMismatch==1&&st.stats.builtinUsed==1);
 }
 { // 予算が小さい: 大きい素材は取らず、予備のあるものは予備へ
  DirReader ext(fixture("ext"));Store st;mk(st,&ext,&bi,10000);assert(st.sprites("spr_main.cds")&&st.stats.overBudget>=1&&st.stats.builtinUsed==1);
  assert(!st.layer("bg_wide.cdl"));assert(st.stats.used<=10000);
 }
 { // 外の目録が無い（古い SD・Wi-Fi が別の物を返す）→ 本体の目録で動く
  DirReader ext(fixture("bi/nonexistent"));Store st;mk(st,&ext,&bi);assert(!st.externalManifest()&&st.sprites("spr_main.cds")&&st.stats.builtinUsed==1);
 }
 { // 道が 1 つも無い: すべて nullptr（描画側は手続きの絵・無音で動く）
  Store st;mk(st,nullptr,nullptr);assert(!st.sprites("spr_main.cds")&&!st.layer("bg_far.cdl")&&!st.clip("sfx_pop.cda",h)&&st.stats.failed==3);
 }
 { // 場面の始まりの先読み: 1 回ごとに 1 つ
  DirReader ext(fixture("ext"));Store st;mk(st,&ext,&bi);st.enqueue("spr_main.cds");st.enqueue("bg_far.cdl");st.enqueue("sfx_pop.cda");
  assert(st.loadNext()&&st.stats.externalOk==1);assert(st.loadNext()&&st.stats.externalOk==2);assert(!st.loadNext()&&st.stats.externalOk==3);assert(!st.loadNext());
 }
 { // 読み出し口の途中で失敗しても予備へ（大きさは返すが読めない道）
  DirReader ext(fixture("ext"));Store st;mk(st,&ext,&bi);ext.failAll=true;assert(st.sprites("spr_main.cds")&&st.stats.builtinUsed==1);
 }
 { // ストリーム中に道が死ぬ（SD 抜け）: 例外なく misses/errors を数える
  DirReader ext(fixture("ext"));Store st;mk(st,&ext,&bi);assert(st.clip("bgm_long.cda",h));st.pump(8);ext.failAll=true;
  Mixer mx;mx.outRate=22050;mx.playMusic(h.info,h.blocks,0,0);int16_t o[2048];for(int i=0;i<40;i++){mx.render(o,2048);st.pump(8);}assert(mx.stats.musicUnderruns>0);
 }
}
int main(){testFormat();testStoreRoutes();std::puts("engine store ok");}
