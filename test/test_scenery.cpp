// 潜水の景色（src/dive3_decor.h: 床と天井の飾り・遠景の影・光の筋・粒）の試験。
// 目的と根拠:
//  (1) 飾りの名前が素材（spr_deco.cds）に全部ある。名前が食い違うと、その飾りだけ黙って描かれなくなる（落ちないので気づけない）
//  (2) 置き場所の約束: 床の飾りは「開いたマスの下が岩」、天井の飾りは「開いたマスの上が岩」、その区の層に無い飾りは出ない、灯標・星灯標のマスには置かない。
//      同じ海・同じ区なら毎回同じ並び（海底と整数のハッシュだけで決まる。機種で景色が変わらない）
//  (3) 描く処理が面の外へ書かない・素材が無くても落ちない（320x240 と丸い 466x466・12 区の浅い所から底まで）。同じ状態なら同じ絵（時刻以外の乱れが無い）
#include "../src/dive3_view.h"
#include "../src/dive3_round.h"
#include "engine_common.hpp"
#include <memory>
using namespace dive3;using namespace engine;
static int fails=0;
#define CHECK(c,m) do{if(!(c)){printf("NG: %s\n",m);fails++;}else printf("ok: %s\n",m);}while(0)
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);
 static std::vector<Blob> blobs;blobs.reserve(16);static SpriteSet dc,dv,fh;static LayerView ter,sea,sear;
 auto spr=[&](SpriteSet&s,const char*n)->const SpriteSet*{std::string p=std::string(PACK_DIR)+"/"+n;if(!exists(p))return nullptr;blobs.push_back(loadFile(p));return s.parse(blobs.back().data(),blobs.back().size())?&s:nullptr;};
 auto lay=[&](LayerView&l,const char*n)->const LayerView*{std::string p=std::string(PACK_DIR)+"/"+n;if(!exists(p))return nullptr;blobs.push_back(loadFile(p));return l.parse(blobs.back().data(),blobs.back().size())?&l:nullptr;};
 const SpriteSet*deco=spr(dc,"spr_deco.cds");
 // (1) 名前
 {v3::Scenery S;S.bind(deco);int miss=0;for(int i=0;i<v3::DECO_KINDS;i++)if(!S.dk[i].ok()){printf("   無い: %s\n",v3::kDeco[i].name);miss++;}for(int i=0;i<v3::FAR_COUNT;i++)if(!S.far[i].ok())miss++;
  CHECK(deco&&miss==0,"飾りと遠景の影の名前が spr_deco.cds に全部ある");}
 // (2) 置き場所
 {const uint64_t seed=5ull*0x9E3779B97F4A7C15ULL;int bad=0,lo=1<<30,hi=0;bool same=true;int perLayer[4]={0,0,0,0};
  for(int z=0;z<ZONES;z++){Seabed sb=generateSeaZone(seed,z);v3::Scenery A,B;A.build(sb,z*COLS);B.build(sb,z*COLS);
   if(A.items.size()!=B.items.size())same=false;else for(size_t i=0;i<A.items.size();i++)if(A.items[i].x!=B.items[i].x||A.items[i].y!=B.items[i].y||A.items[i].kind!=B.items[i].kind)same=false;
   lo=std::min(lo,int(A.items.size()));hi=std::max(hi,int(A.items.size()));perLayer[sb.layer]+=int(A.items.size());
   for(auto&d:A.items){const int c=int(d.x)/TILE-z*COLS,r=int(d.y)/TILE;   // 床: y は床の岩の上の端（＝岩のマスの行）・天井: y は開いたマスの上の端
    const bool seep=d.kind==v3::DECO_SEEP;const int place=seep?0:v3::kDeco[d.kind].place;
    if(!seep){const v3::BioPick&bp=v3::bioPick(sb.bio,place);bool in=false;for(int q=0;q<bp.n;q++)if(bp.kind[q]==d.kind)in=true;if(!in)bad++;}   // そのバイオームの組み合わせ表にある飾りだけ
    if(place==0){if(!sb.solid(c,r)||sb.solid(c,r-1))bad++;}else{if(sb.solid(c,r)||!sb.solid(c,r-1))bad++;}
    const int oc=c,orow=place==0?r-1:r;for(auto&o:sb.items)if((o.kind==ObjKind::Beacon||o.kind==ObjKind::Lamp)&&int(o.c)==oc&&int(o.r)==orow)bad++;}
  }
  printf("   飾りの数: 区ごとに %d〜%d・層ごとの合計 %d/%d/%d/%d\n",lo,hi,perLayer[0],perLayer[1],perLayer[2],perLayer[3]);
  CHECK(bad==0,"飾りは床・天井の決まった所だけ・その層の組み合わせだけ・灯標のマスを避ける");
  CHECK(same,"同じ海の同じ区は同じ飾りの並び");
  CHECK(lo>=40&&hi<=700,"飾りの数は区ごとに 40〜700（少なすぎず、持ちすぎない）");}
 // (3) 面の外へ書かない・素材なしで落ちない・同じ状態なら同じ絵
 {bool guardOk=true,sameOk=true;int frames=0;
  for(int pass=0;pass<2;pass++)for(int round=0;round<2;round++){
   v3::View V;V.art.diver=spr(dv,"spr_diver.cds");V.art.fish=spr(fh,"spr_fish.cds");V.art.deco=pass?nullptr:deco;
   V.art.terrain=pass?nullptr:lay(ter,"terrain.cdl");V.art.sea=pass?nullptr:lay(round?sear:sea,round?"bg_sea_r.cdl":"bg_sea.cdl");V.art.bind();dive3::world()=dive3::World{};V.init();   // 前の Game が消えた後の世界の指しを外してから（飾りの組み立てが読む）
   const int W=round?v3::RW:SW,H=round?v3::RH:SH,PAD=W*8;
   for(int z=0;z<ZONES;z+=round?3:1)for(int row=2;row<ROWS-1;row+=round?6:4){
    Effects fxd;{RigLevels rg{};rg[R_LIGHT]=uint8_t(z%4);fxd=effects(rg);}
    SeaSpec ssp;ssp.seed=5ull*0x9E3779B97F4A7C15ULL;ssp.home=0;ssp.lit=0;
    std::unique_ptr<Game> gp(new Game(7,T.cap,nullptr,1,1,1,nullptr,Wx::Clear,&fxd,&ssp));Game&G=*gp;if(round)G.setView(VIEW_ROUND);G.start();
    Seabed zz=generateSeaZone(ssp.seed,z);int bc=-1,br=-1,bd=1<<30;
    for(int r=1;r<ROWS-1;r++)for(int c=3;c<COLS-3;c++)if(!zz.solid(c,r)){int dd=std::abs(r-row)*4+std::abs(c-(z%2?8:30));if(dd<bd){bd=dd;bc=c;br=r;}}
    G.d.path.clear();G.d.hasTgt=false;G.d.x=z*WW+bc*48.f+24;G.d.y=br*48.f+24;G.air=G.fx.airMax;
    for(int i=0;i<20;i++){G.update(1.f/60);G.events.clear();G.air=G.fx.airMax;}
    std::vector<uint16_t> buf(size_t(W)*H+2*PAD,0xA5C3),buf2;
    auto draw=[&](std::vector<uint16_t>&b){V.rs=12345;Surface s(b.data()+PAD,W,H,false);if(round)v3::drawDiveRound(s,V,G);else v3::drawDive(s,V,G);};
    draw(buf);for(int i=0;i<PAD;i++)if(buf[size_t(i)]!=0xA5C3||buf[size_t(PAD)+size_t(W)*H+size_t(i)]!=0xA5C3)guardOk=false;
    buf2.assign(buf.size(),0xA5C3);draw(buf2);if(buf!=buf2)sameOk=false;
    G.time+=37.3f;draw(buf);for(int i=0;i<PAD;i++)if(buf[size_t(i)]!=0xA5C3||buf[size_t(PAD)+size_t(W)*H+size_t(i)]!=0xA5C3)guardOk=false;   // 時刻が進んだ所（揺れ・明滅・横切る影の別の位相）
    frames+=3;
   }}
  printf("   描いたコマ: %d\n",frames);
  CHECK(guardOk,"景色を描いても面の前後へ書き出さない（素材あり・なし／320x240・丸い 466x466）");
  CHECK(sameOk,"同じ状態を 2 度描くと同じ絵になる");}
 if(fails){printf("%d 件の不一致\n",fails);return 1;}
 puts("scenery ok");return 0;
}
