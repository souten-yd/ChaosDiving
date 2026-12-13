// 設定の画面（港の「設定」札から開く。音と画質）の絵。CoreS3（320x240・1 枚にまとめる）と StopWatch（丸い 466x466・音と画質／画質カスタムの 2 枚）。
// 決まり・触る場所・保存は include/chaos/settings.hpp・screen_hits*.hpp・src/main.cpp。札は assets/v2/gfx（tools/make_gfx_plates.py → spr_gfx.cds）。
// 札の名前は全部 g_ で始まる（この束だけから引く。港などの札 spr_scr.cds にも g_ で始まる別の札があるので、道具は TG・buttonG を使う）。
// Arduino・M5 に依存せず、firmware（screens_fw.h）と host の PNG 書き出し（test/render_screens.cpp）で同じコードが動く。
#pragma once
#include "screens_round.h"
namespace s3 {
namespace gs {   // 札の名前を状態から選ぶ（名前は tools/make_gfx_plates.py の P と同じ）
inline const char* snd(int i,bool hot){static const char* const N[3][2]={{"g_off","g_offh"},{"g_lo","g_loh"},{"g_hi","g_hih"}};return N[i][hot?1:0];}
inline const char* q(int k,bool hot){static const char* const N[4][2]={{"g_q_hi","g_q_hih"},{"g_q_mid","g_q_midh"},{"g_q_lite","g_q_liteh"},{"g_q_cus","g_q_cush"}};return N[k][hot?1:0];}
inline const char* item(uint8_t bit){return bit==chaos::gfxset::kHalf?"g_fine":bit==chaos::gfxset::kShafts?"g_shaft":bit==chaos::gfxset::kFar?"g_far":bit==chaos::gfxset::kWash?"g_wash":bit==chaos::gfxset::kDeco?"g_deco":"g_drift";}
inline const char* state(uint8_t bit,bool drawn){return bit==chaos::gfxset::kHalf?(drawn?"g_fullh":"g_half"):(drawn?"g_onh":"g_off");}   // 入・等倍は灯りの色、切・半分は灰
inline const char* title(){return "g_title";}
}
// 項目 1 つ（左に名前・右に入／切）。入（描く）のとき灯りの縁
inline void toggleCell(Surface&g,const Ctx&c,const chaos::HitBox&b,uint8_t bit,bool drawn,int padX,int textDy){
 const Pal&P=pal();boxHit(g,b,drawn?P.LT:P.CR,drawn?P.NV:P.K1,drawn?P.G1:-1);
 TG(g,c,gs::item(bit),b.x+padX,b.y+textDy);TG(g,c,gs::state(bit,drawn),b.x+b.w-padX,b.y+textDy,2);
}
inline void drawSettings(Surface&g,const Ctx&c,const Ui2&u){
 using namespace chaos::scr;using namespace chaos::gfxset;const Pal&P=pal();drawBg(g,c,BG_JOURNAL,P.K1);header(g);TG(g,c,gs::title(),8,4);
 const Gfx gx{u.setLevel,u.setCustom};const int sp=shownPreset(gx,false);
 TG(g,c,"g_snd",8,34);for(int i=0;i<3;i++)buttonG(g,c,setSnd(i),gs::snd(i,u.setSound==i),u.setSound==i);
 TG(g,c,"g_gfx",8,62);
 {const int k[3]={0,2,3};   // 高・軽・カスタム（細かさが無いので中は出さない）
  for(int i=0;i<3;i++){const bool hot=k[i]==3?gx.level==Custom:sp==k[i];buttonG(g,c,setGfx(i),gs::q(k[i],hot),hot);}}
 for(int i=0;i<5;i++)toggleCell(g,c,setTog(i),kItemsFlat[i],drawn(gx,kItemsFlat[i]),8,5);
 TG(g,c,"g_order",160,168,1);TG(g,c,"g_next",160,185,1);
 v3::rect(g,0,206,320,34,P.K1);v3::rect(g,0,206,320,1,P.G1);TG(g,c,"g_back",8,214);
}
}
namespace s3r {
using namespace engine;using namespace s3;using chaos::HitBox;
inline void drawSettings(Surface&g,const Ctx&c,const Ui2&u){
 using namespace chaos::scrr;using namespace chaos::gfxset;const Pal&P=pal();softBg(g,F_JOURNAL);(void)P;
 const Gfx gx{u.setLevel,u.setCustom};
 if(u.setPage==0){
  const int sp=shownPreset(gx,true);
  TG(g,c,gs::title(),RC,48,1);
  TG(g,c,"g_snd",132,setSnd(0).y+17,2);for(int i=0;i<3;i++)buttonG(g,c,setSnd(i),gs::snd(i,u.setSound==i),u.setSound==i);
  TG(g,c,"g_gfx",132,setGfx(0).y+17,2);for(int i=0;i<3;i++){const bool hot=sp==i;buttonG(g,c,setGfx(i),gs::q(i,hot),hot);}
  for(int i=0;i<3;i++){   // 目安「約 12 fps」（札と数字を並べて、ボタンの真ん中へ）
   char n[8];snprintf(n,sizeof n,"%d",kFps[i]);const int w=pwG(c,"g_about")+3+numW(n)+3+pwG(c,"g_fps");const HitBox b=setGfx(i);int x=b.x+(b.w-w)/2;const int y=b.y+b.h+4;
   x+=TG(g,c,"g_about",x,y)+3;snum(g,c,n,x,y+2,'w');x+=numW(n)+3;TG(g,c,"g_fps",x,y);
  }
  buttonG(g,c,setCus,gx.level==Custom?"g_cusgoh":"g_cusgo",gx.level==Custom);
  TG(g,c,"g_next",RC,setCus.y+setCus.h+12,1);
 }else{
  TG(g,c,"g_cushd",RC,58,1);
  for(int i=0;i<6;i++)toggleCell(g,c,setTog(i),kItemsRound[i],drawn(gx,kItemsRound[i]),12,17);
  TG(g,c,"g_order",RC,setTog(5).y+setTog(5).h+14,1);TG(g,c,"g_next",RC,setTog(5).y+setTog(5).h+34,1);
 }
 buttonG(g,c,kBack,"g_back",false);
}
}
