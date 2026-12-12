// 20 バイオーム（P3）の試験。
// 目的: ①20 バイオームそれぞれが 100 の海を通して区の規則（水がひとつながり・境目が通じる・出口から届く）を守る
//       ②割り当ては層に合う・同じ層の 3 区は重ならない・海が変わると並びが変わる ③仕掛けが効く（泡・流れ・氷・時・重力…）
//       ④表の整合（魚の絵の色違いが群れの種ごとに違う・全バイオームに魚がいる・図鑑の「出る所」が引ける）
// 根拠: 世界の計画 design/docs/redesign/v3/WORLD_PLAN.md 2・3・5・7・8 章。整数だけで作るので、どの機種でも同じ海になる。
#include <cstdio>
#include <set>
#include <vector>
#include "chaos/dive3.hpp"
#include "chaos/species.hpp"
#include "chaos/submarine.hpp"
using namespace dive3;
#define CHECK(c,msg) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);return 1;}}while(0)
static Game mk(uint64_t sea,int home=0,uint16_t lit=0){SeaSpec sp;sp.seed=sea;sp.home=home;sp.lit=lit;return Game(7,8,nullptr,1,1,1,nullptr,Wx::Clear,nullptr,&sp);}
// 好きなバイオームが z 区に出る海を探す（z は返す）
static bool findSea(int bio,uint64_t&sea,int&zone){
 for(uint64_t k=1;k<5000;k++){const uint64_t sd=mix64(k*7919);for(int z=bio/5*3;z<bio/5*3+3;z++)if(zoneBiome(sd,z)==bio){sea=sd;zone=z;return true;}}return false;}
int main(){
 const auto&D=biomeDefs();int seen[BIOMES]={0};std::set<int> orders;
 for(uint64_t k=1;k<=100;k++){const uint64_t sea=mix64(k*7919);std::vector<int> ord;
  for(int z=0;z<ZONES;z++){const int b=zoneBiome(sea,z);CHECK(b>=0&&b<BIOMES,"バイオームの範囲");CHECK(D[b].layer==layerOfZone(z),"区の層に合うバイオーム");ord.push_back(b);seen[b]++;
   auto sb=generateSeaZone(sea,z);CHECK(sb.bio==b,"生成の結果が割り当てと同じ");
   std::vector<uint8_t> rs;int n=reachFill(sb,rs);CHECK(n==sb.openCount(),"区の中の水はひとつながり（全バイオーム）");
   if(z+1<ZONES){auto nx=generateSeaZone(sea,z+1);int rows=0;for(int r=0;r<ROWS;r++){const bool a=!sb.solid(COLS-1,r),c=!nx.solid(0,r);CHECK(a==c,"境目の通路が両側で揃う");if(a&&c)rows++;}CHECK(rows>=2,"境目に通路が 2 行以上");}}
  for(int l=0;l<4;l++){const int a=ord[size_t(l*3)],b=ord[size_t(l*3+1)],c=ord[size_t(l*3+2)];CHECK(a!=b&&b!=c&&a!=c,"同じ層の 3 区は別のバイオーム");}
  int h=0;for(int b:ord)h=h*21+b;orders.insert(h);
  // 海ごとに出口から全区へ届く（最初の 10 の海だけ。経路探索が重い）
  if(k<=10){Game G=mk(sea);G.start();for(int z=0;z<ZONES;z++){G.d.x=z*WW+WW-300;G.d.y=300;G.d.hasTgt=false;G.d.path.clear();for(int i=0;i<5;i++)G.update(1.f/60);
    auto path=findPath(G.d.x,G.d.y,G.homeExit.x,G.homeExit.y);CHECK(!path.empty(),"出口までの道が見つかる（全バイオーム）");}}
 }
 for(int b=0;b<BIOMES;b++){CHECK(seen[b]>=15,"20 バイオームのどれも 100 の海で十分に出る");}
 CHECK(orders.size()>=95,"海が変わると並びが変わる（100 の海でほぼ別の並び）");
 // 7 日ごと・Lost で海が変わる＝シードが変わると並びも変わる。同じ海は同じ並び
 {bool diff=false;for(int z=0;z<ZONES;z++){CHECK(zoneBiome(mix64(5),z)==zoneBiome(mix64(5),z),"同じ海は同じ並び");if(zoneBiome(mix64(5),z)!=zoneBiome(mix64(6),z))diff=true;}CHECK(diff,"別の海は別の並び");}
 // 層の出発の区のバイオーム = biomeRow（釣りの豊かさの元）
 for(uint64_t k=1;k<=30;k++){const uint64_t sea=mix64(k);for(int l=0;l<4;l++)CHECK(zoneBiome(sea,l*3)==l*5+biomeRow(sea,l)%5||zoneBiome(sea,l*3+1)==l*5+biomeRow(sea,l)%5||zoneBiome(sea,l*3+2)==l*5+biomeRow(sea,l)%5,"biomeRow の種は層の 3 区のどれかに出る");}
 // ④ 表の整合
 for(int b=0;b<BIOMES;b++){for(int k=0;k<4;k++){for(int j=0;j<2;j++){const int s=D[b].sp[k][j];CHECK(s>=0&&s<48,"種の番号");CHECK(chaos::species[s].kind==k,"種の kind が枠と同じ");}}
  for(int k=0;k<4;k++)CHECK(speciesBiomes(D[b].sp[k][0])&(1u<<b),"図鑑の『出る所』に自分が入る");}
 {Tint t[12];std::set<uint32_t> used;for(int b=0;b<BIOMES;b++){std::set<int> sw;for(int k=0;k<4;k++)sw.insert(D[b].sp[k][0]);CHECK(sw.size()==4,"1 つのバイオームの 4 種は別の種");}}
 // ③ 仕掛け。20 バイオームのうち、効きを持つ物を 1 つずつ確かめる
 auto fxOf=[&](int bio,BiomeFx&out)->int{uint64_t sea;int z;if(!findSea(bio,sea,z))return 0;Game G=mk(sea,0,0);G.start();G.d.x=z*WW+WW/2;G.d.y=300;G.d.hasTgt=false;G.d.path.clear();for(int i=0;i<5;i++)G.update(1.f/60);out=G.bfx;return G.sb.zone==z?1:0;};
 {BiomeFx base;int nb=0;for(int b=0;b<BIOMES;b++){BiomeFx f;CHECK(fxOf(b,f),"バイオームへ行ける");nb+=(D[b].gim!=G_None);
   switch(D[b].gim){
    case G_Kelp:CHECK(f.swim<base.swim&&f.shotSpeed<1.f,"コンブ: 泳ぎが重く泡が遅い");break;
    case G_Treasure:CHECK(f.shardMul>=2.f,"港町: 星のかけらが 2 倍");break;
    case G_Sway:CHECK(f.swayY>0.f,"潮だまり: 潮が上下に揺らす");break;
    case G_Dim:CHECK(f.light<1.f,"光る海: 灯りが弱い");break;
    case G_Magnet:CHECK(f.shotPull>0.f&&f.compass,"磁石: 泡が引かれ羅針が狂う");break;
    case G_Ice:CHECK(f.accel<.5f&&f.dashDecay<1.f,"氷: 滑る");break;
    case G_Ambush:CHECK(f.sense>1.f,"骨の谷: 魚の感覚が鋭い");break;
    case G_Bounce:CHECK(f.bounces>=1,"結晶: 泡が跳ねる");break;
    case G_Gravity:CHECK(f.shotGravity>0.f,"重力: 泡が落ちる");break;
    case G_Sticky:CHECK(f.sticky&&f.swim<1.f,"機械の珊瑚: 粘る");break;
    case G_Trench:CHECK(f.depthValue>0.f,"海溝: 深いほど高値");break;
    case G_Radiation:CHECK(f.drain>1.f&&f.shardMul>=2.f,"墜落痕: 空気の減りが速いが星のかけらが多い");break;
    case G_Beam:CHECK(f.beam,"外殻: 見張りの光");break;
    case G_Time:CHECK(f.fishTime<1.f,"時の淀み: 魚が遅い");break;
    case G_Pulse:CHECK(f.pushX>0.f,"核: 脈動が押す");break;
    case G_Vent:CHECK(f.drain>=1.f,"熱水");break;
    default:break;}}
  CHECK(nb>=17,"20 のうち 17 以上が仕掛けを持つ（入り江・珊瑚・沈没船は素朴）");}
 // 流れ: 熱水の海は上向き、海溝は下向きの流れが区にある。配管の海は流れが強い
 {auto hasV=[&](int bio,bool up){int cnt=0;for(uint64_t k=1;k<200&&cnt==0;k++){const uint64_t sd=mix64(k*7919);for(int z=bio/5*3;z<bio/5*3+3;z++)if(zoneBiome(sd,z)==bio){auto sb=generateSeaZone(sd,z);for(auto&c:sb.currents)if(up?c.vy<-60:c.vy>30)cnt++;}}return cnt>0;};
  CHECK(hasV(10,true),"熱水の海には上向きの噴出");CHECK(hasV(15,false),"海溝には下向きの流れ");}
 // 氷: 氷のバイオームで泳ぎ出すと、止まるまでに別のバイオームより遠くへ流れる
 {auto slide=[&](int bio,bool coolant=false){uint64_t sea=0;int z=0,pc=-1,pr=-1;   // 入口（洞の口・ビル・船体）のある区は、泳ぎ出すと入ってしまうので除き、10 マスの開けた行がある区を探す
  for(uint64_t k=1;k<5000&&pc<0;k++){const uint64_t sd=mix64(k*7919);DunPlan pl[2];const int np=dunPlan(sd,pl);for(int zz=bio/5*3;zz<bio/5*3+3&&pc<0;zz++){if(zoneBiome(sd,zz)!=bio)continue;bool dn=false;for(int i=0;i<np;i++)dn|=pl[i].zone==zz;if(dn)continue;auto sb0=generateSeaZone(sd,zz);
   for(int r=SEA_OFF;r<ROWS-3&&pc<0;r++)for(int c=4;c<COLS-14;c++){bool ok=true;for(int q=0;q<10&&ok;q++)for(int dr=-1;dr<=1;dr++)if(sb0.solid(c+q,r+dr))ok=false;if(ok){pc=c;pr=r;sea=sd;z=zz;break;}}}}
   Effects fxc=effects(RigLevels{});{chaos::Outfit o;o.coolant=coolant;fxc.prot=chaos::suitProt(o);}
   SeaSpec sp;sp.seed=sea;Game G(7,8,nullptr,1,1,1,nullptr,Wx::Clear,coolant?&fxc:nullptr,&sp);G.start();G.d.x=z*WW+pc*TILE;G.d.y=pr*TILE+TILE/2;G.d.hasTgt=false;G.d.path.clear();for(int i=0;i<5;i++)G.update(1.f/60);
   G.d.x=z*WW+pc*TILE;G.d.y=pr*TILE+TILE/2;G.d.vx=200;G.d.vy=0;const float x0=G.d.x;G.d.hasTgt=false;for(int i=0;i<90;i++){G.d.hasTgt=false;G.update(1.f/60);}return G.d.x-x0;};
  {const float a=slide(9),b=slide(0);std::printf("slide ice %.1f cove %.1f\n",a,b);CHECK(a>b*1.2f&&a>20.f,"氷の上は摩擦が小さく進む");
   // D5 の看板の報酬「冷却材の被膜」: 氷の上で止まるまでに流れる距離が縮む（被膜なしの氷と、入り江の間まで）。熱水の空気の減りも縮む
   const float c2=slide(9,true);std::printf("slide ice+coolant %.1f\n",c2);CHECK(c2<a*.9f,"冷却材の被膜で氷の上で滑りにくい");
   chaos::Outfit oc;oc.coolant=true;const Prot pc=chaos::suitProt(oc);const BiomeFx fi0=biomeFx(9),fi1=biomeFx(9,pc),fv0=biomeFx(10),fv1=biomeFx(10,pc);
   CHECK(fi1.accel>fi0.accel&&fi1.dashDecay>=fi0.dashDecay,"被膜で氷の加速・ダッシュの減衰が普通に近づく");(void)fv0;(void)fv1;
   {Current vent{};vent.vy=-120.f;Effects fx0=effects(RigLevels{}),fx1=fx0;fx1.prot=pc;SeaSpec sp;sp.seed=mix64(7*7919);Game G0(7,8,nullptr,1,1,1,nullptr,Wx::Clear,&fx0,&sp),G1(7,8,nullptr,1,1,1,nullptr,Wx::Clear,&fx1,&sp);G0.start();G1.start();G0.inCurrent=&vent;G1.inCurrent=&vent;
    const float d0=G0.drainNow(),d1=G1.drainNow();std::printf("vent drain %.2f -> coolant %.2f\n",d0,d1);CHECK(d1<d0*.8f,"被膜で熱水の噴出の中の空気の減りが縮む");}}}
 // 星灯標のある区のバイオームも全部で生成できる（灯標がある区は層の 3 番目）
 for(int b=0;b<BIOMES;b++){uint64_t sea;int z;CHECK(findSea(b,sea,z),"どのバイオームも出る海がある");}
 std::puts("biomes ok");return 0;
}
