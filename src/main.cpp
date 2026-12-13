#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>
#include "Board.h"
#include "launcher_shim.h"
#include "launcher_assets.h"
#include "launcher_keys.h"   // 設定を開く物理ボタン（CoreS3 電源の短押し・StopWatch 2 キー長押し）
#include "generated_palette.h"
#include "chaos/art.hpp"
#include "chaos/render_cache.hpp"
#include "chaos/scene_art.hpp"
#include <cmath>
#include "chaos/game.hpp"
#include "dive_hud.h"
#include "chaos/save_journal.hpp"
#include "chaos/audio.hpp"
#include "chaos/perf.hpp"
#include "chaos/guide.hpp"
#include <cstring>
using namespace chaos;
namespace v3fw{inline bool active();inline const char* bgm(uint32_t);}namespace scrfw{inline bool onTitle();}   // 定義は dive_v3.h・screens_fw.h
namespace v2{bool active();bool playCue(chaos::Cue);bool musicTick(const char*,uint32_t);bool playNamed(const char*,float,uint8_t);void audioTick(bool);void printStats();void resetStats();void command(const char*);} // 定義は dive_v2.h
static Game game;
static Guide guide;static bool guideSeen=false;
static Performance performance;
struct PerfScope{Metric metric;uint32_t started;explicit PerfScope(Metric m):metric(m),started(micros()){}~PerfScope(){performance.stats[metric].add(micros()-started);}};
static int menuPage=0,gearPage=0,gearConfirm=-1;
static bool stormConfirm=false;static bool setOpen=false;static uint8_t setPage=0;   // 設定の画面（港の上。潜水中は一時停止の上に出す＝divePaused）。setPage: 0 音と画質・1 画質カスタム（StopWatch だけ。CoreS3 は 1 枚）
static bool menuMode(){return game.scene!=Scene::Dive;}
static int screenY(int y){return menuMode()?board::menuY(y):board::oy()+y;}
static void printPerf(){
 Serial.printf("CHAOSDIVING PERF scene=%u heap=%lu psram=%lu stack_words=%lu tiles=%lu worlds=%lu\n",unsigned(game.scene),(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getFreePsram(),(unsigned long)uxTaskGetStackHighWaterMark(nullptr),(unsigned long)performance.tiles,(unsigned long)performance.fullWorlds);
 Serial.printf("render requests=%lu skipped_tiles=%lu skipped_hud=%lu tile_banner_bytes=%llu\n",(unsigned long)performance.tileRequests,(unsigned long)performance.tileSkipped,(unsigned long)performance.hudSkipped,(unsigned long long)performance.pixelBytes);
 v2::printStats();
 for(unsigned i=0;i<MetricCount;i++){const auto&t=performance.stats[i];Serial.printf("%s n=%lu avg_us=%lu p95_upper_us=%lu max_us=%lu\n",metricNames[i],(unsigned long)t.count,(unsigned long)t.mean(),(unsigned long)t.p95(),(unsigned long)t.maximum);}
}
static void testCommand(const char*);
static int diveRest=1;   // 潜水中のループの休み（ms。-1 = 休まず譲るだけ）。1ms で休まない形と同じ速さ（CoreS3 43.1ms・StopWatch 中 53.3ms）で、core 1 の idle も回る
static void pollPerf(){static char command[48];static unsigned len=0;static bool overflow=false;for(int i=0;i<32&&Serial.available();i++){int c=Serial.read();if(c=='\r'||c=='\n'){if(!overflow){command[len]=0;if(!strcmp(command,"perf"))printPerf();else if(!strcmp(command,"perf reset")){performance.clear();v2::resetStats();Serial.println("PERF RESET");}else if(!strncmp(command,"t ",2))testCommand(command+2);else v2::command(command);}len=0;overflow=false;}else if(len+1<sizeof(command)&&!overflow)command[len++]=char(c);else overflow=true;}}
static SaveCursor saveCursor;static bool loadBlocked=false;
static uint32_t boot=0,lastTick=0;
static bool confirmed=false,saveOK=true;
static int droneMode=1,droneDuration=0,droneExcluded=3;
static uint32_t droneTarget=0;static bool droneUpgradePage=false,droneConfirm=false;static unsigned droneUpgradeTab=0;
static uint32_t droneDestination(){return game.validDestination(droneTarget)?droneTarget:game.permanent.beacon;}
static uint32_t lastDroneDraw=0;
static uint16_t pal[12];
static uint8_t art[sizeof(kArt)];
static Banner picture;
static uint8_t audioData[sizeof(kAudio)];
static Sequencer sound(audioData);
static uint8_t soundMode=1;static bool speakerOK=false;
static Camera view{};
static constexpr Viewport viewport=board::round?roundView:coreView;
static TileCache<viewport.cols*viewport.rows> tileCache;
static LastDraw<HudTop> topCache;static LastDraw<HudBottom> bottomCache;
static bool bubbleGesture=false;static uint32_t bubbleDown=0;static int bubbleX=0,bubbleY=0;
static unsigned visualFrame=0;static bool facingLeft=false;static uint32_t lastVisual=0;
static int shownAir=-1,shownReserve=-1;
static uint32_t resultStart=0,lastResultFrame=0;
static bool resultSkipped=false;
static uint32_t pulseAt=0,treeOpenAt=0,treeBuyAt=0;static bool treeDrag=false,treePend=false;static int treePX=0,treePY=0,treeMoved=0;static int lastDigits=0;   // xpStage: 経験の結果 0=まだ・1=見せている・2=済み。pulseAt: 所持金の桁が増えた時刻（強調）
#include "generated_engine.h"
static launcher::assets::Builtin builtin[3+32];static size_t builtinCount=0;
static void buildBuiltin(){builtin[0]={"palette.bin",kPalette,sizeof(kPalette)};builtin[1]={"art.bin",kArt,sizeof(kArt)};builtin[2]={"audio.bin",kAudio,sizeof(kAudio)};builtinCount=3;for(unsigned i=0;i<kEngineFileCount&&builtinCount<sizeof(builtin)/sizeof(builtin[0]);i++)builtin[builtinCount++]={kEngineFiles[i].path,kEngineFiles[i].data,kEngineFiles[i].size};}
static void loadAudio(){
 uint32_t n=0;if(!launcher::assets::size("audio.bin",n)||n!=sizeof(audioData)||!launcher::assets::read("audio.bin",0,audioData,n)||checksum(audioData,n)!=kAudioCRC)memcpy(audioData,kAudio,sizeof(audioData));
 Preferences p;if(p.begin("chaosdiving",true)){soundMode=p.getUChar("sound",1);p.end();}if(soundMode>2)soundMode=1;
 if(soundMode){speakerOK=board::soundBegin();if(speakerOK)board::soundVolume(soundMode==1?32:64);}
}
static void setSoundMode(uint8_t mode,uint32_t now){   // 音 0 切・1 小・2 大（港の札の順送りも、設定の画面の 3 つの札も同じ道。保存は NVS sound）
 soundMode=mode>2?1:mode;board::soundStop();sound.reset(now);
 if(soundMode){if(!speakerOK)speakerOK=board::soundBegin();if(speakerOK)board::soundVolume(soundMode==1?32:64);}
 Preferences p;if(p.begin("chaosdiving",false)){p.putUChar("sound",soundMode);p.end();}
}
// 潜水中（一時停止の上の設定）: スピーカーを止めない（M5.Speaker.stop は曲を流す仕組みごと止め、再開後に音が途切れ・コマが遅くなった。2026-12-13 StopWatch）。音量だけ替え、切は混ぜ手が曲を止める（audioTick）
static void setSoundModeLive(uint8_t mode){
 soundMode=mode>2?1:mode;
 if(soundMode){if(!speakerOK)speakerOK=board::soundBegin();if(speakerOK)board::soundVolume(soundMode==1?32:64);}
 Preferences p;if(p.begin("chaosdiving",false)){p.putUChar("sound",soundMode);p.end();}
}
static void toggleAudio(uint32_t now){setSoundMode(uint8_t((soundMode+1)%3),now);}
static void cue(Cue c,uint32_t now){if(!(soundMode&&speakerOK))return;if(v2::playCue(c))return;sound.trigger(c,now);}
static void audioTick(uint32_t now){PerfScope timing(Audio);
 if(!soundMode||!speakerOK){v2::audioTick(false);return;}
 Track t=Track::Harbor;
 if(!saveOK)t=Track::Silent;
 else if(game.scene==Scene::Dive)t=Track::Dive;
 else if(game.scene==Scene::Fishing)t=Track::Fishing;
 else if(game.scene==Scene::Drone)t=Track::Drone;
 else if(game.scene==Scene::Result){auto phase=resultPhase(game.outcome,now-resultStart,resultSkipped,game.newSpecies||game.newRecords||game.newRelics||game.dunGrantId>=0);t=phase==ResultPhase::Sales?Track::Sales:phase==ResultPhase::Storm||phase==ResultPhase::Rescue?Track::Storm:Track::Silent;}
 // 場面ごとの曲（pack の bgm_*）。nullptr＝曲なし。曲が取れないとき（外の素材が無い）は engineMusic が false で、従来のトーン（t）が鳴る
 const char* bgm=nullptr;bool diveV3=game.scene==Scene::Dive&&v3fw::active();
 if(!saveOK)bgm=nullptr;
 else if(diveV3)bgm=v3fw::bgm(now);
 else if(game.scene==Scene::Dive)bgm="bgm_shallows";
 else if(game.scene==Scene::Fishing)bgm="bgm_fishing";
 else if(game.scene==Scene::Menu)bgm="bgm_shop_dusk";   // 店（寿司屋・夕方）
 else if(game.scene==Scene::Result)bgm=t==Track::Sales?"bgm_shop_dusk":nullptr;   // 売上は店の曲。浮上直後・新しい魚・嵐は曲なし（ジングルが鳴る）
 else if(scrfw::onTitle()&&game.scene==Scene::Harbor)bgm="bgm_title";
 else bgm="bgm_harbor_day";
 bool engineMusic=v2::musicTick(bgm,diveV3&&bgm&&!std::strcmp(bgm,"bgm_lowair_layer")?400:700);v2::audioTick(true);
 if(engineMusic||diveV3)t=Track::Silent; // engine の音楽が鳴る場面（と新しい潜水＝曲なしは意図）は、古い音（トーン）を黙らせる
 if(sound.select(t,now))board::soundStop(0);
 auto play=[](SoundNote note,uint8_t channel){if(!note.changed)return;if(note.midi&&note.duration)board::soundTone(frequency(note.midi),note.duration,channel);else board::soundStop(channel);};
 play(sound.music(now),0);play(sound.effect(now),1);
}
static void loadArt(){uint32_t n=0;if(!launcher::assets::size("art.bin",n)||n!=sizeof(art)||!launcher::assets::read("art.bin",0,art,n)||checksum(art,n)!=kArtCRC)memcpy(art,kArt,sizeof(art));}
static void loadPalette(){
 uint8_t b[sizeof(kPalette)];uint32_t n=0;
 memcpy(b,kPalette,sizeof(b));
 if(launcher::assets::size("palette.bin",n)&&n==sizeof(b)){
  uint8_t tmp[sizeof(b)];
  if(launcher::assets::read("palette.bin",0,tmp,n)&&checksum(tmp,n)==kPaletteCRC)memcpy(b,tmp,n);
 }
 for(int i=0;i<12;i++)pal[i]=uint16_t(b[2*i])|(uint16_t(b[2*i+1])<<8);
}
static SaveSlot readSlot(Preferences&p,const char* key){
 // 大きな一時の物は static に置く（loop のスタック 8KB をあふれさせない。M5OS の ELF でも同じ）
 bool present=p.isKey(key);auto n=p.getBytesLength(key);static JournalRecord buffer;buffer.fill(0);
 if(!present&&!n)return {};
 if(n==0||n>buffer.size()||p.getBytes(key,buffer.data(),n)!=n)return inspectSlot(true,nullptr,0);
 return inspectSlot(true,buffer.data(),n);
}
static bool load(){
 Preferences p;
 // Opening read-write creates an empty app namespace on first use, never erases it.
 if(!p.begin("chaosdiving",false)){loadBlocked=true;return false;}
 static SaveSlot a,b;a=readSlot(p,"a");b=readSlot(p,"b");p.end();
 auto chosen=chooseSlot(a,b);loadBlocked=chosen.state==LoadState::Blocked;
 if(loadBlocked){Serial.println("SAVE BLOCKED: no valid slot; preserving data");return false;}
 saveCursor=chosen.cursor;game=saveCursor.active<0?Game{}:Game(saveCursor.active?b.campaign:a.campaign);
 if(chosen.state==LoadState::Recovered)Serial.println("SAVE RECOVERED: using valid slot");
 return true;
}
static bool save(){PerfScope timing(Save);
 if(loadBlocked)return false;
 static JournalRecord r;r=encodeJournal(game.permanent,saveCursor.next());static Campaign checkCampaign;checkCampaign=Campaign{};uint32_t gen;
 if(!decodeStored(r.data(),r.size(),checkCampaign,gen)||gen!=saveCursor.next())return false;
 Preferences p;if(!p.begin("chaosdiving",false))return false;
 const char* key=saveCursor.destination()?"b":"a";
 bool ok=p.putBytes(key,r.data(),r.size())==r.size();static JournalRecord check;check.fill(0);
 ok=ok&&p.getBytes(key,check.data(),check.size())==check.size()&&check==r;
 p.end();if(ok)saveCursor.committed();return ok;
}
static void loadGuide(){
 guide.skip();
 Preferences p;if(p.begin("chaosdiving",true)){guideSeen=p.getBool("guide1",false);p.end();}
 if(autoGuide(guideSeen,saveCursor.active>=0))guide.open();
}
static void finishGuide(){
 guide.skip();
 if(!guideSeen){Preferences p;if(p.begin("chaosdiving",false)){guideSeen=p.putBool("guide1",true)==1;p.end();}}
}
static bool restoreCampaign(){
 if(!load())return false;
 loadGuide();game.observeClock(board::clock());
 if(game.permanent.mission.paused){resumeMission(game.permanent.mission,game.now);if(!save())return false;}
 if(game.settle()&&!save())return false;
 return true;
}
static bool beginDive(){
 if(game.permanent.day==7&&!stormConfirm){stormConfirm=true;return false;}
 stormConfirm=false;setOpen=false;
 // Persist paused state before the player can enter the sea. On failure remain at harbor.
 if(game.permanent.mission.active){pauseMission(game.permanent.mission,game.now);if(!save()){resumeMission(game.permanent.mission,game.now);saveOK=false;return false;}}
 game.start();return true;
}
static void enterDrone(){droneTarget=0;droneUpgradeTab=0;droneUpgradePage=droneConfirm=false;game.openDrone();}
static constexpr int v2cx0(){return board::round?-32:0;}
static constexpr int v2cy0(){return board::round?-74:0;}
static M5Canvas* hudCanvas=nullptr; // engine v2 の面へ描くとき（HUD を同じ関数で描く）
static void rect(int x,int y,int w,int h,int c){if(hudCanvas){hudCanvas->fillRect(x-v2cx0(),y-v2cy0(),w,h,pal[c]);return;}M5.Display.fillRect(board::ox()+x,screenY(y),w,screenY(y+h)-screenY(y),pal[c]);}
static void textAt(int x,int y,const char*s,int color=10,int size=2){if(hudCanvas){hudCanvas->setTextSize(size);hudCanvas->setTextColor(pal[color]);hudCanvas->setCursor(x-v2cx0(),y-v2cy0());hudCanvas->print(s);return;}M5.Display.setTextSize(size);M5.Display.setTextColor(pal[color]);M5.Display.setCursor(board::ox()+x,screenY(y));M5.Display.print(s);}
static void cell(int p){
 if(p<0||p>=N)return;
 int tx=p%W-view.x,ty=p/W-view.y;
 if(tx<0||tx>=viewport.cols||ty<0||ty>=viewport.rows)return;
 PerfScope timing(TileDraw);++performance.tileRequests;
 auto t=drawTile(game,p,art,visualFrame,facingLeft);
 if(!tileCache.changed(ty*viewport.cols+tx,t)){++performance.tileSkipped;return;}
 ++performance.tiles;performance.pixelBytes+=32*32*2;
 // Internal RAM small tile; no full PSRAM framebuffer or per-pixel panel transactions.
 static lgfx::rgb565_t pixels[32*32];
 for(int y=0;y<16;y++)for(int x=0;x<16;x++){auto c=artColor(art,t[y*16+x]);int i=y*64+x*2;pixels[i]=pixels[i+1]=pixels[i+32]=pixels[i+33]=c;}
 M5.Display.pushImage(board::ox()+viewport.x+tx*32,board::oy()+viewport.y+ty*32,32,32,pixels);
}
static void world(){if(game.scene==Scene::Dive&&v2::active())return;PerfScope timing(World);++performance.fullWorlds;
 view=camera(game.pos,viewport);tileCache.clear();
 M5.Display.startWrite();
 for(int y=0;y<viewport.rows;y++)for(int x=0;x<viewport.cols;x++)cell((view.y+y)*W+view.x+x);
 M5.Display.endWrite();
}
static void updateDive(const DiveVisual&before){
 if(game.scene!=Scene::Dive||v2::active())return;
 auto next=camera(game.pos,viewport);
 if(next.x!=view.x||next.y!=view.y||before.region!=game.region||before.anchor!=game.anchor){world();return;}
 auto dirty=dirtyCells(before,diveVisual(game,visualFrame,facingLeft));
 M5.Display.startWrite();for(int p=0;p<N;p++)if(dirty.bits[p])cell(p);M5.Display.endWrite();
}
static void bannerRows(const Banner&b,int x,int y,int first,int end){PerfScope timing(BannerDraw);
 // Each source row maps to two or three physical rows. Batch those rows in one transfer.
 static lgfx::rgb565_t lines[320*3];
 M5.Display.startWrite();
 for(int row=first;row<end;row++){
  int sy=screenY(y+(row-first)*2),h=screenY(y+(row-first)*2+2)-sy;
  for(int j=0;j<320;j++)lines[j]=artColor(art,b.data[row*160+j/2]);
  for(int n=1;n<h;n++)std::copy_n(lines,320,lines+n*320);
  M5.Display.pushImage(board::ox()+x,sy,320,h,lines);performance.pixelBytes+=uint64_t(320)*h*2;
 }
 M5.Display.endWrite();
}
static void banner(const Banner&b,int x,int y){bannerRows(b,x,y,0,52);}
static void spriteIcon(unsigned off,int x,int y){
 static lgfx::rgb565_t pixels[24*24];
 for(int j=0;j<24;j++)for(int i=0;i<24;i++){auto p=art[off+(j*16/24)*16+i*16/24];pixels[j*24+i]=p==255?pal[0]:artColor(art,p);}
 M5.Display.pushImage(board::ox()+x,screenY(y),24,24,pixels);
}
static int hudSX=0,hudSY=0,hudW=0,hudH=0; // engine v2 の面の画面上の位置と大きさ（hudCanvas があるとき）
static void roundAir(){
 if(!board::round)return;
 int air=std::clamp(game.air*100/game.airMax(),0,100);
 int reserve=int(std::min<int64_t>(100,int64_t(game.reserve())*100/game.airMax()));
 bool changed=!(air==shownAir&&reserve==shownReserve);
 if(!changed&&!hudCanvas)return;
 int cx=M5.Display.width()/2,cy=M5.Display.height()/2;
 bool direct=changed;if(direct){if(hudCanvas)M5.Display.waitDMA();M5.Display.startWrite();}
 for(int i=0;i<100;i++){
  auto color=[&](int a,int r){return i>=a?v2::kOutline:i<std::min(a,r)?(i%2?v2::kTextSub:v2::airColor(a)):v2::airColor(a);};
  uint16_t c=color(air,reserve);
  float theta=(float(i)*2.6f+140.f)*3.14159265f/180.f;
  int x=cx+int(224*cosf(theta)),y=cy+int(224*sinf(theta));
  if(hudCanvas){ // 面に重なる点は面へ（画面へ直接描くと次の転送で消える）。完全に外の点だけ画面へ直接
   bool inside=x-3>=hudSX&&x+3<hudSX+hudW&&y-3>=hudSY&&y+3<hudSY+hudH;
   if(inside||!changed||(shownAir>=0&&c==color(shownAir,shownReserve)))continue;
  }else if(shownAir>=0&&c==color(shownAir,shownReserve))continue;
  M5.Display.fillCircle(x,y,3,c);
 }
 if(direct)M5.Display.endWrite();
 shownAir=air;shownReserve=reserve;
}
static const char* diveHint(){return chaos::diveHint(game);}
static void hudToCanvas();
static void hudImpl(){PerfScope timing(Hud);
 int air=game.air*100/game.airMax(),reserve=game.reserve();
 int w=308*game.air/game.airMax(),r=int(std::min<int64_t>(w,int64_t(308)*reserve/game.airMax()));
 int biome=localBiome(game.map,game.pos),seaTide=int(tide(game.permanent));
 HudTop top;top.air=air;top.day=game.permanent.day;
 if(board::round){top.biome=biome;top.tide=seaTide;top.region=game.region;}
 else{top.cargo=game.cargo;top.capacity=game.capacity();top.bar=w;top.reserve=r;}
 HudBottom bottom;bottom.returning=game.returning;bottom.warning=game.riskyFish>=0||game.air<=reserve;bottom.hint=diveHint();
 if(board::round){bottom.cargo=game.cargo;bottom.capacity=game.capacity();}
 else{bottom.biome=biome;bottom.tide=seaTide;bottom.region=game.region;}
 bool drawTop=topCache.changed(top),drawBottom=bottomCache.changed(bottom);
 if(!drawTop&&!drawBottom)++performance.hudSkipped;
 char s[72];if(!hudCanvas)M5.Display.startWrite();
 if(board::round){
  if(drawTop){rect(0,-74,320,88,11);snprintf(s,sizeof(s),"O2 %d%%  DAY %u/7",air,game.permanent.day);textAt(70,-47,s,10,2);
   // Split the region and tide from biome to avoid clipping long names.
   textAt(84,-25,biomeNames[biome],7,1);snprintf(s,sizeof(s),"#%lu  %s",(unsigned long)game.region,tideName(tide(game.permanent)));textAt(84,-13,s,7,1);}
  if(drawBottom){rect(8,220,304,48,11);snprintf(s,sizeof(s),"BAG %d/%d",game.cargo,game.capacity());textAt(12,225,s,10,1);
   textAt(12,241,bottom.hint,bottom.warning?8:7,1);
   rect(164,220,132,48,0);textAt(182,237,game.returning?"...":"RETURN",7,2);}
 }else{
  if(drawTop){rect(0,0,320,32,11);snprintf(s,sizeof(s),"O2 %d  BAG %d/%d D%d",air,game.cargo,game.capacity(),game.permanent.day);textAt(6,4,s,10,2);
   rect(6,24,308,5,0);if(w>0)rect(6,24,w,5,6);for(int x=6;x<6+r;x+=4)rect(x,24,2,5,9);}
  if(drawBottom){rect(0,192,320,48,11);textAt(8,196,biomeNames[biome],10,1);snprintf(s,sizeof(s),"#%lu %s",(unsigned long)game.region,tideName(tide(game.permanent)));textAt(8,207,s,7,1);
   textAt(8,221,bottom.hint,bottom.warning?8:7,1);rect(204,194,116,44,0);textAt(216,207,game.returning?"...":"RETURN",7,2);}
 }
 if(!hudCanvas)M5.Display.endWrite();if(board::round)roundAir();
}
#include "dive_v2.h"
// v2 の重ね表示は dive_hud.h（毎フレーム Surface へ）。ここは丸い画面で canvas の外にある空気の弧の点だけを画面へ直接描く
static void hudToCanvas(){if(!board::round)return;hudCanvas=&v2::C.canvas;hudSX=v2::C.pres.screenX();hudSY=v2::C.pres.screenY();hudW=v2::cw;hudH=v2::ch;roundAir();hudCanvas=nullptr;}
static bool diveV2(){return saveOK&&game.scene==Scene::Dive&&v2::active();}
static void hud(){if(diveV2())return;hudImpl();} // v2 の潜水画面は frame() の中で描く
static void button(int x,int y,int w,const char* label,int c=6){rect(x,y,w,42,0);textAt(x+8,y+14,label,c);}
static int journalPage=0,recordPage=0,goalPage=0,techPage=0,techConfirm=-1;static uint32_t chartIndex=0;static bool chartScan=false;
static const char* kinds[]={"AJI","TAI","TAKO","STAR"};
// ---- 新しい画面（CoreS3 は src/screens_v3.h・丸い画面は src/screens_round.h）。素材が取れない・従来の画面を残した所は false で、下の従来の draw が描く
// 触る場所の表は機種ごと（名前は同じ）。触りの本体 scrTouch は 1 つで、同じ操作が同じ結果になる
#if defined(APP_BOARD_STOPWATCH)
namespace hits=chaos::scrr;
#else
namespace hits=chaos::scr;
#endif
// 設定の画質の項目（include/chaos/settings.hpp）は dive_v3.h・dive3_view.h の物と同じ
static_assert(chaos::gfxset::kHalf==v3fw::GfxHalf&&chaos::gfxset::kShafts==v3::View::LiteShafts&&chaos::gfxset::kWash==v3::View::LiteWash&&chaos::gfxset::kFar==v3::View::LiteFar&&chaos::gfxset::kDeco==v3::View::LiteDeco&&chaos::gfxset::kDrift==v3::View::LiteDrift,"gfxset の項目が dive_v3.h と違う");
static bool setPlates(){return scrfw::Z.ctx.gf&&s3::setReady(scrfw::Z.ctx);}   // 設定の札の束が読めている（読めないときは港の札が「音」のままで、押すと音を切り替える）
static bool setShown(){return setOpen&&game.scene==Scene::Harbor&&!stormConfirm&&!guide.active&&!scrfw::Z.title&&setPlates();}
static void saveGfx(){Preferences p;if(p.begin("chaosdiving",false)){p.putUChar("gfx",v3fw::gfxLevel);p.putUChar("gfxc",v3fw::gfxCustom);p.end();}}
static void applySetGfx(chaos::gfxset::Gfx g){v3fw::gfxLevel=g.level;v3fw::gfxCustom=g.custom;saveGfx();}   // 潜水中に替わる道は作らない（applyGfx は呼ばない。次の潜水の enter が読む）
static int settingsHit(int x,int y,uint32_t now,bool live=false);
static bool scrResultNew(){return game.scene==Scene::Result&&game.outcome==End::Returned&&!game.newRelics&&!game.newRecords&&!game.analyzed;}
static bool scrActive(){
 if(saveOK&&game.scene!=Scene::Dive&&scrfw::Z.ttl){if(scrfw::Z.title&&game.scene==Scene::Harbor)return true;scrfw::waitPlates();}   // 題の札だけの間（港の札は裏）。題の外を描くなら札を待つ
 if(!saveOK||game.scene==Scene::Dive||!scrfw::ready())return false;   // 潜水中は画面の素材を取らない（予算のため手放してある）
 if(scrfw::Z.title&&game.scene==Scene::Harbor)return true;
 if(stormConfirm&&game.scene==Scene::Harbor)return scrfw::ready2();
 if(guide.active)return scrfw::ready2();   // 遊び方の案内（札が古い組なら従来の英字）
 switch(game.scene){
  case Scene::Harbor:case Scene::Workshop:case Scene::Chart:case Scene::Journal:return true;
  case Scene::Menu:return menuPage<2||scrfw::ready2();case Scene::Result:return scrResultNew()||scrfw::ready2();
  case Scene::Goals:case Scene::Research:case Scene::Lab:case Scene::Drone:case Scene::Fishing:case Scene::Skills:return scrfw::ready2();   // 画面の作り直し 2（札が古い組なら従来の英字）
  default:return false;}
}
// 保存失敗（読めない／保存できない）の新しい画面。札が取れないとき（起動直後で素材が読めない）は false＝従来の英字の画面
static bool scrFail(){return !saveOK&&game.scene!=Scene::Dive&&scrfw::ready2();}
static uint32_t fishDoneAt=0,lastFishTick=0;static unsigned fishDraw=0;
static bool scrFishing(){return game.scene==Scene::Fishing&&scrActive();}   // 新しい釣りの画面（動きは draw で全体を描き直す）
static bool scrDraw(){
 if(scrFail()){scrfw::Z.u2.saveBlocked=loadBlocked;return scrfw::render(game,scrfw::Id::SaveFail,soundMode,speakerOK);}
 if(!scrActive())return false;
 using scrfw::Id;auto&Z=scrfw::Z;Id id=Id::Harbor;
 Z.ui.chartIdx=chartIndex=s3::chartClamp(game,chartIndex);Z.ui.chartScan=chartScan;   // 海図の区（範囲外なら最後の区へ）
 {auto&u=Z.u2;u.goalPage=goalPage;u.recordPage=recordPage;u.techPage=techPage;u.techConfirm=techConfirm;u.droneMode=droneMode;u.droneDuration=droneDuration;u.droneExcluded=droneExcluded;
  u.droneDest=droneDestination();u.droneUpgrade=droneUpgradePage;u.droneConfirm=droneConfirm;u.droneTab=droneUpgradeTab;u.frame=visualFrame;}
 {int dg=0;for(uint64_t v=game.permanent.coins;v;v/=10)++dg;if(dg>lastDigits&&lastDigits)pulseAt=millis();lastDigits=dg;uint32_t pm=millis()-pulseAt;Z.ui.pulseMs=pulseAt&&pm<700?pm+1:0;}   // 桁が増えたら所持金の札を光らせる
 if(game.scene==Scene::Skills){auto&u=Z.u2;const uint32_t t=millis();u.treeMs=t-treeOpenAt;u.treeBuyMs=treeBuyAt&&t-treeBuyAt<900?int(t-treeBuyAt):-1;return scrfw::render(game,Id::Skills,soundMode,speakerOK);}
 if(guide.active&&!(Z.title&&game.scene==Scene::Harbor)){Z.u2.guidePage=int(guide.page);return scrfw::render(game,Id::Guide,soundMode,speakerOK);}   // 遊び方の案内
 if(game.scene==Scene::Result&&!scrResultNew()){   // 嵐・救助・記録や遺物を持ち帰った後: 段（売上・発見・嵐・救助）→ まとめ
  auto ms=millis()-resultStart;auto phase=resultPhase(game.outcome,ms,resultSkipped,game.newSpecies||game.newRecords||game.newRelics||game.dunGrantId>=0);
  Z.u2.resultMs=ms;Z.u2.phase=int(phase);return scrfw::render(game,phase==ResultPhase::Summary?Id::Summary:Id::ResultPhase,soundMode,speakerOK);
 }
 if(game.scene==Scene::Result){   // 新種の画面を 1 つずつ → 売上は港の札に出して港へ
  uint64_t rem=game.newSpecies&~Z.nfDone;
  if(!rem){Z.ui.gain=game.lastValue;Z.nfDone=0;game.next();}
  else{int bit=0;while(!(rem>>bit&1))++bit;Z.ui.nfId=bit;id=Id::NewFish;}
 }
 if(setShown()){auto&u=Z.u2;u.setSound=soundMode;u.setLevel=v3fw::gfxLevel;u.setCustom=v3fw::gfxCustom;u.setPage=board::round?setPage:0;return scrfw::render(game,Id::Settings,soundMode,speakerOK);}   // 設定の画面
 if(game.scene==Scene::Harbor&&id!=Id::NewFish)id=Z.title?Id::Title:stormConfirm?Id::StormConfirm:Id::Harbor;
 else if(game.scene==Scene::Menu)id=menuPage==2?Id::Specialty:menuPage==3?Id::Forecast:Id::Shop;
 else if(game.scene==Scene::Goals)id=Id::Goals;else if(game.scene==Scene::Research)id=Id::Archive;else if(game.scene==Scene::Lab)id=Id::Lab;
 else if(game.scene==Scene::Drone)id=Id::Drone;else if(game.scene==Scene::Fishing)id=Id::Fishing;else if(game.scene==Scene::Workshop)id=Id::Gear;else if(game.scene==Scene::Chart)id=Id::Chart;else if(game.scene==Scene::Journal)id=Id::Journal;
 return scrfw::render(game,id,soundMode,speakerOK);
}
static void draw(){PerfScope timing(Draw);topCache.clear();bottomCache.clear();
 if(scrDraw())return;
 scrfw::legacy();
 if(board::round)M5.Display.fillScreen(0);
 rect(0,0,320,240,11);char s[72];
 if(saveOK&&game.scene==Scene::Dive){if(board::round){shownAir=shownReserve=-1;}if(v3fw::wanted()){topCache.clear();bottomCache.clear();scrfw::Z.title=false;scrfw::unload();v3fw::enter(game);return;}/* 題の印も消す: 戻ったら港へ（題の画面のまま潜る試しの命令 t dive でも） */if(v2::active()){if(board::round)M5.Display.fillScreen(0);topCache.clear();bottomCache.clear();scrfw::unload();v2::enter(game,viewport);return;}world();hud();return;}
 if(v2::C.inDive)scrfw::endDive();
 snprintf(s,sizeof(s),"DAY %u/7  SEA %lu",game.permanent.day,(unsigned long)game.permanent.epoch+1);textAt(8,8,s,10);
 snprintf(s,sizeof(s),"COINS %lu",(unsigned long)game.permanent.coins);textAt(8,30,s,9);
 if(!saveOK){textAt(8,70,loadBlocked?"SAVE UNREADABLE":"SAVE FAILED",8);textAt(8,104,loadBlocked?"Data preserved. Retry load.":"Progress held in memory.",7,1);if(loadBlocked){button(8,194,148,"RETRY");button(164,194,148,"EXIT");}else button(8,190,304,"RETRY SAVE");return;}
 if(stormConfirm&&game.scene==Scene::Harbor){textAt(8,60,"LAST DIVE / DAY 7",8,2);textAt(8,98,"The sea resets after return.",10,1);textAt(8,120,"Gear, stock and records stay.",10,1);textAt(8,142,"UKI returns with partial loot.",7,1);button(8,194,148,"DIVE");button(164,194,148,"CANCEL");return;}
 if(guide.active){
  const auto& page=guidePages[guide.page];
  textAt(8,56,page.title,6,2);
  constexpr unsigned icons[]={ART_DIVER,ART_DIVER,ART_SUSHI_AJI,ART_UKI,ART_STAR,ART_UKI,ART_GOLDEN_KISU};
  static_assert(sizeof(icons)/sizeof(icons[0])==GuideCount);
  spriteIcon(icons[guide.page],280,54);
  for(int i=0;i<4;i++)textAt(8,84+i*20,page.lines[i],10,1);
  rect(8,166,304,4,0);rect(8,166,304*(guide.page+1)/GuideCount,4,6);
  if(guide.page)textAt(8,178,"< PREV",7,1);
  button(8,194,148,"SKIP",7);button(164,194,148,guide.page+1==GuideCount?"PLAY":"NEXT");return;
 }
 if(board::round&&game.scene!=Scene::Harbor){
  textAt(96,-27,"CHAOS DIVING",6,2);
  rect(100,250,120,5,0);rect(100,250,int(game.permanent.day)*120/7,5,game.permanent.day==7?8:6);
  textAt(112,258,"SEA CYCLE",7,1);
 }
 if(game.scene==Scene::Journal){
  textAt(8,54,"FIELD JOURNAL",6);
  for(int k=0;k<4;k++){int id=journalPage*4+k,y=80+k*24;if(id>=SpeciesCount)continue;bool found=game.permanent.speciesSeen&speciesBit(id);if(found)spriteIcon(speciesSprite(id),8,y);else rect(8,y,24,24,0);snprintf(s,sizeof(s),"%02d %s",id+1,found?species[id].name:"UNKNOWN");textAt(40,y+5,s,found?10:5,1);if(found){snprintf(s,sizeof(s),"S%u",species[id].size);textAt(214,y+5,s,7,1);textAt(244,y+5,id>=DiveSpeciesCount?"LINE ONLY":swimName(swimStyle(id)),7,1);}}
  snprintf(s,sizeof(s),"%d/%d  NEXT >",journalPage+1,JournalPages);textAt(180,58,s,7,1);
  textAt(8,176,"HELP >",6,1);snprintf(s,sizeof(s),"REP %u/30",game.permanent.reputation);textAt(84,176,"GOALS >",6,1);textAt(188,176,"RECORDS >",6,1);
  button(8,194,148,"MAP");button(164,194,148,"BACK");return;
 }
 if(game.scene==Scene::Goals){
  textAt(8,54,"EXPLORER GOALS",6,2);snprintf(s,sizeof(s),"%d/%d NEXT >",goalPage+1,GoalCount/2);textAt(220,59,s,7,1);
  for(int row=0;row<2;row++){
   unsigned id=goalPage*2+row;const auto& goal=goals[id];int y=80+row*54;
   auto progress=std::min(goal.target,goalProgress(game.permanent,id));bool claimed=game.permanent.goalsClaimed&(1u<<id);
   textAt(8,y,goal.name,9,1);snprintf(s,sizeof(s),"%u/%u  +%uG +%uP",progress,goal.target,goal.coins,goal.parts);textAt(8,y+15,s,7,1);
   rect(8,y+31,184,6,0);rect(8,y+31,184*progress/goal.target,6,6);
   rect(212,y+8,96,42,0);textAt(220,y+24,claimed?"DONE":progress==goal.target?"CLAIM":"LOCKED",claimed?6:progress==goal.target?9:5,1);
  }
  button(8,194,304,"BOOK");return;
 }
 if(game.scene==Scene::Research){
  textAt(8,54,"STARSHIP ARCHIVE",6);
  snprintf(s,sizeof(s),"%d/6  NEXT >",recordPage+1);textAt(226,59,s,7,1);
  bool relic=recordPage>=3;unsigned id=relic?recordPage-3:recordPage;
  bool known=(relic?game.permanent.relics:game.permanent.records)&(1u<<id);
  textAt(8,86,known?(relic?relicNames[id]:recordTitles[id]):relic?"UNKNOWN RELIC":"ENCRYPTED",known?9:5,2);
  for(int i=0;i<3;i++)textAt(8,120+i*17,known?(relic?relicLines[id][i]:recordLines[id][i]):"----",known?10:5,1);
  if(relic)textAt(8,176,"SEARCH ARCHIVE CACHES",7,1);
  else{snprintf(s,sizeof(s),"TERMINAL SECTOR %d",2+recordPage*3);textAt(8,176,s,7,1);}
  button(8,194,148,"MAP");button(164,194,148,"BACK");return;
 }
 if(game.scene==Scene::Chart){
  if(chartIndex>=uint32_t(SeaZones))chartIndex=SeaZones-1;   // 古い画面（スクリーンが無いときの代わり）。海は 12 区
  snprintf(s,sizeof(s),"SEA ZONE %lu / %d",(unsigned long)chartIndex+1,SeaZones);textAt(8,54,s,6,2);
  snprintf(s,sizeof(s),"VISITED %d  LAMPS %d/3  STARS %d",bitCount(game.permanent.seaVisited),bitCount(game.permanent.seaLamps),bitCount(game.permanent.seaStars));textAt(8,84,s,10,1);
  textAt(8,110,validStart(game.permanent,int(chartIndex))?"START OK":"NO START HERE",10,1);
  textAt(8,172,"< PREV",7,2);textAt(212,172,"NEXT >",7,2);
  button(8,194,304,"BACK");return;
 }
 if(game.scene==Scene::Workshop){
  snprintf(s,sizeof(s),"GEAR / %u P",game.permanent.parts);textAt(8,56,s,6,2);
  textAt(232,58,"NEXT >",7,1);
  const char* names[]={"TANK","REGULATOR","LIGHT","BUBBLE POWER","BUBBLE REACH","BUBBLE SAVER","FINS","BAG","AUTO RETURN"};   // 潜水の装備（rig.hpp の順）。札が取れないときの英字の画面
  for(int j=0;j<2;j++){int k=gearPage*2+j,y=80+j*54;if(k>=dive3::R_COUNT)break;rect(8,y,304,50,0);auto l=game.permanent.rig[size_t(k)];
   snprintf(s,sizeof(s),"%s L%u",names[k],l);textAt(14,y+4,s,10,2);
   if(l>=dive3::rigMax(k))textAt(14,y+29,"MAX",6,1);else{snprintf(s,sizeof(s),"%dG + %uP",dive3::rigCoins(k,l),dive3::rigParts(k,l));textAt(14,y+29,s,9,1);textAt(192,y+26,gearConfirm==k?"CONFIRM":"UPGRADE",6,1);}
  }
  button(8,194,148,"LAB");button(164,194,148,"BACK");return;
 }
 if(game.scene==Scene::Lab){
  const char* branches[]={"DIVE TECH","SHOP TECH","SALVAGE TECH"};
  textAt(8,54,branches[techPage],6,2);textAt(244,59,"NEXT >",7,1);
  for(int j=0;j<2;j++){
   int k=techPage*2+j,y=80+j*54;const auto&t=technologies[k];
   rect(8,y,304,50,0);textAt(14,y+3,t.name,game.hasTech(k)?6:10,1);
   textAt(14,y+16,t.effect,7,1);
   if(game.hasTech(k))textAt(14,y+30,"UNLOCKED",6,1);
   else if(!game.techEligible(k)){
    snprintf(s,sizeof(s),"NEED RECORDS %s%s%s",t.records&1?"1":"",t.records&2?"2":"",t.records&4?"3":"");textAt(14,y+28,s,8,1);
    if(t.star&&!game.permanent.research)textAt(174,y+28,"STAR",8,1);
    if(t.prior&&!(game.permanent.tech&t.prior))textAt(14,y+39,"NEED PRIOR TECH",8,1);
   }else{snprintf(s,sizeof(s),"%uG + %uP",t.coins,t.parts);textAt(14,y+30,s,game.canResearch(k)?9:5,1);textAt(220,y+19,techConfirm==k?"CONFIRM":game.canResearch(k)?"UNLOCK":"SHORT",game.canResearch(k)?6:5,1);}
  }
  button(8,194,148,"GEAR");button(164,194,148,"BACK");return;
 }
 if(game.scene==Scene::Drone){
  const char* mods[]={"LIGHT","CUTTER","THRUST","QUIET"};
  textAt(8,54,"UKI EXPEDITION",6);spriteIcon(ART_UKI,276,50);
  auto& c=game.permanent;
  if(c.rewardReady){
   snprintf(s,sizeof(s),"ROOMS %u  PARTS %u",c.pending.rooms,c.pending.parts);textAt(8,82,s);
   snprintf(s,sizeof(s),"FISH %u/%u/%u",c.pending.fish[0],c.pending.fish[1],c.pending.fish[2]);textAt(8,106,s);
   if(c.pending.obstacle<4){snprintf(s,sizeof(s),"NEED %s",mods[c.pending.obstacle]);textAt(8,132,s,8);}
   button(8,194,148,"CLAIM");button(164,194,148,"BACK");return;
  }
  if(c.mission.active){
   auto reward=simulate(c.mission,game.now);auto remain=durations[c.mission.duration]-elapsed(c.mission,game.now);
   snprintf(s,sizeof(s),"#%lu %u/8 %lus",(unsigned long)c.mission.region,reward.rooms,(unsigned long)remain);textAt(8,88,s);
   rect(8,108,304,8,0);rect(8,108,reward.rooms*38,8,6);
   droneBanner(picture,reward.rooms,visualFrame,art);
   static lgfx::rgb565_t line[320];M5.Display.startWrite();
   for(int row=8;row<42;row++){for(int j=0;j<320;j++)line[j]=artColor(art,picture.data[row*160+j/2]);for(int sy=screenY(120+(row-8)*2);sy<screenY(122+(row-8)*2);sy++)M5.Display.pushImage(board::ox(),sy,320,1,line);}
   M5.Display.endWrite();
   button(164,194,148,"BACK");return;
  }
  if(droneUpgradePage){
   textAt(232,76,"NEXT >",7,1);
   if(droneUpgradeTab){
    unsigned k=droneUpgradeTab-1;snprintf(s,sizeof(s),"%s BACKUP",mods[k]);textAt(8,88,s,9,2);
    textAt(8,118,"Bypass one missing-module",10,1);textAt(8,134,"obstacle per expedition.",10,1);
    if(game.moduleUpgraded(k))textAt(8,160,"INSTALLED",6,2);
    else{snprintf(s,sizeof(s),"%dG + %dP",Game::moduleCoins,Game::moduleParts);textAt(8,160,s,9,2);}
    button(8,194,148,droneConfirm?"CONFIRM":"UPGRADE");button(164,194,148,"BACK");return;
   }
   snprintf(s,sizeof(s),"HULL LEVEL %u / 2",c.droneLevel);textAt(8,84,s,9,2);
   snprintf(s,sizeof(s),"DURABILITY %u",2+c.droneLevel);textAt(8,110,s,6,2);
   if(c.droneLevel<2){snprintf(s,sizeof(s),"%uG + %uP",100*(c.droneLevel+1),3*(c.droneLevel+1));textAt(8,140,s,10,2);}
   else textAt(8,140,"MAX LEVEL",7,2);
   if(!c.beacon)textAt(8,164,"LIGHT A BEACON",8,1);
   button(8,194,148,droneConfirm?"CONFIRM":"UPGRADE");button(164,194,148,"BACK");return;
  }
  if(!c.beacon)textAt(8,76,"LIGHT A BEACON",8,1);
  else if(!validClock(game.now))textAt(8,76,"RTC NOT SET",8,1);
  else if(!droneMode&&!(c.speciesSeen&7))textAt(8,76,"DISCOVER FISH FIRST",8,1);
  else textAt(8,76,"HULL > (TOP RIGHT)",7,1);
  button(8,88,148,droneMode?"SURVEY":"COLLECT");
  const char* times[]={"5 MIN","1 HOUR","8 HOURS"};button(164,88,148,times[droneDuration]);
  auto dest=droneDestination();snprintf(s,sizeof(s),"TO %lu",(unsigned long)dest);button(8,134,148,s);
  snprintf(s,sizeof(s),"- %s%s",mods[droneExcluded],game.moduleUpgraded(droneExcluded)?" +":"");button(164,134,148,s);
  if(dest){auto plan=game.planMission(droneMode,droneDuration,droneExcluded,dest);snprintf(s,sizeof(s),"%s  OMIT TIP %s",biomeNames[plan.biome],mods[game.recommendedModuleOmit(plan)]);textAt(8,180,s,7,1);}
  button(8,194,148,"SEND");button(164,194,148,"BACK");return;
 }
 if(game.scene==Scene::Menu){
  snprintf(s,sizeof(s),"REQUEST %s",kinds[game.permanent.request]);textAt(8,56,s,6);textAt(232,59,"NEXT >",7,1);
  constexpr unsigned dishes[]={ART_SUSHI_AJI,ART_SUSHI_TAI,ART_SUSHI_TAKO,ART_SUSHI_STAR};
  if(menuPage==3){auto forecast=game.forecast();textAt(8,80,"CURRENT STOCK / NEXT SALE",6,1);for(int k=0;k<4;k++){snprintf(s,sizeof(s),"%s %u DISHES",kinds[k],forecast.sold[k]);textAt(8+(k%2)*156,102+(k/2)*22,s,10,1);}snprintf(s,sizeof(s),"EST. +%d G",forecast.coins);textAt(8,154,s,9,2);textAt(8,180,"Before new dive catch",7,1);button(8,194,304,"BACK");return;}
  if(menuPage==2){
   for(int j=0;j<SpecialtyCount;j++){int y=80+j*54;const auto& sp=specialties[j];rect(8,y,304,50,0);spriteIcon(j==0?ART_SUSHI_MAGURO:ART_SUSHI_IKA,12,y+3);
    snprintf(s,sizeof(s),"%s %u+%u %uG",sp.name,game.permanent.specialtyStock[j]-game.permanent.specialtyPremium[j],game.permanent.specialtyPremium[j],sp.price);textAt(44,y+4,s,10,1);
    rect(12,y+27,188,22,11);textAt(18,y+34,game.specialtyOn(j)?"AUTO ON":"AUTO OFF",game.specialtyOn(j)?6:5,1);
    rect(212,y+15,96,34,11);textAt(228,y+24,"SELL",9,2);
   }
   button(8,194,304,"BACK");return;
  }
  for(int j=0;j<2;j++){
   int k=menuPage*2+j,y=80+j*54;rect(8,y,304,50,0);spriteIcon(dishes[k],12,y+3);
   snprintf(s,sizeof(s),"%s %u+%u D%d",kinds[k],game.permanent.stock[k]-game.permanent.premium[k],game.permanent.premium[k],game.demand(k));textAt(44,y+4,s,10,1);
   rect(44,y+15,64,34,11);textAt(48,y+25,game.permanent.excluded==k?"OFF":"ON",game.permanent.excluded==k?5:6,2);
   rect(112,y+15,94,34,11);textAt(118,y+26,game.permanent.signature==k?"STAR *":"SIGN",7,1);
   rect(212,y+15,96,34,11);textAt(228,y+24,"SELL",9,2);
  }
  button(8,194,304,"BACK");return;
 }
 if(game.scene==Scene::Fishing){   // 釣りの絵（札・下地）が取れないとき。遊べるのは新しい画面だけ
  textAt(8,58,"FISHING",6,2);textAt(8,100,"ART PACK NEEDED",7,1);button(164,194,148,"BACK",7);return;
 }
 if(game.scene==Scene::Result){
  auto ms=millis()-resultStart;
  auto phase=resultPhase(game.outcome,ms,resultSkipped,game.newSpecies||game.newRecords||game.newRelics||game.dunGrantId>=0);
  if(phase!=ResultPhase::Summary){
   unsigned f=ms/200;
   textAt(8,54,phase==ResultPhase::Sales?"AWAYA / OPEN":phase==ResultPhase::Storm?"CHAOS STORM":phase==ResultPhase::Discovery?"NEW DISCOVERY":"RESCUE",phase==ResultPhase::Storm?8:6,2);
   // Banner is 8320 bytes, allocate static scratch instead of on the loop stack.
   if(phase==ResultPhase::Sales)salesBanner(picture,game.sold,game.permanent.reputation,f,art,game.specialtySold);
   else if(phase==ResultPhase::Discovery)discoveryBanner(picture,game.newSpecies,game.newRelics,game.newRecords,f,art);
   else if(phase==ResultPhase::Storm)stormBanner(picture,game.permanent.reputation,f,art);
   else rescueBanner(picture,f,art);
   banner(picture,0,76);button(8,194,304,"SKIP");return;
  }
  textAt(8,60,game.outcome==End::Storm?"CHAOS STORM":game.outcome==End::Lost?"RESCUED / NEW SEA":"SUSHI SALES",7);
  snprintf(s,sizeof(s),"+%d COINS",game.lastValue);textAt(8,86,s,9);
  if(game.newRelics)textAt(8,108,"NEW STARSHIP RELIC",9);else if(game.newRecords)textAt(8,108,"NEW STARSHIP RECORD",6);else if(game.newSpecies){snprintf(s,sizeof(s),"NEW FISH TYPES %u",bitCount(game.newSpecies));textAt(8,108,s,6);}else if(game.analyzed)textAt(8,108,"STAR RESEARCH!",6);else if(game.requestDone){snprintf(s,sizeof(s),"REQUEST +%d G",game.requestReward());textAt(8,108,s,6);}
  snprintf(s,sizeof(s),"SOLD %u / %u / %u / %u",game.sold[0],game.sold[1],game.sold[2],game.sold[3]);textAt(8,132,s,10,1);snprintf(s,sizeof(s),"MAGURO %u  IKA %u",game.specialtySold[0],game.specialtySold[1]);textAt(8,144,s,9,1);
  snprintf(s,sizeof(s),"BEACON %lu",(unsigned long)game.permanent.beacon);textAt(8,154,s,6);if(game.coastalParts)textAt(8,179,"COASTAL SALVAGE +1P",7,1);else if(game.outcome!=End::Lost&&game.recoveredCount){snprintf(s,sizeof(s),"SALVAGE +%uP / +%uG",game.facilityParts,game.facilityCoins);textAt(8,179,s,7,1);}button(8,194,304,"CONTINUE");return;
 }
 if(board::round){
  textAt(112,-32,"AWAYA",6,2);
  snprintf(s,sizeof(s),"DAY %u/7  %luG",game.permanent.day,(unsigned long)game.permanent.coins);textAt(92,-14,s,9,1);
  harbor(picture,game.permanent.reputation,game.permanent.day==7,0,art);banner(picture,0,0);
  rect(0,76,320,20,11);snprintf(s,sizeof(s),"BEACON %lu  %s",(unsigned long)game.permanent.beacon,tideName(tide(game.permanent)));textAt(12,79,s,7,1);
  if(game.permanent.day==7)textAt(188,88,"STORM TODAY",8,1);
  for(auto b:roundHarbor){const char* title=b.action==HarborAction::Sound?(!speakerOK&&soundMode?"SND N/A":soundMode==0?"SND OFF":soundMode==1?"SND LOW":"SND HIGH"):b.label;
   rect(b.box.x,b.box.y,b.box.w,b.box.h,0);textAt(b.box.x+8,b.box.y+14,title,b.action==HarborAction::Exit?7:6,b.action==HarborAction::Sound?1:2);}
  return;
 }
 harbor(picture,game.permanent.reputation,game.permanent.day==7,0,art);banner(picture,0,0);
 rect(0,0,320,20,11);snprintf(s,sizeof(s),"DAY %u/7   %lu G",game.permanent.day,(unsigned long)game.permanent.coins);textAt(8,4,s,10,1);
 rect(232,0,88,20,0);textAt(238,5,!speakerOK&&soundMode?"SND N/A":soundMode==0?"SND OFF":soundMode==1?"SND LOW":"SND HIGH",7,1);
 rect(0,76,320,30,11);textAt(235,80,"BOOK >",7,1);
 snprintf(s,sizeof(s),"BEACON %lu  %s",(unsigned long)game.permanent.beacon,tideName(tide(game.permanent)));textAt(8,80,s,7,1);
 if(game.permanent.day==7)textAt(8,94,"STORM AFTER THIS DIVE!",8,1);
 button(8,108,148,"DIVE");button(164,108,148,"MENU");button(8,151,148,"FISH");button(164,151,148,"DRONE");button(8,194,148,"GEAR");button(164,194,148,"LAUNCHER",7);
}
// 新しい画面の触り。見た目の枠と同じ表（chaos/screen_hits.hpp）で当てる。決まり（game・お金・装備・図鑑・セーブ）は従来のまま。true=この触りは新しい画面が受けた
// スキルツリーを開く（focus=最初に見せるマス。-1 は根）。地図の中心とその札を決める
static void openTree(int focus,uint32_t now){
 game.openSkills(focus);if(game.scene!=Scene::Skills)return;auto&u=scrfw::Z.u2;const int f=focus>=0&&focus<chaos::sk::NodeCount?focus:0;
 u.treeX=chaos::sk::def(f).x;u.treeY=chaos::sk::def(f).y;u.treeSel=focus>=0?focus:-1;u.treeAll=false;treeOpenAt=now;treeBuyAt=0;
}
static bool scrTouch(int x,int y,uint32_t now){
 using namespace hits;using chaos::scr::Harbor;auto&Z=scrfw::Z;auto&U=Z.ui;
 if(scrFail()){   // 保存失敗: 読めない（もう一度・やめる）／保存できない（もう一度保存）。決まりは従来の英字の画面と同じ
  if(loadBlocked){if(sfRetry.contains(x,y)){saveOK=restoreCampaign();draw();}else if(sfExit.contains(x,y)){board::soundStop();launcher::back();}}
  else if(sfSave.contains(x,y)){saveOK=save();draw();}
  return true;}
 if(!scrActive())return false;
 if(Z.title&&game.scene==Scene::Harbor){if(scrfw::leaveTitle()){Z.title=false;draw();}return true;}   // 港の札がまだなら LOADING で待つ（pump が閉じる）
 if(guide.active){   // 遊び方の案内: とばす・つぎへ（最後は あそぶ）・もどる（2 ページ目から）。決まりは従来の英字の画面と同じ
  if(gdSkip.contains(x,y)){finishGuide();draw();}
  else if(gdNext.contains(x,y)){if(guide.advance())finishGuide();draw();}
  else if(guide.page&&gdPrev.contains(x,y)){guide.back();draw();}
  return true;}
 switch(game.scene){
  case Scene::Harbor:{
   if(setShown()){const int r=settingsHit(x,y,now);if(r==2)setOpen=false;if(r)draw();return true;}   // 設定の画面: 音（切・小・大）・画質。変えたらすぐ保存。戻る（StopWatch の 2 枚目は 1 枚目へ）
   if(stormConfirm){   // 7 日目の最後の潜水の確認（潜る・やめる）
    if(stGo.contains(x,y)){if(beginDive())lastTick=now;draw();}else if(stNo.contains(x,y)){stormConfirm=false;draw();}
    return true;}
   auto h=harborAt(x,y);if(h==Harbor::None)return true;U.gain=0;
   switch(h){
    case Harbor::Exit:board::soundStop();launcher::back();return true;
    case Harbor::Gear:gearPage=0;gearConfirm=-1;U.gearSel=0;U.gearPage=chaos::WsFirst;game.openWorkshop();break;
    case Harbor::Book:journalPage=0;U.jPage=0;U.jSel=-1;game.openJournal();break;
    case Harbor::Sound:if(setPlates()){setOpen=true;setPage=0;}else toggleAudio(now);break;   // 設定の札が読めていれば設定の画面・読めなければ今までどおり音の切り替え
    case Harbor::Shop:menuPage=0;U.shopArm=-1;game.openMenu();break;
    case Harbor::Dive:if(game.permanent.seaLamps){chartIndex=uint32_t(chaos::startZone(game.permanent));chartScan=false;game.openChart();}   // 灯標を灯していれば海図で出発点を選ぶ（既定は灯した最も深い所）
     else{game.permanent.seaStart=0;if(beginDive())lastTick=now;}break;
    case Harbor::Fish:game.openFishing();break;
    case Harbor::Skill:openTree(-1,now);break;
    case Harbor::Uki:enterDrone();break;
    default:return true;
   }
   draw();return true;}
  case Scene::Menu:{
   if(kBack.contains(x,y)){U.shopArm=-1;game.next();draw();return true;}
   if(menuPage>=2){   // 名物（2）・売上の見込み（3）。右下で 名物 → 見込み → 店
    if(kFootR.contains(x,y)){menuPage=menuPage==2?3:0;draw();return true;}
    if(menuPage==2)for(int j=0;j<SpecialtyCount;j++){
     bool tog=spTog(j).contains(x,y),sell=spSell(j).contains(x,y);if(!tog&&!sell)continue;
     if(sell?game.marketSpecialty(j):game.toggleSpecialty(j))saveOK=save();draw();return true;}
    return true;}
   if(sSpec.contains(x,y)){U.shopArm=-1;menuPage=2;draw();return true;}   // 名物・見込み（素材が古い組のときだけ従来の英字）
   int i=shopCard(x,y);auto d=s3::dishes(game);
   if(i>=0&&i<d.n){   // 1 回目: 看板にする → 2 回目: 「外す?」→ 3 回目: 皿を外す（研究室の「決定する→実行」と同じ 2 段）。外すと外していた皿が戻る
    int k=d.k[i];
    if(U.shopArm==k&&s3::canExclude(game)){if(game.chooseExcluded(k)){saveOK=save();if(saveOK)cue(Cue::Unlock,now);}U.shopArm=-1;}
    else if(game.permanent.signature==k&&s3::canExclude(game))U.shopArm=k;
    else{U.shopArm=-1;if(game.chooseSignature(k))saveOK=save();}
    draw();return true;}
   U.shopArm=-1;
   if(sOpen.contains(x,y)){   // 店を開ける: 今ある皿をすべて売る（従来の SELL を皿の数だけ）
    bool sold=false;for(int j=0;j<d.n;j++)for(int n=0;n<1000&&game.market(d.k[j]);n++)sold=true;
    if(sold){saveOK=save();if(saveOK)cue(Cue::Reward,now);}draw();return true;}
   return true;}
  case Scene::Workshop:{
   if(U.gearPage<chaos::WsFirst)U.gearPage=chaos::WsFirst;
   if(kBack.contains(x,y)){game.next();draw();return true;}
   if(gLab.contains(x,y)){techPage=0;techConfirm=-1;game.openLab();draw();return true;}
   if(jPrev.contains(x,y)||jNext.contains(x,y)){const int n=chaos::WsPages-chaos::WsFirst;const int d=jNext.contains(x,y)?1:n-1;U.gearPage=chaos::WsFirst+(U.gearPage-chaos::WsFirst+d)%n;U.gearSel=0;draw();return true;}   // 頁: 艇体・艇の部品・スーツ・衣装（◀ ▶）。装備 9 部品はスキルツリーへ移った
   {   // 艇体・艇の部品・スーツ・衣装（workshop_rows.hpp）。建てる・のる・強くする・着る
    int r=gearRow6(x,y);if(r>=0&&r<chaos::wsRowCount(U.gearPage)){U.gearSel=r;draw();return true;}
    if(gUp.contains(x,y)){if(chaos::wsAct(game,U.gearPage,std::clamp(U.gearSel,0,chaos::wsRowCount(U.gearPage)-1))){saveOK=save();if(saveOK)cue(Cue::Unlock,now);}draw();return true;}
   }
   return true;}
  case Scene::Chart:{
   if(kBack.contains(x,y)){game.next();draw();return true;}
   if(cGo.contains(x,y)){if(chaos::validStart(game.permanent,int(chartIndex))){game.permanent.seaStart=uint8_t(chartIndex);game.next();if(beginDive())lastTick=now;}draw();return true;}   // 港か灯した星灯標の区から潜る
   if(jPrev.contains(x,y)){if(chartIndex>0)--chartIndex;draw();return true;}   // 前の区・次の区（古い画面の PREV・NEXT と同じ範囲）
   if(jNext.contains(x,y)){if(chartIndex+1<uint32_t(chaos::SeaZones))++chartIndex;draw();return true;}
   return true;}
  case Scene::Journal:{
   const int pages=(SpeciesCount+kJournalPerPage-1)/kJournalPerPage;
   if(kBack.contains(x,y)){game.next();draw();return true;}
   if(jPrev.contains(x,y)){U.jPage=(U.jPage+pages-1)%pages;U.jSel=-1;draw();return true;}
   if(jNext.contains(x,y)){U.jPage=(U.jPage+1)%pages;U.jSel=-1;draw();return true;}
   if(jGoal.contains(x,y)){goalPage=0;game.openGoals();draw();return true;}
   if(jMap.contains(x,y)){chartIndex=uint32_t(chaos::startZone(game.permanent));chartScan=false;game.openChart();draw();return true;}
   if(jRec.contains(x,y)){recordPage=0;game.openResearch();draw();return true;}
   if(jHelp.contains(x,y)){guide.open();draw();return true;}
   int i=journalCard(x,y);if(i>=0&&U.jPage*kJournalPerPage+i<SpeciesCount){U.jSel=U.jPage*kJournalPerPage+i;draw();return true;}
   return true;}
  case Scene::Skills:{   // スキルツリー: もどる・全体／近く・覚える・地図（タップで選ぶ。ドラッグは下の 触り の外で動かす）
   auto&u2=Z.u2;const auto G=s3::sv::tgeo(board::round);
   if(G.back.contains(x,y)){game.next();saveOK=save();draw();return true;}
   if(G.all.contains(x,y)){u2.treeAll=!u2.treeAll;draw();return true;}
   if(G.buy.contains(x,y)){if(u2.treeSel>=0&&game.buyNode(u2.treeSel)){saveOK=save();if(saveOK){cue(Cue::Unlock,now);treeBuyAt=now;}}draw();return true;}
   if(u2.treeSel>=0&&G.card.contains(x,y))return true;   // 札の上は地図ではない
   if(G.map.contains(x,y)){treePend=true;treePX=x;treePY=y;treeMoved=0;}   // マスを選ぶのは指を離したとき（動かしたのは選ばない）
   return true;}
  case Scene::Result:
   if(!scrResultNew()){   // 段（売上・発見・嵐・救助）はとばす・まとめは港へ。どこでも
    if(resultPhase(game.outcome,now-resultStart,resultSkipped,game.newSpecies||game.newRecords||game.newRelics||game.dunGrantId>=0)!=ResultPhase::Summary)resultSkipped=true;else game.next();
    draw();return true;}
   Z.nfDone|=uint64_t(1)<<U.nfId;draw();return true;   // 新しい魚の画面: どこでも触れば次へ
  // ---- 画面の作り直し 2。決まりは従来の触りと同じ（場所だけ新しい絵に合わせる）
  case Scene::Goals:{
   const int pages=GoalCount/2;
   if(kBack.contains(x,y)){game.backToBook();draw();return true;}
   if(jPrev.contains(x,y)){goalPage=(goalPage+pages-1)%pages;draw();return true;}
   if(jNext.contains(x,y)){goalPage=(goalPage+1)%pages;draw();return true;}
   int row=rowButton(x,y);if(row>=0){if(game.claimGoal(goalPage*2+row)){saveOK=save();if(saveOK)cue(Cue::Reward,now);}draw();}
   return true;}
  case Scene::Research:{
   if(kBack.contains(x,y)){game.next();draw();return true;}
   if(kFootR.contains(x,y)){chartIndex=uint32_t(chaos::startZone(game.permanent));chartScan=false;game.openChart();draw();return true;}
   if(jPrev.contains(x,y)){recordPage=(recordPage+5)%6;draw();return true;}
   if(jNext.contains(x,y)){recordPage=(recordPage+1)%6;draw();return true;}
   return true;}
  case Scene::Lab:{
   if(kBack.contains(x,y)){techConfirm=-1;game.next();draw();return true;}
   if(kFootR.contains(x,y)){techConfirm=-1;gearPage=0;gearConfirm=-1;U.gearSel=0;U.gearPage=chaos::WsFirst;game.openWorkshop();draw();return true;}
   int tab=labTab(x,y);if(tab>=0){techPage=tab;techConfirm=-1;draw();return true;}
   int row=rowAt(x,y);if(row>=0){int k=techPage*2+row;   // 1 回目で「決定する」・2 回目で研究
    if(game.canResearch(k)){if(techConfirm==k){if(game.unlockTech(k)){saveOK=save();if(saveOK)cue(Cue::Unlock,now);}techConfirm=-1;}else techConfirm=k;}
    else techConfirm=-1;draw();}
   return true;}
  case Scene::Drone:{
   bool busy=game.permanent.mission.active||game.permanent.rewardReady;
   if(droneUpgradePage&&!busy){   // 強化（船体・道具の予備 4 つ）
    if(kBack.contains(x,y)){droneUpgradePage=droneConfirm=false;draw();}
    else if(dHull.contains(x,y)){droneUpgradeTab=(droneUpgradeTab+1)%5;droneConfirm=false;draw();}
    else if(dSend.contains(x,y)){if(droneConfirm){if(droneUpgradeTab?game.upgradeModule(droneUpgradeTab-1):game.upgradeDrone()){saveOK=save();if(saveOK)cue(Cue::Unlock,now);}droneConfirm=false;}else droneConfirm=true;draw();}
    return true;}
   if(kBack.contains(x,y)){game.next();draw();return true;}
   if(dSend.contains(x,y)&&!game.permanent.mission.active){if(game.permanent.rewardReady){if(game.claim()){saveOK=save();if(saveOK)cue(Cue::Reward,now);}}else if(game.dispatch(droneMode,droneDuration,droneExcluded,droneDestination()))saveOK=save();draw();return true;}
   if(busy)return true;
   if(dHull.contains(x,y)){droneUpgradePage=true;droneUpgradeTab=0;droneConfirm=false;draw();return true;}
   switch(droneOpt(x,y)){
    case 0:droneMode=1-droneMode;break;
    case 1:droneDuration=(droneDuration+1)%3;break;
    case 2:{auto dest=droneDestination();droneTarget=dest>3?dest-3:game.permanent.beacon;break;}
    case 3:droneExcluded=(droneExcluded+1)%4;break;
    default:return true;}
   draw();return true;}
  case Scene::Fishing:{   // 釣り（F1）。落とす・引き上げの間は触りが寄せる向き（tick が読む）。水面ではタップで弾く。下の 3 つは投げていないときだけ
   if(game.fishIdle()){
    if(game.fs.phase==chaos::fish2::Phase::Done&&now-fishDoneAt<600)return true;   // 弾いた最後のタップがそのままボタンに当たらないように
    if(fBack.contains(x,y)){game.next();draw();}
    else if(fTree.contains(x,y)){openTree(chaos::sk::N_HUBF,now);draw();}
    else if(fAway.contains(x,y)&&game.awayPending()){if(game.collectAway()){saveOK=save();if(saveOK)cue(Cue::Reward,now);}draw();}   // 留守の間の釣果（ウキの群れ）を受け取る
    else if(fCast.contains(x,y)){bool got=game.awayPending()&&game.collectAway();if(game.castLine()){lastFishTick=now;fishDraw=0;draw();}else if(got){saveOK=save();draw();}}   // 投げると、留守の釣果も受け取る
    return true;}
   if(game.fs.phase==chaos::fish2::Phase::Splash&&game.fishTap())draw();
   return true;}
  default:return false;
 }
}
// 丸い画面のボタン（A 黄・B 青）。画面の同じ場所を押したのと同じ道を通す（別の決まりを作らない）:
//  ページのある画面（図鑑・目標・星船の記録・海図）は A＝次 ▶・B＝前 ◀。研究室は A/B で見出しを送る。ウキの強化は A＝次。
//  どこでも触れば進む画面（題・新しい魚・結果の段・まとめ）は A/B でも進む。ほかの画面では何もしない（押し間違いで売る・強くするが起きない）
// 物理ボタンで設定を開く・閉じる（launcher_keys.h。全アプリ共通の決まり: CoreS3 電源の短押し・StopWatch 2 キー長押し）。
// 題の画面・港と港から入る画面（工房・図鑑・海図・研究・研究室・目標・技）から開ける（港へ戻して開く）。潜水・釣り・結果・店・ドローンの最中と、案内・嵐の確認の間は開かない
static void settingsToggle();
// 設定の画面の触り（港の上と、潜水の一時停止の上で同じ）。0 何もしない・1 変えた（描き直す）・2 閉じる
static int settingsHit(int x,int y,uint32_t now,bool live){   // live: 潜水中（スピーカーを止めない音の道）
 using namespace chaos::gfxset;using namespace hits;const Gfx cur{v3fw::gfxLevel,v3fw::gfxCustom};
 if(kBack.contains(x,y)){if(board::round&&setPage){setPage=0;return 1;}return 2;}   // 2 枚目（StopWatch）は 1 枚目へ・1 枚目は閉じる
 int i=-1;
#if defined(APP_BOARD_STOPWATCH)
 if(setPage==0){
  i=setSndAt(x,y);if(i>=0){if(live)setSoundModeLive(uint8_t(i));else setSoundMode(uint8_t(i),now);return 1;}
  i=setGfxAt(x,y);if(i>=0){applySetGfx(pickPreset(i));return 1;}
  if(setCus.contains(x,y)){setPage=1;return 1;}
 }else{i=setTogAt(x,y);if(i>=0){applySetGfx(toggle(cur,kItemsRound[i]));return 1;}}
#else
 i=setSndAt(x,y);if(i>=0){if(live)setSoundModeLive(uint8_t(i));else setSoundMode(uint8_t(i),now);return 1;}
 i=setGfxAt(x,y);if(i>=0){applySetGfx(i==2?pickCustom(cur):pickPreset(i==0?0:2));return 1;}   // 高・軽・カスタム
 i=setTogAt(x,y);if(i>=0){applySetGfx(toggle(cur,kItemsFlat[i]));return 1;}
#endif
 return 0;
}
// 潜水の一時停止と設定（物理ボタンで開く。潜水の時間・空気は止まる。音はその場で効き、画質は次の潜水から＝applySetGfx は applyGfx を呼ばない）
static bool divePaused=false,pauseBoth=false;static uint8_t pauseDirty=0;
static void pauseUi(s3::Ui2&u){u=scrfw::Z.u2;u.setSound=soundMode;u.setLevel=v3fw::gfxLevel;u.setCustom=v3fw::gfxCustom;u.setPage=board::round?setPage:0;}
static bool openDivePause(){
 if(!v3fw::pauseBegin())return false;
 divePaused=true;pauseBoth=launcher::settingsKeysHeld();setPage=0;pauseDirty=2;Serial.println("[set] dive paused");return true;}
static void closeDivePause(){divePaused=false;setPage=0;v3fw::pauseEnd(millis());Serial.println("[set] dive resumed");}
// 一時停止の間の毎ループ: 触り・キーを設定へ回し、変わったら描く（丸い画面は 2 枚の面を交互に送るので 2 回）
static void divePauseTick(uint32_t now){
 int x,y;
 if(board::round?board::tapRaw(x,y):board::tap(x,y)){const int r=settingsHit(x,y,now,true);if(r==2){closeDivePause();return;}if(r)pauseDirty=2;}
 if(board::round){   // A・B を離したら閉じる（開いた 2 キーの長押しを離す間は何もしない）
  if(launcher::settingsKeysHeld())pauseBoth=true;
  if(pauseBoth){if(!M5.BtnA.isPressed()&&!M5.BtnB.isPressed())pauseBoth=false;}
  else if(M5.BtnA.wasReleased()||M5.BtnB.wasReleased()){if(setPage){setPage=0;pauseDirty=2;}else{closeDivePause();return;}}
 }
 static uint32_t lastDraw=0;
 if(pauseDirty&&now-lastDraw>=40){lastDraw=now;--pauseDirty;s3::Ui2 u;pauseUi(u);v3fw::pauseDraw(u);}
}
static void settingsByKey(){
 if(!launcher::settingsKey())return;
 settingsToggle();
}
static void settingsToggle(){
 Serial.printf("[set] key scene=%d title=%d guide=%d storm=%d plates=%d open=%d\n",int(game.scene),int(scrfw::Z.title),int(guide.active),int(stormConfirm),int(setPlates()),int(setOpen));   // 開かないときの切り分け
 if(saveOK&&game.scene==Scene::Dive){if(divePaused)closeDivePause();else if(v3fw::active()&&!openDivePause())Serial.println("[set] dive pause failed");return;}
 if(saveOK&&game.scene==Scene::Harbor&&!scrActive()&&scrfw::retryNow())draw();   // 札が揃わず従来の画面のときは、その場で読み直してから開く
 if(!saveOK||!scrActive())return;
 if(setShown()){if(board::round&&setPage)setPage=0;setOpen=false;draw();return;}
 switch(game.scene){case Scene::Harbor:case Scene::Workshop:case Scene::Journal:case Scene::Chart:case Scene::Research:case Scene::Lab:case Scene::Goals:case Scene::Skills:break;default:return;}
 if(stormConfirm||guide.active||!setPlates())return;
 if(scrfw::Z.title&&!scrfw::leaveTitle())return;   // 港の札がまだなら LOADING で待つ（設定は開かずに港へ）
 scrfw::Z.title=false;   // 題の画面からも開く（題を閉じて港の上に出す）
 game.scene=Scene::Harbor;setOpen=true;setPage=0;draw();
}
static void scrKeys(uint32_t now){
 // 離したときに動く（2 つ同時の長押し＝設定を開く操作の途中で、片方の押し始めが画面を動かさないように。2 つを押していた間の離しは何もしない）
 static bool both=false;if(launcher::settingsKeysHeld())both=true;
 if(both){if(!M5.BtnA.isPressed()&&!M5.BtnB.isPressed())both=false;return;}
 bool a=M5.BtnA.wasReleased(),b=M5.BtnB.wasReleased();if(!(a||b)||!scrActive())return;
 auto press=[&](const HitBox&h){scrTouch(h.x+h.w/2,h.y+h.h/2,now);};
 if(scrfw::Z.title&&game.scene==Scene::Harbor){press(hits::kTitle);return;}
 if(guide.active){press(a?hits::gdNext:hits::gdPrev);return;}   // 案内: A＝つぎへ・B＝もどる
 if(setShown()){press(hits::kBack);return;}   // 設定: A・B＝戻る
 switch(game.scene){
  case Scene::Journal:case Scene::Goals:case Scene::Research:case Scene::Chart:case Scene::Workshop:press(a?hits::jNext:hits::jPrev);break;
  case Scene::Lab:press(hits::lTab((techPage+(a?1:2))%3));break;
  case Scene::Drone:if(a&&droneUpgradePage&&!game.permanent.mission.active&&!game.permanent.rewardReady)press(hits::dHull);break;
  case Scene::Fishing:
   if(game.fishIdle())press(a?hits::fCast:hits::fBack);else if(game.fs.phase==chaos::fish2::Phase::Splash&&game.fishTap())draw();   // 引き上げの間の A/B は tick が左右へ寄せる
   break;
  case Scene::Result:press(hits::kResult);break;
  default:break;
 }
}
// 実機の試験の命令（シリアル）: t dive / t dun N / t leave / t stack / t state
static bool airHold=false;   // t air 1: 潜水の空気を毎周満タンにする（試しの命令・保存しない）
static void testCommand(const char*c){
 int n=0;
 if(!strcmp(c,"dive")){guide.skip();if(game.scene!=Scene::Harbor)game.scene=Scene::Harbor;stormConfirm=game.permanent.day==7;bool ok=beginDive();if(ok)lastTick=millis();draw();Serial.printf("T DIVE %s scene=%d\n",ok?"OK":"ERR",int(game.scene));}
 else if(sscanf(c,"dun %d",&n)==1){auto*g=v3fw::D.g;if(!g||!v3fw::active()){Serial.println("T DUN ERR not diving");return;}g->testEnterDungeon(n);Serial.printf("T DUN %d now=%d\n",n,g->dun);}
 else if(!strcmp(c,"back")){if(v3fw::D.on){Serial.println("T BACK ERR diving");}else{Serial.println("T BACK OK");Serial.flush();board::soundStop();launcher::back();}}   // 港の「終わる」と同じ道で OS のホームへ戻る（セーブの同期の試験）
 else if(!strncmp(c,"air",3)&&(c[3]==0||c[3]==' ')){if(c[3]==' ')airHold=atoi(c+4)!=0;Serial.printf("T AIR hold=%d (保存しない)\n",int(airHold));}   // 潜水の空気を満タンに保つ（長い潜水の確かめ。同じ深さで 1 分目と 5 分目を比べる・2026-12-14）
 else if(!strcmp(c,"objs")){auto*g=v3fw::D.g;if(!g||!v3fw::active()){Serial.println("T OBJS ERR not diving");return;}auto&G=*g;size_t live=0;for(auto&f:G.fish)if(f.state!=dive3::FS::Gone)live++;   // 潜水の物の数（長い潜水で何が増えるか・2026-12-14）
  Serial.printf("T OBJS zone=%d x=%d y=%d fish=%u/%u schools=%u shards=%u parts=%u pops=%u released=%u ripples=%u clumps=%u shots=%u events=%u cargo=%u catches=%u path=%u allies=%u mines=%u sb=%u nb=%u arc=%u/%u\n",G.sb.zone,int(G.d.x),int(G.d.y),unsigned(live),unsigned(G.fish.size()),unsigned(G.schools.size()),unsigned(G.shards.size()),unsigned(G.parts.size()),unsigned(G.pops.size()),unsigned(G.released.size()),unsigned(G.ripples.size()),unsigned(G.clumps.size()),unsigned(G.shotsLive.size()),unsigned(G.events.size()),unsigned(G.cargo.size()),unsigned(G.stats.catches.size()),unsigned(G.d.path.size()),unsigned(G.allies.size()),unsigned(G.mines.size()),unsigned(G.sb.items.size()),unsigned(G.nb.items.size()),v3::gArcPix.builds,v3::gArcPix.flushes);}
 else if(!strcmp(c,"end")){if(v3fw::D.on){v3fw::D.done=true;Serial.println("T END OK");}else Serial.println("T END ERR not diving");}   // 潜水を終えて港へ戻す（画面の切り替えの試験）
 else if(!strncmp(c,"at ",3)){int z=0,r=20,cl=20;auto*g=v3fw::D.g;const int k=sscanf(c+3,"%d %d %d",&z,&r,&cl);if(!g||!v3fw::active()||k<1){Serial.println("T AT ERR");return;}const bool ok=g->testWarp(z,r,cl);int ent=0;for(auto&it:g->sb.items)if(it.kind==dive3::ObjKind::Entrance)++ent;Serial.printf("T AT %s z=%d x=%d y=%d nb=%d ent=%d\n",ok?"OK":"ERR",z,int(g->d.x),int(g->d.y),g->nbOn?g->nb.zone:-1,ent);}   // 区 z の行 r・列 c の近くへ飛ぶ（深い所を同じ所で測る。例 t at 11 18 10）
 else if(!strncmp(c,"go ",3)){int dx=0,dy=0;auto*g=v3fw::D.g;if(!g||!v3fw::active()||sscanf(c+3,"%d %d",&dx,&dy)<1){Serial.println("T GO ERR");return;}g->goTo(g->d.x+float(dx),g->d.y+float(dy));Serial.printf("T GO OK x=%d y=%d zone=%d nb=%d\n",int(g->d.x),int(g->d.y),g->sb.zone,g->nbOn?g->nb.zone:-1);}   // 今の所から dx,dy へ泳がせる（区の境目を越えるコマを測る。例 t at 6 12 10 → t go -600 0）
 else if(!strcmp(c,"leave")){auto*g=v3fw::D.g;if(g){g->testLeaveDungeon();Serial.println("T LEAVE OK");}}
 else if(!strcmp(c,"stack")){Serial.printf("T STACK free_min=%u heap=%u psram=%u\n",unsigned(uxTaskGetStackHighWaterMark(nullptr)),unsigned(ESP.getFreeHeap()),unsigned(ESP.getFreePsram()));}
 else if(!strncmp(c,"rspan",5)){if(c[5]==' ')v3fw::roundSpanUse=atoi(c+6)!=0;Serial.printf("T RSPAN use=%d\n",int(v3fw::roundSpanUse));}
 else if(!strncmp(c,"rdma",4)){if(c[4]==' ')v2::C.pres.sendDma(atoi(c+5)!=0);Serial.printf("T RDMA on=%d\n",int(v2::C.pres.sendDmaOn()));}   // 丸い画面の送りを内蔵 RAM の 2 つの入れ物で DMA（試し）
 else if(!strncmp(c,"gfxc3",5)){if(c[5]==' '){v3fw::gfxC3=atoi(c+6)!=0;v3fw::applyGfx();}Serial.printf("T GFXC3 on=%d\n",int(v3fw::HS.c3));}   // 中・軽の世界: 1=CoreS3 相当（311 を 1.5 倍）・0=1 画素おきの 233（測りのとき）
 else if(!strncmp(c,"gfxsend",7)){if(c[7]==' '){v3fw::gfxCompose=atoi(c+8)!=0;v3fw::applyGfx();}Serial.printf("T GFXSEND compose=%d on=%d\n",int(v3fw::gfxCompose),int(v3fw::HS.compose));}   // 中・軽の送り方の試し
 else if(!strncmp(c,"gfxc",4)){if(c[4]==' '){v3fw::gfxCustom=uint8_t(strtoul(c+5,nullptr,16)&0x3F);v3fw::gfxLevel=3;v3fw::applyGfx();}Serial.printf("T GFXC level=%d custom=%02x\n",int(v3fw::gfxLevel),unsigned(v3fw::gfxCustom));}   // カスタムの項目の試し（16 進。20=半分・01 光の筋・02 水の色・04 遠景・08 飾り・10 漂う粒を省く）
 else if(!strcmp(c,"tl"))v3fw::printTl();
 else if(!strcmp(c,"pwr"))Serial.printf("T PWR temp=%.1f bat=%d mA=%d mV=%d\n",temperatureRead(),int(M5.Power.getBatteryLevel()),int(M5.Power.getBatteryCurrent()),int(M5.Power.getBatteryVoltage()));
 else if(!strncmp(c,"rest ",5)){diveRest=atoi(c+5);Serial.printf("T REST %d\n",diveRest);}
 // t gfx 0..3[s]: 画質を替える（s で NVS に残す）。港で使う。潜水中に替えるのは測りのときだけ: 半分の面を潜水の途中で取り直すと PSRAM が細切れになり、港へ戻った直後の 1 回だけ札（spr_scr）が入らないことがある（2026-12-14 実測。設定の画面は港でしか替えない）
 else if(!strncmp(c,"gfx",3)){if(c[3]==' '){const int g=atoi(c+4);if(g>=0&&g<=3){v3fw::gfxLevel=uint8_t(g);v3fw::applyGfx();if(c[5]=='s'){Preferences p;if(p.begin("chaosdiving",false)){p.putUChar("gfx",uint8_t(g));p.putUChar("gfxc",v3fw::gfxCustom);p.end();}}}}Serial.printf("T GFX level=%d opts=%02x half=%d lite=%d\n",int(v3fw::gfxLevel),unsigned(v3fw::gfxOpts()),int(v3fw::halfOn()),v3fw::D.V?int(v3fw::D.V->lite):-1);}   // 画質の試し: t gfx 0|1|2|3（3=カスタム。潜水中も効く）・t gfx 1s（NVS にも残す）
 else if(!strncmp(c,"rsend",5)){auto&P=v2::C.pres;if(c[5]==' '){v3fw::roundSendSpan=atoi(c+6)!=0;P.settle();P.sendSpan=v3fw::roundSendSpan&&v3fw::D.roundCv?v3::roundSpan():nullptr;}else if(c[5]=='r')P.sendReset();Serial.printf("T RSEND use=%d send_avg_us=%lu n=%lu\n",int(v3fw::roundSendSpan),(unsigned long)(P.sendN()?P.sendUs()/P.sendN():0),(unsigned long)P.sendN());}
 // 仮想のボタン・タップ（本物と同じ道。launcher_keys.h）: t key a|b|ab|pwr [ms] / t tap x y（画面の座標）。押した後は t ui・t shot で画面を確かめる
 else if(!strncmp(c,"key ",4)){char w[8]{};int ms=100;sscanf(c+4,"%7s %d",w,&ms);uint8_t m=0;if(!strcmp(w,"a"))m=1;else if(!strcmp(w,"b"))m=2;else if(!strcmp(w,"ab"))m=3;else if(!strcmp(w,"pwr"))m=4;
  if(!m){Serial.println("T KEY ERR a|b|ab|pwr");return;}launcher::vkeyPress(m,uint32_t(std::max(ms,1)));Serial.printf("T KEY OK %s %d\n",w,ms);}
 else if(!strncmp(c,"tap ",4)){int tx=0,ty=0;if(sscanf(c+4,"%d %d",&tx,&ty)!=2){Serial.println("T TAP ERR");return;}launcher::vtap(tx,ty);Serial.printf("T TAP OK %d %d\n",tx,ty);}
 else if(!strcmp(c,"ui")){Serial.printf("T UI paused=%d scene=%d id=%d renders=%lu title=%d set_open=%d set_page=%d set_shown=%d plates=%d scr=%d dive3=%d guide=%d storm=%d keys=%d%d%d\n",int(divePaused),int(game.scene),scrfw::lastId,(unsigned long)scrfw::renders,int(scrfw::Z.title),int(setOpen),int(setPage),int(setShown()),int(setPlates()),int(scrActive()),int(v3fw::active()),int(guide.active),int(stormConfirm),int(M5.BtnA.isPressed()),int(M5.BtnB.isPressed()),int(launcher::settingsKeysHeld()));}
 else if(!strncmp(c,"rawtap ",7)){int x=0,y=0;if(sscanf(c+7,"%d %d",&x,&y)!=2){Serial.println("T RAWTAP ERR");return;}int fx=x,fy=y;launcher::touchFix(fx,fy);launcher::vtap(fx,fy);Serial.printf("T RAWTAP OK %d %d -> %d %d\n",x,y,fx,fy);}   // 生のタッチの座標（補正の前）で押す: 本物の指と同じく補正をかけてから当てる
 else if(!strcmp(c,"shot")){   // 描く面（canvas）を base64 で送る: "T SHOT w h" の後に "S <base64>" の行、最後に "T SHOT END"
  auto&cv=v2::C.canvas;v2::C.pres.settle();const uint8_t*b=(const uint8_t*)v2::C.pres.shownBuffer();const int w=cv.width(),h=cv.height();if(!b){Serial.println("T SHOT ERR");return;}
  Serial.printf("T SHOT %d %d\n",w,h);static const char tb[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  const size_t n=size_t(w)*h*2;char line[80];for(size_t o=0;o<n;o+=57){const size_t k=std::min<size_t>(57,n-o);int q=0;line[q++]='S';line[q++]=' ';
   for(size_t i=0;i<k;i+=3){uint32_t v=uint32_t(b[o+i])<<16|(i+1<k?uint32_t(b[o+i+1])<<8:0)|(i+2<k?b[o+i+2]:0);line[q++]=tb[v>>18&63];line[q++]=tb[v>>12&63];line[q++]=i+1<k?tb[v>>6&63]:'=';line[q++]=i+2<k?tb[v&63]:'=';}
   line[q]=0;Serial.println(line);}
  Serial.println("T SHOT END");}
 else if(!strcmp(c,"scrfail")){   // 港の札が揃わなかった状態を作る（起動の時に ControlDeck が止まっていたのと同じ: 札を手放し、従来の画面へ落とす）。retryFailed が 30 秒後に読み直すかの試し
  if(game.scene!=Scene::Harbor||v3fw::active()){Serial.println("T SCRFAIL ERR harbor only");return;}
  scrfw::unload();scrfw::Z.tried=true;scrfw::Z.ok=scrfw::Z.ok2=false;scrfw::Z.title=false;scrfw::failAt=millis()|1;scrfw::retryGap=30000;setOpen=false;draw();
  Serial.printf("T SCRFAIL OK scr=%d\n",int(scrActive()));}
 else if(!strcmp(c,"setkey")){settingsToggle();Serial.printf("T SETKEY shown=%d open=%d scene=%d scr=%d plates=%d\n",int(setShown()),int(setOpen),int(game.scene),int(scrActive()),int(setPlates()));}   // 設定の物理ボタンと同じ道（キーの判定だけ飛ばす）
 else if(!strcmp(c,"state")){auto*g=v3fw::D.g;Serial.printf("T STATE scene=%d dive3=%d dun=%d day=%d\n",int(game.scene),int(v3fw::active()),g?g->dun:-9,int(game.permanent.day));}
 else if(!strcmp(c,"prof")){static const char*nm[12]={"sea","far","wash","terrain","deco","fish","dark","glow","objs","diver","kelp","parts"};auto&P=v3::d3prof;uint32_t n=P.n?P.n:1;uint64_t tot=0;for(int i=0;i<12;i++)tot+=P.us[i];
  Serial.printf("T PROF frames=%u total_avg_us=%u",unsigned(P.n),unsigned(tot/n));for(int i=0;i<12;i++)Serial.printf(" %s=%u",nm[i],unsigned(P.us[i]/n));Serial.printf(" up=%u tiles=%u hud=%u",unsigned(v3::roundProfUs[0]/n),unsigned(v3::roundProfUs[2]/n),unsigned(v3::roundProfUs[1]/n));Serial.printf(" tl=%u w0=%u w1=%u w2=%u",unsigned(v3::terrTileUs/n),unsigned(v3::worldUs[0]/n),unsigned(v3::worldUs[1]/n),unsigned(v3::worldUs[2]/n));Serial.println();}
 else if(!strcmp(c,"dual")){auto&W=v3fw::DW;Serial.printf("T DUAL c1jobs=%lu task=%d jobs=%lu work_avg_us=%lu wait_avg_us=%lu stack_free=%u\n",(unsigned long)W.c1jobs,W.task!=nullptr,(unsigned long)W.jobs,(unsigned long)(W.jobs?W.workUs/W.jobs:0),(unsigned long)(W.jobs?W.waitUs/W.jobs:0),W.task?unsigned(uxTaskGetStackHighWaterMark(W.task)):0u);W.jobs=W.c1jobs=0;W.workUs=W.waitUs=0;}
 else if(!strcmp(c,"heapmap")){   // 診断: PSRAM の 16KB 以上の塊を並べる（大きな素材が入らないとき、真ん中に居座る物を探す。2026-12-13）
  struct HB{uint32_t p,n;uint8_t u;};static HB hb[96];static int hn;hn=0;
  heap_caps_walk(MALLOC_CAP_SPIRAM,[](walker_heap_into_t,walker_block_info_t b,void*)->bool{if(b.size>=16384&&hn<96)hb[hn++]={uint32_t(uintptr_t(b.ptr)),uint32_t(b.size),uint8_t(b.used)};return true;},nullptr);
  for(int i=0;i<hn;i++)Serial.printf("T HB %08lx %8lu %s\n",(unsigned long)hb[i].p,(unsigned long)hb[i].n,hb[i].u?"used":"FREE");
  v2::C.store.each([](const char*n,const void*p,size_t sz,const void*ring){if(sz>=16384)Serial.printf("T HS %08lx %8lu %s%s\n",(unsigned long)uintptr_t(p?p:ring),(unsigned long)sz,n,ring?" (ring)":"");});
  Serial.println("T HB end");}
 else if(!strncmp(c,"snd",3)){if(c[3]==' '){soundMode=uint8_t(atoi(c+4)%3);if(soundMode){if(!speakerOK)speakerOK=board::soundBegin();if(speakerOK)board::soundVolume(soundMode==1?32:64);}}Serial.printf("T SND mode=%d (保存しない)\n",int(soundMode));}   // 音の段を保存せずに替える（測りのとき。NVS の sound は利用者の設定のまま）
 else if(!strncmp(c,"aprefill",8)){if(c[8]==' ')scrfw::prefillAudio=atoi(c+9)!=0;Serial.printf("T APREFILL on=%d\n",int(scrfw::prefillAudio));}   // 画面を描く前に音の待ち行列を満たすか（screens_fw.h）
 else if(!strncmp(c,"amxpush",7)){if(c[7]==' ')scrfw::unlockPush=atoi(c+8)!=0;Serial.printf("T AMXPUSH on=%d\n",int(scrfw::unlockPush));}   // 画面の送りの間に音の錠を外すか（screens_fw.h）
 else if(!strncmp(c,"scrprof",7)){if(!strcmp(c+7," reset")){chaos::scenefx::clock=[]()->uint32_t{return uint32_t(micros());};for(auto&u:chaos::scenefx::profUs)u=0;scrfw::prof=scrfw::ScrProf{};Serial.println("T SCRPROF RESET");}
  else{const double n=std::max<uint32_t>(1,scrfw::prof.n);const auto&f=chaos::scenefx::profUs;Serial.printf("T SCRPROF n=%lu draw=%.0f push=%.0f fx_tab=%.0f fx_base=%.0f fx_ext=%.0f fx_fx=%.0f\n",(unsigned long)scrfw::prof.n,scrfw::prof.draw/n,scrfw::prof.push/n,f[0]/n,f[1]/n,f[2]/n,f[3]/n);}}   // 画面（港・題など）の 1 回の描きの内訳（us）
 else if(!strcmp(c,"prof reset")){v3::d3clock=[]()->uint32_t{return uint32_t(micros());};v3::d3prof=v3::D3Prof{};v3::roundProfUs[0]=v3::roundProfUs[1]=v3::roundProfUs[2]=0;v3::terrTileUs=0;for(auto&u:v3::worldUs)u=0;Serial.println("T PROF RESET");}
 else Serial.println("T ERR commands: dive | dun N | leave | end | back | stack | state | prof | prof reset");
}
#ifndef M5OS_ELF_APP
// セーブの読み替え（save.hpp の版ごとの decode）が深いので、loop のスタックを広げる（既定 8KB では足りない）
SET_LOOP_TASK_STACK_SIZE(32*1024);
#endif
void setup(){
 launcher::begin("chaosdiving","0.9.37");{auto c=launcher::touchCal();Serial.printf("[touch] cal set=%d ax=%.3f bx=%.1f ay=%.3f by=%.1f\n",c.set,c.ax,c.bx,c.ay,c.by);}
 Serial.begin(115200);
 board::init();board::restoreClock();boot=millis();
 if(board::round){M5.Display.fillScreen(0);M5.Display.setTextColor(0xFFFF,0);M5.Display.setTextDatum(middle_center);M5.Display.drawString("LOADING...",M5.Display.width()/2,M5.Display.height()/2);M5.Display.setTextDatum(top_left);}   // StopWatch: Wi-Fi と素材を待つ間（起動から題まで約 9 秒）黒いままにしない（2026-12-13）
 buildBuiltin();launcher::assets::begin("chaosdiving",builtin,builtinCount);
 v2::reserveCanvas();   // 素材の道（SD）が決まった直後・音や絵の読み込みより前に、描く面を内蔵 RAM へ
 loadPalette();loadArt();loadAudio();{Preferences p;if(p.begin("chaosdiving",true)){const uint8_t g=p.getUChar("gfx",1),gc=p.getUChar("gfxc",v3fw::GfxHalf);p.end();v3fw::gfxLevel=g<=3?g:1;v3fw::gfxCustom=uint8_t(gc&0x3F);}}   // 画質（StopWatch。dive_v3.h）
 v2::init(&performance);v2::startAudioTask();saveOK=restoreCampaign();scrfw::Z.title=saveOK&&(game.scene==Scene::Harbor?scrfw::readyTitle():scrfw::ready());draw();scrfw::kickPlates();lastTick=millis();v2::audioUnlock();
}
void loop(){
 v2::AudioGuard audioGuard;   // 音の錠（描く・送る間だけ外す。dive_v2.h）
 uint32_t loopStart=micros();launcher::update();uint32_t now=millis();int x,y;
 if(airHold&&v3fw::D.g&&v3fw::active())v3fw::D.g->air=v3fw::D.g->fx.airMax;
 game.observeClock(board::clock());
 if(saveOK&&game.scene!=Scene::Dive&&game.settle()){saveOK=save();draw();}
 if(saveOK&&game.scene==Scene::Drone&&game.permanent.mission.active&&now-lastDroneDraw>=1000){lastDroneDraw=now;++visualFrame;draw();}
 if(saveOK&&game.scene==Scene::Result&&!resultSkipped&&now-lastResultFrame>=200){
  auto previous=resultPhase(game.outcome,lastResultFrame-resultStart,false,game.newSpecies||game.newRecords||game.newRelics||game.dunGrantId>=0),current=resultPhase(game.outcome,now-resultStart,false,game.newSpecies||game.newRecords||game.newRelics||game.dunGrantId>=0);
  if(previous!=ResultPhase::Summary||current!=ResultPhase::Summary)draw();lastResultFrame=now;
 }
 // スキルツリー: ドラッグで地図を動かす（全体の縮小のあいだは動かさない）・買った光や買えるマスの点滅のために少しずつ描き直す
 if(saveOK&&game.scene==Scene::Skills&&scrActive()){
  static uint32_t lastTree=0;auto&u2=scrfw::Z.u2;bool redraw=false;auto td=M5.Touch.getDetail();
  if(td.wasPressed()){treeDrag=false;treeMoved=0;}
  if(td.isDragging()&&(td.deltaX()||td.deltaY())){
   treeMoved+=std::abs(td.deltaX())+std::abs(td.deltaY());
   const auto G=s3::sv::tgeo(board::round);if(!u2.treeAll&&treeMoved>8&&G.map.contains([&]{int x,y;board::touchPt(td,x,y);return x;}(),[&]{int x,y;board::touchPt(td,x,y);return y;}())){
    int x0,y0,x1,y1;s3::sv::worldBox(x0,y0,x1,y1);u2.treeX=std::clamp(u2.treeX-td.deltaX(),x0-40,x1+40);u2.treeY=std::clamp(u2.treeY-td.deltaY(),y0-40,y1+40);treeDrag=true;redraw=true;}
  }
  if(td.wasReleased()&&treePend){treePend=false;
   if(treeMoved<=8){const auto G=s3::sv::tgeo(board::round);const auto cam=s3::sv::camOf(G,u2.treeX,u2.treeY,u2.treeAll);const int i=s3::sv::nodeAt(game,G,cam,treePX,treePY);u2.treeSel=i;redraw=true;}}
  if(!redraw&&now-lastTree>=((treeBuyAt&&now-treeBuyAt<950)?50u:400u))redraw=true;
  if(redraw&&now-lastTree>=40){lastTree=now;draw();}
 }
 // 丸い画面の新しい画面: 画面の画素のままの座標で当てる（従来の画面は下の 320x240 へ直した座標）
 if(game.scene!=Scene::Dive&&scrfw::pump())draw();   // 題の間に裏で取った港の札を受け取る（題を閉じる待ちならここで閉じる）
 if(saveOK&&game.scene==Scene::Harbor&&!scrActive()&&scrfw::retryFailed())draw();   // 札が揃わず従来の画面に落ちていたら読み直す
 settingsByKey();
 if(board::round&&game.scene!=Scene::Dive&&(scrActive()||scrFail())){PerfScope timing(TouchWork);if(board::tapRaw(x,y))scrTouch(x,y,now);else scrKeys(now);}
 else if((game.scene==Scene::Dive?(v3fw::active()?false:board::tapDive(x,y)):board::tap(x,y))&&(game.scene==Scene::Dive||game.scene==Scene::Harbor||(y>=0&&y<240))){PerfScope timing(TouchWork);
  if(!saveOK){if(scrFail()){scrTouch(x,y,now);}else if(loadBlocked){int action=splitButton(x,y);if(action==0){saveOK=restoreCampaign();draw();}else if(action==1){board::soundStop();launcher::back();}}else if(HitBox{8,190,304,42}.contains(x,y)){saveOK=save();draw();}}
  else if(scrTouch(x,y,now)){}
  else if(stormConfirm&&game.scene==Scene::Harbor){int action=splitButton(x,y);if(action==0){if(beginDive())lastTick=now;draw();}else if(action==1){stormConfirm=false;draw();}}
  else if(guide.active){
   if(splitButton(x,y)>=0){if(splitButton(x,y)==0)finishGuide();else if(guide.advance())finishGuide();draw();}
   else if(y>=172&&y<194&&x<100&&guide.back())draw();
  }
  else if(game.scene==Scene::Dive){
   auto before=diveVisual(game,visualFrame,facingLeft);
   if((v2::active()?v2::returnHit():board::round?HitBox{164,220,132,48}:HitBox{204,194,116,44}).contains(x,y)){game.goHome();bubbleGesture=false;}
   else if((v2::active()?v2::cellAt(x,y):screenCell(view,x,y,viewport))>=0){int q=(v2::active()?v2::cellAt(x,y):screenCell(view,x,y,viewport));
    if(game.beginBubble(q)){bubbleGesture=true;bubbleDown=now;bubbleX=x;bubbleY=y;}
    else game.tap(q);
   }
   updateDive(before);hud();
  }else if(game.scene==Scene::Harbor&&board::round){
   switch(harborHit(x,y)){
    case HarborAction::Dive:if(beginDive())lastTick=now;break;
    case HarborAction::Menu:menuPage=0;game.openMenu();break;
    case HarborAction::Fish:game.openFishing();break;
    case HarborAction::Drone:enterDrone();break;
    case HarborAction::Gear:gearPage=0;gearConfirm=-1;game.openWorkshop();break;
    case HarborAction::Book:journalPage=0;game.openJournal();break;
    case HarborAction::Sound:toggleAudio(now);break;
    case HarborAction::Exit:board::soundStop();launcher::back();break;
    default:break;
   }
   draw();
  }else if(game.scene==Scene::Harbor){
   if(y>=0&&y<44&&x>=232){toggleAudio(now);draw();}
   else if(y>=76&&y<106&&x>=224){journalPage=0;game.openJournal();draw();}
   else if(splitButton(x,y,{8,108,148,42},{164,108,148,42})>=0){if(x<156){if(beginDive())lastTick=now;}else{menuPage=0;game.openMenu();}draw();}
   else if(splitButton(x,y,{8,151,148,42},{164,151,148,42})>=0){if(x<156)game.openFishing();else enterDrone();draw();}
   else if(splitButton(x,y)>=0){if(x<156){gearPage=0;gearConfirm=-1;game.openWorkshop();draw();}else{board::soundStop();launcher::back();}}
  }else if(game.scene==Scene::Journal&&y>=54&&y<80&&x>=172){journalPage=(journalPage+1)%JournalPages;draw();}
  else if(game.scene==Scene::Journal&&y>=164&&y<194&&x<80){guide.open();draw();}
  else if(game.scene==Scene::Journal&&HitBox{84,164,96,30}.contains(x,y)){goalPage=0;game.openGoals();draw();}
  else if(game.scene==Scene::Goals){if(wideBottom.contains(x,y)){game.backToBook();draw();}else if(HitBox{220,54,92,26}.contains(x,y)){goalPage=(goalPage+1)%(GoalCount/2);draw();}else for(int row=0;row<2;row++)if(HitBox{212,88+row*54,96,42}.contains(x,y)){if(game.claimGoal(goalPage*2+row)){saveOK=save();if(saveOK)cue(Cue::Reward,now);}draw();break;}}
  else if(game.scene==Scene::Journal&&y>=164&&y<194&&x>=180){recordPage=0;game.openResearch();draw();}
  else if((game.scene==Scene::Journal||game.scene==Scene::Research)&&splitButton(x,y)>=0){if(x<156){chartIndex=uint32_t(chaos::startZone(game.permanent));chartScan=false;game.openChart();}else if(x>=164)game.next();draw();}
  else if(game.scene==Scene::Research&&y>=54&&y<80&&x>=220){recordPage=(recordPage+1)%6;draw();}
  else if(game.scene==Scene::Chart){
   if(wideBottom.contains(x,y)){game.next();draw();}
   else if(y>=164&&y<194){if(x<100&&chartIndex>0)--chartIndex;else if(x>=208&&chartIndex+1<uint32_t(chaos::SeaZones))++chartIndex;draw();}
  }
  else if(game.scene==Scene::Workshop){
   if(splitButton(x,y)>=0){gearConfirm=-1;if(x<156){techPage=0;techConfirm=-1;game.openLab();}else if(x>=164)game.next();draw();}
   
   
  }else if(game.scene==Scene::Lab){
   if(splitButton(x,y)>=0){techConfirm=-1;if(x<156){gearPage=0;gearConfirm=-1;game.openWorkshop();}else if(x>=164)game.next();draw();}
   else if(y>=54&&y<80&&x>=232){techPage=(techPage+1)%3;techConfirm=-1;draw();}
   else if(rowIndex(x,y)>=0){int k=techPage*2+rowIndex(x,y);
    if(game.canResearch(k)){if(techConfirm==k){if(game.unlockTech(k)){saveOK=save();if(saveOK)cue(Cue::Unlock,now);}techConfirm=-1;}else techConfirm=k;}
    else techConfirm=-1;draw();}
  }else if(game.scene==Scene::Drone){
   if(droneUpgradePage&&!game.permanent.mission.active&&!game.permanent.rewardReady){
    if(rightBottom.contains(x,y)){droneUpgradePage=droneConfirm=false;draw();}
    else if(y>=70&&y<88&&x>=220){droneUpgradeTab=(droneUpgradeTab+1)%5;droneConfirm=false;draw();}
    else if(leftBottom.contains(x,y)){if(droneConfirm){if(droneUpgradeTab?game.upgradeModule(droneUpgradeTab-1):game.upgradeDrone()){saveOK=save();if(saveOK)cue(Cue::Unlock,now);}droneConfirm=false;}else droneConfirm=true;draw();}
   }else if(rightBottom.contains(x,y)){game.next();draw();}
   else if(leftBottom.contains(x,y)){if(game.permanent.rewardReady){if(game.claim()){saveOK=save();if(saveOK)cue(Cue::Reward,now);}}else if(game.dispatch(droneMode,droneDuration,droneExcluded,droneDestination()))saveOK=save();draw();}
   else if(!game.permanent.mission.active&&!game.permanent.rewardReady){
    if(y>=50&&y<88&&x>=232){droneUpgradePage=true;droneUpgradeTab=0;droneConfirm=false;draw();}
    else if(splitButton(x,y,{8,88,148,42},{164,88,148,42})>=0){if(x<156)droneMode=1-droneMode;else droneDuration=(droneDuration+1)%3;draw();}
    else if(splitButton(x,y,{8,134,148,42},{164,134,148,42})>=0){if(x<156){auto dest=droneDestination();droneTarget=dest>3?dest-3:game.permanent.beacon;}else if(x>=164)droneExcluded=(droneExcluded+1)%4;draw();}
   }
  }else if(game.scene==Scene::Menu){
   if(wideBottom.contains(x,y)){game.next();draw();}
   else if(y>=54&&y<80&&x>=220){menuPage=(menuPage+1)%4;draw();}
   else if(menuPage<3&&menuAction(x,y,menuPage)>=0){int j=rowIndex(x,y),action=menuAction(x,y,menuPage),k=menuPage*2+j;bool changed=menuPage==2?(action==2?game.marketSpecialty(j):game.toggleSpecialty(j)):(action==2?game.market(k):action==1?game.chooseSignature(k):game.chooseExcluded(k));if(changed)saveOK=save();draw();}
  }else if(game.scene==Scene::Fishing){
   if(rightBottom.contains(x,y)){game.next();draw();}
  }else if(game.scene==Scene::Result&&wideBottom.contains(x,y)){if(resultPhase(game.outcome,now-resultStart,resultSkipped,game.newSpecies||game.newRecords||game.newRelics||game.dunGrantId>=0)!=ResultPhase::Summary)resultSkipped=true;else game.next();draw();}
 }
 if(saveOK&&game.scene!=Scene::Dive&&!(game.scene==Scene::Fishing&&!game.fishIdle())&&scrfw::fxDue(now))draw();   // 動く下地（題・港・店・嵐の確認）: CoreS3 約 12fps・丸い画面約 8fps で描き直す。触りの処理の後に置き、押された時の描き直しが先
 if(saveOK&&bubbleGesture){
  if(game.scene!=Scene::Dive||game.selectedFish<0){bubbleGesture=false;game.cancelBubble();}
  else{
   auto before=diveVisual(game,visualFrame,facingLeft);
   if(board::touchHeld()){
    int gx,gy;bool inside=board::divePoint(gx,gy);
    if(!inside||abs(gx-bubbleX)>24||abs(gy-bubbleY)>24){game.cancelBubble();bubbleGesture=false;updateDive(before);hud();}
    else{int previous=game.chargeLevel;game.updateCharge(now-bubbleDown);if(previous!=game.chargeLevel){updateDive(before);hud();}}
   }else{game.releaseBubble(now-bubbleDown);if(game.smallBubble)cue(Cue::Warning,now);bubbleGesture=false;updateDive(before);hud();}
  }
 }
 if(saveOK&&game.scene==Scene::Fishing&&scrFishing()&&now-lastFishTick>=50){   // 釣り: 50ms ごとに決まりを進め、見た目は 100ms ごと（毎コマ描かない）
  lastFishTick=now;
  if(!game.fishIdle()){
   PerfScope timing(Simulation);
   int dir=0;auto td=M5.Touch.getDetail();if(td.isPressed()&&game.fs.phaseTick>=6){int tx,ty;board::touchPt(td,tx,ty);dir=tx<(board::round?233:160)?-1:1;}
   if(board::round){if(M5.BtnA.isPressed())dir=1;if(M5.BtnB.isPressed())dir=-1;}
   game.fishTick(dir);auto ev=game.fs.takeEvents();
   if(ev&chaos::fish2::EvHook)cue(Cue::Capture,now);if(ev&chaos::fish2::EvPop)cue(Cue::FishCaught,now);if(ev&chaos::fish2::EvLand)cue(Cue::FishMissed,now);
   if(ev&chaos::fish2::EvDone){fishDoneAt=now;if(game.lastFish.coins)cue(Cue::Reward,now);saveOK=save();}
   if(ev||(++fishDraw%2)==0){++visualFrame;draw();}
  }
 }
 if(saveOK&&game.scene==Scene::Dive&&!v3fw::active()&&now-lastTick>=200){
  lastTick=now;auto before=diveVisual(game,visualFrame,facingLeft);auto old=game.region;int p=game.pos,risk=game.riskyFish;auto prevAnchor=game.anchor;auto oldRecords=game.recordHaul;auto oldRecovered=game.recoveredCount;int oldCargo=game.cargo;{PerfScope timing(Simulation);game.tick();}
  if(game.scene==Scene::Dive){if(game.anchor!=prevAnchor)cue(Cue::Beacon,now);else if(game.recordHaul!=oldRecords)cue(Cue::Record,now);else if(game.recoveredCount!=oldRecovered)cue(Cue::Reward,now);else if(game.cargo>oldCargo)cue(Cue::Capture,now);else if(game.riskyFish>=0&&risk<0)cue(Cue::Warning,now);}if(old==game.region&&game.pos%W!=p%W)facingLeft=game.pos%W<p%W;
  if(game.scene!=Scene::Dive){resultStart=lastResultFrame=now;resultSkipped=false;saveOK=save();draw();}
  else{updateDive(before);hud();}
 }
 if(saveOK&&game.scene==Scene::Dive&&divePaused&&v3fw::active()){divePauseTick(now);}
 else if(saveOK&&game.scene==Scene::Dive&&v3fw::wanted()){if(!v3fw::active())draw();else{uint32_t t=micros();static uint32_t prev3=0;bool ended;{PerfScope total(Draw);ended=v3fw::frame(now,game);}if(prev3&&t-prev3<500000)performance.frame(t-prev3);prev3=t;if(ended){resultStart=lastResultFrame=now;resultSkipped=false;saveOK=save();draw();}}}
 else if(diveV2()){if(!v2::C.inDive)draw();if(now-v2::C.last>=v2::kFrameMs){uint32_t t=micros();static uint32_t prevFrame=0;if(prevFrame&&t-prevFrame<500000)performance.frame(t-prevFrame);prevFrame=t;v2::frame(now,game,facingLeft,visualFrame);++visualFrame;}}
 else if(saveOK&&game.scene==Scene::Dive&&now-lastVisual>=100){lastVisual=now;auto before=diveVisual(game,visualFrame,facingLeft);++visualFrame;updateDive(before);}
 audioTick(millis());
 if(!confirmed&&now-boot>=30000){launcher::confirm();confirmed=true;}
 performance.stats[LoopWork].add(micros()-loopStart);pollPerf();
 if(game.scene==Scene::Dive&&v3fw::active()&&saveOK){if(diveRest>=0)delay(uint32_t(diveRest));else taskYIELD();}else delay(5);   // 潜水中は休まない（5ms の休みがそのまま 1 コマに足されていた・2026-12-14 CoreS3 46→?ms）。描く・送る間は core 1 が待ちで他のタスクへ譲る。t rest N で試す
}
