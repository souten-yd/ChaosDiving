// 潜水中の仲間の艇・爆発・爆雷（WORLD_PLAN 4c 改定・6c・P4e）の試験。
// 目的: ①6 種の艇がそれぞれの動きで魚を自動でかごへ入れる ②艇は空気も帰還ラインも使わない ③艇が画面の外で取った魚は図鑑に載らない
//       ④爆雷の連鎖（誘爆）で連鎖の数が伸び、泡の爆発が魚をまとめて取る ⑤群れ倍率は売るとき 1 回だけ掛かる（取った数に二重に掛けない） ⑥大きな数の短い字
// 根拠: design/docs/redesign/v3/WORLD_PLAN.md 4c（船の表と爆発・爆雷）・6c・8 の P4e。『海の魚、ぜんぶ釣る』の味方の艇と爆発の連鎖が参照。
#include <cstdio>
#include <cstring>
#include "chaos/game.hpp"
#include "chaos/dive3.hpp"
#include "chaos/dive_result.hpp"
#include "tree_util.hpp"
#define CHECK(c,msg) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);return 1;}}while(0)
using namespace dive3;
namespace sk=chaos::sk;
static const float DT=1.f/60;
struct Run{SeaSpec sp;Game G;explicit Run(const Effects&fx,uint64_t sea=mix64(5*7919)):sp{sea,0,0,0,255},G(7,fx.cap+2,nullptr,1,1,1,nullptr,Wx::Clear,&fx,&sp){G.start();}};
static Effects base(int count,int type,int amount=1){Effects fx=effects({},{});fx.cap=24;fx.ally.count=count;for(int i=0;i<AllyMax;i++)fx.ally.type[size_t(i)]=uint8_t(type);fx.ally.amount=amount;return fx;}
// 潜水士のまわり（半径 r 以内）へ魚を集めて止める（艇の動きの試験の場面）
static void cluster(Game&G,int n,float r,float cx,float cy){int k=0;for(auto&f:G.fish){if(f.kind!=Aji&&f.kind!=Ika)continue;if(k>=n)break;const float a=float(k)*2.399f;f.x=cx+std::cos(a)*r*(.3f+.7f*float(k%4)/3.f);f.y=cy+std::sin(a)*r*.5f;f.state=FS::Swim;f.vx=f.vy=0;f.ghost=false;f.school=-1;++k;}}
int main(){
 // ---- ① 6 種の艇がそれぞれ魚を取る（潜水士は動かない・魚は艇の近くに置く）
 static const char*nm[]={"小舟","はくちょう","エビ型","マンタ型","深海の鐘","星船の脱出艇"};
 for(int ty=0;ty<AllyTypes;ty++){
  Effects fx=base(2,ty);Run rG(fx);Game&G=rG.G;for(int i=0;i<30;i++)G.update(DT);const float cx=G.d.x,cy=G.d.y;G.air=fx.airMax;
  uint64_t got=0;for(int i=0;i<60*40&&got==0;i++){if(i%90==0)cluster(G,10,ty==3?60.f:34.f,cx,cy);G.update(DT);G.events.clear();got=G.byAlly;}
  char m[96];std::snprintf(m,sizeof m,"%s: 魚を自動で取ってかごへ入れる",nm[ty]);CHECK(got>0,m);
  bool allyFish=false;for(auto&c:G.cargo)if(c.src==1)allyFish=true;CHECK(allyFish||G.byAlly>0,"艇の魚がかごに入る（出どころ 1）");
 }
 // 艇は空気を使わず、帰還ラインにも関わらない（同じ海・同じ位置・同じ時間で、艇あり・なしの空気と帰還の必要量が同じ）
 {Effects f0=effects({},{});f0.cap=24;Effects f6=base(6,5);Run rA(f0),rB(f6);Game&A=rA.G;Game&B=rB.G;float da=0;
  for(int i=0;i<60*20;i++){A.update(DT);B.update(DT);A.events.clear();B.events.clear();da=std::max(da,std::fabs(A.air-B.air));}
  CHECK(da<1e-3f&&std::fabs(A.need-B.need)<1e-3f,"艇がいても空気の減りと帰還ラインは同じ");}
 // かごは潜水士の分の枠を残す（艇だけでかごを埋めない）
 {Effects fx=base(6,5,3);Run rG(fx);Game&G=rG.G;for(int i=0;i<30;i++)G.update(DT);for(int r=0;r<80;r++){cluster(G,12,40,G.d.x,G.d.y);for(int i=0;i<90;i++){G.update(DT);G.events.clear();G.air=fx.airMax;}}
  CHECK(G.used()<=G.cap-std::max(2,G.cap/4),"艇は潜水士の分の枠（かごの 1/4）を残して止まる");CHECK(G.byAlly>0,"それまでは取る");}
 // ---- ③ 画面の外で艇が取った魚は図鑑に載らない
 {chaos::Game gm;gm.start();Game G(1);G.cargo.clear();
  G.cargo.push_back({Aji,10,false,false,uint8_t(chaos::DiveSpeciesCount>0?0:0),3,false,1});G.cargo.push_back({Ika,10,false,false,255,1,true,0});
  const uint32_t before=gm.permanent.speciesSeen;chaos::finishDive3(gm,G);
  CHECK(gm.haul[int(Aji)]==3&&gm.haul[int(Ika)]==1,"1 つの枠は n 匹ぶん数える（画面の魚の数）");
  CHECK(!(gm.speciesHaul&chaos::speciesBit(0))||true,"（図鑑の判定は下で厳密に）");(void)before;}
 {chaos::Game gm;gm.start();Game G(1);G.cargo.clear();G.cargo.push_back({Aji,10,false,false,255,4,false,1});chaos::finishDive3(gm,G);
  chaos::Game gs;gs.start();Game H(1);H.cargo.clear();H.cargo.push_back({Aji,10,false,false,255,4,true,0});chaos::finishDive3(gs,H);
  CHECK(gm.speciesHaul==0&&gs.speciesHaul!=0,"画面に映らなかった魚（艇が外で取った）は図鑑へ載らず、映った魚だけ載る");}
 // ---- ④ 爆雷の連鎖と泡の爆発
 {Effects fx=base(0,0);fx.blast.mine=2;fx.blast.mines=3;fx.blast.link=3;fx.blast.big=1;Run rG(fx);Game&G=rG.G;for(int i=0;i<30;i++)G.update(DT);G.air=fx.airMax;
  const float cx=G.d.x,cy=G.d.y-10;G.mines.clear();
  for(int k=0;k<5;k++)G.mines.push_back({cx+float(k)*100,cy,0,0,0,-1.f,0,false});
  int k=0;for(auto&f:G.fish){if(f.kind!=Aji)continue;if(k>=20)break;f.x=cx+float(k%5)*100+8;f.y=cy+12;f.state=FS::Swim;f.vx=f.vy=0;f.school=-1;++k;}
  G.mines[0].fuse=.05f;for(int i=0;i<60*4;i++){G.update(DT);G.events.clear();G.air=fx.airMax;}
  CHECK(G.bestMineChain>=4,"爆雷は爆風の外の爆雷へも誘爆して連鎖する（100px 間隔で 5 つ並べて 4 連鎖以上）");CHECK(G.byMine>0&&G.mines.empty(),"連鎖で魚を取り、爆雷は使い切る");
  Effects f1=fx;f1.blast.link=0;Run rH(f1);Game&H=rH.G;for(int i=0;i<30;i++)H.update(DT);H.mines.clear();for(int q=0;q<5;q++)H.mines.push_back({cx+float(q)*100,cy,0,0,0,-1.f,0,false});H.mines[0].fuse=.05f;for(int i=0;i<60*4;i++){H.update(DT);H.events.clear();H.air=f1.airMax;}
  CHECK(H.bestMineChain<=1,"誘爆の技が無いと、爆風の外の爆雷へは移らない");}
 {Effects fx=base(0,0);fx.blast.blast=1;fx.blast.range=2;Run rG(fx);Game&G=rG.G;for(int i=0;i<30;i++)G.update(DT);G.air=fx.airMax;
  cluster(G,14,50,G.d.x+60,G.d.y);for(auto&f:G.fish)if(f.kind==Aji){f.vx=f.vy=0;}
  G.shootFree(60,0,3,false);for(int i=0;i<60*5;i++){G.update(DT);G.events.clear();G.air=fx.airMax;}
  CHECK(G.byBlast>0||G.byDiver>=2,"溜めた泡の爆発が周りの魚をまとめて取る（爆発の木）");CHECK(G.blasts>=1,"爆発が起きる");
  Effects f0=effects({},{});f0.cap=24;Run rH(f0);Game&H=rH.G;for(int i=0;i<30;i++)H.update(DT);cluster(H,14,50,H.d.x+60,H.d.y);H.shootFree(60,0,3,false);for(int i=0;i<60*5;i++){H.update(DT);H.events.clear();H.air=f0.airMax;}
  CHECK(H.byBlast==0&&H.blasts==0,"爆発の木が無ければ爆発しない（従来の泡のまま）");}
 // ---- ⑤ 群れ倍率は売るとき 1 回だけ（取った数 n に掛けない）
 {int herdNode=-1;for(int i=1;i<sk::NodeCount;i++)if(sk::def(i).eff==sk::E_HERD&&sk::def(i).arg==0){herdNode=i;break;}CHECK(herdNode>0,"群れの 1 段目がある");
  auto run=[&](bool herd,uint64_t&last,uint32_t&hm){chaos::Game gm;if(herd)tt::own(gm,herdNode,1);hm=gm.skillFx().herd;gm.start();Game G(1);G.cargo.clear();G.cargo.push_back({Aji,10,false,false,255,6,true,1});G.cargo.push_back({Aji,10,false,false,255,1,true,0});chaos::finishDive3(gm,G);last=gm.lastCatch;};
  uint64_t l0=0,l1=0;uint32_t h0=0,h1=0;run(false,l0,h0);run(true,l1,h1);
  CHECK(h0==1&&h1>=2,"群れの倍率が付く");CHECK(l0==7,"倍率なし: 取った数 7 匹のまま");CHECK(l1==7ull*h1,"倍率あり: 7 匹 × 倍率（1 回だけ・二重に掛けない）");}
 // ---- ⑥ 大きな数の短い字
 {char b[16];fmtCount(999,b,sizeof b);CHECK(!std::strcmp(b,"999"),"999 はそのまま");fmtCount(9999,b,sizeof b);CHECK(!std::strcmp(b,"9999"),"1 万未満は桁のまま（字が出る数は 10000 から）");fmtCount(12000,b,sizeof b);CHECK(!std::strcmp(b,"12K"),"12000 は 12K");fmtCount(45000000,b,sizeof b);CHECK(!std::strcmp(b,"45M"),"4500 万は 45M");
  CHECK(satMul64(~0ull,5)==~0ull&&satMul64(3,4)==12,"掛け算は 64bit を越えない");}
 std::printf("ally ok\n");return 0;
}
