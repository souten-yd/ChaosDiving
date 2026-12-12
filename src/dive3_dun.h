// スペシャルダンジョン（include/chaos/dungeon.hpp）の絵。dive3_view.h の中から読み込む（px・rect・spr・Ref・glow を使う）。
// 3 つの時機: ①暗さの前（扉・盤・端末・番人は暗がりで暗く）②暗さの後（入口・出口・鍵・宝箱は暗がりでも見える）③札（取った知らせ・記録の文）。
// 素材は spr_deco.cds の dn_*（tools/make_dive_deco.py）。取れないときは何も描かない（扉は岩のまま・入口は岩の船体だけ）。
#pragma once
#include <functional>
namespace v3 {
struct DunArt{
 // ダンジョンごとの絵（0 D1 遺棄船・1 D2 鳴き洞・2 D3 旧・海洋研究所・3 D4 星船の格納庫・4 D5 冬眠区画）。扉は [ダンジョン][Door の tag]: D1 鍵 0・電源 1／D2 崩れた坑木 1・反響の壁 2／D3 カードキー 0・自動扉 1／D4 星船の扉 1／D5 凍った扉 1
 // sw0b/sw1b: D5 の冷凍機の停止盤（動いている／止まった）。turret: D4 の防衛の砲台
 Ref ent[5],ext[5],door[5][3],key[5],sw0[5],sw1[5],chest[5],note[5],guard[9],sw0b,sw1b,turret;
 void bind(const SpriteSet*s){
  static const char*const en[5]={"dn_ent","dn_ent1","dn_ent2","dn_ent3","dn_ent4"},*const xn[5]={"dn_exit","dn_exit1","dn_exit2","dn_exit3","dn_exit4"},*const kn[5]={"dn_key","dn_key","dn_card","dn_card","dn_card"},
   *const s0[5]={"dn_sw0","dn_sw0_1","dn_sw0_2","dn_sw0_3","dn_sw0_4"},*const s1[5]={"dn_sw1","dn_sw1_1","dn_sw1_2","dn_sw1_3","dn_sw1_4"},*const cn[5]={"dn_chest","dn_chest","dn_chest2","dn_chest3","dn_chest4"},*const nn[5]={"dn_note","dn_note1","dn_note2","dn_note3","dn_note4"};
  static const char*const dn[5][3]={{"dn_door_k","dn_door_p",""},{"","dn_door_w","dn_door_e"},{"dn_door_c","dn_door_a",""},{"","dn_door_s",""},{"","dn_door_f",""}};
  for(int i=0;i<5;i++){ent[i]=findIn(s,en[i]);ext[i]=findIn(s,xn[i]);key[i]=findIn(s,kn[i]);sw0[i]=findIn(s,s0[i]);sw1[i]=findIn(s,s1[i]);chest[i]=findIn(s,cn[i]);note[i]=findIn(s,nn[i]);for(int k=0;k<3;k++)door[i][k]=dn[i][k][0]?findIn(s,dn[i][k]):Ref{};}
  static const char*const gn[9]={"dn_guard","dn_guard1","dn_guard2","dn_guard3","dn_guard4","dn_guard5","dn_guard6","dn_guard7","dn_guard8"};for(int i=0;i<9;i++)guard[i]=findIn(s,gn[i]);
  sw0b=findIn(s,"dn_sw0_4b");sw1b=findIn(s,"dn_sw1_4b");turret=findIn(s,"dn_turret");set=s;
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
    case dive3::ObjKind::Switch:{const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;
     if(dn==4&&o.tag==2){if(R.doors&8)spr(g,A.sw1b,unsigned(int(tm/.3f))%3,x-cx,y-cy);else spr(g,A.sw0b,0,x-cx,y-cy);break;}   // 冷凍機の停止盤（止まると灯りが消えて赤い停止の灯）
     if(R.power)spr(g,A.sw1[dn],unsigned(int(tm/.16f))%3,x-cx,y-cy);else spr(g,A.sw0[dn],0,x-cx,y-cy);break;}
    case dive3::ObjKind::Turret:{const float x=x0+o.c*TILE,y=o.r*TILE;const float aim=dive3::turretAim(o,G.time);const bool hot=G.turT>0;spr(g,A.turret,hot?1u:0u,x-cx,y-cy,false,aim+1.5708f);break;}   // 砲台は見張りの向きへ首を振る（当てたときは赤く光る）
    case dive3::ObjKind::Note:spr(g,A.note[dn],unsigned(int(tm/.38f))%2,x0+o.c*TILE-cx,(o.r+1.f)*TILE-cy);break;
    case dive3::ObjKind::Guard:{const dive3::Pt p=dive3::guardPos(o,G.time,x0);const int gt=o.tag<0?0:o.tag>8?8:o.tag;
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
    case dive3::ObjKind::Entrance:{if(o.tag<1||o.tag>5)break;const int id=o.tag-1;const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;
     glow(g,int(x)-cx,int(y)-cy-26,70+int(std::lround(std::sin(tm*3)*4)),id==1?rgb565(255,180,90):id==3?rgb565(255,200,80):id==4?rgb565(190,235,255):C.t,id==1?.2f:id==3?.22f:id==4?.2f:.13f);spr(g,A.ent[id],unsigned(int(tm/.45f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::DunExit:{const float x=x0+o.c*TILE,y=o.r*TILE;glow(g,int(x)-cx,int(y)-cy,30+int(std::lround(std::sin(tm*3)*2)),dn==1||dn==4?C.w:C.t,.10f);spr(g,A.ext[dn],unsigned(int(tm/.5f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::Key:{const float x=x0+o.c*TILE,y=o.r*TILE+int(std::lround(std::sin(tm*3+o.c)*3));glow(g,int(x)-cx,int(y)-cy,14,dn==2?C.t:C.g,.12f);spr(g,A.key[dn],unsigned(int(tm/.32f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::Chest:{const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;glow(g,int(x)-cx,int(y)-cy-12,22+int(std::lround(std::sin(tm*2.5f)*2)),dn==2||dn==4?C.t:C.g,.11f);spr(g,A.chest[dn],unsigned(int(tm/.52f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::Turret:{   // 防衛の砲台の見張りの光（暗がりでも見える）。長さ w マス・先ほど広がる。中心の筋の上へ光の玉を並べ、縁を細い線で引く
     const float tx=x0+o.c*TILE,ty=o.r*TILE,aim=dive3::turretAim(o,G.time),len=o.w*TILE,ca=std::cos(aim),sa=std::sin(aim);const bool hot=G.turT>0;const uint16_t cc=hot?C.r:rgb565(255,110,90);
     for(float L=22.f;L<len;L+=26.f){const float hw=L*std::tan(dive3::turretHalf(L));const int gx=int(tx+ca*L)-cx,gy=int(ty+sa*L)-cy;if(gx<-60||gx>g.w+60||gy<-60||gy>g.h+60)continue;glow(g,gx,gy,int(hw*.9f)+8,cc,.16f+(hot?.08f:0.f));}
     for(int e=-1;e<=1;e+=2)for(float L=14.f;L<len;L+=7.f){const float a=aim+e*dive3::turretHalf(L);const int gx=int(tx+std::cos(a)*L)-cx,gy=int(ty+std::sin(a)*L)-cy;if(gx<0||gx>=g.w||gy<0||gy>=g.h)continue;rect(g,gx,gy,2,2,cc,A16(.85f));}
     glow(g,int(tx)-cx,int(ty)-cy,10+int(std::lround(std::sin(tm*5)*2)),cc,hot?.3f:.2f);}break;
    default:break;}
  }});
}
// ③札: 取った知らせ（上の中央）・記録の端末（下の中央の枠に 3 行）。部屋の名前は入った直後に 1 度
inline void drawDunHud(Surface&g,const DunArt&A,const Game&G){
 if(!A.set||!G.sea12)return;const Col&C=col();const int mx=g.w/2;
 if(G.inDun()){
  if(G.bannerT>0&&G.banner>=0&&G.banner<11){char n[16];if(G.dun<=0)snprintf(n,sizeof n,"dn_b%d",G.banner);else snprintf(n,sizeof n,"dn_b%d_%d",G.dun,G.banner);Ref r=findIn(A.set,n);Frame f;
   if(frameOf(r,0,f)){const int w=f.w+16,x=mx-w/2,y=30+(g.h>300?30:0);panel(g,x,y,w,24,C.g,.9f);dundraw::plate(g,A.set,n,mx,y+4);}}
  if(G.noteT>0&&G.noteId>=0&&G.noteId<15){char n[16];const int h=g.h>300?84:78,w=g.h>300?210:200,y=g.h-h-(g.h>300?64:30),x=mx-w/2;panel(g,x,y,w,h,C.c,.92f);
   snprintf(n,sizeof n,"dn_n%dt",G.noteId);dundraw::plate(g,A.set,n,mx,y+4);rect(g,x+8,y+23,w-16,1,C.c);
   for(int i=0;i<3;i++){snprintf(n,sizeof n,"dn_n%d%c",G.noteId,'a'+i);dundraw::plate(g,A.set,n,mx,y+28+i*17);}}
 }
}
}
