// 新しい潜水（泡で包む遊び）の決まり。ブラウザの試作 design/docs/redesign/v3/proto/index.html の createGame() の移植。
// 数値は T の表（試作と同じ）。Arduino・M5 に依存せず、firmware と host の試験・描画で同じコードが動く。
// 操作は B だけ: タップ＝そこへ自動で泳ぐ（魚をタップ＝狙って泡）／引いて離す＝その向きへ泡／長押し＝ため／2 回タップ＝ひと蹴りダッシュ。
// 世界は 40x28 マス（1 マス 48px。上の 15 行＋3 行は開けた水・下が海底。seabed.hpp）。潜水士は画面の中央に固定で、世界が動く。画面は 320x240 の座標で入力を受ける。
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <utility>
#include <vector>
#include "seabed.hpp"
#include "rig.hpp"
#include "darkness.hpp"
namespace dive3 {
constexpr int SW=320,SH=240;
constexpr float WW=COLS*TILE,WH=ROWS*TILE;
// いま使う海底（Game が作る・更新・描くたびに自分のものへ向ける）。無ければ手描きの地図。solid() などの道具はここを引く。
// 連なりの海（12 区）では、いまの区 a と、近づいている隣の区 b（あれば）を持つ。座標は海の左端からの絶対座標（列は区の番号×COLS から）。ca・cb は各区の左端の絶対の列。zones は海の区の数（単独の地図は 1）
struct World{const Seabed*a=nullptr,*b=nullptr;int ca=0,cb=0,zones=1;};
inline World& world(){static World w;return w;}
inline const Seabed*& activeSeabed(){return world().a;}
inline const Seabed& seabedNow(){const Seabed*p=world().a;return p?*p:handmade();}
inline void useSeabed(const Seabed&s,int colA=0,const Seabed*nb=nullptr,int colB=0,int zones=1){world()=World{&s,nb,colA,colB,zones};}
inline bool solid(int c,int r){
 if(r<0||r>=ROWS)return true;
 const World&w=world();const int la=c-w.ca;
 if(unsigned(la)<unsigned(COLS))return seabedNow().solid(la,r);
 if(w.b){const int lb=c-w.cb;if(unsigned(lb)<unsigned(COLS))return w.b->solid(lb,r);}
 return true;
}
inline bool solidAt(float x,float y){return solid(int(std::floor(x/TILE)),int(std::floor(y/TILE)));}
inline float hyp(float a,float b){return std::sqrt(a*a+b*b);}
inline float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
// 調整する数字（EXPERIENCE.md §9 の表。試作の T と同じ）。A 操作だけの値は持たない
struct Tune{
 float swim=78,accel=9,dash=190,dashDecay=3.6f,dashCost=2,dashCool=0.45f;
 float range=118,shot=330,cost[4]={0,1.5f,4,7},reach[4]={0,170,190,210},cool[4]={0,0.24f,0.38f,0.5f},assist=0.2f;
 float btnHold=0.3f,holdB=0.25f,dragB=10,area[4]={0,0,30,44},ringR[4]={0,11,18,27};
 float tapMs=0.18f,lvAt[4]={0,0,0.45f,0.95f},perfectWin=0.32f,overcharge=1.75f,autoCharge[4]={0,0,0.2f,0.45f};
 float airMax=180,drain=0.7f,starDrain=1.35f,beaconAir=40,homePad=0.05f,homeMargin=4,depthDrain=0.8f;int cap=8;float cargoSlow=0.025f;   // airMax は装備なしのボンベ（rig.hpp の effects が空気筒で増やす）。homePad: 帰還ラインの手前の知らせ（容量の割合）
 float chainWin=3.5f,hitstop[4]={0,0.05f,0.075f,0.13f},wrapT=0.26f,flyT=0.34f,returnSpeed=1.25f;
};
inline const Tune T{};
enum Kind:uint8_t{Aji=0,Ika=1,Tako=2,Star=3};   // game.hpp の kind（AJI・TAI・TAKO・STAR）と同じ番号。TAI の絵は ika
struct Spec{int size,slots,value;float r;};
inline const Spec SP[4]={{1,1,30,10},{2,2,90,12},{2,2,120,13},{3,3,400,16}};
inline Pt exitP(){Pt e=seabedNow().exit;e.x+=float(world().ca)*TILE;return e;}   // いまの区の出口（絶対の座標）。連なりの海で出口がある区は Game::homeExit
// 連鎖の数（1..6。6 以上は 6）に応じた音の名前
inline const char* const CHAIN_SFX[6]={"chain_1","chain_2","chain_3","chain_4","chain_5","chain_6"};
// 音楽の帯（海図の色分けと同じ: 浅瀬 = 開けた水と海底の上 5 行・岩礁 = 次の 4 行・深み = それより下・星船 = 深みの右（海図の霧の領域）。0..3）
inline constexpr float deepY(){return float((SEA_OFF+8)*TILE);}   // 深場（海底の下の方）の始まりの y。絵の色分け・音楽に使う
inline int bgmBand(float x,float y){int r=int(std::floor(y/TILE))-SEA_OFF,c=int(std::floor(x/TILE));return r<5?0:r<9?1:c>20?3:2;}   // 行は海底（下の 13 行）の行で見る。開けた水は浅瀬
struct Rng{
 uint32_t a;explicit Rng(uint32_t s=1):a(s){}
 float operator()(){a+=0x6D2B79F5u;uint32_t t=(a^(a>>15))*(1u|a);t=(t+((t^(t>>7))*(61u|t)))^t;return float((t^(t>>14)))/4294967296.f;}
};
// ---- 地形の道具（出口からの距離の場・見通し・近い空き・経路）
// 距離の場: 種（セルと初めの道のり）から 8 方向へ。斜めの抜けは、両隣が空きのときだけ。W×H の格子（isSolid は格子の中の座標）
template<class FT,class SOL> inline void relaxField(FT&f,int W,int H,SOL isSolid,const std::vector<std::pair<int,float>>&seeds){
 f.d.fill(-1);static std::vector<uint16_t> q;q.clear();
 for(auto&sd:seeds)if(f.d[size_t(sd.first)]<0||sd.second<f.d[size_t(sd.first)]){f.d[size_t(sd.first)]=sd.second;q.push_back(uint16_t(sd.first));}
 static const int DC[8]={1,-1,0,0,1,1,-1,-1},DR[8]={0,0,1,-1,1,-1,1,-1};
 for(size_t h=0;h<q.size();h++){
  int c=q[h]%W,r=q[h]/W;float base=f.d[size_t(r*W+c)];
  for(int k=0;k<8;k++){
   int dc=DC[k],dr=DR[k],nc=c+dc,nr=r+dr;
   if(nc<0||nr<0||nc>=W||nr>=H)continue;
   if(isSolid(nc,nr)||(dc&&dr&&(isSolid(c+dc,r)||isSolid(c,r+dr))))continue;
   float nd=base+(dc&&dr?68.f:48.f);int i=nr*W+nc;
   if(f.d[size_t(i)]<0||nd<f.d[size_t(i)]-0.1f){f.d[size_t(i)]=nd;q.push_back(uint16_t(i));}
  }
 }
}
// 帰還の場: この区の中の、出口（この区に出口があれば）と、出口側の端（edgeCol。隣の区を通った道のりが edgeCost）までの道のり。区の中だけ（隣の区の岩は見ない）
inline const Field& fieldOf(const Seabed&z){
 if(!z.exitOk){
  std::vector<std::pair<int,float>> sd;
  if(z.homeHere)sd.push_back({z.exitRow*COLS+int(std::floor(z.exit.x/TILE)),z.exitCost});
  if(z.edgeCol>=0)for(int r=0;r<ROWS;r++)if(z.edgeCost[size_t(r)]>=0&&!z.solid(z.edgeCol,r))sd.push_back({r*COLS+z.edgeCol,z.edgeCost[size_t(r)]});
  relaxField(z.exitF,COLS,ROWS,[&](int c,int r){return z.solid(c,r);},sd);z.exitOk=true;
 }
 return z.exitF;
}
inline const Field& exitField(){return fieldOf(seabedNow());}
// 経路の探索は、いまの区と近い隣の区をまたぐ 2 区ぶんの窓（WCOLS 列）で行う
constexpr int WCOLS=COLS*2;
struct Field2{std::array<float,size_t(WCOLS)*ROWS> d;};
inline int windowOrigin(){const World&w=world();return w.b?std::min(w.ca,w.cb):w.ca;}
inline bool clearBox(float x,float y,float h){return !solidAt(x-h,y-h)&&!solidAt(x+h,y-h)&&!solidAt(x-h,y+h)&&!solidAt(x+h,y+h);}
inline bool los(float ax,float ay,float bx,float by,float h=7){
 int n=int(std::ceil(hyp(bx-ax,by-ay)/8));
 for(int i=0;i<=n;i++){float t=n?float(i)/n:0;if(!clearBox(ax+(bx-ax)*t,ay+(by-ay)*t,h))return false;}
 return true;
}
inline Pt nearestOpen(float x,float y){
 x=clampf(x,12,float(world().zones)*WW-12);y=clampf(y,12,WH-12);int c=int(std::floor(x/TILE)),r=int(std::floor(y/TILE));
 if(solid(c,r)){
  Pt best{x,y};float bd=1e9f;const int c0=windowOrigin();
  for(int rr=0;rr<ROWS;rr++)for(int cc=c0;cc<c0+WCOLS;cc++)if(!solid(cc,rr)){
   float px=clampf(x,cc*TILE+12.f,cc*TILE+36.f),py=clampf(y,rr*TILE+12.f,rr*TILE+36.f),dd=hyp(px-x,py-y);
   if(dd<bd){bd=dd;best={px,py};}}
  return best;
 }
 if(solid(c-1,r))x=std::max(x,c*TILE+11.f);if(solid(c+1,r))x=std::min(x,c*TILE+37.f);
 if(solid(c,r-1))y=std::max(y,r*TILE+11.f);if(solid(c,r+1))y=std::min(y,r*TILE+37.f);
 return {x,y};
}
inline std::vector<Pt> findPath(float ax,float ay,float bx,float by){
 if(los(ax,ay,bx,by,9))return {{bx,by}};
 const int c0=windowOrigin();
 int sc=int(std::floor(ax/TILE))-c0,sr=int(std::floor(ay/TILE)),tc=int(std::floor(bx/TILE))-c0,tr=int(std::floor(by/TILE));
 if(sc<0||sc>=WCOLS||tc<0||tc>=WCOLS||sr<0||sr>=ROWS||tr<0||tr>=ROWS)return {{ax,ay}};
 static Field2 f;relaxField(f,WCOLS,ROWS,[&](int c,int r){return solid(c0+c,r);},{{tr*WCOLS+tc,0.f}});
 if(f.d[size_t(sr*WCOLS+sc)]<0)return {{ax,ay}};
 std::vector<Pt> path;int c=sc,r=sr,guard=400;
 static const int DC[8]={1,-1,0,0,1,1,-1,-1},DR[8]={0,0,1,-1,1,-1,1,-1};
 while((c!=tc||r!=tr)&&guard--){
  int bc=-1,br=-1;float bd=f.d[size_t(r*WCOLS+c)];
  for(int k=0;k<8;k++){int dc=DC[k],dr=DR[k],nc=c+dc,nr=r+dr;
   if(nc<0||nr<0||nc>=WCOLS||nr>=ROWS)continue;
   if(solid(c0+nc,nr)||(dc&&dr&&(solid(c0+c+dc,r)||solid(c0+c,r+dr))))continue;
   float v=f.d[size_t(nr*WCOLS+nc)];if(v>=0&&v<bd){bd=v;bc=nc;br=nr;}}
  if(bc<0)break;c=bc;r=br;path.push_back({(c0+c)*TILE+24.f,r*TILE+24.f});
 }
 path.push_back({bx,by});return path;
}
// ---- 状態の型
// 防衛の砲台の見張りの光: 向き（rad）と当たりの半角。光は砲台から長さ w マスまで届き、遠いほど少し幅が広い（絵と同じ式）
inline float turretAim(const Placed&t,float tm){return t.ax+t.ay*std::sin(tm*t.vx+t.vy);}
inline float turretHalf(float L){return .13f+L*.00028f;}
enum class State:uint8_t{Dive,Surface,Rescue,Result,Auto};   // Auto: 空気が 0 になって自動帰還装置が働いている間（推進器で出口へ引き上げる）
enum class FS:uint8_t{Swim,Idle,Windup,Jet,Tired,Out,Scare,Hidden,Wrap,Fly,Gone};
struct School{float hx,hy,cx,cy,ax,ay,ph,scare;float flow=0,x0=0,x1=0;int zone=0;};   // flow: 流れに乗る群れ（風雨）の流れる速さ(px/s)・折り返す範囲 x0..x1
struct Fish{
 Kind kind=Aji;int school=-1,i=0,n=0;float x=0,y=0,vx=0,vy=0;int face=1;FS state=FS::Swim;float st=0,anim=0;
 float turn=0;bool alert=false;float hx=0,hy=0,cx=0,cy=0,out=0,warn=0,ph=0;bool ghost=false;float ghostIn=1;
 bool wrapped=false;int lv=1;bool perfect=false,sneak=false;int multi=0;int val=0;float fx=0,fy=0;int zone=0;
 bool ally=false,seen=true;int amt=1;uint8_t src=0;   // 仲間・爆発・爆雷が捕まえるとき: amt=その魚 1 匹が数える数 n・src=0 潜水士 1 艇 2 爆発 3 爆雷・seen=潜水士の画面に映っていたか（図鑑に載るのは映った魚だけ）
 uint8_t sp=0;   // 魚の種（species.hpp の番号）。連なりの海ではバイオームの表から（biomes.hpp）。単独の地図は kind と同じ番号
};
struct Shard{float x,y;bool got;float t,pull;int zone=0;};
struct Beacon{float x,y;bool on;float t;int zone=0;int slot=0;};   // 空気の灯標（各区に 2 つ）
struct Lamp{float x,y;bool on;float t;int zone=0;};      // 星灯標（区 3・6・9）。灯すと海に記録され、次の潜水の出発点にできる
enum class Ev:uint8_t{Sfx,Bgm,Low,Restart};
struct Event{Ev t;const char* n;float v,rate;bool on;};
enum class PK:uint8_t{Bub,Spark,Ring,Ink,Pop};   // Pop: 泡が弾ける絵（r=0..2 が小・中・大。決まりには関わらない見た目だけの粒）
struct Part{PK k;float x,y,vx,vy,life,max;char col;float r,r0,r1;};
enum Lab:uint8_t{L_NONE=0,L_full,L_matome,L_small,L_miss,L_pittari,L_fuiuchi,L_hoshi,L_rensa,L_kakushi,L_air,L_deta,L_COUNT};
struct Pop{Lab label;float x,y,t,max;bool hasNum;int num;const char* pre;char col;bool big,screen;float sx,sy;char txt[14]{};};   // txt: 大きな数の短い字（"1.2K" など。あれば num の代わり）
struct PopOpt{float max=1;bool hasNum=false;int num=0;const char* pre=nullptr;char col='w';bool big=false;};
struct Cargo{Kind kind;int val;bool perfect,sneak;uint8_t sp=255;int n=1;bool dex=true;uint8_t src=0;};   // sp: 魚の種（255=kind の番号）。n: この 1 枠が数える魚の数（仲間・爆発・爆雷は束＝n 匹ぶん。val は束の合計）・dex: 図鑑に載せるか（潜水士に映った魚だけ）・src: 0 潜水士 1 艇 2 爆発 3 爆雷
// ---- 仲間の艇・爆雷・群れの塊（WORLD_PLAN 4c）。動きの表は下の ALLY_*。艇は空気を使わず、帰還ラインにも関わらない
struct Ally{float x=0,y=0,vx=0,vy=0;uint8_t type=0;int face=1;float cool=0,anim=0,beam=0,drop=0,stuck=0,wpT=0,wx=0,wy=0,px=0,py=0,sx=0,sy=0;int mode=0,dir=1;bool ready=false;};   // 艇 1 隻。mode: 動きの段（艇ごとに意味が違う）
struct Mine{float x,y,vx,vy,t;float fuse=-1;int chain=0;bool big=false;};   // 爆雷。fuse>=0 の間は導火中（0 で爆発）・chain=連鎖の何番目か
struct Clump{float x,y,t,max;uint64_t n;Kind kind;};   // 群れの塊の数字（見た目だけ）。n=数えた魚の数（群れ倍率込み）
// 艇の種類ごとの表: 速さ(px/s)・探す範囲(px)・次の捕まえるまでの間(s)・1 回に捕まえる匹の束の数
inline constexpr float ALLY_SPD[AllyTypes]={64,82,60,150,40,92},ALLY_RNG[AllyTypes]={140,84,130,50,110,150},ALLY_CD[AllyTypes]={1.5f,.32f,1.4f,.35f,.4f,2.4f};
inline constexpr int ALLY_TAKE[AllyTypes]={1,4,2,3,2,6};
inline uint64_t satMul64(uint64_t a,uint64_t b){return a&&b>~uint64_t(0)/a?~uint64_t(0):a*b;}
// 数の短い字（999・1.2K・45M…）。出力は n 字まで
inline void fmtCount(uint64_t v,char*o,size_t n){
 static const char U[]=" KMBTQ";int u=0;double x=double(v);
 if(v<10000){snprintf(o,n,"%u",unsigned(v));return;}
 while(x>=1000&&u<5){x/=1000;++u;}
 if(x<10)snprintf(o,n,"%.1f%c",x,U[u]);else snprintf(o,n,"%.0f%c",x,U[u]);
}
struct Released{Kind kind;float t;int i;};
struct Ripple{float x,y,t;};
enum class AimMode:uint8_t{Hold,Auto,Manual};
struct Aim{Fish* f=nullptr;AimMode mode=AimMode::Hold;float t=0;int level=1;bool released=false,perfect=false;float wait=0;bool free=false;float dx=0,dy=0;};
enum class PtrKind:uint8_t{Undecided,Lock,Charge,Btn};
struct Ptr{bool on=false;float sx=0,sy=0,x0=0,y0=0,t0=0;PtrKind kind=PtrKind::Undecided;float moved=0;Fish* fish=nullptr;};
struct Shot{float x,y,vx,vy;Fish* f;int level;bool manual,perfect;float t,life;bool lost=false,dodged=false,sneak=false,dead=false;Fish* hit=nullptr;int bounces=0;};
struct Diver{float x=0,y=0,vx=0,vy=0,bx=0,by=0;int face=1;float tilt=0;std::vector<Pt> path;bool hasTgt=false;Pt tgt;float repath=0;
 bool aimOn=false;Aim aim;float fireT=0,bumpT=0,dashCool=0,anim=0,still=0,cool=0,speed=0;
 bool queuedOn=false;float qdx=0,qdy=0;int qlevel=1;bool qperfect=false;};
struct Stats{float firstCatch=-1;std::vector<float> catches;int taps=0,btnTaps=0;};
struct Result{int n[4]{},val[4]{};int score=0,shards=0,bestChain=0;float time=0;int perfects=0,sneaks=0,bestMulti=0;bool rescued=false;int stars=0;bool autoReturned=false;int autoKept=0,autoLost=0,repair=0;};   // autoReturned: 自動帰還で帰った（持ち帰った数・手放した数・修理代）
constexpr float BTN_X=258,BTN_Y=182,BTN_W=58,BTN_H=54;   // 右下の浮上ボタン（画面座標）
// 機種ごとの「決まりの画面」: 決まりが見る画面の大きさ・浮上ボタン・かご（魚が飛ぶ先）・売値の印の位置。
// 決まりの数字（速さ・距離・泡）は画面の画素で測る世界の座標なので、機種によらず同じ。変わるのは、カメラが見せる世界の広さと、画面の上の物の置き場所だけ。
// CoreS3: 320x240。StopWatch（丸い 466x466）: 素材をそのまま（1 倍）で見せ、決まりは 466x466 の画面を見る（円の外は物理的に無い画素。指は半径 217 の内側だけ）。
struct ViewSpec{int w,h;float bx,by,bw,bh;float basketX,basketY;float coinX,coinY;};
inline constexpr ViewSpec VIEW_CORE{SW,SH,BTN_X,BTN_Y,BTN_W,BTN_H,268,14,250,30};
inline constexpr ViewSpec VIEW_ROUND{466,466,203,400,60,40,416,119,300,50};
// StopWatch の画質「中・軽」（2026-12-13 利用者「CoreS3 相当にしてほしい」）: 世界を 311x311 で描いて 1.5 倍に広げる。決まりの画面は VIEW_ROUND の 2/3（ボタン・かご・売値の印は丸い面の同じ場所）
inline constexpr ViewSpec VIEW_ROUND_C3{311,311,203/1.5f,400/1.5f,60/1.5f,40/1.5f,416/1.5f,119/1.5f,300/1.5f,50/1.5f};
// ダンジョンへ入る条件（WORLD_PLAN 4）。足りない物の bit を返す（0=入れる）。D4 星船の格納庫はライト 2 段・D7 落ちた軌道塔は推進 2 段・D8 核への回廊は防衛の盾と姿勢制御（スーツの鍵）と嵐の日
// 段は装備の段にスキル・スーツの補正を足した値（Effects）で見る＝ライト 2 段は半径 124px 以上・推進 2 段は泳ぎ 1.10 倍以上
inline int dunNeed(int id,const Effects&fx,bool storm){
 int n=0;if(id==DUN_D4&&fx.lightR<123.9f)n|=NEED_LIGHT;if(id==DUN_D7&&fx.swimMul<1.0999f)n|=NEED_THRUST;
 if(id==DUN_D8){if(!fx.shield)n|=NEED_SHIELD;if(!fx.posture)n|=NEED_POSTURE;if(!storm)n|=NEED_STORM;}
 return n;
}
// 連なりの海（12 区）の指定。seed=海のシード・home=この潜水の出発の区（0=港・2/5/8=星灯標）・lit=すでに灯っている星灯標の区のビット。home が帰還の出口のある区（港の出口か、灯標の浮上口）
struct SeaSpec{uint64_t seed=0;int home=0;uint16_t lit=0;uint16_t looted=0;uint8_t costume=255;};   // looted: この海で取った宝箱（bit=dunId*2+Chest の tag。スペシャルダンジョンの宝は海に 1 回）
class Game{
public:
 State state=State::Dive;float time=0,real=0,freeze=0,shake=0,flash=0;
 float air=T.airMax,need=0;int warn=0;std::vector<Cargo> cargo;int pending=0,score=0,shardCount=0;
 int chain=0;float chainT=0;int bestChain=0,perfects=0,sneaks=0,bestMulti=0,shots=0,misses=0;
 bool returning=false,secretFound=false,rescued=false;int cap=T.cap;
 Effects fx;   // 装備の効果（潜る時に決める。rig.hpp）
 bool autoReturned=false;int autoKept=0,autoLost=0,repair=0;float homeDx=0,homeDy=1,homeDist=0;   // 自動帰還の結果・出口へ向かう向きと道のり(px)
 std::vector<Released> released;std::vector<Event> events;std::vector<Part> parts;std::vector<Pop> pops;std::vector<Shot> shotsLive;std::vector<Ripple> ripples;
 ViewSpec vs=VIEW_CORE;   // 見せる画面（setView で変える）
 struct Key{bool on=false,used=false;float t0=0;};Key ka,kb;   // 実機のボタン A・B（StopWatch）
 Pt cam;float basketBump=0,fillT=0,overT=0;   // fillT: かごへ入った直後の「埋まる光」／overT: 一杯で入らなかった直後の「あふれる」札（どちらも見た目だけ）
 Ptr ptr;bool lastTapOn=false;float lastTapT=0,lastTapSx=0,lastTapSy=0;float shardT=0;int shardStreak=0;float endT=0;
 std::vector<Ally> allies;std::vector<Mine> mines;std::vector<Clump> clumps;   // 仲間の艇・爆雷・群れの塊の数字
 uint64_t byDiver=0,byAlly=0,byBlast=0,byMine=0;int blasts=0,bestMineChain=0;   // 取った数（画面の魚の数。群れ倍率は掛けない）を取り手ごとに・爆発の回数・爆雷の連鎖の最大
 double shownCount=0;float countBump=0;   // 取った数の見せ方（勢いよく増える字）
 Stats stats;Diver d;std::vector<Fish> fish;std::vector<Shard> shards;std::vector<Beacon> beacons;std::vector<Lamp> lamps;std::vector<School> schools;
 const Current* inCurrent=nullptr;Rng rnd;
 using PrepRun=bool(*)(void(*)(void*),void*);   // 裏で fn(arg) を走らせる。走らせられなければ false
 PrepRun prepRun=nullptr;void(*prepWait)()=nullptr;   // 実機が渡す（無ければ前もって作らない）
 Game(const Game&)=delete;Game& operator=(const Game&)=delete;   // 魚へのポインタを持つので写さない
 // seabed: この潜水の海底（海のシードから generateZone で作ったもの。無ければ手描きの地図）。day: 日（魚の置き場所が日ごとに変わる）。count/size: 魚の数・群れの大きさの倍率（天気など）
 Seabed sb;BiomeParams biome;int day=1;
 // weather: 天気（嵐・霧・風雨で魚の置き方と潜水が変わる。docs/redesign/v3/scenefx/SCENEFX.md の 11 章）。晴れは今まで通り
 Wx wx=Wx::Clear;
 // 天気の効き（数字はここに集める）。嵐: 群れの大きさ ×1.6・群れ +1・イカ +2・星 +1（spawn）／空気の減り ×1.15／浅場（上から 5 行）で波に ±18px/s・周期 3 秒／まとめ取り（2 匹以上）の加点 +10%/匹（最大 +40%）。
 // 霧: 星 +1（spawn）／魚が気づく距離 ×0.75（イカの見張り・群れの驚き）／110px より遠い魚は霞んで描く（見た目だけ）。風雨: 流れの筋 +1 と、それに乗る群れ +1
 static constexpr float VentDrain=1.6f,BeamHalf=46.f,BeamPeriod=18.f;static constexpr float StormGroup=1.6f,StormDrain=1.15f,StormWave=18.f,StormWavePeriod=3.f,FogSense=0.75f,FogHaze=110.f;static constexpr int StormShallowRows=5;
 explicit Game(uint32_t seed=1,int capacity=T.cap,const Seabed* seabed=nullptr,int dayNo=1,float count=1,float size=1,const BiomeParams* bp=nullptr,Wx weather=Wx::Clear,const Effects* eff=nullptr,const SeaSpec* seaSpec=nullptr):cap(capacity),rnd(seed),sb(seabed?*seabed:handmade()),day(dayNo){
  if(bp)biome=*bp;wx=weather;if(eff)fx=*eff;air=fx.airMax;
  if(seaSpec){startChain(*seaSpec,count,size);camera();return;}   // 連なりの海（12 区）
  useSeabed(sb);
  d.x=sb.exit.x;d.y=34;homeExit=sb.exit;startPt=sb.start;beacons.push_back({sb.beacon[0].x,sb.beacon[0].y,false,0,0,0});beacons.push_back({sb.beacon[1].x,sb.beacon[1].y,false,0,0,1});
  fish.reserve(64);populate(count,size);if(wx==Wx::Rain&&!sb.hand){Current cu;if(weatherCurrent(sb,day,cu))sb.currents.push_back(cu);}   // 風雨の流れの筋（spawn の群れはこの流れの上）
  camera();
 }
 // 魚・群れ・かけらを置き直す（潜る前に、天気で数や群れの大きさの倍率を変えるとき）。決まりの更新が始まった後は呼ばない
 void repopulate(float count,float size){fish.clear();schools.clear();shards.clear();popCount=count;popSize=size;if(!sea12){populate(count,size);return;}populateZone(sb,count,size);if(nbOn)populateZone(nb,count,size);}
 // ---- 連なりの海（12 区）。座標は海の左端からの絶対座標（区 z は x=z*WW から）。持つのは、いまの区 sb と、近づいている隣の区 nb（あれば）だけ。
 // 区は出入りの時に作り直す（1 区の生成は数 ms）。帰還ラインの道のりは、出口のある区（home）から外へ向けて区ごとに足す（gateCost）。
 std::array<int8_t,ZONES> zbio{};std::array<float,ZONES> zft{};BiomeFx bfx;   // 区ごとのバイオーム（連なりの海）・いまの区の仕掛けの効き（毎コマ update が決める）
 int zoneBio(int z)const{return sea12&&z>=0&&z<ZONES?int(zbio[size_t(z)]):-1;}
 int bioNow()const{return zoneBio(sb.zone);}
 bool sea12=false;SeaSpec sea;Seabed nb;bool nbOn=false;int zoneSerial=0;int nz=ZONES;   // nz: 区（ダンジョンの中は部屋）の数
 // ---- スペシャルダンジョン（dungeon.hpp）。dun>=0 の間は、海の区の代わりに部屋の列を同じ仕組み（いまの部屋と近い隣の部屋だけ持つ・端から端への帰還の場）で持つ。
 // 入るとき海の側の持ち物（区・魚・灯標・帰還の目標）を DunStash へ預け、出るとき戻す。帰還ラインは「部屋の中の出口までの道のり＋入口から海の出口までの道のり（dunOutCost）」
 struct DunStash{Seabed sb,nb;bool nbOn=false;std::vector<Fish> fish;std::vector<School> schools;std::vector<Shard> shards;std::vector<Beacon> beacons;std::vector<Lamp> lamps;Pt homeExit,homeSet,startPt,entry;SeaSpec sea;std::array<int8_t,ZONES> zbio{};std::array<float,ZONES> zft{};int nz=ZONES;uint32_t beaconMask=0;};
 std::unique_ptr<DunStash> stash;int dun=-1;std::array<DunRun,DUN_COUNT> runs;DunRun& R(){return runs[size_t(dun<0?0:dun)];}   // runs: ダンジョンごとの仕掛けの状態（潜水の間だけ）
 uint64_t realSea=0;uint16_t seaLooted=0;float dunOutCost=0;uint32_t dunBeaconMask=0;
 uint8_t needMask=0;int needDun=-1;float needT=0;uint8_t alienSeen=0;int bounceCap=-1;   // needMask: 入口で入れなかった理由（dunNeed）・alienSeen: 図鑑の特別枠（異星の生き物）を見た印（bit 0〜3＝種 50〜53）・bounceCap: 試験用（泡の跳ね返りの上限）
 bool dunArm=true;int pendingEnter=-1;uint8_t dunEnteredNow=0;   // dunArm: 入口・出口の近くから離れるまで、次の出入りをしない
 float hurtT=0,turT=0,bannerT=0,bannerCool=0,noteT=0;int banner=-1,noteId=-1;   // 札（banner: 0 鍵 1 扉 2 電源（D2 は巻き上げ機・D3 は発電機）3 電源の扉 4 最奥の宝 5 脇の宝 6 鍵が要る 7 電源が落ちている 8 反響の壁が開いた 9 反響の壁の合図。札の絵はダンジョンごと）と記録の表示
 bool inDun()const{return dun>=0;}
   // zoneSerial: 区の読み込みのたびに増える（見た目の飾りの作り直しの目印）
 uint16_t visitedMask=0,litNow=0,starMask=0,secretMask=0;uint32_t beaconMask=0;int deepest=0,secrets=0;float popCount=1,popSize=1;
 Pt homeExit,startPt,homeSet;   // homeExit: 出口（港の出口か灯標の浮上口）の絶対座標
 std::array<std::array<float,ROWS>,ZONES> gateCost{};std::array<bool,ZONES> gateOk{};
 static constexpr float LoadM=8.f*TILE,UnloadM=10.f*TILE;   // 隣の区を読む・手放す距離（端から）。手放す方を遠くして行き来で作り直さない
 float zoneX(const Seabed&z)const{return sea12?float(z.zone)*WW:0.f;}
 void bindWorld()const{useSeabed(sb,sea12?sb.zone*COLS:0,nbOn?&nb:nullptr,nbOn?nb.zone*COLS:0,sea12?nz:1);}
 const Seabed* zoneSb(int z)const{if(sb.zone==z)return &sb;if(nbOn&&nb.zone==z)return &nb;return nullptr;}
 int layerNow()const{return sea12?layerOfZone(sb.zone):0;}
 int bandNow()const{return sea12?layerOfZone(sb.zone):bgmBand(d.x,d.y);}   // 音楽の帯: 連なりでは層（浅場・中層・深場・星船の域）
 // 周りの暗さの補正（層ごとの dark を、区の中央どうしで滑らかにつなぐ）。単独の地図は 0
 float darkNow()const{
  if(!sea12)return 0.f;const float fz=d.x/WW-.5f;int i=int(std::floor(fz));const float t=fz-float(i);
  auto dk=[&](int z){z=z<0?0:z>=nz?nz-1:z;return dun>=0?float(dunDark(dun,z)):float(zoneParams(sea.seed,z).dark);};
  return dk(i)*(1.f-t)+dk(i+1)*t;
 }
 // 帰還の目標（絶対座標）。出口のある区ではその出口。ほかの区では、帰還の場の下り坂をたどって着く端の通り道の、隣の区のすぐ向こう側
 Pt homePoint(){
  if(!sea12||sb.zone==sea.home)return homeExit;
  const Field&f=exitField();int c=int(clampf(std::floor((d.x-zoneX(sb))/TILE),0,COLS-1)),r=int(clampf(std::floor(d.y/TILE),0,ROWS-1));
  static const int DC[8]={1,-1,0,0,1,1,-1,-1},DR[8]={0,0,1,-1,1,-1,1,-1};
  for(int guard=0;guard<600;guard++){
   float bd=f.d[size_t(r*COLS+c)];int bk=-1;if(bd<0)break;
   for(int k=0;k<8;k++){int nc=c+DC[k],nr=r+DR[k];if(nc<0||nr<0||nc>=COLS||nr>=ROWS)continue;if(sb.solid(nc,nr)||(DC[k]&&DR[k]&&(sb.solid(c+DC[k],r)||sb.solid(c,r+DR[k]))))continue;float v=f.d[size_t(nr*COLS+nc)];if(v>=0&&v<bd){bd=v;bk=k;}}
   if(bk<0)break;c+=DC[bk];r+=DR[bk];
  }
  const bool left=sea.home<sb.zone;   // 出口は左（港側）にある区なら左の端へ
  return {zoneX(sb)+(left?-.5f*TILE:WW+.5f*TILE),float(r)*TILE+24.f};
 }

 int used()const{int s=pending;for(auto&c:cargo)s+=SP[c.kind].slots;return s;}
 int usedSelf()const{int s=0;for(auto&c:cargo)if(!c.src)s+=SP[c.kind].slots;return s;}   // 潜水士自身が入れた分だけ（艇・爆発・爆雷が入れた分は泳ぎも帰還ラインも重くしない）
 bool catchable(const Fish&f)const{
  switch(f.state){case FS::Swim:case FS::Idle:case FS::Windup:case FS::Jet:case FS::Tired:case FS::Out:case FS::Scare:return !f.ghost;default:return false;}
 }
 static bool tappable(const Fish&f){return f.state!=FS::Wrap&&f.state!=FS::Fly&&f.state!=FS::Gone&&f.state!=FS::Hidden;}
 // 潜水を始める（試作の「タイトルを押す」と同じ）
 void testEnterDungeon(int id){enterDungeon(id,{d.x,d.y});}   // 実機の試験の命令（t dun N）だけが使う
 void testLeaveDungeon(){leaveDungeon();}
 bool testWarp(int z,int row,int col){   // 実機の試験の命令（t at 区 行 列）だけが使う: 連なりの海のその区の、行と列に一番近い開けたマスへ潜水士を置く（深い所・重い場面を毎回同じ所で測る）。行き先の記録（訪れた区・最深）は変えない・空気は満タン
  if(!sea12||dun>=0||z<0||z>=nz)return false;const uint16_t vm=visitedMask;const int dp=deepest;
  d.x=float(z)*WW+WW/2;d.path.clear();d.hasTgt=false;d.vx=d.vy=d.bx=d.by=0;syncZones();visitedMask=vm;deepest=dp;
  int bc=-1,br=-1,bd=1<<30;for(int r=1;r<ROWS-1;r++)for(int c=3;c<COLS-3;c++)if(!sb.solid(c,r)&&!sb.solid(c+1,r)){const int dd=std::abs(r-row)*4+std::abs(c-col);if(dd<bd){bd=dd;bc=c;br=r;}}
  if(bc<0)return false;d.x=float(z)*WW+float(bc)*48.f+40;d.y=float(br)*48.f+24;air=fx.airMax;camera();return true;}
 void start(){state=State::Dive;setTarget(startPt.x,startPt.y);ev("surface_start");ev(Ev::Bgm,true);}
 void ev(const char* n,float v=1,float rate=1){events.push_back({Ev::Sfx,n,v,rate,false});}
 void ev(Ev t,bool on){events.push_back({t,nullptr,1,1,on});}
 bool timeUp()const{return state==State::Result;}
private:
 // ---- 生き物の配置（手で置く。種で少しだけゆらす）
 void addSchool(float c,float r,int n,float ax,float ay){
  School s{c*TILE,r*TILE,c*TILE,r*TILE,ax,ay,rnd()*6,0,0,0,0,tagZone};schools.push_back(s);int si=int(schools.size())-1;
  for(int i=0;i<n;i++){Fish f;f.kind=Aji;f.school=si;f.i=i;f.n=n;f.x=s.cx+(rnd()-.5f)*30;f.y=s.cy+(rnd()-.5f)*16;f.anim=rnd()*4;f.zone=tagZone;fish.push_back(f);}
 }
 void addIka(float c,float r){Fish f;f.kind=Ika;f.x=c*TILE;f.y=r*TILE;f.hy=r*TILE;f.face=rnd()<.5f?-1:1;f.state=FS::Idle;f.turn=2+rnd()*2;f.anim=rnd()*4;f.zone=tagZone;fish.push_back(f);}
 void addTako(float c,float r){Fish f;f.kind=Tako;f.hx=c*TILE;f.hy=r*TILE;f.x=c*TILE;f.y=r*TILE;f.state=FS::Hidden;f.anim=rnd()*4;f.zone=tagZone;fish.push_back(f);}
  void populate(float count,float size){popCount=count;popSize=size;populateZone(sb,count,size);}
 int tagZone=0;
 // 1 区ぶんの魚・群れ・かけら・星を置く（連なりでは座標を区の位置へずらし、区の番号を付ける＝手放すとき区ごとに消せる）
 void populateZone(const Seabed&z,float count,float size,const std::vector<Placed>*pre=nullptr){   // pre: 裏で前もって計算した spawn の結果（同じ入力の物）
  if(dun>=0){populateDun(z);return;}
  const BiomeParams bp=sea12?zoneParams(sea.seed,z.zone):biome;const int zi=sea12?z.zone:0;const float off=sea12?float(z.zone*COLS):0.f;
  Fish* base=fish.data();tagZone=zi;
  if(wx==Wx::Storm)size*=StormGroup;
  std::vector<Placed> own;if(!pre){own=spawn(z,bp,day,count,size,wx);pre=&own;}
  for(auto&o0:*pre){
   Placed o=o0;o.c+=off;const size_t nf0=fish.size();
   switch(o.kind){
    case ObjKind::School:
     if(o.tag==1){   // 流れに乗る群れ（風雨）: 中心が流れの上を流れ、端で折り返す
      addSchool(o.c,o.r,o.n,0,o.ay);School&s=schools.back();s.flow=o.vx;s.x0=o.c*TILE-o.ax;s.x1=o.c*TILE+o.ax;
     }else addSchool(o.c,o.r,o.n,o.ax,o.ay);break;
    case ObjKind::Star:{Fish f;f.kind=Star;f.cx=o.c*TILE;f.cy=o.r*TILE;f.x=f.cx;f.y=f.cy;f.ph=2.6f;f.state=FS::Swim;f.zone=zi;fish.push_back(f);break;}   // 足した星（霧・嵐）。もとの星と位相をずらす
    case ObjKind::Ika:addIka(o.c,o.r);break;
    case ObjKind::Tako:addTako(o.c,o.r);break;
    case ObjKind::Shard:shards.push_back({o.c*TILE,o.r*TILE,false,rnd()*6,0,zi});break;
    default:break;
   }
   if(sea12)for(size_t q=nf0;q<fish.size();q++){Fish&f=fish[q];uint32_t h=uint32_t(o.c*8.f)*73856093u^uint32_t(o.r*8.f)*19349663u^uint32_t(z.seed);h^=h>>13;h*=0x5bd1e995u;h^=h>>15;
    if(f.kind==Aji&&f.school>=0)h=uint32_t(o.c*8.f)*73856093u^uint32_t(o.r*8.f)*19349663u^uint32_t(z.seed>>7);   // 群れは同じ種
    f.sp=uint8_t(speciesFor(z.bio,int(f.kind),f.kind==Aji&&f.school>=0?h:h+uint32_t(q)*2654435761u));}
   else for(size_t q=nf0;q<fish.size();q++)fish[q].sp=uint8_t(fish[q].kind);
  }
  if(z.hasStar){Fish f;f.kind=Star;f.cx=zoneX(z)+z.star.x;f.cy=z.star.y;f.x=f.cx;f.y=f.cy;f.state=FS::Swim;f.zone=zi;f.sp=uint8_t(sea12?speciesFor(z.bio,3,uint32_t(z.seed)):3);fish.push_back(f);}
  if(fish.data()!=base)rebase(base);
 }
 // 魚の入れ物が引っ越したとき、魚を指す持ち手（狙い・指・泡）を新しい場所へ向け直す
 void rebase(Fish* old){
  auto mv=[&](Fish*&p){if(p)p=fish.data()+(p-old);};
  mv(ptr.fish);mv(d.aim.f);for(auto&s:shotsLive){mv(s.f);mv(s.hit);}
 }
 // 区ごとの魚・群れ・かけらを手放す。残る魚の持ち手（狙い・指・泡）は新しい並びへ向け直す。手放す魚を指していた持ち手は外す
 void dropZone(int zi){
  Fish*base=fish.data();const size_t n0=fish.size();std::vector<int> fm(n0,-1);size_t n=0;
  for(size_t i=0;i<n0;i++)if(fish[i].zone!=zi){fm[i]=int(n);if(n!=i)fish[n]=fish[i];n++;}
  std::vector<int> sm(schools.size(),-1);size_t m=0;
  for(size_t i=0;i<schools.size();i++)if(schools[i].zone!=zi){sm[i]=int(m);if(m!=i)schools[m]=schools[i];m++;}
  schools.resize(m);fish.resize(n);
  for(auto&f:fish)if(f.school>=0)f.school=sm[size_t(f.school)];
  auto fix=[&](Fish*&p){if(!p)return;const long i=long(p-base);p=(i>=0&&size_t(i)<n0&&fm[size_t(i)]>=0)?&fish[size_t(fm[size_t(i)])]:nullptr;};
  fix(ptr.fish);fix(d.aim.f);for(auto&s:shotsLive){fix(s.f);fix(s.hit);}
  if(d.aimOn&&!d.aim.free&&!d.aim.f)d.aimOn=false;
  if(ptr.on&&ptr.kind==PtrKind::Lock&&!ptr.fish)ptr.on=false;
  shards.erase(std::remove_if(shards.begin(),shards.end(),[&](const Shard&sh){return sh.zone==zi;}),shards.end());
 }
 // 灯標（空気・星）の一覧を、いま持っている区から作り直す（灯った印は beaconMask・lit/litNow から）
 void rebuildSites(){
  beacons.clear();lamps.clear();
  auto add=[&](const Seabed&z){const float o=zoneX(z);const int zi=sea12?z.zone:0;
   for(int k=0;k<2;k++)if(z.beacon[k].x!=0||z.beacon[k].y!=0)beacons.push_back({o+z.beacon[k].x,z.beacon[k].y,((beaconMask>>(zi*2+k))&1u)!=0,0,zi,k});
   if(sea12&&z.lamp&&z.shaftCol>=0)lamps.push_back({o+z.lampPos.x,z.lampPos.y,(((sea.lit|litNow)>>zi)&1u)!=0,0,zi});};
  add(sb);if(nbOn)add(nb);
 }
 // この区の表面の穴と、帰還の場の種を決める（出口のある区は出口を開け、ほかの区は閉じる）。雨の流れもここで足す
 void prepZone(Seabed&z){
  if(dun>=0){   // ダンジョンの部屋: 部屋 0 の出口の扉が帰還の出口（海の出口までの道のり dunOutCost から）。ほかの部屋は端から
   z.homeHere=z.zone==0;z.edgeCol=-1;z.edgeCost.fill(-1.f);
   if(z.homeHere)z.exitCost=dunOutCost;else{ensureGateCost(z.zone);z.edgeCol=0;z.edgeCost=gateCost[size_t(z.zone)];}   // 出口は部屋 0（左）。ほかの部屋の左の端から
   z.finalize();return;}
  const int E=z.exitCol;
  z.m[size_t(E-1)]='#';z.m[size_t(E)]='#';   // 行 0 の自然の穴は閉じる（海の表面に出られるのは出口のある区だけ）
  z.homeHere=z.zone==sea.home;z.edgeCol=-1;z.edgeCost.fill(-1.f);
  if(z.homeHere){
   if(sea.home==0){z.m[size_t(E-1)]='.';z.m[size_t(E)]='.';}
   else if(z.shaftCol>=2){const int c=z.shaftCol;z.m[size_t(c-1)]='.';z.m[size_t(c)]='.';z.exit=P(float(c),.45f);z.exitCol=c;}   // 灯標の浮上口
   else{z.m[size_t(E-1)]='.';z.m[size_t(E)]='.';}   // 灯標の無い区（潜水艇が下ろした区）: 水面の出口を開ける＝潜水艇が待つ所
  }else{ensureGateCost(z.zone);z.edgeCol=z.zone>sea.home?0:COLS-1;z.edgeCost=gateCost[size_t(z.zone)];}
  z.finalize();
  if(wx==Wx::Rain){Current cu;if(weatherCurrent(z,day,cu))z.currents.push_back(cu);}
 }
 Seabed makeZone(int zi){Seabed z=dun>=0?buildDunRoom(dun,zi,realSea,R(),uint8_t((seaLooted>>(dun*2))&3u)):generateSeaZone(sea.seed,zi);prepZone(z);return z;}
 // 区 zi（出口のある区の外側）の端から出口までの道のり。出口側の隣の区の帰還の場から読む（その区が手元に無ければ一時的に作る）
 void ensureGateCost(int zi){
  if(zi==sea.home||gateOk[size_t(zi)])return;
  const int src=zi>sea.home?zi-1:zi+1;const Seabed* sp=zoneSb(src);std::unique_ptr<Seabed> tmp;
  if(!sp){tmp.reset(new Seabed(makeZone(src)));sp=tmp.get();}
  const Field&f=fieldOf(*sp);const int col=zi>sea.home?COLS-1:0;
  for(int r=0;r<ROWS;r++){const float v=f.d[size_t(r*COLS+col)];gateCost[size_t(zi)][size_t(r)]=v<0?-1.f:v+float(TILE);}
  gateOk[size_t(zi)]=true;
 }
 void startChain(const SeaSpec&sp,float count,float size){
  sea12=true;sea=sp;realSea=sp.seed;seaLooted=sp.looted;nz=ZONES;sea.home=std::max(0,std::min(ZONES-1,sea.home));popCount=count;popSize=size;gateOk.fill(false);for(int z=0;z<ZONES;z++){zbio[size_t(z)]=int8_t(zoneBiome(sea.seed,z));zft[size_t(z)]=biomeFx(zbio[size_t(z)]).fishTime;}
  sb=makeZone(sea.home);nbOn=false;bindWorld();
  const float o=zoneX(sb);homeExit={o+sb.exit.x,sb.exit.y};
  if(sea.home==0||sb.shaftCol<2){d.x=homeExit.x;d.y=34;startPt={o+sb.start.x,sb.start.y};}   // 港か、潜水艇が下ろした灯標の無い区: 水面の出口から
  else{startPt={o+sb.lampPos.x,sb.lampPos.y-70.f};d.x=startPt.x;d.y=startPt.y;}
  homeSet=homeExit;fish.reserve(320);
  visitedMask=uint16_t(1u<<sea.home);deepest=sea.home;
  populateZone(sb,count,size);rebuildSites();++zoneSerial;
  syncZones();
 }

 // ---- ダンジョンの部屋の魚・かけら（部屋の items から。座標は部屋の左端 z.zone*COLS 列から）
 void populateDun(const Seabed&z){
  const float off=float(z.zone*COLS);tagZone=z.zone;Fish*base=fish.data();const size_t nf0=fish.size();
  for(auto&o:z.items){
   if(o.kind==ObjKind::School)addSchool(o.c+off,o.r,o.n,o.ax,o.ay);
   else if(o.kind==ObjKind::Ika)addIka(o.c+off,o.r);else if(o.kind==ObjKind::Tako)addTako(o.c+off,o.r);   // D8: 高い魚（イカ・タコ）
   else if(o.kind==ObjKind::Shard)shards.push_back({(o.c+off)*TILE,o.r*TILE,false,rnd()*6,0,z.zone});
  }
  for(size_t q=nf0;q<fish.size();q++)fish[q].sp=uint8_t(fish[q].kind);
  if(fish.data()!=base)rebase(base);
 }
 void refreshGates(){   // 扉が開いたとき: 帰還の場を作り直す（部屋は端から端へ道のりをつなぐので、出口に近い部屋から順に）
  gateOk.fill(false);Seabed*zs[2]={&sb,nbOn?&nb:nullptr};if(zs[1]&&zs[1]->zone<zs[0]->zone)std::swap(zs[0],zs[1]);
  for(Seabed*z:zs)if(z)z->exitOk=false;
  for(Seabed*z:zs)if(z){z->exitOk=false;if(!z->homeHere){ensureGateCost(z->zone);z->edgeCol=z->zone>sea.home?0:COLS-1;z->edgeCost=gateCost[size_t(z->zone)];z->exitOk=false;}}
 }
 void openDoor(int tag){
  R().doors|=uint8_t(1u<<tag);
  for(Seabed*z:{&sb,nbOn?&nb:(Seabed*)nullptr}){if(!z)continue;
   for(size_t i=0;i<z->items.size();){Placed&o=z->items[i];
    if(o.kind==ObjKind::Door&&o.tag==tag){const float ox=zoneX(*z);for(int r=int(o.r);r<int(o.r+o.h);r++){z->at(int(o.c),r)='.';spawnSpark(ox+(o.c+.5f)*TILE,(float(r)+.5f)*TILE,6,'g',90);}z->items.erase(z->items.begin()+long(i));continue;}
    ++i;}
   z->finalize();}
  refreshGates();ev("secret_room",.7f);shake=std::max(shake,2.f);
 }
 void showBanner(int b,float sec=2.6f){banner=b;bannerT=sec;}
 // 防衛の砲台の見張りの光: 向き（rad）と当たりの半角。光は砲台から長さ w マスまで届き、遠いほど少し幅が広い（絵の光の形と同じ式 dive3_dun.h）
 // 冷凍機を止める（D5）: 冷凍機につながる水流（Current の tag 7）を向かい風から追い風へ。DunRun の doors の bit 3 は部屋を作り直すときも残る
 void stopFreezer(){
  for(Seabed*z:{&sb,nbOn?&nb:(Seabed*)nullptr}){if(!z)continue;for(auto&o:z->items)if(o.kind==ObjKind::Current&&o.tag==7)o.vx=30.f;z->finalize();}
  refreshGates();
 }
 // 反響の壁（Door の tag 2）: 泡が壁の四角（外へ 8px）に入ったら開く。当たった場所に波紋。開いた壁は DunRun に残る（作り直しても開いたまま）
 void echoShot(const Shot&s){
  if(R().doors&4)return;
  for(Seabed*z:{&sb,nbOn?&nb:(Seabed*)nullptr}){if(!z)continue;const float ox=zoneX(*z);
   for(auto&o:z->items)if(o.kind==ObjKind::Door&&o.tag==2){
    const float x0=ox+o.c*TILE-8,x1=ox+(o.c+1.f)*TILE+8,y0=o.r*TILE-8,y1=(o.r+o.h)*TILE+8;
    if(s.x>=x0&&s.x<=x1&&s.y>=y0&&s.y<=y1){ring(s.x,s.y,7,90,.8f,'s');ev("bubble_miss",.5f,.6f);openDoor(2);showBanner(8,2.6f);flash=.25f;return;}}}
 }
 // 泡の跳ね返りの回数: バイオームの値。D6 結晶の書庫の中は結晶の壁なので 3 回まで（反射で結晶を灯す）
 int bounceMax()const{int b=bfx.bounces;if(dun==DUN_D6)b=std::max(b,3);if(bounceCap>=0)b=std::min(b,bounceCap);return b;}
 // 結晶（D6）: 壁で跳ね返った泡（1 回以上）が当たると灯る。0＝扉 1・1→2 の順で扉 2（先に 2 を打つと「順番が違う」）・3＝扉 3。灯した結晶は DunRun の lit に残る（作り直しても灯ったまま）
 void crystalShot(const Shot&s){
  if(dun!=DUN_D6)return;
  for(Seabed*z:{&sb,nbOn?&nb:(Seabed*)nullptr}){if(!z)continue;const float ox=zoneX(*z);
   for(auto&o:z->items)if(o.kind==ObjKind::Crystal){
    const float cx=ox+o.c*TILE,cy=o.r*TILE;if(hyp(s.x-cx,s.y-cy)>26.f)continue;
    const int id=o.tag&3;uint8_t&lit=R().lit;if(lit&(1u<<id))continue;
    if(s.bounces<1){if(bannerCool<=0){ring(cx,cy,4,40,.4f,'r');ev("bubble_miss",.3f,.8f);bannerCool=.6f;}continue;}   // 結晶は壁で跳ね返った泡にだけ応える（直射では灯らない＝反射の謎解き）。bannerCool は連続で鳴らさないため
    if(id==2&&!(lit&2)){if(bannerCool<=0){showBanner(12,2.2f);bannerCool=1.2f;ring(cx,cy,5,60,.6f,'r');ev("bubble_miss",.5f,.6f);}continue;}
    lit|=uint8_t(1u<<id);ring(cx,cy,7,90,.8f,'s');spawnSpark(cx,cy,14,'s',120);ev("beacon_chime",.8f,1.f+.12f*float(id));showBanner(11,1.8f);flash=.2f;
    if(id==0)openDoor(1);else if(id==2)openDoor(2);else if(id==3)openDoor(3);
    return;}}
 }
 // 入口へ入る・出口から出る。entry は入口の絶対の座標（出るとき、ここへ戻る）
 void enterDungeon(int id,Pt entry){
  if(dun>=0||id<0||id>=DUN_COUNT)return;
  stash.reset(new DunStash());DunStash&S=*stash;
  {const Field&f=fieldOf(sb);const int c=int(clampf(std::floor((entry.x-zoneX(sb))/TILE),0,COLS-1)),r=int(clampf(std::floor(entry.y/TILE),0,ROWS-1));dunOutCost=std::max(0.f,f.d[size_t(r*COLS+c)]);}
  S.sb=std::move(sb);S.nb=std::move(nb);S.nbOn=nbOn;S.fish=std::move(fish);S.schools=std::move(schools);S.shards=std::move(shards);S.beacons=std::move(beacons);S.lamps=std::move(lamps);
  S.homeExit=homeExit;S.homeSet=homeSet;S.startPt=startPt;S.entry=entry;S.sea=sea;S.zbio=zbio;S.zft=zft;S.nz=nz;S.beaconMask=beaconMask;
  fish.clear();schools.clear();shards.clear();beacons.clear();lamps.clear();shotsLive.clear();
  ptr.on=false;ptr.fish=nullptr;d.aimOn=false;d.aim=Aim{};d.path.clear();d.hasTgt=false;d.vx=d.vy=d.bx=d.by=0;
  dun=id;nz=dunInfo(id).rooms;sea=SeaSpec{realSea,0,0,0,sea.costume};zbio.fill(-1);zft.fill(1.f);gateOk.fill(false);beaconMask=dunBeaconMask;nbOn=false;
  dunEnteredNow|=uint8_t(1u<<id);
  sb=makeZone(0);bindWorld();
  homeExit={zoneX(sb)+sb.exit.x,sb.exit.y};homeSet=homeExit;d.x=sb.start.x;d.y=sb.start.y;
  populateZone(sb,popCount,popSize);rebuildSites();++zoneSerial;syncZones();bindWorld();
  dunArm=false;flash=.35f;ev("secret_room",.7f);ev("jingle.discovery",.6f);spawnBub(d.x,d.y,12,60);camera();
 }
 void leaveDungeon(){
  if(dun<0||!stash)return;DunStash&S=*stash;
  dunBeaconMask=beaconMask;
  fish.clear();schools.clear();shards.clear();beacons.clear();lamps.clear();shotsLive.clear();
  ptr.on=false;ptr.fish=nullptr;d.aimOn=false;d.aim=Aim{};
  dun=-1;nz=S.nz;sea=S.sea;zbio=S.zbio;zft=S.zft;beaconMask=S.beaconMask;sb=std::move(S.sb);nb=std::move(S.nb);nbOn=S.nbOn;
  fish=std::move(S.fish);schools=std::move(S.schools);shards=std::move(S.shards);beacons=std::move(S.beacons);lamps=std::move(S.lamps);
  homeExit=S.homeExit;homeSet=S.homeSet;startPt=S.startPt;d.x=S.entry.x;d.y=S.entry.y;
  d.vx=d.vy=d.bx=d.by=0;d.path.clear();d.hasTgt=false;gateOk.fill(false);dunOutCost=0;stash.reset();
  bindWorld();rebuildSites();++zoneSerial;dunArm=false;flash=.3f;ev("surface_start",.6f);spawnBub(d.x,d.y,10,60);camera();
 }
 // 毎コマ: 入口・出口・鍵・扉・盤・宝箱・記録・番人
 void dunStep(float dt){
  needT=std::max(0.f,needT-dt);hurtT=std::max(0.f,hurtT-dt);turT=std::max(0.f,turT-dt);noteT=std::max(0.f,noteT-dt);bannerT=std::max(0.f,bannerT-dt);bannerCool=std::max(0.f,bannerCool-dt);
  if(state!=State::Dive&&state!=State::Auto)return;
  if(dun<0){
   bool near=false;int hit=-1;Pt ep{};
   for(int k=0;k<2;k++){const Seabed*z=k==0?&sb:nbOn?&nb:nullptr;if(!z)continue;const float o=zoneX(*z);
    for(auto&it:z->items)if(it.kind==ObjKind::Entrance&&it.tag>0){const float ex=o+it.c*TILE,ey=it.r*TILE,dd=hyp(d.x-ex,d.y-ey);if(dd<90)near=true;if(dd<34){hit=it.tag-1;ep={ex,ey};}}}
   if(!near)dunArm=true;
   if(hit>=0&&dunArm&&state==State::Dive&&!returning){
    const int nd=dunNeed(hit,fx,wx==Wx::Storm);
    if(!nd)enterDungeon(hit,ep);else{needMask=uint8_t(nd);needDun=hit;needT=3.4f;dunArm=false;ev("wall_bump",.6f,.7f);ring(ep.x,ep.y,6,80,.7f,'r');}   // 入れない: 何が足りないかを出す（dive3_dun.h の札）
   }
   return;
  }
  Seabed*zs[2]={&sb,nbOn?&nb:nullptr};
  for(Seabed*z:zs){if(!z)continue;const float o=zoneX(*z);
   for(size_t i=0;i<z->items.size();){
    Placed it=z->items[i];const float px_=o+it.c*TILE,py_=it.r*TILE;const float dd=hyp(d.x-px_,d.y-py_);bool gone=false;
    switch(it.kind){
     case ObjKind::Key:if(dd<30&&!R().keyTaken){R().keyTaken=R().hasKey=true;gone=true;ev("shard_pick",.8f,.8f);ev("beacon_chime",.8f);spawnSpark(px_,py_,14,'g',120);showBanner(0);}break;
     case ObjKind::Switch:
      if(it.tag==2){   // 冷凍機の停止盤（D5）: 押すと、冷凍機につながる水流（Current の tag 7）が向かい風から追い風に変わる。状態は DunRun の doors の bit 3
       if(dd<34&&!(R().doors&8)){R().doors|=8;stopFreezer();ev("beacon_ignite");ev("beacon_chime",.8f);spawnSpark(px_,py_,18,'s',120);ring(px_,py_,6,70,.6f,'s');showBanner(10,3.f);flash=.3f;shake=std::max(shake,2.f);return;}
      }else if(dd<34&&!R().power){R().power=true;ev("beacon_ignite");ev("beacon_chime",.8f);spawnSpark(px_,py_,18,'s',120);ring(px_,py_,6,70,.6f,'s');showBanner(2);openDoor(1);showBanner(3);flash=.3f;return;}
      break;
     case ObjKind::Chest:if((dd<34||allyChestNear(px_,py_))&&!(R().chests&(1u<<it.tag))){R().chests|=uint8_t(1u<<it.tag);R().lootNow|=uint8_t(1u<<it.tag);gone=true;ev("jingle.discovery");ev("beacon_chime",.9f);spawnSpark(px_,py_,26,'g',150);ring(px_,py_,8,90,.7f,'g');showBanner(it.tag==0?4:5,3.4f);flash=.4f;score+=it.tag==0?300:120;}break;
     case ObjKind::Note:if(dd<38){if(noteId!=dun*3+it.tag||noteT<=0){noteId=dun*3+it.tag;noteT=6.f;if(!(R().notes&(1u<<it.tag)))ev("jingle.discovery",.5f);}else noteT=std::max(noteT,.8f);R().notes|=uint16_t(1u<<it.tag);}break;
     case ObjKind::DunExit:if(dd<32&&(dunArm||state==State::Auto)){leaveDungeon();return;}break;
     case ObjKind::Door:{
      const float cy=py_+it.h*TILE*.5f,cx=px_+TILE*.5f;const float near_=hyp(d.x-cx,d.y-cy)-it.h*TILE*.5f;
      if(it.tag==0){if(R().hasKey&&near_<46){R().hasKey=false;openDoor(0);showBanner(1);return;}else if(!R().hasKey&&near_<46&&bannerCool<=0){showBanner(6,1.8f);bannerCool=3.f;}}
      else if(it.tag==2){if(near_<84&&bannerCool<=0){showBanner(9,2.2f);bannerCool=3.5f;ring(px_+TILE*.5f,cy,5,60,.8f,'s');}}   // 反響の壁: 近づくと「泡を当てて」の札と波紋（開けるのは泡の当たり＝echoShot）
      else if(!R().power&&near_<46&&bannerCool<=0){showBanner(7,1.8f);bannerCool=3.f;}
      break;}
     default:break;
    }
    if(gone){z->items.erase(z->items.begin()+long(i));continue;}   // 扉・盤は openDoor が items を作り直すので、その場で return している
    ++i;}
   if(state==State::Dive)for(auto&it:z->items)if(it.kind==ObjKind::Guard){   // 番人: 巡回する作業ロボ。触れると空気が減って弾かれる
    const Pt g=guardPos(it,time,o);const float L=hyp(d.x-g.x,d.y-g.y);
    if(it.tag==7||it.tag==8||it.tag>=13){const int ab=it.tag==7?0:it.tag==8?1:it.tag==13?2:3;if(!(alienSeen&(1u<<ab))&&L<120.f&&los(g.x,g.y,d.x,d.y,5.f)){alienSeen|=uint8_t(1u<<ab);ev("jingle.discovery",.5f);}}   // 異星の生き物: 近くで見ると図鑑の特別枠に載る（無事に帰ったとき）
    if(L<(it.tag==3?40.f:it.tag==4?34.f:it.tag==8?38.f:it.tag==7?26.f:it.tag==6?32.f:it.tag==12?36.f:it.tag==11?32.f:it.tag==13?26.f:it.tag==14?24.f:it.tag==10?28.f:30.f)&&hurtT<=0){hurtT=1.4f;air-=6;const float ux=L>1?(d.x-g.x)/L:1.f,uy=L>1?(d.y-g.y)/L:0.f;d.bx+=ux*230;d.by+=uy*230;shake=3.5f;ev("wall_bump",.8f);ev("squid_ink",.5f);spawnSpark(d.x,d.y,10,'r',120);pop(L_miss,d.x,d.y-26);}}
   if(state==State::Dive&&turT<=0)for(auto&it:z->items)if(it.kind==ObjKind::Turret){   // 防衛の砲台（D4）: 見張りの光に当たると、光の向きへ押し返される（空気は 1 だけ減る）
    const float tx=o+it.c*TILE,ty=it.r*TILE;const float aim=dive3::turretAim(it,time);const float dx=d.x-tx,dy=d.y-ty,L=hyp(dx,dy);
    if(L>10.f&&L<it.w*TILE){float da=std::atan2(dy,dx)-aim;while(da>3.1416f)da-=6.2832f;while(da<-3.1416f)da+=6.2832f;
     if(std::fabs(da)<turretHalf(L)&&los(tx,ty,d.x,d.y,5.f)){turT=.9f;air-=1;d.bx+=std::cos(aim)*300;d.by+=std::sin(aim)*300;d.vx*=.3f;d.vy*=.3f;shake=std::max(shake,3.f);ev("wall_bump",.8f);spawnSpark(d.x,d.y,8,'s',110);pop(L_miss,d.x,d.y-26);}}}
  }
  if(dist2(d.x,d.y,homeExit.x,homeExit.y)>84.f*84.f)dunArm=true;
 }
 static float dist2(float ax,float ay,float bx,float by){return (ax-bx)*(ax-bx)+(ay-by)*(ay-by);}
 void loadNeighbor(int zi){
  if(prep&&prep->zone==zi&&prep->st()!=0){while(prep->st()==1&&prepWait)prepWait();}   // 裏で作っている途中なら待つ（作り直すより短い）
  if(prep&&prep->st()==2&&prep->zone==zi){nb=std::move(prep->z);nbOn=true;bindWorld();populateZone(nb,popCount,popSize,&prep->sp);prep->sp.clear();prep->set(0);}
  else{nb=makeZone(zi);nbOn=true;bindWorld();populateZone(nb,popCount,popSize);}
  rebuildSites();++zoneSerial;}
 // ---- 隣の区を裏で前もって作る（海の区だけ）。裏では地形・区の仕上げ・魚の置き場の計算だけをし、Game の状態は書かない（魚を入れるのは loadNeighbor）
 struct NbPrep{int state=0;int zone=-1;Seabed z;std::vector<Placed> sp;void(*wait)()=nullptr;   // state: 0 空き・1 作っている・2 できた。受け渡しは __atomic（取得・解放。Xtensa では memw 付きの読み書き。std::atomic は ELF で使えない）
  int st()const{return __atomic_load_n(&state,__ATOMIC_ACQUIRE);}void set(int v){__atomic_store_n(&state,v,__ATOMIC_RELEASE);}
  ~NbPrep(){while(st()==1&&wait)wait();}};
 static constexpr float PrepM=LoadM+6.f*TILE;   // 前もって作り始める距離（端から）
 static void prepBody(void*a){Game&G=*static_cast<Game*>(a);NbPrep&P=*G.prep;
  Seabed z=generateSeaZone(G.sea.seed,P.zone);G.prepZone(z);   // 道のり（gateCost）は startPrep が先に用意したので、ここでは読むだけ
  float size=G.popSize;if(G.wx==Wx::Storm)size*=StormGroup;
  P.sp=spawn(z,zoneParams(G.sea.seed,z.zone),G.day,G.popCount,size,G.wx);P.z=std::move(z);P.set(2);}
 void startPrep(int zi){
  if(!prep)prep.reset(new NbPrep());const int ps=prep->st();if(ps==1||(ps==2&&prep->zone==zi))return;
  ensureGateCost(zi);prep->zone=zi;prep->wait=prepWait;prep->sp.clear();prep->set(1);
  if(!prepRun(&prepBody,this))prep->set(0);}
 // 潜水士のいる区に合わせて、いまの区・隣の区を入れ替え・読み込み・手放しする（毎コマ呼ぶ。区が変わらなければ何もしない）
 void syncZones(){
  if(!sea12)return;
  const int z=int(clampf(std::floor(d.x/WW),0,float(nz-1)));
  if(z!=sb.zone){
   if(nbOn&&nb.zone==z)std::swap(sb,nb);   // 隣がいまの区になる（前の区が隣になる）
   else{dropZone(sb.zone);if(nbOn){dropZone(nb.zone);nbOn=false;}sb=makeZone(z);bindWorld();populateZone(sb,popCount,popSize);}
   bindWorld();rebuildSites();++zoneSerial;
   if(dun<0){visitedMask|=uint16_t(1u<<z);deepest=std::max(deepest,z);}
  }
  const float lx=d.x-float(z)*WW;int want=-1;
  if(lx<LoadM&&z>0)want=z-1;else if(WW-lx<LoadM&&z<nz-1)want=z+1;
  if(nbOn){
   if(want==nb.zone){}
   else{const float away=nb.zone<z?lx:WW-lx;if(away>UnloadM||nb.zone==z){dropZone(nb.zone);nbOn=false;bindWorld();rebuildSites();++zoneSerial;}}
  }
  if(prepRun&&dun<0){int pw=-1;if(lx<PrepM&&z>0)pw=z-1;else if(WW-lx<PrepM&&z<nz-1)pw=z+1;
   if(pw>=0&&pw!=want&&!(nbOn&&nb.zone==pw))startPrep(pw);}   // 読む距離の少し手前で、隣の区を裏で作り始める
  if(!nbOn&&want>=0)loadNeighbor(want);
 }
 // ---- 粒・輪・文字
 void addPart(const Part&p){parts.push_back(p);}
 void spawnBub(float x,float y,int n,float sp=30){for(int i=0;i<n;i++){Part p{};p.k=PK::Bub;p.x=x+(rnd()-.5f)*8;p.y=y+(rnd()-.5f)*8;p.vx=(rnd()-.5f)*sp;p.vy=-10-rnd()*sp;p.max=.5f+rnd()*.7f;p.r=1+float(int(rnd()*2.4f));addPart(p);}}
 void spawnSpark(float x,float y,int n,char col,float sp=90){for(int i=0;i<n;i++){float a=rnd()*6.283f,v=sp*(.4f+rnd()*.8f);Part p{};p.k=PK::Spark;p.x=x;p.y=y;p.vx=std::cos(a)*v;p.vy=std::sin(a)*v;p.max=.25f+rnd()*.35f;p.col=col;p.r=1+float(int(rnd()*2));addPart(p);}}
 void ring(float x,float y,float r0,float r1,float max,char col){Part p{};p.k=PK::Ring;p.x=x;p.y=y;p.r0=r0;p.r1=r1;p.max=max;p.col=col;addPart(p);}
 // 弾ける絵（size 0..2＝小・中・大）。絵が無いときの描き手は r0..r1 の輪へ戻る
 void popFx(float x,float y,int size,float r0,float r1,float max,char col){Part p{};p.k=PK::Pop;p.x=x;p.y=y;p.r=float(size);p.r0=r0;p.r1=r1;p.max=max;p.col=col;addPart(p);}
 void pop(Lab label,float x,float y,PopOpt o={}){Pop p{};p.label=label;p.x=x;p.y=y;p.t=0;p.max=o.max;p.hasNum=o.hasNum;p.num=o.num;p.pre=o.pre;p.col=o.col;p.big=o.big;p.screen=false;pops.push_back(p);}
 static PopOpt numOpt(int n,const char*pre,float max=1,char col='w'){PopOpt o;o.hasNum=true;o.num=n;o.pre=pre;o.max=max;o.col=col;return o;}
public:
 // ---- 入力（画面の座標。反応は同じコマで目に見える形にする）
 Pt toWorld(float sx,float sy)const{return {sx+cam.x,sy+cam.y};}
 bool inBtn(float sx,float sy)const{return sx>=vs.bx&&sy>=vs.by&&sx<vs.bx+vs.bw&&sy<vs.by+vs.bh;}
 void setView(const ViewSpec&v){vs=v;camera();}
 Fish* fishAt(float wx,float wy){
  Fish* best=nullptr;float bd=1e9f;
  for(auto&f:fish)if(tappable(f)){float dd=hyp(f.x-wx,f.y-wy)-SP[f.kind].r;if(dd<16&&dd<bd){bd=dd;best=&f;}}
  return best;
 }
 void setTarget(float wx,float wy){Pt p=nearestOpen(wx,wy);d.tgt=p;d.hasTgt=true;d.path=findPath(d.x,d.y,p.x,p.y);d.repath=0;}
 void goTo(float x,float y){setTarget(x,y);}
 bool dash(float dx,float dy){
  float L=hyp(dx,dy);if(L<1||d.dashCool>0||state!=State::Dive)return false;
  d.bx=dx/L*T.dash;d.by=dy/L*T.dash;d.dashCool=T.dashCool;air-=std::max(0.f,T.dashCost-fx.dashSave);d.face=dx>=0?1:-1;ev("dash",.7f);
  spawnBub(d.x-dx/L*20,d.y-dy/L*6,7,40);ev("bubble_emit",.5f,1.5f);shake=std::max(shake,1.5f);return true;
 }
 void toggleReturn(){returning=!returning;d.aimOn=false;ev(returning?"ui_confirm":"ui_back");if(returning){Pt h=homePoint();homeSet=h;setTarget(h.x,h.y);}}
 void down(float sx,float sy){
  stats.taps++;
  if(state==State::Result){if(endT>1.2f)events.push_back({Ev::Restart,nullptr,1,1,false});return;}
  if(state!=State::Dive)return;
  if(inBtn(sx,sy)){ptr={};ptr.on=true;ptr.sx=sx;ptr.sy=sy;ptr.x0=sx;ptr.y0=sy;ptr.t0=real;ptr.kind=PtrKind::Btn;stats.btnTaps++;ev("ui_tap",.5f);return;}   // 浮上は押し続けて決める（泡のタップと取り違えない）
  ripples.push_back({sx,sy,0});
  Pt w=toWorld(sx,sy);Fish* f=fishAt(w.x,w.y);
  ptr={};ptr.on=true;ptr.sx=sx;ptr.sy=sy;ptr.x0=sx;ptr.y0=sy;ptr.t0=real;ptr.kind=PtrKind::Undecided;ptr.fish=f;
  if(f){   // 魚を直接タップ＝狙いを付けて寄り、届いたら放つ（自動の泡）
   if(used()+SP[f->kind].slots>cap&&!makeRoom(SP[f->kind],true)){pop(L_full,f->x,f->y-20);ev("basket_full",.7f);basketBump=.3f;overT=.7f;ptr.on=false;return;}
   ptr.kind=PtrKind::Lock;d.aim=Aim{};d.aim.f=f;d.aimOn=true;ev("ui_tap",.6f);
  }
 }
private:
 void startCharge(Ptr&p,float dx,float dy){p.kind=PtrKind::Charge;d.aim=Aim{};d.aim.t=real-p.t0;d.aim.dx=dx;d.aim.dy=dy;d.aim.free=true;d.aimOn=true;ev("bubble_grow",.5f);}
public:
 void move(float sx,float sy){
  if(!ptr.on||state!=State::Dive)return;Ptr&p=ptr;
  p.moved=std::max(p.moved,hyp(sx-p.x0,sy-p.y0));p.sx=sx;p.sy=sy;
  if(p.kind==PtrKind::Undecided&&p.moved>T.dragB)startCharge(p,sx-p.x0,sy-p.y0);
  if(p.kind==PtrKind::Charge&&d.aimOn&&p.moved>T.dragB){d.aim.dx=sx-p.x0;d.aim.dy=sy-p.y0;}   // 引いた向きへ放つ
 }
 void up(float sx,float sy){
  if(!ptr.on){return;}Ptr p=ptr;ptr.on=false;if(state!=State::Dive)return;
  float held=real-p.t0;Pt w=toWorld(p.x0,p.y0);(void)w;
  if(p.kind==PtrKind::Btn)return;
  if(p.kind==PtrKind::Lock){
   if(d.aimOn&&d.aim.f==p.fish&&!d.aim.released){Aim&a=d.aim;a.released=true;
    if(held<T.holdB){a.mode=AimMode::Auto;a.level=SP[a.f->kind].size;a.wait=T.autoCharge[a.level]*fx.chargeMul;}
    else{a.mode=AimMode::Manual;a.level=levelFor(a.t);a.perfect=a.t-lvAt(a.level)<=T.perfectWin;}}
   return;
  }
  if(p.kind==PtrKind::Charge){if(d.aimOn&&d.aim.free){Aim a=d.aim;d.aimOn=false;int lv=levelFor(a.t);shootFree(a.dx,a.dy,lv,a.t-lvAt(lv)<=T.perfectWin);}return;}
  Pt wt=toWorld(sx,sy);   // タップ＝そこへ泳ぐ
  bool dbl=lastTapOn&&real-lastTapT<0.3f&&hyp(sx-lastTapSx,sy-lastTapSy)<34;
  d.aimOn=false;returning=false;setTarget(wt.x,wt.y);if(dbl)dash(wt.x-d.x,wt.y-d.y);
  lastTapOn=true;lastTapT=real;lastTapSx=sx;lastTapSy=sy;
 }
 // ---- 実機のボタン（StopWatch の A 黄・B 青。タッチと同じ決まりへ入る）
 // A 短く=進んでいる向きへ小の泡／A 押し続け=ため→離すと放つ／B 短く=ひと蹴りダッシュ／B 0.3 秒押し続け=浮上（押している間の進み具合は real-kb.t0）。結果の画面ではどちらでも次へ
 Pt heading()const{float L=hyp(d.vx,d.vy);if(L>16)return {d.vx/L,d.vy/L};return {float(d.face),0};}
 void keyDown(bool isB){
  stats.taps++;
  if(state==State::Result){if(endT>1.2f)events.push_back({Ev::Restart,nullptr,1,1,false});return;}
  if(state!=State::Dive)return;
  if(isB){kb={true,false,real};ev("ui_tap",.5f);}else{if(ka.on)return;ka={true,false,real};}
 }
 // 2 つのキーを同時に押した（設定を開く長押し）: 押していたキーの操作を、放つ・ダッシュ・浮上をせずに取り消す
 void keyCancel(){ka.on=kb.on=false;}
 void keyUp(bool isB){
  if(isB){
   if(!kb.on)return;Key k=kb;kb.on=false;if(state!=State::Dive||k.used)return;
   Pt h=heading();dash(h.x,h.y);   // 短く放した＝ダッシュ（空気 2・間隔 0.45 秒。足りないときは何も起きない）
  }else{
   if(!ka.on)return;Key k=ka;ka.on=false;if(state!=State::Dive)return;
   if(k.used){if(d.aimOn&&d.aim.free){Aim a=d.aim;d.aimOn=false;int lv=levelFor(a.t);shootFree(a.dx,a.dy,lv,a.t-lvAt(lv)<=T.perfectWin);}}
   else{Pt h=heading();shootFree(h.x,h.y,1,false);}   // 短く放した＝小の泡
  }
 }
 // 泡の軌跡（結晶の照準器）: 向き (dx,dy)・段 level で放った泡が壁で跳ね返る道を点で out へ返す（実際の泡と同じ速さ・跳ね返り・寿命。魚と重力の落ちは見ない）。戻りは点の数（折れ点を必ず含む・約 22px おき）
 int shotPath(float dx,float dy,int level,Pt*out,int maxn)const{
  float L=hyp(dx,dy);if(L<2){dx=float(d.face);dy=0;L=1;}const float ux=dx/L,uy=dy/L;if(maxn<2||level<1||level>3)return 0;
  float x=d.x+ux*24,y=d.y+uy*14-2;const float sp=T.shot*fx.shotMul*bfx.shotSpeed,dt=1.f/60;float vx=ux*sp,vy=uy*sp;
  float life=(T.reach[level]*fx.reachMul)/(T.shot*fx.shotMul),t=0;int b=0,n=0,step=0;const int bm=bounceMax();out[n++]={x,y};
  while(t<life&&n<maxn-1){
   const float ox=x,oy=y;x+=vx*dt;y+=vy*dt;t+=dt;
   if(solidAt(x,y)){if(b>=bm)break;if(!solidAt(x,oy))vy=-vy;else if(!solidAt(ox,y))vx=-vx;else{vx=-vx;vy=-vy;}x=ox;y=oy;++b;life+=.12f+fx.bounceLife;out[n++]={x,y};}
   else if(++step%4==0)out[n++]={x,y};
  }
  out[n++]={x,y};return n;
 }
 float lvAt(int lv)const{return T.lvAt[lv]*fx.chargeMul;}   // 段に届くまでのため時間（泡の力で短くなる）
 float ovr()const{return T.overcharge*fx.chargeMul;}
 int levelFor(float t)const{return t>=lvAt(3)?3:t>=lvAt(2)?2:1;}
 // 向きを付けて放つ泡。細い補助: 狙いの近く（±約 11 度）に魚がいればそちらへ寄せる
 void shootFree(float dx,float dy,int level,bool perfect){
  float L=hyp(dx,dy);if(L<2){dx=float(d.face);dy=0;L=1;}
  if(d.cool>0){d.queuedOn=true;d.qdx=dx;d.qdy=dy;d.qlevel=level;d.qperfect=perfect;return;}   // 先行入力（連射の間隔の中で押した分は次に出る）
  float ux=dx/L,uy=dy/L,ba=fx.assist;bool have=false;float bx=0,by=0;
  for(auto&f:fish)if(catchable(f)){float ox=f.x-d.x,oy=f.y-d.y,fl=hyp(ox,oy);if(fl<12||fl>(T.reach[level]*fx.reachMul)+20)continue;float an=std::acos(clampf((ox*ux+oy*uy)/fl,-1,1));if(an<ba){ba=an;bx=ox/fl;by=oy/fl;have=true;}}
  if(have){ux=bx;uy=by;}
  d.face=ux>=0?1:-1;float hx=d.x+ux*24,hy=d.y+uy*14-2;
  d.fireT=.32f;d.bx-=ux*(30+level*14);d.by-=uy*(30+level*14);d.cool=T.cool[level];
  air-=(T.cost[level]*fx.costMul);shots++;
  Shot s{hx,hy,ux*(T.shot*fx.shotMul*bfx.shotSpeed),uy*(T.shot*fx.shotMul*bfx.shotSpeed),nullptr,level,level>=2,perfect,0,(T.reach[level]*fx.reachMul)/(T.shot*fx.shotMul)};shotsLive.push_back(s);
  ev("bubble_emit",.7f+level*.1f,1.3f-level*.13f);spawnBub(hx,hy,2+level*2,50);ring(hx,hy,3,9+level*4,.16f,'w');
 }
private:
 void fire(Aim&a){
  Fish*f=a.f;float L=hyp(f->x-d.x,f->y-d.y);if(L==0)L=1;float hx=d.x+d.face*30,hy=d.y-2;
  d.face=f->x>=d.x?1:-1;d.fireT=.32f;d.bx-=(f->x-d.x)/L*46;d.by-=(f->y-d.y)/L*46;   // 反動
  air-=(T.cost[a.level]*fx.costMul);shots++;d.cool=T.cool[a.level];
  float L2=hyp(f->x-hx,f->y-hy);if(L2==0)L2=1;
  Shot s{hx,hy,(f->x-hx)/L2*(T.shot*fx.shotMul*bfx.shotSpeed),(f->y-hy)/L2*(T.shot*fx.shotMul*bfx.shotSpeed),f,a.level,a.mode==AimMode::Manual,a.perfect,0,1.4f};shotsLive.push_back(s);
  ev("bubble_emit",1,1.25f-a.level*.12f);spawnBub(hx,hy,3+a.level*2,50);ring(hx,hy,3,10+a.level*4,.18f,'w');
  d.aimOn=false;
 }
public:
 // かごが一杯でも、より値打ちのある魚なら安い魚を自動で逃がして入れ替える（メニューを開かせない）
 bool makeRoom(const Spec&sp,bool dry=false){
  int need_=used()+sp.slots-cap;std::vector<int> order(cargo.size());for(size_t i=0;i<order.size();i++)order[i]=int(i);
  std::stable_sort(order.begin(),order.end(),[&](int a,int b){return cargo[a].val<cargo[b].val;});
  int freed=0,lost=0;std::vector<int> out;
  for(int i:order){if(freed>=need_)break;freed+=SP[cargo[i].kind].slots;lost+=cargo[i].val;out.push_back(i);}
  if(freed<need_||lost>=sp.value)return false;if(dry)return true;
  std::sort(out.begin(),out.end(),std::greater<int>());
  for(int i:out){Cargo c=cargo[i];cargo.erase(cargo.begin()+i);score-=c.val;released.push_back({c.kind,0,int(released.size())});}
  ev("fish_release",.6f);return true;
 }
private:
 void resolve(Shot&s){
  int lv=s.level;std::vector<Fish*> hits;
  if(s.manual&&lv>=2){for(auto&g:fish)if(catchable(g)&&hyp(g.x-s.x,g.y-s.y)<=(T.area[lv]*fx.areaMul)+SP[g.kind].r*.5f)hits.push_back(&g);}
  else if(s.hit&&catchable(*s.hit))hits.push_back(s.hit);
  if(s.hit&&catchable(*s.hit)&&std::find(hits.begin(),hits.end(),s.hit)==hits.end())hits.push_back(s.hit);
  std::stable_sort(hits.begin(),hits.end(),[&](Fish*a,Fish*b){return hyp(a->x-s.x,a->y-s.y)<hyp(b->x-s.x,b->y-s.y);});
  int n=0;bool small=false;
  for(Fish* g:hits){
   const Spec&sp=SP[g->kind];
   if(sp.size>lv){small=true;continue;}
   if(used()+sp.slots>cap&&!makeRoom(sp)){pop(L_full,g->x,g->y-18);ev("basket_full",.7f);basketBump=.3f;overT=.7f;continue;}
   pending+=sp.slots;g->state=FS::Wrap;g->st=-n*0.07f;g->lv=std::max(sp.size,1);g->perfect=s.perfect&&g==s.hit&&sp.size==lv;g->sneak=g==s.hit&&s.sneak;g->multi=0;g->vx=g->vy=0;n++;
  }
  if(n>=2){for(Fish*g:hits)if(g->state==FS::Wrap)g->multi=n;bestMulti=std::max(bestMulti,n);ev("multi_catch",.8f);PopOpt o=numOpt(n,"x",1.3f);o.big=true;pop(L_matome,s.x,s.y-34,o);}
  if(n&&s.manual&&lv>=2&&fx.blast.on())bubbleBlast(s.x,s.y);   // 溜めの泡の上位: 爆発
  if(n)ring(s.x,s.y,4,(s.manual?(T.area[lv]*fx.areaMul):0)+14,.22f,'w');else popFx(s.x,s.y,lv-1,4,(s.manual?(T.area[lv]*fx.areaMul):0)+14,.22f,'r');
  if(!n){   // 外れたら弾ける（連鎖は切らない。群れは散る）
   misses++;if(s.hit||s.dodged)ev("bubble_miss",.7f,1.2f);else ev("bubble_pop",.5f);spawnBub(s.x,s.y,5+lv*2,60);
   if(small)pop(L_small,s.x,s.y-16);else if(s.dodged)pop(L_miss,s.x,s.y-16);
   for(auto&sc:schools)if(hyp(sc.cx-s.x,sc.cy-s.y)<70)sc.scare=.7f;
   if(small&&s.hit->kind==Star)ev("starbubble_resonance",.5f);
  }
 }
 void onWrap(Fish&g){   // 包んだ瞬間＝手応えの中心
  const Spec&sp=SP[g.kind];
  chain=chainT>0?chain+1:1;chainT=T.chainWin;bestChain=std::max(bestChain,chain);
  float mult=(g.perfect?1.5f:1.f)*(g.sneak?1.3f:1.f)*(1+.1f*float(std::min(chain-1,5)));
  if(wx==Wx::Storm&&g.multi>=2)mult*=1+.1f*float(std::min(g.multi,5)-1);   // 嵐: まとめ取りの加点（売値そのものは上げない）
  if(sea12&&g.zone>=0){const BiomeFx zf=biomeFx(zoneBio(g.zone));if(zf.depthValue>0){const float top=float((SEA_OFF+3)*TILE),span=float((ROWS-1)*TILE)-top;mult*=1.f+zf.depthValue*clampf((g.y-top)/span,0,1);}}   // 海溝: 深いほど高い魚
  g.val=int(std::lround(sp.value*mult/5))*5;
  if(g.ally){g.val*=g.amt;spawnSpark(g.x,g.y,3,'w',60);spawnBub(g.x,g.y,2,40);ev("bubble_wrap",.3f,std::min(1.9f,1+.06f*float(chain-1)));return;}   // 仲間・爆発・爆雷の束: コンボには数えるが、止め・揺れ・札は出さない（潜水士の手応えを埋めない）
  if(g.perfect)perfects++;if(g.sneak)sneaks++;
  freeze=std::max(freeze,T.hitstop[sp.size]+(g.perfect?.03f:0));shake=std::max(shake,1.5f+sp.size*1.3f+(g.perfect?1:0));
  char col=g.kind==Star?'s':g.perfect?'g':'w';
  spawnSpark(g.x,g.y,6+sp.size*5,col,80+sp.size*30);spawnBub(g.x,g.y,4+sp.size*2,50);popFx(g.x,g.y,sp.size>=3?2:1,T.ringR[sp.size],T.ringR[sp.size]+16,.25f,col);
  ev("bubble_wrap",.9f,std::min(1.9f,1+.09f*float(chain-1)));ev(CHAIN_SFX[std::min(chain,6)-1],.55f);
  if(g.kind==Star){flash=.5f;ev("starbubble_first");ev("jingle.discovery",.7f);PopOpt o;o.big=true;o.max=1.6f;pop(L_hoshi,g.x,g.y-40,o);}
  else if(g.perfect){PopOpt o;o.big=true;pop(L_pittari,g.x,g.y-30,o);ev("beacon_chime",.6f,1.3f);ev("perfect",.7f);}
  else if(g.sneak){PopOpt o;o.big=true;pop(L_fuiuchi,g.x,g.y-30,o);}
  if(chain>=2){pops.erase(std::remove_if(pops.begin(),pops.end(),[](const Pop&q){return q.label==L_rensa;}),pops.end());pop(L_rensa,g.x+4,g.y-46,numOpt(chain,"x",1,'g'));}   // れんさの札は 1 枚だけ（多くの魚を一度に取っても重ならない）
  if(stats.firstCatch<0)stats.firstCatch=time;stats.catches.push_back(time);
 }
 void onBasket(Fish&g){
  const Spec&sp=SP[g.kind];pending-=sp.slots;cargo.push_back({g.kind,g.val,g.perfect,g.sneak,g.sp,g.amt,g.seen,g.src});score+=g.val;g.state=FS::Gone;(g.src==1?byAlly:g.src==2?byBlast:g.src==3?byMine:byDiver)+=uint64_t(g.amt);
  if(g.kind==Star)starMask|=uint16_t(1u<<std::min(11,std::max(0,g.zone)));
  basketBump=.28f;fillT=.3f;ev(g.kind==Star?"basket_star_leak":"basket_in",g.src?.4f:.8f,std::min(1.8f,1+.07f*float(chain-1)));
  if(!(g.src&&pops.size()>10)){Pop p{};p.label=L_NONE;p.sx=vs.coinX;p.sy=vs.coinY;p.t=0;p.max=.9f;p.hasNum=true;p.num=g.val;p.pre="+Y";p.col='g';p.screen=true;pops.push_back(p);}
  if(used()>=cap)ev("jingle.catch",.6f);
 }
 // ---- 仲間の艇・爆発・爆雷（WORLD_PLAN 4c・P4e）。艇は潜水士と同じ「包む→飛ぶ→かご」の道で魚を入れる（コンボ・売上は同じ。図鑑は潜水士に映った魚だけ）。
 // 艇は空気を使わず、帰還ラインにも関わらない。かごは潜水士と共有で、艇は「潜水士の分の枠（allyReserve）」を残して止まる。
 // 数: 艇の 1 匹は n 匹ぶん（n=fx.ally.amount）。群れ倍率（fx.herd）は売るとき Game::earn が 1 回だけ掛ける。ここ（決まりの側）では掛けない（数の見せ方だけが読む）
 int allyReserve()const{return std::max(2,cap/4);}
 bool allyRoom(const Spec&sp)const{return used()+sp.slots+allyReserve()<=cap;}
 bool inView(float x,float y)const{return x>=cam.x-8&&x<=cam.x+float(vs.w)+8&&y>=cam.y-8&&y<=cam.y+float(vs.h)+8;}
 bool allyCatchable(const Fish&f,bool shrimp)const{   // 星ものは潜水士の大きな泡だけ。エビ型は穴に隠れたタコも
  if(f.kind==Star||f.ghost)return false;if(catchable(f))return true;return shrimp&&f.kind==Tako&&f.state==FS::Hidden;
 }
 bool crevice(const Fish&f)const{return solidAt(f.x-30,f.y)||solidAt(f.x+30,f.y)||solidAt(f.x,f.y-30)||solidAt(f.x,f.y+30);}   // 岩の隙間
 // 魚を包んで かごへ飛ばす。n=その魚 1 匹が数える数・delay=包むまでの待ち・reserve=潜水士の分の枠を残すか（艇・爆雷は残す／潜水士の爆発は残さない）
 bool grab(Fish&f,int n,float delay,uint8_t src,bool reserve=true){
  const Spec&sp=SP[f.kind];if(reserve?!allyRoom(sp):used()+sp.slots>cap)return false;
  pending+=sp.slots;f.state=FS::Wrap;f.st=-delay;f.lv=std::max(sp.size,1);f.perfect=false;f.sneak=false;f.multi=0;f.vx=f.vy=0;
  f.ally=true;f.amt=std::max(1,std::min(24,n));f.src=src;f.seen=inView(f.x,f.y);return true;
 }
 // 取った数の勢いのある字（+1.2K）。群れ倍率込みの数・多いときは魚の塊も
 void countPop(float x,float y,uint64_t fishN,Kind k){
  const uint64_t shown=satMul64(fishN,std::max<uint32_t>(1,fx.herd));if(shown<2||pops.size()>18)return;
  Pop p{};p.label=L_NONE;p.x=x;p.y=y;p.t=0;p.max=shown>=100?1.4f:1.f;p.col='g';p.big=shown>=100;p.txt[0]='+';fmtCount(shown,p.txt+1,sizeof p.txt-1);pops.push_back(p);
  if(shown>=10&&clumps.size()<5)clumps.push_back({x,y+8,0,1.1f,shown,k});
 }
 // (cx,cy) から r の中の魚を近い順に take 束まで捕まえる。戻りは捕まえた束の数
 int allyGrabAround(const Ally&a,float cx,float cy,float r,int take,uint8_t src=1,int n=-1,bool reserve=true,float delay0=0.f){
  const bool shrimp=a.type==2&&src==1;int got=0;Kind k=Aji;const int nn=n<0?fx.ally.amount:n;
  for(int i=0;i<take;i++){
   Fish*b=nullptr;float bd=r;for(auto&f:fish){if(!allyCatchable(f,shrimp))continue;const float dd=hyp(f.x-cx,f.y-cy);if(dd<bd){bd=dd;b=&f;}}
   if(!b||!grab(*b,nn,delay0+float(got)*.06f,src,reserve))break;k=b->kind;++got;
  }
  if(got)countPop(cx,cy-18,uint64_t(got)*uint64_t(nn),k);
  return got;
 }
 void initAllies(){
  allies.clear();const AllyFx&A=fx.ally;
  for(int i=0;i<A.count&&i<AllyMax;i++){Ally a;a.type=uint8_t(A.type[size_t(i)]%AllyTypes);a.dir=(i&1)?-1:1;a.drop=3.f+float(i)*1.3f;
   const Pt p=nearestOpen(d.x+(float(i)-float(A.count)*.5f)*22.f,d.y-18.f);a.x=p.x;a.y=p.y;a.face=d.face;allies.push_back(a);}
 }
public:
 float allyDark(const Ally&a)const{   // 暗い所・夜の働きの落ち（0..1）。灯りの段が高いほど軽い（段 3 で 16%）
  if(!sea12)return 0.f;const float br=float(ambient16(a.y,darkNow()))/16.f;if(br>=.5f)return 0.f;return (.5f-br)*2.f*(1.f-.28f*float(fx.ally.lightTier));
 }
private:
 void allyMoveTo(Ally&a,float tx,float ty,float spd,float dt){
  if(a.wpT>0){a.wpT-=dt;tx=a.wx;ty=a.wy;}
  const float dx=tx-a.x,dy=ty-a.y,L=hyp(dx,dy),want=L>1.f?std::min(spd,L*4.f+10.f):0.f,k=std::min(1.f,dt*5.f);
  a.vx+=((L>0?dx/L*want:0.f)-a.vx)*k;a.vy+=((L>0?dy/L*want:0.f)-a.vy)*k;
  const float nx=a.x+a.vx*dt,ny=a.y+a.vy*dt;
  if(clearBox(nx,a.y,8))a.x=nx;else a.vx*=-.2f;if(clearBox(a.x,ny,8))a.y=ny;else a.vy*=-.2f;
  if(std::fabs(a.vx)>10)a.face=a.vx>0?1:-1;
  if(L>24&&hyp(a.vx,a.vy)<spd*.25f)a.stuck+=dt;else a.stuck=0;
  if(a.stuck>.7f){a.stuck=0;const auto pth=findPath(a.x,a.y,tx,ty);if(!pth.empty()){a.wx=pth[0].x;a.wy=pth[0].y;a.wpT=.5f;}}   // 岩に詰まったら、経路の次の点へ少し寄り道
 }
 // 画面の中の、まとまった群れの中心の魚（kindOnly<0 なら種類を問わない）。max 個数を返す
 Fish* denseFish(float cx,float cy,float r,float rad,int kindOnly,int&best){
  Fish*t=nullptr;best=1;
  for(auto&f:fish){if(!allyCatchable(f,false)||(kindOnly>=0&&int(f.kind)!=kindOnly)||hyp(f.x-cx,f.y-cy)>r)continue;
   int c=0;for(auto&g:fish)if(allyCatchable(g,false)&&(kindOnly<0||int(g.kind)==kindOnly)&&hyp(g.x-f.x,g.y-f.y)<rad)++c;if(c>best){best=c;t=&f;}}
  return t;
 }
 void updAlly(Ally&a,int idx,float dt){
  const AllyFx&A=fx.ally;const int ty=a.type;a.anim+=dt;a.cool=std::max(0.f,a.cool-dt);
  if(!clearBox(a.x,a.y,5)||hyp(a.x-d.x,a.y-d.y)>420){const Pt p=nearestOpen(d.x+(float(idx)-float(A.count)*.5f)*20.f,d.y-24.f);a.x=p.x;a.y=p.y;a.vx=a.vy=0;a.wpT=0;a.mode=0;a.ready=false;}   // 迷ったら潜水士のそばへ戻る
  const float dk=allyDark(a),spd=ALLY_SPD[ty]*A.speedMul,rng=ALLY_RNG[ty]*A.rangeMul*(1.f-.55f*dk),take=float(ALLY_TAKE[ty]);(void)take;
  const float ang=float(idx)*6.2832f/float(std::max(1,A.count))+time*.35f;
  const float hx=d.x+std::cos(ang)*(44.f+float(idx)*5.f),hy=d.y-10.f+std::sin(ang)*(26.f+float(idx)*3.f);   // 付いて来る位置（潜水士のまわりを回る）
  const int tk=ALLY_TAKE[ty];
  switch(ty){
   case 0:{   // 小舟: 潜水士のそばの、近くの 1 匹
    Fish*t=nullptr;float bd=rng;
    for(auto&f:fish)if(allyCatchable(f,false)){const float dd=hyp(f.x-d.x,f.y-d.y);if(dd<bd){bd=dd;t=&f;}}
    if(t){allyMoveTo(a,t->x,t->y,spd,dt);if(a.cool<=0&&hyp(t->x-a.x,t->y-a.y)<16&&allyGrabAround(a,t->x,t->y,18,tk))a.cool=ALLY_CD[0];}
    else allyMoveTo(a,hx,hy,spd,dt);
    break;}
   case 1:{   // はくちょう: 群れの端から端へ横切って、網でまとめる
    a.beam+=dt;
    if(a.mode==0){
     a.sx-=dt;
     if(a.sx<=0){a.sx=.3f;int bn;Fish*t=denseFish(d.x,d.y,rng*2.2f,44.f,Aji,bn);
      if(t){a.dir=t->x>a.x?1:-1;a.px=t->x-float(a.dir)*62.f;a.py=t->y;a.sy=t->x+float(a.dir)*62.f;a.mode=1;a.beam=0;}}
     if(a.mode==0)allyMoveTo(a,hx,hy,spd,dt);
    }
    if(a.mode==1){allyMoveTo(a,a.px,a.py,spd,dt);if(hyp(a.x-a.px,a.y-a.py)<12||a.beam>3.f){a.mode=2;a.beam=0;}}
    if(a.mode==2){   // 網を引いて横切る
     allyMoveTo(a,a.sy,a.py,spd*1.1f,dt);
     if(a.cool<=0&&allyGrabAround(a,a.x+float(a.dir)*8.f,a.y,26.f,tk))a.cool=ALLY_CD[1];
     if(std::fabs(a.x-a.sy)<10||a.beam>4.f){a.mode=0;a.sx=.5f;}}
    break;}
   case 2:{   // エビ型: 岩の隙間・穴の魚と宝箱
    Fish*t=nullptr;float bs=1e9f;
    for(auto&f:fish){if(!allyCatchable(f,true))continue;const float dd=hyp(f.x-d.x,f.y-d.y);if(dd>rng)continue;
     const bool hole=f.kind==Tako||crevice(f);if(!hole&&dd>rng*.45f)continue;const float sc=dd+(hole?0.f:rng*.5f);if(sc<bs){bs=sc;t=&f;}}
    if(t){allyMoveTo(a,t->x,t->y,spd,dt);if(a.cool<=0&&hyp(t->x-a.x,t->y-a.y)<17&&allyGrabAround(a,t->x,t->y,20,tk))a.cool=ALLY_CD[2];}
    else allyMoveTo(a,hx,hy,spd,dt);
    break;}
   case 3:{   // マンタ型: 画面を速く往復して、触れた魚を取る
    const float half=190.f*std::max(.7f,std::min(1.7f,A.rangeMul))*(1.f-.3f*dk),tx=d.x+float(a.dir)*half,tyy=d.y+std::sin(time*1.6f+float(idx))*55.f;
    allyMoveTo(a,tx,tyy,spd,dt);if(std::fabs(a.x-tx)<24)a.dir=-a.dir;
    if(a.cool<=0&&allyGrabAround(a,a.x,a.y,22.f*std::sqrt(A.rangeMul)*(1.f-.4f*dk),tk))a.cool=ALLY_CD[3];
    break;}
   case 4:{   // 深海の鐘: 止まって、光で周りの魚を吸い寄せる
    if(!a.ready||hyp(a.px-d.x,a.py-d.y)>150){const Pt p=nearestOpen(d.x+float(idx%2?-1:1)*(62.f+float(idx)*8.f),d.y-34.f);a.px=p.x;a.py=p.y;a.ready=true;a.beam=0;}
    allyMoveTo(a,a.px,a.py,spd,dt);a.beam+=dt;const bool pull=std::fmod(a.beam,2.6f)<1.6f;a.mode=pull?1:0;
    if(pull){
     for(auto&f:fish){if(!allyCatchable(f,false))continue;const float L=hyp(a.x-f.x,a.y-f.y);if(L>=rng||L<8.f)continue;
      const float st=64.f*dt,nx=f.x+(a.x-f.x)/L*st,ny=f.y+(a.y-f.y)/L*st;if(clearBox(nx,f.y,6))f.x=nx;if(clearBox(f.x,ny,6))f.y=ny;}
     if(a.cool<=0&&allyGrabAround(a,a.x,a.y,16.f,tk))a.cool=ALLY_CD[4];}
    break;}
   default:{   // 星船の脱出艇: 群れの上へ行き、光線で吸い上げる
    a.beam+=dt;
    if(a.mode==0){a.sx-=dt;
     if(a.sx<=0&&a.cool<=0){a.sx=.35f;int bn;Fish*t=denseFish(d.x,d.y,rng,46.f,-1,bn);if(t){a.px=t->x;a.py=t->y;a.mode=1;a.beam=0;}}
     if(a.mode==0)allyMoveTo(a,hx,hy,spd,dt);}
    if(a.mode==1){allyMoveTo(a,a.px,a.py-54.f,spd,dt);if(hyp(a.x-a.px,a.y-(a.py-54.f))<10||a.beam>3.f){a.mode=2;a.beam=0;}}
    if(a.mode==2){   // 光線: 0.7 秒かけて群れを寄せ、終わりにまとめて吸い上げる
     a.vx*=.8f;a.vy*=.8f;const float rr=40.f*std::sqrt(A.rangeMul);
     for(auto&f:fish){if(!allyCatchable(f,false))continue;const float L=hyp(a.px-f.x,a.py-f.y);if(L>=rr||L<4.f)continue;const float st=95.f*dt,nx=f.x+(a.px-f.x)/L*st,ny=f.y+(a.py-f.y)/L*st;if(clearBox(nx,f.y,6))f.x=nx;if(clearBox(f.x,ny,6))f.y=ny;}
     if(a.beam>=.7f){allyGrabAround(a,a.px,a.py,rr*.8f,tk);a.mode=0;a.cool=ALLY_CD[5];a.sx=.4f;}}
    break;}
  }
  // 腕: 星のかけらを拾う（エビ型は元から腕がある）
  const float arm=A.arm+(ty==2?24.f:0.f);
  if(arm>0)for(auto&sh:shards)if(!sh.got&&hyp(sh.x-a.x,sh.y-a.y)<arm){sh.got=true;shardCount++;score+=int(10*bfx.shardMul);ev("shard_pick",.3f,1.2f);spawnSpark(sh.x,sh.y,4,'s',60);}
  // 爆雷をまく: 魚が近くにいるときだけ
  if(fx.blast.mine>0){a.drop-=dt;
   if(a.drop<=0){bool nearFish=false;for(auto&f:fish)if(allyCatchable(f,false)&&hyp(f.x-a.x,f.y-a.y)<100.f){nearFish=true;break;}
    if(nearFish&&int(mines.size())<mineMax()){mines.push_back({a.x,a.y+6.f,0,0,0,-1.f,0,false});a.drop=6.5f;spawnBub(a.x,a.y+6.f,2,20);}else a.drop=.8f;}}
 }
 bool allyChestNear(float x,float y)const{for(auto&a:allies)if((fx.ally.chest||a.type==2)&&hyp(a.x-x,a.y-y)<30.f+fx.ally.arm+(a.type==2?24.f:0.f))return true;return false;}
 // ---- 爆雷
 int mineMax()const{return std::min(14,2+2*int(fx.blast.mines));}
 float mineR()const{return 40.f+7.f*float(fx.blast.mine)+16.f*float(fx.blast.big);}
 static float chainMul(int k){return std::min(5.f,1.f+.25f*float(std::max(1,k)-1));}   // 連鎖の k 番目の倍率（1 番目 ×1・5 番目 ×2・17 番目で ×5）
 // 爆発 1 回: (x,y) から R の中の魚を take 束まで、n 匹ぶんずつ捕まえる。戻りは捕まえた匹の数（画面の魚の数）
 uint64_t explodeAt(float x,float y,float R,int take,int n,uint8_t src,int chainNo,bool reserve,float delay0){
  uint64_t got=0;int cnt=0;Kind kind=Aji;Ally dummy;
  for(int i=0;i<take;i++){
   Fish*b=nullptr;float bd=R;for(auto&f:fish){if(!allyCatchable(f,false))continue;const float dd=hyp(f.x-x,f.y-y);if(dd<bd){bd=dd;b=&f;}}
   if(!b||!grab(*b,n,delay0+float(cnt)*.05f,src,reserve))break;kind=b->kind;got+=uint64_t(std::max(1,std::min(24,n)));++cnt;
  }
  (void)dummy;ring(x,y,6,R,.32f,'g');popFx(x,y,2,6,R,.3f,'w');spawnSpark(x,y,8,'g',130);   // 演出は軽く（輪 1・弾け 1・火花 8）
  shake=std::max(shake,src==2?2.5f:1.6f);flash=std::max(flash,.12f);ev("wall_bump",.7f,.8f);ev("multi_catch",.5f);
  if(cnt){countPop(x,y-22,got,kind);bestBlastFish=std::max<uint64_t>(bestBlastFish,got);}
  for(auto&m:mines)if(m.fuse==-1.f&&hyp(m.x-x,m.y-y)<R){m.fuse=.1f;m.chain=chainNo+1;}   // 爆発は近くの爆雷を誘爆させる
  return got;
 }
 uint64_t bestBlastFish=0;
 void mineBoom(size_t i){
  const Mine m=mines[i];const int k=std::max(1,m.chain);bestMineChain=std::max(bestMineChain,k);
  const int n=std::max(1,int(std::lround(float(1+fx.blast.big)*chainMul(k))));
  explodeAt(m.x,m.y,mineR(),5+int(fx.blast.mines),n,3,k,true,0.f);
  if(fx.blast.link>0){const float lr=mineR()*(1.15f+.25f*float(fx.blast.link));   // 誘爆: 周りの爆雷へ連鎖
   for(size_t j=0;j<mines.size();j++)if(j!=i&&mines[j].fuse==-1.f&&hyp(mines[j].x-m.x,mines[j].y-m.y)<lr){mines[j].fuse=.12f;mines[j].chain=k+1;}}
 }
 void updMines(float dt){
  for(auto&m:mines){m.t+=dt;
   if(m.fuse==-1.f){   // 漂う（ゆっくり上へ・横に揺れる）
    m.vx=std::sin(m.t*.7f+m.y*.013f)*6.f;m.vy=-6.f+std::sin(m.t*1.3f+m.x*.01f)*4.f;
    const float nx=m.x+m.vx*dt,ny=m.y+m.vy*dt;if(!solidAt(nx,m.y))m.x=nx;if(!solidAt(m.x,ny))m.y=ny;
    if(m.t>45.f){m.fuse=-3.f;spawnBub(m.x,m.y,3,30);}   // 使われない爆雷は 45 秒で消える
   }else if(m.fuse>=0.f){m.fuse-=dt;if(m.fuse<=0.f)m.fuse=-9.f;}
  }
  for(size_t i=0;i<mines.size();i++)if(mines[i].fuse==-9.f)mineBoom(i);
  mines.erase(std::remove_if(mines.begin(),mines.end(),[](const Mine&m){return m.fuse==-9.f||m.fuse==-3.f;}),mines.end());
 }
 // 泡の爆発（溜めの泡の上位）: 当たった所を中心に周りの魚を吹き飛ばし、連鎖で次の群れへ移る
 void bubbleBlast(float x,float y){
  const BlastFx&B=fx.blast;float R=52.f+9.f*float(B.range);const int take=3+2*int(B.blast);const int n0=1+(int(B.blast)-1)/2;float cx=x,cy=y;++blasts;
  for(int k=0;k<=int(B.chain);k++){
   if(k>0){Fish*t=nullptr;int bn=0;const float cr=118.f+12.f*float(B.chain);
    for(auto&f:fish)if(allyCatchable(f,false)){const float dd=hyp(f.x-cx,f.y-cy);if(dd>=cr||dd<R*.5f)continue;int c=0;for(auto&g:fish)if(allyCatchable(g,false)&&hyp(g.x-f.x,g.y-f.y)<R*.8f)++c;if(c>bn){bn=c;t=&f;}}
    if(!t)break;cx=t->x;cy=t->y;R*=.92f;}
   const int n=std::max(1,int(std::lround(float(n0)*chainMul(k+1))));
   if(!explodeAt(cx,cy,R,take,n,2,k+1,false,float(k)*.12f)&&k>0)break;
  }
 }
 void countTick(float dt){
  uint64_t n=0;for(auto&c:cargo)n+=uint64_t(c.n);const double tgt=double(satMul64(n,std::max<uint32_t>(1,fx.herd)));
  if(tgt>shownCount+.5)countBump=.45f;shownCount+=(tgt-shownCount)*std::min(1.0,double(dt)*7.0);if(std::fabs(tgt-shownCount)<.6)shownCount=tgt;countBump=std::max(0.f,countBump-dt);
 }
 // ---- 魚
 void moveFish(Fish&f,float dt,float h=6){
  float nx=f.x+f.vx*dt,ny=f.y+f.vy*dt;
  if(clearBox(nx,f.y,h))f.x=nx;else f.vx*=-.5f;
  if(clearBox(f.x,ny,h))f.y=ny;else f.vy*=-.5f;
 }
 void jet(Fish&f,const Pt*away=nullptr){
  float ax=away?away->x:d.x,ay=away?away->y:d.y,L=hyp(f.x-ax,f.y-ay);if(L==0)L=1;float bs=-1e9f,bx=0,by=0;
  for(int i=0;i<12;i++){
   float a=i/12.f*6.283f,ux=std::cos(a),uy=std::sin(a),fr=0;
   while(fr<130&&clearBox(f.x+ux*(fr+10),f.y+uy*(fr+10),9))fr+=10;
   float sc=fr+70*(ux*(f.x-ax)/L+uy*(f.y-ay)/L);
   if(sc>bs){bs=sc;bx=ux;by=uy;}
  }
  f.state=FS::Jet;f.st=0;f.vx=bx*330;f.vy=by*330;f.face=bx>=0?-1:1;
  if(f.kind==Ika)ev("squid_ink",.55f);else ev("bubble_emit",.4f,.7f);
  for(int i=0;i<6;i++){Part p{};p.k=PK::Ink;p.x=f.x+(rnd()-.5f)*10;p.y=f.y+(rnd()-.5f)*10;p.vx=(rnd()-.5f)*20;p.vy=-6;p.max=1;p.r=i==0?5.f:4.f;addPart(p);}   // 最初の 1 つ（r=5）だけが大きな墨の絵の雲
 }
 void updFish(Fish&f,float dt){
  float dd=hyp(f.x-d.x,f.y-d.y),dspeed=hyp(d.vx,d.vy);bool dashing=hyp(d.bx,d.by)>60;
  f.anim+=dt*(f.state==FS::Jet||f.state==FS::Scare?14:7);f.st+=dt;
  if(f.state==FS::Wrap){if(!f.wrapped&&f.st>=0){f.wrapped=true;onWrap(f);}if(f.st>=T.wrapT){f.state=FS::Fly;f.st=0;f.fx=f.x;f.fy=f.y;}return;}
  if(f.state==FS::Fly){if(f.st>=T.flyT)onBasket(f);return;}
  if(f.state==FS::Gone)return;
  if(f.kind==Aji&&f.school>=0&&size_t(f.school)<schools.size()){   // 群れの無い鯵（試験の場面など）は群れの式を使わない（schools[-1] を読んでいた）
   School&s=schools[f.school];float a=float(f.i)/f.n*6.283f;
   float tx=s.cx+std::cos(a+s.ph*.9f)*17,ty=s.cy+std::sin(a*1.3f+s.ph*1.2f)*9,sp=s.flow!=0?std::max(46.f,std::fabs(s.flow)+16.f):46.f,k=3;
   if(s.scare>0){float L=dd?dd:1;tx=f.x+(f.x-d.x)/L*60+std::cos(a)*30;ty=f.y+(f.y-d.y)/L*40+std::sin(a)*30;sp=150;k=7;f.state=FS::Scare;}else f.state=FS::Swim;
   float L=hyp(tx-f.x,ty-f.y);if(L==0)L=1;float v=std::min(sp,L*3);
   f.vx+=((tx-f.x)/L*v-f.vx)*std::min(1.f,dt*k);f.vy+=((ty-f.y)/L*v-f.vy)*std::min(1.f,dt*k);
   if(std::fabs(f.vx)>6)f.face=f.vx>0?1:-1;moveFish(f,dt);
  }else if(f.kind==Ika){
   if(f.state==FS::Idle){
    f.turn-=dt;if(f.turn<=0){f.face=-f.face;f.turn=3+rnd()*1.6f;}
    f.vx+=(f.face*7-f.vx)*dt*2;f.vy=std::sin(time*2+f.x)*5+(f.hy-f.y)*.6f;moveFish(f,dt,9);
    const float se=sense();bool front=(d.x-f.x)*f.face>0,see=dd<26*se||(dd<132*se&&(front||dashing)&&los(f.x,f.y,d.x,d.y,2));   // 霧は気づく距離が短い
    if(see&&state==State::Dive){f.state=FS::Windup;f.st=0;f.alert=true;PopOpt o;o.pre="!";o.max=.5f;o.col='r';pop(L_NONE,f.x,f.y-22,o);ev("fish_bite",.35f,1.4f);}
   }else if(f.state==FS::Windup){f.vx*=.8f;f.vy*=.8f;if(f.st>.34f)jet(f);}
   else if(f.state==FS::Jet){f.vx*=1-dt*3.2f;f.vy*=1-dt*3.2f;moveFish(f,dt,9);if(f.st>.5f){f.state=FS::Tired;f.st=0;}if(rnd()<dt*20){Part p{};p.k=PK::Ink;p.x=f.x;p.y=f.y;p.vy=-4;p.max=.8f;p.r=3;addPart(p);}}
   else if(f.state==FS::Tired){f.vx*=.9f;f.vy=6;moveFish(f,dt,9);if(f.st>2.1f){f.state=FS::Idle;f.alert=false;f.hy=f.y;f.turn=2.5f;f.face=d.x>f.x?-1:1;}}
  }else if(f.kind==Tako){
   // 待ち伏せ: 潜水士がじっとしていると出てくる。動くと引っこむ
   bool calm=d.still>1.15f||dd>170;
   if(f.state==FS::Hidden){f.out=std::max(0.f,f.out-dt*5);if(calm&&f.st>.8f&&state==State::Dive){f.state=FS::Out;f.st=0;if(dd<170){pop(L_deta,f.hx,f.hy-34);ev("octopus_out",.6f);}}}
   else if(f.state==FS::Out){f.out=std::min(1.f,f.out+dt*4);if(dspeed>30&&dd<150&&dd>0){f.warn+=dt;if(f.warn>.42f){f.state=FS::Hidden;f.st=0;f.warn=0;}}else f.warn=0;}
   f.x=f.hx;f.y=f.hy-4-f.out*14;
  }else if(f.kind==Star){
   f.ph+=dt;float cyc=std::fmod(f.ph,5.2f);f.ghost=cyc>3.7f;f.ghostIn=clampf((3.7f-cyc)/.5f,0,1);
   float ox=f.x;f.x=f.cx+std::cos(f.ph*.7f)*64;f.y=f.cy+std::sin(f.ph*1.4f)*22;f.face=f.x>=ox?1:-1;
  }
 }
 void updSchool(School&s,float dt){
  s.ph+=dt;s.scare=std::max(0.f,s.scare-dt);
  if(s.flow!=0){   // 流れに乗る群れ: 中心が流れる。端で折り返す（群れの魚も同じだけ運ぶ）
   s.hx+=s.flow*dt;float shift=0;if(s.flow>0&&s.hx>s.x1)shift=s.x0-s.x1;else if(s.flow<0&&s.hx<s.x0)shift=s.x1-s.x0;
   if(shift!=0){s.hx+=shift;for(auto&f:fish)if(f.school>=0&&&schools[size_t(f.school)]==&s)f.x+=shift;}
  }
  s.cx=s.hx+std::cos(s.ph*.23f)*s.ax;s.cy=s.hy+std::sin(s.ph*.41f)*s.ay;
  float dd=hyp(s.cx-d.x,s.cy-d.y);const float se=sense();
  if(state==State::Dive&&s.scare<=0&&(dd<40*se||(dd<90*se&&hyp(d.bx,d.by)>70))){s.scare=.75f;ev("bubble_emit",.25f,1.8f);}
 }
 void updFx(float dt){
  for(auto&p:parts){p.life+=dt;p.x+=p.vx*dt;p.y+=p.vy*dt;if(p.k==PK::Spark){p.vx*=1-dt*4;p.vy*=1-dt*4;}}
  parts.erase(std::remove_if(parts.begin(),parts.end(),[](const Part&p){return p.life>=p.max;}),parts.end());
  if(parts.size()>260)parts.erase(parts.begin(),parts.begin()+(parts.size()-260));
  for(auto&p:pops)p.t+=dt;pops.erase(std::remove_if(pops.begin(),pops.end(),[](const Pop&p){return p.t>=p.max;}),pops.end());
  for(auto&r:released)r.t+=dt;released.erase(std::remove_if(released.begin(),released.end(),[](const Released&r){return r.t>=.9f;}),released.end());
 }
public:
 // 時間あたりの空気の減り: 基準 × 呼吸器 ×（星を持っていれば・嵐なら）×深さ。深さは海底の上（開けた水の底）から最下部へ向けて最大 +80%（深く潜るほど減りが早い）
 float depthDrain()const{const float top=float((SEA_OFF+3)*TILE),span=float((ROWS-1)*TILE)-top;return 1.f+T.depthDrain*clampf((d.y-top)/span,0,1);}
 float drainNow()const{bool hasStar=false;for(auto&c:cargo)if(c.kind==Star)hasStar=true;return T.drain*fx.drainMul*depthDrain()*(hasStar?T.starDrain:1.f)*(wx==Wx::Storm?StormDrain:1.f)*bfx.drain*(inCurrent&&inCurrent->vy<-60.f?1.f+(VentDrain-1.f)*(1.f-fx.prot.cool):1.f);}
 float beamX()const{return zoneX(sb)+WW*(.5f+.42f*std::sin(6.2832f*time/BeamPeriod));}   // 星船の外殻: 見張りの光の中心（絶対の x）。区を横へ往復する
 void beamStep(){const float bx=beamX();for(auto&s:schools)if(s.zone==sb.zone&&std::fabs(s.cx-bx)<BeamHalf)s.scare=std::max(s.scare,.6f);
  for(auto&f:fish)if(f.zone==sb.zone&&f.kind==Ika&&f.state==FS::Idle&&std::fabs(f.x-bx)<BeamHalf){Pt aw{bx,f.y};jet(f,&aw);}}   // 光に入った群れは驚き、イカは逃げる
 float stickyMul()const{return bfx.sticky&&(solidAt(d.x-26,d.y)||solidAt(d.x+26,d.y)||solidAt(d.x,d.y-26)||solidAt(d.x,d.y+26))?.82f:1.f;}   // 機械の珊瑚: 岩に近いほど動きが鈍る
 float sense()const{return (wx==Wx::Haze?FogSense:1.f)*bfx.sense;}   // 魚が気づく距離の倍率
private:
 void camera(){cam.x=d.x-vs.w/2.f;cam.y=d.y-vs.h/2.f;}   // 潜水士は画面の中央。世界が動く
 void bump(){if(d.bumpT<=0){d.bumpT=.3f;shake=std::max(shake,2.5f);ev("wall_bump",.5f);spawnBub(d.x,d.y,5,50);}}
public:
private:
 // 自動帰還: 空気が 0 になったら働く。かごの獲物のうち値打ちの高い順に段ごとの割合（rig.hpp）だけ持ち帰り、潜水士を推進器で出口まで引き上げる。海のリセット（Lost）にはしない
 void beginAuto(){
  state=State::Auto;endT=0;autoReturned=true;returning=true;d.aimOn=false;ptr.on=false;d.hasTgt=false;d.path.clear();d.repath=0;shotsLive.clear();pending=0;
  std::stable_sort(cargo.begin(),cargo.end(),[](const Cargo&a,const Cargo&b){return a.val>b.val;});
  const int n=int(cargo.size()),keep=autoKeepCount(fx.autoLevel,n);autoKept=keep;autoLost=n-keep;cargo.resize(size_t(keep));
  int sum=0;for(auto&c:cargo)sum+=c.val;score=sum+shardCount*10+secrets*50;repair=autoRepairFee(score);
  ev("air_zero");ev("dash",.9f,.6f);ev("uki_rescue",.5f,1.4f);ev(Ev::Low,false);flash=.3f;shake=2;spawnBub(d.x,d.y,12,70);
 }
 void autoStep(float dt){
  endT+=dt;d.anim+=dt*8;d.repath-=dt;
  Pt hp=homePoint();if(sea12&&sb.zone!=sea.home)hp=nearestOpen(hp.x,hp.y);   // 出口のない区では、目標は区の端のすぐ向こう（窓の外）。窓の中の一番近い空きへ寄せる（そこで隣の区が読み込まれて続く）
  if(d.path.empty()||d.repath<=0){d.path=findPath(d.x,d.y,hp.x,hp.y);d.repath=.6f;}
  while(d.path.size()>1&&los(d.x,d.y,d.path[1].x,d.path[1].y,9))d.path.erase(d.path.begin());
  float tx=hp.x,ty=hp.y;if(!d.path.empty()){tx=d.path[0].x;ty=d.path[0].y;}
  float dx=tx-d.x,dy=ty-d.y,L=hyp(dx,dy);const float V=165;
  if(L<6&&d.path.size()>1)d.path.erase(d.path.begin());
  float vx=L>0?dx/L*V:0,vy=L>0?dy/L*V:0;d.vx=vx;d.vy=vy;d.bx=d.by=0;
  if(clearBox(d.x+vx*dt,d.y,9))d.x+=vx*dt;if(clearBox(d.x,d.y+vy*dt,9))d.y+=vy*dt;
  if(std::fabs(vx)>14)d.face=vx>0?1:-1;d.tilt+=(clampf(std::atan2(vy,std::fabs(vx)+1),-.6f,.6f)-d.tilt)*std::min(1.f,dt*8);
  // 推進器: 後ろへ泡と火花
  if(rnd()<dt*40)spawnBub(d.x-d.face*26,d.y+4,1,24);
  if(rnd()<dt*28)spawnSpark(d.x-d.face*24,d.y+3,1,rnd()<.5f?'g':'w',70);
  if((d.y<30&&std::fabs(d.x-homeExit.x)<44)||endT>25+homeDist/150.f){state=State::Surface;endT=0;returning=false;ev("surface_break");spawnBub(d.x,d.y,14,60);}
  syncZones();updFx(dt);camera();
 }
public:
 // ---- 1 コマ
 void update(float dt){
  bindWorld();
  bfx=sea12?biomeFx(zoneBio(sb.zone),fx.prot):BiomeFx{};   // いまの区のバイオームの仕掛け
  real+=dt;
  if(state==State::Result){endT+=dt;return;}
  // ため（止めの間も指は効く）
  if(ptr.on&&ptr.kind==PtrKind::Btn&&state==State::Dive&&real-ptr.t0>=T.btnHold){ptr.on=false;toggleReturn();}
  // 実機のボタン: B を 0.3 秒押し続けで浮上。A を 0.25 秒押し続けでため（向きは進んでいる向き）
  if(kb.on&&!kb.used&&state==State::Dive&&real-kb.t0>=T.btnHold){kb.used=true;toggleReturn();}
  if(ka.on&&state==State::Dive){Pt h=heading();
   if(!ka.used&&!d.aimOn&&real-ka.t0>T.holdB){ka.used=true;d.aim=Aim{};d.aim.t=real-ka.t0;d.aim.dx=h.x;d.aim.dy=h.y;d.aim.free=true;d.aimOn=true;ev("bubble_grow",.5f);}
   else if(ka.used&&d.aimOn&&d.aim.free){d.aim.dx=h.x;d.aim.dy=h.y;}}
  if(ptr.on&&ptr.kind==PtrKind::Undecided&&state==State::Dive&&real-ptr.t0>T.holdB){Pt w=toWorld(ptr.sx,ptr.sy);startCharge(ptr,w.x-d.x,w.y-d.y);}   // 動かさず押し続ける＝ため
  if(d.aimOn&&d.aim.mode==AimMode::Hold){
   Aim&a=d.aim;a.t+=dt;int lv=levelFor(a.t);
   if(lv!=a.level){a.level=lv;ev("charge_step",.6f,.9f+lv*.25f);ring(d.x+d.face*30,d.y-2,4,12.f+lv*5,.2f,'g');}
   if(a.t>ovr()){d.aimOn=false;air-=1;ptr.on=false;ev("charge_over",.7f);spawnBub(d.x+d.face*30,d.y,10,70);pop(L_miss,d.x,d.y-26);}
  }
  shake=std::max(0.f,shake-dt*14);flash=std::max(0.f,flash-dt*1.6f);basketBump=std::max(0.f,basketBump-dt);fillT=std::max(0.f,fillT-dt);overT=std::max(0.f,overT-dt);
  for(auto&r:ripples)r.t+=dt;ripples.erase(std::remove_if(ripples.begin(),ripples.end(),[](const Ripple&r){return r.t>=.3f;}),ripples.end());
  if(freeze>0){freeze-=dt;return;}   // ヒットストップ
  time+=dt;
  if(state==State::Auto){autoStep(dt);dunStep(dt);return;}
  if(state==State::Surface||state==State::Rescue){endT+=dt;d.y-=dt*(state==State::Surface?46.f:30.f);d.anim+=dt*8;
   if(endT>1.5f){state=State::Result;endT=0;ev("jingle.return",.8f);ev(Ev::Bgm,false);}updFx(dt);return;}
  // 潜水士
  d.dashCool=std::max(0.f,d.dashCool-dt);d.fireT=std::max(0.f,d.fireT-dt);d.bumpT=std::max(0.f,d.bumpT-dt);d.anim+=dt;
  bool wantStop=false;
  d.cool=std::max(0.f,d.cool-dt);if(d.queuedOn&&d.cool<=0){d.queuedOn=false;shootFree(d.qdx,d.qdy,d.qlevel,d.qperfect);}
  if(d.aimOn&&d.aim.free){if(std::fabs(d.aim.dx)>4)d.face=d.aim.dx>0?1:-1;}
  else if(d.aimOn){
   Fish*f=d.aim.f;
   if(!tappable(*f)){d.aimOn=false;}
   else{
    float dist=hyp(f->x-d.x,f->y-d.y);bool inRange=dist<=(T.range*fx.rangeMul)&&los(d.x,d.y,f->x,f->y,3);
    if(inRange){
     wantStop=true;d.face=f->x>=d.x?1:-1;
     if(d.aim.released){if(d.aim.mode==AimMode::Auto&&d.aim.wait>0){d.aim.wait-=dt;d.aim.t+=dt;}else fire(d.aim);}
    }else{d.repath-=dt;if(d.repath<=0){d.path=findPath(d.x,d.y,f->x,f->y);d.tgt={f->x,f->y};d.hasTgt=true;d.repath=.2f;}}
   }
  }
  if(returning&&!d.aimOn){const Pt h=homePoint();if(!d.hasTgt||hyp(homeSet.x-h.x,homeSet.y-h.y)>2){homeSet=h;setTarget(h.x,h.y);}}
  float dvx=0,dvy=0;
  if(!wantStop&&!d.path.empty()){
   while(d.path.size()>1&&los(d.x,d.y,d.path[1].x,d.path[1].y,9))d.path.erase(d.path.begin());
   Pt wp=d.path[0];float dx=wp.x-d.x,dy=wp.y-d.y,L=hyp(dx,dy);bool last=d.path.size()==1;
   if(L<3&&last){d.path.clear();d.hasTgt=false;}
   else if(L<6&&!last)d.path.erase(d.path.begin());
   else{float vmax=T.swim*fx.swimMul*bfx.swim*stickyMul()*(returning?T.returnSpeed:1.f)*(1-T.cargoSlow*usedSelf()),v=last?std::min(vmax,L*5+10):vmax;dvx=dx/L*v;dvy=dy/L*v;}
  }
  float k=1-std::exp(-dt*T.accel*bfx.accel);d.vx+=(dvx-d.vx)*k;d.vy+=(dvy-d.vy)*k;
  float bd=std::exp(-dt*T.dashDecay*bfx.dashDecay);d.bx*=bd;d.by*=bd;
  float cx=0,cy=0;inCurrent=nullptr;
  {auto chk=[&](const Seabed&z){const float o=zoneX(z);for(auto&C:z.currents)if(d.x>o+C.x0&&d.x<o+C.x1&&d.y>C.y0&&d.y<C.y1){float ex,ey;curNow(C,time,ex,ey);if(C.grav){const float gk=std::max(0.f,1.f-fx.prot.grav-(fx.posture?.35f:0.f));ex*=gk;ey*=gk;}if(C.mode==0)inCurrent=&C;cx=ex;cy=ey;}};chk(sb);if(nbOn)chk(nb);}
  if(cy>0)cy*=bfx.down;   // 海溝の下降流（スーツの推進で弱まる）
  if(wx==Wx::Storm&&d.y<StormShallowRows*TILE)cx+=StormWave*std::sin(6.2832f*time/StormWavePeriod);
  if(bfx.swayY!=0)cy+=bfx.swayY*std::sin(6.2832f*time/3.6f);                   // 潮だまりの棚: 波で上下に揺すられる
  if(bfx.pushX!=0)cx+=bfx.pushX*std::sin(6.2832f*time/14.f);                   // 星船の核: 脈動で流れが周期的に変わる   // 嵐: 浅場は波に左右へ流される
  float mx=(d.vx+d.bx+cx)*dt,my=(d.vy+d.by+cy)*dt;
  if(clearBox(d.x+mx,d.y,9))d.x+=mx;else{if(std::fabs(d.bx)>80)bump();d.vx=0;d.bx*=-.3f;}
  if(clearBox(d.x,d.y+my,9))d.y+=my;else{if(std::fabs(d.by)>80)bump();d.vy=0;d.by*=-.3f;}
  float sp=hyp(d.vx,d.vy);d.speed=sp;d.still=sp<12&&hyp(d.bx,d.by)<20?d.still+dt:0;
  if(std::fabs(d.vx)>14&&!wantStop)d.face=d.vx>0?1:-1;
  float wantTilt=sp>14?clampf(std::atan2(d.vy,std::fabs(d.vx)),-.6f,.6f):0;d.tilt+=(wantTilt-d.tilt)*std::min(1.f,dt*8);
  if(sp>30&&rnd()<dt*(4+sp/14))spawnBub(d.x-d.face*26,d.y+4,1,14);
  // 泡の弾
  for(auto&s:shotsLive){
   s.t+=dt;Fish*f=s.f;float br=3+s.level*2+fx.hitR;
   if(f&&!s.lost&&tappable(*f)){float L=hyp(f->x-s.x,f->y-s.y);if(L==0)L=1;float tx=(f->x-s.x)/L*(T.shot*fx.shotMul),ty=(f->y-s.y)/L*(T.shot*fx.shotMul),h=std::min(1.f,dt*14);s.vx+=(tx-s.vx)*h;s.vy+=(ty-s.vy)*h;}
   if(bfx.shotPull>0){float ax=0,ay=0;for(int k=0;k<8;k++){const float ux=std::cos(k*.7854f),uy=std::sin(k*.7854f);if(solidAt(s.x+ux*44,s.y+uy*44)){ax+=ux;ay+=uy;}}s.vx+=ax*bfx.shotPull*dt;s.vy+=ay*bfx.shotPull*dt;}   // 磁石の岩場: 泡が岩（金属）へ引かれて曲がる
   if(bfx.shotGravity>0&&!(f&&!s.lost&&tappable(*f)))s.vy+=bfx.shotGravity*dt;   // 重力の乱れ: 泡が下へ落ちる（狙いを付けた泡は魚へ寄るので落ちない）
   const float opx=s.x,opy=s.y;s.x+=s.vx*dt;s.y+=s.vy*dt;
   if(!s.hit&&s.bounces<bounceMax()&&solidAt(s.x,s.y)){   // 結晶の森: 泡が岩で跳ね返る（反射で当てる）
    if(!solidAt(s.x,opy))s.vy=-s.vy;else if(!solidAt(opx,s.y))s.vx=-s.vx;else{s.vx=-s.vx;s.vy=-s.vy;}
    s.x=opx;s.y=opy;s.bounces++;s.life+=.12f+fx.bounceLife;ev("bubble_miss",.25f,1.7f);spawnBub(s.x,s.y,2,30);}
   for(auto&g:fish){
    if(!tappable(g))continue;float dd=hyp(g.x-s.x,g.y-s.y);
    if(g.kind==Ika&&g.alert&&(g.state==FS::Idle||g.state==FS::Windup)&&dd<64&&(g.x-s.x)*s.vx+(g.y-s.y)*s.vy>0){Pt a{s.x,s.y};jet(g,&a);s.lost=true;s.dodged=true;s.life=std::min(s.life,s.t+.2f);continue;}
    if(dd<SP[g.kind].r+br&&catchable(g)){s.hit=&g;s.sneak=g.kind==Ika&&!g.alert&&g.state==FS::Idle;break;}
   }
   for(auto&m:mines)if(m.fuse==-1.f&&hyp(m.x-s.x,m.y-s.y)<16+br){m.fuse=.05f;m.chain=1;}   // 泡が爆雷に触れると誘爆
   if(dun>=0&&!s.hit){echoShot(s);crystalShot(s);}   // 反響の壁（D2）: 泡が当たると開く
   if(s.hit||solidAt(s.x,s.y)||s.t>s.life){resolve(s);s.dead=true;}
   if(rnd()<dt*30){Part p{};p.k=PK::Bub;p.x=s.x;p.y=s.y;p.vy=-12;p.max=.35f;p.r=1;addPart(p);}
  }
  shotsLive.erase(std::remove_if(shotsLive.begin(),shotsLive.end(),[](const Shot&s){return s.dead;}),shotsLive.end());
  for(auto&s:schools)updSchool(s,dt*(sea12?zft[size_t(s.zone)]:1.f));
  for(auto&f:fish){if(sea12&&std::fabs(f.x-d.x)>760.f&&f.state!=FS::Wrap&&f.state!=FS::Fly)continue;updFish(f,(sea12&&f.state!=FS::Wrap&&f.state!=FS::Fly)?dt*zft[size_t(f.zone)]:dt);}   // 時の淀み: 魚の時間が遅い
  if(bfx.beam)beamStep();
  if(state==State::Dive){   // 仲間の艇・爆雷（空気も帰還ラインも使わない）
   if(int(allies.size())!=std::min(fx.ally.count,AllyMax))initAllies();
   for(size_t i=0;i<allies.size();i++)updAlly(allies[i],int(i),dt);updMines(dt);}
  for(auto&c:clumps)c.t+=dt;clumps.erase(std::remove_if(clumps.begin(),clumps.end(),[](const Clump&c){return c.t>=c.max;}),clumps.end());countTick(dt);   // 連なりの海: 遠い区の魚は止めておく（画面の外・数が多い）

  // 拾い物・灯標・隠し部屋
  shardT-=dt;if(shardT<=0)shardStreak=0;
  for(auto&s:shards)if(!s.got){
   s.t+=dt;float dd=hyp(s.x-d.x,s.y-d.y);
   if(dd<34){s.pull=std::min(1.f,s.pull+dt*5);s.x+=(d.x-s.x)*s.pull*dt*12;s.y+=(d.y-s.y)*s.pull*dt*12;}
   if(dd<12){s.got=true;shardCount++;score+=int(10*bfx.shardMul);shardStreak++;shardT=1.3f;ev("shard_pick",.5f,std::min(2.f,.9f+shardStreak*.12f));spawnSpark(s.x,s.y,5,'s',60);}
  }
  for(auto&b:beacons){b.t+=dt;
   if(!b.on&&hyp(b.x-d.x,b.y-30-d.y)<34){b.on=true;b.t=0;beaconMask|=1u<<(b.zone*2+b.slot);air=std::min(fx.airMax,air+fx.beaconAir);ev("beacon_ignite");ev("beacon_air",.8f);pop(L_air,b.x-10,b.y-70,numOpt(int(T.beaconAir),"+",1.4f));ring(b.x,b.y-50,6,60,.5f,'s');spawnSpark(b.x,b.y-50,16,'s',110);flash=.25f;}}
  for(auto&l:lamps){l.t+=dt;   // 星灯標: 灯すと空気が足され、海に記録される（次の潜水の出発点にできる）
   if(!l.on&&hyp(l.x-d.x,l.y-30-d.y)<38){l.on=true;l.t=0;litNow|=uint16_t(1u<<l.zone);air=std::min(fx.airMax,air+fx.beaconAir);ev("beacon_ignite");ev("beacon_chime",.8f);ev("jingle.discovery",.7f);pop(L_air,l.x-10,l.y-96,numOpt(int(T.beaconAir),"+",1.6f));ring(l.x,l.y-50,6,80,.6f,'g');spawnSpark(l.x,l.y-50,24,'g',130);flash=.4f;}}
  {auto sec=[&](const Seabed&z){
    const int bit=sea12?z.zone:0;const float o=zoneX(z);
    if(z.hasSecret&&!(secretMask&(1u<<bit))&&d.x>o+z.secX0&&d.x<o+z.secX1-6&&d.y>z.secY0&&d.y<z.secY1){secretMask|=uint16_t(1u<<bit);secretFound=true;secrets++;ev("secret_room",.6f);ev("jingle.discovery",.7f);PopOpt po;po.big=true;po.max=1.8f;pop(L_kakushi,d.x+30,d.y-34,po);score+=50;shake=2;}};
   sec(sb);if(nbOn)sec(nb);}
  // 空気と帰り
  const float drain=drainNow();air-=drain*dt;
  // 帰還ライン: 出口までの道のり（exitField）を、泳ぐ速さ（推進）・かごの重さ・減り（呼吸器・星・嵐）から空気に換算した量。空気がこれを切ると、帰りの途中で尽きる
  const Field&ef=exitField();const int hc=int(clampf(std::floor((d.x-zoneX(sb))/TILE),0,COLS-1)),hr=int(clampf(std::floor(d.y/TILE),0,ROWS-1));float fd=ef.d[size_t(hr*COLS+hc)];
  homeDist=std::max(0.f,fd);
  need=homeDist/(T.swim*fx.swimMul*T.returnSpeed*(1-T.cargoSlow*usedSelf()))*drain*1.08f+T.homeMargin;
  {static const int DC[8]={1,-1,0,0,1,1,-1,-1},DR[8]={0,0,1,-1,1,-1,1,-1};float bd=fd<0?1e9f:fd;int bk=-1;   // 出口へ下る向き（隣のマスで距離が一番小さい所）
   for(int k=0;k<8;k++){int nc=hc+DC[k],nr=hr+DR[k];if(nc<0||nr<0||nc>=COLS||nr>=ROWS)continue;float v=ef.d[size_t(nr*COLS+nc)];if(v>=0&&v<bd){bd=v;bk=k;}}
   float hx=bk>=0?float(DC[bk]):homeExit.x-d.x,hy=bk>=0?float(DR[bk]):homeExit.y-d.y,hl=hyp(hx,hy);if(hl>0){homeDx=hx/hl;homeDy=hy/hl;}}
  int w=air<need?2:air<need+T.homePad*fx.airMax?1:0;if(w>warn)ev(w==2?"warn_limit":"warn_near",.7f);if((w>0)!=(warn>0))ev(Ev::Low,w>0);warn=w;
  chainT-=dt;if(chainT<=0)chain=0;
  if(d.y<30&&std::fabs(d.x-homeExit.x)<44&&returning){state=State::Surface;endT=0;returning=false;ev("surface_break");ev(Ev::Low,false);spawnBub(d.x,d.y,14,60);}
  else if(air<=0&&fx.autoLevel>0){air=0;beginAuto();}
  else if(air<=0){air=0;state=State::Rescue;endT=0;rescued=true;ev("air_zero");ev("uki_rescue",.8f);ev(Ev::Low,false);
   int bi=-1;for(size_t i=0;i<cargo.size();i++)if(bi<0||cargo[i].val>cargo[bi].val)bi=int(i);
   Cargo best{};bool has=bi>=0;if(has)best=cargo[bi];cargo.clear();if(has)cargo.push_back(best);score=(has?best.val:0)+shardCount*10;}
  syncZones();bindWorld();dunStep(dt);updFx(dt);camera();
 }
 Result result()const{
  Result r;for(auto&c:cargo){r.n[c.kind]+=c.n;r.val[c.kind]+=c.val;}
  r.score=score;r.shards=shardCount;r.bestChain=bestChain;r.time=time;r.perfects=perfects;r.sneaks=sneaks;r.bestMulti=bestMulti;r.rescued=rescued;
  r.autoReturned=autoReturned;r.autoKept=autoKept;r.autoLost=autoLost;r.repair=repair;
  r.stars=rescued?0:autoReturned?1:score>=900?3:score>=450?2:1;   // 自動帰還は星 1（代償）
  return r;
 }
 std::unique_ptr<NbPrep> prep;   // 最後に置く（最初に壊れ、裏が終わるのを待ってから残りを壊す）
};
}
