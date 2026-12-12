// スペシャルダンジョン（design/docs/redesign/v3/WORLD_PLAN.md の 4・4b・4e・8 の P4）。seabed.hpp の最後で読む。
// 作り:
//  - 入口   … 区の地形へ船体の部品（Prefab）を押し込み、Entrance（tag=ダンジョンの番号+1）と DunGate（岩を鉄板で描く四角）を置く。海のシードで区が決まる（dunPlan）。
//  - 中     … 「部屋の列」。1 部屋＝40x28 マスの 1 枚の地図（手で設計した構造物）で、隣の部屋と端の通り道でつながる。Game は部屋の列を海の区の連なりと同じ仕組み
//             （いまの部屋と近い隣の部屋だけ持つ・帰還の場を端から端へつなぐ）で扱う。座標は部屋 k が x=k*WW から。出口の扉（DunExit）は部屋 0。
//  - 仕掛け … 鍵（Key）で開く扉・電源の盤（Switch）で開く扉（どちらも Door。閉じている間は岩）・水流（Current）・番人（Guard）・空気だまり（Beacon）・記録の端末（Note）・宝箱（Chest）。
//  - 状態   … 取った鍵・開いた扉・押した盤・開けた宝箱は DunRun（Game が潜水の間だけ持つ）。部屋は作り直しても DunRun を当てて同じ状態に戻る（作り直しで鍵や宝が復活しない）。
// D1 だけ作ってある（遺棄船「白鳥丸」）。D2〜D8 は dunInfo の表と buildDunRoom へ足す。
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
namespace dive3 {
constexpr int DUN_COUNT=1,DUN_ROOMS_MAX=5;
enum DunId{DUN_D1=0};
struct DunInfo{const char*en,*jp;int rooms;int zoneMin,zoneMax;};   // 入口が出る区の範囲（0 始まり。D1 は層 I〜II＝区 0〜5）
inline const DunInfo& dunInfo(int id){static const DunInfo t[DUN_COUNT]={{"swan","遺棄船「白鳥丸」",4,1,4}};return t[id<0||id>=DUN_COUNT?0:id];}
// 部屋の暗さ（0..16 の段で周りの明るさを下げる量。dive3.hpp の darkNow が引く）。D1: 船倉は少し・コンテナ群は真っ暗・機関室は暗い・艦橋は窓から光が入る
inline int dunDark(int id,int room){static const int t[DUN_COUNT][DUN_ROOMS_MAX]={{1,6,4,2,0}};return t[id<0||id>=DUN_COUNT?0:id][room<0||room>=DUN_ROOMS_MAX?0:room];}
// 潜水の間の仕掛けの状態
struct DunRun{
 uint8_t doors=0;      // 開いた扉（bit=Door の tag）
 bool hasKey=false;    // 鍵を持っている（扉を開けると消える）
 bool keyTaken=false;  // 鍵を取った
 bool power=false;     // 電源の盤を押した
 uint8_t chests=0;     // 開けた宝箱（bit=Chest の tag。0=最奥・1=脇）
 uint16_t notes=0;     // 読んだ記録（bit=Note の tag）
 uint8_t lootNow=0;    // この潜水で手に入れた宝箱（chests のうち、海の記録に無かった分）
};
// ---- 入口が出る区（海のシードから）。1 つの海に D1 が 1 か所（D2 以降ができたら 2 か所目を足す）
struct DunPlan{int id=-1,zone=-1;};
inline int dunPlan(uint64_t seaSeed,DunPlan out[2]){
 out[0]=out[1]=DunPlan{};
 const DunInfo&di=dunInfo(DUN_D1);int best=-1;
 for(int z=di.zoneMin;z<=di.zoneMax;z++)if(z%3!=2&&zoneBiome(seaSeed,z)==5){best=z;break;}   // 沈没船の墓場の区があればそこ（遺棄船が出やすい）
 if(best<0){int cand[8],n=0;for(int z=di.zoneMin;z<=di.zoneMax;z++)if(z%3!=2)cand[n++]=z;best=n?cand[int(mix64(seaSeed^0xd1ULL)%uint64_t(n))]:1;}
 out[0]={DUN_D1,best};return 1;
}
// ---- 入口の船体（区の地形へ押し込む。折れた船首の船体。左の舷に出入口がある）。'#' は船体・'.' は水（地形を空ける）
inline Prefab dunGatePrefab(int id){
 Prefab p;(void)id;p.w=15;p.h=7;
 p.rows={".....#####.....","...###...###...","..##.......##..",".##.........##.",".#...........#.","..##.......##..","...###########."};
 p.doors={{0,4},{1,4}};p.ex=7;p.ey=3;p.tag=id+1;return p;
}
inline void placeDungeonEntrance(Seabed&sb,uint64_t seaSeed,int zone){
 DunPlan pl[2];const int n=dunPlan(seaSeed,pl);
 for(int k=0;k<n;k++){
  if(pl[k].zone!=zone)continue;
  const Prefab pf=dunGatePrefab(pl[k].id);IRng R(mix64(seaSeed^mix64(uint64_t(zone)*0x9e37ULL+0xd2ULL)));
  int bc=-1,br=-1,bscore=1<<30;
  for(int pass=0;pass<2&&bc<0;pass++)for(int c0=9;c0<=COLS-pf.w-2;c0++){   // 地面がなるべく平らで、飾りの置き物から離れた所。船体は地面に半分埋まる（地面から 5 行ほど頭を出す）
   int top[64];int mn=1<<30,mx=-1;
   for(int dc=0;dc<pf.w;dc++){int t=ROWS-2;for(int r=SEA_OFF-3;r<ROWS-1;r++)if(sb.solid(c0+dc,r)){t=r;break;}top[dc]=t;mn=std::min(mn,t);mx=std::max(mx,t);}
   int srt[64];for(int i=0;i<pf.w;i++)srt[i]=top[i];std::sort(srt,srt+pf.w);const int med=srt[pf.w/2];
   int r0=med-pf.h+2;if(r0<3)r0=3;if(r0+pf.h>ROWS-2)continue;
   bool near=false;   // 隠し場所（海藻の幕）と重ならないこと。空気の灯標が船体にかかるときは、置いたあとで別の床へ移す
   if(pass==0)for(auto&o:sb.items)if(o.kind==ObjKind::Secret||o.kind==ObjKind::Star){if(o.c<float(c0+pf.w+1)&&o.c+std::max(o.w,1.f)>float(c0-1)&&o.r<float(r0+pf.h+1)&&o.r+std::max(o.h,1.f)>float(r0-1))near=true;}   // 2 巡目は隠し場所を無視する（置けない海を作らない）
   if(near)continue;
   const int score=(mx-mn)*10+R.range(0,9);if(score<bscore){bscore=score;bc=c0;br=r0;}
  }
  if(bc<0)continue;
  if(stampPrefab(sb,pf,bc,br)){
   for(auto&o:sb.items)if(o.kind==ObjKind::Beacon&&o.c>=float(bc-1)&&o.c<=float(bc+pf.w+1)&&o.r>=float(br-1)&&o.r<=float(br+pf.h+1)){   // 船体にかかった空気の灯標: 近くの別の床へ（船体の外）
    const int oc=int(o.c);bool done=false;
    for(int dist=0;dist<COLS&&!done;dist++)for(int sgn=-1;sgn<=1&&!done;sgn+=2){const int c=oc+sgn*dist;if(c<2||c>COLS-3||(c>=bc-2&&c<=bc+pf.w+1))continue;
     for(int r=SEA_OFF;r<ROWS-1;r++)if(!sb.solid(c,r-1)&&!sb.solid(c,r-2)&&sb.solid(c,r)&&sb.lock[size_t(r)*COLS+size_t(c)]==0){o.c=float(c)+.5f;o.r=float(r);done=true;break;}}}
   Placed g;g.kind=ObjKind::DunGate;g.c=float(bc);g.r=float(br);g.w=float(pf.w);g.h=float(pf.h);g.tag=pl[k].id+1;sb.items.push_back(g);sb.finalize();}
 }
}
// ---- 部屋の作り手
struct DunBuilder{
 Seabed s;
 DunBuilder(){s.m.fill('#');s.lock.fill(0);}
 void box(int c0,int r0,int c1,int r1,char ch='.'){for(int r=r0;r<=r1;r++)for(int c=c0;c<=c1;c++)if(c>=0&&c<COLS&&r>=0&&r<ROWS)s.at(c,r)=ch;}
 void rock(int c0,int r0,int c1,int r1){box(c0,r0,c1,r1,'#');}
 Placed& add(ObjKind k,float c,float r){Placed o;o.kind=k;o.c=c;o.r=r;s.items.push_back(o);return s.items.back();}
 void at(ObjKind k,int c,int r,int tag=0){Placed&o=add(k,float(c)+.5f,float(r)+.5f);o.tag=tag;}
 void door(int tag,int c,int r0,int r1,const DunRun&run){   // 開いていない扉だけ岩にして Door を置く
  if(run.doors&(1u<<tag))return;rock(c,r0,c,r1);Placed&o=add(ObjKind::Door,float(c),float(r0));o.w=1;o.h=float(r1-r0+1);o.tag=tag;}
 void current(int c0,int r0,int c1,int r1,float vx,float vy=0){Placed&o=add(ObjKind::Current,float(c0),float(r0));o.w=float(c1-c0+1);o.h=float(r1-r0+1);o.vx=vx;o.vy=vy;}
 void school(int c,int r,int n,float ax,float ay){Placed&o=add(ObjKind::School,float(c)+.5f,float(r)+.5f);o.n=n;o.ax=ax;o.ay=ay;}
 void shard(int c,int r){add(ObjKind::Shard,float(c)+.5f,float(r)+.5f);}
 void guard(float c,float r,float ax,float ay,float w,float ph){Placed&o=add(ObjKind::Guard,c,r);o.ax=ax;o.ay=ay;o.vx=w;o.vy=ph;}
 void beacons(int c0,int r0,int c1,int r1){add(ObjKind::Beacon,float(c0)+.5f,float(r0)+1.f);add(ObjKind::Beacon,float(c1)+.5f,float(r1)+1.f);}   // 空気だまり（どの部屋も 2 つ。床の上のマスを渡す）
 // 左右の端の通り道（隣の部屋と同じ行を開ける）
 void seamL(int r0,int r1){box(0,r0,1,r1);}
 void seamR(int r0,int r1){box(COLS-2,r0,COLS-1,r1);}
};
// ---- D1 遺棄船「白鳥丸」: 船倉（入口）→ コンテナ群（暗い・水流・鍵）→ 機関室（番人・電源）→ 艦橋（宝）。
// 隣の部屋との通り道の行: 船倉→コンテナ 22〜23／コンテナ→機関室 15〜16／機関室→艦橋 13〜14
constexpr int D1_SEAM01_R0=22,D1_SEAM12_R0=15,D1_SEAM23_R0=13;
inline Seabed buildD1Room(int idx,uint64_t seaSeed,const DunRun&run,uint8_t looted){
 DunBuilder B;Seabed&s=B.s;const bool varA=(mix64(seaSeed^0x51a0ULL)&1)!=0;   // 鍵の置き場（コンテナ群の 2 つの縦穴のどちらか）は海ごとに違う
 s.zone=idx;s.layer=4;s.bio=-1;s.seed=mix64(seaSeed^mix64(uint64_t(idx)+0xd1d1ULL));s.dark=dunDark(DUN_D1,idx);
 const bool lootA=(looted&1)||(run.chests&1),lootB=(looted&2)||(run.chests&2);
 switch(idx){
  case 0:{   // 折れた船首の船倉
   B.box(2,17,17,25);B.box(3,11,9,16);                         // 主船倉・上の船室
   B.rock(5,22,7,25);B.rock(11,20,13,25);                      // 積み荷（岩の塊）
   B.box(18,21,23,24);B.box(24,12,26,24);B.box(22,10,34,13);   // 東の通路・縦穴・上の物置
   B.box(27,21,37,24);                                         // 東の廊下（端の通り道は行 22〜23）
   B.at(ObjKind::DunExit,2,20);B.at(ObjKind::Note,4,13,0);
   if(!lootB)B.at(ObjKind::Chest,33,12,1);                     // 脇の宝箱（灯りの部品）。最奥の宝と違って海に 1 回
   B.beacons(14,25,30,24);
   B.shard(8,24);B.shard(15,24);B.shard(21,23);B.shard(5,13);B.shard(32,22);
   B.school(14,19,3,36,10);
   s.start=P(3.5f,20.5f);B.seamR(D1_SEAM01_R0,D1_SEAM01_R0+1);break;}
  case 1:{   // 暗いコンテナ群
   B.box(1,12,36,25);B.box(37,15,38,16);
   B.rock(5,19,9,25);B.rock(5,12,9,15);B.rock(14,17,18,25);B.rock(14,12,18,13);B.rock(23,14,27,25);B.rock(32,18,36,25);B.rock(32,12,35,12);
   B.current(19,12,28,13,-55.f);                                // 上の狭い道の逆流
   B.seamL(D1_SEAM01_R0,D1_SEAM01_R0+1);B.seamR(D1_SEAM12_R0,D1_SEAM12_R0+1);
   B.door(0,37,15,16,run);                                      // 鍵の扉
   if(!run.keyTaken)B.at(ObjKind::Key,varA?30:11,24,0);
   B.shard(varA?11:30,24);B.shard(12,16);B.shard(21,17);B.shard(29,16);B.shard(3,23);
   B.beacons(21,25,34,17);
   B.school(21,19,3,40,12);
   s.start=P(1.5f,22.5f);break;}
  case 2:{   // 機関室
   B.box(1,13,36,25);B.box(37,13,38,14);
   B.rock(8,17,12,25);B.rock(20,19,25,25);B.rock(30,16,33,25);B.rock(34,21,36,25);
   B.seamL(D1_SEAM12_R0,D1_SEAM12_R0+1);B.seamR(D1_SEAM23_R0,D1_SEAM23_R0+1);
   B.door(1,37,13,14,run);                                      // 電源の扉（盤を押すと開く）
   B.at(ObjKind::Switch,35,20,1);B.rock(2,17,5,18);B.at(ObjKind::Note,3,16,1);
   B.guard(20.5f,15.5f,7.f*TILE,1.4f*TILE,.85f,0.f);           // 番人: 上の通路を巡回する作業ロボ
   B.guard(15.5f,22.5f,0.f,1.6f*TILE,1.5f,1.7f);               // 小さい番人: 下の縦の道を上下に
   B.beacons(3,25,27,25);
   B.shard(10,16);B.shard(23,18);B.shard(28,23);B.shard(15,24);B.shard(33,15);
   s.start=P(1.5f,15.5f);break;}
  default:{  // 艦橋
   B.box(0,13,5,14);B.box(6,9,36,20);B.rock(14,14,16,20);B.rock(24,12,26,17);
   B.seamL(D1_SEAM23_R0,D1_SEAM23_R0+1);
   if(!lootA)B.at(ObjKind::Chest,34,19,0);
   B.at(ObjKind::Note,31,10,2);
   B.beacons(8,20,20,20);
   B.shard(10,19);B.shard(19,12);B.shard(29,19);B.shard(33,11);
   s.start=P(1.5f,13.5f);break;}
 }
 if(idx==0){s.exit=P(2.5f,20.5f);s.exitCol=2;s.exitRow=20;}
 s.finalize();
 return s;
}
inline Seabed buildDunRoom(int id,int idx,uint64_t seaSeed,const DunRun&run,uint8_t looted=0){(void)id;return buildD1Room(idx,seaSeed,run,looted);}   // looted: この海で取った宝箱（bit=Chest の tag）
// 部屋の中の座標（絶対ではなく部屋の中。px）から、番人の位置（時刻 t）
inline Pt guardPos(const Placed&g,float t,float roomX){
 const float a=t*g.vx+g.vy;return {roomX+g.c*TILE+g.ax*std::sin(a),g.r*TILE+g.ay*std::sin(a*(g.ax>0?1.f:1.f)+1.5708f)};
}
}
