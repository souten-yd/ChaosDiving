// スペシャルダンジョン（include/chaos/dungeon.hpp）の絵。dive3_view.h の中から読み込む（px・rect・spr・Ref・glow を使う）。
// 3 つの時機: ①暗さの前（扉・盤・端末・番人は暗がりで暗く）②暗さの後（入口・出口・鍵・宝箱は暗がりでも見える）③札（取った知らせ・記録の文）。
// 素材は spr_deco.cds の dn_*（tools/make_dive_deco.py）。取れないときは何も描かない（扉は岩のまま・入口は岩の船体だけ）。
#pragma once
#include <functional>
namespace v3 {
struct DunArt{
 // ダンジョンごとの絵（0 D1 遺棄船・1 D2 鳴き洞・2 D3 旧・海洋研究所）。扉は [ダンジョン][Door の tag]: D1 鍵 0・電源 1／D2 崩れた坑木 1・反響の壁 2／D3 カードキー 0・自動扉 1
 Ref ent[3],ext[3],door[3][3],key[3],sw0[3],sw1[3],chest[3],note[3],guard[6];
 void bind(const SpriteSet*s){
  static const char*const en[3]={"dn_ent","dn_ent1","dn_ent2"},*const xn[3]={"dn_exit","dn_exit1","dn_exit2"},*const kn[3]={"dn_key","dn_key","dn_card"},
   *const s0[3]={"dn_sw0","dn_sw0_1","dn_sw0_2"},*const s1[3]={"dn_sw1","dn_sw1_1","dn_sw1_2"},*const cn[3]={"dn_chest","dn_chest","dn_chest2"},*const nn[3]={"dn_note","dn_note1","dn_note2"};
  static const char*const dn[3][3]={{"dn_door_k","dn_door_p",""},{"","dn_door_w","dn_door_e"},{"dn_door_c","dn_door_a",""}};
  for(int i=0;i<3;i++){ent[i]=findIn(s,en[i]);ext[i]=findIn(s,xn[i]);key[i]=findIn(s,kn[i]);sw0[i]=findIn(s,s0[i]);sw1[i]=findIn(s,s1[i]);chest[i]=findIn(s,cn[i]);note[i]=findIn(s,nn[i]);for(int k=0;k<3;k++)door[i][k]=dn[i][k][0]?findIn(s,dn[i][k]):Ref{};}
  static const char*const gn[6]={"dn_guard","dn_guard1","dn_guard2","dn_guard3","dn_guard4","dn_guard5"};for(int i=0;i<6;i++)guard[i]=findIn(s,gn[i]);set=s;
 }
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
 const int dn=G.dun<0?0:G.dun;const dive3::DunRun&R=G.runs[size_t(dn)];
 dundraw::eachZone(G,[&](const dive3::Seabed&z,float x0){
  for(auto&o:z.items){
   const int px_=int(std::lround(x0+o.c*TILE))-cx;if(px_<-80||px_>g.w+80)continue;
   switch(o.kind){
    case dive3::ObjKind::Door:{const int tg=o.tag<0?0:o.tag>2?2:o.tag;const Ref&r=A.door[dn][tg];
     if(dn==1&&tg==2){   // 反響の壁: 兜（echo）があれば遠くからも波紋が見える。無ければ近づいたとき（4 マス）だけ、波紋がうっすら浮かぶ
      const float wx=x0+o.c*TILE+TILE*.5f,wy=(o.r+o.h*.5f)*TILE,dd=hyp(G.d.x-wx,G.d.y-wy);const bool seen=G.fx.echo||dd<4.f*TILE;if(!seen)break;
      const unsigned a=A16(G.fx.echo?.9f:clampf(1.15f-dd/(4.f*TILE),.25f,.9f));const unsigned fr=unsigned(int(tm/.38f))%3;
      for(int k=0;k<int(o.h);k++)spr(g,r,fr,x0+o.c*TILE-cx,(o.r+float(k))*TILE-cy,false,0,1,1,a);break;}
     for(int k=0;k<int(o.h);k++)spr(g,r,0,x0+o.c*TILE-cx,(o.r+float(k))*TILE-cy);break;}
    case dive3::ObjKind::Switch:{const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;if(R.power)spr(g,A.sw1[dn],unsigned(int(tm/.16f))%3,x-cx,y-cy);else spr(g,A.sw0[dn],0,x-cx,y-cy);break;}
    case dive3::ObjKind::Note:spr(g,A.note[dn],unsigned(int(tm/.38f))%2,x0+o.c*TILE-cx,(o.r+1.f)*TILE-cy);break;
    case dive3::ObjKind::Guard:{const dive3::Pt p=dive3::guardPos(o,G.time,x0);const int gt=o.tag<0?0:o.tag>5?5:o.tag;
     const unsigned nf=gt==2?1u:2u,fr=unsigned(int(tm/(gt==1?.16f:.26f)))%nf;const bool fl=gt!=2&&std::sin(tm*(gt==1?.8f:.8f)+o.vy)<0;
     if(gt==2){const float sw=std::sin(G.time*o.vx+o.vy)*.35f;spr(g,A.guard[gt],0,p.x-cx,p.y-cy,false,sw);}   // 揺れる岩: 揺れに合わせて少し傾ける
     else spr(g,A.guard[gt],fr,p.x-cx,p.y-cy,fl);break;}
    default:break;}
  }});
}
// ②暗さの後（暗がりでも見える物）
inline void drawDunGlow(Surface&g,const DunArt&A,const Game&G,float tm,int cx,int cy){
 if(!A.set)return;const Col&C=col();const int dn=G.dun<0?0:G.dun;
 dundraw::eachZone(G,[&](const dive3::Seabed&z,float x0){
  for(auto&o:z.items){
   const int sx=int(std::lround(x0+o.c*TILE))-cx;if(sx<-80||sx>g.w+80)continue;
   switch(o.kind){
    case dive3::ObjKind::Entrance:{if(o.tag<1||o.tag>3)break;const int id=o.tag-1;const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;
     glow(g,int(x)-cx,int(y)-cy-26,70+int(std::lround(std::sin(tm*3)*4)),id==1?rgb565(255,180,90):C.t,id==1?.2f:.13f);spr(g,A.ent[id],unsigned(int(tm/.45f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::DunExit:{const float x=x0+o.c*TILE,y=o.r*TILE;glow(g,int(x)-cx,int(y)-cy,30+int(std::lround(std::sin(tm*3)*2)),dn==1?C.w:C.t,.10f);spr(g,A.ext[dn],unsigned(int(tm/.5f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::Key:{const float x=x0+o.c*TILE,y=o.r*TILE+int(std::lround(std::sin(tm*3+o.c)*3));glow(g,int(x)-cx,int(y)-cy,14,dn==2?C.t:C.g,.12f);spr(g,A.key[dn],unsigned(int(tm/.32f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::Chest:{const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;glow(g,int(x)-cx,int(y)-cy-12,22+int(std::lround(std::sin(tm*2.5f)*2)),dn==2?C.t:C.g,.11f);spr(g,A.chest[dn],unsigned(int(tm/.52f))%2,x-cx,y-cy);}break;
    default:break;}
  }});
}
// ③札: 取った知らせ（上の中央）・記録の端末（下の中央の枠に 3 行）。部屋の名前は入った直後に 1 度
inline void drawDunHud(Surface&g,const DunArt&A,const Game&G){
 if(!A.set||!G.sea12)return;const Col&C=col();const int mx=g.w/2;
 if(G.inDun()){
  if(G.bannerT>0&&G.banner>=0&&G.banner<10){char n[16];if(G.dun<=0)snprintf(n,sizeof n,"dn_b%d",G.banner);else snprintf(n,sizeof n,"dn_b%d_%d",G.dun,G.banner);Ref r=findIn(A.set,n);Frame f;
   if(frameOf(r,0,f)){const int w=f.w+16,x=mx-w/2,y=30+(g.h>300?30:0);panel(g,x,y,w,24,C.g,.9f);dundraw::plate(g,A.set,n,mx,y+4);}}
  if(G.noteT>0&&G.noteId>=0&&G.noteId<9){char n[16];const int h=g.h>300?84:78,w=g.h>300?210:200,y=g.h-h-(g.h>300?64:30),x=mx-w/2;panel(g,x,y,w,h,C.c,.92f);
   snprintf(n,sizeof n,"dn_n%dt",G.noteId);dundraw::plate(g,A.set,n,mx,y+4);rect(g,x+8,y+23,w-16,1,C.c);
   for(int i=0;i<3;i++){snprintf(n,sizeof n,"dn_n%d%c",G.noteId,'a'+i);dundraw::plate(g,A.set,n,mx,y+28+i*17);}}
 }
}
}
