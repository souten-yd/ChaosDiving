// 一枚絵の動き・天気・時間帯（include/chaos/scenefx.hpp）の試験。
// 目的と根拠:
//  - 参照描画（tools/scenefx/sfx.py）と同じ整数の式で描けている: golden.json の 18 条件（画面・t・分・天気・種・丸い画面）の RGB565 全画素の CRC32 が一致する
//    （設計書 docs/redesign/v3/scenefx/SCENEFX.md の 10 章。一致しなければ式のどこかがずれている）
//  - 操作の場所（港の y>=180 など clipY より下）は、どの時間帯・天気・時刻でも色も天気も触らない（札の下地を変えない）
//  - 時刻 → 時間帯・潮と日 → 天気の決まり、時計が無い時は画面の既定の時間帯
//  - 毎コマの描き直しの速さ（host での 1 コマ）を出す（実機の目安）。面が swapped（実機の canvas）でも同じ絵
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <fstream>
#include <sstream>
#include "engine_common.hpp"
#include "engine/crc32.hpp"
#include "chaos/scenefx.hpp"
using namespace engine;namespace sx=chaos::scenefx;
static std::vector<Blob> blobs;static SpriteSet fxSet;static LayerView bgs[sx::S_COUNT];static sx::State st[sx::S_COUNT];
static std::string pack=PACK_DIR;
static void*al(size_t n){return std::calloc(1,n);}
static void load(){
 blobs.reserve(16);blobs.push_back(loadFile(pack+"/scr_fx.cds"));assert(fxSet.parse(blobs.back().data(),blobs.back().size()));
 for(int i=0;i<sx::S_COUNT;i++){blobs.push_back(loadFile(pack+"/"+std::string(sx::kScenes[i].bg)+".cdl"));assert(bgs[i].parse(blobs.back().data(),blobs.back().size()));
  assert(sx::begin(st[i],i,bgs[i],al));sx::bindSprites(st[i],&fxSet);assert(st[i].haveSpr);}
}
struct Case{const char*scene;int t,minute,wx,seed;bool rnd;};
static int sceneId(const std::string&n){return n=="harbor"?sx::S_HARBOR:n=="fish"?sx::S_FISH:n=="title"?sx::S_TITLE:n=="storm"?sx::S_STORM:sx::S_SHOP;}
static uint32_t render(int id,uint32_t t,int minute,int wx,uint32_t seed,bool rnd,bool swapped,std::vector<uint16_t>&buf,int forceTod=-1){
 int W=rnd?466:320,H=rnd?466:240;buf.assign(size_t(W)*H,0);Surface s(buf.data(),W,H,swapped);
 sx::Env e;e.minute=minute;e.weather=uint8_t(wx);e.seed=seed;e.forceTod=int8_t(forceTod);sx::draw(s,st[id],e,t,rnd);
 if(swapped)for(auto&v:buf)v=swap16(v);
 return crc32(buf.data(),buf.size()*2);
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);puts("scenefx");load();
 // ---- golden
 {std::ifstream f(std::string(GOLDEN_JSON));assert(f);std::string line;int n=0,bad=0;
  while(std::getline(f,line)){auto q=line.find('"');if(q==std::string::npos)continue;auto q2=line.find('"',q+1);std::string key=line.substr(q+1,q2-q-1);uint32_t want=uint32_t(std::stoull(line.substr(line.find(':',q2)+1)));
   std::vector<std::string> p;std::stringstream ss(key);std::string x;while(std::getline(ss,x,'/'))p.push_back(x);
   int id=sceneId(p[0]),t=std::stoi(p[1]),minute=p[2]=="None"?-1:std::stoi(p[2]),wx=std::stoi(p[3]),seed=std::stoi(p[4]);bool rnd=p[5]=="True";
   std::vector<uint16_t> b;uint32_t got=render(id,uint32_t(t),minute,wx,uint32_t(seed),rnd,false,b);
   uint32_t gotSw=render(id,uint32_t(t),minute,wx,uint32_t(seed),rnd,true,b);
   if(got!=want||gotSw!=want){printf("  NG %s want=%u got=%u swapped=%u\n",key.c_str(),want,got,gotSw);bad++;}else printf("  ok %s\n",key.c_str());n++;}
  assert(n==18);assert(bad==0);}
 // ---- 操作の場所は触らない（港 y>=181 は下地のまま。時間帯・天気・時刻を変えても同じ）
 {std::vector<uint16_t> a,b;render(sx::S_HARBOR,0,-1,0,1,false,false,a,sx::T_DAY);
  for(int tod=0;tod<4;tod++)for(int w=0;w<4;w++)for(uint32_t t:{0u,2610u,5000u}){render(sx::S_HARBOR,t,-1,w,1,false,false,b,tod);
   for(int y=181;y<240;y++)for(int x=0;x<320;x++)assert(a[y*320+x]==b[y*320+x]);}
  // 丸い画面でも、絵の下の操作の場所（y>=oy+181）の絵の中の列は同じ
  std::vector<uint16_t> ra,rb;render(sx::S_HARBOR,0,-1,0,1,true,false,ra,sx::T_DAY);const int oy=sx::kScenes[sx::S_HARBOR].oy,ox=sx::kScenes[sx::S_HARBOR].ox;
  for(int w=0;w<4;w++){render(sx::S_HARBOR,2610,-1,w,1,true,false,rb,sx::T_DAY);for(int y=oy+181;y<oy+240;y++)for(int x=ox;x<ox+320;x++)assert(ra[y*466+x]==rb[y*466+x]);}}
 // ---- 天気は 4 つとも、時間帯は 4 つとも別の絵になる
 {std::vector<uint16_t> b;std::set<uint32_t> s;for(int w=0;w<4;w++)s.insert(render(sx::S_HARBOR,900,12*60,w,1,false,false,b));assert(s.size()==4);
  s.clear();for(int m:{6*60,12*60,17*60,23*60})s.insert(render(sx::S_HARBOR,900,m,0,1,false,false,b));assert(s.size()==4);
  // 時計が無い（minute=-1）なら画面の既定: 港=昼・題=夕・店=夕・沖=昼
  assert(render(sx::S_HARBOR,0,-1,0,1,false,false,b)==render(sx::S_HARBOR,0,12*60,0,1,false,false,b));
  assert(render(sx::S_TITLE,0,-1,0,1,false,false,b)==render(sx::S_TITLE,0,17*60,0,1,false,false,b));
  assert(render(sx::S_SHOP,0,-1,0,1,false,false,b)==render(sx::S_SHOP,0,17*60,0,1,false,false,b));
  assert(render(sx::S_FISH,0,-1,0,1,false,false,b)==render(sx::S_FISH,0,12*60,0,1,false,false,b));}
 // ---- 時間帯と天気の決まり
 {int a,b,k;auto S=[&](int m){sx::todState(m,a,b,k);};
  for(auto c:std::vector<std::pair<int,int>>{{4*60+59,3},{5*60+16,0},{8*60+59,0},{9*60+16,1},{15*60+59,1},{16*60+16,2},{19*60+16,3},{0,3},{23*60+59,3}}){S(c.first);assert(a==c.second&&b==c.second&&k==0);}
  S(5*60);assert(a==3&&b==0&&k==0);S(16*60+8);assert(a==1&&b==2&&k==128);S(19*60+15);assert(a==2&&b==3&&k==240);
  // 日本時間: UTC 21:00 は翌朝 6:00。時計が合っていなければ -1
  assert(sx::minuteOfUtc(uint64_t(21*3600),true)==6*60);assert(sx::minuteOfUtc(1,false)==-1);assert(sx::minuteOfUtc(uint64_t(15*3600),true)==0);
  assert(sx::weatherOf(1,0)==sx::W_CLEAR&&sx::weatherOf(2,1)==sx::W_FOG&&sx::weatherOf(3,2)==sx::W_RAIN&&sx::weatherOf(7,2)==sx::W_STORM&&sx::weatherOf(7,0)==sx::W_STORM);}
 // ---- 1 コマの時間（host。実機は 5〜10 倍遅いと見る）
 {std::vector<uint16_t> b;struct T{const char*n;int id;int wx,m;bool rnd;}ts[]={{"harbor core day clear",sx::S_HARBOR,0,12*60,false},{"harbor core day rain",sx::S_HARBOR,2,12*60,false},{"harbor core dawn fog",sx::S_HARBOR,1,6*60,false},
   {"harbor round night storm",sx::S_HARBOR,3,21*60,true},{"fish core day clear",sx::S_FISH,0,12*60,false},{"title round dusk rain",sx::S_TITLE,2,17*60,true},{"shop core night",sx::S_SHOP,0,21*60,false}};
  for(auto&t:ts){int W=t.rnd?466:320,H=t.rnd?466:240;b.assign(size_t(W)*H,0);Surface s(b.data(),W,H,true);sx::Env e;e.minute=t.m;e.weather=uint8_t(t.wx);
   auto t0=std::chrono::steady_clock::now();const int N=20;for(int i=0;i<N;i++)sx::draw(s,st[t.id],e,uint32_t(i*83),t.rnd);
   double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count()/N;printf("  1 コマ %.2f ms  %s\n",ms,t.n);}}
 puts("scenefx ok");
}
