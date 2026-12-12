// スペシャルダンジョン（include/chaos/dungeon.hpp）の絵。dive3_view.h の中から読み込む（px・rect・spr・Ref・glow を使う）。
// 3 つの時機: ①暗さの前（扉・盤・端末・番人は暗がりで暗く）②暗さの後（入口・出口・鍵・宝箱は暗がりでも見える）③札（取った知らせ・記録の文）。
// 素材は spr_deco.cds の dn_*（tools/make_dive_deco.py）。取れないときは何も描かない（扉は岩のまま・入口は岩の船体だけ）。
#pragma once
#include <functional>
namespace v3 {
struct DunArt{
 Ref ent,ext,doorK,doorP,key,sw0,sw1,chest,note,guard;
 void bind(const SpriteSet*s){ent=findIn(s,"dn_ent");ext=findIn(s,"dn_exit");doorK=findIn(s,"dn_door_k");doorP=findIn(s,"dn_door_p");key=findIn(s,"dn_key");sw0=findIn(s,"dn_sw0");sw1=findIn(s,"dn_sw1");chest=findIn(s,"dn_chest");note=findIn(s,"dn_note");guard=findIn(s,"dn_guard");set=s;}
 const SpriteSet*set=nullptr;
};
namespace dundraw{
// 札（縁取り付き）を中心 x・上 y へ。無ければ何も描かない
inline int plate(Surface&g,const SpriteSet*s,const char*n,int cx,int y){Ref r=findIn(s,n);Frame f;if(!frameOf(r,0,f))return 0;spr(g,r,0,float(cx),float(y+f.h/2));return f.w;}   // 札の原点は中心
inline void eachZone(const Game&G,const std::function<void(const dive3::Seabed&,float)>&fn){fn(G.sb,G.zoneX(G.sb));if(G.nbOn)fn(G.nb,G.zoneX(G.nb));}
}
// ①暗さの前
inline void drawDunBack(Surface&g,const DunArt&A,const Game&G,float tm,int cx,int cy){
 if(!A.set)return;
 const dive3::DunRun&R=G.runs[size_t(G.dun<0?0:G.dun)];
 dundraw::eachZone(G,[&](const dive3::Seabed&z,float x0){
  for(auto&o:z.items){
   const int px_=int(std::lround(x0+o.c*TILE))-cx;if(px_<-80||px_>g.w+80)continue;
   switch(o.kind){
    case dive3::ObjKind::Door:{const Ref&r=o.tag==0?A.doorK:A.doorP;for(int k=0;k<int(o.h);k++)spr(g,r,0,x0+o.c*TILE-cx,(o.r+float(k))*TILE-cy);break;}
    case dive3::ObjKind::Switch:{const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;if(R.power)spr(g,A.sw1,unsigned(int(tm/.16f))%3,x-cx,y-cy);else spr(g,A.sw0,0,x-cx,y-cy);break;}
    case dive3::ObjKind::Note:spr(g,A.note,unsigned(int(tm/.38f))%2,x0+o.c*TILE-cx,(o.r+1.f)*TILE-cy);break;
    case dive3::ObjKind::Guard:{const dive3::Pt p=dive3::guardPos(o,G.time,x0);spr(g,A.guard,unsigned(int(tm/.26f))%2,p.x-cx,p.y-cy,std::sin(tm*.8f+o.vy)<0);break;}
    default:break;}
  }});
}
// ②暗さの後（暗がりでも見える物）
inline void drawDunGlow(Surface&g,const DunArt&A,const Game&G,float tm,int cx,int cy){
 if(!A.set)return;const Col&C=col();
 dundraw::eachZone(G,[&](const dive3::Seabed&z,float x0){
  for(auto&o:z.items){
   const int sx=int(std::lround(x0+o.c*TILE))-cx;if(sx<-80||sx>g.w+80)continue;
   switch(o.kind){
    case dive3::ObjKind::Entrance:if(o.tag!=1)break;{const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;glow(g,int(x)-cx,int(y)-cy-26,70+int(std::lround(std::sin(tm*3)*4)),C.t,.13f);spr(g,A.ent,unsigned(int(tm/.45f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::DunExit:{const float x=x0+o.c*TILE,y=o.r*TILE;glow(g,int(x)-cx,int(y)-cy,30+int(std::lround(std::sin(tm*3)*2)),C.t,.10f);spr(g,A.ext,unsigned(int(tm/.5f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::Key:{const float x=x0+o.c*TILE,y=o.r*TILE+int(std::lround(std::sin(tm*3+o.c)*3));glow(g,int(x)-cx,int(y)-cy,14,C.g,.12f);spr(g,A.key,unsigned(int(tm/.32f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::Chest:{const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;glow(g,int(x)-cx,int(y)-cy-12,22+int(std::lround(std::sin(tm*2.5f)*2)),C.g,.11f);spr(g,A.chest,unsigned(int(tm/.52f))%2,x-cx,y-cy);}break;
    default:break;}
  }});
}
// ③札: 取った知らせ（上の中央）・記録の端末（下の中央の枠に 3 行）。部屋の名前は入った直後に 1 度
inline void drawDunHud(Surface&g,const DunArt&A,const Game&G){
 if(!A.set||!G.sea12)return;const Col&C=col();const int mx=g.w/2;
 if(G.inDun()){
  if(G.bannerT>0&&G.banner>=0&&G.banner<8){char n[16];snprintf(n,sizeof n,"dn_b%d",G.banner);Ref r=findIn(A.set,n);Frame f;
   if(frameOf(r,0,f)){const int w=f.w+16,x=mx-w/2,y=30+(g.h>300?30:0);panel(g,x,y,w,24,C.g,.9f);dundraw::plate(g,A.set,n,mx,y+4);}}
  if(G.noteT>0&&G.noteId>=0&&G.noteId<3){char n[16];const int h=g.h>300?84:78,w=g.h>300?210:200,y=g.h-h-(g.h>300?64:30),x=mx-w/2;panel(g,x,y,w,h,C.c,.92f);
   snprintf(n,sizeof n,"dn_n%dt",G.noteId);dundraw::plate(g,A.set,n,mx,y+4);rect(g,x+8,y+23,w-16,1,C.c);
   for(int i=0;i<3;i++){snprintf(n,sizeof n,"dn_n%d%c",G.noteId,'a'+i);dundraw::plate(g,A.set,n,mx,y+28+i*17);}}
 }
}
}
