#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>
#include "Board.h"
#include "launcher_shim.h"
#include "launcher_assets.h"
#include "generated_palette.h"
#include "chaos/art.hpp"
#include "chaos/game.hpp"
#include "chaos/save.hpp"
using namespace chaos;
static Game game;
static uint32_t generation=0,boot=0,lastTick=0;
static bool confirmed=false,saveOK=true;
static uint16_t pal[12];
static uint8_t art[sizeof(kArt)];
static Camera view{};
static const launcher::assets::Builtin builtin[]={{"palette.bin",kPalette,sizeof(kPalette)},{"art.bin",kArt,sizeof(kArt)}};
static void loadArt(){memcpy(art,kArt,sizeof(art));uint32_t n=0;uint8_t tmp[sizeof(kArt)];if(launcher::assets::size("art.bin",n)&&n==sizeof(art)&&launcher::assets::read("art.bin",0,tmp,n)&&checksum(tmp,n)==kArtCRC)memcpy(art,tmp,n);}
static void loadPalette(){
 uint8_t b[sizeof(kPalette)];uint32_t n=0;
 memcpy(b,kPalette,sizeof(b));
 if(launcher::assets::size("palette.bin",n)&&n==sizeof(b)){
  uint8_t tmp[sizeof(b)];
  if(launcher::assets::read("palette.bin",0,tmp,n)&&checksum(tmp,n)==kPaletteCRC)memcpy(b,tmp,n);
 }
 for(int i=0;i<12;i++)pal[i]=uint16_t(b[2*i])|(uint16_t(b[2*i+1])<<8);
}
static void load(){
 Preferences p;if(!p.begin("chaosdiving",true))return;
 for(const char* key:{"a","b"}){Record r{};Campaign c;uint32_t g=0;if(p.getBytesLength(key)==r.size()&&p.getBytes(key,r.data(),r.size())==r.size()&&decode(r,c,g)&&g>=generation){generation=g;game=Game(c);}}
 p.end();
}
static bool save(){
 Preferences p;if(!p.begin("chaosdiving",false))return false;
 auto r=encode(game.permanent,generation+1);const char* key=(generation+1)&1?"a":"b";
 bool ok=p.putBytes(key,r.data(),r.size())==r.size();Record check{};ok=ok&&p.getBytes(key,check.data(),check.size())==check.size()&&check==r;p.end();if(ok)generation++;return ok;
}
static void rect(int x,int y,int w,int h,int c){M5.Display.fillRect(board::ox()+x,board::oy()+y,w,h,pal[c]);}
static void textAt(int x,int y,const char*s,int color=10,int size=2){M5.Display.setTextSize(size);M5.Display.setTextColor(pal[color]);M5.Display.setCursor(board::ox()+x,board::oy()+y);M5.Display.print(s);}
static void cell(int p){
 if(p<0||p>=N)return;
 int tx=p%W-view.x,ty=p/W-view.y;
 if(tx<0||tx>=ViewW||ty<0||ty>=ViewH)return;
 auto t=drawTile(game,p,art);
 // Internal RAM small tile; no full PSRAM framebuffer or per-pixel panel transactions.
 static lgfx::rgb565_t pixels[32*32];
 for(int y=0;y<32;y++)for(int x=0;x<32;x++)pixels[y*32+x]=artColor(art,t[(y/2)*16+x/2]);
 M5.Display.pushImage(board::ox()+tx*32,board::oy()+32+ty*32,32,32,pixels);
}
static void world(){
 view=camera(game.pos);
 M5.Display.startWrite();
 for(int y=0;y<ViewH;y++)for(int x=0;x<ViewW;x++)cell((view.y+y)*W+view.x+x);
 M5.Display.endWrite();
}
static void hud(){
 rect(0,0,320,32,11);char s[60];snprintf(s,sizeof(s),"O2 %d  BAG %d/6  D%d",game.air*100/AirMax,game.cargo,game.permanent.day);textAt(6,4,s,10,2);
 int w=308*game.air/AirMax,r=int(std::min<int64_t>(w,int64_t(308)*game.reserve()/AirMax));rect(6,24,308,5,0);if(w>0)rect(6,24,w,5,6);for(int x=6;x<6+r;x+=4)rect(x,24,2,5,9);
 rect(0,192,320,48,11);snprintf(s,sizeof(s),"%s %lu",game.map.biome==0?"BAY":game.map.biome==1?"KELP":"WRECK",(unsigned long)game.region);textAt(8,207,s,10,2);rect(204,194,116,44,0);textAt(216,207,game.returning?"...":"SURFACE",7,2);
}
static void draw(){
 rect(0,0,320,240,11);char s[72];
 if(game.scene==Scene::Dive){world();hud();return;}
 textAt(16,20,"CHAOS DIVING",6,3);snprintf(s,sizeof(s),"DAY %u/7  SEA %lu",game.permanent.day,(unsigned long)game.permanent.epoch+1);textAt(16,55,s,10);
 snprintf(s,sizeof(s),"COINS %lu",(unsigned long)game.permanent.coins);textAt(16,80,s,9);
 if(game.scene==Scene::Result){textAt(16,110,game.outcome==End::Storm?"CHAOS STORM":game.outcome==End::Lost?"RESCUED / NEW SEA":"SUSHI SALES",7);snprintf(s,sizeof(s),"+%d COINS",game.lastValue);textAt(16,140,s,10);}
 else{rect(0,120,320,36,1);rect(18,108,104,48,4);rect(24,115,92,8,9);rect(34,130,22,20,7);rect(68,130,22,20,6);textAt(150,128,"AWAYA",7);}
 if(!saveOK)textAt(8,166,"SAVE FAILED - RETRY",8,1);
 rect(8,190,148,44,0);textAt(18,205,game.scene==Scene::Result?"CONTINUE":"DIVE",6);
 rect(164,190,148,44,0);textAt(174,205,"LAUNCHER",7);
}
void setup(){
 launcher::begin("chaosdiving","0.0.2");
 board::init();boot=millis();
 textAt(8,10,"",10); // palette loaded below before visible scene
 launcher::assets::begin("chaosdiving",builtin,sizeof(builtin)/sizeof(builtin[0]));
 loadPalette();loadArt();load();draw();lastTick=millis();
}
void loop(){
 M5.update();uint32_t now=millis();int x,y;
 if(board::tap(x,y)){
  if(game.scene==Scene::Dive){if(y>=192&&x>=204)game.goHome();else if(y>=32&&y<192){int prev=game.target;game.tap(screenCell(view,x,y));cell(prev);cell(game.target);}}
  else if(y>=190){
   if(x>=164){if(!saveOK){saveOK=save();draw();}else{M5.Speaker.stop();launcher::back();}}
   else if(x<156){if(!saveOK){saveOK=save();draw();}else{if(game.scene==Scene::Result)game.next();else game.start();draw();lastTick=now;}}
  }
 }
 if(game.scene==Scene::Dive&&now-lastTick>=200){
  lastTick=now;auto old=game.region;int p=game.pos,b=game.bubble,target=game.target;game.tick();
  if(game.scene!=Scene::Dive){saveOK=save();draw();}
  else if(old!=game.region)draw();
  else{auto c=camera(game.pos);if(c.x!=view.x||c.y!=view.y)world();else{cell(p);if(b>=0&&b!=p)cell(b);if(target!=game.target)cell(target);if(game.pos!=p)cell(game.pos);}hud();}
 }
 if(!confirmed&&now-boot>=30000){launcher::confirm();confirmed=true;}
 delay(5);
}
