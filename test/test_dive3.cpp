// 新しい潜水（include/chaos/dive3.hpp）の試験。試作 design/docs/redesign/v3/proto/test_play.js と同じ手（ボット）で 1 回の潜水を遊ばせ、
// 1 回の時間・最初の 1 匹までの時間・毎分の捕獲が試作の幅に入ることを確かめる。操作は B だけ（A は作らない）。
// 機種の大きさごと（CoreS3 320x240・StopWatch の丸い画面＝決まりが見る 466x466）に同じ手で走らせ、数字が同じ幅に入ることを確かめる。ボタン（A・B）の操作も確かめる。
// 目的: 試作の決まりの移し間違い（数値・動き・かごの入れ替え・ため・連鎖）を、数字の幅で見張る。根拠: 試作 test_play.js の出力（時間 88〜99 秒・初捕り 1.2〜1.7 秒・毎分 5.1〜6.1 匹）。
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include "chaos/dive3.hpp"
using namespace dive3;
static const float DT=1.f/60;
struct Opt{float noise=0,react=0;bool careful=false,multi=false,drag=false;};
struct Run{float time,score,first,perMin,hit;int shots,misses,chain,multi,rescued,wrong;std::string cargo;State state;};
static std::set<std::string> seenSfx;   // ボットの潜水で鳴った効果音の名前（新しい音のきっかけが決まりから出ることの確認）
static bool roundV(const ViewSpec&v){return v.w!=SW;}
static Run play(int seed,Opt opt,const ViewSpec&vw=VIEW_CORE,Wx wx=Wx::Clear){
 Game G{uint32_t(seed),T.cap,nullptr,1,1,1,nullptr,wx};G.setView(vw);G.start();const bool rnd=roundV(vw);const float cw=vw.w/2.f,ch=vw.h/2.f;
 uint32_t rs=uint32_t(seed)*7919u+13u;auto rand_=[&]{rs=rs*1664525u+1013904223u;return float(rs)/4294967296.f;};
 auto jitter=[&]{return opt.noise*(rand_()*2-1);};
 float t=0,lastWrong=-9,cooldown=0;int wrong=0;auto wrongF=[&]{if(t-lastWrong>1){wrong++;lastWrong=t;}};
 struct Hold{Fish*f=nullptr;float t=0,need=0,x0=0,y0=0;bool on=false;}hold;
 static const float R[][2]={{6.5f,2.4f},{10,3.4f},{15,2.3f},{19.5f,4.2f},{24,3.5f},{29,2.3f},{30.5f,4.5f},{32,6.5f},{32,8.5f},{34,9.8f},{36.4f,11.3f},{28,9.5f},{24.5f,8.5f},{23,7.5f},{27,6.5f},{12,6.5f},{7,7.6f},{7.5f,9.5f},{6.5f,10.6f},{8,8},{4.5f,5.5f}};
 const int NR=int(sizeof(R)/sizeof(R[0]));int ri=0;
 auto scr=[&](float x,float y){return Pt{x-G.cam.x,y-G.cam.y};};
 auto onUi=[&](float sx,float sy){return rnd?G.inBtn(sx,sy):sx>=vw.bx&&sy>=vw.by;};
 // 指で触れる範囲（CoreS3: 空気の帯とかごの外。StopWatch: 円の内側＝半径 199 の中）
 auto usable=[&](float sx,float sy){if(rnd)return hyp(sx-cw,sy-ch)<196&&!G.inBtn(sx,sy);return sx>0&&sx<SW&&sy>0&&sy<SH&&!(sx>250&&sy>175)&&!(sx<100&&sy>215);};
 for(int step=0;step<60*400&&(G.state==State::Dive||G.state==State::Surface||G.state==State::Rescue);step++){
  G.update(DT);for(auto&e:G.events)if(e.t==Ev::Sfx)seenSfx.insert(e.n);G.events.clear();t+=DT;cooldown-=DT;if(G.state!=State::Dive)continue;
  Diver&d=G.d;int freeSlots=G.cap-G.used();
  bool cheap=false;for(auto&c:G.cargo)if(c.kind==Aji)cheap=true;bool done=ri>=NR;
  if(!G.returning&&(G.air<G.need+14||(freeSlots==0&&!cheap)||done)){G.toggleReturn();continue;}
  if(G.returning)continue;
  Fish*tgt=nullptr;float bd=1e9f;
  for(auto&f:G.fish)if(G.catchable(f)&&(SP[f.kind].slots<=freeSlots||(f.kind!=Aji&&G.makeRoom(SP[f.kind],true)))&&!(f.kind==Star&&f.ghost)){float dd=hyp(f.x-d.x,f.y-d.y);if(dd<150&&dd<bd&&los(d.x,d.y,f.x,f.y,3)){bd=dd;tgt=&f;}}
  if(hold.on){
   hold.t+=DT;Fish*f=hold.f;Pt s=scr(f->x+jitter(),f->y+jitter());
   G.move(hold.x0+(f->x-d.x)/4,hold.y0+(f->y-d.y)/4);
   if(hold.t>=hold.need){G.up(onUi(s.x,s.y)?cw+(s.x-cw)*.4f:s.x,onUi(s.x,s.y)?ch+(s.y-ch)*.4f:s.y);hold.on=false;cooldown=.35f+opt.react;}
   continue;
  }
  if(opt.careful&&!tgt&&freeSlots>=2){Fish*tk=nullptr;for(auto&f:G.fish)if(f.kind==Tako&&f.state==FS::Hidden&&hyp(f.hx-d.x,f.hy-d.y)<105&&los(d.x,d.y,f.hx,f.hy-18,3)){tk=&f;break;}
   if(tk){if(d.hasTgt)G.goTo(d.x,d.y);continue;}}
  if(tgt&&cooldown<=0&&bd<T.reach[1]-20){
   int size=SP[tgt->kind].size,want=tgt->kind==Aji&&opt.multi?2:size;Pt s=scr(tgt->x+jitter(),tgt->y+jitter());float sx=s.x,sy=s.y;
   if(onUi(sx,sy)){wrongF();if(!opt.drag){cooldown=.2f;continue;}float L=hyp(sx-cw,sy-ch);sx=cw+(sx-cw)/L*50;sy=ch+(sy-ch)/L*50;}
   if(want==size&&!opt.drag){G.down(sx,sy);if(G.ptr.on&&G.ptr.kind!=PtrKind::Lock)wrongF();G.up(sx,sy);cooldown=.5f+opt.react;}
   else{float x0=rnd?140:80,y0=rnd?320:170;G.down(x0,y0);hold={tgt,0,want==1?.05f:T.lvAt[want]+.08f,x0,y0,true};G.move(x0+(tgt->x-d.x)/4,y0+(tgt->y-d.y)/4);}
   continue;
  }
  Pt wp=P(R[std::min(ri,NR-1)][0],R[std::min(ri,NR-1)][1]);if(hyp(wp.x-d.x,wp.y-d.y)<30){ri++;continue;}
  if(!d.hasTgt||hyp(d.tgt.x-wp.x,d.tgt.y-wp.y)>20){Pt s=scr(wp.x,wp.y);
   if(usable(s.x,s.y)){G.down(s.x,s.y);if(G.ptr.on&&G.ptr.kind==PtrKind::Lock)wrongF();G.up(s.x,s.y);}else G.goTo(wp.x,wp.y);}
 }
 Result r=G.result();std::string cs;for(auto&c:G.cargo)cs+="aits"[c.kind];
 return {G.time,float(r.score),G.stats.firstCatch,float(G.stats.catches.size())/(G.time/60),G.shots?1-float(G.misses)/G.shots:0.f,G.shots,G.misses,r.bestChain,r.bestMulti,r.rescued?1:0,wrong,cs,G.state};
}
#define CHECK(c,m) do{if(!(c)){printf("NG: %s\n",m);fails++;}else printf("ok: %s\n",m);}while(0)
int main(){
 int fails=0;
 // 1) 地図: 置いた物の全部へ出口から行ける
 {Game G{1};int bad=0;const Field&F=exitField();
  auto reach=[&](float x,float y){return F.d[int(std::floor(y/TILE))*COLS+int(std::floor(x/TILE))]>=0;};
  for(auto&f:G.fish){float x=f.kind==Aji||f.kind==Ika||f.kind==Star?f.x:f.hx,y=(f.kind==Tako?f.hy-20:f.kind==Star?f.cy:f.y);if(!reach(x,y))bad++;}
  for(auto&s:G.shards)if(!reach(s.x,s.y))bad++;for(auto&b:G.beacons)if(!reach(b.x,b.y-30))bad++;
  CHECK(bad==0,"魚・かけら・星灯標の全部に出口から道がある");}
// 2) 反応: 押した同じコマで波紋・タップから 120ms 以内に半分の速さ
 // 3) 浮上ボタンは 0.3 秒押し続けで決まる（短いタップでは浮上しない・泡も出ない）
 // 3b) 実機のボタン（A 黄・B 青）: A 短く=小の泡・A 長く=ため・B 短く=ダッシュ・B 0.3 秒=浮上
 for(const ViewSpec*vp:{&VIEW_CORE,&VIEW_ROUND}){const ViewSpec&vw=*vp;const char*nm=roundV(vw)?"丸":"矩";char m[160];
  {Game G{1};G.setView(vw);G.start();for(int i=0;i<150;i++)G.update(DT);
   G.down(vw.w*.78f,vw.h*.5f);G.up(vw.w*.78f,vw.h*.5f);snprintf(m,sizeof m,"[%s] 押した同じコマで波紋が出る",nm);CHECK(G.ripples.size()==1,m);
   float t50=-1;for(int i=1;i<=60;i++){G.update(DT);if(t50<0&&hyp(G.d.vx,G.d.vy)>=T.swim*.5f)t50=i*DT;}
   printf("   [%s] 泳ぎの立ち上がり: 50%% まで %dms\n",nm,int(t50*1000));snprintf(m,sizeof m,"[%s] タップから 120ms 以内に半分の速さ",nm);CHECK(t50>0&&t50<=0.12f,m);}
  {Game G{1};G.setView(vw);G.start();for(int i=0;i<60;i++)G.update(DT);float bx=vw.bx+vw.bw/2,by=vw.by+vw.bh/2;
   G.down(bx,by);for(int i=0;i<10;i++)G.update(DT);G.up(bx,by);snprintf(m,sizeof m,"[%s] 浮上ボタンの短いタップでは浮上しない",nm);CHECK(!G.returning&&G.shots==0,m);
   G.down(bx,by);for(int i=0;i<25;i++)G.update(DT);snprintf(m,sizeof m,"[%s] 浮上ボタンを 0.3 秒押し続けると浮上へ",nm);CHECK(G.returning,m);}
  {Game G{1};G.setView(vw);G.start();for(int i=0;i<150;i++)G.update(DT);G.setTarget(G.d.x+200,G.d.y);for(int i=0;i<60;i++)G.update(DT);   // 右へ泳いでいる
   float air0=G.air;G.keyDown(false);for(int i=0;i<6;i++)G.update(DT);G.keyUp(false);
   snprintf(m,sizeof m,"[%s] A を短く押すと進んでいる向き（右）へ小の泡が 1 発出る",nm);CHECK(G.shots==1&&G.shotsLive.size()==1&&G.shotsLive[0].vx>0&&G.shotsLive[0].level==1&&G.air<air0,m);
   for(int i=0;i<60;i++)G.update(DT);int s0=G.shots;G.keyDown(false);for(int i=0;i<70;i++)G.update(DT);bool charging=G.d.aimOn&&G.d.aim.free;G.keyUp(false);   // 1.17 秒押し続け
   snprintf(m,sizeof m,"[%s] A を押し続けるとため、離すと大きい泡（level 3）で 1 発",nm);CHECK(charging&&G.shots==s0+1&&G.shotsLive.back().level==3&&!G.d.aimOn,m);}
  {Game G{1};G.setView(vw);G.start();for(int i=0;i<150;i++)G.update(DT);float air0=G.air;
   G.keyDown(true);for(int i=0;i<8;i++)G.update(DT);G.keyUp(true);
   snprintf(m,sizeof m,"[%s] B を短く押すとひと蹴りダッシュ（空気 2・浮上はしない）",nm);CHECK(hyp(G.d.bx,G.d.by)>100&&air0-G.air>=T.dashCost-.01f&&!G.returning,m);
   for(int i=0;i<30;i++)G.update(DT);G.keyDown(true);for(int i=0;i<25;i++)G.update(DT);G.keyUp(true);
   snprintf(m,sizeof m,"[%s] B を 0.3 秒押し続けると浮上へ（離してもダッシュしない）",nm);CHECK(G.returning,m);}
  {Game G{1};G.setView(vw);G.start();for(int i=0;i<60;i++)G.update(DT);G.state=State::Result;G.endT=2;G.keyDown(true);bool r=false;for(auto&e:G.events)if(e.t==Ev::Restart)r=true;
   snprintf(m,sizeof m,"[%s] 結果の画面では B（または A）で次へ",nm);CHECK(r,m);}
 }
 // 4) かごの入れ替え: 満杯でも値打ちが上の魚なら安い魚を逃がして入れ替える。同じか安い魚なら入れない
 {Game G{1};for(int i=0;i<8;i++)G.cargo.push_back({Aji,30,false,false});G.score=240;
  CHECK(!G.makeRoom(SP[Aji],true),"満杯で同じ値打ちの魚は入れ替えない");
  CHECK(G.makeRoom(SP[Ika],true),"満杯でも値打ちが上の魚（ika）なら入れ替えられる");
  bool ok=G.makeRoom(SP[Ika]);CHECK(ok&&G.cargo.size()==6&&G.score==180&&G.released.size()==2,"安い 2 匹を逃がして score も引く");
  Game H{1};for(int i=0;i<4;i++)H.cargo.push_back({Ika,90,false,false});
  CHECK(H.makeRoom(SP[Star],true),"ika4 匹（360）の満杯へ星（400）は入れ替えで入る");}
 // 5) 泡: 当たれば包んで包み→かごへ飛び、外れれば弾ける。ため（大きい泡）で群れをまとめ捕り
 {Game G{3};G.start();Fish*a=nullptr;for(auto&f:G.fish)if(f.kind==Aji){a=&f;break;}
  for(int i=0;i<200;i++)G.update(DT);G.d.x=a->x-80;G.d.y=a->y;G.d.path.clear();G.d.hasTgt=false;G.update(DT);
  float x0=a->x-G.d.x,y0=a->y-G.d.y;G.shootFree(x0,y0,1,false);int guard=0;while((G.cargo.empty())&&guard++<600)G.update(DT);
  printf("   1 発目: 泡 %d 発・外れ %d・かご %zu\n",G.shots,G.misses,G.cargo.size());CHECK(G.shots==1&&(G.misses==1||G.cargo.size()==1),"泡は当たれば包み、外れれば弾ける");}
 // 6) 同じ種なら同じ結果（決まりに乱数の揺れがない）
 {Opt h;h.noise=12;h.react=.45f;h.careful=true;Run a=play(4,h),b=play(4,h);CHECK(a.time==b.time&&a.score==b.score&&a.cargo==b.cargo,"同じ種・同じ手なら同じ結果");}
 // 7) ボットで 1 回の潜水を遊ぶ（試作 test_play.js の B の 4 行と同じ手）。機種の大きさごとに同じ幅へ
 for(const ViewSpec*vp:{&VIEW_CORE,&VIEW_ROUND}){const ViewSpec&vw=*vp;const char*nm=roundV(vw)?"丸 466x466（StopWatch）":"矩 320x240（CoreS3）";printf("--- %s ---\n",nm);char m[200];
 struct Row{const char*name;Opt o;bool human;};Opt H;H.noise=12;H.react=.45f;H.careful=true;Opt Hd=H;Hd.drag=true;Opt Hdm=Hd;Hdm.multi=true;
 Row rows[]={{"B 機械の手・魚タップ",Opt{},false},{"B 人・魚タップ",H,true},{"B 人・ドラッグで放つ",Hd,true},{"B 人・ドラッグ＋ためて群れ",Hdm,true}};
 printf("%-30s %6s %6s %6s %8s %6s %5s %5s %5s %s\n","手","時間s","売値","初捕りs","毎分捕獲","命中率","泡","連鎖","まとめ","かご例");
 bool allIn=true,firstIn=true,rateIn=true,multiIn=true;float tmin=1e9f,tmax=0;
 for(auto&row:rows){
  float sum[8]={};Run ex{};for(int s=1;s<=6;s++){Run r=play(s,row.o,vw);if(s==1)ex=r;sum[0]+=r.time;sum[1]+=r.score;sum[2]+=r.first;sum[3]+=r.perMin;sum[4]+=r.hit;sum[5]+=float(r.shots);sum[6]+=float(r.chain);sum[7]+=float(r.multi);
   if(r.state!=State::Result)allIn=false;if(!(r.first>0&&r.first<=15))firstIn=false;}
  for(float&v:sum)v/=6;printf("%-30s %6.1f %6.0f %6.1f %8.1f %6.2f %5.1f %5.1f %5.1f %s\n",row.name,sum[0],sum[1],sum[2],sum[3],sum[4],sum[5],sum[6],sum[7],ex.cargo.c_str());
  if(row.o.multi&&sum[7]<2)multiIn=false;
  if(row.human){tmin=std::min(tmin,sum[0]);tmax=std::max(tmax,sum[0]);}
  if(!(sum[3]>=4.5f&&sum[3]<=7.0f))rateIn=false;
  if(!(sum[0]>=80&&sum[0]<=110)){printf("   (時間 %.1f が 80〜110 秒の外)\n",sum[0]);allIn=false;}
 }
 snprintf(m,sizeof m,"[%s] 全ての手で潜水が結果まで終わり、平均の 1 回が 80〜110 秒（試作 88〜99 秒）",nm);CHECK(allIn,m);
 snprintf(m,sizeof m,"[%s] 最初の 1 匹まで 15 秒以内（全 24 回）",nm);CHECK(firstIn,m);
 snprintf(m,sizeof m,"[%s] 毎分の捕獲が 4.5〜7.0 匹（試作 5.1〜6.1）",nm);CHECK(rateIn,m);
 snprintf(m,sizeof m,"[%s] ためた大きい泡で群れをまとめ捕りできる（最大まとめが平均 2 匹以上）",nm);CHECK(multiIn,m);
 }
 // 8) 音の組み込み（新しい効果音・ジングル・音楽の切り替え）のきっかけ。名前は src/dive_v3.h の kSfx と assets/v2/snd の wav と同じ
 {char m[200];
  for(const char*n:{"bubble_pop","multi_catch","chain_1","chain_2","charge_step","charge_over","dash","wall_bump","squid_ink","octopus_out","basket_full","shard_pick","jingle.catch","jingle.return","perfect"}){
   bool hit=seenSfx.count(n)>0;
   if(!hit){   // ボットの手では出にくいもの（ため過ぎ・ダッシュ・壁・かごの入れ替え・隠し部屋）は直に起こして確かめる
    Game G{1};G.start();G.events.clear();
    if(!std::strcmp(n,"dash")){for(int i=0;i<120;i++)G.update(DT);G.events.clear();G.dash(1,0);}
    else if(!std::strcmp(n,"charge_over")||!std::strcmp(n,"charge_step")){for(int i=0;i<120;i++)G.update(DT);G.events.clear();G.down(100,100);G.move(100,100);for(int i=0;i<150;i++)G.update(DT);}
    else if(!std::strcmp(n,"basket_full")){for(int i=0;i<8;i++)G.cargo.push_back({Aji,30,false,false});G.cap=8;for(auto&f:G.fish)if(f.kind==Ika&&G.catchable(f)){Shot s{f.x,f.y,0,0,&f,3,true,false,0,1};G.shotsLive.push_back(s);break;}for(int i=0;i<30;i++)G.update(DT);}
    else if(!std::strcmp(n,"wall_bump")){for(int i=0;i<120;i++)G.update(DT);G.events.clear();G.d.bx=-300;G.d.by=0;G.d.x=60;G.d.y=2*TILE;for(int i=0;i<60;i++)G.update(DT);}
    else if(!std::strcmp(n,"octopus_out")){for(int i=0;i<30;i++)G.update(DT);G.d.x=8.3f*TILE;G.d.y=8.0f*TILE;G.d.path.clear();G.d.hasTgt=false;for(int i=0;i<400;i++){G.d.x=8.3f*TILE;G.d.y=8.0f*TILE;G.update(DT);for(auto&e:G.events)if(e.t==Ev::Sfx)seenSfx.insert(e.n);G.events.clear();}}
    for(auto&e:G.events)if(e.t==Ev::Sfx)seenSfx.insert(e.n);hit=seenSfx.count(n)>0;
   }
   snprintf(m,sizeof m,"新しい音のきっかけ「%s」が決まりから出る",n);CHECK(hit,m);
  }
  {Game G{1};for(int i=0;i<8;i++)G.cargo.push_back({Aji,30,false,false});G.score=240;G.events.clear();G.makeRoom(SP[Ika]);bool r=false;for(auto&e:G.events)if(e.t==Ev::Sfx&&!std::strcmp(e.n,"fish_release"))r=true;CHECK(r,"かごの入れ替えで逃がすと fish_release が出る");}
  CHECK(bgmBand(100,100)==0&&bgmBand(1500,300)==1&&bgmBand(400,500)==2&&bgmBand(1500,500)==3,"音楽の帯: 浅瀬・岩礁・深み・星船");
  CHECK(std::strcmp(CHAIN_SFX[5],"chain_6")==0,"連鎖の音は 6 まで");}

 // 9) 天気と遊び（docs/redesign/v3/scenefx/SCENEFX.md 11 章）。海底は海のシードから作った物（手描きの地図は天気で変えない）
 {char m[220];
  auto count=[&](const Game&G,int&aji,int&ika,int&tako,int&star,int&sch,int&drift,int&pool){aji=ika=tako=star=0;pool=0;for(auto&f:G.fish){if(f.kind==Aji)aji++;else if(f.kind==Ika)ika++;else if(f.kind==Tako)tako++;else star++;pool+=SP[f.kind].value;}sch=int(G.schools.size());drift=0;for(auto&sc:G.schools)if(sc.flow!=0)drift++;};
  const Wx W4[4]={Wx::Clear,Wx::Haze,Wx::Rain,Wx::Storm};const char*N4[4]={"晴れ","霧","風雨","嵐"};
  long sumPool[4]={},sumAji[4]={},sumIka[4]={},sumStar[4]={},sumSch[4]={};int curOk=0,driftOk=0,seeds=24;bool noStarLost=true;
  for(int seed=1;seed<=seeds;seed++){
   Seabed sb=generateZone(uint64_t(seed)*977,0);
   for(int w=0;w<4;w++){Game G(uint32_t(seed),8,&sb,3,1,1,nullptr,W4[w]);int a,i,t,st,sc,dr,pl;count(G,a,i,t,st,sc,dr,pl);sumPool[w]+=pl;sumAji[w]+=a;sumIka[w]+=i;sumStar[w]+=st;sumSch[w]+=sc;
    if(w==2){if(G.sb.currents.size()==sb.currents.size()+1)curOk++;if(dr==1){driftOk++;const School*ds=nullptr;for(auto&q:G.schools)if(q.flow!=0)ds=&q;const Current&cu=G.sb.currents.back();
      if(!(ds->cy>cu.y0&&ds->cy<cu.y1&&ds->x0>=cu.x0&&ds->x1<=cu.x1))noStarLost=false;}}
    if(w==0&&st!=1)noStarLost=false;
   }
  }
  printf("   天気ごとの魚（24 の海の平均）: 群れ / 群れの魚 / イカ / 星 / 値の合計（かごに入れられる量の上限ではなく置いた量）\n");
  for(int w=0;w<4;w++)printf("   %-4s 群れ %.1f  アジ %.1f  イカ %.1f  星 %.2f  値の合計 %.0f\n",N4[w],sumSch[w]/double(seeds),sumAji[w]/double(seeds),sumIka[w]/double(seeds),sumStar[w]/double(seeds),sumPool[w]/double(seeds));
  CHECK(sumPool[0]>0&&sumStar[0]==seeds,"晴れは今まで通り（星 1）");
  CHECK(sumStar[1]==2*seeds&&sumStar[3]==2*seeds,"霧と嵐は星の魚が 2 匹");
  CHECK(sumIka[3]==sumIka[0]+2*seeds,"嵐はイカが 2 匹増える（5→7）");
  CHECK(sumAji[3]>=sumAji[0]*17/10&&sumAji[3]<=sumAji[0]*22/10,"嵐は群れが ×1.6＋群れ 1 つで魚が約 2 倍（22→約 46 匹）");
  CHECK(sumSch[3]==sumSch[0]+seeds,"嵐は群れが 1 つ増える");
  CHECK(sumPool[3]>=sumPool[0]*13/10&&sumPool[3]<=sumPool[0]*18/10,"嵐は置いた魚の値の合計が晴れの 1.3〜1.8 倍（かごが上限なので稼ぎは選び方で決まる）");
  CHECK(curOk==seeds&&driftOk==seeds&&noStarLost,"風雨は流れの筋が 1 本増え、流れに乗る群れがその筋の中を流れる");
  CHECK(sumPool[2]>sumPool[0]&&sumStar[2]==seeds,"風雨は群れが 1 つ増えるだけ（星は 1）");
  // 嵐: 空気の減り ×1.15
  {Seabed sb=generateZone(5,0);Game A(1,8,&sb,3,1,1,nullptr,Wx::Clear),B(1,8,&sb,3,1,1,nullptr,Wx::Storm);A.start();B.start();for(int i=0;i<600;i++){A.d.y=30;B.d.y=30;A.update(DT);B.update(DT);}
   float ra=T.airMax-A.air,rb=T.airMax-B.air;printf("   10 秒の空気の減り 晴れ %.2f 嵐 %.2f（比 %.3f）\n",ra,rb,rb/ra);CHECK(rb/ra>1.12f&&rb/ra<1.18f,"嵐は空気の減りが ×1.15");}
  // 嵐: 浅場（上から 5 行）で波に流される（周期 3 秒・最大 ±18px/s）。深場では流されない
  {Seabed sb=generateZone(5,0);auto run=[&](Wx w,float y){Game G(1,8,&sb,3,1,1,nullptr,w);G.start();G.d.x=G.sb.start.x;G.d.y=y;float x0=G.d.x,mx=0,v=0;for(int i=0;i<360;i++){G.d.path.clear();G.d.hasTgt=false;G.update(DT);v=std::max(v,std::fabs(G.d.x-x0));mx=std::max(mx,std::fabs(G.d.vx+G.d.bx));}return v;};
   float calm=run(Wx::Clear,60),storm=run(Wx::Storm,60),deep=run(Wx::Storm,8*TILE);printf("   波での横の流れ（6 秒間の最大の動き）晴れ %.1f 嵐の浅場 %.1f 嵐の深場 %.1f px\n",calm,storm,deep);
   CHECK(storm>calm+8&&storm<60,"嵐の浅場は波に左右へ流される");CHECK(deep<=calm+0.5f,"嵐でも深場は流されない");}
  // 嵐: まとめ取りの加点（2 匹以上で +10%/匹・売値そのものは変えない）。単独の取りは晴れと同じ
  {auto val=[&](Wx w,int multi){Seabed sb=generateZone(5,0);Game G(1,8,&sb,3,1,1,nullptr,w);G.start();Fish*f=nullptr;for(auto&q:G.fish)if(q.kind==Ika){f=&q;break;}
    f->state=FS::Wrap;f->st=0;f->multi=multi;f->lv=2;G.pending=2;G.update(DT);return f->val;};
   int c1=val(Wx::Clear,0),s1=val(Wx::Storm,0),c3=val(Wx::Clear,3),s3=val(Wx::Storm,3);printf("   イカ 1 匹の値 晴れ %d 嵐 %d／3 匹まとめ 晴れ %d 嵐 %d\n",c1,s1,c3,s3);
   CHECK(c1==s1&&c3==c1&&s3>c3&&s3<=c3*13/10,"嵐の加点はまとめ取りだけ（単独は晴れと同じ・3 匹で約 +20%）");}
  // 霧: 気づく距離 ×0.75（イカが近づいても気づきにくい）
  {   CHECK(Game(1,8,nullptr,3,1,1,nullptr,Wx::Haze).sense()==0.75f&&Game(1).sense()==1.f,"霧の気づく距離は ×0.75");}
  // 嵐・霧・風雨でも、手描きの地図をボットが遊べる（空気 ×1.15・波があっても 1 回の潜水が終わる）
  {Opt H;H.noise=12;H.react=.45f;H.careful=true;float t=0,sc=0;int n=0,res=0;for(int sd=1;sd<=6;sd++){Run r=play(sd,H,VIEW_CORE,Wx::Storm);t+=r.time;sc+=r.score;n++;res+=r.state==State::Result;}
   printf("   嵐（手描きの地図・人の手）平均 時間 %.1f 売値 %.0f\n",t/n,sc/n);snprintf(m,sizeof m,"嵐でも潜水が結果まで終わり、平均 70〜115 秒");CHECK(res==n&&t/n>=70&&t/n<=115,m);}
 }
 printf(fails?"FAILED\n":"PASS dive3\n");return fails?1:0;
}
