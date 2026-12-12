// 新しい潜水（泡で包む遊び）の決まり。ブラウザの試作 design/docs/redesign/v3/proto/index.html の createGame() の移植。
// 数値は T の表（試作と同じ）。Arduino・M5 に依存せず、firmware と host の試験・描画で同じコードが動く。
// 操作は B だけ: タップ＝そこへ自動で泳ぐ（魚をタップ＝狙って泡）／引いて離す＝その向きへ泡／長押し＝ため／2 回タップ＝ひと蹴りダッシュ。
// 世界は 40x28 マス（1 マス 48px。上の 15 行＋3 行は開けた水・下が海底。seabed.hpp）。潜水士は画面の中央に固定で、世界が動く。画面は 320x240 の座標で入力を受ける。
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>
#include "seabed.hpp"
#include "rig.hpp"
namespace dive3 {
constexpr int SW=320,SH=240;
constexpr float WW=COLS*TILE,WH=ROWS*TILE;
// いま使う海底（Game が作る・更新・描くたびに自分のものへ向ける）。無ければ手描きの地図。solid() などの道具はここを引く
inline const Seabed*& activeSeabed(){static const Seabed* p=nullptr;return p;}
inline const Seabed& seabedNow(){const Seabed*p=activeSeabed();return p?*p:handmade();}
inline void useSeabed(const Seabed&s){activeSeabed()=&s;}
inline bool solid(int c,int r){return seabedNow().solid(c,r);}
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
inline Pt exitP(){return seabedNow().exit;}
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
inline void distField(int tx,int ty,Field&f){
 f.d.fill(-1);static std::vector<uint16_t> q;q.clear();q.push_back(uint16_t(ty*COLS+tx));f.d[ty*COLS+tx]=0;
 static const int DC[8]={1,-1,0,0,1,1,-1,-1},DR[8]={0,0,1,-1,1,-1,1,-1};
 for(size_t h=0;h<q.size();h++){
  int c=q[h]%COLS,r=q[h]/COLS;float base=f.d[r*COLS+c];
  for(int k=0;k<8;k++){
   int dc=DC[k],dr=DR[k],nc=c+dc,nr=r+dr;
   if(solid(nc,nr)||(dc&&dr&&(solid(c+dc,r)||solid(c,r+dr))))continue;
   float nd=base+(dc&&dr?68.f:48.f);int i=nr*COLS+nc;
   if(f.d[i]<0||nd<f.d[i]-0.1f){f.d[i]=nd;q.push_back(uint16_t(i));}
  }
 }
}
inline const Field& exitField(){const Seabed&sb=seabedNow();if(!sb.exitOk){distField(int(std::floor(sb.exit.x/TILE)),0,sb.exitF);sb.exitOk=true;}return sb.exitF;}
inline bool clearBox(float x,float y,float h){return !solidAt(x-h,y-h)&&!solidAt(x+h,y-h)&&!solidAt(x-h,y+h)&&!solidAt(x+h,y+h);}
inline bool los(float ax,float ay,float bx,float by,float h=7){
 int n=int(std::ceil(hyp(bx-ax,by-ay)/8));
 for(int i=0;i<=n;i++){float t=n?float(i)/n:0;if(!clearBox(ax+(bx-ax)*t,ay+(by-ay)*t,h))return false;}
 return true;
}
inline Pt nearestOpen(float x,float y){
 x=clampf(x,12,WW-12);y=clampf(y,12,WH-12);int c=int(std::floor(x/TILE)),r=int(std::floor(y/TILE));
 if(solid(c,r)){
  Pt best{x,y};float bd=1e9f;
  for(int rr=0;rr<ROWS;rr++)for(int cc=0;cc<COLS;cc++)if(!solid(cc,rr)){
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
 int sc=int(std::floor(ax/TILE)),sr=int(std::floor(ay/TILE)),tc=int(std::floor(bx/TILE)),tr=int(std::floor(by/TILE));
 static Field f;distField(tc,tr,f);if(f.d[sr*COLS+sc]<0)return {{ax,ay}};
 std::vector<Pt> path;int c=sc,r=sr,guard=200;
 static const int DC[8]={1,-1,0,0,1,1,-1,-1},DR[8]={0,0,1,-1,1,-1,1,-1};
 while((c!=tc||r!=tr)&&guard--){
  int bc=-1,br=-1;float bd=f.d[r*COLS+c];
  for(int k=0;k<8;k++){int dc=DC[k],dr=DR[k],nc=c+dc,nr=r+dr;
   if(solid(nc,nr)||(dc&&dr&&(solid(c+dc,r)||solid(c,r+dr))))continue;
   float v=f.d[nr*COLS+nc];if(v>=0&&v<bd){bd=v;bc=nc;br=nr;}}
  if(bc<0)break;c=bc;r=br;path.push_back({c*TILE+24.f,r*TILE+24.f});
 }
 path.push_back({bx,by});return path;
}
// ---- 状態の型
enum class State:uint8_t{Dive,Surface,Rescue,Result,Auto};   // Auto: 空気が 0 になって自動帰還装置が働いている間（推進器で出口へ引き上げる）
enum class FS:uint8_t{Swim,Idle,Windup,Jet,Tired,Out,Scare,Hidden,Wrap,Fly,Gone};
struct School{float hx,hy,cx,cy,ax,ay,ph,scare;float flow=0,x0=0,x1=0;};   // flow: 流れに乗る群れ（風雨）の流れる速さ(px/s)・折り返す範囲 x0..x1
struct Fish{
 Kind kind=Aji;int school=-1,i=0,n=0;float x=0,y=0,vx=0,vy=0;int face=1;FS state=FS::Swim;float st=0,anim=0;
 float turn=0;bool alert=false;float hx=0,hy=0,cx=0,cy=0,out=0,warn=0,ph=0;bool ghost=false;float ghostIn=1;
 bool wrapped=false;int lv=1;bool perfect=false,sneak=false;int multi=0;int val=0;float fx=0,fy=0;
};
struct Shard{float x,y;bool got;float t,pull;};
struct Beacon{float x,y;bool on;float t;};
enum class Ev:uint8_t{Sfx,Bgm,Low,Restart};
struct Event{Ev t;const char* n;float v,rate;bool on;};
enum class PK:uint8_t{Bub,Spark,Ring,Ink,Pop};   // Pop: 泡が弾ける絵（r=0..2 が小・中・大。決まりには関わらない見た目だけの粒）
struct Part{PK k;float x,y,vx,vy,life,max;char col;float r,r0,r1;};
enum Lab:uint8_t{L_NONE=0,L_full,L_matome,L_small,L_miss,L_pittari,L_fuiuchi,L_hoshi,L_rensa,L_kakushi,L_air,L_deta,L_COUNT};
struct Pop{Lab label;float x,y,t,max;bool hasNum;int num;const char* pre;char col;bool big,screen;float sx,sy;};
struct PopOpt{float max=1;bool hasNum=false;int num=0;const char* pre=nullptr;char col='w';bool big=false;};
struct Cargo{Kind kind;int val;bool perfect,sneak;};
struct Released{Kind kind;float t;int i;};
struct Ripple{float x,y,t;};
enum class AimMode:uint8_t{Hold,Auto,Manual};
struct Aim{Fish* f=nullptr;AimMode mode=AimMode::Hold;float t=0;int level=1;bool released=false,perfect=false;float wait=0;bool free=false;float dx=0,dy=0;};
enum class PtrKind:uint8_t{Undecided,Lock,Charge,Btn};
struct Ptr{bool on=false;float sx=0,sy=0,x0=0,y0=0,t0=0;PtrKind kind=PtrKind::Undecided;float moved=0;Fish* fish=nullptr;};
struct Shot{float x,y,vx,vy;Fish* f;int level;bool manual,perfect;float t,life;bool lost=false,dodged=false,sneak=false,dead=false;Fish* hit=nullptr;};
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
 Stats stats;Diver d;std::vector<Fish> fish;std::vector<Shard> shards;Beacon beacons[2];std::vector<School> schools;
 const Current* inCurrent=nullptr;Rng rnd;
 Game(const Game&)=delete;Game& operator=(const Game&)=delete;   // 魚へのポインタを持つので写さない
 // seabed: この潜水の海底（海のシードから generateZone で作ったもの。無ければ手描きの地図）。day: 日（魚の置き場所が日ごとに変わる）。count/size: 魚の数・群れの大きさの倍率（天気など）
 Seabed sb;BiomeParams biome;int day=1;
 // weather: 天気（嵐・霧・風雨で魚の置き方と潜水が変わる。docs/redesign/v3/scenefx/SCENEFX.md の 11 章）。晴れは今まで通り
 Wx wx=Wx::Clear;
 // 天気の効き（数字はここに集める）。嵐: 群れの大きさ ×1.6・群れ +1・イカ +2・星 +1（spawn）／空気の減り ×1.15／浅場（上から 5 行）で波に ±18px/s・周期 3 秒／まとめ取り（2 匹以上）の加点 +10%/匹（最大 +40%）。
 // 霧: 星 +1（spawn）／魚が気づく距離 ×0.75（イカの見張り・群れの驚き）／110px より遠い魚は霞んで描く（見た目だけ）。風雨: 流れの筋 +1 と、それに乗る群れ +1
 static constexpr float StormGroup=1.6f,StormDrain=1.15f,StormWave=18.f,StormWavePeriod=3.f,FogSense=0.75f,FogHaze=110.f;static constexpr int StormShallowRows=5;
 explicit Game(uint32_t seed=1,int capacity=T.cap,const Seabed* seabed=nullptr,int dayNo=1,float count=1,float size=1,const BiomeParams* bp=nullptr,Wx weather=Wx::Clear,const Effects* eff=nullptr):cap(capacity),rnd(seed),sb(seabed?*seabed:handmade()),day(dayNo){
  if(bp)biome=*bp;useSeabed(sb);wx=weather;if(eff)fx=*eff;air=fx.airMax;
  d.x=sb.exit.x;d.y=34;beacons[0]={sb.beacon[0].x,sb.beacon[0].y,false,0};beacons[1]={sb.beacon[1].x,sb.beacon[1].y,false,0};
  fish.reserve(64);populate(count,size);if(wx==Wx::Rain&&!sb.hand){Current cu;if(weatherCurrent(sb,day,cu))sb.currents.push_back(cu);}   // 風雨の流れの筋（spawn の群れはこの流れの上）
  camera();
 }
 // 魚・群れ・かけらを置き直す（潜る前に、天気で数や群れの大きさの倍率を変えるとき）。決まりの更新が始まった後は呼ばない
 void repopulate(float count,float size){fish.clear();schools.clear();shards.clear();populate(count,size);}
 int used()const{int s=pending;for(auto&c:cargo)s+=SP[c.kind].slots;return s;}
 bool catchable(const Fish&f)const{
  switch(f.state){case FS::Swim:case FS::Idle:case FS::Windup:case FS::Jet:case FS::Tired:case FS::Out:case FS::Scare:return !f.ghost;default:return false;}
 }
 static bool tappable(const Fish&f){return f.state!=FS::Wrap&&f.state!=FS::Fly&&f.state!=FS::Gone&&f.state!=FS::Hidden;}
 // 潜水を始める（試作の「タイトルを押す」と同じ）
 void start(){state=State::Dive;setTarget(sb.start.x,sb.start.y);ev("surface_start");ev(Ev::Bgm,true);}
 void ev(const char* n,float v=1,float rate=1){events.push_back({Ev::Sfx,n,v,rate,false});}
 void ev(Ev t,bool on){events.push_back({t,nullptr,1,1,on});}
 bool timeUp()const{return state==State::Result;}
private:
 // ---- 生き物の配置（手で置く。種で少しだけゆらす）
 void addSchool(float c,float r,int n,float ax,float ay){
  School s{c*TILE,r*TILE,c*TILE,r*TILE,ax,ay,rnd()*6,0,0,0,0};schools.push_back(s);int si=int(schools.size())-1;
  for(int i=0;i<n;i++){Fish f;f.kind=Aji;f.school=si;f.i=i;f.n=n;f.x=s.cx+(rnd()-.5f)*30;f.y=s.cy+(rnd()-.5f)*16;f.anim=rnd()*4;fish.push_back(f);}
 }
 void addIka(float c,float r){Fish f;f.kind=Ika;f.x=c*TILE;f.y=r*TILE;f.hy=r*TILE;f.face=rnd()<.5f?-1:1;f.state=FS::Idle;f.turn=2+rnd()*2;f.anim=rnd()*4;fish.push_back(f);}
 void addTako(float c,float r){Fish f;f.kind=Tako;f.hx=c*TILE;f.hy=r*TILE;f.x=c*TILE;f.y=r*TILE;f.state=FS::Hidden;f.anim=rnd()*4;fish.push_back(f);}
 void populate(float count,float size){
  if(wx==Wx::Storm)size*=StormGroup;
  for(auto&o:spawn(sb,biome,day,count,size,wx)){
   switch(o.kind){
    case ObjKind::School:
     if(o.tag==1){   // 流れに乗る群れ（風雨）: 中心が流れの上を流れ、端で折り返す
      addSchool(o.c,o.r,o.n,0,o.ay);School&s=schools.back();s.flow=o.vx;s.x0=o.c*TILE-o.ax;s.x1=o.c*TILE+o.ax;
     }else addSchool(o.c,o.r,o.n,o.ax,o.ay);break;
    case ObjKind::Star:{Fish f;f.kind=Star;f.cx=o.c*TILE;f.cy=o.r*TILE;f.x=f.cx;f.y=f.cy;f.ph=2.6f;f.state=FS::Swim;fish.push_back(f);break;}   // 足した星（霧・嵐）。もとの星と位相をずらす
    case ObjKind::Ika:addIka(o.c,o.r);break;
    case ObjKind::Tako:addTako(o.c,o.r);break;
    case ObjKind::Shard:shards.push_back({o.c*TILE,o.r*TILE,false,rnd()*6,0});break;
    default:break;
   }
  }
  {Fish f;f.kind=Star;f.cx=sb.star.x;f.cy=sb.star.y;f.x=f.cx;f.y=f.cy;f.state=FS::Swim;fish.push_back(f);}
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
  d.bx=dx/L*T.dash;d.by=dy/L*T.dash;d.dashCool=T.dashCool;air-=T.dashCost;d.face=dx>=0?1:-1;ev("dash",.7f);
  spawnBub(d.x-dx/L*20,d.y-dy/L*6,7,40);ev("bubble_emit",.5f,1.5f);shake=std::max(shake,1.5f);return true;
 }
 void toggleReturn(){returning=!returning;d.aimOn=false;ev(returning?"ui_confirm":"ui_back");if(returning)setTarget(sb.exit.x,sb.exit.y);}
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
  Shot s{hx,hy,ux*(T.shot*fx.shotMul),uy*(T.shot*fx.shotMul),nullptr,level,level>=2,perfect,0,(T.reach[level]*fx.reachMul)/(T.shot*fx.shotMul)};shotsLive.push_back(s);
  ev("bubble_emit",.7f+level*.1f,1.3f-level*.13f);spawnBub(hx,hy,2+level*2,50);ring(hx,hy,3,9+level*4,.16f,'w');
 }
private:
 void fire(Aim&a){
  Fish*f=a.f;float L=hyp(f->x-d.x,f->y-d.y);if(L==0)L=1;float hx=d.x+d.face*30,hy=d.y-2;
  d.face=f->x>=d.x?1:-1;d.fireT=.32f;d.bx-=(f->x-d.x)/L*46;d.by-=(f->y-d.y)/L*46;   // 反動
  air-=(T.cost[a.level]*fx.costMul);shots++;d.cool=T.cool[a.level];
  float L2=hyp(f->x-hx,f->y-hy);if(L2==0)L2=1;
  Shot s{hx,hy,(f->x-hx)/L2*(T.shot*fx.shotMul),(f->y-hy)/L2*(T.shot*fx.shotMul),f,a.level,a.mode==AimMode::Manual,a.perfect,0,1.4f};shotsLive.push_back(s);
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
  g.val=int(std::lround(sp.value*mult/5))*5;
  if(g.perfect)perfects++;if(g.sneak)sneaks++;
  freeze=std::max(freeze,T.hitstop[sp.size]+(g.perfect?.03f:0));shake=std::max(shake,1.5f+sp.size*1.3f+(g.perfect?1:0));
  char col=g.kind==Star?'s':g.perfect?'g':'w';
  spawnSpark(g.x,g.y,6+sp.size*5,col,80+sp.size*30);spawnBub(g.x,g.y,4+sp.size*2,50);popFx(g.x,g.y,sp.size>=3?2:1,T.ringR[sp.size],T.ringR[sp.size]+16,.25f,col);
  ev("bubble_wrap",.9f,std::min(1.9f,1+.09f*float(chain-1)));ev(CHAIN_SFX[std::min(chain,6)-1],.55f);
  if(g.kind==Star){flash=.5f;ev("starbubble_first");ev("jingle.discovery",.7f);PopOpt o;o.big=true;o.max=1.6f;pop(L_hoshi,g.x,g.y-40,o);}
  else if(g.perfect){PopOpt o;o.big=true;pop(L_pittari,g.x,g.y-30,o);ev("beacon_chime",.6f,1.3f);ev("perfect",.7f);}
  else if(g.sneak){PopOpt o;o.big=true;pop(L_fuiuchi,g.x,g.y-30,o);}
  if(chain>=2)pop(L_rensa,g.x+4,g.y-46,numOpt(chain,"x",1,'g'));
  if(stats.firstCatch<0)stats.firstCatch=time;stats.catches.push_back(time);
 }
 void onBasket(Fish&g){
  const Spec&sp=SP[g.kind];pending-=sp.slots;cargo.push_back({g.kind,g.val,g.perfect,g.sneak});score+=g.val;g.state=FS::Gone;
  basketBump=.28f;fillT=.3f;ev(g.kind==Star?"basket_star_leak":"basket_in",.8f,std::min(1.8f,1+.07f*float(chain-1)));
  Pop p{};p.label=L_NONE;p.sx=vs.coinX;p.sy=vs.coinY;p.t=0;p.max=.9f;p.hasNum=true;p.num=g.val;p.pre="+Y";p.col='g';p.screen=true;pops.push_back(p);
  if(used()>=cap)ev("jingle.catch",.6f);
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
  if(f.kind==Aji){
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
 float drainNow()const{bool hasStar=false;for(auto&c:cargo)if(c.kind==Star)hasStar=true;return T.drain*fx.drainMul*depthDrain()*(hasStar?T.starDrain:1.f)*(wx==Wx::Storm?StormDrain:1.f);}
 float sense()const{return wx==Wx::Haze?FogSense:1.f;}   // 魚が気づく距離の倍率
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
  int sum=0;for(auto&c:cargo)sum+=c.val;score=sum+shardCount*10+(secretFound?50:0);repair=autoRepairFee(score);
  ev("air_zero");ev("dash",.9f,.6f);ev("uki_rescue",.5f,1.4f);ev(Ev::Low,false);flash=.3f;shake=2;spawnBub(d.x,d.y,12,70);
 }
 void autoStep(float dt){
  endT+=dt;d.anim+=dt*8;d.repath-=dt;
  if(d.path.empty()||d.repath<=0){d.path=findPath(d.x,d.y,sb.exit.x,sb.exit.y);d.repath=.6f;}
  while(d.path.size()>1&&los(d.x,d.y,d.path[1].x,d.path[1].y,9))d.path.erase(d.path.begin());
  float tx=sb.exit.x,ty=sb.exit.y;if(!d.path.empty()){tx=d.path[0].x;ty=d.path[0].y;}
  float dx=tx-d.x,dy=ty-d.y,L=hyp(dx,dy);const float V=165;
  if(L<6&&d.path.size()>1)d.path.erase(d.path.begin());
  float vx=L>0?dx/L*V:0,vy=L>0?dy/L*V:0;d.vx=vx;d.vy=vy;d.bx=d.by=0;
  if(clearBox(d.x+vx*dt,d.y,9))d.x+=vx*dt;if(clearBox(d.x,d.y+vy*dt,9))d.y+=vy*dt;
  if(std::fabs(vx)>14)d.face=vx>0?1:-1;d.tilt+=(clampf(std::atan2(vy,std::fabs(vx)+1),-.6f,.6f)-d.tilt)*std::min(1.f,dt*8);
  // 推進器: 後ろへ泡と火花
  if(rnd()<dt*40)spawnBub(d.x-d.face*26,d.y+4,1,24);
  if(rnd()<dt*28)spawnSpark(d.x-d.face*24,d.y+3,1,rnd()<.5f?'g':'w',70);
  if((d.y<30&&std::fabs(d.x-sb.exit.x)<44)||endT>25){state=State::Surface;endT=0;returning=false;ev("surface_break");spawnBub(d.x,d.y,14,60);}
  updFx(dt);camera();
 }
public:
 // ---- 1 コマ
 void update(float dt){
  useSeabed(sb);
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
  if(state==State::Auto){autoStep(dt);return;}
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
  if(returning&&!d.aimOn&&(!d.hasTgt||hyp(d.tgt.x-sb.exit.x,d.tgt.y-sb.exit.y)>2))setTarget(sb.exit.x,sb.exit.y);
  float dvx=0,dvy=0;
  if(!wantStop&&!d.path.empty()){
   while(d.path.size()>1&&los(d.x,d.y,d.path[1].x,d.path[1].y,9))d.path.erase(d.path.begin());
   Pt wp=d.path[0];float dx=wp.x-d.x,dy=wp.y-d.y,L=hyp(dx,dy);bool last=d.path.size()==1;
   if(L<3&&last){d.path.clear();d.hasTgt=false;}
   else if(L<6&&!last)d.path.erase(d.path.begin());
   else{float vmax=T.swim*fx.swimMul*(returning?T.returnSpeed:1.f)*(1-T.cargoSlow*used()),v=last?std::min(vmax,L*5+10):vmax;dvx=dx/L*v;dvy=dy/L*v;}
  }
  float k=1-std::exp(-dt*T.accel);d.vx+=(dvx-d.vx)*k;d.vy+=(dvy-d.vy)*k;
  float bd=std::exp(-dt*T.dashDecay);d.bx*=bd;d.by*=bd;
  float cx=0,cy=0;inCurrent=nullptr;for(auto&C:sb.currents)if(d.x>C.x0&&d.x<C.x1&&d.y>C.y0&&d.y<C.y1){inCurrent=&C;cx=C.vx;cy=C.vy;}
  if(wx==Wx::Storm&&d.y<StormShallowRows*TILE)cx+=StormWave*std::sin(6.2832f*time/StormWavePeriod);   // 嵐: 浅場は波に左右へ流される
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
   s.x+=s.vx*dt;s.y+=s.vy*dt;
   for(auto&g:fish){
    if(!tappable(g))continue;float dd=hyp(g.x-s.x,g.y-s.y);
    if(g.kind==Ika&&g.alert&&(g.state==FS::Idle||g.state==FS::Windup)&&dd<64&&(g.x-s.x)*s.vx+(g.y-s.y)*s.vy>0){Pt a{s.x,s.y};jet(g,&a);s.lost=true;s.dodged=true;s.life=std::min(s.life,s.t+.2f);continue;}
    if(dd<SP[g.kind].r+br&&catchable(g)){s.hit=&g;s.sneak=g.kind==Ika&&!g.alert&&g.state==FS::Idle;break;}
   }
   if(s.hit||solidAt(s.x,s.y)||s.t>s.life){resolve(s);s.dead=true;}
   if(rnd()<dt*30){Part p{};p.k=PK::Bub;p.x=s.x;p.y=s.y;p.vy=-12;p.max=.35f;p.r=1;addPart(p);}
  }
  shotsLive.erase(std::remove_if(shotsLive.begin(),shotsLive.end(),[](const Shot&s){return s.dead;}),shotsLive.end());
  for(auto&s:schools)updSchool(s,dt);
  for(auto&f:fish)updFish(f,dt);
  // 拾い物・灯標・隠し部屋
  shardT-=dt;if(shardT<=0)shardStreak=0;
  for(auto&s:shards)if(!s.got){
   s.t+=dt;float dd=hyp(s.x-d.x,s.y-d.y);
   if(dd<34){s.pull=std::min(1.f,s.pull+dt*5);s.x+=(d.x-s.x)*s.pull*dt*12;s.y+=(d.y-s.y)*s.pull*dt*12;}
   if(dd<12){s.got=true;shardCount++;score+=10;shardStreak++;shardT=1.3f;ev("shard_pick",.5f,std::min(2.f,.9f+shardStreak*.12f));spawnSpark(s.x,s.y,5,'s',60);}
  }
  for(auto&b:beacons){b.t+=dt;
   if(!b.on&&hyp(b.x-d.x,b.y-30-d.y)<34){b.on=true;b.t=0;air=std::min(fx.airMax,air+T.beaconAir);ev("beacon_ignite");ev("beacon_air",.8f);pop(L_air,b.x-10,b.y-70,numOpt(int(T.beaconAir),"+",1.4f));ring(b.x,b.y-50,6,60,.5f,'s');spawnSpark(b.x,b.y-50,16,'s',110);flash=.25f;}}
  if(!secretFound&&sb.hasSecret&&d.x>sb.secX0&&d.x<sb.secX1-6&&d.y>sb.secY0&&d.y<sb.secY1){secretFound=true;ev("secret_room",.6f);ev("jingle.discovery",.7f);PopOpt o;o.big=true;o.max=1.8f;pop(L_kakushi,d.x+30,d.y-34,o);score+=50;shake=2;}
  // 空気と帰り
  const float drain=drainNow();air-=drain*dt;
  // 帰還ライン: 出口までの道のり（exitField）を、泳ぐ速さ（推進）・かごの重さ・減り（呼吸器・星・嵐）から空気に換算した量。空気がこれを切ると、帰りの途中で尽きる
  const Field&ef=exitField();const int hc=int(clampf(std::floor(d.x/TILE),0,COLS-1)),hr=int(clampf(std::floor(d.y/TILE),0,ROWS-1));float fd=ef.d[size_t(hr*COLS+hc)];
  homeDist=std::max(0.f,fd);
  need=homeDist/(T.swim*fx.swimMul*T.returnSpeed*(1-T.cargoSlow*used()))*drain*1.08f+T.homeMargin;
  {static const int DC[8]={1,-1,0,0,1,1,-1,-1},DR[8]={0,0,1,-1,1,-1,1,-1};float bd=fd<0?1e9f:fd;int bk=-1;   // 出口へ下る向き（隣のマスで距離が一番小さい所）
   for(int k=0;k<8;k++){int nc=hc+DC[k],nr=hr+DR[k];if(nc<0||nr<0||nc>=COLS||nr>=ROWS)continue;float v=ef.d[size_t(nr*COLS+nc)];if(v>=0&&v<bd){bd=v;bk=k;}}
   float hx=bk>=0?float(DC[bk]):sb.exit.x-d.x,hy=bk>=0?float(DR[bk]):sb.exit.y-d.y,hl=hyp(hx,hy);if(hl>0){homeDx=hx/hl;homeDy=hy/hl;}}
  int w=air<need?2:air<need+T.homePad*fx.airMax?1:0;if(w>warn)ev(w==2?"warn_limit":"warn_near",.7f);if((w>0)!=(warn>0))ev(Ev::Low,w>0);warn=w;
  chainT-=dt;if(chainT<=0)chain=0;
  if(d.y<30&&std::fabs(d.x-sb.exit.x)<44&&returning){state=State::Surface;endT=0;returning=false;ev("surface_break");ev(Ev::Low,false);spawnBub(d.x,d.y,14,60);}
  else if(air<=0&&fx.autoLevel>0){air=0;beginAuto();}
  else if(air<=0){air=0;state=State::Rescue;endT=0;rescued=true;ev("air_zero");ev("uki_rescue",.8f);ev(Ev::Low,false);
   int bi=-1;for(size_t i=0;i<cargo.size();i++)if(bi<0||cargo[i].val>cargo[bi].val)bi=int(i);
   Cargo best{};bool has=bi>=0;if(has)best=cargo[bi];cargo.clear();if(has)cargo.push_back(best);score=(has?best.val:0)+shardCount*10;}
  updFx(dt);camera();
 }
 Result result()const{
  Result r;for(auto&c:cargo){r.n[c.kind]++;r.val[c.kind]+=c.val;}
  r.score=score;r.shards=shardCount;r.bestChain=bestChain;r.time=time;r.perfects=perfects;r.sneaks=sneaks;r.bestMulti=bestMulti;r.rescued=rescued;
  r.autoReturned=autoReturned;r.autoKept=autoKept;r.autoLost=autoLost;r.repair=repair;
  r.stars=rescued?0:autoReturned?1:score>=900?3:score>=450?2:1;   // 自動帰還は星 1（代償）
  return r;
 }
};
}
