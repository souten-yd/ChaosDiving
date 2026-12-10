// 新しい画面（題・港・店・工房・海図・図鑑・新しい魚）の触る場所が、見本の枠の位置と合っていることの試験。
// 数字は見本 design/docs/redesign/v3/tools/make_screens.py の panel/chip/menu_button の座標（コメントにその行の形を書く）。
// 絵（src/screens_v3.h）が描いた枠の画素も同じ表から出ているかを、描いた面で確かめる（pack が無いときは当たり判定だけ）。
#include <cassert>
#include <cstdio>
#include "engine_common.hpp"
#include "../src/screens_v3.h"
using namespace chaos;using namespace chaos::scr;using engine::SpriteSet;using engine::LayerView;using engine::Surface;
static void inside(const HitBox&b,int x,int y,int w,int h){   // 見本の矩形 (x,y,w,h) と同じ範囲か。外 1px は当たらない
 assert(b.x==x&&b.y==y&&b.w==w&&b.h==h);
 assert(b.contains(x,y)&&b.contains(x+w-1,y+h-1)&&!b.contains(x-1,y)&&!b.contains(x,y-1)&&!b.contains(x+w,y)&&!b.contains(x,y+h));
}
static void layout(){
 // 港: menu_button(im, 4/82/160/238, 186, 74/74/74/78, 50)・chip(...,y=4)・chip(268,26,48)
 inside(hShop,4,186,74,50);inside(hDive,82,186,74,50);inside(hFish,160,186,74,50);inside(hUki,238,186,78,50);
 inside(hCoins,4,4,62,18);inside(hTide,104,4,112,18);inside(hBook,268,4,48,18);
 assert(harborAt(41,211)==Harbor::Shop&&harborAt(119,211)==Harbor::Dive&&harborAt(197,211)==Harbor::Fish&&harborAt(277,211)==Harbor::Uki);
 assert(harborAt(80,200)==Harbor::None&&harborAt(158,200)==Harbor::None&&harborAt(236,200)==Harbor::None);   // ボタンの間
 assert(harborAt(280,12)==Harbor::Book&&harborAt(86,12)==Harbor::Exit&&harborAt(240,12)==Harbor::Gear&&harborAt(290,34)==Harbor::Sound&&harborAt(150,12)==Harbor::None);
 // 店: panel((12+i*102, 62, 12+i*102+92, 150))・panel((212,156,308,200))・chip(4,36,62)・chip(252,36,64)
 for(int i=0;i<3;i++)inside(sCard(i),12+i*102,62,92,88);
 inside(sOpen,212,156,96,44);inside(sCoins,4,36,62,18);inside(sRep,252,36,64,18);
 assert(shopCard(58,100)==0&&shopCard(160,100)==1&&shopCard(262,100)==2&&shopCard(106,100)==-1&&shopCard(100,151)==-1);
 // 工房: panel((126, 30+i*34, 314, 30+i*34+30))・panel((8,160,118,196))
 for(int i=0;i<4;i++)inside(gRow(i),126,30+i*34,188,30);
 inside(gUp,8,160,110,36);
 assert(gearRow(200,45)==0&&gearRow(200,79)==1&&gearRow(200,113)==2&&gearRow(200,147)==3&&gearRow(200,61)==-1&&gearRow(125,45)==-1);
 // 海図: panel((208,152,302,200))
 inside(cGo,208,152,94,48);
 // 図鑑: panel((6+(i%4)*78, 30+(i//4)*62, +74, +58))
 for(int i=0;i<8;i++)inside(jCard(i),6+(i%4)*78,30+(i/4)*62,74,58);
 assert(journalCard(10,35)==0&&journalCard(240,35)==3&&journalCard(10,95)==4&&journalCard(240,95)==7&&journalCard(81,35)==-1&&journalCard(10,153)==-1);
 // 下の帯（◀ 港）は y=206〜239 の左端
 assert(kBack.contains(8,214)&&kBack.contains(60,235)&&!kBack.contains(8,205));
 // 重なり（誤爆）がない: 同じ画面の当たり判定どうしは交わらない
 const HitBox hb[]={hExit,hGear,hBook,hSound,hShop,hDive,hFish,hUki,hCoins,hTide};
 for(auto&a:hb)for(auto&b:hb)if(&a!=&b)assert(!(a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h));
}
// ---- 描いた面の枠（pack があるとき）
static std::vector<Blob> blobs;static SpriteSet plates,uiSet;static LayerView layers[s3::BG_N];static bool layerOk[s3::BG_N];
static const LayerView* bgOf(int id,void*){
 if(!layerOk[id]){std::string p=std::string(PACK_DIR)+"/"+s3::kBgFile[id];if(!exists(p))return nullptr;blobs.push_back(loadFile(p));layerOk[id]=layers[id].parse(blobs.back().data(),blobs.back().size());}
 return layerOk[id]?&layers[id]:nullptr;
}
static const SpriteSet* load(SpriteSet&s,const char*n){std::string p=std::string(PACK_DIR)+"/"+n;if(!exists(p))return nullptr;blobs.push_back(loadFile(p));return s.parse(blobs.back().data(),blobs.back().size())?&s:nullptr;}
static uint16_t at(const std::vector<uint16_t>&b,int x,int y){return b[size_t(y)*320+x];}
static void rendered(){
 s3::Ctx C;C.pl=load(plates,"spr_scr.cds");static v3::View V;V.art.ui=load(uiSet,"spr_ui.cds");V.art.bind();C.nv=&V;C.bg=bgOf;
 if(!s3::ready(C)){printf("pack が無いので描画の枠の試験は飛ばす\n");return;}
 const s3::Pal&P=s3::pal();
 auto frame=[&](const HitBox&b,const std::vector<uint16_t>&px,uint16_t col){   // 当たり判定の四隅と辺の中ほどに、枠の色の画素がある
  for(int x:{b.x,b.x+b.w-1})for(int y:{b.y,b.y+b.h-1})if(at(px,x,y)!=col){fprintf(stderr,"枠の色が違う box=(%d,%d,%d,%d) at (%d,%d) got %04x want %04x\n",b.x,b.y,b.w,b.h,x,y,at(px,x,y),col);assert(false);}
  assert(at(px,b.x+b.w/2,b.y)==col&&at(px,b.x+b.w/2,b.y+b.h-1)==col&&at(px,b.x,b.y+b.h/2)==col&&at(px,b.x+b.w-1,b.y+b.h/2)==col);
 };
 auto surf=[&](std::vector<uint16_t>&b){b.assign(320*240,0);return Surface(b.data(),320,240,false);};
 chaos::Game gm;gm.permanent.coins=1280;gm.permanent.day=2;gm.permanent.stock[0]=3;s3::UiState u;u.gearSel=1;std::vector<uint16_t> px;
 {Surface s=surf(px);s3::drawHarbor(s,C,gm,u);frame(hShop,px,P.CR);frame(hDive,px,P.LT);frame(hFish,px,P.CR);frame(hUki,px,P.CR);frame(hExit,px,P.CR);frame(hGear,px,P.CR);frame(hBook,px,P.CR);frame(hSound,px,P.CR);frame(hCoins,px,P.G1);}
 {gm.permanent.signature=1;Surface s=surf(px);s3::drawShop(s,C,gm);for(int i=0;i<3;i++)frame(sCard(i),px,i==1?P.LT:P.CR);frame(sOpen,px,P.LT);frame(sSpec,px,P.CR);}
 {Surface s=surf(px);s3::drawGear(s,C,gm,u);for(int i=0;i<4;i++)frame(gRow(i),px,i==1?P.LT:P.CR);frame(gUp,px,P.CR);frame(gLab,px,P.CR);}   // 買えない間の「強くする」は CR の枠
 {gm.permanent.coins=1000;gm.permanent.parts=9;Surface s=surf(px);s3::drawGear(s,C,gm,u);frame(gUp,px,P.LT);}
 {Surface s=surf(px);s3::drawChart(s,C,gm);frame(cGo,px,P.LT);}
 {gm.permanent.speciesSeen=0xB;u.jSel=3;Surface s=surf(px);s3::drawJournal(s,C,gm,u);for(int i=0;i<8;i++)frame(jCard(i),px,i==3?P.LT:s3::seen(gm,i)?P.CR:P.H2);frame(jMap,px,P.CR);frame(jRec,px,P.CR);frame(jHelp,px,P.CR);}
 {Surface s=surf(px);s3::drawTitle(s,C,gm);frame({96,213,128,22},px,P.LT);}
 {Surface s=surf(px);s3::drawNewFish(s,C,3);}
 // 札を読まない（pack が壊れている）ときは ready が false になり、呼び出し側が従来の画面へ戻れる
 s3::Ctx none;assert(!s3::ready(none));
}
int main(){layout();rendered();printf("screens ok\n");}
