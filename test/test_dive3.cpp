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
#include "chaos/darkness.hpp"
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
  const float wr=R[std::min(ri,NR-1)][1];Pt wp=P(R[std::min(ri,NR-1)][0],wr>=3?wr+SEA_OFF:wr);   // 手描きの地図は、開けた水の分だけ下げてある（seabed.hpp の handmade）if(hyp(wp.x-d.x,wp.y-d.y)<30){ri++;continue;}
  if(!d.hasTgt||hyp(d.tgt.x-wp.x,d.tgt.y-wp.y)>20){Pt s=scr(wp.x,wp.y);
   if(usable(s.x,s.y)){G.down(s.x,s.y);if(G.ptr.on&&G.ptr.kind==PtrKind::Lock)wrongF();G.up(s.x,s.y);}else G.goTo(wp.x,wp.y);}
 }
 Result r=G.result();std::string cs;for(auto&c:G.cargo)cs+="aits"[c.kind];
 return {G.time,float(r.score),G.stats.firstCatch,float(G.stats.catches.size())/(G.time/60),G.shots?1-float(G.misses)/G.shots:0.f,G.shots,G.misses,r.bestChain,r.bestMulti,r.rescued?1:0,wrong,cs,G.state};
}
// ---- 生成した海（開けた水＋海底）での潜水のボット。魚へ最短で寄って泡で捕り、かごが一杯・空気が帰還ラインの手前・目標に着いたら浮上する。
// mode 0: 水の中（浅場）だけで捕る往復／mode 1: 海底の奥の星の窪みまで行き、途中の魚を捕って帰る。目的: 基準のボンベ（装備なし）の量が「浅場の往復は余り、海底の奥まで行って帰るには工夫が要る」ことを数で見張る。
struct SeaRun{float time=0,airEnd=0,airMax=0,minMargin=1e9f,bottomT=-1,starT=-1,starMargin=0,starBudget=0;int cargo=0,score=0,shots=0;bool surfaced=false,rescued=false,autoR=false;State state=State::Dive;Result res;};
static SeaRun playSea(int seed,const RigLevels&rg,int mode,Wx wx=Wx::Clear){
 const Seabed sb=generateZone(uint64_t(seed)*977,0);const Effects fx=effects(rg);Game G(uint32_t(seed),fx.cap+2,&sb,1,1,1,nullptr,wx,&fx);G.start();
 SeaRun r;r.airMax=fx.airMax;bool reachedStar=false;const float waterY=float((SEA_OFF+3)*TILE);
 for(int step=0;step<60*1200&&G.state!=State::Result&&G.state!=State::Surface;step++){
  G.update(DT);G.events.clear();if(G.state!=State::Dive)continue;Diver&d=G.d;
  r.minMargin=std::min(r.minMargin,G.air-G.need);if(r.bottomT<0&&d.y>(SEA_OFF+8)*TILE)r.bottomT=G.time;
  if(G.returning)continue;
  const int free_=G.cap-G.used();
  if(mode==1&&!reachedStar&&hyp(d.x-sb.star.x,d.y-sb.star.y)<90){   // 星の窪みに着いた: ここで何秒とどまれる余裕があるか（空気の余裕 ÷ その深さでの減り）を記録して浮上
   reachedStar=true;r.starT=G.time;r.starMargin=G.air-G.need;r.starBudget=r.starMargin/G.drainNow();G.toggleReturn();continue;}
  if(G.air<G.need+8||(mode==0&&(free_<=0||G.time>200))){G.toggleReturn();continue;}
  Fish*tgt=nullptr;float bd=1e9f;
  for(auto&f:G.fish)if(G.catchable(f)&&SP[f.kind].slots<=free_&&f.kind!=Tako&&!(f.kind==Star&&f.ghost)&&(mode==1||f.y<waterY)){
   float dd=hyp(f.x-d.x,f.y-d.y);if(mode==1&&dd>110)continue;if(dd<bd){bd=dd;tgt=&f;}}
  if(tgt&&bd<T.reach[1]*fx.reachMul-30&&los(d.x,d.y,tgt->x,tgt->y,3)){if(d.cool<=0&&!d.aimOn)G.shootFree(tgt->x-d.x,tgt->y-d.y,std::max(1,SP[tgt->kind].size),false);continue;}
  if(tgt){if(!d.hasTgt||hyp(d.tgt.x-tgt->x,d.tgt.y-tgt->y)>40)G.goTo(tgt->x,tgt->y);continue;}
  if(mode==1){if(!d.hasTgt)G.goTo(sb.star.x-30,sb.star.y);}else if(!d.hasTgt)G.toggleReturn();
 }
 r.time=G.time;r.airEnd=G.air;r.cargo=int(G.cargo.size());r.score=G.score;r.shots=G.shots;r.state=G.state;r.res=G.result();r.surfaced=G.state==State::Surface||G.state==State::Result;r.rescued=G.rescued;r.autoR=G.autoReturned;
 return r;
}
static int fx_cap(const Effects&f){return f.cap+2;}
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
  if(!(sum[3]>=3.0f&&sum[3]<=7.0f))rateIn=false;
  if(!(sum[0]>=50&&sum[0]<=110)){printf("   (時間 %.1f が 50〜110 秒の外)\n",sum[0]);allIn=false;}
 }
 snprintf(m,sizeof m,"[%s] 全ての手で潜水が結果まで終わり、平均の 1 回が 50〜110 秒（縦に長くなった手描きの地図）",nm);CHECK(allIn,m);
 snprintf(m,sizeof m,"[%s] 最初の 1 匹まで 15 秒以内（全 24 回）",nm);CHECK(firstIn,m);
 snprintf(m,sizeof m,"[%s] 毎分の捕獲が 3.0〜7.0 匹（泳ぐ道が縦に長くなった分、試作 5.1〜6.1 より少ない）",nm);CHECK(rateIn,m);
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
    else if(!std::strcmp(n,"basket_full")){G.cargo.push_back({Star,400,false,false});G.cap=1;for(auto&f:G.fish)if(f.kind==Ika&&G.catchable(f)){Shot s{f.x,f.y,0,0,&f,3,true,false,0,1};G.shotsLive.push_back(s);break;}for(int i=0;i<30;i++)G.update(DT);}
    else if(!std::strcmp(n,"jingle.catch")){G.cap=1;for(auto&f:G.fish)if(f.kind==Aji&&G.catchable(f)){Shot s{f.x,f.y,0,0,&f,1,false,false,0,1};G.shotsLive.push_back(s);break;}for(int i=0;i<60;i++){G.update(DT);for(auto&e:G.events)if(e.t==Ev::Sfx)seenSfx.insert(e.n);G.events.clear();}}   // かごが 1 枠で、アジを 1 匹入れる＝一杯
    else if(!std::strcmp(n,"squid_ink")){for(auto&f:G.fish)if(f.kind==Ika){G.d.x=f.x-70;G.d.y=f.y;G.d.path.clear();G.d.hasTgt=false;f.face=-1;break;}for(int i=0;i<200;i++){G.update(DT);for(auto&e:G.events)if(e.t==Ev::Sfx)seenSfx.insert(e.n);G.events.clear();}}   // イカの前（左向き）に立つ＝気づいて墨を噴く
    else if(!std::strcmp(n,"wall_bump")){for(int i=0;i<120;i++)G.update(DT);G.events.clear();G.d.bx=-300;G.d.by=0;G.d.x=60;G.d.y=2*TILE;for(int i=0;i<60;i++)G.update(DT);}
    else if(!std::strcmp(n,"octopus_out")){for(int i=0;i<30;i++)G.update(DT);G.d.x=8.3f*TILE;G.d.y=(8.0f+SEA_OFF)*TILE;G.d.path.clear();G.d.hasTgt=false;for(int i=0;i<400;i++){G.d.x=8.3f*TILE;G.d.y=(8.0f+SEA_OFF)*TILE;G.update(DT);for(auto&e:G.events)if(e.t==Ev::Sfx)seenSfx.insert(e.n);G.events.clear();}}
    for(auto&e:G.events)if(e.t==Ev::Sfx)seenSfx.insert(e.n);hit=seenSfx.count(n)>0;
   }
   snprintf(m,sizeof m,"新しい音のきっかけ「%s」が決まりから出る",n);CHECK(hit,m);
  }
  {Game G{1};for(int i=0;i<8;i++)G.cargo.push_back({Aji,30,false,false});G.score=240;G.events.clear();G.makeRoom(SP[Ika]);bool r=false;for(auto&e:G.events)if(e.t==Ev::Sfx&&!std::strcmp(e.n,"fish_release"))r=true;CHECK(r,"かごの入れ替えで逃がすと fish_release が出る");}
  CHECK(bgmBand(100,100)==0&&bgmBand(1500,300)==0&&bgmBand(1500,(SEA_OFF+6)*TILE)==1&&bgmBand(400,(SEA_OFF+10)*TILE)==2&&bgmBand(1500,(SEA_OFF+10)*TILE)==3,"音楽の帯: 浅瀬・岩礁・深み・星船");
  CHECK(std::strcmp(CHAIN_SFX[5],"chain_6")==0,"連鎖の音は 6 まで");}

 // 9) 天気と遊び（docs/redesign/v3/scenefx/SCENEFX.md 11 章）。海底は海のシードから作った物（手描きの地図は天気で変えない）
 {char m[220];
  auto count=[&](const Game&G,int&aji,int&ika,int&tako,int&star,int&sch,int&drift,int&pool){aji=ika=tako=star=0;pool=0;for(auto&f:G.fish){if(f.kind==Aji)aji++;else if(f.kind==Ika)ika++;else if(f.kind==Tako)tako++;else star++;pool+=SP[f.kind].value;}sch=int(G.schools.size());drift=0;for(auto&sc:G.schools)if(sc.flow!=0&&sc.ay==3)drift++;};   // 流れに乗る群れのうち、風雨の流れの筋に乗る物（ay=3。回遊の群れは ay=10）
  const Wx W4[4]={Wx::Clear,Wx::Haze,Wx::Rain,Wx::Storm};const char*N4[4]={"晴れ","霧","風雨","嵐"};
  long sumPool[4]={},sumAji[4]={},sumIka[4]={},sumStar[4]={},sumSch[4]={};int curOk=0,driftOk=0,seeds=24;bool noStarLost=true;
  for(int seed=1;seed<=seeds;seed++){
   Seabed sb=generateZone(uint64_t(seed)*977,0);
   for(int w=0;w<4;w++){Game G(uint32_t(seed),8,&sb,3,1,1,nullptr,W4[w]);int a,i,t,st,sc,dr,pl;count(G,a,i,t,st,sc,dr,pl);sumPool[w]+=pl;sumAji[w]+=a;sumIka[w]+=i;sumStar[w]+=st;sumSch[w]+=sc;
    if(w==2){if(G.sb.currents.size()==sb.currents.size()+1)curOk++;if(dr==1){driftOk++;const School*ds=nullptr;for(auto&q:G.schools)if(q.flow!=0&&q.ay==3)ds=&q;const Current&cu=G.sb.currents.back();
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
   float ra=A.fx.airMax-A.air,rb=B.fx.airMax-B.air;printf("   10 秒の空気の減り 晴れ %.2f 嵐 %.2f（比 %.3f）\n",ra,rb,rb/ra);CHECK(rb/ra>1.12f&&rb/ra<1.18f,"嵐は空気の減りが ×1.15");}
  // 嵐: 浅場（上から 5 行）で波に流される（周期 3 秒・最大 ±18px/s）。深場では流されない
  {Seabed sb=generateZone(5,0);auto run=[&](Wx w,float y){Game G(1,8,&sb,3,1,1,nullptr,w);G.start();G.d.x=G.sb.start.x;G.d.y=y;float x0=G.d.x,mx=0,v=0;for(int i=0;i<360;i++){G.d.path.clear();G.d.hasTgt=false;G.update(DT);v=std::max(v,std::fabs(G.d.x-x0));mx=std::max(mx,std::fabs(G.d.vx+G.d.bx));}return v;};
   float calm=run(Wx::Clear,60),storm=run(Wx::Storm,60),deep=run(Wx::Storm,(8+SEA_OFF)*TILE);printf("   波での横の流れ（6 秒間の最大の動き）晴れ %.1f 嵐の浅場 %.1f 嵐の深場 %.1f px\n",calm,storm,deep);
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
   printf("   嵐（手描きの地図・人の手）平均 時間 %.1f 売値 %.0f\n",t/n,sc/n);snprintf(m,sizeof m,"嵐でも潜水が結果まで終わり、平均 50〜115 秒");CHECK(res==n&&t/n>=50&&t/n<=115,m);}
 }

 // 10) 新しい潜水の作り（深い海・多い空気）。生成した海を、貪欲なボットが遊ぶ
 {char m[220];
  RigLevels base{};
  printf("   基準のボンベ %.0f（装備なし）・減り %.2f/秒 → 何もしないで %.0f 秒\n",effects(base).airMax,T.drain,effects(base).airMax/T.drain);
  for(int mode=0;mode<2;mode++){
   float tAvg=0,airAvg=0,budAvg=0,starT=0;int resc=0,n=0,cg=0,sn=0;
   for(int sd=1;sd<=8;sd++){SeaRun r=playSea(sd,base,mode);n++;tAvg+=r.time;airAvg+=r.airEnd;resc+=r.rescued;cg+=r.cargo;if(r.starT>0){sn++;budAvg+=r.starBudget;starT+=r.starT;}}
   printf("   ボット %s（装備なし・8 つの海）: 平均 %.0f 秒・終わりの空気 %.0f/%.0f・かご %.1f・救助 %d",mode?"海底の奥の星まで往復":"水の中だけ（かごが一杯まで）",tAvg/n,airAvg/n,effects(base).airMax,float(cg)/n,resc);
   if(mode)printf("・星の窪みへ %d/%d が着き %.0f 秒・そこで帰りの分を残してとどまれるのは %.0f 秒",sn,n,sn?starT/sn:0.f,sn?budAvg/sn:0.f);printf("\n");
   if(mode==0){snprintf(m,sizeof m,"水の中だけの往復は空気が余る（終わりの空気が 7 割以上・救助なし）");CHECK(airAvg/n>effects(base).airMax*.7f&&resc==0,m);}
   else{snprintf(m,sizeof m,"星の窪みまで全員が着き、帰りの分を残してとどまれるのは 50〜150 秒（海底の奥の探索には工夫が要る）");CHECK(sn==n&&budAvg/n>50&&budAvg/n<150&&resc==0,m);}
  }
 }

 // 11) 装備の効果（rig.hpp の effects 1 か所で決まる。装備の段 + 外からの補正）
 {char m[220];RigLevels z{};auto lv=[&](int k,int v){RigLevels r{};r[size_t(k)]=uint8_t(v);return effects(r);};
  const Effects e0=effects(z);
  CHECK(e0.airMax==180&&e0.drainMul==1&&e0.lightR==80&&e0.costMul==1&&e0.reachMul==1&&e0.chargeMul==1&&e0.swimMul==1&&e0.cap==6&&e0.autoLevel==0,"装備なしは基準の値（空気 180・ライト半径 80・かご 6・自動帰還なし）");
  CHECK(lv(R_TANK,4).airMax==300&&lv(R_TANK,2).airMax==240,"空気筒: 段ごとに +30（0〜4 で 180→300）");
  CHECK(lv(R_REG,4).drainMul<lv(R_REG,2).drainMul&&lv(R_REG,2).drainMul<1&&std::fabs(lv(R_REG,4).drainMul-.68f)<1e-4f,"呼吸器: 段ごとに減りが 8% 減る（4 段で ×0.68）");
  CHECK(lv(R_LIGHT,4).lightR==168&&lv(R_LIGHT,1).lightR==102&&lv(R_LIGHT,4).lightPow>lv(R_LIGHT,0).lightPow,"ライト: 半径 80→168（元の明るさの芯は 0.7 倍）・外への漏れも段で増える");
  CHECK(lv(R_POWER,4).chargeMul<1&&lv(R_POWER,4).areaMul>1&&lv(R_POWER,4).assist>e0.assist&&lv(R_POWER,4).hitR>0,"泡の力: ため時間が短い・まとめ捕りの範囲・狙いの補助・当たりが広い");
  CHECK(lv(R_REACH,4).reachMul>1.3f&&lv(R_REACH,4).shotMul>1.2f&&lv(R_REACH,4).rangeMul>1.3f,"泡の距離: 届く距離・飛ぶ速さ・自動で狙う距離が伸びる");
  CHECK(std::fabs(lv(R_THRIFT,4).costMul-.6f)<1e-4f&&lv(R_THRIFT,1).costMul==.9f,"泡の節約: 1 発の消費が段ごとに 10% 減る");
  CHECK(lv(R_FIN,3).swimMul==1.15f&&lv(R_BASKET,3).cap==12&&lv(R_AUTO,3).autoLevel==3&&lv(R_AUTO,9).autoLevel==3,"推進 +15%・かご 6→12・自動帰還は 3 段まで");
  {Bonus b;b.lv[R_TANK]=2;b.airAdd=10;CHECK(effects(z,b).airMax==effects(lv(R_TANK,2).airMax>0?[&]{RigLevels r{};r[R_TANK]=2;return r;}():z).airMax+10,"外からの補正（将来のスキル・スーツ）は段に足される（空気筒 +2 段と空気 +10）");}
  { // 上限を超えた段は丸められる
   RigLevels r{};r[R_FIN]=200;CHECK(effects(r).swimMul==1.15f,"保存の壊れた段は上限で止める");}
  // 決まりの中で効く
  {RigLevels r{};r[R_TANK]=3;Effects f=effects(r);Game G(1,8,nullptr,1,1,1,nullptr,Wx::Clear,&f);CHECK(G.air==270&&G.fx.airMax==270,"空気筒 3 段で潜ると空気は 270");}
  {auto drop=[&](int reg){RigLevels r{};r[R_REG]=uint8_t(reg);Effects f=effects(r);Seabed sb=generateZone(5,0);Game G(1,8,&sb,1,1,1,nullptr,Wx::Clear,&f);G.start();for(int i=0;i<600;i++){G.d.y=30;G.update(DT);}return f.airMax-G.air;};
   float a=drop(0),b=drop(4);printf("   10 秒の空気の減り 呼吸器 0 段 %.2f・4 段 %.2f（比 %.3f）\n",a,b,b/a);CHECK(std::fabs(b/a-.68f)<.01f,"呼吸器 4 段は浅場の減りが ×0.68");}
  {auto cost=[&](int th,int lvl){RigLevels r{};r[R_THRIFT]=uint8_t(th);Effects f=effects(r);Game G(1,8,nullptr,1,1,1,nullptr,Wx::Clear,&f);G.start();float a0=G.air;G.shootFree(1,0,lvl,false);return a0-G.air;};
   CHECK(std::fabs(cost(0,1)-1.5f)<1e-4f&&std::fabs(cost(4,1)-.9f)<1e-4f&&std::fabs(cost(4,3)-4.2f)<1e-4f,"泡の節約: 小 1.5→0.9・大 7→4.2 の空気");}
  {auto life=[&](int rc){RigLevels r{};r[R_REACH]=uint8_t(rc);Effects f=effects(r);Game G(1,8,nullptr,1,1,1,nullptr,Wx::Clear,&f);G.start();G.shootFree(1,0,2,false);const Shot&s=G.shotsLive.back();return std::pair<float,float>{hyp(s.vx,s.vy)*s.life,hyp(s.vx,s.vy)};};
   auto a=life(0),b=life(4);printf("   泡 中の届く距離 %.0f→%.0f px・速さ %.0f→%.0f px/s\n",a.first,b.first,a.second,b.second);
   CHECK(std::fabs(a.first-T.reach[2])<1&&std::fabs(b.first-T.reach[2]*effects([&]{RigLevels r{};r[R_REACH]=4;return r;}()).reachMul)<1&&b.second>a.second,"泡の距離 4 段: 届く距離 190→258 px・速さも上がる");}
  {auto lvl=[&](int pw,float t){RigLevels r{};r[R_POWER]=uint8_t(pw);Effects f=effects(r);Game G(1,8,nullptr,1,1,1,nullptr,Wx::Clear,&f);return G.levelFor(t);};
   CHECK(lvl(0,.35f)==1&&lvl(4,.35f)==2&&lvl(0,.5f)==2&&lvl(4,.7f)==3&&lvl(0,.7f)==2,"泡の力 4 段: 0.35 秒で中・0.7 秒で大（基準は 0.45 秒・0.95 秒）");}
  {auto rch=[&](int fin){RigLevels r{};r[R_FIN]=uint8_t(fin);Effects f=effects(r);Seabed sb=generateZone(5,0);Game G(1,8,&sb,1,1,1,nullptr,Wx::Clear,&f);G.start();G.d.x=G.sb.start.x;G.d.y=G.sb.start.y;G.setTarget(G.d.x+2000,G.d.y);for(int i=0;i<180;i++)G.update(DT);return G.d.x-G.sb.start.x;};
   float a=rch(0),b=rch(3);printf("   3 秒で泳ぐ距離 推進 0 段 %.0f・3 段 %.0f px\n",a,b);CHECK(b>a*1.1f,"推進 3 段は泳ぐのが速い");}
  // ライトと暗さ（darkness.hpp）
  {bool mono=true;int prev=16;for(float y=0;y<float(ROWS*TILE);y+=8){int a=ambient16(y);if(a>prev)mono=false;prev=a;}
   CHECK(mono&&ambient16(100)==16&&ambient16(float((SEA_OFF-4)*TILE))>=10&&ambient16(float((SEA_OFF+4)*TILE))<=9&&ambient16(float((SEA_OFF+7)*TILE))<=6&&ambient16(float((SEA_OFF+11)*TILE))<=3&&ambient16(float((ROWS-1)*TILE))<=2,"深さで暗くなる（浅場 16→中層 約 12→岩礁 約 5→深場 3→最下部 2。上から下へ増えない）");
   LightTable t;t.build(100,.5f);LightTable w;w.build(100,.2f);
   CHECK(t.at(0)==256&&t.at(65*65)==256&&t.at(90*90)<256&&t.at(90*90)>t.at(99*99)&&t.at(120*120)>0&&t.at(151*151)==0&&t.at(120*120)>w.at(120*120),"ライト: 半径の 0.7 倍までは元の明るさ・縁へなめらかに暗く・外は薄明かりが 1.5 倍まで漏れ、強いほど広い");
   int amb=ambient16(float((SEA_OFF+11)*TILE));
   CHECK(darkLevel(amb,256)==0&&darkLevel(amb,0)==16-amb&&darkLevel(16,0)==0,"暗さの段: ライトの中心は暗さ 0・外は周りの明るさだけ・浅場は暗さなし");
   RigLevels r0{},r4{};r4[R_LIGHT]=4;LightTable a0,a4;a0.build(effects(r0).lightR,effects(r0).lightPow);a4.build(effects(r4).lightR,effects(r4).lightPow);
   const int d2=100*100;CHECK(darkLevel(amb,a4.at(d2))<darkLevel(amb,a0.at(d2)),"深場で、距離 100px の暗さはライト 4 段のほうが明るい（ライトが要る）");}
 }
 // 12) 帰還ライン（need）: 出口までの道のり・泳ぐ速さ・かごの重さ・減り（呼吸器・深さ）から。ラインを切ると知らせ・矢印
 {char m[220];
  auto probe=[&](float y,int cargoN,const RigLevels&rg){   // y<0: 星の窪み（海底の奥）に置く
   Effects f=effects(rg);Seabed sb=generateZone(5,0);Game G(1,fx_cap(f),&sb,1,1,1,nullptr,Wx::Clear,&f);G.start();
   for(int i=0;i<cargoN;i++)G.cargo.push_back({Aji,30,false,false});G.d.x=y<0?G.sb.star.x:G.sb.start.x;G.d.y=y<0?G.sb.star.y:y;G.d.path.clear();G.d.hasTgt=false;G.update(DT);return std::tuple<float,float,float>{G.need,G.homeDist,G.drainNow()};};
  RigLevels z{},fin{},reg{};fin[R_FIN]=3;reg[R_REG]=4;
  auto nearP=probe(60,0,z),deepP=probe(-1,0,z),deepHeavy=probe(-1,8,z),deepFin=probe(-1,0,fin),deepReg=probe(-1,0,reg);
  printf("   帰還ライン（空気）: 出口の近く %.1f（道のり %.0f px）・深場 %.1f（%.0f px）・深場でかご 8 匹 %.1f・推進 3 段 %.1f・呼吸器 4 段 %.1f\n",std::get<0>(nearP),std::get<1>(nearP),std::get<0>(deepP),std::get<1>(deepP),std::get<0>(deepHeavy),std::get<0>(deepFin),std::get<0>(deepReg));
  CHECK(std::get<0>(deepP)>std::get<0>(nearP)*5&&std::get<1>(deepP)>std::get<1>(nearP)*5,"帰還ラインは出口までの距離に応じて動く（深いほど高い）");
  CHECK(std::get<0>(deepHeavy)>std::get<0>(deepP)&&std::get<0>(deepFin)<std::get<0>(deepP)&&std::get<0>(deepReg)<std::get<0>(deepP),"かごが重いと高く・推進が速い・呼吸器で減りが少ないと低くなる");
  {Effects f=effects(z);float expect=std::get<1>(deepP)/(T.swim*f.swimMul*T.returnSpeed)*std::get<2>(deepP)*1.08f+T.homeMargin;CHECK(std::fabs(expect-std::get<0>(deepP))<.05f,"帰還ラインの式: 道のり ÷（泳ぐ速さ×帰りの倍率）× 減り × 1.08 + 4");}
  // 知らせ: ライン手前（warn 1）・ラインを切った（warn 2・warn_limit の音）。矢印の向きは出口へ下る向き
  {Effects f=effects(z);Seabed sb=generateZone(5,0);Game G(1,fx_cap(f),&sb,1,1,1,nullptr,Wx::Clear,&f);G.start();G.d.x=G.sb.star.x;G.d.y=G.sb.star.y;G.d.path.clear();G.d.hasTgt=false;
   G.update(DT);G.air=G.need+f.airMax*T.homePad*.5f;G.events.clear();G.update(DT);bool nearEv=false;for(auto&e:G.events)if(e.t==Ev::Sfx&&!std::strcmp(e.n,"warn_near"))nearEv=true;int w1=G.warn;
   G.air=G.need-3;G.events.clear();G.update(DT);bool limEv=false;for(auto&e:G.events)if(e.t==Ev::Sfx&&!std::strcmp(e.n,"warn_limit"))limEv=true;int w2=G.warn;
   const Field&F=exitField();int c=int(G.d.x/TILE),r=int(G.d.y/TILE);int nc=int(std::floor((G.d.x+G.homeDx*TILE)/TILE)),nr=int(std::floor((G.d.y+G.homeDy*TILE)/TILE));
   float here=F.d[size_t(r*COLS+c)],next=(nc>=0&&nr>=0&&nc<COLS&&nr<ROWS)?F.d[size_t(nr*COLS+nc)]:-1;
   CHECK(w1==1&&nearEv&&w2==2&&limEv,"ライン手前で warn_near（黄）・ラインを切ると warn_limit（赤）");
   CHECK(next>=0&&next<here&&std::fabs(hyp(G.homeDx,G.homeDy)-1)<1e-3f,"矢印の向き（homeDx,homeDy）は出口へ近づく向きの単位ベクトル");}
 }
 // 13) 自動帰還システム: 空気 0 で働き、段ごとに持ち帰る割合が違う。海のリセット（Lost）にはせず、星 1・修理代の代償
 {char m[220];
  auto run=[&](int level,int n){RigLevels rg{};rg[R_AUTO]=uint8_t(level);Effects f=effects(rg);Seabed sb=generateZone(5,0);Game G(1,12,&sb,1,1,1,nullptr,Wx::Clear,&f);G.start();
   for(int i=0;i<n;i++){G.cargo.push_back({i%2?Ika:Aji,i%2?90+i:30+i,false,false});G.score+=G.cargo.back().val;}
   G.d.x=sb.start.x;G.d.y=(SEA_OFF+9)*TILE+24.f;G.d.path.clear();G.d.hasTgt=false;G.shardCount=3;G.update(DT);G.air=.05f;bool sawAuto=false,sawRescue=false;
   for(int i=0;i<60*60&&G.state!=State::Result;i++){G.update(DT);G.events.clear();sawAuto|=G.state==State::Auto;sawRescue|=G.state==State::Rescue;}
   return std::tuple<Result,bool,bool,float>{G.result(),sawAuto,sawRescue,G.air};};
  int exp[4][2]={{0,0},{4,4},{6,2},{8,0}};   // 8 匹から持ち帰る数・手放す数（段 0 は救助）
  for(int level=1;level<=3;level++){auto [R,a,rs,air]=run(level,8);
   printf("   自動帰還 %d 段: 8 匹から %d 匹を持ち帰り %d 匹を手放した・修理代 %d・星 %d\n",level,R.autoKept,R.autoLost,R.repair,R.stars);
   snprintf(m,sizeof m,"自動帰還 %d 段: 8 匹のうち %d 匹を持ち帰る（救助ではない・Lost の扱いにならない・星 1）",level,exp[level][0]);
   CHECK(a&&!rs&&R.autoReturned&&!R.rescued&&R.autoKept==exp[level][0]&&R.autoLost==exp[level][1]&&R.stars==1&&int(R.n[0]+R.n[1]+R.n[2]+R.n[3])==exp[level][0],m);}
  {auto [R,a,rs,air]=run(0,8);CHECK(!a&&rs&&R.rescued&&!R.autoReturned&&R.stars==0&&int(R.n[0]+R.n[1])<=1,"自動帰還なし（段 0）は今どおり救助（獲物は 1 匹だけ・星 0）");}
  {auto [R,a,rs,air]=run(1,8);CHECK(R.autoKept==4&&R.n[1]==4,"持ち帰るのは値打ちの高い獲物から（イカ 4 匹が残る）");
   const int sc=R.score;CHECK(R.repair==autoRepairFee(sc)&&R.repair>0&&sc-R.repair<sc&&autoRepairFee(100)==15&&autoRepairFee(0)==0,"修理代は売値の 15%（わざと使うほうが得にならない）");}
  {CHECK(autoKeepCount(1,1)==1&&autoKeepCount(1,5)==3&&autoKeepCount(2,5)==4&&autoKeepCount(3,5)==5&&autoKeepCount(1,0)==0&&autoKeepCount(0,5)==0,"持ち帰る数の丸め: 半分は切り上げ（5 匹→3）・4 分の 3 は四捨五入（5 匹→4）");}
  {RigLevels rg{};rg[R_AUTO]=3;Effects f=effects(rg);Game G(1,8,nullptr,1,1,1,nullptr,Wx::Clear,&f);G.start();for(int i=0;i<600;i++)G.update(DT);CHECK(G.state==State::Dive&&!G.autoReturned,"空気があるうちは自動帰還は働かない");}
 }
 printf(fails?"FAILED\n":"PASS dive3\n");return fails?1:0;
}
