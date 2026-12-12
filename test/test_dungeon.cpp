// スペシャルダンジョン（枠組みと D1 遺棄船「白鳥丸」・D2 鳴き洞・D3 旧・海洋研究所。WORLD_PLAN 4・4b・4c・4d・4e・8 の P4・保存 V22）の試験。
// 目的: ①部屋がつながる（扉を開ければ全部の水・鍵・盤・宝・出口へ届く。閉じた扉の向こうへは届かない）②入口が海に出る（1 区・届く・他の区は変わらない）
//       ③入口と出口の往復（海の側の魚・灯標・帰還の目標が元に戻る）④中の帰還ラインと自動帰還 ⑤鍵・盤・扉・宝箱・番人 ⑥報酬が 1 回だけ ⑦保存 V20 と V19 からの移行
// 根拠: 世界の計画 4（共通の仕組み）・4b（構造物の群れ・看板の報酬）・4e（初踏破で必ず 1 回、2 回目から素材とお金）。
#include <cassert>
#define private public   // 結晶の撃ち当て・跳ね返りの数を直に見る
#include <cstdio>
#include "chaos/dive3.hpp"
#include "chaos/game.hpp"
#include "chaos/save.hpp"
#include "chaos/save_journal.hpp"
using namespace dive3;
#define CHECK(c,msg) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);return 1;}}while(0)
static Game mk(uint64_t sea,uint8_t looted=0,const Effects*fx=nullptr,Wx wx=Wx::Clear){SeaSpec sp;sp.seed=sea;sp.home=0;sp.lit=0;sp.looted=looted;return Game(7,8,nullptr,1,1,1,nullptr,wx,fx,&sp);}
// ダンジョンへ入る条件を満たした装備: D4 はライト 2 段・D7 は推進 2 段・D8 は防衛の盾と姿勢制御（＋嵐の日）
static Effects fxFor(int dn,int autoLv=0){RigLevels rg{};rg[R_AUTO]=uint8_t(autoLv);if(dn==DUN_D4)rg[R_LIGHT]=2;if(dn==DUN_D7)rg[R_FIN]=2;Effects f=effects(rg);if(dn==DUN_D8){f.shield=true;f.posture=true;}return f;}
static Game mkFor(uint64_t sea,int dn,int autoLv=0){const Effects f=fxFor(dn,autoLv);return mk(sea,0,&f,dn==DUN_D8?Wx::Storm:Wx::Clear);}
static void run(Game&G,float sec){for(float t=0;t<sec;t+=1.f/60){G.update(1.f/60);G.events.clear();}}
static void tele(Game&G,float x,float y){G.d.x=x;G.d.y=y;G.d.path.clear();G.d.hasTgt=false;G.d.vx=G.d.vy=G.d.bx=G.d.by=0;}
static int reach(const Seabed&s,int c0,int r0,std::vector<uint8_t>&seen){
 seen.assign(COLS*ROWS,0);std::vector<int> q{r0*COLS+c0};seen[size_t(r0*COLS+c0)]=1;
 for(size_t h=0;h<q.size();h++){int c=q[h]%COLS,r=q[h]/COLS;static const int DC[4]={1,-1,0,0},DR[4]={0,0,1,-1};
  for(int k=0;k<4;k++){int nc=c+DC[k],nr=r+DR[k];if(s.solid(nc,nr)||seen[size_t(nr*COLS+nc)])continue;seen[size_t(nr*COLS+nc)]=1;q.push_back(nr*COLS+nc);}}
 return int(q.size());
}
int main(){
 // ① 部屋: 4 つ・端の通り道が両側で揃う・扉を開ければ（鍵も盤も取った状態）全部の水へ届く・閉じた扉の向こうへは届かない・物は水の中
 for(int dn=0;dn<DUN_COUNT;dn++){const int NR=dunInfo(dn).rooms;
 for(uint64_t k=1;k<=40;k++){const uint64_t sea=mix64(k*104729);
  DunRun open;open.doors=dunDoorMask(dn);open.keyTaken=true;DunRun shut;
  std::vector<Seabed> rooms,closed;for(int i=0;i<NR;i++){rooms.push_back(buildDunRoom(dn,i,sea,open));closed.push_back(buildDunRoom(dn,i,sea,shut));}
  for(int i=0;i+1<NR;i++){int rows=0;for(int r=0;r<ROWS;r++){const bool a=!rooms[size_t(i)].solid(COLS-1,r),b=!rooms[size_t(i+1)].solid(0,r);CHECK(a==b,"部屋の端の通り道が両側で揃う");rows+=a;}CHECK(rows==2,"通り道は 2 行");}
  std::vector<uint8_t> seen;
  for(int i=0;i<NR;i++){const Seabed&s=rooms[size_t(i)];const int sc=int(s.start.x/TILE),sr=int(s.start.y/TILE);CHECK(!s.solid(sc,sr),"始点は水");
   const int n=reach(s,sc,sr,seen);CHECK(n==s.openCount(),"扉を開ければ部屋の水は 1 つながり");
   int lc=-1;for(int r=0;r<ROWS;r++)if(!s.solid(0,r)){lc=r;break;}if(i>0)CHECK(lc>=0&&seen[size_t(lc*COLS)],"左の通り道から始点へ届く");
   for(auto&o:s.items){const int c=int(o.c),r=int(o.r);
    if(o.kind==ObjKind::Key||o.kind==ObjKind::Switch||o.kind==ObjKind::Chest||o.kind==ObjKind::Note||o.kind==ObjKind::DunExit||o.kind==ObjKind::Shard||o.kind==ObjKind::Guard||o.kind==ObjKind::School){CHECK(!s.solid(c,r)&&seen[size_t(r*COLS+c)],"置き物は水の中で始点から届く");}
    if(o.kind==ObjKind::Beacon){CHECK(s.solid(c,int(o.r-.5f)+1)&&!s.solid(c,int(o.r-.5f)),"空気だまりは床の上");}}
   int nb=0;for(auto&o:s.items)nb+=o.kind==ObjKind::Beacon;CHECK(nb==2,"空気だまりは部屋ごとに 2 つ");CHECK(s.layer==4+dn,"部屋はダンジョンの壁の帯（4+番号）で描く");
   for(size_t t=0;t<s.tiles.size();t++)if(s.tiles[t]!=0xFFFF)CHECK(s.tiles[t]/BANK_SLOT==size_t(4+dn)&&s.tiles[t]<BANK_TILES,"部屋の岩は全部そのダンジョンの帯");}
  // 閉じた扉: 扉のある部屋では、始点から届かない水がある（D1 は 1・2 の右の通り道へ届かない）。扉は 1 部屋に 1 つ
  {static const int DR[DUN_COUNT][3]={{1,2,-1},{1,3,-1},{1,2,-1},{1,-1,-1},{0,-1,-1},{0,1,2},{2,-1,-1},{1,-1,-1}};
   for(int i:DR[dn]){if(i<0)continue;const Seabed&s=closed[size_t(i)];const int sc=int(s.start.x/TILE),sr=int(s.start.y/TILE);const int n=reach(s,sc,sr,seen);CHECK(n<s.openCount(),"閉じた扉の向こうの水へは届かない");
    if(dn==0){bool any=false;for(int r=0;r<ROWS;r++)if(!s.solid(COLS-1,r)&&seen[size_t(r*COLS+COLS-1)])any=true;CHECK(!any,"閉じた扉の向こう（右の端）へは届かない");}
    int nd=0;for(auto&o:s.items)nd+=o.kind==ObjKind::Door;CHECK(nd==1,"部屋に扉が 1 つ");
    int tag=-1;for(auto&o:s.items)if(o.kind==ObjKind::Door)tag=o.tag;DunRun r2;r2.doors=uint8_t(1u<<tag);const Seabed t=buildDunRoom(dn,i,sea,r2);bool has=false;for(auto&o:t.items)has|=o.kind==ObjKind::Door;CHECK(!has,"開いた扉は作り直しても開いている");}}
  {DunRun r3;r3.keyTaken=true;for(int i=0;i<NR;i++){const Seabed s=buildDunRoom(dn,i,sea,r3);bool has=false;for(auto&o:s.items)has|=o.kind==ObjKind::Key;CHECK(!has,"取った鍵は作り直しても復活しない");}}
  {DunRun r4;r4.chests=1;const Seabed s=buildDunRoom(dn,3,sea,r4);bool has=false;for(auto&o:s.items)has|=o.kind==ObjKind::Chest;CHECK(!has,"開けた宝箱は作り直しても復活しない");
   const Seabed t=buildDunRoom(dn,3,sea,DunRun{},1);has=false;for(auto&o:t.items)has|=o.kind==ObjKind::Chest;CHECK(!has,"この海で取った宝箱（海の記録）は出ない");}
 }
 }
 // 鍵の置き場は海ごとに違う（2 通り）
 for(int dn:{0,2}){bool a=false,b=false;for(uint64_t k=1;k<60;k++){Seabed s=buildDunRoom(dn,1,mix64(k),DunRun{});for(auto&o:s.items)if(o.kind==ObjKind::Key){if(o.c>20)a=true;else b=true;}}CHECK(a&&b,"鍵・カードキーは 2 つの置き場のどちらかに（海のシードで）");}
 // ② 入口: どの海にも 1〜2 か所（D1・D2・D3 から。海のシードと区の生態系で決まる）・区 1〜4・出口から届く・入口の建物はそのダンジョンの帯・ほかの区は今まで通り
 {int first[DUN_COUNT]={},seen2[DUN_COUNT]={},two=0;int firstSeen[DUN_COUNT];for(int q=0;q<DUN_COUNT;q++)firstSeen[q]=-1;int core=0;
 auto zok=[&](int id,int z){static const int8_t okz[DUN_COUNT][4]={{1,3,4,-1},{1,3,4,-1},{3,4,-1,-1},{6,7,9,10},{3,4,6,7},{6,7,-1,-1},{4,7,9,10},{9,10,11,-1}};for(int k=0;k<4;k++)if(okz[id][k]==z)return true;return false;};   // 入口が出る区（灯標の無い区）。D4 は深場〜星船の域・D5 は中層〜深場
 for(uint64_t k=1;k<=200;k++){const uint64_t sea=mix64(k*7919);DunPlan pl[3];const int n0=dunAll(sea,pl);const int n=n0-1;CHECK(n>=1&&n<=2&&pl[0].id>=0&&pl[0].id<DUN_ROT&&zok(pl[0].id,pl[0].zone)&&pl[0].zone%3!=2,"入口は 1〜2 か所・そのダンジョンの出る区（灯標の無い区）");
  first[pl[0].id]++;seen2[pl[0].id]++;if(firstSeen[pl[0].id]<0)firstSeen[pl[0].id]=int(k);two+=n==2;if(n==2){seen2[pl[1].id]++;CHECK(pl[1].id!=pl[0].id&&pl[1].zone!=pl[0].zone&&zok(pl[1].id,pl[1].zone)&&pl[1].zone%3!=2,"2 つ目は別のダンジョン・別の区");}
  for(int i=0;i<n;i++){if(pl[i].id==DUN_D3)CHECK(pl[i].zone>=3,"旧・海洋研究所は深い層（区 3〜4）");if(pl[i].id==DUN_D4)CHECK(pl[i].zone>=6,"星船の格納庫は深場〜星船の域（区 6 以降）");if(pl[i].id==DUN_D5)CHECK(pl[i].zone>=3&&pl[i].zone<=7,"冬眠区画は中層〜深場");if(pl[i].id==DUN_D6)CHECK(pl[i].zone==6||pl[i].zone==7,"結晶の書庫は層 III");if(pl[i].id==DUN_D7)CHECK(pl[i].zone>=4,"落ちた軌道塔は層 II 以降");}
  CHECK(pl[n].id==DUN_D8&&pl[n].zone>=9&&pl[n].zone<=11&&pl[n].zone!=pl[0].zone&&(n==1||pl[n].zone!=pl[1].zone)&&pl[n].zone==dunCoreZone(sea),"核への回廊の入口は層 IV・ほかの入口と別の区");core+=pl[n].zone>=9;
  int cnt=0;for(int z=0;z<ZONES;z++){Seabed sb=generateSeaZone(sea,z);int ent=0;for(auto&o:sb.items)ent+=o.kind==ObjKind::Entrance;cnt+=ent;
   std::vector<uint8_t> seen;const int rn=reachFill(sb,seen);CHECK(rn==sb.openCount(),"入口のある区も水はひとつながり");
   if(ent){CHECK(ent==1,"1 つの区に入口は 1 つ");for(auto&o:sb.items)if(o.kind==ObjKind::Entrance){const int id=o.tag-1;bool ok=false;for(int i=0;i<n0;i++)ok|=pl[i].id==id&&pl[i].zone==z;CHECK(ok,"入口は計画のダンジョン・区");CHECK(!sb.solid(int(o.c),int(o.r))&&seen[size_t(int(o.r))*COLS+size_t(int(o.c))],"入口の中は出口から届く");
     int gate=0;for(auto&g:sb.items)if(g.kind==ObjKind::DunGate){gate++;int n4=0;for(int r=int(g.r);r<int(g.r+g.h);r++)for(int c=int(g.c);c<int(g.c+g.w);c++)if(sb.tiles[size_t(r)*COLS+c]!=0xFFFF){CHECK(sb.tiles[size_t(r)*COLS+c]/BANK_SLOT==size_t(4+id),"入口の建物はそのダンジョンの壁の帯");n4++;}CHECK(n4>=20,"建物の岩がある");}
     CHECK(gate==1,"入口の建物は 1 つ");}}
   else{Seabed plain=generateZone(sea,z,zoneParams(sea,z));CHECK(plain.m==sb.m&&plain.items.size()==sb.items.size(),"入口の無い区は今まで通り");}}
  CHECK(cnt==n0,"海の入口の数は計画どおり（D8 を含む）");}
 for(int q=0;q<DUN_ROT;q++)CHECK(first[q]>=20&&seen2[q]>=30,"200 の海で、最初の入口は 7 つのダンジョンそれぞれ 20 回以上（2 つ目も含めると 30 回以上）");CHECK(core==200,"核への回廊の入口はどの海にもある");
 {int mx=0;for(int q=0;q<DUN_ROT;q++)mx=std::max(mx,firstSeen[q]);CHECK(mx>0&&mx<=40,"40 の海のうちに 7 つとも最初の入口で出会える（試験の海のシードの並び）");std::printf("最初の入口が出る最も遅い海（7 つとも出会うまで・試験の並び）: %d 番目\n",mx);}
 // 順に回る: 海の番号（epoch の下位 8 ビット）が 7 つ続けば、7 つ全部が 1 回ずつ最初の入口になる（12 の海のうちに必ず出会える）
 for(uint64_t base:{0ull,40ull,250ull,1000ull}){int seen=0;int worst=0;for(uint64_t e=base;e<base+12;e++){chaos::Campaign cc;cc.seed=0x1234567ULL;cc.epoch=uint32_t(e);DunPlan pl[2];dunPlan(chaos::seaSeedOf(cc),pl);seen|=1<<pl[0].id;if(seen==127&&!worst)worst=int(e-base)+1;}CHECK(seen==127,"連続した海の 12 のうちに D1〜D7 の全部が最初の入口で出る");CHECK(worst<=7||base==250ull,"7 つ続けば 7 つ全部（番号の折り返しをまたぐ所を除く）");}
 CHECK(two>=40&&two<=140,"2 つ目の入口は 2 割〜7 割の海");
 std::printf("入口の内訳（最初の入口）D1 %d・D2 %d・D3 %d・D4 %d・D5 %d・D6 %d・D7 %d／（2 つ目も含む）%d・%d・%d・%d・%d・%d・%d／2 つ入口の海 %d／200／D8 は全部の海（区 9:%d）\n",first[0],first[1],first[2],first[3],first[4],first[5],first[6],seen2[0],seen2[1],seen2[2],seen2[3],seen2[4],seen2[5],seen2[6],two,core);}
 for(int dn=0;dn<DUN_COUNT;dn++){const int NR=dunInfo(dn).rooms;
 // ③ 入口へ入る・出口から出る。海の側（魚・灯標・帰還の目標・区）が元に戻る。中の通り道（隣の部屋）も歩ける
 {const uint64_t sea=dn==DUN_D8?mix64(5*7919):dunFindSea(mix64(5*7919),dn);DunPlan pl[2];dunPlan(sea,pl);if(dn==DUN_D8)pl[0]={DUN_D8,dunCoreZone(sea)};Game G=mkFor(sea,dn);G.start();
  tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.3f);CHECK(G.sb.zone==pl[0].zone&&G.dun<0,"入口の区へ来た");
  Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==dn+1)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};
  const size_t nf=G.fish.size(),ns=G.shards.size(),nsc=G.schools.size(),nbc=G.beacons.size();const Pt he=G.homeExit;const float seaNeed0=[&]{tele(G,ep.x,ep.y);run(G,.05f);return G.homeDist;}();
  CHECK(G.dun==dn,"入口に触れると中へ入る");CHECK(G.sb.zone==0&&G.nz==NR&&G.sea12,"中は部屋 0・部屋の数は 4");CHECK(G.dunEnteredNow==(1u<<dn),"入ったことが残る");
  CHECK(!solidAt(G.d.x,G.d.y),"始点は水");CHECK(G.fish.size()>0&&G.fish.size()!=nf+1000,"中の魚が置かれる");
  CHECK(G.homeExit.x<4*TILE&&G.homeExit.y>10*TILE,"帰還の目標は出口の扉");
  run(G,.5f);CHECK(G.dun==dn,"入った直後に出て行かない");
  // 帰還ライン: 部屋 0 の始点での道のりは、出口の扉までの道のり＋入口から海の出口までの道のり
  CHECK(G.homeDist>seaNeed0-1.f,"中の帰還ラインは入口から海の出口までの道のりを含む");
  // 出口へ
  tele(G,G.homeExit.x+30,G.homeExit.y);G.dunArm=true;run(G,.2f);
  CHECK(G.dun<0&&G.sb.zone==pl[0].zone,"出口の扉に触れると元の区へ");CHECK(std::fabs(G.d.x-ep.x)<48.f&&std::fabs(G.d.y-ep.y)<48.f,"入口の近くへ戻る");
  CHECK(G.fish.size()==nf&&G.shards.size()==ns&&G.schools.size()==nsc&&G.beacons.size()==nbc,"海の魚・かけら・灯標が元のまま");CHECK(G.homeExit.x==he.x&&G.homeExit.y==he.y&&G.nz==ZONES,"海の帰還の目標が元に戻る");
  run(G,1.f);CHECK(G.dun<0,"出た直後に入り直さない");
  tele(G,ep.x+200,ep.y);run(G,.1f);tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==dn,"離れてから戻ればまた入れる");}
 // 部屋をまたぐ: 部屋 0 から 3 へ（扉は状態を直に設定）。区を出入りしても持つ物が増え続けない
 {const uint64_t sea=dn==DUN_D8?mix64(7*7919):dunFindSea(mix64(7*7919),dn);DunPlan pl[2];dunPlan(sea,pl);if(dn==DUN_D8)pl[0]={DUN_D8,dunCoreZone(sea)};Game G=mkFor(sea,dn);G.start();tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);
  Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==dn+1)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};G.runs[size_t(dn)].doors=dunDoorMask(dn);G.runs[size_t(dn)].keyTaken=true;tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==dn,"入った");   // 入る前に扉を開けておく（部屋 0 に扉がある D5 でも、開いた状態で部屋を作らせる）
  float prev=0;
  for(int r=0;r<NR;r++){G.R().doors=dunDoorMask(dn);G.R().keyTaken=true;if(r<NR-1){const Seabed tl=buildDunRoom(dn,NR-1,sea,G.R());tele(G,float(NR-1)*WW+tl.start.x,tl.start.y);run(G,.3f);}   // いったん一番奥へ（古い扉の部屋を手放してから、開けた状態で作り直させる）
   const Seabed t=buildDunRoom(dn,r,sea,G.R());tele(G,float(r)*WW+t.start.x,t.start.y);G.air=G.fx.airMax;run(G,.4f);
   CHECK(G.sb.zone==r&&G.dun==dn,"部屋が切り替わる");if(!(G.homeDist>=prev&&G.homeDist<1e5f))std::printf("dn=%d r=%d homeDist=%.1f prev=%.1f\n",dn,r,G.homeDist,prev);CHECK(G.homeDist>=prev&&G.homeDist<1e5f,"出口までの道のりは奥の部屋ほど長く有限");prev=G.homeDist;
   CHECK(G.need>0&&G.need<1e5f,"帰還ラインが働く");auto path=findPath(G.d.x,G.d.y,G.homeExit.x,G.homeExit.y);CHECK(!path.empty(),"出口までの道が見つかる");
   CHECK(G.fish.size()<200&&G.shards.size()<200,"持つ物が増え続けない");}
 }
 // ④ 自動帰還: 奥の部屋で空気 0 → 推進器で出口の扉を抜け、海の出口まで帰る
 {const uint64_t sea=dn==DUN_D8?mix64(11*7919):dunFindSea(mix64(11*7919),dn);DunPlan pl[2];dunPlan(sea,pl);if(dn==DUN_D8)pl[0]={DUN_D8,dunCoreZone(sea)};Game G=mkFor(sea,dn,3);G.start();
  tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==dn+1)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==dn,"入った");
  G.R().doors=dunDoorMask(dn);G.R().keyTaken=true;const Seabed t=buildDunRoom(dn,2,sea,G.R());tele(G,2*WW+t.start.x,t.start.y);run(G,.5f);CHECK(G.sb.zone==2,"機関室へ");
  G.air=.05f;bool surfaced=false;for(int i=0;i<60*400&&!surfaced;i++){G.update(1.f/60);G.events.clear();surfaced=G.state==State::Surface||G.state==State::Result;}
  if(!(G.autoReturned&&surfaced))std::printf("dn=%d zone=%d dun=%d state=%d air=%.1f x=%.0f y=%.0f\n",dn,G.sb.zone,G.dun,int(G.state),G.air,G.d.x,G.d.y);CHECK(G.autoReturned&&surfaced,"自動帰還が出口の扉を抜けて海の水面まで帰る");if(G.dun>=0)std::printf("dn=%d dun=%d zone=%d state=%d x=%.0f y=%.0f\n",dn,G.dun,G.sb.zone,int(G.state),G.d.x,G.d.y);CHECK(G.dun<0,"帰り着いたときは海の側");}
 }
 // ⑤ 仕掛け: 鍵→扉・盤→扉・宝箱・記録・番人
 {const uint64_t sea=dunFindSea(mix64(13*7919),0);DunPlan pl[2];dunPlan(sea,pl);Game G=mk(sea);G.start();tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);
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
 // ⑤b D2 鳴き洞: 反響の壁（泡を当てると開く）・巻き上げ機→崩れた坑木・洞の主・最奥の宝・記録
 {const uint64_t sea=dunFindSea(mix64(17*7919),DUN_D2);DunPlan pl[2];dunPlan(sea,pl);Game G=mk(sea);G.start();tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);
  Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==2)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==1,"洞へ入った");
  tele(G,1*WW+G.sb.start.x,G.sb.start.y);run(G,.3f);CHECK(G.sb.zone==1,"鍾乳洞の広間へ");
  Pt dp{};Placed dr;for(auto&o:G.sb.items)if(o.kind==ObjKind::Door){dr=o;dp={G.zoneX(G.sb)+o.c*TILE+24,(o.r+o.h*.5f)*TILE};}CHECK(dr.tag==2&&G.sb.solid(int(dr.c),int(dr.r)),"反響の壁は閉じている（岩）");
  tele(G,dp.x-90,dp.y+40);run(G,.2f);CHECK(!(G.R().doors&4)&&G.banner==9,"近づくだけでは開かず、泡を当てる札が出る");
  {Shot sh{};sh.x=dp.x-200;sh.y=dp.y;sh.vx=sh.vy=0;sh.level=1;sh.life=5;G.shotsLive.push_back(sh);run(G,.05f);CHECK(!(G.R().doors&4),"遠くの泡では開かない");}
  {Shot sh{};sh.x=dp.x-24-4;sh.y=dp.y;sh.vx=sh.vy=0;sh.level=1;sh.life=5;G.shotsLive.push_back(sh);run(G,.05f);CHECK((G.R().doors&4)&&G.banner==8&&!G.sb.solid(int(dr.c),int(dr.r)),"壁へ泡を当てると開き、札が出る");}
  {const Seabed t=buildDunRoom(DUN_D2,1,sea,G.R());bool has=false;for(auto&o:t.items)has|=o.kind==ObjKind::Door;CHECK(!has,"開いた反響の壁は作り直しても開いている");}
  // 部屋 2: 洞の主（大ナマズ）に触れると空気が減る
  tele(G,2*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==2,"地底湖へ");
  {Placed gd;for(auto&o:G.sb.items)if(o.kind==ObjKind::Guard)gd=o;CHECK(gd.kind==ObjKind::Guard&&gd.tag==3,"洞の主がいる");const Pt g=guardPos(gd,G.time,G.zoneX(G.sb));const float a0=G.air;tele(G,g.x,g.y);G.hurtT=0;G.update(1.f/60);CHECK(G.air<a0-4.f&&G.hurtT>0,"洞の主に触れると空気が減る");}
  // 部屋 3: 巻き上げ機で崩れた坑木が上がる・宝箱・記録
  tele(G,3*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==3,"坑道へ");
  Placed wd;Pt sp{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Door)wd=o;if(o.kind==ObjKind::Switch)sp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}CHECK(wd.kind==ObjKind::Door&&wd.tag==1&&G.sb.solid(int(wd.c),int(wd.r)),"崩れた坑木は閉じている");
  {int tr=0,gu=0;for(auto&o:G.sb.items)if(o.kind==ObjKind::Guard){gu++;tr|=1<<o.tag;}CHECK(gu==2&&(tr&6)==6,"番人は揺れる岩とトロッコ");}
  tele(G,sp.x,sp.y);run(G,.1f);CHECK(G.R().power&&(G.R().doors&2)&&!G.sb.solid(int(wd.c),int(wd.r)),"巻き上げ機で坑木が上がる");
  Pt cp{},np{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Chest)cp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};if(o.kind==ObjKind::Note)np={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}
  CHECK(findPath(G.d.x,G.d.y,cp.x,cp.y).size()>0,"開いた後は最奥の宝へ道が通る");
  tele(G,np.x,np.y);run(G,.1f);CHECK(G.noteId==1*3+2&&(G.R().notes&4),"採掘者の記録（坑夫頭）が読める");
  const int sc0=G.score;tele(G,cp.x,cp.y);run(G,.1f);CHECK((G.R().chests&1)&&(G.R().lootNow&1)&&G.score>sc0&&G.banner==4,"最奥の宝を取る");run(G,1.f);CHECK(G.R().lootNow==1,"報酬は 1 回だけ");}
 // ⑤c D3 旧・海洋研究所: カードキー→扉・発電機→自動扉・実験体・最奥の保管庫・記録
 {const uint64_t sea=dunFindSea(mix64(19*7919),DUN_D3);DunPlan pl[2];dunPlan(sea,pl);Game G=mk(sea);G.start();tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);
  Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==3)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==2,"研究所へ入った");
  tele(G,1*WW+G.sb.start.x,G.sb.start.y);run(G,.3f);CHECK(G.sb.zone==1,"実験棟へ");
  Pt kp{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Key)kp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};CHECK(kp.x>0,"カードキーがある");
  Pt dp{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Door)dp={G.zoneX(G.sb)+o.c*TILE+24,o.r*TILE+TILE};CHECK(dp.x>0&&G.sb.solid(int((dp.x-G.zoneX(G.sb))/TILE),int(dp.y/TILE)),"カードの扉は閉じている");
  tele(G,dp.x-60,dp.y);run(G,.3f);CHECK(!G.R().doors&&G.banner==6,"カードが無いと開かず、札が出る");
  {int tr=0;for(auto&o:G.sb.items)if(o.kind==ObjKind::Guard)tr|=1<<o.tag;CHECK((tr&0x30)==0x30,"番人は実験体（大・小）");}
  tele(G,kp.x,kp.y);run(G,.1f);CHECK(G.R().hasKey&&G.R().keyTaken,"カードキーを取る");
  tele(G,dp.x-60,dp.y);run(G,.3f);CHECK((G.R().doors&1)&&!G.R().hasKey,"カードで扉が開き、カードは使い切る");
  tele(G,2*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==2,"連絡管へ");
  Placed ad;Pt sp{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Door)ad=o;if(o.kind==ObjKind::Switch)sp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}CHECK(ad.kind==ObjKind::Door&&ad.tag==1&&G.sb.solid(int(ad.c),int(ad.r)),"自動扉は閉じている");
  G.bannerCool=0;tele(G,float(2*WW)+ad.c*TILE+24-60,(ad.r+1)*TILE);run(G,.3f);CHECK(G.banner==7&&!(G.R().doors&2),"電源が無いと開かず、札が出る");
  tele(G,sp.x,sp.y);run(G,.1f);CHECK(G.R().power&&(G.R().doors&2)&&!G.sb.solid(int(ad.c),int(ad.r)),"発電機で自動扉が開く");
  tele(G,3*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==3,"連絡橋へ");
  Pt cp{},np{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Chest)cp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};if(o.kind==ObjKind::Note)np={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}
  tele(G,np.x,np.y);run(G,.1f);CHECK(G.noteId==2*3+2&&(G.R().notes&4),"研究員の最後の声が読める");
  tele(G,cp.x,cp.y);run(G,.1f);CHECK((G.R().chests&1)&&(G.R().lootNow&1)&&G.banner==4,"最奥の保管庫を開ける");run(G,1.f);CHECK(G.R().lootNow==1,"報酬は 1 回だけ");}
 // ⑤d D4 星船の格納庫: 整備の機械・星船の扉（電力の盤）・重力の切れた区画・昇降機・防衛の砲台・最奥の宝・記録
 {const uint64_t sea=dunFindSea(mix64(23*7919),DUN_D4);DunPlan pl[2];dunPlan(sea,pl);Game G=mkFor(sea,DUN_D4);G.start();tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);
  Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==4)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==DUN_D4,"格納庫へ入った");
  // 部屋 0: 整備の機械（番人 tag 6）に触れると空気が減る
  {Placed gd;for(auto&o:G.sb.items)if(o.kind==ObjKind::Guard)gd=o;CHECK(gd.kind==ObjKind::Guard&&gd.tag==6,"整備の機械がいる");const Pt g=guardPos(gd,G.time,G.zoneX(G.sb));const float a0=G.air;tele(G,g.x,g.y);G.hurtT=0;G.update(1.f/60);CHECK(G.air<a0-4.f&&G.hurtT>0,"整備の機械に触れると空気が減る");}
  // 部屋 1: 星船の扉は閉じている・電力の盤を入れると開く・重力の切れた区画の流れは時間で向きが回る
  tele(G,1*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==1,"管制塔へ");
  Placed dr;Pt sp{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Door)dr=o;if(o.kind==ObjKind::Switch)sp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}CHECK(dr.kind==ObjKind::Door&&dr.tag==1&&G.sb.solid(int(dr.c),int(dr.r)),"星船の扉は閉じている");
  {const Current*zg=nullptr;for(auto&C:G.sb.currents)if(C.mode==2)zg=&C;CHECK(zg!=nullptr,"重力の切れた区画の流れがある");if(zg){float ax,ay,bx,by;curNow(*zg,0.f,ax,ay);curNow(*zg,zg->per*.25f,bx,by);CHECK(std::fabs(ax-bx)>5.f||std::fabs(ay-by)>5.f,"流れの向きが時間で回る");}}
  G.bannerCool=0;tele(G,float(1*WW)+dr.c*TILE+24-60,(dr.r+1)*TILE);run(G,.3f);CHECK(G.banner==7&&!(G.R().doors&2),"電力が無いと扉は開かず、札が出る");
  tele(G,sp.x,sp.y);run(G,.1f);CHECK(G.R().power&&(G.R().doors&2)&&!G.sb.solid(int(dr.c),int(dr.r)),"電力の盤で星船の扉が開く");
  // 部屋 2: 昇降機の流れは周期で上下が入れ替わる・砲台の見張りの光に当たると押し返されて空気が 1 減る
  tele(G,2*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==2,"発着台へ");
  {int lifts=0;float vmin=1e9f,vmax=-1e9f;for(auto&C:G.sb.currents)if(C.mode==1){lifts++;for(float t=0;t<C.per;t+=C.per/16){float vx,vy;curNow(C,t,vx,vy);vmin=std::min(vmin,vy);vmax=std::max(vmax,vy);}}CHECK(lifts==2&&vmin<-40.f&&vmax>40.f,"昇降機の流れは周期で上下に入れ替わる");}
  {Placed tu;for(auto&o:G.sb.items)if(o.kind==ObjKind::Turret)tu=o;CHECK(tu.kind==ObjKind::Turret,"防衛の砲台がある");
   const float tx=G.zoneX(G.sb)+tu.c*TILE,ty=tu.r*TILE,aim=turretAim(tu,G.time);const float L=tu.w*TILE*.45f;
   const float a0=G.air;G.turT=0;tele(G,tx+std::cos(aim)*L,ty+std::sin(aim)*L);G.update(1.f/60);
   CHECK(G.air<a0-.5f&&G.turT>0,"砲台の光に当たると押し返されて空気が減る");
   CHECK(turretHalf(L)<.3f&&turretHalf(L)>.1f,"見張りの光は細い（半角 0.1〜0.3 rad）");}
  // 部屋 3: 最奥の宝・記録
  tele(G,3*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==3,"小型艇の残骸へ");
  Pt cp{},np{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Chest)cp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};if(o.kind==ObjKind::Note)np={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}
  tele(G,np.x,np.y);run(G,.1f);CHECK(G.noteId==3*3+2&&(G.R().notes&4),"操縦士の遺言が読める");
  tele(G,cp.x,cp.y);run(G,.1f);CHECK((G.R().chests&1)&&(G.R().lootNow&1)&&G.banner==4,"最奥の宝を取る");run(G,1.f);CHECK(G.R().lootNow==1,"報酬は 1 回だけ");}
 // ⑤e D5 冬眠区画: 暖房の弁→凍った扉・冷凍機の停止（水流が向かい風から追い風へ・作り直しても止まったまま）・最奥の宝・記録
 {const uint64_t sea=dunFindSea(mix64(29*7919),DUN_D5);DunPlan pl[2];dunPlan(sea,pl);Game G=mk(sea);G.start();tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);
  Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==5)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==DUN_D5,"冬眠区画へ入った");
  // 部屋 0: 凍った扉は閉じている・暖房の弁で溶ける・生き物（番人 tag 7）・脇の宝箱
  Placed dr;Pt sp{};Pt side{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Door)dr=o;if(o.kind==ObjKind::Switch)sp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};if(o.kind==ObjKind::Chest)side={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}
  CHECK(dr.kind==ObjKind::Door&&dr.tag==1&&G.sb.solid(int(dr.c),int(dr.r)),"凍った扉は閉じている");
  {int tr=0;for(auto&o:G.sb.items)if(o.kind==ObjKind::Guard)tr|=1<<o.tag;CHECK(tr&0x80,"目覚めかけの生き物がいる");}
  G.bannerCool=0;tele(G,float(dr.c)*TILE+24-60,(dr.r+1)*TILE);run(G,.3f);CHECK(G.banner==7&&!(G.R().doors&2),"弁を開ける前は扉が凍っていて、札が出る");
  tele(G,sp.x,sp.y);run(G,.1f);CHECK(G.R().power&&(G.R().doors&2)&&!G.sb.solid(int(dr.c),int(dr.r)),"暖房の弁で凍った扉が溶ける");
  tele(G,side.x,side.y);run(G,.1f);CHECK((G.R().chests&2)&&(G.R().lootNow&2)&&G.banner==5,"脇の宝箱を取る");
  // 部屋 1: 冷凍機が動いている間は向かい風（西向き）・停止盤で追い風へ・部屋を作り直しても止まったまま
  tele(G,1*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==1,"冷凍機の部屋へ");
  auto frz=[&](const Seabed&z){for(auto&C:z.currents)if(C.mode==0&&C.vx!=0&&C.y1-C.y0>200.f)return C.vx;return 0.f;};
  CHECK(frz(G.sb)<-20.f,"冷凍機が動いている間は向かい風（西向き）");
  Pt fs{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Switch&&o.tag==2)fs={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};CHECK(fs.x>0,"冷凍機の停止盤がある");
  tele(G,fs.x,fs.y);run(G,.1f);CHECK((G.R().doors&8)&&G.banner==10&&frz(G.sb)>20.f,"停止盤を押すと水流が追い風に変わる");
  {const Seabed t=buildDunRoom(DUN_D5,1,sea,G.R());CHECK(frz(t)>20.f,"部屋を作り直しても冷凍機は止まったまま");}
  // 部屋 2: 最奥の宝・記録・目覚めた生き物
  tele(G,2*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==2,"医務室へ");
  {Placed gd;for(auto&o:G.sb.items)if(o.kind==ObjKind::Guard)gd=o;CHECK(gd.kind==ObjKind::Guard&&gd.tag==8,"目覚めた異星の生き物がいる");const Pt g=guardPos(gd,G.time,G.zoneX(G.sb));const float a0=G.air;tele(G,g.x,g.y);G.hurtT=0;G.update(1.f/60);CHECK(G.air<a0-4.f&&G.hurtT>0,"異星の生き物に触れると空気が減る");}
  Pt cp{},np{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Chest)cp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};if(o.kind==ObjKind::Note)np={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}
  tele(G,np.x,np.y);run(G,.1f);CHECK(G.noteId==4*3+2&&(G.R().notes&4),"医師の覚え書きが読める");
  tele(G,cp.x,cp.y);run(G,.1f);CHECK((G.R().chests&1)&&(G.R().lootNow&1)&&G.banner==4,"最奥の宝を取る");run(G,1.f);CHECK(G.R().lootNow==3,"報酬は 1 回だけ（脇の宝箱と合わせて 2 つ）");}
 // ⑤f D6 結晶の書庫: 泡の反射で結晶を灯す（全角度の掃引で解けることを確かめる）・順番・扉・灯りが作り直しても残る
 {const uint64_t sea=dunFindSea(mix64(31*7919),DUN_D6);DunPlan pl[2];dunPlan(sea,pl);Game G=mkFor(sea,DUN_D6);G.start();tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);
  Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==6)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==DUN_D6,"結晶の書庫へ入った");
  CHECK(G.bounceMax()>=3,"D6 の中では泡が 3 回まで跳ね返る");
  // 結晶を泡で灯せるか: 位置を 1 マス刻み・角度 48 方向で掃く。灯る組み合わせがあれば解ける（跳ね返りだけで届く解も数える）
  auto lights=[&](int id,int cap,float step=.5f){G.bounceCap=cap;const float rx=G.zoneX(G.sb);std::vector<Pt> avoid;for(auto&o:G.sb.items)if(o.kind==ObjKind::DunExit||o.kind==ObjKind::Chest||o.kind==ObjKind::Note||o.kind==ObjKind::Door)avoid.push_back({rx+o.c*TILE,o.r*TILE});   // 出口・宝箱・記録・扉の上は掃かない（潜水士が出てしまう・取ってしまう）
   for(float py=3;py<=26;py+=step)for(float px=2;px<=38;px+=step){if(solidAt(rx+px*TILE,py*TILE))continue;bool nr=false;for(auto&a:avoid)if(hyp(rx+px*TILE-a.x,py*TILE-a.y)<60)nr=true;if(nr)continue;
    for(int a=0;a<48;a++){const float an=a*6.2832f/48;tele(G,rx+px*TILE,py*TILE);G.fish.clear();G.schools.clear();G.shotsLive.clear();G.d.cool=0;G.air=G.fx.airMax;G.R().lit&=uint8_t(~(1u<<id));G.shootFree(100*std::cos(an),100*std::sin(an),3,false);run(G,.9f);
     if(G.R().lit&(1u<<id)){G.bounceCap=-1;return true;}}}G.bounceCap=-1;return false;};
  std::printf("D6 zone %d dun %d state %d air %.1f items %zu\n",G.sb.zone,G.dun,int(G.state),G.air,G.sb.items.size());CHECK(lights(0,-1),"結晶 0 は泡で灯せる");CHECK(!lights(0,0,1.f),"結晶 0 は跳ね返り 0 回（直射）では灯らない");CHECK(lights(0,2),"結晶 0 は跳ね返り 1〜2 回で灯せる");std::printf("結晶 0: 跳ね返り 1 回で灯る=%d\n",int(lights(0,1)));G.R().lit=0;G.R().doors=0;
  tele(G,1*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==1,"閲覧の間へ");
  G.R().lit=0;G.bannerCool=0;
  {Pt c2{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Crystal&&o.tag==2)c2={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};G.shotsLive.clear();Shot sh{};sh.x=c2.x;sh.y=c2.y;sh.vx=sh.vy=0;sh.life=1;sh.bounces=1;G.crystalShot(sh);CHECK(!(G.R().lit&4)&&G.banner==12,"結晶 2 を先に打つと灯らず、順番の札が出る");}
  {Pt c1{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Crystal&&o.tag==1)c1={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};Shot sh0{};sh0.x=c1.x;sh0.y=c1.y;sh0.life=1;G.crystalShot(sh0);CHECK(!(G.R().lit&2),"結晶 1 は直射（跳ね返り 0 回）では灯らない");Shot sh{};sh.x=c1.x;sh.y=c1.y;sh.life=1;sh.bounces=1;G.crystalShot(sh);CHECK(G.R().lit&2,"結晶 1 は灯る");
   Pt c2{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Crystal&&o.tag==2)c2={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};Shot s2{};s2.x=c2.x;s2.y=c2.y;s2.life=1;s2.bounces=1;G.crystalShot(s2);CHECK((G.R().lit&4)&&(G.R().doors&4),"1 の次に 2 を灯すと扉 2 が開く");}
  CHECK(lights(1,-1)&&lights(2,-1),"結晶 1・2 も泡で灯せる");
  CHECK(!lights(1,0,1.f)&&!lights(2,0,1.f),"結晶 1・2 は跳ね返り 0 回（直射）では灯らない");CHECK(lights(1,2)&&lights(2,2),"結晶 1・2 は跳ね返り 1〜2 回で灯せる");std::printf("結晶 1: 1 回で=%d・結晶 2: 1 回で=%d\n",int(lights(1,1)),int(lights(2,1)));
  {const Seabed t=buildDunRoom(DUN_D6,1,sea,G.R());bool dc=false;for(auto&o:t.items)if(o.kind==ObjKind::Door&&o.tag==2)dc=t.solid(int(o.c),int(o.r));CHECK(!dc,"作り直しても開いた扉は開いたまま");}
  G.R().doors=dunDoorMask(DUN_D6);G.R().lit=15;tele(G,2*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==2,"結晶の温室へ");CHECK(lights(3,-1),"結晶 3 は泡で灯せる");CHECK(!lights(3,0,1.f),"結晶 3 は跳ね返り 0 回（直射）では灯らない");CHECK(lights(3,2),"結晶 3 は跳ね返り 1〜2 回で灯せる");std::printf("結晶 3: 1 回で=%d\n",int(lights(3,1)));G.R().lit=15;
  Pt cp{},np{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Chest&&o.tag==0)cp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};if(o.kind==ObjKind::Note)np={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}
  CHECK(cp.x>0,"最奥の宝箱がある");tele(G,np.x,np.y);run(G,.1f);CHECK(G.noteId==5*3+2&&(G.R().notes&4),"古い海の記録が読める");
  tele(G,cp.x,cp.y);run(G,.1f);CHECK((G.R().chests&1)&&(G.R().lootNow&1),"最奥の宝を取る");{const int ln=G.R().lootNow;run(G,1.f);CHECK(G.R().lootNow==ln&&(ln&1),"報酬は 1 回だけ（掃引で通った脇の宝箱は別）");}}
 // ⑤g D7 落ちた軌道塔: 重力の向きが区画ごとに変わる・発電機の盤→隔壁・ケーブルの重力は周期で反転・推進 2 段が要る
 {const uint64_t sea=dunFindSea(mix64(37*7919),DUN_D7);DunPlan pl[2];dunPlan(sea,pl);
  {RigLevels r0{};Effects f0=effects(r0);Game N=mk(sea,0,&f0);N.start();tele(N,float(pl[0].zone)*WW+WW*.5f,400);run(N,.2f);Pt ep{};for(auto&o:N.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==7)ep={N.zoneX(N.sb)+o.c*TILE,o.r*TILE};
   tele(N,ep.x,ep.y);run(N,.2f);CHECK(N.dun<0&&(N.needMask&NEED_THRUST)&&N.needDun==DUN_D7,"推進 1 段では入れず、足りない物（推進）が出る");}
  Game G=mkFor(sea,DUN_D7);G.start();tele(G,float(pl[0].zone)*WW+WW*.5f,400);run(G,.2f);Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==7)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==DUN_D7,"推進 2 段で入れる");
  auto gy=[&](const Seabed&z,float t){float sy=0,sx=0;int n=0;for(auto&C:z.currents)if(C.grav){float vx,vy;curNow(C,t,vx,vy);sx+=vx;sy+=vy;n++;}return std::array<float,3>{sx,sy,float(n)};};
  {auto g0=gy(G.sb,0);CHECK(g0[2]>=1&&g0[1]<-10.f,"塔の先端は上へ浮く");}
  tele(G,1*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==1,"居住区へ");{auto g1=gy(G.sb,0);CHECK(g1[1]>10.f,"居住区は下へ沈む");}
  {Pt side{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Chest&&o.tag==1)side={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};CHECK(side.x>0,"脇の宝箱");tele(G,side.x,side.y);run(G,.1f);CHECK((G.R().chests&2)&&(G.R().lootNow&2),"脇の宝箱を取る");}
  tele(G,2*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==2,"発電区画へ");{auto g2=gy(G.sb,0);CHECK(g2[0]<-10.f,"発電区画は左へ引かれる");}
  {Placed dr;Pt sp{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Door)dr=o;if(o.kind==ObjKind::Switch)sp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}CHECK(dr.kind==ObjKind::Door&&G.sb.solid(int(dr.c),int(dr.r)),"隔壁は閉じている");
   tele(G,sp.x,sp.y);run(G,.1f);CHECK(G.R().power&&(G.R().doors&2)&&!G.sb.solid(int(dr.c),int(dr.r)),"発電機の盤で隔壁が開く");}
  tele(G,3*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==3,"千切れたケーブルへ");
  {float a=0,b=0;for(auto&C:G.sb.currents)if(C.grav){float vx,vy;curNow(C,C.per*.25f,vx,vy);a=vy;curNow(C,C.per*.75f,vx,vy);b=vy;}CHECK(a*b<0.f,"ケーブルの区画は重力の向きが周期で反転する");}
  {Pt cp{},np{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Chest&&o.tag==0)cp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};if(o.kind==ObjKind::Note)np={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}
   tele(G,np.x,np.y);run(G,.1f);CHECK(G.noteId==6*3+2,"記録が読める");tele(G,cp.x,cp.y);run(G,.1f);CHECK((G.R().chests&1)&&(G.R().lootNow&1),"最奥の宝を取る");run(G,1.f);CHECK(G.R().lootNow==3,"報酬は 1 回だけ（脇と合わせて 2 つ）");}
  // 重力の錨: 重力の流れの効きが弱まる
  {chaos::Outfit o0,o1;o1.anchor=true;CHECK(chaos::suitProt(o1).grav>=.3f&&chaos::suitProt(o0).grav==0.f,"重力の錨は重力の備えを足す（流れの効きを弱める）");}}
 // ⑤h D8 核への回廊: 防衛の盾・姿勢制御・嵐の日が揃わないと入れない（足りない物が出る）・揃えば入れる・最深の信号
 {const uint64_t sea=mix64(41*7919);DunPlan pl[2];dunPlan(sea,pl);const int zc=dunCoreZone(sea);
  auto tryEnter=[&](bool shield,bool posture,Wx wx){RigLevels r0{};Effects f=effects(r0);f.shield=shield;f.posture=posture;Game N=mk(sea,0,&f,wx);N.start();tele(N,float(zc)*WW+WW*.5f,400);run(N,.2f);Pt ep{};for(auto&o:N.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==8)ep={N.zoneX(N.sb)+o.c*TILE,o.r*TILE};
    if(ep.x==0&&ep.y==0)return std::array<int,3>{-9,0,0};tele(N,ep.x,ep.y);run(N,.2f);return std::array<int,3>{N.dun,int(N.needMask),N.needDun};};
  {auto r=tryEnter(false,false,Wx::Clear);CHECK(r[0]<0&&(r[1]&NEED_SHIELD)&&(r[1]&NEED_POSTURE)&&(r[1]&NEED_STORM)&&r[2]==DUN_D8,"何も無いと盾・姿勢制御・嵐の日の 3 つが足りないと出る");}
  {auto r=tryEnter(true,true,Wx::Clear);CHECK(r[0]<0&&r[1]==NEED_STORM,"盾と姿勢制御があっても嵐の日でなければ入れない");}
  {auto r=tryEnter(true,false,Wx::Storm);CHECK(r[0]<0&&r[1]==NEED_POSTURE,"姿勢制御が無ければ入れない");}
  {auto r=tryEnter(false,true,Wx::Storm);CHECK(r[0]<0&&r[1]==NEED_SHIELD,"盾が無ければ入れない");}
  {auto r=tryEnter(true,true,Wx::Storm);CHECK(r[0]==DUN_D8,"揃えば核への回廊へ入れる");}
  Game G=mkFor(sea,DUN_D8);G.start();tele(G,float(zc)*WW+WW*.5f,400);run(G,.2f);Pt ep{};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==8)ep={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};tele(G,ep.x,ep.y);run(G,.1f);CHECK(G.dun==DUN_D8,"嵐の日に入った");
  {int sc=0;for(auto&o:G.sb.items)if(o.kind==ObjKind::School)sc++;CHECK(sc>=4,"回廊は魚の群れが多い");}
  tele(G,1*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==1,"核の外郭へ");
  {Placed dr;Pt sp{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Door)dr=o;if(o.kind==ObjKind::Switch)sp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}CHECK(dr.kind==ObjKind::Door&&G.sb.solid(int(dr.c),int(dr.r)),"核の扉は閉じている");tele(G,sp.x,sp.y);run(G,.1f);CHECK(G.R().power&&(G.R().doors&2),"共鳴の盤で核の扉が開く");}
  tele(G,2*WW+G.sb.start.x,G.sb.start.y);run(G,.4f);CHECK(G.sb.zone==2,"信号の間へ");
  {Pt cp{},np{};for(auto&o:G.sb.items){if(o.kind==ObjKind::Chest&&o.tag==0)cp={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};if(o.kind==ObjKind::Note)np={G.zoneX(G.sb)+o.c*TILE,o.r*TILE};}
   tele(G,np.x,np.y);run(G,.1f);CHECK(G.noteId==7*3+2&&(G.R().notes&4),"核の信号が読める");tele(G,cp.x,cp.y);run(G,.1f);CHECK((G.R().chests&1)&&(G.R().lootNow&1),"最深の宝を取る");run(G,1.f);CHECK(G.R().lootNow>=1,"報酬は 1 回だけ");}}
 // ⑤i D4 のライト 2 段・D6〜D8 の報酬・保存・図鑑の特別枠
 {const uint64_t sea=dunFindSea(mix64(43*7919),DUN_D4);DunPlan pl[2];dunPlan(sea,pl);RigLevels r0{};Effects f0=effects(r0);Game N=mk(sea,0,&f0);N.start();tele(N,float(pl[0].zone)*WW+WW*.5f,400);run(N,.2f);Pt ep{};for(auto&o:N.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==4)ep={N.zoneX(N.sb)+o.c*TILE,o.r*TILE};
  tele(N,ep.x,ep.y);run(N,.2f);CHECK(N.dun<0&&(N.needMask&NEED_LIGHT),"ライト 2 段が無いと格納庫へは入れない");}
 {chaos::Campaign c;auto g=chaos::grantDungeon(c,5,1,7);CHECK(g.first&&g.costume==5&&g.suitPart==4&&(c.costumes&32)&&(c.suitParts&16)&&(c.dunCleared&32),"D6 初踏破: 結晶の衣と結晶の照準器");
  chaos::Campaign d;auto h=chaos::grantDungeon(d,6,1,7);CHECK(h.first&&h.costume==6&&h.blueprint==2&&h.suitPart==5&&h.suitPart2==6&&(d.suitParts&32)&&(d.suitParts&64)&&(d.blueprints&4),"D7 初踏破: 軌道の宇宙服・マンタ型高速艇・重力の錨・姿勢制御");
  chaos::Campaign e;auto k=chaos::grantDungeon(e,7,1,7);CHECK(k.first&&k.costume==7&&k.suitPart==7&&(e.suitParts&128),"D8 初踏破: 核の光のスーツと核の共鳴器");
  auto k2=chaos::grantDungeon(e,7,1,7);CHECK(!k2.first&&k2.chests==0,"D8 も同じ海で 1 回");
  for(int q=0;q<8;q++)chaos::grantDungeon(c,q,1,7);c.costumeWorn=7;c.dunEntered=0xFF;
  auto r=chaos::encode(c,9);chaos::Campaign f;uint32_t n=0;CHECK(r.size()==566&&chaos::decode(r,f,n)&&f.dunNotes==0xFFFFFF&&f.costumes==0xFF&&f.suitParts==0xFF&&f.costumeWorn==7,"V23: 24 本の記録・8 着の衣装・8 つの部品が往復する");}
 {CHECK(chaos::SpeciesCount==54,"図鑑は 54 種");chaos::Campaign c;c.speciesSeen=(1ULL<<50)|(1ULL<<53);auto r=chaos::encode(c,1);chaos::Campaign f;uint32_t n=0;CHECK(chaos::decode(r,f,n)&&(f.speciesSeen>>50&1)&&(f.speciesSeen>>53&1)&&!(f.speciesSeen>>51&1),"異星の生き物の特別枠が保存で往復する");}
 // ⑥c D4・D5 の報酬: 初踏破は看板（D4 星船の脱出艇＋操縦士服＋防衛の盾・D5 深海の鐘＋氷の繭スーツ＋冷却材の被膜）、2 回目から素材とお金。生体ゲルは D5 だけ
 {chaos::Campaign c;auto g=chaos::grantDungeon(c,3,1|2,7);CHECK(g.first&&g.costume==3&&g.blueprint==4&&g.suitPart==2&&(c.costumes&8)&&(c.blueprints&16)&&(c.suitParts&4)&&(c.dunCleared&8)&&((c.dunNotes>>9)&7)==7,"D4 初踏破: 操縦士服・星船の脱出艇の設計図・防衛の盾");
  CHECK(g.chests==3&&c.mats[0]>=5&&c.mats[1]>=1,"D4 の素材は星船合金とデータ結晶");
  auto g2=chaos::grantDungeon(c,3,1|2,7);CHECK(!g2.first&&g2.chests==0&&g2.coins==0,"D4 は同じ海でもう一度は何も出ない");
  c.dunLooted=0;const uint16_t b0=c.blueprints;auto g3=chaos::grantDungeon(c,3,1,0);CHECK(!g3.first&&g3.costume<0&&g3.suitPart<0&&g3.blueprint<0&&c.blueprints==b0&&g3.coins>0,"D4 の 2 回目は素材とお金だけ");
  chaos::Campaign d;auto h=chaos::grantDungeon(d,4,1|2,7);CHECK(h.first&&h.costume==4&&h.blueprint==3&&h.suitPart==3&&(d.costumes&16)&&(d.blueprints&8)&&(d.suitParts&8)&&(d.dunCleared&16)&&((d.dunNotes>>12)&7)==7,"D5 初踏破: 氷の繭スーツ・深海の鐘の設計図・冷却材の被膜");
  CHECK(d.mats[3]>=5&&d.mats[2]>=2,"D5 の素材は生体ゲルと冷却材");
  auto h2=chaos::grantDungeon(d,4,1|2,7);CHECK(!h2.first&&h2.chests==0,"D5 も同じ海で 1 回");
  d.dunLooted=0;const uint16_t gel0=d.mats[3];auto h3=chaos::grantDungeon(d,4,1,0);CHECK(!h3.first&&h3.costume<0&&h3.coins>0&&d.mats[3]>gel0,"D5 の 2 回目は生体ゲルと冷却材とお金");
  // 効果: 冷却材の被膜は氷と熱水の備えをスーツ 2 段ぶん（0.7）にする・氷の繭スーツは 0.25 を足す・操縦士服はダッシュの空気 -1
  {chaos::Outfit o;o.coolant=true;auto p=chaos::suitProt(o);CHECK(p.ice>=.69f&&p.cool>=.69f,"冷却材の被膜で氷・冷却の備えが 2 段ぶん");chaos::Outfit o0;auto p0=chaos::suitProt(o0);CHECK(p0.ice==0&&p0.cool==0,"被膜が無ければ備えは 0");
   chaos::Outfit oc;oc.costume=4;auto pc=chaos::suitProt(oc);CHECK(pc.ice>=.24f&&pc.cool>=.24f&&pc.ice<.5f,"氷の繭スーツは氷と熱水に 1/4");chaos::Outfit ot;ot.costume=3;dive3::Effects fx{};chaos::applyEffects(ot,fx);CHECK(fx.dashSave>=1.f,"操縦士服でダッシュの空気 -1");
   chaos::Game gm;gm.permanent.suitParts=4|8;gm.permanent.costumes=24;gm.permanent.costumeWorn=4;CHECK(gm.outfit().defShield&&gm.outfit().coolant&&gm.outfit().costume==4,"装備へ盾・被膜・衣装が渡る");}
  // 保存: V22 のままで D4・D5 のビットを往復できる
  chaos::Campaign e;e.epoch=6;e.dunEntered=24;e.dunLooted=0x3C0;e.dunCleared=24;e.costumes=24;e.costumeWorn=4;e.blueprints=24;e.suitParts=12;e.dunNotes=0x7FFF;e.coins=999;
  auto r=chaos::encode(e,5);chaos::Campaign f;uint32_t n=0;CHECK(r.size()==566&&chaos::decode(r,f,n)&&n==5&&f.dunEntered==24&&f.dunLooted==0x3C0&&f.dunCleared==24&&f.costumes==24&&f.costumeWorn==4&&f.blueprints==24&&f.suitParts==12&&f.dunNotes==0x7FFF&&f.coins==999,"保存は V23 で D4・D5 の項目が戻る");
  {chaos::Campaign x=e;x.dunCleared=8;auto q=chaos::encode(x,1);CHECK(!chaos::decode(q,f,n),"D5 を踏破していないのに D5 の衣装がある記録は断る");}}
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
 // ⑥b D2・D3 の報酬: 初踏破は看板（D2 洞窟探検服＋反響ソナーの兜・D3 エビ型探査艇の設計図＋研究所の白衣スーツ）、2 回目から素材とお金。記録は 3 本ずつ別の枠
 {chaos::Campaign c;auto g=chaos::grantDungeon(c,1,1,1|2);CHECK(g.first&&g.costume==1&&g.blueprint==-1&&g.suitPart==1&&(c.costumes&2)&&(c.suitParts&2)&&c.blueprints==0&&c.costumeWorn==1&&(c.dunCleared&2)&&(c.dunLooted&4),"D2 初踏破: 洞窟探検服と反響ソナーの兜");
  CHECK(((c.dunNotes>>3)&7)==3&&(c.dunNotes&7)==0,"D2 の記録は D2 の枠だけ");
  auto g2=chaos::grantDungeon(c,1,1,0);CHECK(!g2.first&&g2.chests==0,"同じ海でもう一度は何も出ない");
  c.dunLooted=0;const uint16_t b0=c.blueprints;const uint64_t coins0=c.coins;auto g3=chaos::grantDungeon(c,1,1,0);CHECK(!g3.first&&g3.costume<0&&g3.suitPart<0&&g3.coins>0&&c.coins==coins0+g3.coins&&c.blueprints==b0,"D2 の 2 回目は素材とお金だけ（衣装・兜は 1 回きり）");
  chaos::Campaign d;auto h=chaos::grantDungeon(d,2,1,4);CHECK(h.first&&h.costume==2&&h.blueprint==1&&h.suitPart==-1&&(d.costumes&4)&&(d.blueprints&2)&&d.suitParts==0&&d.costumeWorn==2&&(d.dunCleared&4)&&((d.dunNotes>>6)&7)==4,"D3 初踏破: エビ型探査艇の設計図と研究所の白衣スーツ");
  auto h2=chaos::grantDungeon(d,2,1,0);CHECK(!h2.first&&h2.chests==0,"D3 も同じ海で 1 回");
  d.dunLooted=0;const uint16_t bp0=d.blueprints;auto h3=chaos::grantDungeon(d,2,1,0);CHECK(!h3.first&&h3.blueprint<0&&d.blueprints==bp0&&h3.coins>0,"D3 の 2 回目は素材とお金だけ");
  chaos::Campaign e;auto k=chaos::grantDungeon(e,1,2,0);CHECK(k.chests==2&&!k.first&&!e.dunCleared&&e.costumes==0,"D2 の脇の宝箱は素材だけ・踏破にならない");
  // 効果: 反響ソナーの兜は暗がり（echo）と兜 1 段・洞窟探検服は空気 +12・白衣スーツはライト +半段
  chaos::Outfit o;o.echoHelm=true;dive3::Effects fx{};chaos::applyEffects(o,fx);CHECK(fx.echo,"反響ソナーの兜で echo が立つ");chaos::Outfit o0;dive3::Effects f0{};chaos::applyEffects(o0,f0);CHECK(!f0.echo,"兜が無ければ echo は立たない");
  CHECK(chaos::suitLevelEff(o,chaos::SS_HELM)>=1,"兜は 1 段から");
  {chaos::Outfit oc;oc.costume=1;dive3::Bonus b{};chaos::applyBonus(oc,b);CHECK(b.airAdd>=12.f,"洞窟探検服: 空気 +12");chaos::Outfit ol;ol.costume=2;dive3::Bonus b2{};chaos::applyBonus(ol,b2);CHECK(b2.lv[dive3::R_LIGHT]>=.5f,"研究所の白衣スーツ: ライト +半段");chaos::Outfit on;dive3::Bonus b3{};chaos::applyBonus(on,b3);CHECK(b3.airAdd==0&&b3.lv[dive3::R_LIGHT]==0,"衣装なしは変わらない");}
  chaos::Game gm;gm.permanent.suitParts=2;gm.permanent.costumes=2;gm.permanent.costumeWorn=1;CHECK(gm.outfit().echoHelm&&gm.outfit().costume==1,"装備へ兜と衣装が渡る");}
 // ⑦ 保存 V20 と V19 からの移行
 {chaos::Campaign c;c.epoch=5;c.dunEntered=1;c.dunLooted=3;c.dunCleared=1;c.costumes=1;c.costumeWorn=0;c.blueprints=1;c.suitParts=1;c.dunNotes=7;c.coins=12345;
  auto r=chaos::encode(c,31);chaos::Campaign d;uint32_t n=0;CHECK(r.size()==566&&chaos::decode(r,d,n)&&n==31,"V23 を往復できる");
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
  auto j9=chaos::encodeJournal(c,77);CHECK(j9.size()==574&&chaos::decodeStored(j9.data(),j9.size(),g,q)&&q==77&&g.dunCleared==1&&g.dunNotes==7,"V9 の journal（444）を往復できる");
  j9[100]^=1;CHECK(!chaos::decodeStored(j9.data(),j9.size(),g,q),"壊れた journal は断る");}
 std::printf("dungeon tests passed\n");return 0;
}
