#include <chrono>
// 新しい潜水の場面を PPM に書き出す host の道具（firmware と同じ src/dive3_view.h を使う）。目で確かめるためのもので、試験ではない。
// 使い方: render_dive <pack の置き場> <出力.ppm> v3 <場面> [round]   round で StopWatch の丸い画面（466x466）。場面: swim aimB charge multi fly ika lowair star tako secret beacon current result surface
#pragma once
#include "../src/dive3_view.h"
#include "../src/dive3_round.h"
#include "engine_common.hpp"
#include <map>
#include <functional>
// 場面を作り終えたあと、PPM を書く代わりに呼ぶ道具（帯の試験が、同じ場面を全画面と帯で描き比べる）。V・G・丸い画面か
inline std::function<void(v3::View&,dive3::Game&,bool)> g_render_hook;
inline int render_v3(const std::string&dir,const char*out,const std::string&scene,bool round=false,int gfx=0){   // gfx: 画質 0=高・1=中（丸い画面は 233 を 2 倍）・2=軽（中から光の筋・水の色を省く）
 using namespace dive3;using namespace engine;static std::vector<Blob> blobs;static std::map<std::string,size_t> blobAt;   // 読んだ素材は 1 度だけ（場面ごとに読み直さない）
 v3::View V;static SpriteSet ui,dv,fh,pr,mn,fxs,dc;static LayerView ter,sea;
 auto spr=[&](SpriteSet&s,const char*n)->const SpriteSet*{std::string p=dir+"/"+n;if(!exists(p))return nullptr;if(!blobAt.count(p)){blobs.push_back(loadFile(p));blobAt[p]=blobs.size()-1;}const Blob&b=blobs[blobAt[p]];return s.parse(b.data(),b.size())?&s:nullptr;};
 auto lay=[&](LayerView&l,const char*n)->const LayerView*{std::string p=dir+"/"+n;if(!exists(p))return nullptr;if(!blobAt.count(p)){blobs.push_back(loadFile(p));blobAt[p]=blobs.size()-1;}const Blob&b=blobs[blobAt[p]];return l.parse(b.data(),b.size())?&l:nullptr;};
 V.art.ui=spr(ui,"spr_ui.cds");V.art.diver=spr(dv,"spr_diver.cds");V.art.fish=spr(fh,"spr_fish.cds");V.art.props=spr(pr,"spr_props.cds");V.art.main=spr(mn,"spr_main.cds");V.art.fx=spr(fxs,"spr_bub.cds");V.art.deco=spr(dc,"spr_deco.cds");
 V.art.terrain=lay(ter,"terrain.cdl");static LayerView dtl[dive3::DUN_BANDS];for(int k=0;k<dive3::DUN_BANDS;k++){char fn[24];snprintf(fn,sizeof fn,"terrain_d%d.cdl",k+1);V.art.dunT[k]=lay(dtl[k],fn);}V.art.sea=lay(sea,round?"bg_sea_r.cdl":"bg_sea.cdl");V.art.bind();{static dive3::Seabed none;dive3::useSeabed(none);}V.init();   /* 前の場面の Game（解放済み）の海底を world が指したままにしない */
 Seabed gen;const Seabed*sp=nullptr;if(scene.rfind("sea",0)==0){gen=generateZone(std::strtoull(scene.c_str()+3,nullptr,10),0);sp=&gen;}   // sea<海のシード>: 生成した海底（stop/sim などの場面の指定は swim と同じ）
 const float OY=float(SEA_OFF*TILE);   // 従来の 13 行の海（手描きの地図）の座標を、開けた水の分だけ下げる
 std::map<std::string,float> kv;{std::string sc=scene;const bool isBio=sc.rfind("bio,",0)==0||sc.rfind("dun,",0)==0||sc.rfind("al,",0)==0;if(sc.rfind("dv,",0)==0||sc.rfind("zn,",0)==0||isBio){size_t i=(sc.rfind("al,",0)==0)?3:isBio?4:3;while(i<sc.size()){size_t j=sc.find(',',i);if(j==std::string::npos)j=sc.size();std::string t=sc.substr(i,j-i);size_t e=t.find('=');if(e!=std::string::npos)kv[t.substr(0,e)]=std::strtof(t.c_str()+e+1,nullptr);i=j+1;}}}   // dv,seed=5,row=10,light=3,auto=2,line=1,...: 生成した海の好きな深さ・装備・帰還ラインの場面
 bool dvScene=scene.rfind("dv,",0)==0;if(dvScene){gen=generateZone(uint64_t(kv.count("seed")?kv["seed"]:5),0);sp=&gen;}
 Effects fxd;{RigLevels rg{};rg[R_LIGHT]=uint8_t(kv.count("light")?kv["light"]:0);rg[R_AUTO]=uint8_t(kv.count("auto")?kv["auto"]:0);rg[R_TANK]=uint8_t(kv.count("tank")?kv["tank"]:0);fxd=effects(rg);if(kv.count("prot")){const float v=kv["prot"];fxd.prot={v,v,v,v,v,v,v};}}   // prot=0..1: スーツの備え全部（見本用）
 if(scene.rfind("al,",0)==0){   // al,ty=0..5,n=艇の数,amt=1 回の数,blast=1,mine=2,mines=2,link=2,big=1,clump=12345,herd=50,z=,x=,y=: 仲間の艇・爆発・爆雷の見本。魚と爆雷は潜水士のまわりへ集める
  fxd.ally.count=int(kv.count("n")?kv["n"]:2);for(int q=0;q<AllyMax;q++)fxd.ally.type[size_t(q)]=uint8_t(kv.count("ty")?int(kv["ty"])+(kv.count("mix")?q:0):q)%AllyTypes;fxd.ally.amount=int(kv.count("amt")?kv["amt"]:1);fxd.ally.lightR=kv.count("lamp")?44:0;fxd.ally.lightTier=kv.count("lamp")?3:0;
  fxd.blast.blast=uint8_t(kv.count("blast")?kv["blast"]:0);fxd.blast.range=uint8_t(kv.count("brange")?kv["brange"]:0);fxd.blast.mine=uint8_t(kv.count("mine")?kv["mine"]:0);fxd.blast.mines=uint8_t(kv.count("mines")?kv["mines"]:0);fxd.blast.link=uint8_t(kv.count("link")?kv["link"]:0);fxd.blast.big=uint8_t(kv.count("big")?kv["big"]:0);fxd.herd=uint32_t(kv.count("herd")?kv["herd"]:1);fxd.cap=16;}
 const bool bioScene=scene.rfind("bio,",0)==0;const bool dunScene=scene.rfind("dun,",0)==0;const bool alScene=scene.rfind("al,",0)==0;const bool znScene=scene.rfind("zn,",0)==0||bioScene||dunScene||alScene;SeaSpec ssp;ssp.seed=uint64_t(kv.count("sea")?kv["sea"]:5)*0x9E3779B97F4A7C15ULL;if(dunScene)ssp.seed=dunFindSea(ssp.seed,int(kv.count("dun")?kv["dun"]:0));   // dun=0..2: そのダンジョンが最初の入口になる海へ（sea=からの探索）
 if(bioScene){   // bio,b=N,row=..,col=..: バイオーム N（0..19）が出る海を探して、その区へ置く（見本用）
  const int bb=int(kv["b"]);bool found=false;for(uint64_t k=1;k<4000&&!found;k++){const uint64_t sd=k*0x9E3779B97F4A7C15ULL;for(int z=bb/5*3;z<bb/5*3+3;z++)if(zoneBiome(sd,z)==bb){ssp.seed=sd;kv["z"]=float(z);found=true;break;}}
  if(!kv.count("lit"))ssp.lit=0;ssp.home=0;}
ssp.home=int(kv.count("home")?kv["home"]:0);if(kv.count("costume"))ssp.costume=uint8_t(kv["costume"]);   // costume=N: 着ている衣装（0〜7）ssp.lit=uint16_t(kv.count("lit")?kv["lit"]:0);   // zn,sea=5,home=0,lit=0,z=2,x=..: 12 区の海（x は区の左端からの px）
 std::unique_ptr<Game> gp(new Game(7,T.cap,znScene?nullptr:sp,1,1,1,nullptr,Wx::Clear,&fxd,znScene?&ssp:nullptr));Game&G=*gp;const int gop=gfx<=2?(gfx==0?0:gfx==1?0x20:0x27):(gfx&0x3F);const bool gsub=getenv("GFX_SUB")!=nullptr;const bool ghalf=round&&((gop&0x20)||(gfx==0&&!gsub));const bool gc3=ghalf&&!gsub;v3::c3Smooth=gc3&&gfx==0;if(round)G.setView(gc3?VIEW_ROUND_C3:VIEW_ROUND);V.lite=uint8_t(gop&0x1F);G.start();const float DT=1.f/60;const int ox=(G.vs.w-320)/2,oy=(G.vs.h-240)/2;   // 画面の大きさが違うとき、画面の座標で渡す物はずらす。gfx 3 以上はカスタムの項目（0x20 半分・下 5 ビットは省く見た目）
 auto sim=[&](float sec){for(float t=0;t<sec;t+=DT){G.update(DT);G.events.clear();}};
 auto toS=[&](float x,float y){return Pt{x-G.cam.x,y-G.cam.y};};
 auto stop=[&](){G.d.path.clear();G.d.hasTgt=false;};
 auto aji=[&](int n){int k=0;for(auto&f:G.fish)if(f.kind==Aji&&k++==n)return &f;return (Fish*)nullptr;};
 const std::string&N=scene;
 if(N=="swim"||(sp&&!dvScene)){sim(1.5f);G.goTo(330,120);sim(.8f);}
 else if(N=="aimB"){sim(2.2f);G.goTo(420,150);G.down(200+ox,150+oy);G.move(230+ox,140+oy);sim(.6f);G.move(236+ox,138+oy);}
 else if(N=="charge"||N=="multi"||N=="fly"){sim(2.4f);Fish*f=aji(0);Pt s=toS(f->x,f->y);G.down(s.x,s.y);sim(.62f);if(N!="charge"){G.up(0,0);sim(N=="multi"?.42f:.78f);}}
 else if(N=="ika"){stop();G.d.x=9*48;G.d.y=3.5f*48+OY;sim(.2f);G.goTo(11.2f*48,4.4f*48+OY);sim(1.75f);}
 else if(N.rfind("ink",0)==0){stop();G.d.x=9*48;G.d.y=3.5f*48+OY;sim(.2f);G.goTo(11.2f*48,4.4f*48+OY);sim(1.75f+std::atof(N.c_str()+3)*.1f);}   // ink0..ink9: イカが気づいて噴射する前後を 0.1 秒刻みで
 else if(N.rfind("jet",0)==0){stop();G.d.x=9*48;G.d.y=3.5f*48+OY;sim(.2f);G.goTo(11.2f*48,4.4f*48+OY);   // jet0..jet9: イカが噴射した瞬間から 0.1 秒刻み
  for(int i=0;i<900;i++){sim(DT);bool j=false;for(auto&f:G.fish)if(f.kind==Ika&&f.state==FS::Jet)j=true;if(j)break;}sim(std::atof(N.c_str()+3)*.1f);}
 else if(N=="dash"){stop();G.d.x=14.5f*48;G.d.y=3.5f*48+OY;sim(.2f);G.dash(1,.2f);sim(.12f);}
 else if(N=="lowair"){stop();G.d.x=30*48;G.d.y=9.5f*48+OY;G.cargo.push_back({Ika,90,false,false});G.cargo.push_back({Aji,30,false,false});G.cargo.push_back({Tako,120,false,false});G.score=240;sim(.6f);G.air=G.need+5;G.goTo(32*48,9.6f*48+OY);sim(.5f);}
 else if(N=="star"){stop();G.d.x=31.4f*48;G.d.y=9.6f*48+OY;G.air=60;G.cargo.push_back({Ika,90,false,false});G.cargo.push_back({Aji,30,false,false});G.score=120;sim(.6f);Fish*f=nullptr;for(auto&x:G.fish)if(x.kind==Star)f=&x;Pt s=toS(f->x,f->y);G.down(s.x,s.y);sim(1.02f);G.up(0,0);sim(.42f);G.flash=0;}
 else if(N=="tako"){stop();G.d.x=6.9f*48;G.d.y=8.0f*48+OY;sim(2.6f);}
 else if(N=="secret"){stop();G.d.x=4.4f*48;G.d.y=5.5f*48+OY;G.goTo(1.6f*48,5.6f*48+OY);sim(2.0f);}
 else if(N=="beacon"){stop();G.d.x=17.5f*48;G.d.y=3.6f*48+OY;G.air=48;G.goTo(19.3f*48,4.2f*48+OY);sim(1.3f);}
 else if(N=="current"){stop();G.d.x=26.4f*48;G.d.y=6.5f*48+OY;G.cargo.push_back({Star,400,false,false});G.cargo.push_back({Ika,90,false,false});G.score=490;G.toggleReturn();sim(1.6f);}
 else if(N=="result"){for(int v:{30,35,35})G.cargo.push_back({Aji,v,false,false});G.cargo.push_back({Ika,115,false,false});G.cargo.push_back({Star,600,false,false});G.score=815+90;G.shardCount=9;G.bestChain=4;G.time=96;G.state=State::Result;G.endT=9;}
 else if(N=="surface"){stop();G.d.x=exitP().x;G.d.y=60;G.returning=true;sim(1.0f);}

 else if(dvScene){   // 生成した海の、row の深さ（行）の開けた所へ潜水士を置く。line=1: 帰還ラインの手前・line=2: ラインを切った（矢印）・cargo=かごの数・air=空気
  stop();{int tr=int(kv.count("row")?kv["row"]:10),bc=-1,br=-1,bd=1<<30;const int tc=int(kv.count("col")?kv["col"]:20);
   for(int r=1;r<ROWS-1;r++)for(int c=2;c<COLS-2;c++)if(!gen.solid(c,r)&&!gen.solid(c,r-1)&&!gen.solid(c,r+1)){int dd=std::abs(r-tr)*4+std::abs(c-tc);if(dd<bd){bd=dd;bc=c;br=r;}}
   G.d.x=bc*48.f+24;G.d.y=br*48.f+24;}
  for(int i=0;i<int(kv.count("cargo")?kv["cargo"]:0);i++){G.cargo.push_back({i%3==2?Ika:Aji,i%3==2?90:30,false,false});G.score+=i%3==2?90:30;}
  sim(.3f);G.goTo(G.d.x+60,G.d.y);sim(.4f);
  if(kv.count("air"))G.air=kv["air"]*G.fx.airMax/100.f;
  if(kv.count("line")){sim(.02f);float pad=G.fx.airMax*T.homePad;G.air=kv["line"]==1?G.need+pad*.5f:G.need-6;sim(.1f);}
  if(kv.count("zero")){sim(.02f);G.air=.01f;sim(kv["zero"]);}
  if(kv.count("result")){for(int i=0;i<1200&&G.state!=State::Result;i++)sim(DT);sim(3.f);}
 }
 else if(dunScene){   // dun,sea=5,room=N(-1=入口の外),x=px,y=px,key=1,power=1,note=N,chest=1,exit=1,dark=0,guard=1: ダンジョンの場面（入口から入って、部屋の始点か x・y へ置く）
  if(!kv.count("noreq")){G.fx.lightR=std::max(G.fx.lightR,130.f);G.fx.swimMul=std::max(G.fx.swimMul,1.2f);G.fx.shield=G.fx.posture=true;G.wx=Wx::Storm;}   // 入る条件（D4 ライト 2 段・D7 推進・D8 盾と姿勢制御と嵐）を満たす。noreq=1 で満たさない
  stop();{DunPlan pl[2];dunPlan(ssp.seed,pl);const int zz=(kv.count("dun")&&int(kv["dun"])==DUN_D8)?dunCoreZone(ssp.seed):pl[0].zone;   // D8 の入口は海ごとに 1 つ（dunCoreZone）
   G.d.x=float(zz)*WW+WW*.5f;G.d.y=400;sim(.3f);stop();Pt ep{0,0};for(auto&o:G.sb.items)if(o.kind==ObjKind::Entrance&&o.tag==int(kv.count("dun")?kv["dun"]:0)+1)ep={G.zoneX(G.sb)+o.c*TILE,(o.r+1.f)*TILE};
   const int room=int(kv.count("room")?kv["room"]:-1);
   if(room<0){G.d.x=ep.x-130+(kv.count("dx")?kv["dx"]:0);G.d.y=ep.y-40;sim(.2f);stop();
    if(kv.count("closed")){G.fx.shield=false;}   // closed=1: D8 の入口を閉じた見た目にする（盾が無い）
    if(kv.count("need")){G.fx.shield=G.fx.posture=false;G.fx.lightR=100;G.fx.swimMul=1.f;G.wx=Wx::Clear;G.d.x=ep.x;G.d.y=ep.y-44;sim(.15f);stop();}   // need=1: 入口へ触れて「入れない」札を出す
    if(kv.count("sec"))sim(kv["sec"]);}
   else{G.d.x=ep.x;G.d.y=ep.y-24;sim(.15f);stop();
    if(kv.count("key")){G.R().keyTaken=true;G.R().hasKey=kv["key"]==1;}if(kv.count("power")){G.R().power=true;G.R().doors|=2;}if(kv.count("open")){G.R().doors=3;G.R().keyTaken=true;}
    DunRun& rn=G.R();const int did=int(kv.count("dun")?kv["dun"]:0);const Seabed rb=buildDunRoom(did,room,ssp.seed,rn,0);
    G.d.x=float(room)*WW+(kv.count("x")?kv["x"]:rb.start.x);G.d.y=kv.count("y")?kv["y"]:rb.start.y;G.air=G.fx.airMax;sim(.3f);stop();G.d.vx=G.d.vy=0;
    if(kv.count("note")){for(auto&o:G.sb.items)if(o.kind==ObjKind::Note&&o.tag==int(kv["note"])){G.d.x=G.zoneX(G.sb)+o.c*TILE;G.d.y=o.r*TILE;}sim(.2f);}
    if(kv.count("chest")){for(auto&o:G.sb.items)if(o.kind==ObjKind::Chest){G.d.x=G.zoneX(G.sb)+o.c*TILE;G.d.y=o.r*TILE;}sim(.1f);}
    if(kv.count("sw")){for(auto&o:G.sb.items)if(o.kind==ObjKind::Switch){G.d.x=G.zoneX(G.sb)+o.c*TILE-(kv["sw"]>1?60:0);G.d.y=o.r*TILE;}sim(.1f);G.d.vx=G.d.vy=0;}
    if(kv.count("sec"))sim(kv["sec"]);
    if(kv.count("crys"))G.R().lit=uint8_t(kv["crys"]);   // crys=bit: 灯した結晶（bit=tag）
    if(kv.count("banner")){G.banner=int(kv["banner"]);G.bannerT=30.f;}
    if(kv.count("lens")){G.fx.lens=true;G.d.aimOn=true;G.d.aim.free=true;G.d.aim.dx=kv.count("aimx")?kv["aimx"]:1.f;G.d.aim.dy=kv.count("aimy")?kv["aimy"]:-.3f;G.d.aim.t=kv.count("aimt")?kv["aimt"]:.9f;}   // lens=1: 結晶の照準器で狙っているところ（aimx・aimy・aimt）
    if(kv.count("lit"))G.fx.lightR=kv["lit"];}}   // lit=N: ライトの半径を N px にして、暗い部屋の絵を見る（見本用）
 }
 else if(znScene){   // 区の連なりの場面。z=区（0..11）x=区の左端からの px・y=px。lamp=1: 灯標のすぐ手前まで泳いで灯す・sec=秒
  stop();G.d.x=float(kv.count("z")?kv["z"]:0)*WW+float(kv.count("x")?kv["x"]:300);G.d.y=kv.count("y")?kv["y"]:300;
  if(kv.count("row")){   // row=行・col=列: その区の、行と列に一番近い開けたマスへ置く（絵の見本用）
   const int zi=int(kv.count("z")?kv["z"]:0);Seabed zz=generateSeaZone(ssp.seed,zi);int tr=int(kv["row"]),tc=int(kv.count("col")?kv["col"]:20),bc=-1,br=-1,bd=1<<30;
   for(int r=1;r<ROWS-1;r++)for(int c=3;c<COLS-3;c++)if(!zz.solid(c,r)&&!zz.solid(c+1,r)){int dd=std::abs(r-tr)*4+std::abs(c-tc);if(dd<bd){bd=dd;bc=c;br=r;}}
   G.d.x=zi*WW+bc*48.f+40;G.d.y=br*48.f+24;}
  if(kv.count("atexit")){G.d.x=G.homeExit.x+kv["atexit"]-1;G.d.y=34;G.time=0;stop();}   // atexit=1: 出口の真下（潜水艇が下ろした区の見本）。時間は 0 から数える
  G.air=G.fx.airMax;if(!kv.count("atexit"))sim(.1f);
  if(kv.count("lamp")&&!G.lamps.empty()){const auto&L=G.lamps[0];G.d.x=L.x-kv["lamp"];G.d.y=L.y-40;stop();sim(.05f);G.goTo(L.x,L.y-34);}
  if(kv.count("swimx")){G.goTo(G.d.x+kv["swimx"],G.d.y);}
  sim(kv.count("sec")?kv["sec"]:.5f);
  if(alScene){   // 魚を潜水士のまわりへ集め、爆雷・群れの塊を置いて少し動かす
   stop();const float cx=G.d.x,cy=G.d.y;int k=0;const int nf=int(kv.count("fish")?kv["fish"]:14);
   for(auto&f:G.fish){if(f.kind!=Aji&&f.kind!=Ika)continue;if(k>=nf)break;const float a=float(k)*2.399f;f.x=cx+60+std::cos(a)*70.f*(.3f+.7f*float(k%4)/3.f);f.y=cy+std::sin(a)*36.f;f.state=FS::Swim;f.vx=f.vy=0;f.school=-1;++k;}
   for(int q=0;q<int(kv.count("nm")?kv["nm"]:0);q++)G.mines.push_back({cx+30+float(q)*70,cy-6+float(q%2)*14,0,0,0,-1.f,0,false});
   if(kv.count("clump")){G.clumps.push_back({cx+40,cy-30,0,9.f,uint64_t(kv["clump"]),Aji});G.countBump=.4f;}
   if(kv.count("fire")&&!G.mines.empty()){G.mines[0].fuse=.05f;}
   if(kv.count("shoot")){G.shootFree(80,0,3,false);}
   G.shownCount=double(kv.count("shown")?kv["shown"]:G.shownCount);
   sim(kv.count("run")?kv["run"]:1.2f);}
 }
 else if(N=="fly"){}
 // 見本の場面（絵の確かめ用。決まりは動かさず、魚の状態と位置だけを直に置いて 1 コマ描く）
 else if(N=="zoo1"||N=="zoo2"||N=="zoo3"||N=="tag"||N=="tagover"||N=="tagfull"||N=="tagfill"||N=="tag12"){
  stop();G.d.x=(N=="zoo3"?20.f:14.5f)*48;G.d.y=3.5f*48+OY;sim(.05f);stop();
  const float cw=G.vs.w>400?1.f:0.f;   // 丸い画面は左右に少し広く置く
  Fish proto[4];for(auto&f:G.fish)proto[f.kind]=f;
  for(auto&f:G.fish)f.state=FS::Gone;   // 元の魚は退け、見本だけを置く
  G.parts.clear();G.fish.clear();
  auto put=[&](dive3::Kind k,float dx,float dy,FS st,float anim,int face,float stt=0)->Fish&{
   Fish f=proto[k];f.state=st;f.anim=anim;f.face=face;f.st=stt;f.x=G.d.x+dx;f.y=G.d.y+dy;f.hx=f.x;f.hy=f.y;f.cx=f.x;f.cy=f.y;f.wrapped=st==FS::Wrap;f.warn=0;f.out=0;f.ghost=false;f.ghostIn=1;f.ph=1;
   G.fish.push_back(f);return G.fish.back();};
  if(N=="zoo1"){   // アジ（逃げる・包む・飛ぶ）・イカ（気づく・噴射・疲れる・包む）
   put(Aji,-110-cw*60,-70,FS::Scare,0,1);put(Aji,-65-cw*30,-70,FS::Scare,1,-1);
   put(Aji,-10,-70,FS::Wrap,0,1,.03f);put(Aji,50,-70,FS::Wrap,0,1,.12f);put(Aji,110+cw*30,-70,FS::Wrap,0,1,.22f).perfect=true;
   {Fish&a=put(Aji,0,30,FS::Fly,0,1,.12f);a.fx=a.x;a.fy=a.y;}
   put(Ika,-110-cw*50,0,FS::Windup,0,1);put(Ika,-55,60,FS::Jet,0,-1);put(Ika,15,80,FS::Jet,2,1);put(Ika,85,80,FS::Tired,0,1);put(Ika,135+cw*40,30,FS::Wrap,0,1,.1f);
  }
  if(N=="zoo2"){   // 星もの（普通・消えかけ 3 段・消えている・戻る瞬間・包む）・タコ（隠れる・出る 3 段・驚く・引っこむ・包む）
   put(Star,-135-cw*30,-70,FS::Swim,0,1);
   {Fish&f=put(Star,-70-cw*10,-70,FS::Swim,0,1);f.ghostIn=.8f;}{Fish&f=put(Star,0,-70,FS::Swim,0,1);f.ghostIn=.45f;}{Fish&f=put(Star,70,-70,FS::Swim,0,1);f.ghostIn=.12f;}
   {Fish&f=put(Star,135+cw*20,-70,FS::Swim,0,1);f.ghost=true;f.ghostIn=0;}
   {Fish&f=put(Star,-135-cw*30,-15,FS::Swim,0,1);f.ph=5.3f;}{put(Star,-60,-15,FS::Wrap,0,1,.1f);}
  }
  if(N=="zoo3"){   // タコ（床の上: 隠れる・出る 3 段・驚く・引っこむ・包む）と、床の無い所の 1 匹（従来の絵）
   struct TK{float dx;FS st;float out,warn;};TK tk[]={{-120,FS::Hidden,0,0},{-72,FS::Out,.2f,0},{-24,FS::Out,.5f,0},{24,FS::Out,1,0},{72,FS::Out,1,.2f},{120,FS::Hidden,.3f,0},{168,FS::Wrap,1,0}};
   for(auto&t:tk){Fish&f=put(Tako,t.dx,58,t.st,0,1,t.st==FS::Wrap?.1f:0);f.hy=4.72f*48+OY;f.y=f.hy-4-t.out*14;f.out=t.out;f.warn=t.warn;f.hx=f.x;}
   {Fish&f=put(Tako,-168,-60,FS::Out,0,1);f.out=1;f.hy=2.72f*48+OY;f.y=f.hy-18;}   // 真下が空き＝穴を描かない
  }
  if(N.rfind("tag",0)==0){
   G.cargo.push_back({Aji,30,false,false});G.cargo.push_back({Aji,30,false,false});G.cargo.push_back({Ika,90,false,false});G.score=150;
   if(N=="tag"){G.pending=1;}
   if(N=="tagfull"){G.cargo.push_back({Tako,120,false,false});G.cargo.push_back({Star,400,false,false});G.score=670;}
   if(N=="tagover"){G.cargo.push_back({Tako,120,false,false});G.cargo.push_back({Star,400,false,false});G.overT=.5f;G.basketBump=.2f;}
   if(N=="tagfill"){G.fillT=.2f;G.basketBump=.1f;}
   if(N=="tag12"){G.cap=12;G.pending=2;G.cargo.push_back({Star,400,false,false});G.fillT=.1f;}
  }
 }
 int W=SW,H=SH;std::vector<uint16_t> buf;
 if(g_render_hook){g_render_hook(V,G,round);return 0;}
 if(kv.count("ov")&&znScene){   // ov=1: 区の全体（1920x1344）を明るく描く見本（地形の形・色・飾りの確かめ用）。灯りを広げ、カメラを区の左上へ
  G.fx.lightR=6000;G.fx.lightPow=1;const int zi=int(kv.count("z")?kv["z"]:0);G.cam={float(zi)*WW-(kv.count("ovx")?kv["ovx"]:0.f),0};W=int(WW);H=int(WH);   // ovx=px: 区の境目を見るためカメラを左へずらす（隣の区も描く）
  buf.assign(size_t(W)*H,0);Surface o(buf.data(),W,H,false);G.time=3.f;v3::drawScene(o,V,G,false);
  FILE*of=fopen(out,"wb");fprintf(of,"P6\n%d %d\n255\n",W,H);for(int i=0;i<W*H;i++){uint16_t v=buf[size_t(i)];uint8_t p3[3]={uint8_t((v>>11)<<3|(v>>13)),uint8_t(((v>>5)&63)<<2|((v>>9)&3)),uint8_t((v&31)<<3|((v>>2)&7))};fwrite(p3,1,3,of);}
  fclose(of);printf("wrote %s overview zone=%d\n",out,zi);return 0;}
 std::vector<uint16_t> hb(size_t(v3::CW)*v3::CW,0);auto drawR=[&](Surface&o){if(!ghalf){v3::drawDiveRound(o,V,G);return;}Surface h=gc3?v3::c3Surface(hb.data(),false,false):v3::subSurface(hb.data(),false,false);v3::drawDiveRound(o,V,G,&h);};
 if(kv.count("reps")){const int w2=round?v3::RW:W,h2=round?v3::RH:H;buf.assign(size_t(w2)*h2,0);Surface s(buf.data(),w2,h2,false);auto t0=std::chrono::steady_clock::now();const int n=int(kv["reps"]);for(int i=0;i<n;i++){G.time+=.016f;if(round)drawR(s);else v3::drawDive(s,V,G);}double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();printf("draw %.3f ms/frame (%d frames)\n",ms/n,n);}   // reps=N: 描画の時間（host。見本の道具）
 if(round){W=v3::RW;H=v3::RH;buf.assign(size_t(W)*H,0);Surface o(buf.data(),W,H,false);drawR(o);}
 else{buf.assign(size_t(W)*H,0);Surface s(buf.data(),W,H,false);v3::drawDive(s,V,G);}
 if(round)for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=x+.5f-W/2.f,dy=y+.5f-H/2.f;if(dx*dx+dy*dy>(W/2.f)*(W/2.f))buf[size_t(y)*W+x]=0;}   // 丸い画面の外は無い画素
 FILE*o=fopen(out,"wb");fprintf(o,"P6\n%d %d\n255\n",W,H);
 for(int i=0;i<W*H;i++){uint16_t v=buf[i];uint8_t p3[3]={uint8_t((v>>11)<<3|(v>>13)),uint8_t(((v>>5)&63)<<2|((v>>9)&3)),uint8_t((v&31)<<3|((v>>2)&7))};fwrite(p3,1,3,o);}
 fclose(o);printf("wrote %s scene=%s%s fish=%zu cargo=%zu air=%.0f\n",out,N.c_str(),round?" round":"",G.fish.size(),G.cargo.size(),G.air);return 0;
}
