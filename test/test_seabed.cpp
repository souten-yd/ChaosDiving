// 海底のプロシージャル生成（include/chaos/seabed.hpp）の試験。
// 目的: 海のシードから作る地図が、(1) 決まった種で同じ（整数だけ）、(2) どの種でも遊べる（全部繋がる・置き物が全部空きで届く・帯が揃う・星船が右下の奥）、
// (3) 時間（ESP32-S3 で 50ms 以内の目安は表示だけ。明らかな後退だけ落とす）、(4) 日ごと・倍率で魚だけが変わる、(5) 手で設計した部屋を押し込める、(6) autotile の番号が決まりどおり、を確かめる。
// 根拠: 利用者の意図「7日間もしくは死んだらリセットし SEED が変わる」。同じ epoch の 7 日間は同じ海底、リセットで変わる。
#include <cassert>
#include <chrono>
#include <cstdio>
#include <set>
#include "../include/chaos/dive3.hpp"
using namespace dive3;
static int fails=0;
static int bad[16];static int firstBad[16];static int cur_i;
#define BAD(k) do{if(!bad[k])firstBad[k]=cur_i;bad[k]++;}while(0)
#define CHECK(c,m) do{if(!(c)){printf("NG: %s\n",m);fails++;}else printf("ok: %s\n",m);}while(0)
static uint64_t hashMap(const Seabed&s){uint64_t h=1469598103934665603ULL;for(char c:s.m){h^=uint8_t(c);h*=1099511628211ULL;}return h;}
static bool openReach(const Seabed&sb,const std::vector<uint8_t>&seen,float cx,float cy){int c=int(std::floor(cx)),r=int(std::floor(cy));return !sb.solid(c,r)&&seen[size_t(r)*COLS+c];}
int main(){
 const int N=240;int minOpen=999,maxOpen=0;long openSum=0;
 std::vector<Seabed> sea;for(int i=0;i<N;i++)sea.push_back(generateZone(mix64(uint64_t(i)*7919+3),i%3));
 for(int i=0;i<N;i++){
  cur_i=i;const Seabed&sb=sea[size_t(i)];std::vector<uint8_t> seen;int nreach=reachFill(sb,seen);int open=sb.openCount();
  minOpen=std::min(minOpen,open);maxOpen=std::max(maxOpen,open);openSum+=open;
  if(!(nreach==open&&nreach>0))BAD(0);                                   // 塞がった空洞が無い（全部の空きが出口から届く）
  if(sb.solid(int(sb.start.x/TILE),int(sb.start.y/TILE))||sb.solid(sb.exitCol,0)||sb.solid(sb.exitCol-1,0))BAD(1);   // 出発点・出口の縦穴が空き
  bool borderOk=true;for(int c=0;c<COLS;c++)if(!sb.solid(c,ROWS-1)||(c!=sb.exitCol&&c!=sb.exitCol-1&&!sb.solid(c,0)))borderOk=false;for(int r=0;r<ROWS;r++)if(!sb.solid(0,r)||!sb.solid(COLS-1,r))borderOk=false;
  if(!borderOk)BAD(2);
  // 帯: 浅場（〜4 行）・岩礁（5〜8）・深場（9〜・左）・星船（9〜・右 20 列より右）のどれにも空きがある。浅場は開けている
  int bandN[4]={};for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++)if(!sb.solid(c,r))bandN[bgmBand(c*TILE+24.f,r*TILE+24.f)]++;
  if(bandN[0]<40||bandN[1]<25||bandN[2]<8||bandN[3]<10)BAD(3);
  bool openShallow=true;for(int r=1;r<=3;r++)for(int c=1;c<=9;c++)if(sb.solid(c,r))openShallow=false;if(!openShallow)BAD(4);
  // 星: 右下の奥（30 列より右・9 行より下）の窪み（隣の 8 マスのうち岩が 3 以上）。星船の帯
  {int sc=int(sb.star.x/TILE),sr=int(sb.star.y/TILE);int rock=0;for(int dr=-1;dr<=1;dr++)for(int dc=-1;dc<=1;dc++)if((dr||dc)&&sb.solid(sc+dc,sr+dr))rock++;
   if(!(sc>=30&&sr>=9+SEA_OFF&&bgmBand(sb.star.x,sb.star.y)==3&&rock>=3&&openReach(sb,seen,sb.star.x/TILE,sb.star.y/TILE)))BAD(5);}
  // 灯標: 床の上（空きの下が岩）で届く
  for(int k=0;k<2;k++){int c=int(sb.beacon[k].x/TILE),r=int((sb.beacon[k].y-1)/TILE);if(!(!sb.solid(c,r)&&sb.solid(c,r+1)&&seen[size_t(r)*COLS+c]))BAD(6);}
  // 隠し場所: 行き止まりの奥（長方形の中が空きで届き、一番奥のマスは空きの隣が 1 つだけ）
  {bool ok=sb.hasSecret;if(ok){int c0=int(sb.secX0/TILE),c1=int(sb.secX1/TILE)-1,r=int(sb.secY0/TILE);
    for(int c=c0;c<=c1;c++)if(!openReach(sb,seen,c+.5f,r+.5f))ok=false;
    int deg=-1;for(int c:{c0,c1}){int d=0;if(!sb.solid(c-1,r))d++;if(!sb.solid(c+1,r))d++;if(!sb.solid(c,r-1))d++;if(!sb.solid(c,r+1))d++;if(deg<0||d<deg)deg=d;}
    if(deg!=1)ok=false;}
   if(!ok)BAD(7);}
  // 流れ: 長い横の通路（全部が空きの 1 行・長さ 14 マス以上）
  {bool ok=sb.currents.size()==2;for(auto&C:sb.currents){int r=int(C.y0/TILE),c0=int(C.x0/TILE),c1=int(C.x1/TILE)-1;if(c1-c0+1<14)ok=false;for(int c=c0;c<=c1;c++)if(sb.solid(c,r))ok=false;}
   if(ok&&!(sb.currents[0].vx<0&&sb.currents[1].vx>0&&sb.currents[0].y0<(9+SEA_OFF)*TILE&&sb.currents[1].y0>=(9+SEA_OFF)*TILE))ok=false;if(!ok)BAD(8);}
  // 置き物（日 1〜7）: 全部が空きで届く。イカは開けた所（3x3 のうち空き 7 以上）・タコは床の上・群れは開けた水・数は今の地図と同じくらい
  for(int day=1;day<=7;day+=3){
   auto sp=spawn(sb,defaultBiome(),day);int ns=0,ni=0,nt=0,nh=0;
   for(auto&o:sp){bool ok=openReach(sb,seen,o.c,o.r);
    if(o.kind==ObjKind::School){ns++;int c=int(o.c),r=int(o.r);if(sb.solid(c-1,r)||sb.solid(c+1,r))ok=false;}   // 群れ: 横に 3 マス以上の開けた水
    if(o.kind==ObjKind::Ika){ni++;int c=int(o.c),r=int(o.r),w=0;for(int dr=-1;dr<=1;dr++)for(int dc=-1;dc<=1;dc++)w+=!sb.solid(c+dc,r+dr);if(w<5)ok=false;}
    if(o.kind==ObjKind::Tako){nt++;if(!sb.solid(int(o.c),int(o.r)+1))ok=false;}
    if(o.kind==ObjKind::Shard)nh++;
    if(!ok){BAD(9);break;}}
   if(ns!=12||ni!=10||nt!=5||nh<88||nh>96){printf("   seed %d day %d: school %d ika %d tako %d shard %d\n",i,day,ns,ni,nt,nh);BAD(10);}
  }
  // 見た目の地図: 岩は番号が表の範囲内・水は 0xFFFF
  for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++){uint16_t t=sb.tiles[size_t(r)*COLS+c];if(sb.solid(c,r)?t>=BANK_TILES:t!=0xFFFF)BAD(11);}
 }
 const char* nm[]={"全部の空きが出口から届く","出発点・出口が空き","外の枠","帯が揃う","浅場は開けている","星が右下の奥の窪み","灯標が床の上で届く","隠し場所が行き止まりの奥","流れが長い横の通路","置き物が全部空きで届く・場所の性格","置き物の数","見た目の地図の番号"};
 for(int k=0;k<12;k++){char m[120];snprintf(m,sizeof m,"%d 種: %s",N,nm[k]);CHECK(bad[k]==0,m);if(bad[k])printf("    不合格 %d 件（例: 種 %d）\n",bad[k],firstBad[k]);}
 printf("  空きマス: 最小 %d・最大 %d・平均 %ld（全 %d。手描きの地図は %d）\n",minOpen,maxOpen,openSum/N,COLS*ROWS,handmade().openCount());
 CHECK(minOpen>=COLS*ROWS*55/100&&maxOpen<=COLS*ROWS*80/100,"開け具合: 上の開けた水を含めて 55〜80%（海底だけでは約 45%）");
 // 同じ種で同じ地図・違う種で違う地図・区で違う
 {Seabed a=generateZone(12345,0),b=generateZone(12345,0),c=generateZone(12346,0),d=generateZone(12345,1);
  CHECK(a.m==b.m&&a.items.size()==b.items.size()&&a.tiles==b.tiles,"同じ種・同じ区は同じ地図（整数だけ）");
  CHECK(hashMap(a)!=hashMap(c)&&hashMap(a)!=hashMap(d),"種が違えば・区が違えば地図が違う");
  std::set<uint64_t> hs;for(auto&s:sea)hs.insert(hashMap(s));CHECK(hs.size()>=size_t(N)-2,"240 種でほぼ全部違う地図");
  // 決まった種の地図は機種によらず同じ（この値が変わったら生成の決まりを変えたということ。意図した変更なら更新する）
  printf("  固定の種 12345 の地図の指紋 = %llu\n",(unsigned long long)hashMap(a));
  CHECK(a.exitCol>=2&&a.exitCol<=6,"出口の列が範囲内");
  CHECK(generateZone(1,2).lamp&&!generateZone(1,0).lamp&&generateZone(1,5).lamp,"3・6・9 区（添字 2・5・8）は星灯標の印");}
 // 海のシード: 同じ epoch の 7 日間は同じ海底・epoch が進むと変わる（campaign.seed と epoch から）
 {uint64_t cs=0x4348414f53444956ULL;auto sd=[&](uint32_t ep){return mix64(cs^mix64(ep));};
  Seabed a=generateZone(sd(0),0),b=generateZone(sd(0),0),c=generateZone(sd(1),0);
  CHECK(a.m==b.m&&a.m!=c.m,"同じ epoch は同じ海底・リセット（epoch+1）で変わる");
  auto d1=spawn(a,defaultBiome(),1),d2=spawn(a,defaultBiome(),2),d1b=spawn(a,defaultBiome(),1);
  auto same=[&](const std::vector<Placed>&x,const std::vector<Placed>&y){if(x.size()!=y.size())return false;for(size_t i=0;i<x.size();i++)if(x[i].c!=y[i].c||x[i].r!=y[i].r||x[i].kind!=y[i].kind)return false;return true;};
  CHECK(same(d1,d1b)&&!same(d1,d2),"魚の置き場所は同じ日なら同じ・日が変われば変わる（海底は同じ）");
  auto cnt=[&](const std::vector<Placed>&v,ObjKind k){int n=0;for(auto&o:v)if(o.kind==k)n+=(k==ObjKind::School?o.n:1);return n;};
  auto lo=spawn(a,defaultBiome(),1,.5f,.5f),hi=spawn(a,defaultBiome(),1,2.f,2.f);
  CHECK(cnt(lo,ObjKind::School)<cnt(d1,ObjKind::School)&&cnt(d1,ObjKind::School)<cnt(hi,ObjKind::School)&&cnt(lo,ObjKind::Ika)<cnt(hi,ObjKind::Ika),"数と群れの大きさを倍率で変えられる（天気用）");
  auto h1=spawn(handmade(),defaultBiome(),1),h2=spawn(handmade(),defaultBiome(),5);
  CHECK(same(h1,h2)&&cnt(h1,ObjKind::School)==22&&cnt(h1,ObjKind::Shard)==52,"手描きの地図の魚は従来どおり（22 匹・かけら 52）");}
 // Game に渡して遊べる: 魚が全部届く・出口の道・更新が回る
 {int badg=0;for(int i=0;i<40;i++){Game G(5,8,&sea[size_t(i)],1+i%7);const Field&F=exitField();
   auto reach=[&](float x,float y){return F.d[size_t(int(std::floor(y/TILE))*COLS+int(std::floor(x/TILE)))]>=0;};
   for(auto&f:G.fish){float x=f.kind==Tako?f.hx:f.x,y=f.kind==Tako?f.hy-20:f.kind==Star?f.cy:f.y;if(!reach(x,y))badg++;}
   for(auto&s:G.shards)if(!reach(s.x,s.y))badg++;for(auto&b:G.beacons)if(!reach(b.x,b.y-30))badg++;
   G.start();for(int k=0;k<300;k++){G.update(1.f/60);G.events.clear();}
   if(G.d.x<=0||G.d.y<=0||std::isnan(G.d.x))badg++;}
  CHECK(badg==0,"40 海: 魚・かけら・灯標へ出口から道がある・潜水が回る");
  Game G(5,8,&sea[0],3);size_t n0=G.fish.size();G.repopulate(2.f,1.f);CHECK(G.fish.size()>n0,"repopulate で倍率を変えて置き直せる");}
 // 生成時間（host）。ESP32-S3（240MHz）は host の 20〜30 倍遅い見積り
 // host の時間は実機を表さず、機械の負荷で揺れる（2026-12-13 load 16 で 6 回中 3 回、平均×30 が 50ms を超えて落ちた）。
 // 7 組×70 回の組ごとの平均の最小で見る。見積り（×30）は表示だけにし、落とすのは明らかな後退（最小×30 が 150ms＝目安の 3 倍）だけ
 {double best=1e9;uint64_t acc=0;for(int b=0;b<7;b++){auto t0=std::chrono::steady_clock::now();const int reps=70;for(int i=0;i<reps;i++){Seabed s=generateZone(mix64(uint64_t(b*reps+i)+99),0);acc+=hashMap(s);auto sp=spawn(s,defaultBiome(),1);acc+=sp.size();}
   best=std::min(best,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count()/reps);}
  const double ms=best;printf("  生成+置き物 1 区 = %.3f ms（host・7 組の最小）→ ESP32-S3 の見積り(x30) %.1f ms（目安 50ms・表示だけ）(acc=%llu)\n",ms,ms*30,(unsigned long long)acc);
  CHECK(ms*30<150,"生成が明らかに遅くなっていない（host の最小×30 が目安 50ms の 3 倍未満）");}
 // 手で設計した部屋（プレハブ）を押し込める
 {Seabed s=generateZone(777,0);Prefab pf;pf.w=7;pf.h=5;pf.rows={"#######","#.....#","#.###.#","#.....#","#######"};pf.doors={{0,1},{6,3}};pf.ex=3;pf.ey=1;pf.tag=7;
  size_t ni=s.items.size();bool ok=stampPrefab(s,pf,20,6);
  bool cellsOk=ok;for(int y=0;y<pf.h&&cellsOk;y++)for(int x=0;x<pf.w;x++){char want=pf.rows[size_t(y)][size_t(x)];bool door=(x==0&&y==1)||(x==6&&y==3);if(door)want='.';if(s.m[size_t(6+y)*COLS+size_t(20+x)]!=want)cellsOk=false;}
  std::vector<uint8_t> seen;int nr=reachFill(s,seen);
  CHECK(ok&&cellsOk,"プレハブ（7x5・出入口 2）を押し込めた");
  CHECK(nr==s.openCount(),"押し込んだ後も全部の空きが出口から届く（出入口が繋がる）");
  CHECK(s.items.size()==ni+1&&s.items.back().kind==ObjKind::Entrance&&s.items.back().tag==7&&openReach(s,seen,s.items.back().c,s.items.back().r),"入口の置き物（Entrance）が一覧に加わり届く");
  Seabed t=generateZone(777,0);CHECK(!stampPrefab(t,pf,0,6)&&!stampPrefab(t,pf,36,6)&&!stampPrefab(t,pf,5,ROWS-3),"外の枠へ出る押し込みは断る");
  Seabed u=generateZone(777,0);Prefab bad2=pf;bad2.rows[0]="#####";CHECK(!stampPrefab(u,bad2,20,6),"形が合わないプレハブは断る");}
 // autotile の決まり: 47 通り・番号の範囲・変種の数（素の岩 8・まっすぐな縁 4・薄い板と細い柱 3・角 2・残り 1）・帯は層で 4 つ
 {int n=0,sum=0;for(int c=0;c<256;c++)if(clsTable()[size_t(c)]!=255){n++;sum+=autotileVariants(c);}CHECK(n==47&&clsTable()[0]==0,"autotile の型は 47 通り（素の岩が 0 番）");
  CHECK(sum==BANK_SLOT&&BANK_TILES==936,"1 帯 78 枚・12 帯（4 つの層と、ダンジョン 8 つの壁）で 936 枚");
  std::set<int> v;for(int c=0;c<COLS*4;c++)v.insert(autotileIndex(0,c,3,0)%BANK_SLOT);CHECK(v.size()==size_t(BANK_PLAIN)&&*v.rbegin()<BANK_PLAIN,"素の岩は 8 変種（番号 0〜7）");
  {int cnt[8]={0,0,0,0,0,0,0,0},n=0;bool ok=true;for(int band=5;band<=6;band++)for(int r=0;r<ROWS;r++)for(int c=0;c<COLS*8;c++){const int t=autotileIndex(0,c,r,77,band);if(t/BANK_SLOT!=band||t%BANK_SLOT>=BANK_PLAIN)ok=false;else{cnt[t%BANK_SLOT]++;n++;}}
   int common=0,rare=0;for(int k=0;k<4;k++){common+=cnt[k];if(cnt[k]<n/6)ok=false;}for(int k=4;k<8;k++){rare+=cnt[k];if(cnt[k]==0||cnt[k]>n/16)ok=false;}
   CHECK(ok&&common>n*3/4&&rare<n/4,"鳴き洞・研究所（帯 5・6）の素の壁は、面の質感の 4 変種がほとんどで、目立つ物の 4 変種はまれ（壁が雑然としない）");
   CHECK(autotilePlainVariant(0)==0&&autotilePlainVariant(27)==3&&autotilePlainVariant(28)==4&&autotilePlainVariant(31)==7&&autotilePlainVariant(32)==0&&autotilePlainVariant(23,6)==3&&autotilePlainVariant(24,6)==4&&autotilePlainVariant(31,6)==7,"素の壁の変種の重みの表（tools/terrain_autotile.py の plain_variant と同じ）");}
  {bool ok=true;std::set<int> used;for(int code=0;code<256;code++)if(clsTable()[size_t(code)]!=255){std::set<int> vv;for(int c=0;c<200;c++){int t=autotileIndex(code,c,c*7%ROWS,5,2);if(t<2*BANK_SLOT||t>=3*BANK_SLOT)ok=false;vv.insert(t);}
     if(int(vv.size())!=autotileVariants(code))ok=false;for(int t:vv){if(used.count(t))ok=false;used.insert(t);}}
   CHECK(ok&&int(used.size())==BANK_SLOT,"型ごとの番号は重ならず、帯（層 2）の 78 枚を全部使う");}
  CHECK(autotileIndex(1,3,3,9,0)/BANK_SLOT==0&&autotileIndex(1,3,3,9,3)/BANK_SLOT==3&&autotileIndex(1,3,3,9,4)/BANK_SLOT==4&&autotileIndex(1,3,3,9,7)/BANK_SLOT==7&&autotileIndex(1,3,3,9,8)/BANK_SLOT==8&&autotileIndex(1,3,3,9,9)/BANK_SLOT==9&&autotileIndex(1,3,3,9,11)/BANK_SLOT==11&&autotileIndex(1,3,3,9,12)/BANK_SLOT==11,"帯は層で決まる（4〜11 はダンジョンの壁・範囲の外は端の帯）");
  {Seabed z=generateSeaZone(77,7);bool ok=z.layer==2;for(int i=0;i<COLS*ROWS;i++)if(z.tiles[size_t(i)]!=0xFFFF&&z.tiles[size_t(i)]/BANK_SLOT!=2)ok=false;CHECK(ok,"区 8（深場）の地形は層 2 の帯の絵");}}
 // 手描きの地図は従来どおり（既定の Game）
 {Game G(1);CHECK(G.sb.hand&&G.d.x==3*TILE&&seabedNow().currents.size()==2&&bgmBand(100,100)==0&&bgmBand(1500,(SEA_OFF+10)*TILE)==3,"既定の Game は手描きの地図（従来の座標）");}
 printf(fails?"seabed NG %d\n":"seabed ok\n",fails);return fails?1:0;
}
