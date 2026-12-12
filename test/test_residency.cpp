// 素材の置き場（Store の予算 6MB）が、遊び方によって溢れないこと。
// 目的: 全画面を開く→潜水→全画面…の順に実物の pack（build/asset-pack）を取り、使用量の最大が予算の内に収まり、overBudget・failed が 0 であること。
// 根拠: 手放さないと CoreS3 で約 6.19MB・StopWatch（Wi-Fi で丸ごと）で約 5.66MB になり、予算を超えて絵が出ない・曲が鳴らない（従来の英字・トーンへ戻る）不具合があった。
// 手放す決まりの表は include/engine/residency.hpp（firmware と共通）。曲は Mixer が読んでいる間は手放さない。
#include "engine_common.hpp"
#include "engine/residency.hpp"
#include <cstring>
using namespace engine;
static const size_t kBudget=size_t(6)*1024*1024;
static const char* const kScr[]={"scr_title.cdl","scr_harbor.cdl","scr_shop.cdl","scr_gear.cdl","scr_chart.cdl","scr_journal.cdl","scr_newfish.cdl","scr_fish.cdl","scr_storm.cdl"};
static const char* const kSfx8[]={"sfx_basket_in.cda","sfx_beacon_chime.cda","sfx_starbubble_resonance.cda","sfx_warn_near.cda","sfx_bubble_wrap.cda","sfx_bubble_miss.cda","sfx_starbubble_first.cda","sfx_beacon_ignite.cda"};
struct Rig{
 DirReader ext;Store st;Mixer mx;residency::Retirer ret;size_t peak=0;const char* cur=nullptr;char curBuf[40]{};
 std::vector<std::string> sfxAll;
 Rig(bool cheap):ext(PACK_DIR){ext.cheap=cheap;st.init(&ext,nullptr,heapAllocator(),kBudget);st.begin();mx.outRate=22050;
  Manifest m;Blob b=loadFile(std::string(PACK_DIR)+"/manifest2.bin");assert(m.parse(b.data(),b.size()));
  for(unsigned i=0;i<m.count();i++){ManifestEntry e;m.entry(i,e);if(!std::strncmp(e.path,"sfx_",4))sfxAll.push_back(e.path);}}
 void note(){peak=std::max(peak,st.stats.used);}
 void sprites(const char*n){if(!st.sprites(n))printf("FAIL %s used=%zu over=%u\n",n,st.stats.used,st.stats.overBudget);if(!st.holds(n))printf("NOTHELD %s\n",n);assert(st.holds(n));note();}
 void layer(const char*n){assert(st.layer(n));note();}
 void clip(const char*n){ClipHandle h;assert(st.clip(n,h));note();}
 // 曲の切り替え（v2::musicTick と同じ手順）。クロスフェードを鳴らし切ってから sweep
 void music(const char*name){
  char f[40];snprintf(f,sizeof f,"%s.cda",name);ret.cancel(f);ClipHandle h;assert(st.clip(f,h));note();
  if(cur){char o[40];snprintf(o,sizeof o,"%s.cda",cur);ret.retire(st,o);}
  std::strncpy(curBuf,name,sizeof curBuf-1);cur=curBuf;mx.playMusic(h.info,h.blocks,700,700);
  int16_t o[2048];
  for(int i=0;i<4;i++){st.pump(8);mx.render(o,2048);ret.sweep(st,mx);}   // クロスフェードの途中（古い曲は Mixer が読んでいる）
  for(int i=0;i<30;i++){st.pump(8);mx.render(o,2048);ret.sweep(st,mx);}
  assert(ret.pending()==0);   // 鳴り終えたら手放した
 }
 void screens(){
  sprites("spr_scr.cds");sprites("spr_ui.cds");sprites("scr_fx.cds");for(auto s:kScr)layer(s);   // scr_fx.cds: 一枚絵の動き・天気の小さな絵（scenefx。scr_ で始まるので画面の素材と一緒に手放す）
  for(auto m:{"bgm_title","bgm_harbor_day","bgm_shop_dusk","bgm_fishing"})music(m);
 }
 void dive(bool round,bool legacy){
  residency::releaseScreens(st);
  for(auto s:kScr)assert(!st.holds(s));assert(!st.holds("spr_scr.cds"));assert(!st.holds("scr_fx.cds"));
  // 従来の潜水: spr_fx・bg_far・bg_mid は pack に無い（本体の予備だけ）
  if(legacy){for(auto s:{"spr_main.cds","spr_diver.cds","spr_fish.cds","spr_props.cds","spr_hazard.cds"})sprites(s);for(auto s:{"tiles.cdl",round?"bg_wide_r.cdl":"bg_wide.cdl"})layer(s);}
  else{for(auto s:{"spr_ui.cds","spr_diver.cds","spr_fish.cds","spr_props.cds","spr_main.cds","spr_bub.cds","spr_deco.cds"})sprites(s);layer("terrain.cdl");layer(round?"bg_sea_r.cdl":"bg_sea.cdl");}
  for(auto&s:sfxAll)clip(s.c_str());   // 上限: pack の効果音を全部
  for(auto m:{"bgm_shallows","bgm_reef","bgm_deep","bgm_starship","bgm_lowair_layer","bgm_shallows"})music(m);
  residency::releaseDive(st);
  assert(!st.holds("terrain.cdl")&&!st.holds("spr_diver.cds")&&!st.holds("spr_deco.cds")&&!st.holds("tiles.cdl"));assert(st.holds("spr_ui.cds"));
 }
};
static void run(bool cheap,bool round){
 Rig r(cheap);
 for(auto s:kSfx8)r.clip(s);
 size_t base=r.st.stats.used;
 for(int cycle=0;cycle<3;cycle++){r.screens();r.dive(round,cycle==1);}
 r.screens();   // 最後にもう一度全画面
 printf("  cheap=%d round=%d peak=%zu used_now=%zu base=%zu released=%u overBudget=%u failed=%u\n",cheap,round,r.peak,r.st.stats.used,base,r.st.stats.released,r.st.stats.overBudget,r.st.stats.failed);
 assert(r.st.stats.overBudget==0&&r.st.stats.failed==0);
 assert(r.peak<=kBudget);
 // 漏れが無い: 潜水を繰り返しても、画面の状態へ戻したときの使用量は同じ（効果音の分だけ増えるが、それは一度きり）
 size_t a=r.st.stats.used;r.dive(round,false);r.screens();assert(r.st.stats.used==a);
}
// 手放しの単体: 使用量が戻る・builtin は手放さない・鳴っている曲は Retirer が待つ
static void unit(){
 DirReader ext(PACK_DIR);Store st;st.init(&ext,nullptr,heapAllocator(),kBudget);st.begin();
 assert(st.layer("terrain.cdl"));size_t u=st.stats.used;assert(u>500000);   // （パレット化後は約 0.72MB。16bit の束なら 1.44MB）地形の tileset は 390 枚（autotile の素材・層 4 つ＋ダンジョンの船体）で約 1.8MB。台帳に載ることの確認なので 1MB 超なら足りる
 assert(st.release("terrain.cdl")&&st.stats.used==0&&!st.holds("terrain.cdl")&&!st.release("terrain.cdl"));
 assert(st.layer("terrain.cdl")&&st.stats.used==u);   // 取り直せる
 ClipHandle h;assert(st.clip("bgm_title.cda",h));Mixer mx;mx.outRate=22050;mx.playMusic(h.info,h.blocks,0,0);
 residency::Retirer ret;ret.retire(st,"bgm_title.cda");ret.sweep(st,mx);assert(st.holds("bgm_title.cda")&&ret.pending()==1);   // 鳴っている間は手放さない
 for(int i=0;i<3;i++)st.pump(8);mx.stopMusic(10);int16_t o[2048];for(int i=0;i<3;i++){st.pump(8);mx.render(o,2048);}ret.sweep(st,mx);assert(!st.holds("bgm_title.cda")&&ret.pending()==0);
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);puts("residency");unit();
 run(true,false);run(false,true);run(true,true);run(false,false);
 // 参考: 手放さずに全部取ると（従来）予算を超える
 { Rig r(false);for(auto s:kSfx8)r.clip(s);r.sprites("spr_scr.cds");r.sprites("spr_ui.cds");for(auto s:kScr)r.layer(s);
   for(auto s:{"spr_diver.cds","spr_fish.cds","spr_props.cds","spr_main.cds","spr_bub.cds","spr_deco.cds"})r.sprites(s);r.st.layer("terrain.cdl");r.st.layer("bg_sea_r.cdl");   // 予算を超えて取れなくなってもよい（これは参考）
   printf("  (手放さない従来) used=%zu overBudget=%u\n",r.st.stats.used,r.st.stats.overBudget);assert(r.st.stats.overBudget>0||r.st.stats.used>kBudget*8/10);}   // 地形の素材が 2.1MB→1.4MB になり（autotile 化）、手放さない従来でも 9 割は超えない。8 割超えで「手放しが要る」ことは変わらない
 puts("residency ok");
}
