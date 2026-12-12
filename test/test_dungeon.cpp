// スペシャルダンジョン（枠組みと D1 遺棄船「白鳥丸」。WORLD_PLAN 4・4b・4e・8 の P4・保存 V20）の試験。
// 目的: ①部屋がつながる（扉を開ければ全部の水・鍵・盤・宝・出口へ届く。閉じた扉の向こうへは届かない）②入口が海に出る（1 区・届く・他の区は変わらない）
//       ③入口と出口の往復（海の側の魚・灯標・帰還の目標が元に戻る）④中の帰還ラインと自動帰還 ⑤鍵・盤・扉・宝箱・番人 ⑥報酬が 1 回だけ ⑦保存 V20 と V19 からの移行
// 根拠: 世界の計画 4（共通の仕組み）・4b（構造物の群れ・看板の報酬）・4e（初踏破で必ず 1 回、2 回目から素材とお金）。
#include <cassert>
#include <cstdio>
#include "chaos/dive3.hpp"
#include "chaos/game.hpp"
#include "chaos/save.hpp"
#include "chaos/save_journal.hpp"
using namespace dive3;
#define CHECK(c,msg) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);return 1;}}while(0)
static Game mk(uint64_t sea,uint8_t looted=0,const Effects*fx=nullptr){SeaSpec sp;sp.seed=sea;sp.home=0;sp.lit=0;sp.looted=looted;return Game(7,8,nullptr,1,1,1,nullptr,Wx::Clear,fx,&sp);}
static void run(Game&G,float sec){for(float t=0;t<sec;t+=1.f/60){G.update(1.f/60);G.events.clear();}}
static void tele(Game&G,float x,float y){G.d.x=x;G.d.y=y;G.d.path.clear();G.d.hasTgt=false;G.d.vx=G.d.vy=G.d.bx=G.d.by=0;}
static int reach(const Seabed&s,int c0,int r0,std::vector<uint8_t>&seen){
 seen.assign(COLS*ROWS,0);std::vector<int> q{r0*COLS+c0};seen[size_t(r0*COLS+c0)]=1;
 for(size_t h=0;h<q.size();h++){int c=q[h]%COLS,r=q[h]/COLS;static const int DC[4]={1,-1,0,0},DR[4]={0,0,1,-1};
  for(int k=0;k<4;k++){int nc=c+DC[k],nr=r+DR[k];if(s.solid(nc,nr)||seen[size_t(nr*COLS+nc)])continue;seen[size_t(nr*COLS+nc)]=1;q.push_back(nr*COLS+nc);}}
 return int(q.size());
}
int main(){
 const int NR=dunInfo(DUN_D1).rooms;
 // ① 部屋: 4 つ・端の通り道が両側で揃う・扉を開ければ（鍵も盤も取った状態）全部の水へ届く・閉じた扉の向こうへは届かない・物は水の中
 for(uint64_t k=1;k<=40;k++){const uint64_t sea=mix64(k*104729);
  DunRun open;open.doors=3;open.keyTaken=true;DunRun shut;
  std::vector<Seabed> rooms,closed;for(int i=0;i<NR;i++){rooms.push_back(buildDunRoom(0,i,sea,open));closed.push_back(buildDunRoom(0,i,sea,shut));}
  for(int i=0;i+1<NR;i++){int rows=0;for(int r=0;r<ROWS;r++){const bool a=!rooms[size_t(i)].solid(COLS-1,r),b=!rooms[size_t(i+1)].solid(0,r);CHECK(a==b,"部屋の端の通り道が両側で揃う");rows+=a;}CHECK(rows==2,"通り道は 2 行");}
  std::vector<uint8_t> seen;
  for(int i=0;i<NR;i++){const Seabed&s=rooms[size_t(i)];const int sc=int(s.start.x/TILE),sr=int(s.start.y/TILE);CHECK(!s.solid(sc,sr),"始点は水");
   const int n=reach(s,sc,sr,seen);CHECK(n==s.openCount(),"扉を開ければ部屋の水は 1 つながり");
   int lc=-1;for(int r=0;r<ROWS;r++)if(!s.solid(0,r)){lc=r;break;}if(i>0)CHECK(lc>=0&&seen[size_t(lc*COLS)],"左の通り道から始点へ届く");
   for(auto&o:s.items){const int c=int(o.c),r=int(o.r);
    if(o.kind==ObjKind::Key||o.kind==ObjKind::Switch||o.kind==ObjKind::Chest||o.kind==ObjKind::Note||o.kind==ObjKind::DunExit||o.kind==ObjKind::Shard||o.kind==ObjKind::Guard||o.kind==ObjKind::School){CHECK(!s.solid(c,r)&&seen[size_t(r*COLS+c)],"置き物は水の中で始点から届く");}
    if(o.kind==ObjKind::Beacon){CHECK(s.solid(c,int(o.r-.5f)+1)&&!s.solid(c,int(o.r-.5f)),"空気だまりは床の上");}}
   int nb=0;for(auto&o:s.items)nb+=o.kind==ObjKind::Beacon;CHECK(nb==2,"空気だまりは部屋ごとに 2 つ");CHECK(s.layer==4,"部屋は船体の帯（4）で描く");
   for(size_t t=0;t<s.tiles.size();t++)if(s.tiles[t]!=0xFFFF)CHECK(s.tiles[t]/BANK_SLOT==4&&s.tiles[t]<BANK_TILES,"部屋の岩は全部 4 の帯");}
  // 閉じた扉: 部屋 1 の始点から右の通り道へは鍵なしで届かず、部屋 2 の始点から右へは盤なしで届かない
  for(int i:{1,2}){const Seabed&s=closed[size_t(i)];const int sc=int(s.start.x/TILE),sr=int(s.start.y/TILE);reach(s,sc,sr,seen);bool any=false;for(int r=0;r<ROWS;r++)if(!s.solid(COLS-1,r)&&seen[size_t(r*COLS+COLS-1)])any=true;CHECK(!any,"閉じた扉の向こう（右の端）へは届かない");
   int nd=0;for(auto&o:s.items)nd+=o.kind==ObjKind::Door;CHECK(nd==1,"部屋に扉が 1 つ");}
  {DunRun r2;r2.doors=1;const Seabed s=buildDunRoom(0,1,sea,r2);bool has=false;for(auto&o:s.items)has|=o.kind==ObjKind::Door;CHECK(!has,"開いた扉は作り直しても開いている");}
  {DunRun r3;r3.keyTaken=true;const Seabed s=buildDunRoom(0,1,sea,r3);bool has=false;for(auto&o:s.items)has|=o.kind==ObjKind::Key;CHECK(!has,"取った鍵は作り直しても復活しない");}
  {DunRun r4;r4.chests=1;const Seabed s=buildDunRoom(0,3,sea,r4);bool has=false;for(auto&o:s.items)has|=o.kind==ObjKind::Chest;CHECK(!has,"開けた宝箱は作り直しても復活しない");
   const Seabed t=buildDunRoom(0,3,sea,DunRun{},1);has=false;for(auto&o:t.items)has|=o.kind==ObjKind::Chest;CHECK(!has,"この海で取った宝箱（海の記録）は出ない");}
 }
 // 鍵の置き場は海ごとに違う（2 通り）
 {bool a=false,b=false;for(uint64_t k=1;k<60;k++){Seabed s=buildDunRoom(0,1,mix64(k),DunRun{});for(auto&o:s.items)if(o.kind==ObjKind::Key){if(o.c>20)a=true;else b=true;}}CHECK(a&&b,"鍵は 2 つの穴のどちらかに（海のシードで）");}
 // ② 入口: どの海にも 1 か所・区 2〜5（添字 1〜4）・出口から届く・入口の船体は帯 4・ほかの区は今まで通り
 for(uint64_t k=1;k<=200;k++){const uint64_t sea=mix64(k*7919);DunPlan pl[2];const int n=dunPlan(sea,pl);CHECK(n==1&&pl[0].id==DUN_D1&&pl[0].zone>=1&&pl[0].zone<=4&&pl[0].zone%3!=2,"入口は 1 か所・層 I〜II の灯標の無い区");
  int cnt=0;for(int z=0;z<ZONES;z++){Seabed sb=generateSeaZone(sea,z);int ent=0;for(auto&o:sb.items)ent+=o.kind==ObjKind::Entrance&&o.tag==1;cnt+=ent;
   std::vector<uint8_t> seen;const int rn=reachFill(sb,seen);CHECK(rn==sb.openCount(),"入口のある区も水はひとつながり");
   if(ent){CHECK(z==pl[0].zone,"入口は計画の区");for(auto&o:sb.items)if(o.kind==ObjKind::Entrance){CHECK(!sb.solid(int(o.c),int(o.r))&&seen[size_t(int(o.r))*COLS+size_t(int(o.c))],"入口の中は出口から届く");}
    int gate=0;for(auto&o:sb.items)if(o.kind==ObjKind::DunGate){gate++;int n4=0;for(int r=int(o.r);r<int(o.r+o.h);r++)for(int c=int(o.c);c<int(o.c+o.w);c++)if(sb.tiles[size_t(r)*COLS+c]!=0xFFFF){CHECK(sb.tiles[size_t(r)*COLS+c]/BANK_SLOT==4,"入口の船体は鉄板の帯");n4++;}CHECK(n4>=20,"船体の岩がある");}
    CHECK(gate==1,"入口の船体は 1 つ");}
   else{Seabed plain=generateZone(sea,z,zoneParams(sea,z));CHECK(plain.m==sb.m&&plain.items.size()==sb.items.size(),"入口の無い区は今まで通り");}}
  CHECK(cnt==1,"海に入口は 1 つ");}
 // ③ 入口へ入る・出口から出る。海の側（魚・灯標・帰還の目標・区）が元に戻る。中の通り道（隣の部屋）も歩ける
 {const uint64_t sea=mix64(5*7919);DunPlan pl[2];dunPlan(sea,pl);Game G=mk(sea);G.start();
  tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.3f);CHECK(G.sb.zone==pl[0].zone&&G.dun<0,"入口の区へ来た");
  Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};
  const size_t nf=G.fish.size(),ns=G.shards.size(),nsc=G.schools.size(),nbc=G.beacons.size();const Pt he=G.homeExit;const float seaNeed0=[&]{tele(G,ep.x,ep.y);run(G,.05f);return G.homeDist;}();
  CHECK(G.dun==0,"入口に触れると中へ入る");CHECK(G.sb.zone==0&&G.nz==NR&&G.sea12,"中は部屋 0・部屋の数は 4");CHECK(G.dunEnteredNow==1,"入ったことが残る");
  CHECK(!solidAt(G.d.x,G.d.y),"始点は水");CHECK(G.fish.size()>0&&G.fish.size()!=nf+1000,"中の魚が置かれる");
  CHECK(G.homeExit.x<4*TILE&&G.homeExit.y>10*TILE,"帰還の目標は出口の扉");
  run(G,.5f);CHECK(G.dun==0,"入った直後に出て行かない");
  // 帰還ライン: 部屋 0 の始点での道のりは、出口の扉までの道のり＋入口から海の出口までの道のり
  CHECK(G.homeDist>seaNeed0-1.f,"中の帰還ラインは入口から海の出口までの道のりを含む");
  // 出口へ
  tele(G,G.homeExit.x+30,G.homeExit.y);G.dunArm=true;run(G,.2f);
  CHECK(G.dun<0&&G.sb.zone==pl[0].zone,"出口の扉に触れると元の区へ");CHECK(std::fabs(G.d.x-ep.x)<48.f&&std::fabs(G.d.y-ep.y)<48.f,"入口の近くへ戻る");
  CHECK(G.fish.size()==nf&&G.shards.size()==ns&&G.schools.size()==nsc&&G.beacons.size()==nbc,"海の魚・かけら・灯標が元のまま");CHECK(G.homeExit.x==he.x&&G.homeExit.y==he.y&&G.nz==ZONES,"海の帰還の目標が元に戻る");
  run(G,1.f);CHECK(G.dun<0,"出た直後に入り直さない");
  tele(G,ep.x+200,ep.y);run(G,.1f);tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==0,"離れてから戻ればまた入れる");}
 // 部屋をまたぐ: 部屋 0 から 3 へ（扉は状態を直に設定）。区を出入りしても持つ物が増え続けない
 {const uint64_t sea=mix64(7*7919);DunPlan pl[2];dunPlan(sea,pl);Game G=mk(sea);G.start();tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);
  Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==0,"入った");
  float prev=0;
  for(int r=0;r<NR;r++){G.R().doors=3;G.R().keyTaken=true;const Seabed t=buildDunRoom(0,r,sea,G.R());tele(G,float(r)*WW+t.start.x,t.start.y);G.air=G.fx.airMax;run(G,.4f);
   CHECK(G.sb.zone==r&&G.dun==0,"部屋が切り替わる");CHECK(G.homeDist>=prev&&G.homeDist<1e5f,"出口までの道のりは奥の部屋ほど長く有限");prev=G.homeDist;
   CHECK(G.need>0&&G.need<1e5f,"帰還ラインが働く");auto path=findPath(G.d.x,G.d.y,G.homeExit.x,G.homeExit.y);CHECK(!path.empty(),"出口までの道が見つかる");
   CHECK(G.fish.size()<200&&G.shards.size()<200,"持つ物が増え続けない");}
 }
 // ④ 自動帰還: 奥の部屋で空気 0 → 推進器で出口の扉を抜け、海の出口まで帰る
 {const uint64_t sea=mix64(11*7919);DunPlan pl[2];dunPlan(sea,pl);RigLevels rg{};rg[R_AUTO]=3;Effects fx=effects(rg);Game G=mk(sea,0,&fx);G.start();
  tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==0,"入った");
  G.R().doors=3;G.R().keyTaken=true;const Seabed t=buildDunRoom(0,2,sea,G.R());tele(G,2*WW+t.start.x,t.start.y);run(G,.5f);CHECK(G.sb.zone==2,"機関室へ");
  G.air=.05f;bool surfaced=false;for(int i=0;i<60*140&&!surfaced;i++){G.update(1.f/60);G.events.clear();surfaced=G.state==State::Surface||G.state==State::Result;}
  CHECK(G.autoReturned&&surfaced,"自動帰還が出口の扉を抜けて海の水面まで帰る");CHECK(G.dun<0,"帰り着いたときは海の側");}
 // ⑤ 仕掛け: 鍵→扉・盤→扉・宝箱・記録・番人
 {const uint64_t sea=mix64(13*7919);DunPlan pl[2];dunPlan(sea,pl);Game G=mk(sea);G.start();tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);
  Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};tele(G,ep.x,ep.y);run(G,.1f);
  // 部屋 1: 鍵を取ると、扉へ近づいて開く
  tele(G,1*WW+G.sb.start.x,G.sb.start.y);run(G,.3f);CHECK(G.sb.zone==1,"コンテナ群へ");
  Pt kp{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Key)kp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};CHECK(kp.x>0,"鍵がある");
  Pt dp{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Door)dp={G.zoneX(G.sb)+o.c*TILE+24,o.r*TILE+TILE};CHECK(dp.x>0&&G.sb.solid(int((dp.x-G.zoneX(G.sb))/TILE),int(dp.y/TILE)),"扉は閉じている（岩）");
  tele(G,dp.x-60,dp.y);run(G,.3f);CHECK(!G.R().doors&&G.banner==6,"鍵が無いと扉は開かず、鍵が要る札が出る");
  tele(G,kp.x,kp.y);run(G,.1f);CHECK(G.R().hasKey&&G.R().keyTaken&&G.banner==0,"鍵を取る");{bool still=false;for(auto&o:G.sb.items)still|=o.kind==ObjKind::Key;CHECK(!still,"取った鍵は消える");}
  tele(G,dp.x-60,dp.y);run(G,.3f);CHECK((G.R().doors&1)&&!G.R().hasKey&&!G.sb.solid(int((dp.x-G.zoneX(G.sb))/TILE),int(dp.y/TILE)),"鍵で扉が開き、鍵は使い切る");
  CHECK(findPath(G.d.x,G.d.y,G.homeExit.x,G.homeExit.y).size()>0,"開いた後は出口への道が通る");
  // 部屋 2: 盤を押すと電源の扉が開く。番人に触れると空気が減る
  tele(G,2*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==2,"機関室へ");
  Pt sp{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Switch)sp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};Placed gd;for(auto&o:G.sb.items)if(o.kind==ObjKind::Guard){gd=o;break;}CHECK(gd.kind==ObjKind::Guard,"番人がいる");
  {const Pt g=guardPos(gd,G.time,G.zoneX(G.sb));const float a0=G.air;tele(G,g.x,g.y);G.hurtT=0;G.update(1.f/60);CHECK(G.air<a0-4.f&&G.hurtT>0,"番人に触れると空気が減る");G.update(1.f/60);CHECK(G.hurtT>1.f,"連続では減らない（間隔がある）");}
  tele(G,sp.x,sp.y);run(G,.1f);CHECK(G.R().power&&(G.R().doors&2),"盤で電源が入り、電源の扉が開く");
  // 部屋 3: 宝箱を開ける（1 回だけ）・記録
  tele(G,3*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==3,"艦橋へ");
  Pt cp{},np{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Chest)cp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};if(o.kind==ObjKind::Note)np={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}
  tele(G,np.x,np.y);run(G,.1f);CHECK(G.noteId==2&&G.noteT>0&&(G.R().notes&4),"記録の端末に近づくと読める");
  const int sc0=G.score;tele(G,cp.x,cp.y);run(G,.1f);CHECK((G.R().chests&1)&&(G.R().lootNow&1)&&G.score>sc0&&G.banner==4,"最奥の宝を取る");
  {bool still=false;for(auto&o:G.sb.items)still|=o.kind==ObjKind::Chest;CHECK(!still,"開けた宝箱は消える");}
  run(G,1.f);CHECK(G.R().lootNow==1,"報酬は 1 回だけ");
 }
 // ⑥ 報酬: 初踏破は看板の 3 つ（衣装・設計図の欠片・スーツの部品）＋素材、2 回目から素材とお金。脇の宝箱は素材。同じ海で 2 回は取れない
 {chaos::Campaign c;auto g=chaos::grantDungeon(c,0,1,0);CHECK(g.first&&g.costume==0&&g.blueprint==0&&g.suitPart==0&&(c.costumes&1)&&(c.blueprints&1)&&(c.suitParts&1)&&c.costumeWorn==0,"初踏破は看板の報酬が揃う");
  CHECK(c.dunCleared==1&&(c.dunLooted&1)&&c.mats[0]>=3&&c.mats[3]>=1,"踏破・取った宝箱・素材が残る");
  auto g2=chaos::grantDungeon(c,0,1,0);CHECK(!g2.first&&g2.chests==0&&g2.coins==0,"同じ海でもう一度は何も出ない");
  c.dunLooted=0;const uint64_t coins0=c.coins;const uint16_t alloy0=c.mats[0];auto g3=chaos::grantDungeon(c,0,1,0);CHECK(!g3.first&&g3.costume<0&&g3.coins==400&&c.coins==coins0+400&&c.mats[0]==alloy0+2,"次の海の 2 回目は素材とお金（衣装はもう出ない）");
  auto g4=chaos::grantDungeon(c,0,2,0);CHECK(g4.chests==2&&c.mats[1]>=1&&!g4.first,"脇の宝箱は素材");
  auto g5=chaos::grantDungeon(c,0,2,0);CHECK(g5.chests==0,"脇の宝箱も同じ海で 1 回");
  chaos::Campaign d;auto g6=chaos::grantDungeon(d,0,2,1|4);CHECK(!d.dunCleared&&d.costumes==0&&d.dunNotes==5,"脇だけでは踏破にならず、記録は残る");
  chaos::Game gm;gm.permanent.epoch=3;gm.permanent.dunEntered=1;gm.permanent.dunLooted=3;gm.permanent.dunCleared=1;gm.permanent.costumes=1;gm.permanent.costumeWorn=0;gm.permanent.day=7;gm.scene=chaos::Scene::Dive;gm.finish(false);
  CHECK(gm.permanent.dunEntered==0&&gm.permanent.dunLooted==0&&gm.permanent.dunCleared==1&&gm.permanent.costumes==1&&gm.permanent.costumeWorn==0,"海のリセットで入った・取った宝箱は消え、踏破・衣装は残る");}
 // ⑦ 保存 V20 と V19 からの移行
 {chaos::Campaign c;c.epoch=5;c.dunEntered=1;c.dunLooted=3;c.dunCleared=1;c.costumes=1;c.costumeWorn=0;c.blueprints=1;c.suitParts=1;c.dunNotes=7;c.coins=12345;
  auto r=chaos::encode(c,31);chaos::Campaign d;uint32_t n=0;CHECK(r.size()==555&&chaos::decode(r,d,n)&&n==31,"V22 を往復できる");
  CHECK(d.dunEntered==1&&d.dunLooted==3&&d.dunCleared==1&&d.costumes==1&&d.costumeWorn==0&&d.blueprints==1&&d.suitParts==1&&d.dunNotes==7&&d.coins==12345&&d.epoch==5,"ダンジョンの項目が戻る");
  auto bad=r;bad[420]^=1;CHECK(!chaos::decode(bad,d,n),"壊れた記録は断る");
  {chaos::Campaign x=c;x.dunCleared=0;auto q=chaos::encode(x,1);CHECK(!chaos::decode(q,d,n),"踏破していないのに衣装がある記録は断る");}
  {chaos::Campaign x=c;x.costumeWorn=3;auto q=chaos::encode(x,1);CHECK(!chaos::decode(q,d,n),"持っていない衣装を着ている記録は断る");}
  {chaos::Campaign x=c;x.dunCleared=0;x.costumes=0;x.blueprints=0;x.suitParts=0;x.costumeWorn=255;x.dunLooted=1;auto q=chaos::encode(x,1);CHECK(!chaos::decode(q,d,n),"最奥の宝を取ったのに踏破していない記録は断る");}
  // V19（419 バイト）→ V20: ダンジョンは未踏・衣装なしで読む
  chaos::Campaign old;old.epoch=9;old.coins=777;auto r19=chaos::encodeV19(old,40);chaos::Campaign e;uint32_t m=0;CHECK(r19.size()==419&&chaos::decode(r19,e,m)&&m==40&&e.epoch==9&&e.coins==777&&e.dunEntered==0&&e.dunCleared==0&&e.costumes==0&&e.costumeWorn==255,"V19 は未踏・衣装なしで読める");
  chaos::Campaign f;uint32_t o=0;CHECK(chaos::decodeStored(r19.data(),r19.size(),f,o)&&o==40&&f.coins==777,"V19 の裸の記録を保存の読み出しが読む");
  chaos::JournalV8 j8{};chaos::put(j8,0,chaos::JournalMagicV8,4);std::copy(r19.begin(),r19.end(),j8.begin()+4);chaos::put(j8,423,chaos::checksum(j8.data(),423),4);
  chaos::Campaign g;uint32_t q=0;CHECK(chaos::decodeStored(j8.data(),j8.size(),g,q)&&q==40&&g.epoch==9,"V8 の journal（427）を読める");
  auto j9=chaos::encodeJournal(c,77);CHECK(j9.size()==563&&chaos::decodeStored(j9.data(),j9.size(),g,q)&&q==77&&g.dunCleared==1&&g.dunNotes==7,"V9 の journal（444）を往復できる");
  j9[100]^=1;CHECK(!chaos::decodeStored(j9.data(),j9.size(),g,q),"壊れた journal は断る");}
 std::printf("dungeon tests passed\n");return 0;
}
