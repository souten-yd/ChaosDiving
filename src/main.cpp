#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>
#include "Board.h"
#include "launcher_shim.h"
#include "launcher_assets.h"
#include "generated_palette.h"
#include "chaos/game.hpp"
#include "chaos/save.hpp"
using namespace chaos;
static Game game;
static uint32_t generation=0,boot=0,lastTick=0;
static bool confirmed=false,saveOK=true;
static uint16_t pal[12];
static const launcher::assets::Builtin builtin[]={{"palette.bin",kPalette,sizeof(kPalette)}};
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
 int x=(p%W)*16,y=32+(p/W)*16;
 if(game.map.solid[p]){rect(x,y,16,16,4);rect(x,y,16,3,5);rect(x+3,y+7,7,2,0);if(game.map.biome==2)rect(x+9,y+10,4,2,6);return;}
 rect(x,y,16,16,1+game.map.biome);
 if((mix(uint64_t(p)^game.region)&7)==0){rect(x+2,y+12,2,1,5);rect(x+5,y+11,3,1,5);}
 for(int i=0;i<FishCount;i++)if(game.present(i)&&game.map.fish[i].cell==p){
  int c=game.map.fish[i].kind==3?6:(game.map.fish[i].kind==2?8:9);rect(x+4,y+6,9,5,c);rect(x+1,y+4,3,9,c);rect(x+10,y+7,2,2,11);
 }
 if(p==EXIT){rect(x+7,y+3,3,10,6);rect(x+11,y+6,3,4,10);}
 if(p==game.bubble){M5.Display.drawCircle(board::ox()+x+8,board::oy()+y+8,7,pal[10]);}
 if(p==game.pos){rect(x+2,y+6,8,7,6);rect(x+7,y+2,8,8,7);rect(x+12,y+4,3,4,0);rect(x+1,y+9,4,5,8);rect(x+3,y+13,5,2,7);}
}
static void hud(){
 rect(0,0,320,32,11);char s[60];snprintf(s,sizeof(s),"O2 %d  BAG %d/6  D%d",game.air*100/AirMax,game.cargo,game.permanent.day);textAt(6,4,s,10,2);
 int w=308*game.air/AirMax,r=std::min(w,308*game.reserve()/AirMax);rect(6,24,308,5,0);if(w>0)rect(6,24,w,5,6);for(int x=6;x<6+r;x+=4)rect(x,24,2,5,9);
 rect(0,192,320,48,11);snprintf(s,sizeof(s),"%s %lu",game.map.biome==0?"BAY":game.map.biome==1?"KELP":"WRECK",(unsigned long)game.region);textAt(8,207,s,10,2);rect(204,194,116,44,0);textAt(216,207,game.returning?"...":"SURFACE",7,2);
}
static void draw(){
 rect(0,0,320,240,11);char s[72];
 if(game.scene==Scene::Dive){for(int p=0;p<N;p++)cell(p);hud();return;}
 textAt(16,20,"CHAOS DIVING",6,3);snprintf(s,sizeof(s),"DAY %u/7  SEA %lu",game.permanent.day,(unsigned long)game.permanent.epoch+1);textAt(16,55,s,10);
 snprintf(s,sizeof(s),"COINS %lu",(unsigned long)game.permanent.coins);textAt(16,80,s,9);
 if(game.scene==Scene::Result){textAt(16,110,game.outcome==End::Storm?"CHAOS STORM":game.outcome==End::Lost?"RESCUED / NEW SEA":"SUSHI SALES",7);snprintf(s,sizeof(s),"+%d COINS",game.lastValue);textAt(16,140,s,10);}
 else{rect(0,120,320,36,1);rect(18,108,104,48,4);rect(24,115,92,8,9);rect(34,130,22,20,7);rect(68,130,22,20,6);textAt(150,128,"AWAYA",7);}
 if(!saveOK)textAt(8,166,"SAVE FAILED - RETRY",8,1);
 rect(8,190,148,44,0);textAt(18,205,game.scene==Scene::Result?"CONTINUE":"DIVE",6);
 rect(164,190,148,44,0);textAt(174,205,"LAUNCHER",7);
}
void setup(){
 launcher::begin("chaosdiving","0.0.1");
 board::init();boot=millis();
 textAt(8,10,"",10); // palette loaded below before visible scene
 launcher::assets::begin("chaosdiving",builtin,sizeof(builtin)/sizeof(builtin[0]));
 loadPalette();load();draw();lastTick=millis();
}
void loop(){
 M5.update();uint32_t now=millis();int x,y;
 if(board::tap(x,y)){
  if(game.scene==Scene::Dive){if(y>=192&&x>=204)game.goHome();else if(y>=32&&y<192)game.tap((y-32)/16*W+x/16);}
  else if(y>=190){
   if(x>=164){if(!saveOK){saveOK=save();draw();}else{M5.Speaker.stop();launcher::back();}}
   else if(x<156){if(!saveOK){saveOK=save();draw();}else{if(game.scene==Scene::Result)game.next();else game.start();draw();lastTick=now;}}
  }
 }
 if(game.scene==Scene::Dive&&now-lastTick>=200){
  lastTick=now;auto old=game.region;int p=game.pos,b=game.bubble;game.tick();
  if(game.scene!=Scene::Dive){saveOK=save();draw();}
  else if(old!=game.region)draw();
  else{cell(p);if(b>=0&&b!=p)cell(b);if(game.pos!=p)cell(game.pos);hud();}
 }
 if(!confirmed&&now-boot>=30000){launcher::confirm();confirmed=true;}
 delay(5);
}
