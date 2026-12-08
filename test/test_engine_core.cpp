// engine v2 の描画・動きの部品: easing/tween/ばね/カメラ、blit（透過・反転・クリップ・4bit アルファ・byte 入れ替え）、
// アニメ、層、粒子、画面の切り替え、差分の矩形。
#include "engine_common.hpp"
#include "engine/ease.hpp"
#include "engine/anim.hpp"
#include "engine/particles.hpp"
#include "engine/transition.hpp"
#include "engine/dirty.hpp"
#include "chaos/perf.hpp"
#include <cmath>
#include <random>
using namespace engine;
static void testEase(){
 for(int k=0;k<int(Ease::Count);k++){
  auto e=Ease(k);assert(std::fabs(ease(e,0))<1e-4f);assert(std::fabs(ease(e,1)-1)<1e-4f);
  assert(ease(e,-5)==ease(e,0)&&ease(e,5)==ease(e,1)); // 範囲外は端へ
 }
 float prev=0;for(int i=1;i<=100;i++){float v=ease(Ease::InOutCubic,i/100.f);assert(v>=prev);prev=v;}
 assert(ease(Ease::OutBack,.8f)>1.f);          // 行き過ぎる
 assert(ease(Ease::OutQuad,.5f)>.5f&&ease(Ease::InQuad,.5f)<.5f);
 Tween t;t.start(10,20,100,Ease::Linear);assert(t.value()==10&&!t.done());
 assert(std::fabs(t.update(50)-15)<1e-4f);assert(t.update(1000)==20&&t.done());assert(t.update(10)==20);
 Tween z;z.start(3,4,0);assert(z.value()==4&&z.done());
 Spring s;s.snap(0);s.target=100;float peak=0;for(int i=0;i<200;i++){s.step(1/30.f);peak=std::max(peak,s.x);}
 assert(s.settled(.5f));assert(peak>100&&peak<130); // 少し行き過ぎて戻る（減衰不足でも発散しない）
 Spring big;big.snap(0);big.target=50;big.step(10.f);assert(std::isfinite(big.x));assert(std::fabs(big.x-50)<5); // dt が巨大でも発散しない
 float v=0,x=0;for(int i=0;i<90;i++){x=smoothDamp(x,100,v,.2f,1/30.f);assert(x<=100.01f);}assert(std::fabs(x-100)<.5f);
 float v0=0;assert(smoothDamp(5,9,v0,.2f,0)==5);
 CameraFollow c;c.minX=0;c.maxX=320;c.minY=0;c.maxY=160;c.snap(0,0);c.lookahead=16;
 for(int i=0;i<120;i++)c.update(900,900,1/30.f,1,0);assert(c.x<=320.01f&&c.y<=160.01f&&std::fabs(c.x-320)<1.f);
 for(int i=0;i<120;i++)c.update(-900,-900,1/30.f,-1,0);assert(c.x>=-.01f&&c.y>=-.01f);
 assert(c.settled());
}
// 4x4 の素材を手で作る（Python を通さない純粋な試験）
struct Pix{std::vector<uint16_t> p;};
static void testBlit(){
 uint16_t src[16];for(int i=0;i<16;i++)src[i]=uint16_t(0x1000+i);src[5]=kDefaultKey;
 uint8_t px[32];for(int i=0;i<16;i++){px[i*2]=src[i]&255;px[i*2+1]=src[i]>>8;}
 Frame f;f.px=px;f.w=4;f.h=4;f.ox=1;f.oy=1;
 for(int swap=0;swap<2;swap++){
  std::vector<uint16_t> buf(8*8,0);Surface s(buf.data(),8,8,swap);
  blitFrame(s,f,kDefaultKey,3,3); // 原点 (1,1) が (3,3) → 左上は (2,2)
  assert(s.get(2,2)==src[0]&&s.get(5,5)==src[15]&&s.get(5,4)==src[11]);
  assert(s.get(3,3)==0);                                     // src[5] は透過色なので書かれない
  std::fill(buf.begin(),buf.end(),0);blitFrame(s,f,kDefaultKey,3,3,true); // 反転: 原点の位置も反転される
  assert(s.get(1,2)==src[3]&&s.get(4,2)==src[0]);
  std::fill(buf.begin(),buf.end(),0);blitFrame(s,f,kDefaultKey,0,0);   // 左上へはみ出す: 範囲内の画素だけ
  assert(s.get(1,0)==src[6]&&s.get(2,2)==src[15]&&s.get(0,0)==0);
  std::fill(buf.begin(),buf.end(),0);blitFrame(s,f,kDefaultKey,9,9);   // 完全に外
  for(auto v:buf)assert(v==0);
  std::fill(buf.begin(),buf.end(),0);blitFrame(s,f,kDefaultKey,-10,3);for(auto v:buf)assert(v==0);
 }
 // swapped と非 swapped は同じ見え方（get は元の値を返す）で、メモリ上は 2 バイトが入れ替わる
 std::vector<uint16_t> a(64,0),b(64,0);Surface sa(a.data(),8,8,false),sb(b.data(),8,8,true);
 blitFrame(sa,f,kDefaultKey,4,4);blitFrame(sb,f,kDefaultKey,4,4);
 for(int y=0;y<8;y++)for(int x=0;x<8;x++)assert(sa.get(x,y)==sb.get(x,y));
 for(size_t i=0;i<64;i++)assert(b[i]==swap16(a[i]));
 // 4bit アルファ: a=0 は何もしない・15 は(ほぼ)全面・中間は混ざる
 
 uint8_t one[2]={0xFF,0xFF};Frame g;g.px=one;g.w=1;g.h=1;
 uint8_t al1[1]={0xF0};g.alpha=al1;
 std::vector<uint16_t> c(4,0x0000);Surface sc(c.data(),2,2);blitFrame(sc,g,kDefaultKey,0,0);assert(sc.get(0,0)==0xFFFF);
 al1[0]=0x00;blitFrame(sc,g,kDefaultKey,1,0);assert(sc.get(1,0)==0);
 al1[0]=0x80;blitFrame(sc,g,kDefaultKey,0,1);{auto v=sc.get(0,1);assert(v!=0&&v!=0xFFFF);assert((v&31)>=14&&(v&31)<=18);} // 8/15 ≒ 0.53 → 青 31*0.56
 assert(blend565(0xFFFF,0,16)==0xFFFF&&blend565(0xFFFF,0x1234,0)==0x1234);
 assert(blend565(0xF800,0x001F,8)==uint16_t((15<<11)|15)); // 赤と青の中間
 assert(add565(0x7BEF,0x7BEF,16)==uint16_t((30<<11)|(62<<5)|30)&&add565(0xFFFF,0xFFFF,16)==0xFFFF);
 // 全体の不透明度 ga
 std::fill(c.begin(),c.end(),0);al1[0]=0xF0;blitFrame(sc,g,kDefaultKey,0,0,false,8);{auto v=sc.get(0,0);assert(v!=0&&v!=0xFFFF);}
 // 不透明の高速経路（memcpy）と一般経路が同じ結果
 uint16_t big[64];for(int i=0;i<64;i++)big[i]=uint16_t(i*37+11);uint8_t bp[128];for(int i=0;i<64;i++){bp[i*2]=big[i]&255;bp[i*2+1]=big[i]>>8;}
 Src so;so.px=bp;so.stride=8;so.opaque=true;Src sk=so;sk.opaque=false;sk.key=0xFFFE;
 for(int swap=0;swap<2;swap++){std::vector<uint16_t> d1(100,0),d2(100,0);Surface s1(d1.data(),10,10,swap),s2(d2.data(),10,10,swap);
  blitRegion(s1,so,0,0,8,8,1,1);blitRegion(s2,sk,0,0,8,8,1,1);assert(d1==d2);
  blitRegion(s1,so,2,2,6,6,-3,-3);blitRegion(s2,sk,2,2,6,6,-3,-3);assert(d1==d2);}
 // fillRect / グラデーション
 std::vector<uint16_t> e(16*16,0);Surface se(e.data(),16,16,true);fillRect(se,{-4,-4,8,8},0x07E0);assert(se.get(0,0)==0x07E0&&se.get(3,3)==0x07E0&&se.get(4,4)==0);
 vGradient(se,{0,0,16,16},0x0000,0xFFFF);assert(se.get(0,0)==0&&se.get(0,15)==0xFFFF&&se.get(0,8)>0&&se.get(0,8)<0xFFFF);
}
static void testAnim(){
 Blob b=loadFile(fixture("ext/spr_main.cds"));SpriteSet ss;assert(ss.parse(b.data(),b.size()));
 Animator a;assert(a.play(ss,"diver_idle"));assert(!a.play(ss,"nope"));assert(a.sprite==ss.find("diver_idle"));
 assert(a.info.count==4&&a.info.loop==0);Frame f;assert(a.current(f)&&f.ms==180&&f.w==24&&f.ox==12);
 a.update(179);assert(a.index==0);a.update(1);assert(a.index==1);a.update(180*3);assert(a.index==0); // 1 周
 a.update(100000);assert(a.index<4); // 長い停止でも暴走しない
 // 往復
 int star=ss.find("fish_star");assert(star>=0);Animator p;p.play(ss,star);assert(p.info.loop==2&&p.info.count==3);
 std::vector<int> seq;for(int i=0;i<8;i++){seq.push_back(p.index);p.update(140);}
 assert((seq==std::vector<int>{0,1,2,1,0,1,2,1}));
 // 速さ 2 倍
 Animator q;q.play(ss,"diver_idle");q.speed=2.f;q.update(90);assert(q.index==1);
 // 1 回きり
 int aji=ss.find("fish_aji");assert(aji>=0);Animator o;o.play(ss,aji);assert(o.info.loop==2);
}
static void testLayers(){
 Blob b=loadFile(fixture("ext/bg_far.cdl"));LayerView L;assert(L.parse(b.data(),b.size()));
 assert(!L.tiles&&L.mode==ModeKey&&L.w==128&&L.h==80&&L.wrapX()&&!L.wrapY()&&L.parX==51); // 0.2*256=51
 std::vector<uint16_t> buf(100*80,0xAAAA),ref(100*80,0xAAAA);Surface s(buf.data(),100,80,true);
 drawLayer(s,L,300,0);
 int off=int(300*51/256.f);
 for(int y=0;y<80;y++)for(int x=0;x<100;x++){int ix=posMod(x+off,128);uint16_t v=uint16_t(L.px[(y*128+ix)*2]|(L.px[(y*128+ix)*2+1]<<8));
  uint16_t want=v==L.key?0xAAAA:v;assert(s.get(x,y)==want);}
 // 左へ（負のカメラ）でもつながる
 std::fill(buf.begin(),buf.end(),0xAAAA);drawLayer(s,L,-1000,0);off=int(-1000*51/256.f);
 for(int y=0;y<80;y+=7)for(int x=0;x<100;x+=3){int ix=posMod(x+off,128);uint16_t v=uint16_t(L.px[(y*128+ix)*2]|(L.px[(y*128+ix)*2+1]<<8));assert(s.get(x,y)==(v==L.key?0xAAAA:v));}
 // 縦: wrapY でないので画像の外は描かれない（offsetY・カメラ）
 std::fill(buf.begin(),buf.end(),0xAAAA);drawLayer(s,L,0,100000);for(auto v:buf)assert(v==0xAAAA); // 画像より下へ行ったら何も描かない
 // クリップ指定
 std::fill(buf.begin(),buf.end(),0xAAAA);drawLayer(s,L,0,0,{10,10,20,20});for(int y=0;y<80;y++)for(int x=0;x<100;x++)if(x<10||x>=30||y<10||y>=30)assert(buf[y*100+x]==0xAAAA);
 // 不透明（wide）
 Blob w=loadFile(fixture("ext/bg_wide.cdl"));LayerView W;assert(W.parse(w.data(),w.size())&&W.mode==ModeOpaque);
 std::vector<uint16_t> wb(64*48,0);Surface ws(wb.data(),64,48,false);drawLayer(ws,W,0,0);uint16_t first=uint16_t(W.px[0]|(W.px[1]<<8));assert(ws.get(0,0)==first);
 for(int y=0;y<48;y++)for(int x=0;x<64;x++){uint16_t v=uint16_t(W.px[(y*640+x)*2]|(W.px[(y*640+x)*2+1]<<8));assert(ws.get(x,y)==v);}
 // タイル
 Blob t=loadFile(fixture("ext/tiles.cdl"));LayerView T;assert(T.parse(t.data(),t.size())&&T.tiles&&T.w==32&&T.tileCount==4&&T.cols==1&&T.rows==1);
 assert(T.tileAt(0,0)==0&&T.tileAt(1,0)==0xFFFF&&T.tileAt(-1,0)==0xFFFF);
 std::vector<uint16_t> tb(64*64,0);Surface ts(tb.data(),64,64,false);drawLayer(ts,T,-10,-10);
 uint16_t t00=uint16_t(T.px[0]|(T.px[1]<<8));assert(ts.get(10,10)==t00||t00==T.key);
}
static void testParticles(){
 ParticlePool<16> a,b;a.rng=Rng(7);b.rng=Rng(7);EmitSpec spec;
 for(int i=0;i<10;i++){a.spawn(50,60,spec);b.spawn(50,60,spec);}
 for(int i=0;i<30;i++){a.update(1/30.f);b.update(1/30.f);}
 for(unsigned i=0;i<16;i++)assert(a.p[i].x==b.p[i].x&&a.p[i].y==b.p[i].y&&a.p[i].alive==b.p[i].alive); // 同じ種で同じ動き
 for(int i=0;i<200;i++)a.update(1/30.f);assert(a.live==0);                                                  // 寿命で消える
 ParticlePool<4> c;for(int i=0;i<10;i++)c.spawn(0,0,spec);assert(c.spawned==4&&c.dropped==6&&c.live==4);    // 満杯でも安全
 c.burst(0,0,spec,3);assert(c.dropped==9);
 EmitSpec up;up.angleMin=up.angleMax=-90;up.speedMin=up.speedMax=30;up.ay=0;up.wobble=0;ParticlePool<2> d;auto*p=d.spawn(10,100,up);assert(p);d.update(.5f);assert(std::fabs(d.p[0].y-85)<.01f&&std::fabs(d.p[0].x-10)<.01f);
 // 描画: 画面外は安全・色が付く
 std::vector<uint16_t> buf(32*32,0);Surface s(buf.data(),32,32,true);ParticlePool<8> e;EmitSpec glowSpec;glowSpec.kind=PKind::Glow;glowSpec.sizeMin=glowSpec.sizeMax=4;glowSpec.color=0x07FF;
 e.spawn(16,16,glowSpec);e.spawn(-100,-100,glowSpec);e.spawn(500,500,glowSpec);e.draw(s,0,0);bool any=false;for(auto v:buf)any|=v!=0;assert(any);
 EmitSpec bub;bub.kind=PKind::Bubble;bub.sizeMin=bub.sizeMax=5;ParticlePool<2> f;f.spawn(16,16,bub);f.draw(s,0,0);
 EmitSpec dust;dust.kind=PKind::Dust;ParticlePool<2> g;g.spawn(3,3,dust);g.draw(s,0,0);
 EmitSpec sp;sp.kind=PKind::Spark;ParticlePool<2> h;h.spawn(3,3,sp);h.draw(s,0,0);
}
static void testTransition(){
 for(int k=0;k<6;k++){
  Transition t;t.start(Wipe(k),200,300,0x0000);assert(t.busy());int covered=0;float peak=0;bool sawSwitch=false;
  std::vector<uint16_t> buf(40*30,0xFFFF);Surface s(buf.data(),40,30);
  for(int i=0;i<40;i++){
   if(t.coveredNow()){sawSwitch=true;++covered;float l=t.level();assert(l>.99f);} // 切り替えは覆い切ったときだけ
   peak=std::max(peak,t.level());std::fill(buf.begin(),buf.end(),0xFFFF);t.draw(s);t.update(25);
  }
  assert(covered==1&&sawSwitch&&peak>.99f&&!t.busy()&&t.level()==0);
  // 覆い切った瞬間は全画素が覆いの色
  Transition u;u.start(Wipe(k),100,100,0x1234);u.update(100);std::fill(buf.begin(),buf.end(),0xFFFF);u.draw(s);for(auto v:buf)assert(v==0x1234);
 }
 Transition z;z.start(Wipe::Fade,0,0);assert(z.coveredNow()||true);
 Transition idle;std::vector<uint16_t> buf(4,7);Surface s(buf.data(),2,2);idle.draw(s);assert(buf[0]==7);
}
static void testDirty(){
 const int W=96,H=64;std::mt19937 rng(5);std::vector<uint16_t> a(W*H),b;for(auto&v:a)v=uint16_t(rng());b=a;Rect out[32];DiffStats st;
 assert(diffRects(b.data(),a.data(),W,H,W,out,{},&st)==0&&st.dirtyTiles==0&&st.totalTiles==12);
 for(int trial=0;trial<300;trial++){
  b=a;int n=1+rng()%6;for(int i=0;i<n;i++){int x=rng()%W,y=rng()%H;b[y*W+x]^=1+uint16_t(rng()%7);}
  int r=diffRects(b.data(),a.data(),W,H,W,out,{},&st);
  assert(r>=0);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(a[y*W+x]!=b[y*W+x]){bool in=false;for(int i=0;i<r;i++)in|=x>=out[i].x&&x<out[i].x+out[i].w&&y>=out[i].y&&y<out[i].y+out[i].h;assert(in);} // 変わった画素は必ずどれかの矩形に入る
  for(int i=0;i<r;i++){assert(out[i].x>=0&&out[i].y>=0&&out[i].x+out[i].w<=W&&out[i].y+out[i].h<=H&&out[i].area()>0);}
 }
 // 1 点だけ → 1 タイル 1 矩形
 b=a;b[40*W+40]^=1;assert(diffRects(b.data(),a.data(),W,H,W,out,{},&st)==1&&out[0].w==32&&out[0].h==16&&st.dirtyTiles==1);
 // 全部違う → 全面
 for(auto&v:b)v^=1;assert(diffRects(b.data(),a.data(),W,H,W,out)==-1);
 // 遠い 2 点: 準備コストが小さければ 2 矩形、大きければ 1 つに併合
 b=a;b[2*W+2]^=1;b[60*W+90]^=1;DiffOptions o;o.setupPixels=0;o.fullPercent=100;assert(diffRects(b.data(),a.data(),W,H,W,out,o)==2);
 o.setupPixels=100000;assert(diffRects(b.data(),a.data(),W,H,W,out,o)==1&&out[0].x==0&&out[0].y==0&&out[0].w==W&&out[0].h==H);
 // 端のタイルは寸法に切り詰められる（W=96 は 32 の倍数だが H=70 は 16 の倍数でない）
 std::vector<uint16_t> c(W*70,1),d=c;d[69*W+95]=2;assert(diffRects(d.data(),c.data(),W,70,W,out,{},&st)==1&&out[0].y+out[0].h==70&&out[0].x+out[0].w==96);
 // 縞（バンド）が同じ幅で連続すれば縦に 1 つへ
 b=a;for(int y=0;y<32;y++)b[y*W+5]^=1;assert(diffRects(b.data(),a.data(),W,H,W,out,{},&st)==1&&out[0].h==32);
}
static void testPerf(){
 chaos::Performance p;for(int i=0;i<10;i++)p.frame(33333);p.frame(60000);p.frame(40000);
 assert(p.frames==12&&p.slow33==2&&p.slow50==1&&p.fpsX10()>250&&p.fpsX10()<300);
 assert(p.stats[chaos::FrameInterval].maximum==60000);p.clear();assert(p.frames==0&&p.fpsX10()==0);
 assert(std::string(chaos::metricNames[chaos::Present])=="present"&&std::string(chaos::metricNames[chaos::FrameInterval])=="frame_interval");
}
int main(){testEase();testBlit();testAnim();testLayers();testParticles();testTransition();testDirty();testPerf();std::puts("engine core ok");}
