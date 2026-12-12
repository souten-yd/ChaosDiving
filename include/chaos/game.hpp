#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
#include "mission.hpp"
#include "species.hpp"
#include "recipes.hpp"
#include "technology.hpp"
#include "fishing2.hpp"
#include "rig.hpp"
#include "seabed.hpp"
#include "numfmt.hpp"
#include "skilltree.hpp"
#include "skills_legacy.hpp"
#include "dungeon_loot.hpp"
#include "submarine.hpp"
namespace chaos {
constexpr int W=20,H=10,N=W*H,ENTRY=4*W,EXIT=ENTRY+W-1,AirMax=900,CargoMax=10,FishCount=6,BeaconCell=4*W+3,BiomeCount=12;
inline constexpr const char* biomeNames[]={"BAY","KELP","WRECK","GLOW","ICE","VENT","BONES","SAND","MAGNET","DUCT","TRENCH","CORE"};
constexpr bool hasBeacon(uint32_t i){return i>0&&i%3==0;}
constexpr int price(int kind){return kind==3?65:10+5*kind;}
enum class Scene:uint8_t{Harbor,Dive,Result,Menu,Fishing,Drone,Workshop,Journal,Chart,Research,Lab,Goals,Skills};
enum class End:uint8_t{None,Returned,Storm,Lost};
enum class FishingPhase:uint8_t{Idle,Waiting,Bite,Reeling};
struct Campaign {uint64_t seed=0x4348414f53444956ULL;uint32_t epoch=0;uint64_t coins=0;uint32_t best=0;uint8_t day=1;uint32_t beacon=0;std::array<uint16_t,4> stock{};uint8_t excluded=3,discovered=0;bool research=false;uint8_t worldVersion=4;std::array<uint8_t,4> gear{};uint16_t parts=0;Mission mission{};Reward pending{};bool rewardReady=false;uint32_t serial=0;uint16_t biomesSeen=0;uint32_t epochBest=0;uint8_t reputation=0;uint64_t speciesSeen=0;std::array<uint16_t,4> premium{};uint8_t signature=0,request=0,records=0,tech=0;std::array<uint16_t,SpecialtyCount> specialtyStock{},specialtyPremium{};uint8_t specialtyEnabled=3,fished=0,droneLevel=0,droneModules=0,relics=0;uint16_t goalsClaimed=0;uint8_t fishLine=0,fishMarket=0;uint64_t fishGold=0,fishEarned=0,fishCaught=0;dive3::RigLevels rig{};uint16_t seaVisited=0,seaStars=0;uint8_t seaLamps=0,seaStart=0;uint32_t fishSeaEpoch=0xffffffffu,fishSeaTotal=0,fishSeaLeft=0;uint8_t fishSeaCleared=0,fishBait=0,fishTitles=0;uint16_t fishSeasCleared=0;std::array<uint16_t,4> mats{};uint8_t fishStar=0;uint64_t fishSeenAt=0,fishAwayCoins=0;uint32_t fishAwayFish=0;
 uint64_t xp=0,seaEarned=0;uint32_t memories=0,seasDone=0,respecs=0;sk::legacy::Levels skill{};sk::Levels tree{};   // xp・respecs・skill・rig・fishLine/Market/Bait/Star・fishGold は V21 までの旧い形（保存の読み出しと移行だけ。V22 では 0）。tree=スキルツリーの買った段（V22）
 uint8_t dunEntered=0;uint16_t dunLooted=0;   // スペシャルダンジョン（V20）。この海で入ったか（bit=ダンジョンの番号）・取った宝箱（bit=番号*2+宝箱の tag。0 最奥・1 脇）。海のリセット（epoch++）で 0 に戻る
 uint8_t dunCleared=0,costumeWorn=255;uint16_t costumes=0,blueprints=0,suitParts=0;uint32_t dunNotes=0;
 uint8_t subBuilt=0,subHull=0;std::array<uint8_t,PartKinds> subParts{};std::array<uint8_t,SuitSlots> suit{};};   // 潜水艇とスーツ（V21・永続）: 建造した船体（bit=船体の番号 1〜5。小舟 0 は常にある）・いま乗る船体・部品の段（枠 6 つ）・スーツの段（5 枠）   // 永続（海のリセットで消えない）: 踏破したダンジョン（初踏破の報酬は 1 回だけ）・着ている衣装（255=なし）・手に入れた衣装・設計図の欠片・スーツの改良部品・読んだ記録   // スキル（V19）: xp=経験（64bit の積み上げ・段は sk::levelOf）・seaEarned=この海の稼ぎ（海のリセットで星の記憶になる）・memories=星の記憶・seasDone=リセットした海の数・respecs=振り直した回数・skill=スキルの段（sk::kDefs の順）。coins は 64bit   // 釣り F3: fishStar=星船の技術の段・fishSeenAt=ウキの群れが最後に数えた時刻（機器の時計・秒。0=まだ）・fishAwayFish/Coins=留守の間の釣果（受け取り待ち）。
// 釣り F2: fishSeaEpoch=残りの数が有効な海（epoch。違えば新しい海＝総数を引き直す）・fishSeaTotal/Left=この海の魚の総数と残り・fishSeaCleared=この海は釣り尽くした（報酬済み）・fishBait=寄せ餌の段・fishTitles=称号（bit0 釣り尽くした海）・fishSeasCleared=釣り尽くした海の数・mats=素材（星船合金・データ結晶・冷却材・生体ゲル）   // 海（12 区）の記録: seaVisited=訪れた区（12bit）・seaStars=星を捕った区（12bit）・seaLamps=灯した星灯標（bit0〜2＝区 3・6・9）・seaStart=次の潜水の出発の区（0=港・2/5/8=灯標）。海のリセット（epoch++）で全部 0 に戻る   // rig: 潜水の装備の段（rig.hpp の Rig の順。空気筒・呼吸器・ライト・泡の力・泡の距離・泡の節約・推進・かご・自動帰還）。gear は旧い装備（保存の互換と旧い潜水の決まりだけ）   // fished は旧い魚影の印（保存の互換だけ）。fishLine・fishMarket は釣りの強化の段・fishGold は釣りのお金・fishEarned・fishCaught は累計
// ---- 海（12 区）の星灯標と出発点。星灯標は区 3・6・9（添字 2・5・8）。灯すと seaLamps の bit0〜2 に記録され、次の潜水はそこから始められる
constexpr int SeaZones=12;
constexpr int lampZoneOf(int k){return 2+3*k;}   // k=0..2 → 区の添字 2・5・8
inline int lampIndexOf(int zone){return zone>=2&&zone<=8&&zone%3==2?(zone-2)/3:-1;}
inline bool lampLit(const Campaign&c,int zone){int k=lampIndexOf(zone);return k>=0&&((c.seaLamps>>k)&1u);}
inline uint16_t litZones(const Campaign&c){uint16_t m=0;for(int k=0;k<3;k++)if((c.seaLamps>>k)&1u)m|=uint16_t(1u<<lampZoneOf(k));return m;}
inline bool validStart(const Campaign&c,int zone){return zone==0||lampLit(c,zone);}   // 潜水の出発は港と灯した星灯標だけ（潜水艇は区へ下ろさない。WORLD_PLAN 4c 改定）
inline int deepestLamp(const Campaign&c){for(int k=2;k>=0;k--)if((c.seaLamps>>k)&1u)return lampZoneOf(k);return 0;}   // 灯した最も深い区（無ければ港＝0）。出発点の既定
inline int startZone(const Campaign&c){return validStart(c,c.seaStart)?c.seaStart:deepestLamp(c);}
inline uint64_t mix(uint64_t v){v+=0x9e3779b97f4a7c15ULL;v=(v^(v>>30))*0xbf58476d1ce4e5b9ULL;v=(v^(v>>27))*0x94d049bb133111ebULL;return v^(v>>31);}
inline uint64_t seaSeedOf(const Campaign&c){return (mix(c.seed^mix(c.epoch))&~0xFFULL)|uint64_t(c.epoch&0xFFu);}   // 下位 8 ビットは epoch の下位 8 ビット（ダンジョンの種類を海ごとに順に回す: dungeon.hpp の dunRotFirst）   // 海のシード（7 日間は同じ・epoch が進むと変わる）
enum class Tide:uint8_t{Clear,Haze,Current};
inline Tide tide(const Campaign&c){
 constexpr Tide cycle[]={Tide::Clear,Tide::Haze,Tide::Current,Tide::Clear,Tide::Haze,Tide::Current,Tide::Current};
 return cycle[c.day>=1&&c.day<=7?c.day-1:0];
}
inline const char* tideName(Tide t){return t==Tide::Clear?"CLEAR":t==Tide::Haze?"HAZE":"CURRENT";}
constexpr int RecordCell=4*W+12;
constexpr int recordId(uint32_t region){return region==2?0:region==5?1:region==8?2:-1;}
inline constexpr const char* recordTitles[]={"FALLEN STAR","UKI PROTOCOL","CORE SIGNAL"};
inline constexpr const char* recordLines[][3]={
 {"It was not a meteor.","A vessel fell here.","Its systems still glow."},
 {"UKI maintained beacons.","The network guides","travelers to safety."},
 {"A signal still calls","from the starship core.","The sea remembers."}
};
struct Fish{int cell=-1;uint8_t kind=0,speciesId=0;};
inline constexpr const char* biomeRisk[]={"CALM","KELP DRAG","DEBRIS","STAR FIELD","ICE","HEAT","NARROW","SAND","MAGNET","DUCT","DEPTH","CORE FIELD"};
enum class Facility:uint8_t{None,Salvage,Archive};
constexpr int FacilityLimit=3;
struct Region{uint8_t biome=0,secondary=255;Facility facility=Facility::None;int facilityCell=-1;std::array<uint8_t,N> solid{};std::array<Fish,FishCount> fish{};};
inline constexpr uint8_t compatible[12][2]={{1,7},{0,2},{4,9},{8,11},{2,3},{2,7},{7,10},{6,2},{9,11},{2,8},{6,11},{3,9}};
inline uint8_t localBiome(const Region&r,int p){return r.secondary<BiomeCount&&p%W>=W/2?r.secondary:r.biome;}
inline uint16_t biomeMask(const Region&r){return uint16_t((1u<<r.biome)|(r.secondary<BiomeCount?1u<<r.secondary:0));}
constexpr unsigned RelicCount=3;
inline constexpr const char* relicNames[]={"NAV COMPASS","MEMORY SEED","STAR LENS"};
inline constexpr const char* relicLines[][3]={
 {"A compass without north.","It points toward the","next living star."},
 {"A seed of crystal data.","It remembers oceans","before the vessel fell."},
 {"A lens of folded light.","The core used it to","read the tides of stars."}
};
inline int relicId(const Region&r,uint32_t sector){
 return r.facility==Facility::Archive&&sector>=4?int(sector%RelicCount):-1;
}
inline unsigned bitCount(uint64_t bits){unsigned n=0;while(bits){bits&=bits-1;++n;}return n;}
// ---- スペシャルダンジョンの報酬を渡す（潜水の結果で呼ぶ。lootBits=この潜水で開けた宝箱＝bit0 最奥・bit1 脇。海の記録 dunLooted に無い分だけ受け取る）
struct DunGrant{bool first=false;int costume=-1,blueprint=-1,suitPart=-1,suitPart2=-1;std::array<uint16_t,4> mats{};uint32_t coins=0;uint8_t chests=0;};   // 結果の画面に出す内容
inline DunGrant grantDungeon(Campaign&c,int dun,uint8_t lootBits,uint16_t notes){
 DunGrant g;if(dun<0||dun>=DunLootCount)return g;c.dunNotes=c.dunNotes|(uint32_t(notes&7u)<<dunNoteBase(dun));
 auto addMat=[&](int i,uint32_t n){const uint32_t before=c.mats[size_t(i)];c.mats[size_t(i)]=uint16_t(std::min<uint32_t>(fish2::MatMax,before+n));g.mats[size_t(i)]=uint16_t(c.mats[size_t(i)]-before);};
 const uint16_t bit0=uint16_t(1u<<(dun*2)),bit1=uint16_t(1u<<(dun*2+1));
 if((lootBits&2)&&!(c.dunLooted&bit1)){c.dunLooted|=bit1;g.chests|=2;if(dun==4){addMat(3,2);addMat(2,1);}else if(dun==5){addMat(1,3);}else if(dun==6){addMat(0,3);addMat(1,1);}else{addMat(0,2);addMat(1,1);}}   // 脇の宝箱: 星船合金とデータ結晶（D5 冬眠区画は生体ゲルと冷却材）
 if((lootBits&1)&&!(c.dunLooted&bit0)){
  c.dunLooted|=bit0;g.chests|=1;
  if(!(c.dunCleared&(1u<<dun))){   // 初踏破: 看板の報酬は必ず
   c.dunCleared|=uint8_t(1u<<dun);g.first=true;const DunLootRow&row=kDunLoot[dun];
   if(row.costume>=0){c.costumes|=uint16_t(1u<<row.costume);g.costume=row.costume;if(c.costumeWorn==255)c.costumeWorn=uint8_t(row.costume);}
   if(row.blueprint>=0){c.blueprints|=uint16_t(1u<<row.blueprint);g.blueprint=row.blueprint;}
   if(row.suitPart>=0){c.suitParts|=uint16_t(1u<<row.suitPart);g.suitPart=row.suitPart;}
   if(row.suitPart2>=0){c.suitParts|=uint16_t(1u<<row.suitPart2);g.suitPart2=row.suitPart2;}
   if(dun==4){addMat(3,3);addMat(2,1);}else if(dun==5){addMat(1,4);addMat(0,1);}else if(dun==7){addMat(0,6);addMat(1,3);addMat(2,2);addMat(3,2);}else{addMat(0,3);addMat(3,1);}
  }else{if(dun==4){addMat(3,2);addMat(2,1);}else if(dun==3){addMat(0,3);addMat(1,1);}else if(dun==7){addMat(0,4);addMat(1,2);}else{addMat(0,2);addMat(2,1);}g.coins=dun==7?900:400;c.coins+=g.coins;}   // 2 回目から: 素材とお金
 }
 return g;
}
struct Goal{const char* name;unsigned target,coins,parts;};
inline constexpr Goal goals[]={
 {"REACH SECTOR 3",3,60,1},{"FISH COLLECTOR",15,100,2},
 {"FISH MASTER",50,300,5},{"SEA ATLAS",12,180,4},
 {"STARSHIP RECORDS",3,120,3},{"RELIC COLLECTION",3,220,4},
 {"AWAYA MASTER",30,150,3},{"FULL RESEARCH",6,250,4}
};
constexpr unsigned GoalCount=sizeof(goals)/sizeof(goals[0]);
constexpr unsigned GoalMask=(1u<<GoalCount)-1;
inline unsigned goalProgress(const Campaign&c,unsigned id){
 switch(id){case 0:return c.best;case 1:case 2:return bitCount(c.speciesSeen);
 case 3:return bitCount(c.biomesSeen);case 4:return bitCount(c.records);case 5:return bitCount(c.relics);
 case 6:return c.reputation;case 7:return bitCount(c.tech);default:return 0;}
}
inline unsigned goalEligibleMask(const Campaign&c){unsigned m=0;for(unsigned i=0;i<GoalCount;i++)if(goalProgress(c,i)>=goals[i].target)m|=1u<<i;return m;}
inline const char* facilityName(Facility f){return f==Facility::Salvage?"SALVAGE":f==Facility::Archive?"ARCHIVE":"NONE";}

inline Region generate(const Campaign& c,uint32_t i){
 Region a;const auto k=mix(c.seed^mix(c.epoch)^mix(i)^0x100ULL);
 a.biome=i==0?0:uint8_t(mix(k^13)%(c.worldVersion==1?3:BiomeCount));
 if(c.worldVersion>=3&&i>=4&&mix(k^0x434f4d50ULL)%3==0)a.secondary=compatible[a.biome][mix(k^0x50414952ULL)%2];
 for(int x=0;x<W;x++){auto v=mix(k^uint64_t(x+100));int top=v%3,bottom=7+((v>>8)%3);
  auto biome=localBiome(a,x);
  if(biome==1){top=(x%6==2||x%6==3)?3:1+int(v%2);bottom=(x%7==4)?5:7+int(v%3);}
  if(biome==2){top=(x/3)%2?3:1;bottom=(x/4)%2?6:8;}
  if(biome>=3){switch(biome){
   case 3: top=(x%5==0)?3:1;bottom=(x%4==0)?5:8;break;
   case 4: top=2+int(v%2);bottom=5+int((v>>8)%3);break;
   case 5: top=1;bottom=5+int((v>>8)%4);break;
   case 6: top=(x%7<2)?3:0;bottom=(x%7<2)?5:9;break;
   case 7: top=0;bottom=6+int((v>>8)%4);break;
   case 8: top=int((v>>3)%4);bottom=5+int((v>>9)%4);break;
   case 9: top=(x%6==0)?4:2;bottom=(x%6==0)?4:6;break;
   case 10: top=0;bottom=9;break;
   case 11: top=(x%5==0)?3:1;bottom=(x%5==0)?5:8;break;
  }}
  // Row 4 is the permanent, unobstructed spine; all side cells connect to it.
  for(int y=0;y<H;y++)a.solid[y*W+x]=uint8_t(x==0||x==W-1?y!=4:y<top||y>bottom);}
 if(c.worldVersion>=3&&i>=4&&mix(k^0x46414349ULL)%3==0){
  a.facility=mix(k^0x54595045ULL)%2?Facility::Salvage:Facility::Archive;
  int x=10+int(mix(k^0x43454c4cULL)%6);if(x==12)x=13;
  a.facilityCell=!a.solid[6*W+x]?6*W+x:!a.solid[2*W+x]?2*W+x:!a.solid[5*W+x]?5*W+x:4*W+x;
 }
 auto life=mix(k^mix(c.day)^0x46495348ULL);
 for(int j=0;j<FishCount;j++){int cell=-1;for(int n=0;n<N;n++){int p=int((mix(life^uint64_t(j+1))+uint64_t(n))%N);
  if(p%W==0||p%W==W-1||a.solid[p]||(hasBeacon(i)&&p==BeaconCell)||(recordId(i)>=0&&p==RecordCell)||p==a.facilityCell)continue;bool used=false;for(int q=0;q<j;q++)used|=a.fish[q].cell==p;
  if(!used){cell=p;break;}}
  uint8_t id=chooseSpecies(localBiome(a,cell),j,mix(life^uint64_t(100+j)),c.worldVersion>=4);if(c.worldVersion>=4&&tide(c)==Tide::Haze&&j==FishCount-1)id=expandedRare[localBiome(a,cell)];a.fish[j]={cell,species[id].kind,id};}
 return a;
}
// Marked local hazards never occupy the main return spine or its ports.
inline int hazard(const Region&r,int p){
 if(p<0||p>=N||r.solid[p]||p/W==4)return 0;
 int x=p%W,y=p/W;
 switch(localBiome(r,p)){
 case 1:return x%5==2?1:0;
 case 2:return x%4==1&&y>=6?1:0;
 case 3:return (x+y)%5==0?2:0;
 case 4:return y<=3?1:0;
 case 5:return y>=5&&x%4<2?3:0;
 case 6:return x%7<2?1:0;
 case 7:return y>=6?1:0;
 case 8:return x%5<2?2:0;
 case 9:return x%6==1?1:0;
 case 10:return y>=6?2:0;
 case 11:return (x+y)%4==0?3:0;
 default:return 0;
 }
}
// Current adds drag off the protected return spine, never changes connectivity.
inline int tideDrag(const Region&r,int p,Tide t){
 if(t!=Tide::Current||p<0||p>=N||r.solid[p]||p/W==4)return 0;
 return 1+((p%W+p/W)%5==0);
}
inline int gridDistance(int a,int b){return abs(a%W-b%W)+abs(a/W-b/W);}
inline unsigned swimPeriod(unsigned id,int distance,Tide t){
 unsigned p=species[id].period;
 if(swimStyle(id)==SwimStyle::Skittish&&distance<=3)p=std::max(2u,p/2);
 if(swimStyle(id)==SwimStyle::Drift&&t==Tide::Current)p=std::max(2u,p/2);
 return p;
}
// A local preference, not a new collision rule. Equal scores use seeded order.
inline int swimPreference(const Region&r,SwimStyle style,int p,int q,int diver,int group,unsigned phase,Tide seaTide){
 int dx=q%W-p%W,dy=q/W-p/W;
 int score=localBiome(r,p)==localBiome(r,q)?2:0;
 switch(style){
 case SwimStyle::School: if(group>=0)score+=3*(gridDistance(p,group)-gridDistance(q,group));score+=dx?1:0;break;
 case SwimStyle::Skittish:score+=gridDistance(p,diver)<=4?5*(gridDistance(q,diver)-gridDistance(p,diver)):0;break;
 case SwimStyle::Crawl:score+=(q/W+1<H&&r.solid[q+W])?8:0;score+=dy>0?3:dy<0?-3:0;break;
 case SwimStyle::Drift:score+=dy?2:0;if(seaTide==Tide::Current)score+=dx>0?5:0;break;
 case SwimStyle::Patrol:score+=(phase%2?dy:dx)?4:0;break;
 default:score+=dx?3:0;break;
 }
 return score;
}
inline std::array<int16_t,N> distances(const Region& r,int start){
 std::array<int16_t,N>d;d.fill(-1);if(start<0||start>=N||r.solid[start])return d;
 std::array<int16_t,N>q{};int h=0,t=0;q[t++]=start;d[start]=0;
 while(h<t){int p=q[h++],x=p%W,y=p/W;int ns[]={x?p-1:-1,x<W-1?p+1:-1,y?p-W:-1,y<H-1?p+W:-1};
 for(int n:ns)if(n>=0&&!r.solid[n]&&d[n]<0){d[n]=d[p]+1;q[t++]=n;}}
 return d;
}
inline int nextStep(const Region&r,int from,int to){
 auto d=distances(r,to);if(from<0||from>=N||d[from]<=0)return -1;
 int x=from%W,y=from/W;int ns[]={x?from-1:-1,x<W-1?from+1:-1,y?from-W:-1,y<H-1?from+W:-1};
 for(int n:ns)if(n>=0&&d[n]>=0&&d[n]<d[from])return n;return -1;
}
class Game{
public:
 Campaign permanent{};Scene scene=Scene::Harbor;End outcome=End::None;Region map{};
 uint32_t region=0,farthest=0,anchor=0;int pos=ENTRY,target=-1,air=AirMax,cargo=0,stars=0,value=0,bubble=-1;uint64_t lastValue=0,lastCatch=0;
 uint64_t now=0;
 fish2::Session fs{};fish2::Bonus fishBonus{};fish2::Env fishEnv{};fish2::Result lastFish{};bool lastFishCleared=false;uint64_t lastFishNew=0,lastAwayFish=0,lastAwayCoins=0;uint32_t fishingRoll=0;bool fishShown=false;Scene skillsFrom=Scene::Harbor;int treeFocus=-1,lastBuy=-1;uint32_t buyCount=0;
 std::array<uint8_t,4> haul{},premiumHaul{};std::array<uint8_t,SpecialtyCount> specialtyHaul{},specialtyHigh{},specialtySold{};uint64_t speciesHaul=0,newSpecies=0;
 static constexpr unsigned AirRefillLimit=2;static constexpr int AirRefill=90;
 std::array<uint32_t,AirRefillLimit> airSites{};unsigned airUsed=0;uint8_t recordHaul=0,newRecords=0,relicHaul=0,newRelics=0;
 std::array<uint32_t,FacilityLimit> recovered{};uint8_t recoveredCount=0,facilityParts=0,coastalParts=0;uint16_t facilityCoins=0;bool requestDone=false;std::array<uint8_t,4> sold{};bool analyzed=false;
 uint16_t visited=0;int riskyFish=-1;bool riskConfirmed=false;
 int selectedFish=-1,targetFish=-1,riskId=-1,bubbleLevel=0,chargeLevel=0;
 uint32_t swimTick=0;
 bool smallBubble=false,preciseBubble=false;
 static constexpr int requiredBubble(int kind){return kind==3?3:kind==0?1:2;}
 static constexpr int levelForHold(uint32_t ms){return ms<250?0:ms<600?1:ms<950?2:3;}
 bool returning=false;
 struct Capture {uint32_t region=0;uint8_t fish=0;};
 std::array<Capture,CargoMax> caught{};
 explicit Game(Campaign c={}):permanent(c){if(permanent.day<1||permanent.day>7)permanent.day=1;}
 void start(){if(scene==Scene::Dive)return;pauseMission(permanent.mission,now);region=anchor=permanent.beacon;farthest=region;pos=ENTRY;target=-1;air=airMax();cargo=stars=value=lastValue=0;bubble=-1;returning=false;outcome=End::None;caught.fill(Capture{});haul.fill(0);premiumHaul.fill(0);specialtyHaul.fill(0);specialtyHigh.fill(0);specialtySold.fill(0);speciesHaul=newSpecies=0;airUsed=0;airSites.fill(0);recordHaul=newRecords=relicHaul=newRelics=0;recoveredCount=facilityParts=coastalParts=0;facilityCoins=0;recovered.fill(0);requestDone=false;preciseBubble=false;sold.fill(0);analyzed=false;map=generate(permanent,region);visited=biomeMask(map);riskyFish=-1;riskConfirmed=false;selectedFish=targetFish=riskId=-1;bubbleLevel=chargeLevel=0;swimTick=0;smallBubble=false;scene=Scene::Dive;}
 bool present(int i)const{if(i<0||i>=FishCount||map.fish[i].cell<0)return false;for(int j=0;j<cargo;j++)if(caught[j].region==region&&caught[j].fish==i)return false;return true;}
 bool facilityAvailable()const{
  if(map.facility==Facility::None||recoveredCount>=FacilityLimit)return false;
  for(int j=0;j<recoveredCount;j++)if(recovered[j]==region)return false;
  return true;
 }
 bool collectFacility(){
  if(scene!=Scene::Dive||returning||pos!=map.facilityCell||!facilityAvailable())return false;
  recovered[recoveredCount++]=region;
  if(map.facility==Facility::Salvage)facilityParts+=2+hasTech(SalvageScan);
  else {facilityCoins+=24+12*hasTech(ArchiveDecode);int id=relicId(map,region);if(id>=0&&!(permanent.relics&(1u<<id)))relicHaul|=uint8_t(1u<<id);}
  return true;
 }
 bool recordAvailable()const{int id=recordId(region);return id>=0&&!((permanent.records|recordHaul)&(1u<<id));}
 void openResearch(){if(scene==Scene::Journal||scene==Scene::Chart)scene=Scene::Research;}
 void openGoals(){if(scene==Scene::Journal)scene=Scene::Goals;}
 void backToBook(){if(scene==Scene::Goals)scene=Scene::Journal;}
 bool claimGoal(unsigned id){if(scene!=Scene::Goals||id>=GoalCount||!(goalEligibleMask(permanent)&(1u<<id))||(permanent.goalsClaimed&(1u<<id)))return false;permanent.goalsClaimed|=uint16_t(1u<<id);credit(goals[id].coins);permanent.parts=uint16_t(std::min(999u,unsigned(permanent.parts)+goals[id].parts));return true;}
 int fishSize(int i)const{const auto&f=map.fish[i];return species[f.speciesId].kind==f.kind?species[f.speciesId].size:requiredBubble(f.kind);}
 int fishAt(int cell)const{for(int i=0;i<FishCount;i++)if(present(i)&&map.fish[i].cell==cell)return i;return -1;}
 // Only a direct fish touch creates a capture intent. Lock the local ID until release,
 // then until arrival. No other fish can inherit the intent.
 bool beginBubble(int cell){
  if(scene!=Scene::Dive||returning)return false;
  int i=fishAt(cell);if(i<0||cargo>=capacity())return false;
  selectedFish=i;chargeLevel=0;target=-1;targetFish=-1;smallBubble=false;return true;
 }
 void updateCharge(uint32_t ms){if(selectedFish>=0)chargeLevel=levelForHold(ms);}
 void cancelBubble(){selectedFish=-1;chargeLevel=0;}
 bool releaseBubble(uint32_t ms){
  int i=selectedFish;cancelBubble();
  if(scene!=Scene::Dive||returning||!present(i)||cargo>=capacity())return false;
  int level=levelForHold(ms);int need=fishSize(i);
  if(level&&level<need){smallBubble=true;riskConfirmed=false;riskyFish=-1;riskId=-1;return false;}
  smallBubble=false;riskConfirmed=i==riskId;riskyFish=-1;riskId=-1;
  targetFish=i;target=map.fish[i].cell;bubbleLevel=level?level:need;preciseBubble=level==need;return true;
 }
 // One deterministic tile step at species-specific intervals, never through walls,
 // ports, other fish, a pending tap, the diver or a beacon.
 void swim(){
  if(scene!=Scene::Dive)return;
  ++swimTick;
  for(int i=0;i<FishCount;i++){
   if(!present(i)||i==selectedFish||i==targetFish||i==riskId)continue;
   auto& f=map.fish[i];unsigned period=swimPeriod(f.speciesId,gridDistance(f.cell,pos),tide(permanent));
   if((swimTick+unsigned(i)*2)%period)continue;
   int p=f.cell,x=p%W,y=p/W;
   int ns[]={x>1?p-1:-1,x<W-2?p+1:-1,y>0?p-W:-1,y<H-1?p+W:-1};
   unsigned order=unsigned(mix(permanent.seed^mix(region)^mix(swimTick)^mix(i+100))%4);
   auto style=swimStyle(f.speciesId);int group=-1;
   if(style==SwimStyle::School)for(int j=0;j<FishCount;j++)if(j!=i&&present(j)&&swimStyle(map.fish[j].speciesId)==SwimStyle::School){
    int other=map.fish[j].cell;if(group<0||gridDistance(p,other)<gridDistance(p,group))group=other;
   }
   int best=-1,score=-1000;
   for(unsigned n=0;n<4;n++){int q=ns[(order+n)%4];
    if(q<0||q>=N||map.solid[q]||q==pos||q==target||(hasBeacon(region)&&q==BeaconCell)||(recordId(region)>=0&&q==RecordCell)||q==map.facilityCell||fishAt(q)>=0)continue;
    int v=swimPreference(map,style,p,q,pos,group,swimTick/period,tide(permanent));
    if(v>score){best=q;score=v;}
   }
   if(best>=0)f.cell=best;
  }
 }
 int airMax()const{return AirMax;}
 bool canRefill()const{if(!hasBeacon(region)||airUsed>=AirRefillLimit)return false;for(unsigned i=0;i<airUsed;i++)if(airSites[i]==region)return false;return true;}
 bool refillAir(){if(scene!=Scene::Dive||returning||pos!=BeaconCell||!canRefill()||air>=airMax())return false;airSites[airUsed++]=region;air=std::min(airMax(),air+AirRefill);return true;}
 int capacity()const{return 6+2*std::min<int>(skillFx().basket,dive3::rigMax(dive3::R_BASKET));}   // かごの枠（装備「かご」。潜水では +2）
 Outfit outfit()const{Outfit o;o.hull=hullBuilt(permanent.subHull)?permanent.subHull:0;o.parts=permanent.subParts;o.suit=permanent.suit;o.captainGloves=(permanent.suitParts&1u)!=0;o.echoHelm=(permanent.suitParts&2u)!=0;o.defShield=(permanent.suitParts&4u)!=0;o.coolant=(permanent.suitParts&8u)!=0;o.lens=(permanent.suitParts&16u)!=0;o.anchor=(permanent.suitParts&32u)!=0;o.posture=(permanent.suitParts&64u)!=0;o.resonator=(permanent.suitParts&128u)!=0;o.costume=permanent.costumeWorn;return o;}
 static bool hullBuilt(const Campaign&c,int h){return h==0||(h>0&&h<HullCount&&((c.subBuilt>>h)&1u));}
 bool hullBuilt(int h)const{return hullBuilt(permanent,h);}
 dive3::Effects diveEffects()const{   // 潜水の効果 = 装備の段 + スキル・星の記憶 + 潜水艇・スーツ（submarine.hpp）。外からの補正はここで 1 か所に足す
  const Outfit o=outfit();dive3::Bonus b=skillFx().dive;applyBonus(o,b);dive3::Effects e=dive3::effects(skillFx().rig,b);applyEffects(o,e);applyAllies(e);return e;
 }
 // 仲間（潜水艇）と爆発・爆雷（スキルツリーの仲間・爆発・爆雷の枝）。艇の数・速さ・範囲・1 回の数はツリーの段、種類は工房で建てた艇体とツリーで覚えた艇体、強さの上乗せは部品（applyEffects）
 // 艇の並び: 1 隻目は乗っている艇体（rideHull）、2 隻目から先は「建てて、ツリーで覚えた」艇体を順に回す（無ければ乗っている艇体）
 void applyAllies(dive3::Effects&e)const{
  const sk::Fx&f=skillFx();dive3::AllyFx&a=e.ally;const int lead=outfit().hull;
  a.count=std::min<int>(int(f.sub[0]),dive3::AllyMax);
  a.speedMul*=1.f+.12f*float(f.sub[1]);a.rangeMul*=1.f+.10f*float(f.sub[2]);a.amount+=int(f.sub[3])/2;   // 1 回の数は 2 段ごとに +1（部品の網と合わせて最大 1+3+3）
  int roster[HullCount-1];int rn=0;for(int h=1;h<HullCount;h++)if(hullBuilt(h)&&((f.hulls>>(h-1))&1u))roster[rn++]=h;
  for(int i=0;i<a.count;i++)a.type[size_t(i)]=uint8_t(i==0||rn==0?lead:roster[(i-1)%rn]);
  dive3::BlastFx&b=e.blast;b.blast=f.blast[0];b.range=f.blast[1];b.chain=f.blast[2];b.mine=f.blast[3];b.mines=f.blast[4];b.link=f.blast[5];b.big=f.blast[6];
  e.herd=f.herd;
 }
 // ---- 工房の「潜水艇」「スーツ」「衣装」の頁（P4b）。値段は段に合わせて膨らむ（skills.hpp の priceMul）。お金と素材 4 種と部品を払う
 uint64_t needCoinsNow(const Need&n)const{return sk::scaleWorkshop(n.coins,permanent.seasDone);}
 bool canPay(const Need&n)const{if(permanent.coins<needCoinsNow(n)||permanent.parts<n.parts)return false;for(int i=0;i<4;i++)if(permanent.mats[size_t(i)]<n.mats[size_t(i)])return false;return true;}
 void pay(const Need&n){permanent.coins-=needCoinsNow(n);permanent.parts=uint16_t(permanent.parts-n.parts);for(int i=0;i<4;i++)permanent.mats[size_t(i)]=uint16_t(permanent.mats[size_t(i)]-n.mats[size_t(i)]);}
 bool hasBlueprint(int h)const{return h>=1&&h<HullCount&&((permanent.blueprints>>(h-1))&1u);}
 bool canBuildHull(int h)const{return scene==Scene::Workshop&&h>=1&&h<HullCount&&hasBlueprint(h)&&!hullBuilt(h)&&canPay(hullDef(h).need);}
 bool buildHull(int h){if(!canBuildHull(h))return false;pay(hullDef(h).need);permanent.subBuilt|=uint8_t(1u<<h);permanent.subHull=uint8_t(h);return true;}   // 建てたらそのまま乗る
 bool rideHull(int h){if(scene!=Scene::Workshop||!hullBuilt(h))return false;permanent.subHull=uint8_t(h);return true;}
 int partTier(int kind)const{return kind<0||kind>=PartKinds?0:permanent.subParts[size_t(kind)];}
 bool partFits(int kind)const{return kind>=0&&kind<PartKinds&&((hullDef(outfit().hull).slots>>kind)&1u);}   // いまの船体に枠がある
 int partCap()const{return hullDef(outfit().hull).tierCap;}
 bool canUpgradePart(int kind)const{if(scene!=Scene::Workshop||!partFits(kind))return false;const int t=partTier(kind);return t<partCap()&&canPay(partNeed(kind,t+1));}
 bool upgradePart(int kind){if(!canUpgradePart(kind))return false;pay(partNeed(kind,partTier(kind)+1));++permanent.subParts[size_t(kind)];return true;}
 int suitLevel(int slot)const{return slot<0||slot>=SuitSlots?0:std::max<int>(permanent.suit[size_t(slot)],slot==SS_GLOVE&&(permanent.suitParts&1u)?1:slot==SS_HELM&&(permanent.suitParts&2u)?1:0);}   // 見かけの段（船長の手袋を持っていれば手袋は 1 段から）
 bool canUpgradeSuit(int slot)const{return scene==Scene::Workshop&&slot>=0&&slot<SuitSlots&&suitLevel(slot)<SuitLevels&&canPay(suitNeed(slot,suitLevel(slot)+1));}
 bool upgradeSuit(int slot){if(!canUpgradeSuit(slot))return false;pay(suitNeed(slot,suitLevel(slot)+1));permanent.suit[size_t(slot)]=uint8_t(suitLevel(slot)+1);return true;}
 bool wear(int costume){   // 255=ふつうの潜水服。持っている衣装だけ着られる（見た目と小さな特典）
  if(scene!=Scene::Workshop)return false;if(costume==255){permanent.costumeWorn=255;return true;}
  if(costume<0||costume>=CostumeCount||!((permanent.costumes>>costume)&1u))return false;permanent.costumeWorn=uint8_t(costume);return true;
 }
 int cost()const{return 3-permanent.gear[0]+cargo/2+stars;}
 static int upgradeCost(int level){return level==0?60:180;}
 static int upgradeParts(int level){return level==0?1:3;}
 bool upgrade(int k){if(scene!=Scene::Workshop||k<0||k>=4)return false;auto& l=permanent.gear[k];if(l>=2||permanent.coins<uint32_t(upgradeCost(l))||permanent.parts<upgradeParts(l))return false;permanent.coins-=upgradeCost(l);permanent.parts-=upgradeParts(l);++l;return true;}
 bool hasTech(unsigned k)const{return k<TechCount&&(permanent.tech&(1u<<k));}
 bool techEligible(unsigned k)const{return techPrerequisites(k,permanent.records,permanent.research,permanent.tech);}
 bool canResearch(unsigned k)const{return k<TechCount&&!hasTech(k)&&techEligible(k)&&permanent.coins>=technologies[k].coins&&permanent.parts>=technologies[k].parts;}
 bool unlockTech(unsigned k){
  if(scene!=Scene::Lab||!canResearch(k))return false;
  permanent.coins-=technologies[k].coins;permanent.parts-=technologies[k].parts;permanent.tech|=uint8_t(1u<<k);return true;
 }
 void openLab(){if(scene==Scene::Workshop||scene==Scene::Research)scene=Scene::Lab;}
 void openWorkshop(){if(scene==Scene::Harbor||scene==Scene::Lab)scene=Scene::Workshop;}
 void openDrone(){if(scene==Scene::Harbor)scene=Scene::Drone;}
 bool validDestination(uint32_t dest)const{return dest&&hasBeacon(dest)&&dest<=permanent.beacon;}
 bool upgradeDrone(){if(scene!=Scene::Drone||permanent.mission.active||permanent.rewardReady||!permanent.beacon||permanent.droneLevel>=2)return false;
  auto n=permanent.droneLevel+1;unsigned coins=100*n,parts=3*n;
  if(permanent.coins<coins||permanent.parts<parts)return false;
  permanent.coins-=coins;permanent.parts-=parts;++permanent.droneLevel;return true;
 }
 bool moduleUpgraded(unsigned k)const{return k<4&&(permanent.droneModules&(1u<<k));}
 static constexpr int moduleCoins=180,moduleParts=8;
 bool upgradeModule(unsigned k){
  if(scene!=Scene::Drone||k>=4||moduleUpgraded(k)||!permanent.beacon||permanent.mission.active||permanent.rewardReady||permanent.coins<moduleCoins||permanent.parts<moduleParts)return false;
  permanent.coins-=moduleCoins;permanent.parts-=moduleParts;permanent.droneModules|=uint8_t(1u<<k);return true;
 }
 unsigned recommendedModuleOmit(Mission m)const{
  std::array<int,4> score{};for(int i=0;i<8;i++)++score[obstacleAt(m,i)];
  for(unsigned i=0;i<4;i++)if(moduleUpgraded(i))--score[i];
  return unsigned(std::min_element(score.begin(),score.end())-score.begin());
 }
 Mission planMission(int mode,int duration,int excluded,uint32_t dest)const{
  Mission m{};m.active=true;m.mode=mode;m.duration=duration;m.excluded=excluded;m.known=permanent.speciesSeen&7;
  m.epoch=permanent.epoch;m.region=dest;m.serial=permanent.serial+1;m.started=m.clockAnchor=now;
  m.seed=mix(permanent.seed^mix(m.epoch)^mix(m.region)^mix(m.serial));
  m.rules=2;m.backup=moduleUpgraded(excluded);m.level=permanent.droneLevel;m.biome=generate(permanent,dest).biome;return m;
 }
 bool dispatch(int mode,int duration,int excluded,uint32_t dest=0){
  if(!dest)dest=permanent.beacon;
  if(scene!=Scene::Drone||!validDestination(dest)||permanent.mission.active||permanent.rewardReady||!validClock(now)||mode<0||mode>1||duration<0||duration>2||excluded<0||excluded>3||(!mode&&!(permanent.speciesSeen&7))||permanent.serial==0xffffffffu)return false;
  permanent.mission=planMission(mode,duration,excluded,dest);permanent.serial=permanent.mission.serial;return true;
 }
 void observeClock(uint64_t t){now=t;observeMission(permanent.mission,t);}
 bool settle(bool force=false){auto& m=permanent.mission;if(!m.active||(!force&&!finished(m,now)))return false;permanent.pending=simulate(m,now);permanent.rewardReady=true;m=Mission{};return true;}
 bool claim(){if(scene!=Scene::Drone||!permanent.rewardReady)return false;for(int k=0;k<3;k++)for(int n=0;n<permanent.pending.fish[k];n++)deposit(k);permanent.parts=uint16_t(std::min<int>(999,permanent.parts+permanent.pending.parts));permanent.pending=Reward{};permanent.rewardReady=false;return true;}
 int hazardCost(int p)const{return std::max(0,hazard(map,p)+tideDrag(map,p,tide(permanent))-int(permanent.gear[3])-int(hasTech(PressureMesh)));}
 int reserveFor(int cell,int movementCost)const{
  if(region==anchor&&cell==ENTRY)return 0;
  uint64_t n=uint64_t(region-anchor)*W*movementCost+1;
  int p=cell;
  while(p/W!=4){p+=p/W<4?W:-W;n+=movementCost+hazardCost(p);}
  n+=uint64_t(p%W)*movementCost;
  return int(std::min<uint64_t>(0x7fffffffULL,n));
 }
 int reserve()const{return scene==Scene::Dive?reserveFor(pos,cost()):0;}
 int captureCost(int k)const{return (k==3?25:12)-3*permanent.gear[1]-2*hasTech(BubbleLens);}
 int predictedCapture(int k,int level=0,int need=0)const{
  if(!need)need=requiredBubble(k);
  int nextCost=3-permanent.gear[0]+(cargo+1)/2+stars+(k==3);
  return air-captureCost(k)-std::max(0,level-need)*6-reserveFor(pos,nextCost)-(1+stars+(k==3)+hazardCost(pos));
 }
 void openJournal(){if(scene==Scene::Harbor)scene=Scene::Journal;}
 void openChart(){if(scene==Scene::Harbor||scene==Scene::Journal||scene==Scene::Research)scene=Scene::Chart;}
 bool chartRegion(uint32_t index,Region& out)const{if(index>permanent.epochBest)return false;out=generate(permanent,index);return true;}
 void tap(int cell){
  if(scene!=Scene::Dive||returning||cell<0||cell>=N||map.solid[cell]||(cell==ENTRY&&region==anchor&&pos==ENTRY))return;
  if(beginBubble(cell)){releaseBubble(0);return;}
  cancelBubble();targetFish=-1;riskId=-1;riskyFish=-1;riskConfirmed=false;smallBubble=false;target=cell;
 }
 void goHome(){if(scene==Scene::Dive){returning=true;target=-1;targetFish=-1;riskId=-1;riskyFish=-1;riskConfirmed=false;cancelBubble();smallBubble=false;}}
 void next(){if(scene==Scene::Skills&&skillsFrom!=Scene::Harbor){scene=skillsFrom;return;}if(scene==Scene::Result||scene==Scene::Menu||scene==Scene::Fishing||scene==Scene::Drone||scene==Scene::Workshop||scene==Scene::Journal||scene==Scene::Chart||scene==Scene::Research||scene==Scene::Lab||scene==Scene::Goals||scene==Scene::Skills){scene=Scene::Harbor;fs=fish2::Session{};}}
 void openMenu(){if(scene==Scene::Harbor)scene=Scene::Menu;}
 bool chooseExcluded(int k){if(scene!=Scene::Menu||k<0||k>3||(!permanent.research&&k!=3))return false;permanent.excluded=uint8_t(k);if(permanent.signature==k)for(int j=0;j<4;j++)if(j!=k){permanent.signature=uint8_t(j);break;}return true;}
 void credit(uint64_t n){permanent.coins=sk::addSat(permanent.coins,n);}
 // ---- スキルツリー・星の記憶（skilltree.hpp）。効果の合算 skillFx は 買った段と星の記憶が変わった時だけ作り直す
 mutable sk::Fx fxC;mutable uint64_t fxK=0;mutable bool fxOk=false;
 const sk::Fx& skillFx()const{uint64_t k=1469598103934665603ULL;for(auto v:permanent.tree)k=(k^v)*1099511628211ULL;k=(k^permanent.memories)*1099511628211ULL;
  if(!fxOk||k!=fxK){fxC=sk::computeFx(permanent.tree);fxK=k;fxOk=true;}return fxC;}
 double costumeSell()const{return permanent.costumeWorn==0?1.05:permanent.costumeWorn==7?1.08:1.0;}   // 核の光のスーツ（D8）: 売値 +8%／ 衣装の特典（白鳥丸の船長服: 売値 +5%）
 double sellMul()const{return sk::sellMulOf(skillFx(),permanent.memories)*skillFx().biomeMul*costumeSell();}   // 売値の倍率 = マス（売値・バイオームの恵み）× 星の記憶 × 衣装
 // 売って得たお金（base × 売値の倍率）。この海の稼ぎにも数える（海のリセットで星の記憶になる）。戻りは入ったお金
 uint64_t earn(uint64_t base,int kind=-1){double m=sellMul()*double(skillFx().herd);   // 潜水: 皿 1 つ（画面の魚 1 匹）は herd 匹ぶん
 if(kind==3)m*=skillFx().starPriceMul;uint64_t v=sk::satU64(double(base)*m+1e-6);creditEarned(v);return v;}
 void creditEarned(uint64_t v){credit(v);permanent.seaEarned=sk::addSat(permanent.seaEarned,v);}
 DunGrant dunGrant{};int dunGrantId=-1;   // 直前の潜水で受け取ったダンジョンの報酬（結果の画面が出す。宝が無ければ dunGrantId=-1）
 uint32_t lastMemGain=0,lastMemTotal=0;bool lastReset=false;
 uint32_t predictMemory()const{return sk::memoryGain(permanent.seaEarned,false,skillFx().memGain);}   // いまの稼ぎで海をリセットしたら得る星の記憶
 // スキルツリーの画面（港・釣りから）。focus=最初に見せるマス（釣りの「強化」は釣りの枝へ）
 sk::Ctx skCtx()const{return sk::Ctx{permanent.memories,permanent.biomesSeen,permanent.blueprints};}
 void openSkills(int focus=-1){if(scene==Scene::Harbor||(scene==Scene::Fishing&&fishIdle())){skillsFrom=scene;scene=Scene::Skills;treeFocus=focus;}}
 int nodeLevel(int i)const{return sk::level(permanent.tree,i);}
 bool nodeVisible(int i)const{return sk::visible(permanent.tree,skCtx(),i);}
 uint64_t nodePrice(int i)const{return sk::priceOf(i,nodeLevel(i));}   // 次の段の値段
 Need nodeNeed(int i)const{Need n;n.coins=nodePrice(i);const int st=sk::starStepOf(i);if(st>=0&&st<fish2::MaxLevel){n.mats=fish2::kStarNeed[st].mats;n.parts=fish2::kStarNeed[st].parts;}return n;}   // 星船の技術のマスだけ素材と部品も要る
 bool canBuyNode(int i)const{
  if(!sk::canBuy(permanent.tree,skCtx(),i,permanent.coins))return false;const Need n=nodeNeed(i);
  if(permanent.parts<n.parts)return false;for(int k=0;k<4;k++)if(permanent.mats[size_t(k)]<n.mats[size_t(k)])return false;return true;
 }
 bool buyNode(int i){
  if(scene!=Scene::Skills||!canBuyNode(i))return false;const Need n=nodeNeed(i);auto&p=permanent;
  p.coins-=n.coins;p.parts=uint16_t(p.parts-n.parts);for(int k=0;k<4;k++)p.mats[size_t(k)]=uint16_t(p.mats[size_t(k)]-n.mats[size_t(k)]);
  ++p.tree[size_t(i)];if(sk::def(i).eff==sk::E_FSTAR&&sk::def(i).arg==2&&validClock(now))p.fishSeenAt=now;   // ウキの群れ（星船の技術 段 2）を買った時刻から数える
  lastBuy=i;++buyCount;return true;
 }
 fish2::Bonus fishBonusNow()const{   // 釣りの Bonus = 外から足す fishBonus + スキル・星の記憶
  const auto&f=skillFx();fish2::Bonus b=fishBonus;
  b.herd=f.herd;b.radius+=f.fish.radius;b.cap+=f.fish.cap;b.depth+=f.fish.depth;b.slip+=f.fish.slip;b.comboStep+=f.fish.comboStep;b.comboWindow+=f.fish.comboWindow;b.sellPermille+=f.fish.sellPermille;b.chestPermille+=f.fish.chestPermille;b.rarePermille+=f.fish.rarePermille;
  b.yieldPermille=fish2::mulPermille(fishBonus.yieldPermille,sk::satU64(1000.0*sk::yieldMulOf(f,permanent.memories)));for(int l=0;l<fish2::LayerCount;l++)b.layer[size_t(l)]=uint16_t(b.layer[size_t(l)]+f.fish.layer[size_t(l)]);return b;
 }
 void deposit(int k,bool high=false,bool baseSpecies=true){permanent.discovered|=uint8_t(1u<<k);if(baseSpecies)permanent.speciesSeen|=speciesBit(k);if(permanent.stock[k]<999){++permanent.stock[k];if(high)++permanent.premium[k];}else earn(uint64_t(price(k)+(high?price(k)/2:0)),k);}
 void depositSpecialty(int s,bool high){
  auto k=specialties[s].family;permanent.discovered|=uint8_t(1u<<k);
  if(permanent.specialtyStock[s]<999){++permanent.specialtyStock[s];if(high)++permanent.specialtyPremium[s];}
  else earn(uint64_t(specialties[s].price+(high?specialties[s].price/2:0)));
 }
 bool specialtyOn(int s)const{return s>=0&&s<SpecialtyCount&&(permanent.specialtyEnabled&(1u<<s));}
 bool toggleSpecialty(int s){if(scene!=Scene::Menu||s<0||s>=SpecialtyCount)return false;permanent.specialtyEnabled^=uint8_t(1u<<s);return true;}
 int specialtyPrice(int s,bool featured){
  int p=specialties[s].price,v=p;
  if(permanent.specialtyPremium[s]){--permanent.specialtyPremium[s];v+=p/2;}
  --permanent.specialtyStock[s];return v+(featured?p/5+(hasTech(MenuLens)?p/10:0):0);
 }
 bool marketSpecialty(int s){if(scene!=Scene::Menu||s<0||s>=SpecialtyCount||!permanent.specialtyStock[s])return false;earn(uint64_t(specialtyPrice(s,false)));return true;}
 bool chooseSignature(int k){if(scene!=Scene::Menu||k<0||k>3||k==permanent.excluded||(k==3&&!permanent.research))return false;permanent.signature=uint8_t(k);return true;}
 int requestReward()const{return 12+8*hasTech(RequestLink);}   // 基準
 uint64_t requestRewardNow()const{return sk::satU64(double(requestReward())*skillFx().requestMul*sellMul()+1e-6);}   // 実際の礼金（スキル・星の記憶・段の恩恵が掛かる）
 int demand(int k)const{return 1+int(mix(permanent.seed^mix(permanent.epoch)^mix(permanent.day)^mix(k+400))%3)+(k==permanent.signature);}
 int takePrice(int k,bool featured){int p=price(k);if(permanent.premium[k]){--permanent.premium[k];p+=price(k)/2;}--permanent.stock[k];return p+(featured?price(k)/5+(hasTech(MenuLens)?price(k)/10:0):0);}
 bool market(int k){if(scene!=Scene::Menu||k<0||k>3||!permanent.stock[k]||(k==3&&!permanent.research))return false;earn(uint64_t(takePrice(k,false)),k);return true;}
 // ---- 釣り（F1）。芯の決まりは fishing2.hpp。ここは画面の持ち主（お金・図鑑・泡やの在庫・保存）との結び付き
 // 効果は fish2::effects の 1 か所（道具の段 + fishBonus）。fishBonus・fishEnv は外から足す口（スキル・海の残り・宝箱。F2 以降）
 void openFishing(){if(scene==Scene::Harbor){scene=Scene::Fishing;fs=fish2::Session{};fishShown=false;lastFishCleared=false;ensureSea();fishAwayAccrue(false);}}
 fish2::Levels fishLevels()const{return skillFx().fishLv;}   // 釣りの 4 本の枝の段 = ツリーの釣りの枝で買った数
 fish2::Effects fishEffects()const{return fish2::effects(fishLevels(),fishBonusNow());}
 // ---- この海の魚の残り。総数はその海のシードとバイオームの層（4 層ぶんの行）で決まり、海が替わる（epoch が進む）と引き直す。保存は fishSeaEpoch が合っているときだけ使う
 uint32_t fishSeaTotalOf(const Campaign&c)const{uint8_t rows[4];const uint64_t ss=seaSeedOf(c);for(int l=0;l<4;l++)rows[l]=uint8_t(dive3::biomeRow(ss,l)%5);return fish2::seaTotal(rows,ss);}
 void ensureSea(){auto&p=permanent;if(p.fishSeaEpoch!=p.epoch){p.fishSeaEpoch=p.epoch;p.fishSeaTotal=fishSeaTotalOf(p);p.fishSeaLeft=p.fishSeaTotal;p.fishSeaCleared=0;}}
 uint32_t fishSeaTotal()const{return permanent.fishSeaEpoch==permanent.epoch?permanent.fishSeaTotal:fishSeaTotalOf(permanent);}
 uint32_t fishSeaLeft()const{return permanent.fishSeaEpoch==permanent.epoch?permanent.fishSeaLeft:fishSeaTotalOf(permanent);}
 // 天気（7 日目=嵐・潮の晴れ/霧/風雨）と夜（機器の時計の日本時間 19:00〜5:00。時計が合っていなければ昼）
 int fishWeather()const{return fish2::weatherOfDay(permanent.day,int(tide(permanent)));}
 bool fishNight()const{return validClock(now)&&fish2::nightOfMinute(int(((now+9*3600)/60)%1440));}
 void refreshFishEnv(){fishEnv=fish2::makeEnv(skillFx().fishLv.bait,fishWeather(),fishNight(),fishSeaLeft());const auto&f=skillFx().fish;fishEnv.chestPermille+=f.chestPermille;fishEnv.rarePermille+=f.rarePermille;}
 uint8_t fishLevelOf(int branch)const{const auto&l=skillFx().fishLv;return branch==3?l.star:branch==2?l.bait:branch==1?l.market:l.line;}   // 釣りの枝ごとの段（0 糸と針・1 市場・2 寄せ餌・3 星船の技術）
 bool fishIdle()const{return fs.phase==fish2::Phase::Ready||fs.phase==fish2::Phase::Done;}
 bool castLine(){
  if(scene!=Scene::Fishing||!fishIdle())return false;
  uint64_t seed=mix(permanent.seed^mix(permanent.epoch)^mix(permanent.day)^mix(++fishingRoll)^mix(permanent.fishCaught+0x77));
  ensureSea();refreshFishEnv();fs.start(seed,fishLevels(),fishBonusNow(),fishEnv);lastFishCleared=false;return true;
 }
 // 50ms ごと。dir=-1 左・0・1 右（落とす・引き上げの間の寄せ）。終わった瞬間に結果をお金・図鑑・在庫へ入れる（1 回だけ）
 void fishTick(int dir){
  if(scene!=Scene::Fishing)return;
  fs.step(dir);
  if(fs.phase==fish2::Phase::Done&&!fs.settled)settleFishing();
 }
 bool fishTap(){return scene==Scene::Fishing&&fs.tap();}
 void settleFishing(){
  fs.settled=true;const auto&r=fs.result;auto add=[](uint64_t a,uint64_t b){return a>~b?~uint64_t(0):a+b;};
  permanent.fishEarned=add(permanent.fishEarned,r.coins);permanent.fishCaught=add(permanent.fishCaught,uint64_t(r.catches)+r.swarm+r.herd);
  lastFishNew=r.speciesMask&SpeciesMask&~permanent.speciesSeen;permanent.speciesSeen|=r.speciesMask&SpeciesMask;
  for(int k=0;k<4;k++)for(int n=0;n<std::min<int>(r.byKind[k],3);n++)deposit(k,false,false);   // 泡やの在庫へは 1 投で種類ごとに 3 皿まで（店の釣り合いを崩さない）
  creditEarned(r.coins);lastFish=r;   // 釣りで稼いだお金は 1 つの財布（所持金）へ。スキルツリーのマスを買うお金になる
  ensureSea();auto&p=permanent;p.fishSeaLeft=p.fishSeaLeft>r.fish?uint32_t(p.fishSeaLeft-r.fish):0;   // 海の残りから釣った魚を引く（宝箱は引かない）
  auto addMat=[](uint16_t&m,uint32_t n){m=uint16_t(std::min<uint32_t>(fish2::MatMax,m+n));};
  for(int k=0;k<4;k++)addMat(p.mats[size_t(k)],r.mats[size_t(k)]);p.parts=uint16_t(std::min<int>(999,int(p.parts)+r.parts));
  awardCleared();
 }
 // 釣り尽くした（その海で 1 回）: 記録と報酬（素材の束・部品・称号）。釣りでもウキの群れでも同じ道
 void awardCleared(){
  auto&p=permanent;auto addMat=[](uint16_t&m,uint32_t n){m=uint16_t(std::min<uint32_t>(fish2::MatMax,m+n));};
  if(p.fishSeaLeft==0&&!p.fishSeaCleared){
   p.fishSeaCleared=1;p.fishSeasCleared=uint16_t(std::min<int>(65535,int(p.fishSeasCleared)+1));p.fishTitles|=1;
   auto rw=fish2::clearReward(int(p.fishSeasCleared)-1);for(int k=0;k<4;k++)addMat(p.mats[size_t(k)],rw.mats[size_t(k)]);p.parts=uint16_t(std::min<int>(999,int(p.parts)+rw.parts));lastFishCleared=true;
  }
 }
 // ---- ウキの群れの放置の釣果（星船の技術 段 2〜）。港に戻った時（diveReturn）と釣りを開いた時に呼ぶ。
 // 機器の時計があれば最後に数えた時刻との差（上限 8 時間・120 秒ごとに 1 回）、無ければ潜水から戻った時に 15 分ぶんだけ。海の残りはすぐ減り、お金は受け取った時に入る
 void fishAwayAccrue(bool diveReturn){
  auto&p=permanent;const bool clock=validClock(now);
  if(skillFx().fishLv.star<2){if(clock)p.fishSeenAt=now;return;}   // ウキを持つ前は時刻だけ進める（買った瞬間に過去の分が入らない）
  uint64_t sec=0;
  if(clock){if(p.fishSeenAt==0||p.fishSeenAt>now){p.fishSeenAt=now;return;}sec=now-p.fishSeenAt;}
  else if(diveReturn)sec=fish2::DiveAwaySec;
  else return;
  ensureSea();const auto e=fishEffects();const auto a=fish2::awayCatch(skillFx().fishLv.star,sec,p.fishSeaLeft,e.sellPermille,e.yieldPermille,uint32_t(std::min(1e9,1000.0*skillFx().awayMul)));
  if(clock)p.fishSeenAt=a.capped?now:p.fishSeenAt+a.usedSec;
  if(!a.fish&&!a.coins)return;
  p.fishSeaLeft=uint32_t(p.fishSeaLeft-std::min<uint64_t>(p.fishSeaLeft,a.fish));
  p.fishAwayFish=uint32_t(std::min<uint64_t>(0xffffffffu,uint64_t(p.fishAwayFish)+a.fish));p.fishAwayCoins=p.fishAwayCoins>~a.coins?~uint64_t(0):p.fishAwayCoins+a.coins;
  awardCleared();
 }
 bool awayPending()const{return permanent.fishAwayFish>0||permanent.fishAwayCoins>0;}
 // 留守の間の釣果を受け取る（釣りの画面）。お金・釣った数の累計へ
 bool collectAway(){
  if(scene!=Scene::Fishing||!fishIdle()||!awayPending())return false;auto&p=permanent;
  auto add=[](uint64_t a,uint64_t b){return a>~b?~uint64_t(0):a+b;};
  creditEarned(p.fishAwayCoins);p.fishEarned=add(p.fishEarned,p.fishAwayCoins);p.fishCaught=add(p.fishCaught,p.fishAwayFish);
  lastAwayFish=p.fishAwayFish;lastAwayCoins=p.fishAwayCoins;p.fishAwayFish=0;p.fishAwayCoins=0;return true;
 }

 void sellHaul(){
  const uint64_t before=permanent.coins;
  newSpecies=speciesHaul&~permanent.speciesSeen;
  permanent.speciesSeen|=speciesHaul;
  for(int k=0;k<4;k++)for(int n=0;n<haul[k];n++){bool high=n<premiumHaul[k];if(k==3&&!permanent.research){permanent.research=true;permanent.discovered|=8;analyzed=true;}else deposit(k,high,false);}
  for(int s=0;s<SpecialtyCount;s++)for(int n=0;n<specialtyHaul[s];n++)depositSpecialty(s,n<specialtyHigh[s]);
  int seats=6+permanent.reputation/10+skillFx().seats;
  for(int offset=0;offset<4;offset++){int k=(permanent.signature+offset)%4;if(k==permanent.excluded||(k==3&&!permanent.research))continue;
   int quota=std::min(seats,demand(k));
   for(int s=0;s<SpecialtyCount;s++)if(specialties[s].family==k&&specialtyOn(s)){
    int n=std::min(quota,int(permanent.specialtyStock[s]));for(int i=0;i<n;i++)earn(uint64_t(specialtyPrice(s,k==permanent.signature)));
    quota-=n;seats-=n;specialtySold[s]=uint8_t(n);sold[k]+=uint8_t(n);
   }
   int n=std::min(quota,int(permanent.stock[k]));for(int i=0;i<n;i++)earn(uint64_t(takePrice(k,k==permanent.signature)),k);
   seats-=n;sold[k]+=uint8_t(n);}
  if(sold[permanent.request]){earn(sk::satU64(double(requestReward())*skillFx().requestMul));requestDone=true;permanent.request=uint8_t((permanent.request+1)%3);}
  lastValue=permanent.coins-before;
  int served=0;for(auto n:sold)served+=n;if(served>=3&&permanent.reputation<30)++permanent.reputation;
 }
 struct SalesForecast{std::array<uint8_t,4> sold{};std::array<uint8_t,SpecialtyCount> specialty{};uint64_t coins=0;};
 SalesForecast forecast()const{Game copy(permanent);copy.sellHaul();return {copy.sold,copy.specialtySold,copy.lastValue};}
 struct SectorScan{unsigned unknown=0,star=0,rare=0;bool rareKnown=false;};
 SectorScan scan(const Region&r)const{SectorScan s;uint64_t unknown=0;for(auto f:r.fish){if(!(permanent.speciesSeen&speciesBit(f.speciesId)))unknown|=speciesBit(f.speciesId);s.star+=f.kind==3;}s.unknown=bitCount(unknown);s.rare=r.fish[FishCount-1].speciesId;s.rareKnown=permanent.speciesSeen&speciesBit(s.rare);return s;}
 void finish(bool lost){
  if(scene!=Scene::Dive)return;
  lastValue=0;lastReset=false;lastMemGain=0;lastCatch=lost?0:sk::mulSat(uint64_t(cargo),skillFx().herd);   // 潜水の「○匹」: 画面の魚 cargo 匹 × 群れ倍率
  if(!lost){coastalParts=farthest<3&&cargo>=3?1:0;permanent.parts=uint16_t(std::min(999,int(permanent.parts)+coastalParts));sellHaul();const uint64_t before=permanent.coins;earn(sk::satU64(double(facilityCoins)*skillFx().treasureMul));lastValue=sk::addSat(lastValue,permanent.coins-before);permanent.parts=uint16_t(std::min(999,int(permanent.parts)+facilityParts));newRecords=recordHaul&~permanent.records;permanent.records|=newRecords;newRelics=relicHaul&~permanent.relics;permanent.relics|=newRelics;for(int i=0;i<3;i++)if(newRecords&(1u<<i))permanent.parts=uint16_t(std::min(999,int(permanent.parts)+2+i));permanent.beacon=anchor;permanent.best=std::max(permanent.best,farthest);permanent.epochBest=std::max(permanent.epochBest,farthest);permanent.biomesSeen|=visited;}
  permanent.fished=0;fishAwayAccrue(true);   // 潜水から戻った（海が替わる前）: ウキの群れの留守の釣果
  if(lost||permanent.day==7){settle(true);
   lastMemGain=sk::memoryGain(permanent.seaEarned,lost,skillFx().memGain);permanent.memories=std::min(sk::MemoryMax,permanent.memories+lastMemGain);lastMemTotal=permanent.memories;lastReset=true;   // 星の記憶（転生）: その海の稼ぎの対数。Lost は半分
   permanent.seaEarned=0;++permanent.seasDone;
   permanent.epoch++;permanent.day=1;permanent.beacon=0;permanent.epochBest=0;permanent.worldVersion=4;permanent.seaVisited=permanent.seaStars=0;permanent.seaLamps=permanent.seaStart=0;permanent.dunEntered=0;permanent.dunLooted=0;outcome=lost?End::Lost:End::Storm;}else{permanent.day++;outcome=End::Returned;resumeMission(permanent.mission,now);}
  scene=Scene::Result;returning=false;cancelBubble();targetFish=-1;riskId=-1;
 }
 void tick(){
  if(scene!=Scene::Dive)return;bubble=-1;
  if(returning&&region==anchor&&pos==ENTRY){finish(false);return;}
  const int before=cost();bool moved=false;
  if(returning&&pos==ENTRY&&region>anchor){--region;map=generate(permanent,region);visited|=biomeMask(map);pos=EXIT;moved=true;}
  else if(!returning&&target==EXIT&&pos==EXIT&&region<0xffffffffu){++region;farthest=std::max(farthest,region);map=generate(permanent,region);visited|=biomeMask(map);pos=ENTRY;target=-1;moved=true;}
  else if(!returning&&target==ENTRY&&pos==ENTRY&&region>anchor){--region;map=generate(permanent,region);visited|=biomeMask(map);pos=EXIT;target=-1;moved=true;}
  else{
   int aim=returning?ENTRY:target;
   if(aim>=0&&aim!=pos){int p=returning?(pos/W==4?pos-1:pos+(pos/W<4?W:-W)):nextStep(map,pos,aim);if(p>=0){pos=p;moved=true;}}
   if(!returning&&target==pos&&target!=EXIT&&!(target==ENTRY&&region>anchor)){
    if(hasBeacon(region)&&pos==BeaconCell){if(region>anchor)anchor=region;refillAir();}
    if(pos==RecordCell&&recordAvailable())recordHaul|=uint8_t(1u<<recordId(region));
    if(pos==map.facilityCell)collectFacility();
    int i=targetFish;
    if(present(i)&&map.fish[i].cell==pos&&cargo<capacity()){
     int k=map.fish[i].kind;int need=fishSize(i);int capture=captureCost(k)+std::max(0,bubbleLevel-need)*6;
     if(predictedCapture(k,bubbleLevel,need)<0&&!riskConfirmed){riskyFish=pos;riskId=i;}
     else if(air>capture){air-=capture;caught[cargo]={region,uint8_t(i)};cargo++;int sp=specialtyFor(map.fish[i].speciesId);if(sp>=0&&specialties[sp].family==k){++specialtyHaul[sp];if(preciseBubble)++specialtyHigh[sp];value+=specialties[sp].price;}else{++haul[k];if(preciseBubble)++premiumHaul[k];value+=price(k);}speciesHaul|=speciesBit(map.fish[i].speciesId);stars+=(k==3);bubble=pos;riskId=-1;riskyFish=-1;}
    }target=-1;targetFish=-1;riskConfirmed=false;
   }
   if(!returning&&target==EXIT&&pos==EXIT&&region==0xffffffffu)target=-1;
  }
  air-=(moved?before:1+stars)+hazardCost(pos);
  if(air<=0){air=0;finish(true);return;}
  if(returning&&region==anchor&&pos==ENTRY)finish(false);
  else swim();
 }
};
}
