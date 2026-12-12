// スペシャルダンジョン D6 結晶の書庫・D7 落ちた軌道塔・D8 核への回廊の部屋（dungeon.hpp の D5 の後ろで読む）。作りは D1〜D5 と同じ（DunRun を当てて作り直しても同じ状態）。
// 海底（9.3KB）は呼び手の変数へ直接作る（DunOps は参照を持つ）。ここの関数は海底を値で持たない＝スタックの枠を増やさない（NRVO）。
//  D6 … 泡の反射で結晶（Crystal）を灯して道を開く。結晶は壁で跳ね返った泡にだけ応える（直射では灯らない）。どの結晶も小部屋の中で、入口は狭い隙間だけ＝床や壁で 1 回跳ね返して届ける。結晶 0＝書庫の塔の広間の小部屋（床の隙間）・結晶 1→2＝閲覧の間（棚の上の小部屋。番号の順に灯す。逆に灯すと消える）・結晶 3＝結晶の温室の小部屋（床の隙間）。D6 の部屋では泡が 3 回まで跳ね返る（dive3.hpp bounceMax）
//  D7 … 部屋ごとに重力（Current の tag 9）の向きが入れ替わる。0 塔の先端＝上へ浮く・1 居住区＝下へ沈む・2 発電区画＝左へ引かれる（発電機の盤で隔壁を開ける）・3 千切れたケーブル＝周期で上下が入れ替わる
//  D8 … 核の脈（drift）が回る回廊。魚が大量。共鳴の盤で核の扉を開け、最深の信号の間で核の信号を読む
#pragma once
// （dive3 の名前空間の中で読む）
// ---- D6 結晶の書庫: 書庫の塔（入口・脇の宝箱・結晶 0）→ 閲覧の間（結晶 1→2）→ 結晶の温室（結晶 3・最奥の宝）。
// 通り道の行: 塔→閲覧 22〜23／閲覧→温室 20〜21
constexpr int D6_SEAM01_R0=22,D6_SEAM12_R0=20;
// 結晶の小部屋（booth）: 3 マス幅の小部屋。左右の壁と天井で囲み、入口は床の 1 マスの隙間（行 25）か壁の低い切れ目だけ。結晶は泡が壁で跳ね返ったときだけ灯る（dive3.hpp crystalShot）ので、狭い入口へ「床や壁で 1〜2 回跳ね返して」届かせる。
// x0=左の壁の列・結晶は x0+2 の列。r0=屋根の上の行・結晶の行 r（屋根は r0〜r-3・壁は r-2〜r）
inline void d6Booth(DunOps&B,int x0,int r0,int r){B.rock(x0,r0,x0+4,r-3);B.rock(x0,r-2,x0,r);B.rock(x0+4,r-2,x0+4,r);}
inline Seabed buildD6Room(int idx,uint64_t seaSeed,const DunRun&run,uint8_t looted){
 Seabed out;DunOps B(out);Seabed&s=B.s;
 if(idx>2)idx=2;
 s.zone=idx;s.layer=4+DUN_D6;s.bio=-1;s.seed=mix64(seaSeed^mix64(uint64_t(idx)+0xd6d6ULL));s.dark=dunDark(DUN_D6,idx);
 const bool lootA=(looted&1)||(run.chests&1),lootB=(looted&2)||(run.chests&2);
 switch(idx){
  case 0:{   // 書庫の塔: 低い大広間と、天井へ立ち上がる塔の吹き抜け。広間の中ほどに反射の小部屋（結晶 0）。塔の上に脇の宝箱
   B.box(2,19,36,25);B.box(37,22,37,23);B.box(4,5,9,19);
   B.rock(4,12,7,12);B.rock(6,15,9,15);B.rock(4,9,6,9);                                          // 塔の書架の板（互い違いに抜ける）
   d6Booth(B,26,19,24);B.rock(21,19,25,21);                                                  // 結晶 0 の小部屋（入口は床の隙間だけ）。広間の天井の張り出しが続く
   B.seamR(D6_SEAM01_R0,D6_SEAM01_R0+1);
   B.door(1,37,22,23,run);                                                                       // 結晶の扉 1（結晶 0 を灯すと開く）
   B.crystal(0,28,24);
   B.at(ObjKind::DunExit,2,22);B.at(ObjKind::Note,4,25,0);
   if(!lootB)B.at(ObjKind::Chest,8,8,1);                                                         // 塔の上の脇の宝箱（データ結晶）。最奥の宝と違って海に 1 回
   B.guard(14.5f,22.5f,4.5f*TILE,.9f*TILE,.7f,0.f,9);                                           // 書庫の司書機
   B.beacons(12,25,34,25);
   B.shard(4,23);B.shard(10,24);B.shard(18,24);B.shard(33,24);B.shard(7,8);B.shard(7,17);B.shard(34,21);B.shard(23,22);
   B.school(16,21,3,40,8);
   s.start=P(3.5f,22.5f);break;}
  case 1:{   // 閲覧の間: 長い閲覧台と書架の間。結晶 1（奥・東）→ 結晶 2（手前・西）の順に灯すと東の扉が開く。逆に灯すと両方消える
   B.box(2,14,37,25);B.rock(8,23,12,25);B.rock(18,22,22,25);B.rock(30,23,34,25);B.rock(5,18,11,18);B.rock(26,17,33,17);
   B.seamL(D6_SEAM01_R0,D6_SEAM01_R0+1);B.seamR(D6_SEAM12_R0,D6_SEAM12_R0+1);
   B.door(2,37,20,21,run);                                                                       // 結晶の扉 2（結晶 1→2 の順）
   B.rock(30,14,30,15);B.rock(34,14,34,16);B.rock(34,17,34,17);                                    // 結晶 1 の小部屋（上の棚の上）: 西の壁（行 16 の低い切れ目が入口）・東の壁。床は棚の岩（行 17）・屋根は天井
   B.rock(6,14,10,14);B.rock(6,15,6,17);B.rock(10,15,10,16);                                       // 結晶 2 の小部屋（西の棚の上）: 屋根・西の壁・東の壁（行 17 の低い切れ目が入口）
   B.crystal(1,32,15);B.crystal(2,8,16);
   B.at(ObjKind::Note,4,25,1);
   B.guard(25.5f,19.5f,5.f*TILE,1.2f*TILE,.6f,1.f,9);
   B.beacons(15,25,26,25);
   B.shard(4,23);B.shard(15,24);B.shard(24,24);B.shard(36,24);B.shard(8,16);B.shard(22,19);B.shard(28,15);B.shard(36,19);
   B.school(20,19,3,50,10);
   s.start=P(3.5f,22.5f);break;}
  default:{  // 結晶の温室: 高いガラスの温室。結晶の植え込みの間を抜けた西の小部屋（結晶 3）と、東の壁の向こうの最奥の宝（結晶の扉 3）
   B.box(2,8,37,25);B.rock(22,18,24,25);B.rock(26,14,27,20);B.rock(16,8,17,13);B.rock(5,13,10,13);
   d6Booth(B,14,19,24);B.rock(32,8,32,21);B.rock(32,25,32,25);
   B.seamL(D6_SEAM12_R0,D6_SEAM12_R0+1);
   B.door(3,32,22,24,run);                                                                       // 結晶の扉 3（結晶 3 を灯すと開く）
   B.crystal(3,16,24);
   if(!lootA)B.at(ObjKind::Chest,35,25,0);
   B.at(ObjKind::Note,4,25,2);
   B.guard(25.5f,11.5f,5.5f*TILE,2.2f*TILE,.5f,0.f,9);
   B.beacons(7,25,28,25);
   B.shard(4,23);B.shard(6,10);B.shard(20,24);B.shard(29,24);B.shard(30,12);B.shard(35,13);B.shard(24,12);B.shard(35,22);
   B.school(24,10,4,60,12);
   s.start=P(1.5f,20.5f);break;}
 }
 if(idx==0){s.exit=P(2.5f,22.5f);s.exitCol=2;s.exitRow=22;}
 s.finalize();
 return out;
}
// ---- D7 落ちた軌道塔: 塔の先端（出口・上へ浮く）→ 居住区（沈む・脇の宝箱）→ 発電区画（左へ引かれる・発電機・隔壁）→ 千切れたケーブル（周期で上下が入れ替わる・最奥の宝）。
// 通り道の行: 先端→居住 22〜23／居住→発電 20〜21／発電→ケーブル 18〜19
constexpr int D7_SEAM01_R0=22,D7_SEAM12_R0=20,D7_SEAM23_R0=18;
inline Seabed buildD7Room(int idx,uint64_t seaSeed,const DunRun&run,uint8_t looted){
 Seabed out;DunOps B(out);Seabed&s=B.s;
 s.zone=idx;s.layer=4+DUN_D7;s.bio=-1;s.seed=mix64(seaSeed^mix64(uint64_t(idx)+0xd7d7ULL));s.dark=dunDark(DUN_D7,idx);
 const bool lootA=(looted&1)||(run.chests&1),lootB=(looted&2)||(run.chests&2);
 switch(idx){
  case 0:{   // 塔の先端: 先の裂けた尖塔の中。上へ浮く（重力が切れかけ）。折れた梁の間を抜ける
   B.box(2,12,37,25);B.rock(10,12,12,19);B.rock(18,21,26,25);B.rock(30,12,37,16);B.rock(15,12,16,15);
   B.gravity(2,12,37,25,0.f,-26.f);
   B.seamR(D7_SEAM01_R0,D7_SEAM01_R0+1);
   B.at(ObjKind::DunExit,2,22);B.at(ObjKind::Note,4,25,0);
   B.guard(14.5f,16.5f,3.f*TILE,2.5f*TILE,.8f,0.f,10);                                          // 漂う破片
   B.beacons(8,25,34,25);
   B.shard(4,23);B.shard(8,14);B.shard(14,22);B.shard(22,19);B.shard(28,24);B.shard(33,20);B.shard(36,24);B.shard(20,14);
   B.school(24,16,3,50,12);
   s.start=P(3.5f,22.5f);break;}
  case 1:{   // 居住区: 小部屋が互い違いに並ぶ。窓の外は暗い海。下へ沈む（床へ押される）。奥の小部屋に脇の宝箱
   B.box(2,10,37,25);B.rock(8,10,8,19);B.rock(16,16,16,25);B.rock(24,10,24,19);B.rock(32,16,32,25);
   B.gravity(2,10,37,25,0.f,44.f);
   B.seamL(D7_SEAM01_R0,D7_SEAM01_R0+1);B.seamR(D7_SEAM12_R0,D7_SEAM12_R0+1);
   B.at(ObjKind::Note,4,25,1);
   if(!lootB)B.at(ObjKind::Chest,35,15,1);                                                      // 姿勢制御の部品（素材）
   B.guard(20.f,12.5f,3.f*TILE,2.f*TILE,.7f,.5f,10);
   B.beacons(5,25,28,25);
   B.shard(5,23);B.shard(12,24);B.shard(20,22);B.shard(28,24);B.shard(35,23);B.shard(12,12);B.shard(28,12);B.shard(35,11);
   B.school(12,22,3,40,8);
   s.start=P(3.5f,22.5f);break;}
  case 2:{   // 発電区画: 巨大なタービンの列。左へ引かれる（逆らって東の隔壁へ）。西の端の盤で発電機を回すと隔壁が開く
   B.box(2,8,37,25);B.rock(12,8,14,17);B.rock(12,21,14,25);B.rock(22,12,24,25);B.rock(30,8,32,20);
   B.gravity(2,8,37,25,-42.f,0.f);
   B.seamL(D7_SEAM12_R0,D7_SEAM12_R0+1);B.seamR(D7_SEAM23_R0,D7_SEAM23_R0+1);
   B.door(1,37,18,19,run);                                                                       // 隔壁（発電機の盤で開く）
   B.at(ObjKind::Switch,5,25,1);
   B.guard(18.f,16.f,2.5f*TILE,3.f*TILE,.9f,0.f,10);
   B.beacons(7,25,27,25);
   B.shard(4,22);B.shard(9,10);B.shard(17,19);B.shard(19,24);B.shard(27,10);B.shard(27,24);B.shard(35,22);B.shard(34,12);
   B.school(18,10,3,50,10);
   s.start=P(1.5f,20.5f);break;}
  default:{  // 千切れたケーブル: 塔から千切れた太いケーブルの束が垂れる広間。周期で上下が入れ替わる。ケーブルの蛇（番人）。最奥の宝
   B.box(2,6,37,25);B.rock(10,14,11,25);B.rock(20,6,21,17);B.rock(28,12,29,25);
   B.gravityFlip(2,6,37,25,70.f,6.f,0.f);
   B.seamL(D7_SEAM23_R0,D7_SEAM23_R0+1);
   if(!lootA)B.at(ObjKind::Chest,34,25,0);
   B.at(ObjKind::Note,4,25,2);
   B.guard(15.5f,12.f,3.5f*TILE,3.5f*TILE,.8f,0.f,11);B.guard(25.f,18.f,3.f*TILE,4.f*TILE,.7f,2.f,11);   // ケーブルの蛇
   B.beacons(6,25,24,25);
   B.shard(5,19);B.shard(8,10);B.shard(15,22);B.shard(24,10);B.shard(25,24);B.shard(32,12);B.shard(35,20);B.shard(32,24);
   B.school(16,20,3,50,12);
   s.start=P(1.5f,18.5f);break;}
 }
 if(idx==0){s.exit=P(2.5f,22.5f);s.exitCol=2;s.exitRow=22;}
 s.finalize();
 return out;
}
// ---- D8 核への回廊: 回廊（出口・魚が大量）→ 核の外郭（核の守り手・共鳴の盤・核の扉）→ 信号の間（最奥の宝・核の信号）。
// 通り道の行: 回廊→外郭 22〜23／外郭→信号 18〜19
constexpr int D8_SEAM01_R0=22,D8_SEAM12_R0=18;
inline Seabed buildD8Room(int idx,uint64_t seaSeed,const DunRun&run,uint8_t looted){
 Seabed out;DunOps B(out);Seabed&s=B.s;
 if(idx>2)idx=2;
 s.zone=idx;s.layer=4+DUN_D8;s.bio=-1;s.seed=mix64(seaSeed^mix64(uint64_t(idx)+0xd8d8ULL));s.dark=dunDark(DUN_D8,idx);
 const bool lootA=(looted&1)||(run.chests&1),lootB=(looted&2)||(run.chests&2);
 switch(idx){
  case 0:{   // 回廊: 核の脈で膨らむ長い管。魚の群れが渦巻く（嵐の稼ぎ時）。核の脈で流れの向きがゆっくり回る
   B.box(2,17,37,25);B.box(6,9,10,17);B.box(28,9,32,17);B.rock(14,21,16,25);B.rock(22,17,24,21);B.rock(33,24,36,25);B.drift(2,9,37,25,34.f,8.f,0.f);
   B.seamR(D8_SEAM01_R0,D8_SEAM01_R0+1);
   B.at(ObjKind::DunExit,2,22);B.at(ObjKind::Note,4,25,0);
   B.school(8,23,8,60,12);B.school(20,19,8,50,10);B.school(30,23,7,50,10);B.school(8,12,7,40,16);B.school(30,12,7,40,16);
   B.at(ObjKind::Tako,12,20);B.at(ObjKind::Tako,26,23);B.at(ObjKind::Ika,19,19);B.at(ObjKind::Ika,31,14);B.at(ObjKind::Ika,8,14);
   B.guard(19.5f,20.5f,6.f*TILE,1.2f*TILE,.8f,0.f,14);                                          // 回廊の稚魚（異星の生き物）
   B.beacons(12,25,30,25);
   B.shard(4,23);B.shard(12,24);B.shard(18,24);B.shard(26,24);B.shard(8,10);B.shard(30,10);B.shard(20,18);B.shard(35,20);B.shard(8,16);B.shard(30,16);
   s.start=P(3.5f,22.5f);break;}
  case 1:{   // 核の外郭: 脈打つ殻の内側。核の守り手が広間を回る。西の盤（共鳴の盤）を押すと東の核の扉が開く
   B.box(2,8,37,25);B.rock(8,12,10,25);B.rock(18,8,20,17);B.rock(18,21,20,25);B.rock(28,12,30,25);B.rock(33,8,34,16);
   B.drift(2,8,37,25,30.f,7.f,1.f);
   B.seamL(D8_SEAM01_R0,D8_SEAM01_R0+1);B.seamR(D8_SEAM12_R0,D8_SEAM12_R0+1);
   B.door(1,37,18,19,run);                                                                       // 核の扉（共鳴の盤で開く）
   B.at(ObjKind::Switch,4,25,1);B.at(ObjKind::Note,24,25,1);
   if(!lootB)B.at(ObjKind::Chest,24,11,1);                                                      // 殻の隙間の脇の宝箱（最高の素材）
   B.guard(14.f,18.f,3.f*TILE,3.f*TILE,.8f,0.f,12);B.guard(25.f,15.f,3.f*TILE,3.f*TILE,.7f,2.f,12);
   B.school(6,22,7,40,10);B.school(14,10,7,50,10);B.school(24,20,8,50,12);B.school(34,22,7,40,10);B.school(25,10,6,40,10);
   B.at(ObjKind::Tako,16,24);B.at(ObjKind::Tako,31,10);B.at(ObjKind::Ika,22,14);B.at(ObjKind::Ika,35,18);
   B.beacons(6,25,16,25);
   B.shard(4,22);B.shard(14,24);B.shard(24,24);B.shard(35,24);B.shard(14,9);B.shard(25,10);B.shard(36,12);B.shard(22,16);B.shard(5,10);B.shard(32,20);
   s.start=P(3.5f,22.5f);break;}
  default:{  // 信号の間: 核の光が満ちる丸い広間。奥に最奥の宝。中央の端末が核の信号。群れが回る
   B.box(2,6,37,25);B.rock(8,23,12,25);B.rock(28,23,32,25);B.rock(14,6,16,10);B.rock(24,6,26,10);
   B.drift(2,6,37,25,26.f,6.f,2.f);
   B.seamL(D8_SEAM12_R0,D8_SEAM12_R0+1);
   if(!lootA)B.at(ObjKind::Chest,35,25,0);
   B.at(ObjKind::Note,20,25,2);
   B.guard(20.f,14.f,7.f*TILE,3.f*TILE,.5f,0.f,13);                                              // 信号の子（異星の生き物）
   B.school(8,18,8,60,14);B.school(20,10,8,60,14);B.school(32,18,8,60,14);B.school(14,21,7,40,10);B.school(27,21,7,40,10);
   B.at(ObjKind::Tako,10,12);B.at(ObjKind::Tako,30,12);B.at(ObjKind::Ika,20,20);B.at(ObjKind::Ika,5,10);B.at(ObjKind::Ika,35,10);
   B.beacons(6,25,22,25);
   B.shard(4,23);B.shard(10,22);B.shard(20,24);B.shard(30,22);B.shard(36,12);B.shard(5,8);B.shard(20,7);B.shard(34,8);B.shard(14,14);B.shard(26,14);
   s.start=P(1.5f,18.5f);break;}
 }
 if(idx==0){s.exit=P(2.5f,22.5f);s.exitCol=2;s.exitRow=22;}
 s.finalize();
 return out;
}
