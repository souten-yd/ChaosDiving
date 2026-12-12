// 8bit パレットの層（CDL2 mode 3・4）の試験。目的: 1 画素 16bit の層（mode 0〜2）と、同じ絵を 8bit の番号＋256 色の表にした層で、
//   描いた絵が 1 画素も違わない（劣化 0）ことを確かめる。実機の海の背景・地形を PSRAM から読む量を半分にするための形式。
// 根拠: tools/cdpack.py が、256 色以下の層・タイルだけを無劣化でパレットにする（色替え Tint は表に焼き込んでも関数が同じなので結果が同じ）。
//   描く側は d[x]=lut[番号]。lut は呼び出しごと・描き手ごとの PalLut（スタック）。2 コアの別々の帯でぶつからない（test_band_mt が既定の束＝パレットの束で確かめる）。
// 入力: PACK16_DIR（cdpack --no-pal8 の束＝0.9.6 と同じ）と PACK_DIR（既定の束＝パレット入り）。同じ pack.json から作る
//   1) 形式: mode と大きさ、全画素の読み戻し（pixelAt）が両方で一致、古い読み手（0.9.6 の format.hpp の写し）が mode 3・4 を拒む、壊れたパレット層を拒む
//   2) 描く道具: blitRegion・blitRegionTint（flip・濃さ・加算・swapped・はみ出し）を 16bit とパレットで描き比べ
//   3) 地形の層: drawLayerTint を 20 バイオームの色替え × 区の境目の混ぜ（隣の区つき）× swapped、ダンジョンの壁の帯（tile 312 以降）、drawLayerDun、drawLayer
//   4) 潜水の画面: 全場面（CoreS3 と丸い画面・swapped 両方・数コマ）の絵の hash が 16bit の束とパレットの束で一致（バイオーム 20 種の場面を含む）
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "engine_common.hpp"
#include "../src/dive3_view.h"
#include "../src/dive3_round.h"
#include "render_v3.hpp"
namespace legacy{
#include "legacy_format.hpp"
}
using namespace dive3;using namespace engine;using namespace v3;
static int fails=0,checks=0;
#define CHECK(c,m) do{checks++;if(!(c)){printf("NG: %s\n",m);fails++;}}while(0)
static const std::string P16=PACK16_DIR,P8=PACK_DIR;
struct L2{Blob b;LayerView v;bool ok=false;};
static L2* loadLayer(const std::string&dir,const char*name){
 std::string p=dir+"/"+name;if(!exists(p))return nullptr;L2*l=new L2;l->b=loadFile(p);l->ok=l->v.parse(l->b.data(),l->b.size());return l;
}
static const char* kLayers[]={"bg_sea.cdl","bg_sea_r.cdl","bg_wide.cdl","bg_wide_r.cdl","scr_title.cdl","scr_harbor.cdl","scr_shop.cdl","scr_gear.cdl","scr_chart.cdl","scr_journal.cdl","scr_newfish.cdl","scr_fish.cdl","scr_storm.cdl",
 "terrain.cdl","terrain_d1.cdl","terrain_d2.cdl","terrain_d3.cdl","terrain_d4.cdl","terrain_d5.cdl","terrain_d6.cdl","terrain_d7.cdl","terrain_d8.cdl","tiles.cdl"};
static uint64_t fnv(const void*p,size_t n){uint64_t h=1469598103934665603ull;const uint8_t*b=(const uint8_t*)p;for(size_t i=0;i<n;i++){h^=b[i];h*=1099511628211ull;}return h;}
static uint32_t rnd(uint32_t&s){s=s*1664525u+1013904223u;return s>>8;}

// ---- 1) 形式
static void testFormat(){
 int pal=0;
 for(const char*n:kLayers){
  L2*a=loadLayer(P16,n);L2*b=loadLayer(P8,n);
  CHECK(a&&b&&a->ok&&b->ok,"両方の束の層が読める");if(!a||!b||!a->ok||!b->ok){printf("  %s\n",n);continue;}
  CHECK(a->v.mode<=ModeOpaque&&!a->v.pal,"16bit の束は mode 0〜2");
  const LayerView&A=a->v,&B=b->v;
  CHECK(A.w==B.w&&A.h==B.h&&A.tiles==B.tiles&&A.cols==B.cols&&A.rows==B.rows&&A.tileCount==B.tileCount&&A.flags==B.flags&&A.parX==B.parX&&A.key==B.key&&A.offY==B.offY,"大きさ・タイル・視差が同じ");
  CHECK(A.opaqueMode()==B.opaqueMode(),"不透明か色キーかが同じ");
  size_t cnt=size_t(A.w)*A.h*(A.tiles?A.tileCount:1);size_t bad=0;
  for(size_t i=0;i<cnt;i++)if(A.pixelAt(i)!=B.pixelAt(i))bad++;
  CHECK(bad==0,"全画素の RGB565（色キーの画素は key の色）が一致");if(bad)printf("  %s: %zu 画素違う\n",n,bad);
  if(A.tiles){bool m=true;for(int r=0;r<A.rows;r++)for(int c=0;c<A.cols;c++)if(A.tileAt(c,r)!=B.tileAt(c,r))m=false;CHECK(m,"タイルの並びが同じ");}
  if(B.pal8()){pal++;
   CHECK(B.mode==(A.mode==ModeKey?ModePalKey:ModePalOpaque),"色キー→mode 3・不透明→mode 4");
   CHECK(B.mode!=ModePalKey||B.keyIdx==255,"mode 3 の透明の番号は 255");
   CHECK(B.mode!=ModePalKey||B.paletteAt(B.keyIdx)==B.key,"mode 3 の表の keyIdx 番は key の色");
   CHECK(!B.alpha,"パレットの層に A4 は無い");
   CHECK(b->b.size()<a->b.size()*6/10,"束が 6 割より小さい");
   // 古い読み手（0.9.6）は mode 3・4 を拒む。16bit の層は読める
   legacy::engine::LayerView old;CHECK(!old.parse(b->b.data(),b->b.size()),"0.9.6 の読み手はパレットの層を拒む");
   legacy::engine::LayerView old2;CHECK(old2.parse(a->b.data(),a->b.size()),"0.9.6 の読み手は 16bit の層を読める");
   // 壊れたパレットの層は新しい読み手も拒む（落ちない）
   {Blob c=b->b;LayerView t;c.data()[48+10]^=1;CHECK(!t.parse(c.data(),c.size()),"表を壊すと CRC で拒む");}
   {Blob c=b->b;LayerView t;c.data()[47]=0x7F;CHECK(!t.parse(c.data(),c.size(),false),"palOff が範囲外なら拒む（CRC を見ない道でも）");}
   {Blob c=b->b;LayerView t;CHECK(!t.parse(c.data(),size_t(48+256),false),"表が切れていたら拒む");}
   {Blob c=b->b;LayerView t;CHECK(!t.parse(c.data(),c.size()-5000,false),"画素・地図が切れていたら拒む");}
  }
  delete a;delete b;
 }
 CHECK(pal==21,"パレットになった層は 21 枚（bg_sea・bg_sea_r・scr 9・terrain 9・tiles）。bg_wide・bg_wide_r（256 色超）は 16bit のまま");
 {L2*w=loadLayer(P8,"bg_wide.cdl");CHECK(w&&w->v.mode==ModeOpaque&&!w->v.pal,"256 色を超える bg_wide は 16bit のまま");delete w;}
 {L2*w=loadLayer(P8,"bg_wide_r.cdl");CHECK(w&&w->v.mode==ModeOpaque&&!w->v.pal,"256 色を超える bg_wide_r は 16bit のまま");delete w;}
 {L2*w=loadLayer(P8,"terrain.cdl");CHECK(w&&w->v.mode==ModePalKey&&w->v.tiles,"terrain は mode 3");delete w;}
 {L2*w=loadLayer(P8,"bg_sea.cdl");CHECK(w&&w->v.mode==ModePalOpaque,"bg_sea は mode 4");delete w;}
}

// ---- 2) 描く道具
static std::vector<uint16_t> noise(int w,int h,uint32_t seed){std::vector<uint16_t> v(size_t(w)*h);for(auto&x:v)x=uint16_t(rnd(seed));return v;}
static void testBlit(){
 const char* files[]={"terrain.cdl","terrain_d3.cdl","tiles.cdl","bg_sea.cdl","scr_title.cdl"};
 static dive3::Tint tints[4];
 {const TintSpec ts[4]={{{0,1,2},{16,16,16},{0,0,0}},{{2,1,0},{26,8,6},{2,0,0}},{{1,2,0},{10,11,12},{3,-2,1}},{{0,1,2},{12,15,16},{12,14,16}}};for(int i=0;i<4;i++)tints[i].build(ts[i]);}
 uint32_t seed=77;long cases=0,bad=0;
 for(const char*fn:files){
  L2*a=loadLayer(P16,fn);L2*b=loadLayer(P8,fn);if(!a||!b||!a->ok||!b->ok||!b->v.pal8()){CHECK(false,"パレットの層を読めた");continue;}
  const int ntile=a->v.tiles?a->v.tileCount:1;
  for(int rep=0;rep<40;rep++){
   const unsigned t=unsigned(rnd(seed)%ntile);const Src s16=layerSrc(a->v,t),s8=layerSrc(b->v,t);
   CHECK(s8.pal&&!s16.pal&&s8.opaque==s16.opaque,"Src の作り");
   const int tw=std::min<int>(a->v.w,96),th=std::min<int>(a->v.h,96);
   const int sx=int(rnd(seed)%8),sy=int(rnd(seed)%8),w=std::max(1,tw-sx-int(rnd(seed)%8)),h=std::max(1,th-sy-int(rnd(seed)%8));
   const int dx=int(rnd(seed)%120)-30,dy=int(rnd(seed)%140)-30;const bool flip=rnd(seed)&1,add=(rnd(seed)%4)==0;const unsigned ga=rep%3==0?16u:rep%3==1?9u:3u;
   const int ti=int(rnd(seed)%4);
   for(int sw=0;sw<2;sw++)for(int tintOn=0;tintOn<2;tintOn++){
    std::vector<uint16_t> A=noise(100,100,uint32_t(rep)*13+7),B=A;Surface d16(A.data(),100,100,sw!=0),d8(B.data(),100,100,sw!=0);
    if(tintOn){blitRegionTint(d16,s16,sx,sy,w,h,dx,dy,flip,ga,tints[ti]);blitRegionTint(d8,s8,sx,sy,w,h,dx,dy,flip,ga,tints[ti]);}
    else{blitRegion(d16,s16,sx,sy,w,h,dx,dy,flip,ga,add);blitRegion(d8,s8,sx,sy,w,h,dx,dy,flip,ga,add);}
    cases++;if(A!=B){bad++;if(bad<5)printf("  不一致 %s tile=%u sw=%d tint=%d flip=%d ga=%u add=%d\n",fn,t,sw,tintOn,int(flip),ga,int(add));}
   }
  }
  delete a;delete b;
 }
 printf("blitRegion・blitRegionTint: %ld 通り・不一致 %ld\n",cases,bad);
 CHECK(cases>0&&bad==0,"blitRegion・blitRegionTint がパレットと 16bit で同じ絵");
 // 同じ PalLut を別の表・別の色替えへ使い回しても古い表を使わない
 {L2*a=loadLayer(P8,"terrain.cdl");L2*c=loadLayer(P8,"terrain_d2.cdl");L2*a16=loadLayer(P16,"terrain.cdl");L2*c16=loadLayer(P16,"terrain_d2.cdl");
  PalLut lc;bool same=true;
  for(int k=0;k<6;k++){const bool useA=k%2==0;const Src s8=layerSrc(useA?a->v:c->v,3),s16=layerSrc(useA?a16->v:c16->v,3);
   for(int ti=0;ti<4;ti++){std::vector<uint16_t> X(48*48,0),Y(48*48,0);Surface x(X.data(),48,48,true),y(Y.data(),48,48,true);
    blitRegionTint(x,s8,0,0,48,48,0,0,false,16,tints[ti],&lc);blitRegionTint(y,s16,0,0,48,48,0,0,false,16,tints[ti]);if(X!=Y)same=false;
    std::fill(X.begin(),X.end(),0);std::fill(Y.begin(),Y.end(),0);blitRegion(x,s8,0,0,48,48,0,0,false,16,false,&lc);blitRegion(y,s16,0,0,48,48,0,0,false,16,false);if(X!=Y)same=false;}}
  CHECK(same,"PalLut を表・色替えの違う呼び出しで使い回しても結果が変わらない");delete a;delete c;delete a16;delete c16;}
}

// ---- 3) 地形の層
static void testLayers(){
 L2*t16=loadLayer(P16,"terrain.cdl");L2*t8=loadLayer(P8,"terrain.cdl");
 L2*d16[DUN_BANDS],*d8[DUN_BANDS];const LayerView*dp16[DUN_BANDS],*dp8[DUN_BANDS];
 for(int k=0;k<DUN_BANDS;k++){char fn[24];snprintf(fn,sizeof fn,"terrain_d%d.cdl",k+1);d16[k]=loadLayer(P16,fn);d8[k]=loadLayer(P8,fn);dp16[k]=&d16[k]->v;dp8[k]=&d8[k]->v;}
 CHECK(t16&&t8&&t8->v.pal8(),"地形が読める");if(!t16||!t8)return;
 // 地図は自前（通常のタイル・空・ダンジョンの壁の帯 312 以降を混ぜる）
 const int cols=9,rows=6;std::vector<uint8_t> map(size_t(cols)*rows*2);uint32_t seed=5;
 for(int i=0;i<cols*rows;i++){uint16_t t;const int k=int(rnd(seed)%10);if(k==0)t=0xFFFF;else if(k<=6)t=uint16_t(rnd(seed)%312);else t=uint16_t(BANK_SLOT*4+rnd(seed)%(BANK_SLOT*DUN_BANDS));map[size_t(i)*2]=uint8_t(t&255);map[size_t(i)*2+1]=uint8_t(t>>8);}
 std::vector<uint8_t> plain=map;for(size_t i=0;i+1<plain.size();i+=2){uint16_t t=uint16_t(plain[i]|(plain[i+1]<<8));if(t!=0xFFFF&&t>=312){t=uint16_t(t%312);plain[i]=uint8_t(t&255);plain[i+1]=uint8_t(t>>8);}}   // drawLayer（汎用）は壁の帯を知らない: 312 未満だけの地図
 LayerView P16=t16->v,P8=t8->v;P16.map=P8.map=plain.data();P16.cols=P8.cols=cols;P16.rows=P8.rows=rows;
 LayerView L16=t16->v,L8=t8->v;L16.map=L8.map=map.data();L16.cols=L8.cols=cols;L16.rows=L8.rows=rows;
 Tint bt[BIOMES];for(int i=0;i<BIOMES;i++)bt[i].build(biomeDefs()[size_t(i)].tint);
 const float cams[][2]={{0,0},{37,21},{300,150},{700,420}};
 long cases=0,bad=0;
 for(int sw=0;sw<2;sw++)for(int b=0;b<BIOMES;b++)for(int e=0;e<3;e++)for(auto&cm:cams){
  const Tint*tl=e>=1?&bt[(b+3)%BIOMES]:nullptr,*tr=e==2?&bt[(b+11)%BIOMES]:nullptr;const int zoneW=cols*48;
  std::vector<uint16_t> A(size_t(320)*240,0x1234),B=A;Surface s16(A.data(),320,240,sw!=0),s8(B.data(),320,240,sw!=0);
  drawLayerTint(s16,L16,cm[0],cm[1],bt[b],tl,tr,zoneW,dp16);drawLayerTint(s8,L8,cm[0],cm[1],bt[b],tl,tr,zoneW,dp8);
  cases++;if(A!=B){bad++;if(bad<5)printf("  drawLayerTint 不一致 sw=%d biome=%d edge=%d cam=%g,%g\n",sw,b,e,cm[0],cm[1]);}
 }
 for(int sw=0;sw<2;sw++)for(auto&cm:cams){
  std::vector<uint16_t> A(size_t(320)*240,0x1234),B=A,C=A,D=A;Surface s16(A.data(),320,240,sw!=0),s8(B.data(),320,240,sw!=0),c16(C.data(),320,240,sw!=0),c8(D.data(),320,240,sw!=0);
  drawLayerDun(s16,L16,dp16,cm[0],cm[1]);drawLayerDun(s8,L8,dp8,cm[0],cm[1]);cases++;if(A!=B){bad++;printf("  drawLayerDun 不一致 sw=%d\n",sw);}
  drawLayer(c16,P16,cm[0],cm[1]);drawLayer(c8,P8,cm[0],cm[1]);cases++;if(C!=D){bad++;printf("  drawLayer 不一致 sw=%d\n",sw);}
 }
 // 帯（60 行）に分けて描いても全画面と同じ（パレット）
 {Tint&tn=bt[7];std::vector<uint16_t> F(size_t(320)*240,0),G(size_t(320)*240,0);Surface f(F.data(),320,240,true);drawLayerTint(f,L8,120,80,tn,&bt[2],&bt[9],cols*48,dp8);
  for(int y0=0;y0<240;y0+=60){std::vector<uint16_t> bb(size_t(320)*60);Surface band(bb.data(),320,240,true);band.y0=y0;band.y1=y0+60;drawLayerTint(band,L8,120,80,tn,&bt[2],&bt[9],cols*48,dp8);std::memcpy(G.data()+size_t(y0)*320,bb.data(),bb.size()*2);}
  cases++;if(F!=G){bad++;printf("  帯の絵が全画面と違う\n");}}
 printf("地形の層（drawLayerTint 20 バイオーム×境目×swapped×カメラ・drawLayerDun・drawLayer・帯）: %ld 通り・不一致 %ld\n",cases,bad);
 CHECK(cases>0&&bad==0,"地形の層がパレットと 16bit で同じ絵");
 for(int k=0;k<DUN_BANDS;k++){delete d16[k];delete d8[k];}delete t16;delete t8;
}

// ---- 4) 潜水の画面
static std::map<std::string,uint64_t> g_hash;static bool g_record=true;static long g_cmp=0,g_diff=0;static std::string g_name;
static void note(const std::string&k,const void*p,size_t n){const uint64_t h=fnv(p,n);if(g_record)g_hash[k]=h;else{g_cmp++;auto it=g_hash.find(k);if(it==g_hash.end()||it->second!=h){g_diff++;if(g_diff<8)printf("  不一致: %s\n",k.c_str());}}}
static void onScene(v3::View&V,Game&G,bool round){
 const uint32_t rs0=V.rs;
 for(int k=0;k<4;k++){
  if(k>0)for(float t=0;t<.25f;t+=1.f/60){G.update(1.f/60);G.events.clear();}
  if(round){const int W=v3::RW,H=v3::RH;std::vector<uint16_t> a(size_t(W)*H,0);V.rs=rs0;Surface s(a.data(),W,H,true);v3::drawDiveRound(s,V,G);note(g_name+" r f"+std::to_string(k),a.data(),a.size()*2);continue;}
  for(int sw=0;sw<2;sw++){std::vector<uint16_t> a(size_t(v3::SW)*v3::SH,0);V.rs=rs0;Surface s(a.data(),v3::SW,v3::SH,sw!=0);v3::drawDive(s,V,G);note(g_name+" sw"+std::to_string(sw)+" f"+std::to_string(k),a.data(),a.size()*2);}
 }
}
static void testScenes(){
 std::vector<std::string> scenes={"swim","aimB","charge","multi","fly","ika","lowair","star","tako","secret","beacon","current","result","surface",
  "sea3","sea7","sea12345","dv,seed=5,row=10","dv,seed=9,row=30,col=10","dv,seed=5,row=40,air=10","dv,seed=5,row=20,line=2",
  "zn,sea=5,home=0,lit=0,z=2,x=300","zn,sea=7,z=6,x=500,y=600","zn,sea=7,z=11,x=500,y=900","zn,sea=3,z=1,x=500,y=1000","zn,sea=7,z=4,x=1800,y=300",
  "al,ty=1,n=3,amt=2,blast=1","tag","tagfull","zoo1","zoo2","zoo3"};
 for(int d=0;d<8;d++)for(int r=-1;r<4;r++){char bf[64];if(r<0)snprintf(bf,sizeof bf,"dun,sea=5,dun=%d",d);else snprintf(bf,sizeof bf,"dun,sea=5,dun=%d,room=%d",d,r);scenes.push_back(bf);}
 scenes.push_back("dun,sea=5,dun=1,room=1,dark=0");scenes.push_back("dun,sea=5,dun=3,room=2,lit=40");
 for(int b=0;b<BIOMES;b++){char bf[64];snprintf(bf,sizeof bf,"bio,b=%d,row=14,col=20",b);scenes.push_back(bf);}   // 20 バイオームの色替え
 g_render_hook=onScene;
 for(int pass=0;pass<2;pass++){
  g_record=pass==0;const std::string&dir=pass==0?P16:P8;
  for(const std::string&sc:scenes)for(int round=0;round<2;round++){g_name=sc+(round?" R":"");if(render_v3(dir,"",sc,round!=0)!=0){printf("NG: 場面が作れない %s\n",sc.c_str());fails++;}}
 }
 printf("潜水の場面 %zu × (CoreS3 swapped 2 + 丸い画面) × 4 コマ: 比べた絵 %ld 枚・不一致 %ld\n",scenes.size(),g_cmp,g_diff);
 CHECK(g_cmp>0&&g_diff==0&&g_cmp==long(g_hash.size()),"全場面の絵が 16bit の束とパレットの束で 1 画素も違わない");
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);
 testFormat();testBlit();testLayers();testScenes();
 printf("%s (%d 件の確認)\n",fails?"失敗":"合格",checks);
 return fails?1:0;
}
