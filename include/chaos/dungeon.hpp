// スペシャルダンジョン（design/docs/redesign/v3/WORLD_PLAN.md の 4・4b・4e・8 の P4）。seabed.hpp の最後で読む。
// 作り:
//  - 入口   … 区の地形へ船体の部品（Prefab）を押し込み、Entrance（tag=ダンジョンの番号+1）と DunGate（岩を鉄板で描く四角）を置く。海のシードで区が決まる（dunPlan）。
//  - 中     … 「部屋の列」。1 部屋＝40x28 マスの 1 枚の地図（手で設計した構造物）で、隣の部屋と端の通り道でつながる。Game は部屋の列を海の区の連なりと同じ仕組み
//             （いまの部屋と近い隣の部屋だけ持つ・帰還の場を端から端へつなぐ）で扱う。座標は部屋 k が x=k*WW から。出口の扉（DunExit）は部屋 0。
//  - 仕掛け … 鍵（Key）で開く扉・電源の盤（Switch）で開く扉（どちらも Door。閉じている間は岩）・水流（Current）・番人（Guard）・空気だまり（Beacon）・記録の端末（Note）・宝箱（Chest）。
//  - 状態   … 取った鍵・開いた扉・押した盤・開けた宝箱は DunRun（Game が潜水の間だけ持つ）。部屋は作り直しても DunRun を当てて同じ状態に戻る（作り直しで鍵や宝が復活しない）。
// D1 遺棄船「白鳥丸」・D2 鳴き洞・D3 旧・海洋研究所 が作ってある。D4〜D8 は dunInfo の表と buildDunRoom へ足す。
//  D2 の仕掛け … 反響の壁（泡を当てると開く。Door の tag 2）・巻き上げ機（Switch の tag 1 で崩れた坑木の扉 tag 1 が開く）・トロッコ・揺れる岩・洞の主（Guard の tag 1〜3）
//  D3 の仕掛け … カードキー（Key で扉 tag 0）・発電機（Switch の tag 1 で自動扉 tag 1）・連絡管の水流・水槽から逃げた実験体（Guard の tag 4・5）
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
namespace dive3 {
constexpr int DUN_COUNT=8,DUN_ROOMS_MAX=5;
enum DunId{DUN_D1=0,DUN_D2=1,DUN_D3=2,DUN_D4=3,DUN_D5=4,DUN_D6=5,DUN_D7=6,DUN_D8=7};
struct DunInfo{const char*en,*jp;int rooms;int zoneMin,zoneMax;};   // 入口が出る区の範囲（0 始まり。D1 は層 I〜II＝区 0〜5）
inline const DunInfo& dunInfo(int id){static const DunInfo t[DUN_COUNT]={{"swan","遺棄船「白鳥丸」",4,1,4},{"cave","鳴き洞",4,1,4},{"lab","旧・海洋研究所",4,3,4},{"hangar","星船の格納庫",4,6,10},{"cryo","冬眠区画",3,3,7},{"library","結晶の書庫",3,6,7},{"tower","落ちた軌道塔",4,4,10},{"core","核への回廊",3,9,10}};return t[id<0||id>=DUN_COUNT?0:id];}
// 仕掛けの扉の全部（bit=Door の tag）。これを開ければ、どの水へも届く（試験・見本が使う）。D1 鍵 0・電源 1／D2 巻き上げ 1・反響の壁 2／D3 カードキー 0・発電機 1／D4 星船の扉（電力の回路）1／D5 凍った扉 1・冷凍機を止めた印 3（bit 3＝Door ではなく、冷凍機の状態）／D6 結晶の扉 1・2・3（泡で結晶を灯す）／D7 隔壁 1（発電機）／D8 核の扉 1（共鳴の盤）
inline int dunDoorMask(int id){static const int t[DUN_COUNT]={3,6,3,2,10,14,2,2};return t[id<0||id>=DUN_COUNT?0:id];}
// 部屋の暗さ（0..16 の段で周りの明るさを下げる量。dive3.hpp の darkNow が引く）。D1: 船倉は少し・コンテナ群は真っ暗・機関室は暗い・艦橋は窓から光が入る
inline int dunDark(int id,int room){static const int t[DUN_COUNT][DUN_ROOMS_MAX]={{1,6,4,2,0},{2,5,9,6,0},{3,6,4,1,0},{3,6,2,8,0},{7,9,8,0,0},{5,7,4,0,0},{2,6,8,10,0},{6,8,10,0,0}};   // D2: 洞の口は明るい・広間は暗い・地底湖は真っ暗・坑道は灯りだけ／D3: 本館は非常灯・実験棟は暗い・連絡管は外の海の青・橋は明るい／D4: 格納庫は照明が生きている・管制塔は暗い・発着台は外の海（星空）・小型艇の残骸は真っ暗／D5: 冷凍の霧で全体が暗い（廊下・冷凍機の部屋・医務室）
 return t[id<0||id>=DUN_COUNT?0:id][room<0||room>=DUN_ROOMS_MAX?0:room];}
// 潜水の間の仕掛けの状態
struct DunRun{
 uint8_t doors=0;      // 開いた扉（bit=Door の tag）
 bool hasKey=false;    // 鍵を持っている（扉を開けると消える）
 bool keyTaken=false;  // 鍵を取った
 bool power=false;     // 電源の盤を押した
 uint8_t chests=0;     // 開けた宝箱（bit=Chest の tag。0=最奥・1=脇）
 uint16_t notes=0;     // 読んだ記録（bit=Note の tag）
 uint8_t lit=0;        // 灯した結晶（D6。bit=Crystal の tag）
 uint8_t lootNow=0;    // この潜水で手に入れた宝箱（chests のうち、海の記録に無かった分）
};
// ---- 入口が出る区（海のシードから）。1 つの海にダンジョン 1 か所、2 か所目が 45% で出る（別の種類・別の区）。
// どの種類が出るかは海のシードで決める（D1〜D5 が同じ重みで回ってくる）。区は種類ごとの条件で選ぶ:
//  D1 遺棄船 … 層 I〜II の灯標の無い区（区 1・3・4）。沈没船の墓場（5）の区があればそこ
//  D2 鳴き洞 … 浅場〜中層の岩場・洞の多い区（区 1・3・4）。潮だまりの棚（4）・光る海（6）・磁石の岩場（7）の区があればそこ
//  D3 旧・海洋研究所 … 中層の灯標の無い区（区 3・4）。配管の海（8）の区があればそこ
//  D4 星船の格納庫 … 深場〜星船の域の灯標の無い区（区 6・7・9・10）。星船の外殻（17）・墜落痕（16）・星船の核（19）の区があればそこ
//  D5 冬眠区画 … 中層〜深場の灯標の無い区（区 3・4・6・7）。冷却材の氷原（9）・熱水の海（10）・結晶の森（12）の区があればそこ
struct DunPlan{int id=-1,zone=-1;};
// D1〜D7 は海のシードの下位 8 ビット（＝epoch の下位 8 ビット。game.hpp の seaSeedOf）で順に回す: 7 つの海ごとに 7 つ全部が 1 回ずつ「最初の入口」になる（12 の海のうちに必ず出会える）。2 つ目は 45% で別の種類
constexpr int DUN_ROT=7;
inline int dunRotFirst(uint64_t seaSeed){return int((seaSeed&0xFFULL)*3ULL%uint64_t(DUN_ROT));}
inline int dunPickZone(uint64_t seaSeed,int id,int avoid){
 static const int8_t cz[DUN_COUNT][4]={{1,3,4,-1},{1,3,4,-1},{3,4,-1,-1},{6,7,9,10},{3,4,6,7},{6,7,-1,-1},{4,7,9,10},{9,10,-1,-1}};static const int8_t pref[DUN_COUNT][3]={{5,-1,-1},{6,7,4},{8,-1,-1},{17,16,19},{9,10,12},{12,-1,-1},{15,13,-1},{-1,-1,-1}};
 int cand[4],n=0;for(int i=0;i<4;i++){const int z=cz[id][i];if(z>=0&&z!=avoid)cand[n++]=z;}
 if(!n)return -1;
 for(int k=0;k<3;k++){const int b=pref[id][k];if(b<0)continue;for(int i=0;i<n;i++)if(zoneBiome(seaSeed,cand[i])==b)return cand[i];}
 return cand[int(mix64(seaSeed^(0xd1ULL+uint64_t(id)*0x77ULL))%uint64_t(n))];
}
inline int dunPlan(uint64_t seaSeed,DunPlan out[2]){
 out[0]=out[1]=DunPlan{};
 const uint64_t h=mix64(seaSeed^0xd1d2d3ULL);const int first=dunRotFirst(seaSeed);
 out[0]={first,dunPickZone(seaSeed,first,-1)};int n=1;
 if((h>>8)%100<45){const int second=(first+1+int((h>>16)%uint64_t(DUN_ROT-1)))%DUN_ROT;const int z=dunPickZone(seaSeed,second,out[0].zone);if(z>=0){out[1]={second,z};n=2;}}
 return n;
}
// 核への回廊（D8）の入口の区: どの海にも 1 つある（層 IV の灯標の無い区 9・10、無ければ 11）。開くのは嵐の日だけ・盾と姿勢制御が要る（dunNeed）。ほかのダンジョンの区とは別の区
inline int dunCoreZone(uint64_t seaSeed){
 DunPlan pl[2];const int n=dunPlan(seaSeed,pl);const int a=(mix64(seaSeed^0xc08eULL)&1)?9:10,b=a==9?10:9;
 for(int z:{a,b,11}){bool used=false;for(int i=0;i<n;i++)used|=pl[i].zone==z;if(!used)return z;}
 return 11;
}
// 全部の入口（D8 を最後に足す）。戻りは数（2〜3）
inline int dunAll(uint64_t sd,DunPlan out[3]){DunPlan pl[2];const int n=dunPlan(sd,pl);out[0]=pl[0];out[1]=pl[1];out[n]={DUN_D8,dunCoreZone(sd)};return n+1;}
// ---- 入る条件（道具の段階・鍵・日）。足りない物の bit を返す（0 なら入れる）。D4 はライト 2 段・D7 は推進 2 段・D8 は防衛の盾・姿勢制御・嵐の日
enum DunNeed{NEED_LIGHT=1,NEED_THRUST=2,NEED_SHIELD=4,NEED_POSTURE=8,NEED_STORM=16};
// 試験・見本用: base から数えて、最初の入口が id のダンジョンになる海のシード
inline uint64_t dunFindSea(uint64_t base,int id){for(uint64_t k=0;k<10000;k++){const uint64_t sd=mix64(base+k*0x9E3779B97F4A7C15ULL);DunPlan pl[2];dunPlan(sd,pl);if(pl[0].id==id)return sd;}return base;}
// ---- 入口の船体・洞の口・沈んだビル（区の地形へ押し込む。左の舷に出入口がある）。'#' は岩・'.' は水（地形を空ける）。tag=ダンジョンの番号+1
inline Prefab dunGatePrefab(int id){
 Prefab p;
 if(id==DUN_D6){   // 結晶の書庫: 結晶の棚が刺さった塔。左の根元に小さな入口
  p.w=13;p.h=8;p.rows={"......##.....",".....####....","....######...","...########..","..##.....###.",".###.....####","####.....####","#############"};
  p.doors={{0,6},{1,6},{2,6},{3,6}};p.ex=6;p.ey=5;p.tag=id+1;return p;}
 if(id==DUN_D7){   // 落ちた軌道塔: 横倒しの塔（先細りの円筒）。左の先端が裂けて口を開ける
  p.w=17;p.h=7;p.rows={"....#########....","..#############..",".##.........#####",".#..........#####",".##.........#####","..#############..","....#########...."};
  p.doors={{0,3},{1,3}};p.ex=6;p.ey=3;p.tag=id+1;return p;}
 if(id==DUN_D8){   // 核への回廊: 有機的に膨らんだ殻の口（脈打つ洞）
  p.w=15;p.h=9;p.rows={".....#####.....","...#########...","..###########..",".####.....####.",".###.......###.","####.......####","###.........###","####.......####","###############"};
  p.doors={{0,6},{1,6},{2,6}};p.ex=7;p.ey=6;p.tag=id+1;return p;}
 if(id==DUN_D4){   // 星船の格納庫: 平たい屋根の大きな建物。左の面に大きな発着口が開く
  p.w=16;p.h=8;p.rows={".....#######....","...###########..","..#############.",".##.........####",".#..........####",".#..........####",".##.........####","################"};
  p.doors={{1,4},{1,5}};p.ex=5;p.ey=5;p.tag=id+1;return p;}
 if(id==DUN_D5){   // 冬眠区画: 横たわった円筒形の冷凍室（丸い殻）。左の端に小さな気密扉
  p.w=14;p.h=8;p.rows={"....######....","..##########..",".############.","##..........##","#...........##","##..........##",".############.","..##########.."};
  p.doors={{0,4},{1,4}};p.ex=4;p.ey=4;p.tag=id+1;return p;}
 if(id==DUN_D2){   // 洞の口: 岩の丘の左に口が開き、奥へ続く。上の庇は垂れ下がり、床に石筍
  p.w=15;p.h=8;p.rows={"......#####....","....#########..","...###########.","..####.....####",".####.......###",".###.........##","..###..##....##","...###########."};
  p.doors={{0,5},{1,5},{2,5},{3,5}};p.ex=6;p.ey=5;p.tag=id+1;return p;}
 if(id==DUN_D3){   // 沈んだビル: 2 階建ての箱（吹き抜けの穴で上下へ。屋上に看板の柱が立つ）
  p.w=13;p.h=8;p.rows={"....#...#....","..#########..",".###########.",".#.........#.",".#####.#####.",".#.........#.",".###########.","#############"};
  p.doors={{0,5},{1,5}};p.ex=3;p.ey=5;p.tag=id+1;return p;}
 p.w=15;p.h=7;
 p.rows={".....#####.....","...###...###...","..##.......##..",".##.........##.",".#...........#.","..##.......##..","...###########."};
 p.doors={{0,4},{1,4}};p.ex=7;p.ey=3;p.tag=id+1;return p;
}
inline void placeDungeonEntrance(Seabed&sb,uint64_t seaSeed,int zone){
 DunPlan pl[3];const int n=dunAll(seaSeed,pl);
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
// 部屋の作り手。DunOps は渡された海底（参照）へ作る。D6〜D8 は呼び手の海底へ直接作る（スタックに海底 9.3KB を足さない）。D1〜D5 の DunBuilder は海底を自分で持つ
struct DunOps{
 Seabed&s;
 explicit DunOps(Seabed&x):s(x){s.m.fill('#');s.lock.fill(0);}
 void box(int c0,int r0,int c1,int r1,char ch='.'){for(int r=r0;r<=r1;r++)for(int c=c0;c<=c1;c++)if(c>=0&&c<COLS&&r>=0&&r<ROWS)s.at(c,r)=ch;}
 void rock(int c0,int r0,int c1,int r1){box(c0,r0,c1,r1,'#');}
 Placed& add(ObjKind k,float c,float r){Placed o;o.kind=k;o.c=c;o.r=r;s.items.push_back(o);return s.items.back();}
 void at(ObjKind k,int c,int r,int tag=0){Placed&o=add(k,float(c)+.5f,float(r)+.5f);o.tag=tag;}
 void door(int tag,int c,int r0,int r1,const DunRun&run){   // 開いていない扉だけ岩にして Door を置く
  if(run.doors&(1u<<tag))return;rock(c,r0,c,r1);Placed&o=add(ObjKind::Door,float(c),float(r0));o.w=1;o.h=float(r1-r0+1);o.tag=tag;}
 void current(int c0,int r0,int c1,int r1,float vx,float vy=0){Placed&o=add(ObjKind::Current,float(c0),float(r0));o.w=float(c1-c0+1);o.h=float(r1-r0+1);o.vx=vx;o.vy=vy;}
 void lift(int c0,int r0,int c1,int r1,float vy,float per,float ph){current(c0,r0,c1,r1,0.f,vy);Placed&o=s.items.back();o.n=1;o.ax=per;o.ay=ph;}   // 昇降機の水流（vy が周期 per・位相 ph で上下に入れ替わる）
 void drift(int c0,int r0,int c1,int r1,float mag,float per,float ph){current(c0,r0,c1,r1,mag,0.f);Placed&o=s.items.back();o.n=2;o.ax=per;o.ay=ph;}   // 重力の切れた区画（流れの向きが周期 per でゆっくり回る）
 void turret(int c,int r,float aim,float amp,float w,float ph,float len){Placed&o=add(ObjKind::Turret,float(c)+.5f,float(r)+.5f);o.ax=aim;o.ay=amp;o.vx=w;o.vy=ph;o.w=len;}   // 防衛の砲台（壁に付く。見張りの光が aim±amp の間を振れる）
 void school(int c,int r,int n,float ax,float ay){Placed&o=add(ObjKind::School,float(c)+.5f,float(r)+.5f);o.n=n;o.ax=ax;o.ay=ay;}
 void crystal(int id,int c,int r){at(ObjKind::Crystal,c,r,id);}   // 泡で灯す結晶（D6）
 void gravity(int c0,int r0,int c1,int r1,float vx,float vy){current(c0,r0,c1,r1,vx,vy);s.items.back().tag=9;}   // 重力の乱れ（D7。浮く向き・流れの強さ。スーツの重力の備えで弱まる）
 void gravityFlip(int c0,int r0,int c1,int r1,float vy,float per,float ph){lift(c0,r0,c1,r1,vy,per,ph);s.items.back().tag=9;}   // 周期で上下が入れ替わる重力
 void shard(int c,int r){add(ObjKind::Shard,float(c)+.5f,float(r)+.5f);}
 void guard(float c,float r,float ax,float ay,float w,float ph,int tag=0){Placed&o=add(ObjKind::Guard,c,r);o.ax=ax;o.ay=ay;o.vx=w;o.vy=ph;o.tag=tag;}   // tag: 番人の種類（0 作業ロボ・1 トロッコ・2 揺れる岩・3 洞の主・4 大きな実験体・5 小さな実験体）
 void beacons(int c0,int r0,int c1,int r1){add(ObjKind::Beacon,float(c0)+.5f,float(r0)+1.f);add(ObjKind::Beacon,float(c1)+.5f,float(r1)+1.f);}   // 空気だまり（どの部屋も 2 つ。床の上のマスを渡す）
 // 左右の端の通り道（隣の部屋と同じ行を開ける）
 void seamL(int r0,int r1){box(0,r0,1,r1);}
 void seamR(int r0,int r1){box(COLS-2,r0,COLS-1,r1);}
};
struct DunHold{Seabed own;};
struct DunBuilder:DunHold,DunOps{DunBuilder():DunHold(),DunOps(own){}};
// ---- D1 遺棄船「白鳥丸」: 船倉（入口）→ コンテナ群（暗い・水流・鍵）→ 機関室（番人・電源）→ 艦橋（宝）。
// 隣の部屋との通り道の行: 船倉→コンテナ 22〜23／コンテナ→機関室 15〜16／機関室→艦橋 13〜14
constexpr int D1_SEAM01_R0=22,D1_SEAM12_R0=15,D1_SEAM23_R0=13;
inline Seabed buildD1Room(int idx,uint64_t seaSeed,const DunRun&run,uint8_t looted){
 DunBuilder B;Seabed&s=B.s;const bool varA=(mix64(seaSeed^0x51a0ULL)&1)!=0;   // 鍵の置き場（コンテナ群の 2 つの縦穴のどちらか）は海ごとに違う
 s.zone=idx;s.layer=4+DUN_D1;s.bio=-1;s.seed=mix64(seaSeed^mix64(uint64_t(idx)+0xd1d1ULL));s.dark=dunDark(DUN_D1,idx);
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
// ---- D2 鳴き洞: 入口の洞（出口の扉・記録・脇の宝箱）→ 鍾乳洞の広間（反響の壁）→ 地底湖（真っ暗・洞の主）→ 崩れた坑道（揺れる岩・トロッコ・巻き上げ機・最奥の宝）。
// 隣の部屋との通り道の行: 洞→広間 22〜23／広間→湖 15〜16／湖→坑道 12〜13
constexpr int D2_SEAM01_R0=22,D2_SEAM12_R0=15,D2_SEAM23_R0=12;
inline Seabed buildD2Room(int idx,uint64_t seaSeed,const DunRun&run,uint8_t looted){
 DunBuilder B;Seabed&s=B.s;(void)seaSeed;
 s.zone=idx;s.layer=4+DUN_D2;s.bio=-1;s.seed=mix64(seaSeed^mix64(uint64_t(idx)+0xd2d2ULL));s.dark=dunDark(DUN_D2,idx);
 const bool lootA=(looted&1)||(run.chests&1),lootB=(looted&2)||(run.chests&2);
 switch(idx){
  case 0:{   // 入口の洞: 丸い天井の洞。東へ下って石筍の坑道へ、脇に高い小部屋（採掘者の荷）
   B.box(5,12,9,12);B.box(4,13,10,13);B.box(3,14,11,14);B.box(2,15,13,16);B.box(2,17,15,25);   // 丸い天井
   B.rock(9,23,10,25);B.rock(12,24,13,25);B.rock(5,24,6,25);                                      // 石筍
   B.box(16,19,22,25);B.rock(18,19,18,21);B.rock(21,19,21,20);                                    // 東へ下る坂と鍾乳石
   B.box(25,12,27,12);B.box(24,13,28,13);B.box(23,14,29,19);                                      // 高い小部屋（丸い天井）
   B.box(23,21,37,24);B.rock(26,21,27,22);B.rock(31,23,32,24);B.rock(34,21,35,22);                // 東の坑道（端の通り道は行 22〜23）
   B.at(ObjKind::DunExit,2,20);B.at(ObjKind::Note,4,16,0);
   if(!lootB)B.at(ObjKind::Chest,28,18,1);                                                         // 小部屋の脇の宝箱（坑道の灯り）。最奥の宝と違って海に 1 回
   B.beacons(14,25,34,24);
   B.shard(4,24);B.shard(8,20);B.shard(12,18);B.shard(19,24);B.shard(26,24);B.shard(28,15);B.shard(36,23);
   B.school(10,19,3,30,8);
   s.start=P(3.5f,20.5f);B.seamR(D2_SEAM01_R0,D2_SEAM01_R0+1);break;}
  case 1:{   // 鍾乳洞の広間: 大きな円天井・石柱・東の端が反響の壁（泡を当てると開く）
   B.box(2,18,36,25);B.box(4,13,34,17);B.box(8,10,30,12);B.box(13,9,25,9);
   B.rock(11,10,12,13);B.rock(19,9,20,12);B.rock(27,10,28,14);B.rock(6,13,7,15);B.rock(31,13,32,16);   // 鍾乳石
   B.rock(8,23,9,25);B.rock(16,21,18,25);B.rock(24,22,26,25);B.rock(33,23,34,25);B.rock(21,15,22,25);   // 石筍と中ほどの石柱（上は通れる）
   B.box(35,15,38,16);
   B.seamL(D2_SEAM01_R0,D2_SEAM01_R0+1);B.seamR(D2_SEAM12_R0,D2_SEAM12_R0+1);
   B.door(2,37,15,16,run);                                                                          // 反響の壁（泡を当てると開く）
   B.at(ObjKind::Note,14,24,1);
   B.beacons(5,25,29,25);
   B.shard(6,24);B.shard(12,20);B.shard(20,24);B.shard(14,12);B.shard(29,16);B.shard(33,21);
   B.school(18,16,3,36,10);
   s.start=P(3.5f,22.5f);break;}
  case 2:{   // 地底湖: 真っ暗な大きな湖。光る魚の群れと、洞の主（目の無い大ナマズ）が回る
   B.box(2,12,37,25);
   B.rock(8,12,9,15);B.rock(20,12,22,14);B.rock(30,12,31,15);                                       // 天井の石柱
   B.rock(12,20,18,25);B.rock(24,18,30,25);                                                         // 島
   B.seamL(D2_SEAM12_R0,D2_SEAM12_R0+1);B.seamR(D2_SEAM23_R0,D2_SEAM23_R0+1);
   B.guard(21.f,16.5f,8.5f*TILE,1.5f*TILE,.5f,0.f,3);                                               // 洞の主: 島の上をゆっくり回る
   B.beacons(3,25,35,25);
   B.shard(16,17);B.shard(26,16);B.shard(21,23);B.shard(5,22);B.shard(35,20);B.shard(34,13);
   B.school(10,17,4,60,16);B.school(26,14,4,60,12);B.school(34,22,3,30,10);
   s.start=P(3.5f,15.5f);break;}
  default:{  // 崩れた坑道: 上の坑道（揺れる岩）→ 縦穴 → 下の坑道（トロッコ・崩れた坑木の扉）→ 奥の宝
   B.box(2,11,36,14);B.box(31,15,34,20);B.box(2,21,37,25);
   B.rock(12,11,14,12);B.rock(27,14,28,14);                                                         // 崩れた天井と瓦礫
   B.rock(10,21,11,22);B.rock(28,21,29,22);B.rock(6,25,7,25);B.rock(14,24,16,25);B.rock(26,25,27,25);
   B.seamL(D2_SEAM23_R0,D2_SEAM23_R0+1);
   B.door(1,22,21,25,run);                                                                          // 崩れた坑木（巻き上げ機で引き上げると開く）
   B.at(ObjKind::Switch,36,14,1);                                                                   // 巻き上げ機
   B.guard(21.f,12.4f,2.5f*TILE,.9f*TILE,1.1f,0.f,2);                                               // 揺れる岩（吊られた落石）
   B.guard(31.f,24.4f,5.5f*TILE,0.f,1.25f,0.f,1);                                                   // 暴走するトロッコ（下の坑道の東）
   if(!lootA)B.at(ObjKind::Chest,4,24,0);
   B.at(ObjKind::Note,8,24,2);
   B.beacons(11,25,24,25);
   B.shard(6,13);B.shard(25,13);B.shard(33,13);B.shard(32,19);B.shard(19,24);B.shard(12,23);B.shard(35,23);
   s.start=P(1.5f,12.5f);break;}
 }
 if(idx==0){s.exit=P(2.5f,20.5f);s.exitCol=2;s.exitRow=20;}
 s.finalize();
 return s;
}
// ---- D3 旧・海洋研究所: 本館ビル（出口の扉・記録・脇の宝箱）→ 実験棟（カードキー・割れた水槽の実験体）→ 水中の連絡管（水流・発電機）→ 沈んだ連絡橋（最奥の宝）。
// 隣の部屋との通り道の行: 本館→実験棟 22〜23／実験棟→連絡管 18〜19／連絡管→橋 18〜19
constexpr int D3_SEAM01_R0=22,D3_SEAM12_R0=18,D3_SEAM23_R0=18;
inline Seabed buildD3Room(int idx,uint64_t seaSeed,const DunRun&run,uint8_t looted){
 DunBuilder B;Seabed&s=B.s;const bool varA=(mix64(seaSeed^0x51a3ULL)&1)!=0;   // カードキーの置き場（実験棟の 2 か所のどちらか）は海ごとに違う
 s.zone=idx;s.layer=4+DUN_D3;s.bio=-1;s.seed=mix64(seaSeed^mix64(uint64_t(idx)+0xd3d3ULL));s.dark=dunDark(DUN_D3,idx);
 const bool lootA=(looted&1)||(run.chests&1),lootB=(looted&2)||(run.chests&2);
 switch(idx){
  case 0:{   // 本館ビル: 1 階のロビー・吹き抜けの階段で 2 階・昇降機の縦穴・東の渡り廊下
   B.box(2,18,20,25);B.box(8,16,9,17);B.box(18,16,19,17);B.box(2,11,24,15);B.box(18,6,19,10);
   B.rock(10,18,10,22);B.rock(14,22,14,25);B.rock(5,24,7,25);B.rock(16,24,17,25);                  // 仕切りと受付の机
   B.rock(12,11,12,13);B.rock(15,13,16,15);                                                         // 2 階の仕切り
   B.box(21,21,37,24);B.rock(26,21,27,22);B.rock(32,24,33,24);
   B.at(ObjKind::DunExit,2,21);B.at(ObjKind::Note,4,14,0);
   if(!lootB)B.at(ObjKind::Chest,23,14,1);                                                         // 2 階の試料の保存庫（脇の宝箱）
   B.beacons(12,25,34,24);
   B.shard(4,22);B.shard(12,19);B.shard(15,24);B.shard(9,13);B.shard(19,8);B.shard(29,22);B.shard(36,23);
   B.school(14,20,3,36,8);
   s.start=P(3.5f,21.5f);B.seamR(D3_SEAM01_R0,D3_SEAM01_R0+1);break;}
  case 1:{   // 実験棟: 実験台と水槽の列。割れた水槽から逃げた実験体が回る。東の端がカードキーの扉
   B.box(2,13,35,25);B.box(36,18,38,19);
   B.rock(6,23,9,25);B.rock(14,22,17,25);B.rock(25,23,28,25);B.rock(31,21,33,25);                  // 実験台
   B.rock(10,13,12,16);B.rock(20,13,23,17);B.rock(29,13,31,16);                                     // 天井から下がる水槽
   B.seamL(D3_SEAM01_R0,D3_SEAM01_R0+1);B.seamR(D3_SEAM12_R0,D3_SEAM12_R0+1);
   B.door(0,37,18,19,run);                                                                          // カードキーの扉
   if(!run.keyTaken)B.at(ObjKind::Key,varA?4:33,varA?24:14,0);
   B.at(ObjKind::Note,3,15,1);
   B.guard(18.5f,19.5f,5.5f*TILE,1.3f*TILE,.9f,0.f,4);                                              // 割れた水槽から逃げた実験体（大）
   B.guard(12.f,19.5f,0.f,1.5f*TILE,1.6f,1.2f,5);                                                   // 小さな実験体（縦に泳ぐ）
   B.beacons(4,25,35,25);
   B.shard(varA?33:4,varA?14:24);B.shard(12,22);B.shard(22,19);B.shard(27,20);B.shard(8,14);B.shard(34,24);
   B.school(21,21,3,36,8);
   s.start=P(1.5f,22.5f);break;}
  case 2:{   // 水中の連絡管: 太い管の中。前半は向かい風・後半は追い風の水流。下の発電機室の盤を押すと、奥の自動扉が開く
   B.box(2,16,37,21);B.box(14,22,22,25);
   B.rock(10,16,10,17);B.rock(28,20,28,21);B.rock(18,16,19,16);                                    // 管の補強材
   B.current(3,16,13,21,-48.f);B.current(24,16,34,21,62.f);
   B.seamL(D3_SEAM12_R0,D3_SEAM12_R0+1);B.seamR(D3_SEAM23_R0,D3_SEAM23_R0+1);
   B.door(1,35,16,21,run);                                                                          // 自動扉（発電機を回すと開く）
   B.at(ObjKind::Switch,16,25,1);                                                                   // 発電機
   B.guard(29.f,18.8f,3.5f*TILE,1.1f*TILE,1.1f,.7f,5);                                              // 管へ入り込んだ実験体
   B.beacons(6,21,30,21);
   B.shard(5,19);B.shard(12,17);B.shard(18,24);B.shard(21,18);B.shard(25,20);B.shard(32,17);
   s.start=P(1.5f,18.5f);break;}
  default:{  // 沈んだ連絡橋: 外の海。折れた橋桁の端に最奥の宝（観測の記録の保管庫）
   B.box(2,6,37,22);B.box(2,18,3,22);
   B.rock(2,23,37,25);B.rock(3,20,10,21);B.rock(14,21,20,22);B.rock(26,19,36,20);B.rock(8,22,9,22);B.rock(12,21,13,22);B.rock(22,22,24,22);
   B.seamL(D3_SEAM23_R0,D3_SEAM23_R0+1);
   if(!lootA)B.at(ObjKind::Chest,33,18,0);
   B.at(ObjKind::Note,6,19,2);
   B.guard(22.f,12.f,8.f*TILE,2.8f*TILE,.6f,0.f,4);                                                 // 外の海を泳ぐ実験体
   B.beacons(16,20,29,18);
   B.shard(6,18);B.shard(17,19);B.shard(30,17);B.shard(12,10);B.shard(26,10);B.shard(35,12);B.shard(22,20);
   B.school(20,8,4,60,16);B.school(8,14,3,40,10);
   s.start=P(1.5f,18.5f);break;}
 }
 if(idx==0){s.exit=P(2.5f,21.5f);s.exitCol=2;s.exitRow=21;}
 s.finalize();
 return s;
}
// ---- D4 星船の格納庫: 格納庫（出口・整備の機械・脇の宝箱）→ 管制塔（重力の切れた縦穴・電力の盤・星船の扉）→ 発着台（昇降機・砲台）→ 小型艇の残骸（最奥の宝）。
// 隣の部屋との通り道の行: 格納庫→管制塔 22〜23／管制塔→発着台 22〜23／発着台→残骸 18〜19
constexpr int D4_SEAM01_R0=22,D4_SEAM12_R0=22,D4_SEAM23_R0=18;
inline Seabed buildD4Room(int idx,uint64_t seaSeed,const DunRun&run,uint8_t looted){
 DunBuilder B;Seabed&s=B.s;
 s.zone=idx;s.layer=4+DUN_D4;s.bio=-1;s.seed=mix64(seaSeed^mix64(uint64_t(idx)+0xd4d4ULL));s.dark=dunDark(DUN_D4,idx);
 const bool lootA=(looted&1)||(run.chests&1),lootB=(looted&2)||(run.chests&2);
 switch(idx){
  case 0:{   // 格納庫: 大きな広間。中ほどに駐機した小型艇、天井から下がる支柱、上の整備用の通路（脇の宝箱）。整備の機械が広間の中ほどを往復する
   B.box(2,10,37,25);B.rock(15,22,25,25);B.rock(17,20,23,21);                                       // 駐機した小型艇（胴と操縦席）
   B.rock(8,10,9,15);B.rock(22,10,23,14);B.rock(5,16,13,16);B.rock(26,16,35,16);                    // 支柱と整備用の通路（2 本）
   B.at(ObjKind::DunExit,2,22);B.at(ObjKind::Note,5,25,0);
   if(!lootB)B.at(ObjKind::Chest,30,15,1);                                                         // 右の通路の脇の宝箱（星船の推進器の部品）。最奥の宝と違って海に 1 回
   B.guard(20.5f,18.5f,9.f*TILE,1.3f*TILE,.7f,0.f,6);                                              // 整備の機械: 小型艇の上を往復する
   B.beacons(12,25,34,25);
   B.shard(4,23);B.shard(10,24);B.shard(28,24);B.shard(35,24);B.shard(7,14);B.shard(20,12);B.shard(33,13);B.shard(14,19);
   B.school(20,13,3,40,10);
   s.start=P(3.5f,22.5f);B.seamR(D4_SEAM01_R0,D4_SEAM01_R0+1);break;}
  case 1:{   // 管制塔: 下の通路と、上の管制室へ立ち上がる縦穴。縦穴の中は重力が切れていて、泡も体もゆっくり漂う。電力の盤を入れると、東の星船の扉が開く
   B.box(2,19,36,25);B.box(37,22,37,23);B.box(10,4,20,25);B.box(10,4,28,8);
   B.rock(10,11,15,11);B.rock(15,16,20,16);B.rock(24,23,26,25);B.rock(30,22,32,25);               // 塔の床板（縦穴は互い違いに抜ける）と通路の障害物
   B.seamL(D4_SEAM01_R0,D4_SEAM01_R0+1);B.seamR(D4_SEAM12_R0,D4_SEAM12_R0+1);
   B.door(1,37,22,23,run);                                                                         // 星船の扉（電力の盤を入れると開く）
   B.at(ObjKind::Switch,26,8,1);B.at(ObjKind::Note,23,8,1);                                        // 電力の盤（回路をつなぐ）と管制の記録
   B.drift(11,5,19,14,26.f,8.f,0.f);                                                               // 重力の切れた区画
   B.guard(18.5f,12.5f,0.f,3.2f*TILE,.9f,0.f,6);                                                   // 整備の機械: 縦穴を上下に
   B.beacons(4,25,34,25);
   B.shard(6,23);B.shard(14,24);B.shard(28,21);B.shard(35,24);B.shard(13,6);B.shard(26,6);B.shard(18,19);B.shard(12,14);
   s.start=P(3.5f,22.5f);break;}
  case 2:{   // 発着台: 外の海に出た大きな台。中ほどに塔の壁、その左右に昇降機の水流（交互に上下する）。壁の上を越えると砲台の見張りの光が振れている
   B.box(2,6,37,23);B.rock(6,20,14,23);B.rock(24,12,27,23);B.rock(34,20,37,23);                    // 台・塔の壁・右の低い段
   B.seamL(D4_SEAM12_R0,D4_SEAM12_R0+1);B.seamR(D4_SEAM23_R0,D4_SEAM23_R0+1);
   B.lift(20,7,22,23,-80.f,6.f,0.f);B.lift(29,7,31,23,-80.f,6.f,3.1416f);                           // 昇降機の水流（左右で逆の向き）
   B.turret(25,11,-1.5708f,1.35f,1.1f,0.f,9.f);B.turret(35,6,1.5708f,1.0f,.9f,1.8f,10.f);          // 防衛の砲台: 塔の壁の上と、右上の天井
   B.guard(10.5f,15.5f,5.5f*TILE,2.2f*TILE,.7f,1.f,6);                                             // 整備の機械: 台の上を回る
   B.beacons(3,23,33,23);
   B.shard(10,19);B.shard(17,14);B.shard(21,10);B.shard(30,9);B.shard(33,17);B.shard(25,8);B.shard(4,12);
   B.school(12,10,4,60,16);B.school(30,14,3,40,10);
   s.start=P(1.5f,22.5f);break;}
  default:{  // 小型艇の残骸: 折れた小型艇の船体。後ろ（東）が裂けていて、船内に最奥の宝。屋根の上を整備の機械が回る
   B.box(2,8,37,25);B.rock(12,15,30,16);B.rock(12,17,13,22);B.rock(12,23,31,25);                    // 船体の屋根・機首の壁・床
   B.rock(5,23,8,25);B.rock(34,22,36,25);                                                          // 散らばった破片
   B.seamL(D4_SEAM23_R0,D4_SEAM23_R0+1);
   if(!lootA)B.at(ObjKind::Chest,16,22,0);
   B.at(ObjKind::Note,6,22,2);
   B.guard(22.f,11.5f,7.f*TILE,1.5f*TILE,.65f,0.f,6);
   B.beacons(10,25,32,25);
   B.shard(5,20);B.shard(20,20);B.shard(26,19);B.shard(33,12);B.shard(8,12);B.shard(22,21);B.shard(35,18);
   B.school(18,11,4,60,12);
   s.start=P(1.5f,18.5f);break;}
 }
 if(idx==0){s.exit=P(2.5f,22.5f);s.exitCol=2;s.exitRow=22;}
 s.finalize();
 return s;
}
// ---- D5 冬眠区画: カプセルの廊下（出口・暖房の弁・凍った扉）→ 冷凍機の部屋（冷凍の霧・向かい風の水流・冷凍機の停止盤）→ 医務室（最奥の宝）。
// 隣の部屋との通り道の行: 廊下→冷凍機 22〜23／冷凍機→医務室 18〜19
constexpr int D5_SEAM01_R0=22,D5_SEAM12_R0=18;
inline Seabed buildD5Room(int idx,uint64_t seaSeed,const DunRun&run,uint8_t looted){
 DunBuilder B;Seabed&s=B.s;
 if(idx>2)idx=2;
 s.zone=idx;s.layer=4+DUN_D5;s.bio=-1;s.seed=mix64(seaSeed^mix64(uint64_t(idx)+0xd5d5ULL));s.dark=dunDark(DUN_D5,idx);
 const bool lootA=(looted&1)||(run.chests&1),lootB=(looted&2)||(run.chests&2);
 const bool frozen=!(run.doors&8);   // 冷凍機が動いている間は水が冷え切っていて、向かい風が吹く（止めると緩やかな追い風）
 switch(idx){
  case 0:{   // カプセルの廊下: 天井側にカプセルの区画が並ぶ長い廊下。奥は凍った扉。上の小部屋に暖房の弁と脇の宝箱。目覚めかけたカプセルから小さな生き物が出てくる
   B.box(2,19,37,25);B.box(5,15,8,18);B.box(12,15,15,18);B.box(19,15,22,18);B.box(26,15,29,18);   // 廊下とカプセルの区画
   B.box(32,11,37,16);B.box(33,17,34,18);                                                          // 暖房の弁の小部屋とそこへの縦穴
   B.rock(10,24,11,25);B.rock(24,23,25,25);B.rock(31,24,33,25);
   B.door(1,37,22,23,run);                                                                         // 凍った扉（暖房の弁を開けて熱で溶かす）
   B.at(ObjKind::DunExit,2,22);B.at(ObjKind::Note,4,25,0);
   B.at(ObjKind::Switch,36,16,1);
   if(!lootB)B.at(ObjKind::Chest,32,16,1);                                                         // 小部屋の脇の宝箱（生体ゲル）
   B.guard(20.5f,16.8f,2.2f*TILE,.7f*TILE,1.1f,.4f,7);                                             // 目覚めかけのカプセルから出てきた小さな生き物
   B.beacons(6,25,30,25);
   B.shard(4,23);B.shard(8,22);B.shard(13,21);B.shard(17,24);B.shard(27,21);B.shard(35,24);B.shard(6,16);B.shard(35,12);B.school(15,21,3,36,8);
   s.start=P(3.5f,22.5f);B.seamR(D5_SEAM01_R0,D5_SEAM01_R0+1);break;}
  case 1:{   // 冷凍機の部屋: 冷却管の太い柱が並ぶ霧の広間。冷凍機が動いている間は冷たい水が西へ流れていて進みにくい。入口の近くの停止盤を押すと、流れが追い風に変わる
   B.box(2,14,37,25);B.rock(10,14,11,19);B.rock(18,20,19,25);B.rock(26,14,27,19);B.rock(32,21,33,25);B.rock(5,24,7,25);   // 冷却管の柱と停止盤の台
   B.seamL(D5_SEAM01_R0,D5_SEAM01_R0+1);B.seamR(D5_SEAM12_R0,D5_SEAM12_R0+1);
   B.current(3,14,36,25,frozen?-44.f:30.f,0.f);s.items.back().tag=7;                              // 冷凍機の流れ（tag 7＝冷凍機につながる水流。停止すると向きが変わる）
   B.at(ObjKind::Switch,6,23,2);B.at(ObjKind::Note,35,25,1);
   B.guard(22.f,17.f,6.f*TILE,2.f*TILE,.8f,.5f,7);                                                 // 凍ったカプセルから抜け出した小さな生き物
   B.beacons(9,25,30,25);
   B.shard(4,21);B.shard(14,22);B.shard(22,16);B.shard(30,22);B.shard(35,17);B.shard(13,16);B.shard(23,23);
   B.school(24,18,3,50,12);
   s.start=P(1.5f,22.5f);break;}
  default:{  // 医務室: 眠ったままの乗員のカプセルと診察台。奥に最奥の宝。目覚めた異星の生き物が広間を回る
   B.box(2,10,37,25);B.rock(6,23,10,25);B.rock(14,23,18,25);B.rock(22,23,26,25);B.rock(4,10,36,11);
   B.seamL(D5_SEAM12_R0,D5_SEAM12_R0+1);
   if(!lootA)B.at(ObjKind::Chest,34,25,0);
   B.at(ObjKind::Note,4,25,2);
   B.guard(21.f,16.f,8.f*TILE,2.2f*TILE,.5f,0.f,8);
   B.beacons(12,25,30,25);
   B.shard(5,19);B.shard(12,21);B.shard(20,20);B.shard(28,19);B.shard(33,14);B.shard(8,14);B.shard(24,13);
   B.school(18,14,3,60,12);
   s.start=P(1.5f,18.5f);break;}
 }
 if(idx==0){s.exit=P(2.5f,22.5f);s.exitCol=2;s.exitRow=22;}
 s.finalize();
 return s;
}
#include "dungeon_d678.hpp"
inline Seabed buildDunRoom(int id,int idx,uint64_t seaSeed,const DunRun&run,uint8_t looted=0){return id==DUN_D8?buildD8Room(idx,seaSeed,run,looted):id==DUN_D7?buildD7Room(idx,seaSeed,run,looted):id==DUN_D6?buildD6Room(idx,seaSeed,run,looted):id==DUN_D5?buildD5Room(idx,seaSeed,run,looted):id==DUN_D4?buildD4Room(idx,seaSeed,run,looted):id==DUN_D2?buildD2Room(idx,seaSeed,run,looted):id==DUN_D3?buildD3Room(idx,seaSeed,run,looted):buildD1Room(idx,seaSeed,run,looted);}   // looted: この海で取った宝箱（bit=Chest の tag）
// 部屋の中の座標（絶対ではなく部屋の中。px）から、番人の位置（時刻 t）
inline Pt guardPos(const Placed&g,float t,float roomX){
 const float a=t*g.vx+g.vy;return {roomX+g.c*TILE+g.ax*std::sin(a),g.r*TILE+g.ay*std::sin(a*(g.ax>0?1.f:1.f)+1.5708f)};
}
}
