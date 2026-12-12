// スペシャルダンジョン（include/chaos/dungeon.hpp）の絵。dive3_view.h の中から読み込む（px・rect・spr・Ref・glow を使う）。
// 3 つの時機: ①暗さの前（扉・盤・端末・番人は暗がりで暗く）②暗さの後（入口・出口・鍵・宝箱は暗がりでも見える）③札（取った知らせ・記録の文）。
// 素材は spr_deco.cds の dn_*（tools/make_dive_deco.py）。取れないときは何も描かない（扉は岩のまま・入口は岩の船体だけ）。
#pragma once
#include <functional>
namespace v3 {
struct DunArt{
 // ダンジョンごとの絵（0 D1 遺棄船・1 D2 鳴き洞・2 D3 旧・海洋研究所・3 D4 星船の格納庫・4 D5 冬眠区画・5 D6 結晶の書庫・6 D7 落ちた軌道塔・7 D8 核への回廊）。
 // 扉は [ダンジョン][Door の tag]: D1 鍵 0・電源 1／D2 崩れた坑木 1・反響の壁 2／D3 カードキー 0・自動扉 1／D4 星船の扉 1／D5 凍った扉 1／D6 結晶の扉 1〜3／D7 隔壁 1／D8 核の扉 1
 // sw0b/sw1b: D5 の冷凍機の停止盤（動いている／止まった）。turret: D4 の防衛の砲台。crys0/crys1: D6 の結晶（灯っていない・灯った）
 Ref ent[8],ext[8],door[8][4],key[8],sw0[8],sw1[8],chest[8],note[8],guard[15],sw0b,sw1b,turret,crys0,crys1;
 void bind(const SpriteSet*s){
  static const char*const en[8]={"dn_ent","dn_ent1","dn_ent2","dn_ent3","dn_ent4","dn_ent5","dn_ent6","dn_ent7"},*const xn[8]={"dn_exit","dn_exit1","dn_exit2","dn_exit3","dn_exit4","dn_exit5","dn_exit6","dn_exit7"},
   *const kn[8]={"dn_key","dn_key","dn_card","dn_card","dn_card","","",""},
   *const s0[8]={"dn_sw0","dn_sw0_1","dn_sw0_2","dn_sw0_3","dn_sw0_4","","dn_sw0_6","dn_sw0_7"},*const s1[8]={"dn_sw1","dn_sw1_1","dn_sw1_2","dn_sw1_3","dn_sw1_4","","dn_sw1_6","dn_sw1_7"},
   *const cn[8]={"dn_chest","dn_chest","dn_chest2","dn_chest3","dn_chest4","dn_chest5","dn_chest6","dn_chest7"},*const nn[8]={"dn_note","dn_note1","dn_note2","dn_note3","dn_note4","dn_note5","dn_note6","dn_note7"};
  static const char*const dn[8][4]={{"dn_door_k","dn_door_p","",""},{"","dn_door_w","dn_door_e",""},{"dn_door_c","dn_door_a","",""},{"","dn_door_s","",""},{"","dn_door_f","",""},{"","dn_door_g","dn_door_g","dn_door_g"},{"","dn_door_b","",""},{"","dn_door_n","",""}};
  auto f=[&](const char*n){return n[0]?findIn(s,n):Ref{};};
  for(int i=0;i<8;i++){ent[i]=f(en[i]);ext[i]=f(xn[i]);key[i]=f(kn[i]);sw0[i]=f(s0[i]);sw1[i]=f(s1[i]);chest[i]=f(cn[i]);note[i]=f(nn[i]);for(int k=0;k<4;k++)door[i][k]=f(dn[i][k]);}
  static const char*const gn[15]={"dn_guard","dn_guard1","dn_guard2","dn_guard3","dn_guard4","dn_guard5","dn_guard6","dn_guard7","dn_guard8","dn_guard9","dn_guard10","dn_guard11","dn_guard12","dn_guard13","dn_guard14"};for(int i=0;i<15;i++)guard[i]=findIn(s,gn[i]);
  sw0b=findIn(s,"dn_sw0_4b");sw1b=findIn(s,"dn_sw1_4b");turret=findIn(s,"dn_turret");crys0=findIn(s,"dn_crys0");crys1=findIn(s,"dn_crys1");set=s;
 }
 const SpriteSet*set=nullptr;
};
namespace dundraw{
// 札（縁取り付き）を中心 x・上 y へ。無ければ何も描かない
inline int plate(Surface&g,const SpriteSet*s,const char*n,int cx,int y){Ref r=findIn(s,n);Frame f;if(!frameOf(r,0,f))return 0;spr(g,r,0,float(cx),float(y+f.h/2));return f.w;}   // 札の原点は中心
inline void eachZone(const Game&G,const std::function<void(const dive3::Seabed&,float)>&fn){fn(G.sb,G.zoneX(G.sb));if(G.nbOn)fn(G.nb,G.zoneX(G.nb));}
}
// 番人の絵の 1 コマの長さ（秒。tag 0〜14）。D6〜D8 の番人 9〜14 はフレーム数 2
static const float kDunGuardT[15]={.26f,.16f,.26f,.26f,.26f,.26f,.26f,.26f,.26f,.38f,.3f,.26f,.4f,.42f,.3f};
// 入口が閉じているか（D8: 防衛の盾・姿勢制御が揃い、嵐でなければ「入れない」）。見た目だけの印
inline bool dunEntClosed(const Game&G,int id){return id==7&&!(G.fx.shield&&G.fx.posture&&G.wx==dive3::Wx::Storm);}
// ①暗さの前
inline void drawDunBack(Surface&g,const DunArt&A,const Game&G,float tm,int cx,int cy){
 if(!A.set)return;const Col&C=col();
 const int dn=G.dun<0?0:G.dun;const dive3::DunRun&R=G.runs[size_t(dn)];
 dundraw::eachZone(G,[&](const dive3::Seabed&z,float x0){
  for(auto&o:z.items){
   const int px_=int(std::lround(x0+o.c*TILE))-cx;if(px_<-80||px_>g.w+80)continue;
   switch(o.kind){
    case dive3::ObjKind::Door:{const int tg=o.tag<0?0:o.tag>3?3:o.tag;const Ref&r=A.door[dn][tg];
     if(dn==1&&tg==2){   // 反響の壁: 兜（echo）があれば遠くからも波紋が見える。無ければ近づいたとき（4 マス）だけ、波紋がうっすら浮かぶ
      const float wx=x0+o.c*TILE+TILE*.5f,wy=(o.r+o.h*.5f)*TILE,dd=hyp(G.d.x-wx,G.d.y-wy);const bool seen=G.fx.echo||dd<4.f*TILE;if(!seen)break;
      const unsigned a=A16(G.fx.echo?.9f:clampf(1.15f-dd/(4.f*TILE),.25f,.9f));const unsigned fr=unsigned(int(tm/.38f))%3;
      for(int k=0;k<int(o.h);k++)spr(g,r,fr,x0+o.c*TILE-cx,(o.r+float(k))*TILE-cy,false,0,1,1,a);break;}
     for(int k=0;k<int(o.h);k++)spr(g,r,0,x0+o.c*TILE-cx,(o.r+float(k))*TILE-cy);break;}
    case dive3::ObjKind::Switch:{const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;
     if(dn==4&&o.tag==2){if(R.doors&8)spr(g,A.sw1b,unsigned(int(tm/.3f))%3,x-cx,y-cy);else spr(g,A.sw0b,0,x-cx,y-cy);break;}   // 冷凍機の停止盤（止まると灯りが消えて赤い停止の灯）
     if(R.power)spr(g,A.sw1[dn],unsigned(int(tm/.16f))%3,x-cx,y-cy);else spr(g,A.sw0[dn],0,x-cx,y-cy);break;}   // D7 の発電機・D8 の共鳴の盤も同じ（R().power で回る）
    case dive3::ObjKind::Crystal:{   // D6 の結晶: 灯っていればくっきり脈打つ（dn_crys1）・無ければくすんだ灰青（dn_crys0）。結晶 1・2 は上に点で順番の印（1 個・2 個）
     const int id=o.tag&3;const bool lit=(R.lit>>id)&1;const float x=x0+o.c*TILE,y=o.r*TILE;
     if(lit)spr(g,A.crys1,unsigned(int(tm/.26f))%3,x-cx,y-cy);else spr(g,A.crys0,0,x-cx,y-cy);
     const int bx=int(std::lround(x))-cx,by=int(std::lround(y))-cy-27;const uint16_t dc=lit?C.w:rgb565(120,140,170);
     for(int k=0;k<id&&id<3;k++){const int ox=id==1?0:(k?3:-4);rect(g,bx+ox-1,by,2,2,dc);}break;}
    case dive3::ObjKind::Turret:{const float x=x0+o.c*TILE,y=o.r*TILE;const float aim=dive3::turretAim(o,G.time);const bool hot=G.turT>0;spr(g,A.turret,hot?1u:0u,x-cx,y-cy,false,aim+1.5708f);break;}   // 砲台は見張りの向きへ首を振る（当てたときは赤く光る）
    case dive3::ObjKind::Note:spr(g,A.note[dn],unsigned(int(tm/.38f))%2,x0+o.c*TILE-cx,(o.r+1.f)*TILE-cy);break;
    case dive3::ObjKind::Guard:{const dive3::Pt p=dive3::guardPos(o,G.time,x0);const int gt=o.tag<0?0:o.tag>14?14:o.tag;
     const unsigned nf=gt==2?1u:2u,fr=unsigned(int(tm/kDunGuardT[gt]))%nf;
     bool fl=gt!=2&&std::sin(tm*.8f+o.vy)<0;
     if(gt>=9){const dive3::Pt q=dive3::guardPos(o,G.time+.08f,x0);if(std::fabs(q.x-p.x)>.01f)fl=q.x<p.x;else fl=false;}   // D6〜D8 の番人: 進む向きへ向く
     if(gt==2){const float sw=std::sin(G.time*o.vx+o.vy)*.35f;spr(g,A.guard[gt],0,p.x-cx,p.y-cy,false,sw);}   // 揺れる岩: 揺れに合わせて少し傾ける
     else spr(g,A.guard[gt],fr,p.x-cx,p.y-cy,fl);break;}
    default:break;}
  }});
}
// ②暗さの後（暗がりでも見える物）
inline void drawDunGlow(Surface&g,const DunArt&A,const Game&G,float tm,int cx,int cy){
 if(!A.set)return;const Col&C=col();const int dn=G.dun<0?0:G.dun;const dive3::DunRun&R=G.runs[size_t(dn)];
 const float bt=std::sin(tm*3);
 dundraw::eachZone(G,[&](const dive3::Seabed&z,float x0){
  for(auto&o:z.items){
   const int sx=int(std::lround(x0+o.c*TILE))-cx;if(sx<-80||sx>g.w+80)continue;
   switch(o.kind){
    case dive3::ObjKind::Entrance:{if(o.tag<1||o.tag>8)break;const int id=o.tag-1;const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;const int gx=int(x)-cx,gy=int(y)-cy-26;
     if(id==7){   // D8 の入口: 開いていれば赤紫とシアンが脈打つ・閉じていれば暗く赤い印だけで脈も弱い（盾・姿勢制御・嵐の日が揃うまで）
      if(dunEntClosed(G,id)){const float pl=.5f+.5f*std::sin(tm*1.4f);glow(g,gx,gy,56,rgb565(70,10,30),.16f);spr(g,A.ent[id],unsigned(int(tm/.9f))%2,x-cx,y-cy);glow(g,gx,gy,34,rgb565(24,2,12),.34f);
       glow(g,gx,gy-4,10+int(pl*3),rgb565(190,30,50),.10f+.06f*pl);const int mx=gx,my=gy-4;for(int q=-5;q<=5;q+=1){px(g,mx+q,my+q,rgb565(220,50,60));px(g,mx+q,my-q,rgb565(220,50,60));}   // 赤い × の印
      }else{const float pl=.5f+.5f*std::sin(tm*2.4f);glow(g,gx,gy,76+int(pl*8),rgb565(210,60,190),.14f+.1f*pl);glow(g,gx,gy-6,44+int(pl*6),rgb565(70,230,235),.07f+.08f*(1.f-pl));spr(g,A.ent[id],unsigned(int(tm/.45f))%2,x-cx,y-cy);}
      break;}
     const uint16_t ec=id==1?rgb565(255,180,90):id==3?rgb565(255,200,80):id==4?rgb565(190,235,255):id==5?rgb565(150,200,255):id==6?rgb565(255,196,120):C.t;
     glow(g,gx,gy,70+int(std::lround(bt*4)),ec,id==1?.2f:id==3?.22f:id==4?.2f:id==5?.22f:id==6?.2f:.13f);
     if(id==5)glow(g,gx,gy-8,36,rgb565(210,225,255),.08f+.04f*bt);else if(id==6)glow(g,gx-14,gy,22,rgb565(255,170,80),.1f);   // D6 は青白の芯・D7 は窓の暖色
     spr(g,A.ent[id],unsigned(int(tm/.45f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::DunExit:{const float x=x0+o.c*TILE,y=o.r*TILE;const uint16_t xc=dn==1||dn==4?C.w:dn==5?rgb565(180,215,255):dn==6?rgb565(255,196,130):dn==7?rgb565(230,100,200):C.t;glow(g,int(x)-cx,int(y)-cy,30+int(std::lround(bt*2)),xc,dn>=5?.13f:.10f);spr(g,A.ext[dn],unsigned(int(tm/.5f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::Key:{const float x=x0+o.c*TILE,y=o.r*TILE+int(std::lround(std::sin(tm*3+o.c)*3));glow(g,int(x)-cx,int(y)-cy,14,dn==2?C.t:C.g,.12f);spr(g,A.key[dn],unsigned(int(tm/.32f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::Chest:{const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;const uint16_t cc=dn==2||dn==4?C.t:dn==5?rgb565(150,200,255):dn==7?rgb565(80,235,225):C.g;   // D6 は結晶の青白・D7 は工具箱の橙（C.g）・D8 は卵のシアン
     glow(g,int(x)-cx,int(y)-cy-12,22+int(std::lround(std::sin(tm*2.5f)*2)),cc,dn>=5?.13f:.11f);spr(g,A.chest[dn],unsigned(int(tm/.52f))%2,x-cx,y-cy);}break;
    case dive3::ObjKind::Crystal:{   // D6 の結晶: 灯った結晶は暗がりでも見える（光のにじみ＋絵をもう一度）
     const int id=o.tag&3;if(!((R.lit>>id)&1))break;const float x=x0+o.c*TILE,y=o.r*TILE;const int gx=int(std::lround(x))-cx,gy=int(std::lround(y))-cy;const float pl=.5f+.5f*std::sin(tm*4.f+float(id));
     glow(g,gx,gy,40+int(pl*5),rgb565(120,170,255),.10f+.05f*pl);glow(g,gx,gy,20,rgb565(220,235,255),.10f);spr(g,A.crys1,unsigned(int(tm/.26f))%3,float(gx),float(gy));
     for(int k=0;k<id&&id<3;k++){const int ox=id==1?0:(k?3:-4);rect(g,gx+ox-1,gy-27,2,2,C.w);}break;}
    case dive3::ObjKind::Switch:if(R.power&&(dn==6||dn==7)){const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;const float pl=.5f+.5f*std::sin(tm*7.f);   // 回っている発電機（黄の電光）・鳴っている共鳴の盤（シアン）
      glow(g,int(x)-cx,int(y)-cy-18,22+int(pl*4),dn==6?rgb565(255,224,80):rgb565(90,235,235),.12f+.05f*pl);}break;
    case dive3::ObjKind::Note:if(dn>=5){const float x=x0+o.c*TILE,y=(o.r+1.f)*TILE;glow(g,int(x)-cx,int(y)-cy-16,16,dn==5?rgb565(140,190,255):dn==6?rgb565(120,230,200):rgb565(90,235,235),.09f+.03f*bt);}break;
    case dive3::ObjKind::Guard:{const int gt=o.tag;if(gt<11||gt>14)break;const dive3::Pt p=dive3::guardPos(o,G.time,x0);const int gx=int(p.x)-cx,gy=int(p.y)-cy;if(gx<-60||gx>g.w+60||gy<-60||gy>g.h+60)break;   // 光る番人（火花のケーブルの蛇・核の守り手・信号の子・稚魚）は暗がりでもにじむ
     const float pl=.5f+.5f*std::sin(tm*5.f+o.vy);
     if(gt==11)glow(g,gx,gy,12+int(pl*3),rgb565(255,224,90),.07f+.05f*pl);else if(gt==12)glow(g,gx,gy,26+int(pl*4),rgb565(230,90,170),.11f+.05f*pl);else if(gt==13)glow(g,gx,gy,34+int(pl*4),rgb565(110,225,235),.10f+.05f*pl);else glow(g,gx,gy,12,rgb565(110,235,225),.10f);break;}
    case dive3::ObjKind::Turret:{   // 防衛の砲台の見張りの光（暗がりでも見える）。長さ w マス・先ほど広がる。中心の筋の上へ光の玉を並べ、縁を細い線で引く
     const float tx=x0+o.c*TILE,ty=o.r*TILE,aim=dive3::turretAim(o,G.time),len=o.w*TILE,ca=std::cos(aim),sa=std::sin(aim);const bool hot=G.turT>0;const uint16_t cc=hot?C.r:rgb565(255,110,90);
     for(float L=22.f;L<len;L+=26.f){const float hw=L*std::tan(dive3::turretHalf(L));const int gx=int(tx+ca*L)-cx,gy=int(ty+sa*L)-cy;if(gx<-60||gx>g.w+60||gy<-60||gy>g.h+60)continue;glow(g,gx,gy,int(hw*.9f)+8,cc,.16f+(hot?.08f:0.f));}
     for(int e=-1;e<=1;e+=2)for(float L=14.f;L<len;L+=7.f){const float a=aim+e*dive3::turretHalf(L);const int gx=int(tx+std::cos(a)*L)-cx,gy=int(ty+std::sin(a)*L)-cy;if(gx<0||gx>=g.w||gy<0||gy>=g.h)continue;rect(g,gx,gy,2,2,cc,A16(.85f));}
     glow(g,int(tx)-cx,int(ty)-cy,10+int(std::lround(std::sin(tm*5)*2)),cc,hot?.3f:.2f);}break;
    default:break;}
  }});
}
// ③札: 取った知らせ（上の中央）・記録の端末（下の中央の枠に 3 行）・入れない札（入口で足りない物）。部屋の名前は入った直後に 1 度
inline void drawDunHud(Surface&g,const DunArt&A,const Game&G){
 if(!A.set||!G.sea12)return;const Col&C=col();const int mx=g.w/2;
 if(G.needT>0&&G.needMask&31&&!G.inDun()){   // 入れない札: 題「入れない」と、足りない物を 1 行ずつ（足りている物は出さない）。bit 1 ライト・2 推進・4 盾・8 姿勢制御・16 嵐の日
  Ref tr=findIn(A.set,"dn_need_t");Frame tf;
  if(frameOf(tr,0,tf)){int n=0,w=int(tf.w);Frame lf;char nm[12];
   for(int b=0;b<5;b++)if(G.needMask&(1<<b)){snprintf(nm,sizeof nm,"dn_need%d",b);if(frameOf(findIn(A.set,nm),0,lf)){n++;w=std::max(w,int(lf.w));}}
   if(n){const int pw=w+24,ph=30+n*17,x=mx-pw/2,y=30+(g.h>300?30:0);panel(g,x,y,pw,ph,C.r,.92f);dundraw::plate(g,A.set,"dn_need_t",mx,y+4);rect(g,x+8,y+24,pw-16,1,C.r);
    int row=0;for(int b=0;b<5;b++)if(G.needMask&(1<<b)){snprintf(nm,sizeof nm,"dn_need%d",b);if(frameOf(findIn(A.set,nm),0,lf)){dundraw::plate(g,A.set,nm,mx,y+29+row*17);row++;}}}}
 }
 if(G.inDun()){
  if(G.bannerT>0&&G.banner>=0&&G.banner<16){char n[16];if(G.dun<=0)snprintf(n,sizeof n,"dn_b%d",G.banner);else snprintf(n,sizeof n,"dn_b%d_%d",G.dun,G.banner);Ref r=findIn(A.set,n);Frame f;
   if(frameOf(r,0,f)){const int w=f.w+16,x=mx-w/2,y=30+(g.h>300?30:0);panel(g,x,y,w,24,C.g,.9f);dundraw::plate(g,A.set,n,mx,y+4);}}
  if(G.noteT>0&&G.noteId>=0&&G.noteId<24){char n[16];const int h=g.h>300?84:78,w=g.h>300?210:200,y=g.h-h-(g.h>300?64:30),x=mx-w/2;panel(g,x,y,w,h,C.c,.92f);
   snprintf(n,sizeof n,"dn_n%dt",G.noteId);dundraw::plate(g,A.set,n,mx,y+4);rect(g,x+8,y+23,w-16,1,C.c);
   for(int i=0;i<3;i++){snprintf(n,sizeof n,"dn_n%d%c",G.noteId,'a'+i);dundraw::plate(g,A.set,n,mx,y+28+i*17);}}
 }
}
}
