// 新しい潜水の「景色」: 床と天井の飾り・遠景の影（視差）・光の筋・漂う粒・遠くの群れ・暗がりの気配。
// 決まり（当たり・魚・空気）には一切かかわらない見た目だけの層。置き場所は海底（seabed.hpp）と整数のハッシュから決まり、同じ海なら毎回同じ景色になる。
// dive3_view.h の中から読み込む（px・rect・spr・Ref・col() を使う）。Arduino・M5 に依存しない（firmware と host の見本で同じコード）。
// 計算量の考え方（ESP32-S3）: 半透明の重ねは粒（数十点）だけ。遠景は 4px 幅の柱の塗り（1 画面ぶん以下の書き込み）・光の筋と暗がりは Bayer の網目の書き込みだけ（画素を読まない）。
#pragma once
namespace v3 {
// ---- 整数のハッシュ（見た目だけに使う）
inline uint32_t sh2(uint32_t a,uint32_t b){uint32_t h=a*73856093u^b*19349663u;h^=h>>13;h*=0x5bd1e995u;h^=h>>15;return h;}
inline int fdiv(int a,int b){int q=a/b;return (a%b!=0&&((a<0)!=(b<0)))?q-1:q;}
inline int pmod(int a,int b){int m=a%b;return m<0?m+b:m;}
inline float pmodf(float a,float b){float m=std::fmod(a,b);return m<0?m+b:m;}
inline uint16_t C_P2(){return rgb565(0x8A,0x6B,0xE8);}   // 古代光の紫（ART の P2）
// ---- 飾りの表。layers: 置く層のビット（1 浅場・2 中層・4 深場・8 星船の域）。place: 0 床・1 天井。glow: 暗がりでも光る（暗さの後に描く）。halo: 光のにじみの半径（0=無し）
struct DecoDef{const char*name;uint16_t layers;uint8_t place,glow,weight,halo;float fps;};   // layers の 128 は D4・D5 が共有・256 は D6（lib_）・512 は D7（tw_）・1024 は D8（co_）。ダンジョンの飾りは dunPick の表で選ぶので、印は目安（自然の層 1〜8 の選びには使わない）
static const DecoDef kDeco[]={
 // 浅場: 珊瑚・磯巾着・貝・ヒトデ・海草・小石
 {"d_coral_p",1,0,0,3,0,0},{"d_coral_o",1,0,0,3,0,0},{"d_coral_r",1,0,0,3,0,0},{"d_fan",3,0,0,2,0,0},{"d_mound",1,0,0,2,0,0},{"d_mound_y",1,0,0,2,0,0},
 {"d_anemone",3,0,0,3,0,3.5f},{"d_shell",3,0,0,2,0,0},{"d_starfish",1,0,0,2,0,0},{"d_grass",3,0,0,5,0,3},{"d_pebble0",1,0,0,3,0,0},
 // 中層: 昆布・海綿・魚の骨・樽・錨・壺・貝の群れ
 {"d_kelp",2,0,0,5,0,3},{"d_kelp_s",3,0,0,4,0,3},{"d_sponge",2,0,0,2,0,0},{"d_fishbone",6,0,0,1,0,0},{"d_barrel",2,0,0,1,0,0},{"d_anchor",2,0,0,1,0,0},{"d_amphora",2,0,0,1,0,0},
 {"d_mussel",6,0,0,3,0,0},{"d_pebble1",2,0,0,3,0,0},{"d_grass_b",6,0,0,3,0,3},
 // 深場: 結晶・光る茸と苔・肋骨・熱水の噴き出し・管の虫
 {"d_crystal_t",4,0,1,3,9,0},{"d_crystal_p",12,0,1,3,8,0},{"d_crystal_s",12,0,1,3,0,0},{"d_shroom",4,0,1,3,7,1.6f},{"d_moss_t",4,0,1,7,0,2},{"d_moss_p",12,0,1,5,0,2},
 {"d_ribs",12,0,0,1,0,0},{"d_vent",4,0,0,2,0,5.5f},{"d_tubeworm",4,0,0,3,0,3.5f},{"d_pebble2",4,0,0,3,0,0},
 // 星船の域: 外殻の破片・火花の出る管・光る六角・アンテナ
 {"d_shard",8,0,0,4,0,0},{"d_conduit",8,0,1,2,0,7},{"d_hexnode",8,0,1,3,8,2.4f},{"d_antenna",8,0,0,2,0,1.4f},{"d_pebble3",8,0,0,3,0,0},
 // 天井: つらら石・垂れる藻・光る苔の房・垂れた管
 {"c_stal0",1,1,0,3,0,0},{"c_stal0s",1,1,0,3,0,0},{"c_stal1",2,1,0,3,0,0},{"c_stal1s",2,1,0,3,0,0},{"c_stal2",4,1,0,3,0,0},{"c_stal2s",4,1,0,3,0,0},
 {"c_vine",3,1,0,3,0,3},{"c_vine_s",3,1,0,3,0,3},{"c_fringe_t",4,1,1,5,0,2.2f},{"c_fringe_p",12,1,1,4,0,2.2f},{"c_cable",8,1,0,4,0,1.2f},
 // バイオームの小さな飾り（biomes の組み合わせ表 kBioFloor・kBioCeil で選ぶ。layers は単独の地図の予備）
 {"d_lamp",1,0,1,2,7,2.f},{"d_window",1,0,0,2,0,0},{"d_hull",2,0,0,2,0,0},{"d_magnet",2,0,0,2,0,0},{"d_pipe",2,0,0,2,0,0},{"d_gear",2,0,0,1,0,0},{"d_ice",2,0,0,3,0,0},
 {"d_slag",8,0,1,2,6,3.f},{"d_chrono",8,0,1,2,9,3.f},{"d_corepil",8,0,1,2,11,4.f},{"d_nano",4,0,0,3,0,1.2f},
 {"c_pipe",2,1,0,3,0,0},{"c_icicle",2,1,0,3,0,0},
 // 遺棄船の船内（layers の 16。部屋ごとの組み合わせは kShipFloor・kShipCeil）: 木箱・網・ロープ・浮き輪・書類・割れた電球・ドラム缶・工具・椅子・瓶／鎖・錆のつらら・割れた吊り灯・非常灯・垂れた配線
 {"sp_crate",16,0,0,3,0,0},{"sp_crate_b",16,0,0,3,0,0},{"sp_crate_o",16,0,0,2,0,0},{"sp_net",16,0,0,2,0,0},{"sp_rope",16,0,0,2,0,0},{"sp_buoy",16,0,0,2,0,0},{"sp_paper",16,0,0,2,0,1.1f},
 {"sp_bulb",16,0,0,2,0,0},{"sp_drum",16,0,0,2,0,0},{"sp_drum_r",16,0,0,2,0,0},{"sp_tool",16,0,0,2,0,0},{"sp_chair",16,0,0,2,0,0},{"sp_bottle",16,0,0,2,0,0},
 {"sc_chain",16,1,0,2,0,.9f},{"sc_rust",16,1,0,3,0,0},{"sc_rust_b",16,1,0,3,0,0},{"sc_lamp_x",16,1,0,2,0,.8f},{"sc_elamp",16,1,1,0,0,0},{"sc_wires",16,1,1,2,0,4.f},{"sp_lantern",16,0,1,0,0,0},
 // 鳴き洞（layers の 32。部屋ごとの組み合わせは kDunFloor・kDunCeil）: 石筍・鍾乳石・転がる岩・鉱石・トロッコ・角灯・つるはしと坑木・線路・樽・光る茸と水晶と苔／流れ石・坑道の灯り・縄・根・光る房
 {"cv_stag0",32,0,0,3,0,0},{"cv_stag1",32,0,0,3,0,0},{"cv_stag2",32,0,0,2,0,0},{"cv_boulder",32,0,0,3,0,0},{"cv_ore",32,0,0,2,0,0},{"cv_cart",32,0,0,2,0,0},{"cv_lantern",32,0,1,0,0,1.4f},{"cv_pick",32,0,0,2,0,0},
 {"cv_timber",32,0,0,2,0,0},{"cv_rail",32,0,0,3,0,0},{"cv_barrel",32,0,0,2,0,0},{"cv_shroom",32,0,1,3,7,1.6f},{"cv_crystal",32,0,1,3,9,0},{"cv_moss",32,0,1,4,0,2.f},
 {"cv_stal0",32,1,0,3,0,0},{"cv_stal1",32,1,0,3,0,0},{"cv_stal2",32,1,0,2,0,0},{"cv_drip",32,1,0,3,0,3.8f},{"cv_lamp",32,1,1,0,0,4.f},{"cv_rope",32,1,0,2,0,0},{"cv_roots",32,1,0,2,0,3.f},{"cv_fringe",32,1,1,3,0,2.2f},
 // 旧・海洋研究所（layers の 64）: 割れた水槽・フラスコ・椅子・実験台・書類・顕微鏡・ガラス片・試料箱・枯れた鉢・台車・警告板／蛍光灯・ダクト・水漏れ・配線の棚
 {"lb_tank",64,0,0,3,0,0},{"lb_flask",64,0,0,3,0,0},{"lb_chair",64,0,0,2,0,0},{"lb_desk",64,0,0,3,0,0},{"lb_files",64,0,0,2,0,0},{"lb_scope",64,0,0,2,0,0},{"lb_glass",64,0,0,3,0,0},{"lb_crate",64,0,0,2,0,0},
 {"lb_alga",64,0,0,2,0,0},{"lb_trolley",64,0,0,2,0,0},{"lb_sign",64,0,0,2,0,0},{"lb_light",64,1,1,0,0,1.1f},{"lb_duct",64,1,0,3,0,0},{"lb_drip",64,1,0,3,0,3.3f},{"lb_cabletray",64,1,0,3,0,1.4f},
 // 星船の格納庫（layers の 128）: 貨物・缶・台車・休止した整備ドローン・誘導灯・ジャッキ・ホース・整備口／投光パネル・導管・垂れる配線・天井クレーン・整備アーム
 {"hx_crate",128,0,0,3,0,0},{"hx_crate_b",128,0,0,3,0,0},{"hx_drum",128,0,0,2,0,0},{"hx_cart",128,0,0,2,0,0},{"hx_drone",128,0,0,2,0,0},{"hx_beacon",128,0,1,0,0,2.f},{"hx_jack",128,0,0,2,0,0},{"hx_hose",128,0,0,2,0,0},{"hx_hatch",128,0,1,2,6,0},
 {"hx_light",128,1,1,0,0,1.3f},{"hx_conduit",128,1,0,3,0,0},{"hx_cables",128,1,0,3,0,1.6f},{"hx_crane",128,1,0,2,0,1.2f},{"hx_arm",128,1,0,2,0,0},
 // 冬眠区画（layers の 128。D4 と同じ印。部屋ごとの組み合わせは表）: カプセル・割れたカプセル・診察台・モニタ・生体ゲル・霜・冷却材のタンク・医療台車／氷柱・冷却管・蛍光灯・滴り
 {"cy_capsule",128,0,1,3,8,1.4f},{"cy_capsule_b",128,0,0,2,0,0},{"cy_bed",128,0,0,2,0,0},{"cy_monitor",128,0,1,2,6,2.f},{"cy_gel",128,0,1,3,9,2.4f},{"cy_frost",128,0,0,3,0,0},{"cy_tank",128,0,0,2,0,0},{"cy_cart",128,0,0,2,0,0},
 {"cy_icicle",128,1,0,3,0,0},{"cy_icicle_s",128,1,0,4,0,0},{"cy_pipe",128,1,0,3,0,0},{"cy_light",128,1,1,0,0,2.f},{"cy_drip",128,1,0,3,0,3.f},
// 結晶の書庫（layers の 256。D6。部屋ごとの組み合わせは表）: 古い書架・倒れた書架・閲覧台・結晶の群・本の山・星図の球・椅子／結晶の吊り灯・吊りランタン・結晶の氷柱・根
{"lib_shelf",256,0,0,3,0,0},{"lib_shelf_b",256,0,0,2,0,0},{"lib_table",256,0,0,3,0,0},{"lib_crystal",256,0,1,3,10,0},{"lib_crystal_s",256,0,1,3,7,0},{"lib_books",256,0,0,3,0,0},{"lib_globe",256,0,0,1,0,0},{"lib_chair",256,0,0,2,0,0},
{"lib_chandelier",256,1,1,3,8,1.6f},{"lib_lantern",256,1,1,0,0,2.f},{"lib_stal",256,1,0,3,0,0},{"lib_roots",256,1,0,3,0,0},
// 落ちた軌道塔（layers の 512。D7）: 外れた装甲板・乗員席・ロッカー・居住区の棚・小さなタービン・配管・赤い警告灯・寝台／垂れるケーブル・蛍光灯・ダクト・梁
{"tw_panel",512,0,0,3,0,0},{"tw_seat",512,0,0,2,0,0},{"tw_locker",512,0,0,3,0,0},{"tw_cabinet",512,0,0,3,0,0},{"tw_turbine",512,0,0,3,0,6.f},{"tw_pipe",512,0,0,3,0,0},{"tw_beacon",512,0,1,0,0,2.f},{"tw_bed",512,0,0,2,0,0},
{"tw_cable",512,1,0,3,0,3.f},{"tw_light",512,1,1,0,0,1.5f},{"tw_duct",512,1,0,3,0,0},{"tw_strut",512,1,0,3,0,0},
// 核への回廊（layers の 1024。D8。脈打つ物は glow）: 脈打つポリプ・床を走る発光の血管・卵嚢・神経節・骨の棘・粘液だまり／垂れる触手・発光の房・滴り
{"co_polyp",1024,0,1,3,0,2.2f},{"co_vein",1024,0,1,3,0,2.f},{"co_egg",1024,0,1,3,7,1.6f},{"co_node",1024,0,1,0,0,2.4f},{"co_spine",1024,0,0,2,0,0},{"co_pool",1024,0,1,2,0,1.8f},
{"co_tendril",1024,1,0,3,0,3.f},{"co_glow",1024,1,1,0,0,2.f},{"co_drip",1024,1,0,3,0,3.5f},
};
constexpr int DECO_KINDS=int(sizeof(kDeco)/sizeof(kDeco[0]));
// ---- バイオームごとの飾りの組み合わせ（名前:重み）。床・天井。20 種を見分けられるよう、層が同じでも別の物を並べる（WORLD_PLAN 3 節）
static const char* const kBioFloor[20]={
 "d_shell:4,d_starfish:3,d_grass:5,d_pebble0:3,d_mound_y:2,d_anemone:2,d_coral_o:1",                                   // 入り江の砂地
 "d_kelp:9,d_kelp_s:6,d_grass:4,d_grass_b:3,d_pebble1:2,d_mussel:2",                                                  // コンブの森
 "d_coral_p:4,d_coral_o:4,d_coral_r:4,d_fan:3,d_mound:3,d_mound_y:2,d_anemone:3,d_starfish:2,d_sponge:2",              // 珊瑚の礁
 "d_lamp:3,d_window:4,d_barrel:2,d_amphora:2,d_anchor:1,d_pebble1:2,d_grass:2,d_shell:1",                              // 沈んだ港町
 "d_shard:3,d_hexnode:1,d_shell:3,d_starfish:3,d_anemone:3,d_pebble0:2,d_grass:3,d_mound_y:1",                         // 潮だまりの棚
 "d_hull:5,d_barrel:3,d_anchor:3,d_amphora:2,d_fishbone:2,d_mussel:3,d_pebble1:2,d_sponge:1",                          // 沈没船の墓場
 "d_shroom:4,d_crystal_s:2,d_moss_t:5,d_grass_b:2,d_tubeworm:1,d_sponge:1",                                           // 光る海
 "d_magnet:6,d_pebble2:3,d_shard:2,d_conduit:1,d_crystal_s:1,d_gear:1",                                               // 磁石の岩場
 "d_pipe:6,d_conduit:3,d_gear:2,d_barrel:1,d_pebble3:2",                                                              // 配管の海
 "d_ice:7,d_crystal_s:2,d_pebble0:2,d_sponge:1",                                                                      // 冷却材の氷原
 "d_vent:5,d_tubeworm:5,d_pebble2:3,d_slag:1",                                                                        // 熱水の海
 "d_ribs:4,d_fishbone:4,d_pebble2:2,d_moss_t:1",                                                                      // 骨の谷
 "d_crystal_t:4,d_crystal_p:5,d_crystal_s:4,d_pebble2:1",                                                             // 結晶の森
 "d_pebble2:3,d_moss_p:3,d_shard:2,d_antenna:1,d_chrono:1",                                                           // 重力の乱れ
 "d_nano:7,d_conduit:3,d_hexnode:2,d_gear:2,d_pebble3:1",                                                             // 機械の珊瑚
 "d_pebble2:3,d_tubeworm:3,d_moss_t:3,d_ribs:1,d_shroom:1",                                                           // 海溝
 "d_slag:7,d_shard:4,d_pebble3:3,d_conduit:1",                                                                        // 墜落痕
 "d_shard:3,d_antenna:3,d_hexnode:3,d_conduit:3,d_gear:1",                                                            // 星船の外殻
 "d_chrono:7,d_hexnode:3,d_crystal_p:1,d_moss_p:2",                                                                   // 時の淀み
 "d_corepil:5,d_hexnode:4,d_conduit:4,d_antenna:1",                                                                   // 星船の核
};
static const char* const kBioCeil[20]={
 "c_stal0s:2","c_vine:4,c_vine_s:3","c_vine_s:1","c_cable:2,c_vine_s:1","c_stal0:2",
 "c_vine:1,c_stal1s:2","c_fringe_t:6,c_fringe_p:2","c_stal1:2,c_cable:1","c_cable:6,c_pipe:5","c_icicle:7,c_stal0s:1",
 "c_stal2:3,c_stal2s:2","c_stal2:2,c_fringe_t:1","c_fringe_p:4,c_stal2s:2","c_stal2:3,c_fringe_p:2","c_cable:5",
 "c_stal2:6,c_stal2s:4","c_cable:2","c_cable:4","c_fringe_p:3","c_cable:3,c_fringe_t:2"};
struct BioPick{int8_t kind[10];uint8_t w[10];int n=0,sum=0;};
inline void parsePick(const char*q,BioPick&bp){
 while(*q&&bp.n<10){char nm[24];int k=0;while(*q&&*q!=':'&&k<23)nm[k++]=*q++;nm[k]=0;int w=0;if(*q==':')q++;while(*q>='0'&&*q<='9')w=w*10+(*q++-'0');if(*q==',')q++;
  int idx=-1;for(int i=0;i<DECO_KINDS;i++)if(!std::strcmp(kDeco[i].name,nm)){idx=i;break;}
  if(idx>=0&&w>0){bp.kind[bp.n]=int8_t(idx);bp.w[bp.n]=uint8_t(w);bp.sum+=w;bp.n++;}}
}
inline const BioPick& bioPick(int bio,int place){
 static BioPick t[20][2];static bool ok=false;
 if(!ok){for(int b=0;b<20;b++)for(int pl=0;pl<2;pl++)parsePick(pl?kBioCeil[b]:kBioFloor[b],t[b][pl]);ok=true;}
 return t[bio<0?0:bio>19?19:bio][place];
}
// ---- 遺棄船「白鳥丸」の部屋ごとの飾り（船倉・コンテナ群・機関室・艦橋）。非常灯（sc_elamp）は表でなく、天井の決まった間隔に置く（buildShip）
constexpr int SHIP_ROOMS=4;
static const char* const kShipFloor[SHIP_ROOMS]={
 "sp_crate:5,sp_crate_b:4,sp_crate_o:3,sp_net:4,sp_rope:3,sp_buoy:2,d_barrel:3,sp_bottle:1,d_moss_t:1",   // 船倉: 積荷と網
 "sp_drum:4,sp_drum_r:4,sp_crate_o:2,sp_rope:2,sp_bulb:3,sp_tool:2,d_moss_t:4,sp_crate_b:1",             // コンテナ群: ドラム缶と光る苔
 "sp_drum_r:3,sp_tool:5,d_gear:4,d_pipe:3,sp_bulb:2,sp_drum:2,sp_rope:1,d_moss_t:2",                     // 機関室: 工具と歯車
 "sp_chair:5,sp_paper:6,sp_buoy:2,sp_bulb:2,sp_bottle:3,sp_crate:1,sp_rope:1",                           // 艦橋: 倒れた椅子と書類
};
static const char* const kShipCeil[SHIP_ROOMS]={
 "sc_chain:4,c_cable:2,sc_rust:4,sc_rust_b:3,sc_lamp_x:2,sc_wires:1",
 "sc_rust:3,sc_rust_b:3,sc_wires:2,c_fringe_t:3,sc_lamp_x:2,sc_chain:1",
 "c_pipe:5,sc_wires:3,c_cable:3,sc_rust:2,sc_chain:2",
 "sc_lamp_x:4,sc_wires:3,c_cable:2,sc_rust_b:2",
};
// 鳴き洞・旧・海洋研究所の部屋ごとの飾り（kShipFloor・kShipCeil と同じ形。灯り cv_lamp・lb_light と角灯 cv_lantern は表でなく、決まった間隔に置く）
static const char* const kCaveFloor[SHIP_ROOMS]={
 "cv_stag0:3,cv_stag1:3,cv_boulder:3,cv_timber:3,cv_barrel:2,cv_rail:3,cv_pick:1,cv_shroom:1",           // 入口の洞: 古い採掘の跡
 "cv_stag0:4,cv_stag1:4,cv_stag2:3,cv_boulder:3,cv_crystal:3,cv_shroom:2",                               // 鍾乳洞の広間: 石筍と水晶
 "cv_shroom:6,cv_crystal:4,cv_moss:6,cv_stag1:2,cv_boulder:2",                                           // 地底湖: 光る茸と苔
 "cv_rail:6,cv_cart:2,cv_ore:3,cv_pick:2,cv_timber:3,cv_barrel:2,cv_boulder:2",                          // 崩れた坑道: 線路と鉱石
};
static const char* const kCaveCeil[SHIP_ROOMS]={
 "cv_stal0:4,cv_stal1:3,cv_drip:3,cv_rope:2,cv_roots:3",
 "cv_stal0:4,cv_stal1:3,cv_stal2:4,cv_drip:5,cv_fringe:2",
 "cv_fringe:5,cv_stal1:3,cv_drip:4,cv_stal0:2,cv_roots:1",
 "cv_rope:3,cv_stal1:2,cv_roots:2,cv_drip:2",
};
static const char* const kLabFloor[SHIP_ROOMS]={
 "lb_chair:4,lb_desk:3,lb_files:3,lb_glass:3,lb_alga:2,lb_sign:2,lb_crate:1",                            // 本館: 倒れた椅子と書類
 "lb_tank:5,lb_flask:4,lb_desk:3,lb_scope:3,lb_glass:4,lb_trolley:2,lb_alga:1",                          // 実験棟: 割れた水槽と器具
 "lb_glass:2,lb_crate:2,lb_sign:2,lb_flask:1,lb_alga:2",                                                 // 連絡管: ほとんど何も無い
 "lb_crate:3,lb_sign:2,lb_glass:2,d_pebble1:3,d_mussel:3,d_grass_b:2,d_kelp_s:3",                        // 沈んだ連絡橋: 外の海
};
static const char* const kLabCeil[SHIP_ROOMS]={
 "lb_duct:4,lb_cabletray:5,lb_drip:3",
 "lb_cabletray:6,lb_drip:4,lb_duct:2",
 "lb_duct:5,lb_cabletray:4,lb_drip:5",
 "lb_cabletray:2,lb_drip:2",
};
static const char* const kHangarFloor[SHIP_ROOMS]={
 "hx_crate:4,hx_crate_b:4,hx_drum:3,hx_cart:2,hx_drone:2,hx_jack:3,hx_hose:2,hx_hatch:2",              // 格納庫: 貨物と整備の道具
 "hx_hatch:3,hx_cart:2,hx_drone:2,hx_hose:2,hx_crate:2",                                               // 管制塔: すっきり
 "hx_drum:1,hx_hatch:1,d_pebble1:3,d_mussel:3,d_grass_b:2,d_kelp_s:3",                                 // 発着台: 外の海
 "hx_crate_b:3,hx_drone:3,hx_hose:3,hx_jack:2,hx_hatch:2,hx_drum:2",                                   // 小型艇の残骸: 散らばった部品
};
static const char* const kHangarCeil[SHIP_ROOMS]={
 "hx_conduit:4,hx_cables:4,hx_crane:3,hx_arm:2",
 "hx_conduit:3,hx_cables:5,hx_arm:2",
 "hx_cables:1",
 "hx_cables:5,hx_conduit:2,hx_arm:2",
};
static const char* const kCryoFloor[SHIP_ROOMS]={
 "cy_capsule:5,cy_frost:3,cy_cart:2,cy_tank:2,cy_capsule_b:1,cy_bed:1",                                // 廊下: 眠るカプセル
 "cy_tank:5,cy_frost:5,cy_cart:1,cy_capsule_b:1",                                                      // 冷凍機の部屋: 冷却材のタンクと霜
 "cy_bed:4,cy_monitor:4,cy_gel:4,cy_cart:2,cy_capsule_b:2,cy_frost:1",                                 // 医務室
 "cy_frost:2",
};
static const char* const kCryoCeil[SHIP_ROOMS]={
 "cy_icicle:4,cy_icicle_s:4,cy_pipe:3,cy_drip:3",
 "cy_pipe:5,cy_icicle:4,cy_icicle_s:3,cy_drip:3",
 "cy_pipe:3,cy_drip:3,cy_icicle_s:2",
 "cy_icicle_s:2",
};
static const char* const kLibFloor[SHIP_ROOMS]={
 "lib_shelf:5,lib_shelf_b:3,lib_books:4,lib_crystal:3,lib_chair:1,lib_globe:1",                          // 書庫の塔: 高い書架と結晶
 "lib_table:5,lib_chair:4,lib_books:4,lib_shelf:3,lib_globe:2,lib_shelf_b:1,lib_crystal:1",              // 閲覧の間: 閲覧台と椅子
 "lib_crystal:6,lib_crystal_s:5,lib_books:1,lib_chair:1,lib_shelf_b:1",                                  // 結晶の温室: 結晶の林
 "lib_crystal_s:2",
};
static const char* const kLibCeil[SHIP_ROOMS]={
 "lib_chandelier:3,lib_stal:3,lib_roots:2",
 "lib_chandelier:3,lib_roots:2,lib_stal:1",
 "lib_stal:5,lib_roots:4,lib_chandelier:1",
 "lib_stal:2",
};
static const char* const kTwrFloor[SHIP_ROOMS]={
 "tw_panel:5,tw_pipe:3,tw_seat:1",                                                                       // 塔の先端: 裂けた装甲
 "tw_bed:4,tw_locker:4,tw_cabinet:4,tw_seat:2,tw_panel:1",                                               // 居住区: 寝台と棚
 "tw_turbine:6,tw_pipe:4,tw_panel:3,tw_locker:1",                                                        // 発電区画: タービン
 "tw_panel:4,tw_pipe:2,tw_seat:1,tw_locker:1,tw_turbine:1",                                              // 千切れたケーブル
};
static const char* const kTwrCeil[SHIP_ROOMS]={
 "tw_strut:5,tw_cable:4,tw_duct:1",
 "tw_duct:3,tw_cable:2,tw_strut:1",
 "tw_duct:4,tw_cable:4,tw_strut:3",
 "tw_cable:8,tw_strut:2",
};
static const char* const kCorFloor[SHIP_ROOMS]={
 "co_polyp:5,co_vein:5,co_egg:2,co_spine:2,co_pool:2",                                                   // 回廊: 肉の管の床
 "co_egg:5,co_spine:4,co_vein:3,co_polyp:3,co_pool:2",                                                   // 核の外郭: 卵嚢と骨の棘
 "co_vein:5,co_polyp:3,co_pool:2,co_egg:1,co_spine:1",                                                   // 信号の間
 "co_vein:2",
};
static const char* const kCorCeil[SHIP_ROOMS]={
 "co_tendril:5,co_drip:4",
 "co_tendril:4,co_drip:4",
 "co_tendril:3,co_drip:3",
 "co_drip:2",
};
// dun: 0 遺棄船・1 鳴き洞・2 旧・海洋研究所・3 星船の格納庫・4 冬眠区画・5 結晶の書庫・6 落ちた軌道塔・7 核への回廊。room: 部屋（0〜3）。place: 0 床・1 天井
inline const BioPick& dunPick(int dun,int room,int place){
 static BioPick t[dive3::DUN_COUNT][SHIP_ROOMS][2];static bool ok=false;
 if(!ok){for(int b=0;b<SHIP_ROOMS;b++)for(int pl=0;pl<2;pl++){parsePick(pl?kShipCeil[b]:kShipFloor[b],t[0][b][pl]);parsePick(pl?kCaveCeil[b]:kCaveFloor[b],t[1][b][pl]);parsePick(pl?kLabCeil[b]:kLabFloor[b],t[2][b][pl]);parsePick(pl?kHangarCeil[b]:kHangarFloor[b],t[3][b][pl]);parsePick(pl?kCryoCeil[b]:kCryoFloor[b],t[4][b][pl]);parsePick(pl?kLibCeil[b]:kLibFloor[b],t[5][b][pl]);parsePick(pl?kTwrCeil[b]:kTwrFloor[b],t[6][b][pl]);parsePick(pl?kCorCeil[b]:kCorFloor[b],t[7][b][pl]);}ok=true;}
 return t[dun<0?0:dun>=dive3::DUN_COUNT?dive3::DUN_COUNT-1:dun][room<0?0:room>=SHIP_ROOMS?SHIP_ROOMS-1:room][place];
}
inline const BioPick& shipPick(int room,int place){return dunPick(0,room,place);}
constexpr uint8_t DECO_SEEP=255;   // 絵の無い飾り: 床から泡が立ちのぼる所
struct DecoItem{float x,y;uint8_t kind,ph;bool flip;};
enum Far:uint8_t{FAR_SHIP,FAR_WHALE,FAR_MANTA,FAR_STARSHIP,FAR_RUIN,FAR_COUNT};
// ---- 不透明な地形タイルが覆う所（1 コマに 1 回 beginDiveFrame が作り、帯の中では読むだけ）。地形はこの升の画素を全部上書きするので、その下に描く物は描かなくても絵が同じ
// 画面を地形のタイルの行（48px）に分け、行ごとに「覆われた x の区間」（隣り合う升はつなぐ）を持つ。上限を超えたら捨てる（覆いが減るだけで絵は同じ）
struct Occ{
 static constexpr int kOccRows=12,kOccSpans=12;   // 名前は MR・MI にしない（ESP32 の xtensa/specreg.h のマクロ MR とぶつかる）
 bool on=false;int w=0,h=0,nr=0;int16_t ry0[kOccRows],ry1[kOccRows];uint8_t ni[kOccRows];int16_t xa[kOccRows][kOccSpans],xb[kOccRows][kOccSpans];
 // 画面の中の矩形 [x0,x1)x[y0,y1) が、不透明な升だけで全部覆われているか（画面の外は見ない。中が空なら true＝描くものが無い）
 bool covers(int x0,int y0,int x1,int y1)const{
  if(!on)return false;x0=std::max(x0,0);y0=std::max(y0,0);x1=std::min(x1,w);y1=std::min(y1,h);if(x0>=x1||y0>=y1)return true;
  for(int k=0;k<nr;k++){if(ry1[k]<=y0||ry0[k]>=y1)continue;bool ok=false;for(int i=0;i<int(ni[k]);i++)if(xa[k][i]<=x0&&x1<=xb[k][i]){ok=true;break;}if(!ok)return false;}
  return true;
 }
};
constexpr int FAR_RANGES=4,FAR_COLS=120;   // 遠景の山並み 4 本（開けた水の奥に 2 枚・洞の奥に 2 枚）・4px 幅の柱（丸い画面 466px まで）
// 遠景の山並み: 世界の高さ Y（行）に根を持ち、視差 par でゆっくり動く。thick: 根より下の厚み
struct FarRange{float row,par;int hmax,thick;};
static const FarRange kFar[FAR_RANGES]={{13.f,.28f,120,64},{14.5f,.45f,150,44},{21.5f,.6f,100,50},{27.6f,.72f,110,90}};
// 層ごとの遠景の色（地・上の縁）。0: 開けた水の一番奥（水の色に近い）・1: その手前（奥の水より 1 段暗い影）・2: 洞の奥の 2 本（奥がほぼ黒なので、少し明るい青のもや）。星船の域は紫
struct FarCol{uint8_t body[3],rim[3];};
static const FarCol kFarCol[3][4]={
 {{{0x16,0x3A,0x70},{0x1E,0x50,0x8C}},{{0x13,0x30,0x62},{0x1A,0x44,0x7E}},{{0x10,0x24,0x4E},{0x16,0x32,0x66}},{{0x15,0x1D,0x50},{0x20,0x28,0x6C}}},
 {{{0x10,0x26,0x50},{0x19,0x3C,0x72}},{{0x0E,0x1F,0x46},{0x15,0x32,0x62}},{{0x0B,0x18,0x38},{0x13,0x27,0x52}},{{0x10,0x13,0x3A},{0x1D,0x1D,0x5A}}},
 {{{0x14,0x34,0x62},{0x1D,0x4C,0x84}},{{0x10,0x2A,0x54},{0x18,0x40,0x78}},{{0x0E,0x18,0x3E},{0x1B,0x2A,0x5C}},{{0x16,0x16,0x42},{0x2A,0x26,0x70}}}};
inline const FarCol& farCol(int k,int L){return kFarCol[k>2?2:k][L];}
enum ShipBack:uint8_t{SBK_PORT,SBK_NET,SBK_STACK,SBK_HOOK,SBK_ENGINE,SBK_TANK,SBK_PANEL,SBK_HELM,SBK_CONSOLE,SBK_SEAT,SBK_COUNT};   // 船内の奥の壁の影（spr_deco.cds の sb_*）
struct ShipLight{int16_t x,y;uint16_t c;uint8_t r,a,kind=0,seed=0;};   // 船内の奥の光（計器・表示灯・核に同調した窓）。暗さの後にもう一度置く。r: にじみの半径（0=点だけ）・a: 点の濃さ 0..16
struct ShipPool{int16_t x,y,r;uint16_t c;};                        // 非常灯の明かりの届く円（暗さの前の画素を取っておき、暗さの後に網目で戻す）
struct ShipHint{int16_t x,y,w,h;};                    // 暗がりに薄く残す形（肋材の縁・奥の甲板の線・コンテナの上の縁）
constexpr int SHIP_LIGHTS=96,SHIP_POOLS=5,SHIP_POOL_R=40,SHIP_HINTS=200;
// 描く途中の作業場（船内の奥の光・形・非常灯の画素の取り置き）。帯ごと（コアごと）に 1 つ（BandCtx が持つ）。Scenery（素材と 1 コマに 1 回の計算）は描く間は読むだけ
struct ShipWork{
 ShipLight sl[SHIP_LIGHTS];int nsl=0;ShipHint hint[SHIP_HINTS];int nhint=0;ShipPool pool[SHIP_POOLS];int npool=0;std::vector<uint16_t> poolBuf;
 bool freezerOff=false;   // 冷凍機が止まっているか（drawShipBack が帯ごとに立てる。止まると送風機が止まり、灯りが消えて、霧が薄くなる）
};
struct Scenery{
 Ref dk[DECO_KINDS],far[FAR_COUNT],sbk[SBK_COUNT];bool ok=false;int lampKind=-1,lanternKind=-1;bool poolWarm=false;int lamps3[8]={-1,-1,-1,-1,-1,-1,-1,-1},lanterns3[8]={-1,-1,-1,-1,-1,-1,-1,-1},lampAlt5=-1;uint16_t poolCol[DECO_KINDS]={};   // lampAlt5: D6 の書庫の塔・温室の吊り灯（結晶の吊り灯）・poolCol: 灯りの明かりの円の色（0＝従来どおり）   // lampKind・lanternKind: いまのダンジョンの灯り（build が決める）
 std::vector<DecoItem> items;
 // このコマの遠景（暗がりの色分けにも使う）。top[k][i]: 山並み k の i 本目の柱の上の端（画面の y）・bot[k]: 下の端・off[k]: 柱の並びの左のずれ
 int16_t top[FAR_RANGES][FAR_COLS];int bot[FAR_RANGES],off[FAR_RANGES],minTop[FAR_RANGES],ncol=0,tintL=0;bool farOn=false;
 // 帯ごとに描くとき、柱の高さなどの画面全体の計算は 1 コマに 1 回だけ（beginDiveFrame が prepareFar を呼ぶ。描く間は読むだけ）
 int farBase[FAR_RANGES],farFx0[FAR_RANGES],farMaxTop[FAR_RANGES];bool farOnK[FAR_RANGES];uint8_t farLay[FAR_RANGES][FAR_COLS];
 // 柱ごとの 1 コマに 1 回の結果（prepareFar が作り、drawFar は読むだけ）。bot: 手前の山並みに隠れない下の端・m1: 肩の下の端・rim/mid/body/dark: 色（rgb565）・hh: 柱の乱数・ly0/ly1: 棚の線の y
 // flags: 1=どこかの帯に描く物がある（無い柱は計算しない）・2=本体（縁・肩・地）を描く・4/8=棚の線 0/1 を描く
 struct FarColInfo{int16_t bot,m1,ly0,ly1;uint16_t rim,mid,body,dark;uint32_t hh;uint8_t flags;};
 FarColInfo fci[FAR_RANGES][FAR_COLS];bool farHid[FAR_RANGES];uint16_t farEdge[FAR_RANGES];   // farHid: 下の端のぼかしが手前の山並みに全部隠れる・farEdge: ぼかしの色（rgb565・swap 前）
 // 画面に入る飾り（番号）の一覧。1 コマに 1 回 prepareDeco が作り（beginDiveFrame）、drawDeco は帯の中でこの一覧だけを見る（帯ごとに全部の飾りを調べない）。visOn=false のときは全部を調べる
 std::vector<uint16_t> vis;bool visOn=false;
 int decoMargin=0;   // 飾りの絵・光のにじみが、置いた点（sy）から縦にはみ出す最大の画素数（帯の外の飾りを飛ばす判断に使う）
 void bind(const SpriteSet*s){
  ok=s!=nullptr;for(int i=0;i<DECO_KINDS;i++)dk[i]=findIn(s,kDeco[i].name);
  static const char*const fn[FAR_COUNT]={"far_ship","far_whale","far_manta","far_starship","far_ruin"};for(int i=0;i<FAR_COUNT;i++)far[i]=findIn(s,fn[i]);
  static const char*const bn[SBK_COUNT]={"sb_port","sb_net","sb_stack","sb_hook","sb_engine","sb_tank","sb_panel","sb_helm","sb_console","sb_seat"};for(int i=0;i<SBK_COUNT;i++)sbk[i]=findIn(s,bn[i]);
  lampKind=-1;for(int i=0;i<DECO_KINDS;i++){const char*n=kDeco[i].name;if(!std::strcmp(n,"sc_elamp"))lamps3[0]=i;if(!std::strcmp(n,"sp_lantern"))lanterns3[0]=i;if(!std::strcmp(n,"cv_lamp"))lamps3[1]=i;if(!std::strcmp(n,"cv_lantern"))lanterns3[1]=i;if(!std::strcmp(n,"lb_light"))lamps3[2]=i;if(!std::strcmp(n,"hx_light"))lamps3[3]=i;if(!std::strcmp(n,"hx_beacon"))lanterns3[3]=i;if(!std::strcmp(n,"cy_light"))lamps3[4]=i;if(!std::strcmp(n,"cy_gel"))lanterns3[4]=i;
   if(!std::strcmp(n,"lib_lantern"))lamps3[5]=i;if(!std::strcmp(n,"lib_crystal_s"))lanterns3[5]=i;if(!std::strcmp(n,"lib_chandelier"))lampAlt5=i;if(!std::strcmp(n,"tw_light"))lamps3[6]=i;if(!std::strcmp(n,"tw_beacon"))lanterns3[6]=i;if(!std::strcmp(n,"co_glow"))lamps3[7]=i;if(!std::strcmp(n,"co_node"))lanterns3[7]=i;}
  for(int i=0;i<DECO_KINDS;i++)poolCol[i]=0;poolCol[lamps3[5]<0?0:lamps3[5]]=rgb565(255,196,120);poolCol[lanterns3[5]<0?0:lanterns3[5]]=rgb565(140,185,255);poolCol[lampAlt5<0?0:lampAlt5]=rgb565(150,190,255);   // D6: 吊りランタンは暖色・結晶は青白
  poolCol[lamps3[6]<0?0:lamps3[6]]=rgb565(235,240,255);poolCol[lanterns3[6]<0?0:lanterns3[6]]=rgb565(255,110,70);poolCol[lamps3[7]<0?0:lamps3[7]]=rgb565(220,90,200);poolCol[lanterns3[7]<0?0:lanterns3[7]]=rgb565(90,230,230);   // D7: 蛍光灯は冷白・警告灯は赤橙／D8: 房は赤紫・神経節はシアン
  lampKind=lamps3[0];lanternKind=lanterns3[0];
  decoMargin=0;for(int i=0;i<DECO_KINDS;i++){if(!dk[i].ok())continue;const unsigned n=countOf(dk[i]);for(unsigned q=0;q<n;q++){Frame f;if(frameOf(dk[i],q,f))decoMargin=std::max(decoMargin,std::max(int(f.oy),int(f.h)-int(f.oy)));}decoMargin=std::max(decoMargin,int(kDeco[i].halo)+16);}
  decoMargin+=4;
 }
 // ダンジョンの部屋（遺棄船）の飾り。床と天井に部屋ごとの組み合わせ・天井の 5 マスごとに非常灯。仕掛け（扉・鍵・盤・端末・宝箱・出口・空気だまり）のマスには置かない
 void buildShip(const dive3::Seabed&z,int col0){
  const int room=z.zone;const int dn=z.layer-4<0?0:z.layer-4>dive3::DUN_COUNT-1?dive3::DUN_COUNT-1:z.layer-4;lampKind=lamps3[dn];lanternKind=lanterns3[dn];poolWarm=dn!=0;if(dn==5&&room!=1&&lampAlt5>=0)lampKind=lampAlt5;   // D6 は閲覧の間だけ吊りランタン（暖色）・ほかは結晶の吊り灯
  const bool lampOk=!(dn==1&&(room==1||room==2))&&!(dn==2&&room==3)&&!(dn==3&&room==2)&&!(dn==5&&room==2)&&!(dn==6&&room==0)&&!(dn==7&&room==2);   // 灯りを吊る部屋（鳴き洞の広間・地底湖と、沈んだ連絡橋＝外の海には吊らない）
  const uint32_t sd=uint32_t(z.seed)^uint32_t(z.seed>>32);
  auto pick=[&](int place,uint32_t h)->int{const BioPick&bp=dunPick(dn,room,place);if(!bp.sum)return -1;int t=int(h%uint32_t(bp.sum));for(int i=0;i<bp.n;i++){t-=bp.w[i];if(t<0)return bp.kind[i];}return -1;};
  auto busy=[&](int c,int r){
   for(auto&o:z.items){using K=dive3::ObjKind;if(o.kind==K::Current||o.kind==K::School||o.kind==K::Shard||o.kind==K::Guard)continue;
    const int oc=int(o.c),orr=int(o.r),oh=o.kind==K::Door?int(o.h):1;if(std::abs(oc-c)<=1&&r>=orr-1&&r<=orr+oh)return true;}
   return false;};
  for(int r=1;r<dive3::ROWS-1;r++)for(int c=1;c<dive3::COLS-1;c++){
   if(z.solid(c,r))continue;const uint32_t h=sh2(uint32_t(c)+sd,uint32_t(r)*31u+7u);const int ac=col0+c;
   if(z.solid(c,r+1)&&!busy(c,r)){
    if(lanternKind>=0&&(c+r*3)%6==2)items.push_back({float(ac*TILE+14+int((h>>20)%20)),float((r+1)*TILE),uint8_t(lanternKind),uint8_t(h>>24),bool((h>>6)&1)});   // 転がった角灯（床の 6 マスごと。暗がりの目印）
    if(h%100<52u){int k=pick(0,h>>8);if(k>=0)items.push_back({float(ac*TILE+10+int((h>>16)%28)),float((r+1)*TILE),uint8_t(k),uint8_t(h>>24),bool((h>>5)&1)});
     if((h>>3)%10<2){const uint32_t h2=sh2(h,91);int k2=pick(0,h2>>8);if(k2>=0&&k2!=k)items.push_back({float(ac*TILE+8+int((h2>>16)%32)),float((r+1)*TILE),uint8_t(k2),uint8_t(h2>>24),bool((h2>>5)&1)});}}
    if((h>>11)%100<9)items.push_back({float(ac*TILE+10+int((h>>19)%28)),float((r+1)*TILE),DECO_SEEP,uint8_t(h>>13),false});   // 漏れた空気の泡
   }
   if(z.solid(c,r-1)&&r>1&&!busy(c,r)){
    const uint32_t g=sh2(h,53);
    if(lampOk&&lampKind>=0&&(c+r*2)%5==2&&!z.solid(c,r+1)){items.push_back({float(ac*TILE+24),float(r*TILE),uint8_t(lampKind),uint8_t(g>>24),false});continue;}   // 非常灯（高さ 2 マス以上の所）
    if(g%100<40){int k=pick(1,g>>8);if(k>=0)items.push_back({float(ac*TILE+8+int((g>>16)%32)),float(r*TILE),uint8_t(k),uint8_t(g>>24),bool((g>>5)&1)});}
   }
  }
 }
 // 1 区ぶんの飾りを決める。col0: その区の左端の絶対の列。床＝開いたマスの下が岩・天井＝開いたマスの上が岩
 void build(const dive3::Seabed&z,int col0){
  if(z.layer>=4){buildShip(z,col0);return;}   // ダンジョンの部屋（船体の帯）: 自然の飾りでなく、船内の飾り
  const int L=z.layer<0?0:z.layer>3?3:z.layer;const uint8_t bit=uint8_t(1u<<L);const uint32_t sd=uint32_t(z.seed)^uint32_t(z.seed>>32);
  int wsum[2]={0,0};for(int i=0;i<DECO_KINDS;i++)if(kDeco[i].layers&bit)wsum[kDeco[i].place]+=kDeco[i].weight;
  const int bio=z.bio;const int fpct=bio>=0?int(dive3::biomeDefs()[size_t(bio)].floorPct):62;
  auto pick=[&](int place,uint32_t h)->int{
   if(bio>=0){const BioPick&bp=bioPick(bio,place);if(!bp.sum)return -1;int t=int(h%uint32_t(bp.sum));for(int i=0;i<bp.n;i++){t-=bp.w[i];if(t<0)return bp.kind[i];}return -1;}
   if(!wsum[place])return -1;int t=int(h%uint32_t(wsum[place]));for(int i=0;i<DECO_KINDS;i++)if((kDeco[i].layers&bit)&&kDeco[i].place==place){t-=kDeco[i].weight;if(t<0)return i;}return -1;};
  // 置き物（灯標・星灯標・星・出口）の近くには置かない
  auto busy=[&](int c,int r){
   for(auto&o:z.items)if((o.kind==dive3::ObjKind::Beacon||o.kind==dive3::ObjKind::Lamp||o.kind==dive3::ObjKind::Star)&&std::abs(int(o.c)-c)<=1&&std::abs(int(o.r)-r)<=1)return true;
   if(c==z.gateC&&r==z.gateR)return true;
   return r<=2&&std::abs(c-z.exitCol)<=2;};
  for(int r=1;r<dive3::ROWS-1;r++)for(int c=1;c<dive3::COLS-1;c++){
   if(z.solid(c,r))continue;const uint32_t h=sh2(uint32_t(c)+sd,uint32_t(r)*31u+7u);const int ac=col0+c;
   if(z.solid(c,r+1)&&!busy(c,r)){   // 床: 6 割に 1 つ、その 3 割にもう 1 つ。1 割強は泡の立つ所
    if(h%100<uint32_t(fpct)){int k=pick(0,h>>8);if(k>=0)items.push_back({float(ac*TILE+8+int((h>>16)%32)),float((r+1)*TILE),uint8_t(k),uint8_t(h>>24),bool((h>>5)&1)});
     if((h>>3)%10<3){const uint32_t h2=sh2(h,91);int k2=pick(0,h2>>8);if(k2>=0&&k2!=k)items.push_back({float(ac*TILE+6+int((h2>>16)%36)),float((r+1)*TILE),uint8_t(k2),uint8_t(h2>>24),bool((h2>>5)&1)});}}
    if((h>>11)%100<12)items.push_back({float(ac*TILE+10+int((h>>19)%28)),float((r+1)*TILE),DECO_SEEP,uint8_t(h>>13),false});
   }
   if(z.solid(c,r-1)&&r>1&&!busy(c,r)){   // 天井: 4 割
    const uint32_t g=sh2(h,53);if(g%100<42){int k=pick(1,g>>8);if(k>=0)items.push_back({float(ac*TILE+8+int((g>>16)%32)),float(r*TILE),uint8_t(k),uint8_t(g>>24),bool((g>>5)&1)});}
   }
  }
 }
};
// 画面の列（絶対の x）の層
inline int layerAtX(const Game&G,float wx){if(!G.sea12)return G.sb.layer<0?0:G.sb.layer>3?3:G.sb.layer;return dive3::layerOfZone(int(std::floor(wx/WW)));}
// 核の鼓動（3.6 秒に 1 度のゆっくりした 2 連打。0..1）。星船の核に同調した機関・非常灯・計器が同じ拍で明滅する
inline float coreBeat(float tm){
 const float ph=pmodf(tm,3.6f);auto bump=[](float x){return x<0.f||x>1.f?0.f:std::sin(x*3.14159f);};
 return std::max(bump(ph/1.0f),.55f*bump((ph-.95f)/1.0f));
}
// 画面（幅 w・高さ h・カメラ cx,cy）に入る飾りの一覧を作る。drawDeco の「画面の外」の判断（帯でなく画面全体で見る分）と同じ。飾りを作り直したら visOn=false にして、次の beginDiveFrame で作り直す
inline void prepareDeco(Scenery&S,int cx,int cy,int w,int h){
 S.vis.clear();S.visOn=S.items.size()<=65535;if(!S.visOn)return;
 for(size_t i=0;i<S.items.size();i++){const DecoItem&d=S.items[i];if(d.x<cx-40||d.x>cx+w+40||d.y<cy-60||d.y>cy+h+200)continue;S.vis.push_back(uint16_t(i));}
}
// ---- 飾りを描く。glowPass=false: 暗さの前（光らない物）・true: 暗さの後（光る物と、そのにじみ）
inline void drawDeco(Surface&g,const Scenery&S,const Game&G,float tm,int cx,int cy,bool glowPass){
 if(!S.ok)return;const Col&C=col();
 const size_t nItems=S.visOn?S.vis.size():S.items.size();
 for(size_t ii=0;ii<nItems;ii++){const DecoItem&d=S.items[S.visOn?size_t(S.vis[ii]):ii];
  if(d.x<cx-40||d.x>cx+g.w+40||d.y<cy-60||d.y>cy+g.h+200)continue;
  const int sx=int(d.x)-cx,sy=int(d.y)-cy;
  if(d.kind==DECO_SEEP){if(sy-172>=g.y1||sy+4<g.y0)continue;}   // 帯の外（泡は置いた点から上へ 166px まで）
  else if(sy-S.decoMargin>=g.y1||sy+S.decoMargin<g.y0)continue;   // 帯の外の飾りは描かない（絵・光のにじみの縦の幅は decoMargin）
  if(d.kind==DECO_SEEP){   // 泡の列: 床から 150px ほど立ちのぼって消える（岩に入ったら描かない）
   if(glowPass)continue;
   for(int j=0;j<4;j++){const float up=pmodf(tm*(22.f+d.ph%9)+j*41.f+d.ph,160.f);const int by=sy-6-int(up),bx=sx+int(std::lround(std::sin(up*.09f+d.ph)*3.f));
    if(by<-2||by>=g.h+2||solid(int(std::floor((bx+cx)/float(TILE))),int(std::floor((by+cy)/float(TILE)))))continue;
    const unsigned a=A16(.75f*(1.f-up/160.f));if(!a)continue;
    if(j&1){px(g,bx,by,C.w,a);}else{px(g,bx,by,C.s,a);px(g,bx+1,by,C.s,a);px(g,bx,by+1,C.t,a);px(g,bx+1,by-1,C.w,a);}}
   continue;}
  if(int(d.kind)==S.lampKind||int(d.kind)==S.lanternKind){   // 非常灯: 核の鼓動に合わせてゆっくり明滅する（明かりの届く円は dive3_ship.h の shipPools）
   if(glowPass)spr(g,S.dk[d.kind],coreBeat(tm)>.3f?1u:0u,float(sx),float(sy),d.flip);
   continue;}
  const DecoDef&D=kDeco[d.kind];if(bool(D.glow)!=glowPass||sy<-50||sy>g.h+50)continue;
  const unsigned fr=D.fps>0?unsigned(tm*D.fps+d.ph):0u;
  if(glowPass&&D.halo)glow(g,sx,sy-(D.place?-6:10),D.halo+int((d.ph+unsigned(tm*2))&1),d.kind&1?C.s:rgb565(0x8A,0x6B,0xE8),.07f);
  spr(g,S.dk[d.kind],fr,float(sx),float(sy),d.flip);
 }
}
// ---- 遠景の山並みの高さ（px）。col: 4px 幅の柱の番号・k: 山並み・L: 層（深場と星船の域は塔が多く高い）
inline int farHeight(int k,int col,int L){
 const uint32_t uc=uint32_t(col+(1<<20));const uint32_t a=uc>>4,f=uc&15u;
 const int h0=int(sh2(a,uint32_t(k*7+1))%64u),h1=int(sh2(a+1,uint32_t(k*7+1))%64u);
 int h=(h0*int(16-f)+h1*int(f))>>4;                       // なだらかな丘（64px ごとの山を直線でつなぐ）
 h+=int(sh2(uc>>2,uint32_t(k*7+2))%4u)*4;                 // 16px 幅の段
 const uint32_t t=sh2(uc>>(L>=2?1:2),uint32_t(k*7+3+L));  // 岩の柱・塔（深場と星船の域は細く高い）
 if(t%(L>=2?6u:9u)==0)h+=12+int((t>>8)%uint32_t(L>=2?56:34));
 return ((h*kFar[k].hmax/150)&~3)+8;
}
// 遠景の画面全体の計算（柱の上の端・層・暗がりの色分けの元）。1 コマに 1 回、描く前に（beginDiveFrame から）呼ぶ。w・h は画面全体の幅・高さ（帯の幅・高さでなく）
inline void prepareFar(Scenery&S,const Game&G,int cx,int cy,int w,int h){
 int (&base)[FAR_RANGES]=S.farBase;int (&fx0)[FAR_RANGES]=S.farFx0;int (&maxTop)[FAR_RANGES]=S.farMaxTop;bool (&on)[FAR_RANGES]=S.farOnK;uint8_t (&lay)[FAR_RANGES][FAR_COLS]=S.farLay;
 S.farOn=false;S.ncol=std::min(FAR_COLS,w/4+2);S.tintL=layerAtX(G,float(cx+w/2));const int camY=cy+h/2;
 // 1) 山並みごとに柱の上の端を決める（暗がりの色分けもこれを使う）
 for(int k=0;k<FAR_RANGES;k++){
  const FarRange&R=kFar[k];base[k]=h/2+int((R.row*TILE-camY)*R.par);fx0[k]=int(std::floor(cx*R.par));
  S.bot[k]=base[k]+R.thick;S.off[k]=pmod(fx0[k],4);S.minTop[k]=S.bot[k];maxTop[k]=-32768;const int col0=fdiv(fx0[k],4);
  on[k]=!(base[k]-R.hmax-70>=h||S.bot[k]+20<=0);
  if(!on[k]){for(int i=0;i<S.ncol;i++)S.top[k][i]=int16_t(S.bot[k]);continue;}
  S.farOn=true;
  for(int i=0;i<S.ncol;i++){const int L=layerAtX(G,float(cx+i*4-S.off[k]));lay[k][i]=uint8_t(L);const int top=base[k]-farHeight(k,col0+i,L);
   S.top[k][i]=int16_t(top);if(top<S.minTop[k])S.minTop[k]=top;if(top>maxTop[k])maxTop[k]=top;}
 }
 // 2) 柱ごとの描く内容（手前の山並みに隠れない下の端・色・乱数）。帯ごとに繰り返さず 1 コマに 1 回。どの帯にも描く物が無い柱（上から 70px 先が画面の下・下の端が画面の上）は作らない
 for(int k=0;k<FAR_RANGES;k++){
  S.farHid[k]=false;if(!on[k]){for(int i=0;i<S.ncol;i++)S.fci[k][i].flags=0;continue;}
  const int col0=fdiv(fx0[k],4);
  for(int i=0;i<S.ncol;i++){
   Scenery::FarColInfo&ci=S.fci[k][i];const int top=S.top[k][i];ci.flags=0;
   if(top-70>=h||S.bot[k]+4<=0)continue;
   const int sx=i*4-S.off[k],cn=col0+i,L=lay[k][i];const FarCol&fc=farCol(k,L);
   int bot=S.bot[k];   // 手前の山並み（下の端がこの山並みより下まである物）の柱の上の端まで。柱のずれの分、隣の柱も見て低い方に合わせる
   for(int k2=k+1;k2<FAR_RANGES;k2++)if(on[k2]&&S.bot[k2]>=S.bot[k]){const int j=(sx+S.off[k2])>>2;
    const int j0=std::max(0,j-1),j1=std::min(S.ncol-1,j+1);if(j<0||j>=S.ncol)continue;
    const int t=std::max(int(S.top[k2][j0]),std::max(int(S.top[k2][std::min(j,S.ncol-1)]),int(S.top[k2][j1])));if(t<bot)bot=t;}
   ci.flags=1;ci.bot=int16_t(bot);ci.hh=sh2(uint32_t(cn+(1<<20)),uint32_t(k*7+5));
   if(top<h&&bot>0&&bot>top){   // 上の縁 2px（明）→ 肩 6〜15px（中間）→ 地。地には 16px 幅の棚の線を所々に入れる
    ci.flags|=2;ci.rim=rgb565(fc.rim[0],fc.rim[1],fc.rim[2]);ci.body=rgb565(fc.body[0],fc.body[1],fc.body[2]);ci.mid=rgb565((fc.rim[0]+fc.body[0])/2,(fc.rim[1]+fc.body[1])/2,(fc.rim[2]+fc.body[2])/2);
    ci.dark=rgb565(fc.body[0]*3/4,fc.body[1]*3/4,fc.body[2]*3/4);
    const int sh=6+int((sh2(uint32_t((cn>>1)+(1<<20)),uint32_t(k*7+9))>>4)%10u);ci.m1=int16_t(std::min(bot,top+2+sh));
    const uint32_t lg=sh2(uint32_t((cn>>2)+(1<<20)),uint32_t(k*7+11));
    for(int q=0;q<2;q++)if(((lg>>(q*3))&3)!=0){const int ly=top+16+int((lg>>(8+q*8))%56u)+q*9;if(ly<bot-1){ci.flags|=uint8_t(4<<q);(q?ci.ly1:ci.ly0)=int16_t(ly);}}
   }
  }
  // 下の端: 手前の山並みに全部隠れるときはぼかしを省く
  bool hidden=false;for(int k2=k+1;k2<FAR_RANGES;k2++)if(on[k2]&&maxTop[k2]<=S.bot[k]&&S.bot[k2]>=S.bot[k]+20)hidden=true;
  S.farHid[k]=hidden;{const FarCol&fc=farCol(k,S.tintL);S.farEdge[k]=rgb565(fc.body[0],fc.body[1],fc.body[2]);}
 }
}
// 遠景を描く（奥の海の 1 枚絵の上・地形の下）。山並み→沈んだ船や星船の影→中層の昆布の森→星船の域の窓の光。prepareFar の後（S は読むだけ）
inline void drawFar(Surface&g,const Scenery&S,const Game&G,float tm,int cx,int cy,const Occ*O=nullptr){
 const int (&base)[FAR_RANGES]=S.farBase;const int (&fx0)[FAR_RANGES]=S.farFx0;const int (&maxTop)[FAR_RANGES]=S.farMaxTop;const bool (&on)[FAR_RANGES]=S.farOnK;const uint8_t (&lay)[FAR_RANGES][FAR_COLS]=S.farLay;
 // 2) 奥から描く。手前の山並みに隠れる所は塗らない（重ね塗りを減らす）
 for(int k=0;k<FAR_RANGES;k++){
  if(!on[k])continue;const int col0=fdiv(fx0[k],4);
  // 沈んだ船・遠い塔・星船の影（520px ごとの枠に 6 割。山並みの上に立つ。柱より先に描いて根元を隠す）
  if(S.ok&&k>0)for(int s=fdiv(fx0[k]-140,520);s<=fdiv(fx0[k]+g.w+140,520);s++){
   const uint32_t h=sh2(uint32_t(s+4096),uint32_t(k*13+5));if(h%10>=6)continue;
   const int fxw=s*520+70+int((h>>8)%380u),sx=fxw-fx0[k],L=layerAtX(G,float(cx+sx));
   const int kind=L==3?FAR_STARSHIP:L==2?FAR_RUIN:(k==1||L==1)?FAR_SHIP:-1;if(kind<0||(kind==FAR_SHIP&&(h>>4)%3==0))continue;
   spr(g,S.far[kind],0u,float(sx),float(base[k]-farHeight(k,fdiv(fxw,4),L)+10),bool((h>>3)&1));}
  for(int i=0;i<S.ncol;i++){
   const Scenery::FarColInfo&ci=S.fci[k][i];if(!(ci.flags&1))continue;
   const int sx=i*4-S.off[k],cn=col0+i,L=lay[k][i],top=S.top[k][i];
   if(top-70>=g.y1||S.bot[k]+4<=g.y0)continue;   // この柱の描く行（上は昆布の影まで 65px・下は山並みの下の端）が帯の外
   const int bot=ci.bot;const uint32_t hh=ci.hh;
   if((ci.flags&2)&&!(O&&O->covers(sx,top,sx+4,bot))){   // 本体。不透明な地形の升に全部覆われるなら描かない（後で地形が上書きする）
    const int m1=ci.m1;
    fillRect(g,{sx,top,4,std::min(2,bot-top)},ci.rim);if(m1>top+2)fillRect(g,{sx,top+2,4,m1-top-2},ci.mid);if(bot>m1)fillRect(g,{sx,m1,4,bot-m1},ci.body);
    if(ci.flags&4){fillRect(g,{sx,ci.ly0,4,1},ci.mid);fillRect(g,{sx,ci.ly0+1,4,1},ci.dark);}
    if(ci.flags&8){fillRect(g,{sx,ci.ly1,4,1},ci.mid);fillRect(g,{sx,ci.ly1+1,4,1},ci.dark);}
   }
   if(L==1&&k>0&&hh%5==0){   // 中層: 昆布の森の影（2px 幅の茎が 4 節でゆれる）
    const int len=22+int((hh>>8)%44u);const uint16_t kc=rgb565(0x10,0x3A,0x4C);
    for(int q=0;q<4;q++){const int sw=int(std::lround(std::sin(tm*.9f+float(cn)*.7f+q*.8f)*float(q)));fillRect(g,{sx+1+sw,top-(q+1)*len/4,2,len/4+1},kc);
     if(q&1)fillRect(g,{sx+1+sw+((hh>>(q+3))&1?2:-2),top-(q+1)*len/4+3,2,2},kc);}}
   if(L==3&&hh%7==0&&top+8<S.bot[k]){   // 星船の域: 遠くに光る回路と窓（ゆっくり明滅）
    const int ly=top+6+int((hh>>8)%uint32_t(std::max(4,std::min(60,S.bot[k]-top-8))));
    const bool lon=((int(tm*.7f)+int(hh>>16))&3)!=0;px(g,sx+1,ly,(hh>>4)&1?C_P2():col().t,lon?16u:6u);px(g,sx+2,ly,(hh>>4)&1?C_P2():col().t,lon?12u:4u);
    if((hh>>5)%3==0)for(int q=1;q<7;q++)px(g,sx+2+q,ly+((hh>>6)&1?q/2:0),col().t,5u);}
  }
  // 下の端: 20px を Bayer で薄く（奥の海へ溶かす）。手前の山並みに全部隠れるときは省く（prepareFar が判断）
  if(!S.farHid[k]){const uint16_t body=S.farEdge[k];const uint16_t v=g.swapped?swap16(body):body;
   for(int y=std::max(g.y0,S.bot[k]);y<std::min(g.y1,S.bot[k]+20);y++){const int lvl=16-(y-S.bot[k])*16/20;const uint8_t*b=dive3::kBayer4[y&3];uint16_t*row=g.row(y);for(int x=0;x<g.w;x++)if(b[x&3]<lvl)row[x]=v;}}
 }
}
// 暗さの後: 星船の域の遠い光だけをもう一度うすく置く（暗がりの中に遠い回路が光る）
inline void drawFarLights(Surface&g,const Scenery&S,const Game&G,float tm,int cx,int cy){
 if(!S.farOn)return;
 for(int k=0;k<FAR_RANGES;k++){const int col0=fdiv(int(std::floor(cx*kFar[k].par)),4);
  for(int i=0;i<S.ncol;i++){const int top=S.top[k][i];if(top>=S.bot[k]-8||top>=g.h)continue;
   const int sx=i*4-S.off[k];if(layerAtX(G,float(cx+sx))!=3)continue;
   const uint32_t hh=sh2(uint32_t(col0+i+(1<<20)),uint32_t(k*7+5));if(hh%7)continue;
   const int ly=top+6+int((hh>>8)%uint32_t(std::max(4,std::min(60,S.bot[k]-top-8))));
   if(((int(tm*.7f)+int(hh>>16))&3)==0)continue;
   px(g,sx+1,ly,(hh>>4)&1?C_P2():col().t,9u);px(g,sx+2,ly,(hh>>4)&1?C_P2():col().t,5u);}}
}
// ---- 光の筋（水面から差す。0.45 の傾き・ゆっくり揺れる・深さとともに消える）。Bayer の網目で明るい色を置くだけ
inline void drawShafts(Surface&g,const Game&G,float tm,int cx,int cy){
 const float DEPTH=12.f*TILE;if(cy>=int(DEPTH))return;
 const float dim=1.f-std::min(1.f,G.darkNow()/10.f);if(dim<=.05f)return;
 const uint16_t c0=rgb565(0x81,0xF5,0xDB),c1=rgb565(0x38,0xC9,0xCB),c2=rgb565(0x2C,0x97,0xBC);
 const uint16_t v0=g.swapped?swap16(c0):c0,v1=g.swapped?swap16(c1):c1,v2=g.swapped?swap16(c2):c2;
 const float par=.8f;const int fx0=int(std::floor(cx*par));
 for(int s=fdiv(fx0-260,110);s<=fdiv(fx0+g.w+40,110);s++){
  const uint32_t h=sh2(uint32_t(s+8192),77u);if(h%4==0)continue;
  const float sway=std::sin(tm*.35f+float(s)*1.9f)*9.f,pulse=.75f+.25f*std::sin(tm*.6f+float(s)*2.7f);
  const int w=12+int((h>>8)%16u),x0=s*110+int((h>>12)%60u)-fx0+int(std::lround(sway));
  for(int y=std::max(g.y0,-cy);y<g.y1;y++){
   const float wy=float(y+cy);if(wy>=DEPTH)break;
   const float t=wy/DEPTH;const int lvl=int((1.f-t)*std::sqrt(1.f-t)*9.f*pulse*dim);if(lvl<=0)break;
   const int xa=x0+int(wy*.45f*par);const uint16_t v=t<.18f?v0:t<.5f?v1:v2;
   const uint8_t*b=dive3::kBayer4[y&3];uint16_t*row=g.row(y);
   for(int x=std::max(0,xa);x<std::min(g.w,xa+w);x++){const int e=std::min(x-xa,xa+w-1-x);if(b[x&3]<(e<3?lvl*(e+1)/4:lvl))row[x]=v;}
  }
 }
}
// ---- 漂う粒（マリンスノー）。奥と手前の 2 段の視差で、ゆっくり沈みながら流れる
inline void drawSnow(Surface&g,const Game&G,float tm,int cx,int cy){
 const Col&C=col();const uint16_t farc=rgb565(0x4C,0x8C,0xC0);const int n=g.w>400?96:60;
 for(int i=0;i<n;i++){
  const bool nearP=i%3==0;const float par=nearP?1.f:.6f;
  const float y=pmodf(float(i*61)+tm*(nearP?9.f:5.f)+float(i%5)*tm-cy*par,float(g.h));if(int(y)>=g.y1||int(y)+2<g.y0)continue;   // 帯の外の粒は飛ばす（粒は y..y+1 の 2 行まで）
  const float x=pmodf(float(i*97)+std::sin(tm*.4f+i)*6.f-cx*par,float(g.w));
  if(nearP){px(g,int(x),int(y),C.w,A16(.42f));if(i%6==0){px(g,int(x)+1,int(y),C.w,A16(.25f));px(g,int(x),int(y)+1,C.w,A16(.2f));}}else px(g,int(x),int(y),farc,A16(.5f));
 }
}
// ---- 遠くの群れの影・大きな影（鯨・エイ）。開けた水の奥をゆっくり横切る（視差 0.4）
inline void drawFarLife(Surface&g,const Scenery&S,const Game&G,float tm,int cx,int cy){
 const float par=.4f;const int camY=cy+g.h/2,L=layerAtX(G,float(cx+g.w/2));if(L>=3)return;
 static const uint8_t kc[3][3]={{0x18,0x52,0x88},{0x10,0x32,0x64},{0x1A,0x36,0x68}};
 for(int s=L>=2?2:0;s<3;s++){
  const int sy=g.h/2+int(((4.5f+s*3.7f)*TILE-camY)*par);if(sy<-40||sy>g.h+40)continue;
  const float span=float(g.w+300),dir=(s&1)?-1.f:1.f;const float x=pmodf(float(s*211)+tm*(8.f+s*3.f)*dir-cx*par,span)-150.f;
  const uint16_t c=rgb565(kc[s][0],kc[s][1],kc[s][2]);const int n=10+s*3,d=int(dir);
  for(int i=0;i<n;i++){const int fx=int(x)+d*((i*17)%46)-(i%3)*7,fy=sy+((i*7)%6-3)*5+int(std::lround(std::sin(tm*1.4f+i*1.3f)*1.6f));
   fillRect(g,{fx,fy,5,2},c);fillRect(g,{fx+1,fy-1,3,1},c);fillRect(g,{d>0?fx-2:fx+5,fy-1+int(int(tm*5+i)&1),2,3},c);}
 }
 if(!S.ok)return;
 {const float period=64.f,t=pmodf(tm+11.f,period);const int kind=L==0?FAR_WHALE:FAR_MANTA;   // 大きな影: 64 秒に 1 度、40 秒かけて横切る
  if(t<40.f){const int sy=g.h/2+int((8.f*TILE-camY)*.3f)+int(std::lround(std::sin(tm*.5f)*5.f));
   if(sy>-30&&sy<g.h+30)spr(g,S.far[kind],unsigned(tm*(kind==FAR_WHALE?2.f:2.6f)),g.w+60.f-t/40.f*(g.w+140.f),float(sy),false);}}
}
// ---- 開けた水を漂うクラゲ（背景の生き物。捕れない）。180px の升に 1 匹（半分）・視差 0.75・傘が 2 コマで開閉する。glowPass: 深場と星船の域は暗さの後にうすく光る
inline void drawJelly(Surface&g,const Game&G,float tm,int cx,int cy,bool glowPass){
 const float par=.75f;const int G0=180,fx0=int(std::floor(cx*par)),fy0=int(std::floor(cy*par));
 const int L=layerAtX(G,float(cx+g.w/2));if((L>=2)!=glowPass)return;
 const int gyLo=std::max(fdiv(fy0-20,G0),fdiv(fy0+g.y0-190,G0)),gyHi=std::min(fdiv(fy0+g.h+20,G0),fdiv(fy0+g.y1+4,G0));   // 帯に届く升だけ（クラゲは升の上端から約 20〜180px 下・絵は ±16px）
 for(int gy=gyLo;gy<=gyHi;gy++)for(int gx=fdiv(fx0-20,G0);gx<=fdiv(fx0+g.w+20,G0);gx++){
  const uint32_t h=sh2(uint32_t(gx+50000),uint32_t(gy+700));if(h&1)continue;
  const float ph=float(h>>20)*.01f,bob=std::sin(tm*.8f+ph);
  const int x=gx*G0+20+int((h>>8)%140u)-fx0+int(std::lround(std::sin(tm*.21f+ph)*8.f)),y=gy*G0+20+int((h>>14)%140u)-fy0-int(std::lround(bob*6.f));
  const float wy=float(gy*G0+20+int((h>>14)%140u))/par;   // おおよその世界の深さ（開けた水の中だけに出す）
  if(wy<2.5f*TILE||wy>float(dive3::SEA_OFF+1)*TILE)continue;
  const bool open=bob>0;const bool vio=(h>>5)&1;const int big=(h>>6)%3==0?2:0;   // 3 匹に 1 匹は大きい
  const uint16_t c1=glowPass?(vio?C_P2():col().t):(vio?rgb565(0x7C,0x8A,0xDC):rgb565(0x6C,0xBC,0xE0)),c2=glowPass?rgb565(0x4A,0x34,0x9A):rgb565(0x36,0x70,0xAC);
  const unsigned a=glowPass?10u:13u;const int w0=(open?9:7)+big*2,w1=w0+2;
  rect(g,x-w0/2+2,y-2,w0-4,1,c1,a);rect(g,x-w0/2+1,y-1,w0-2,1,c1,a);rect(g,x-w0/2,y,w0,1,c1,a);rect(g,x-w1/2,y+1,w1,2+big/2,c1,a);rect(g,x-w1/2,y+3+big/2,w1,1,c2,a);rect(g,x-w0/2+2,y-1,2,1,col().w,a/2);
  for(int q=0;q<3+big/2;q++){const int tx=x-w0/2+1+q*(w0-2)/(2+big/2)+(open?(q-1):0);for(int j=0;j<((q&1)?7+big:5+big);j++)px(g,tx+(((j+int(tm*3+q))>>1)&1),y+4+big/2+j,j<3?c1:c2,a);}
 }
}
// ---- 暗がりの気配（暗さの後）: 世界に根を持つ光る粒（夜光の虫）と、遠くで瞬く目。暗い所だけ・岩の中には出ない
inline void drawDarkLife(Surface&g,const Game&G,float tm,int cx,int cy){
 const Col&C=col();const float dk=G.darkNow();
 const int G0=96;   // 96px の升に 1 つ（4 割）
 for(int gy=std::max(fdiv(cy,G0),fdiv(cy+g.y0-104,G0));gy<=std::min(fdiv(cy+g.h,G0),fdiv(cy+g.y1+8,G0));gy++)for(int gx=fdiv(cx,G0);gx<=fdiv(cx+g.w,G0);gx++){   // 帯に届く升だけ
  const uint32_t h=sh2(uint32_t(gx+70000),uint32_t(gy+300));if(h%10>=4)continue;
  const float wx=float(gx*G0)+float((h>>8)%96u)+std::sin(tm*.5f+float(h&63))*7.f,wy=float(gy*G0)+float((h>>16)%96u)+std::cos(tm*.37f+float(h&31))*5.f;
  if(dive3::ambient16(wy,dk)>7||solid(int(std::floor(wx/TILE)),int(std::floor(wy/TILE))))continue;
  const float pul=.5f+.5f*std::sin(tm*(1.1f+float((h>>4)&7)*.2f)+float(h>>20));if(pul<.25f)continue;
  const int sx=int(wx)-cx,sy=int(wy)-cy;const uint16_t c=(h>>3)&1?C_P2():C.t;
  px(g,sx,sy,c,A16(.75f*pul));if(pul>.8f){px(g,sx+1,sy,c,5u);px(g,sx,sy-1,c,5u);}
 }
 // 目: 320px の升に 1 組。9 秒の周期のうち 2.4 秒だけ開く（途中で 1 度まばたき）。潜水士のライトの届く所では出ない
 const int E0=320;
 for(int gy=std::max(fdiv(cy,E0),fdiv(cy+g.y0-280,E0));gy<=std::min(fdiv(cy+g.h,E0),fdiv(cy+g.y1,E0));gy++)for(int gx=fdiv(cx,E0);gx<=fdiv(cx+g.w,E0);gx++){
  const uint32_t h=sh2(uint32_t(gx+90000),uint32_t(gy+900)+uint32_t(tm/9.f));
  const float ph=pmodf(tm,9.f);if(ph>2.4f||(ph>1.1f&&ph<1.25f)||h%3==0)continue;
  const float wx=float(gx*E0)+40.f+float((h>>8)%240u),wy=float(gy*E0)+40.f+float((h>>16)%240u);
  if(dive3::ambient16(wy,dk)>4||solid(int(std::floor(wx/TILE)),int(std::floor(wy/TILE)))||solid(int(std::floor((wx+6)/TILE)),int(std::floor(wy/TILE))))continue;
  if(hyp(wx-G.d.x,wy-G.d.y)<G.fx.lightR*1.6f)continue;
  const int sx=int(wx)-cx,sy=int(wy)-cy;const unsigned a=ph<.3f?A16(ph/.3f*.8f):ph>2.1f?A16((2.4f-ph)/.3f*.8f):A16(.8f);
  px(g,sx,sy,C.g,a);px(g,sx+1,sy,C.g,a);px(g,sx+5,sy,C.g,a);px(g,sx+6,sy,C.g,a);
 }
 // 反響ソナーの兜（D2 の報酬）: 暗がりの魚が、ライトの外でもソナーの波紋として見える（2.2 秒の周期で広がる輪と中心の点）。魚 1 匹あたり輪 1 つ・画面の中だけ
 if(G.fx.echo&&dive3::ambient16(G.d.y,dk)<=7){
  for(auto&f:G.fish){const float dx=f.x-G.d.x,dy=f.y-G.d.y;if(dx*dx+dy*dy>380.f*380.f||solid(int(std::floor(f.x/TILE)),int(std::floor(f.y/TILE))))continue;
   if(hyp(dx,dy)<G.fx.lightR*1.2f)continue;const int sx=int(f.x)-cx,sy=int(f.y)-cy;if(sx<-20||sx>g.w+20||sy<-20||sy>g.h+20||sy<g.y0-20||sy>g.y1+20)continue;
   const float ph=pmodf(tm*.45f+float(int(f.x)&7)*.13f,1.f);circ(g,sx,sy,2+int(ph*13.f),C.t,0,0,A16(.55f-.45f*ph));px(g,sx,sy,C.s,A16(.9f-.6f*ph));px(g,sx+1,sy,C.s,A16(.6f-.4f*ph));}
 }
}
}
