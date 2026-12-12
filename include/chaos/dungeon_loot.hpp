// スペシャルダンジョンの報酬の表（WORLD_PLAN 4b・4c・4d・4e）。看板の報酬（衣装・設計図の欠片・スーツの改良部品）は初めて踏破した時に必ず 1 回、2 回目からは素材とお金。
// 番号は保存（Campaign の costumes・blueprints・suitParts のビット）と札（dn_c0 など）の名前に使う。D2 以降は表へ足す。
#pragma once
#include <cstdint>
namespace chaos {
constexpr int DunLootCount=8;
struct DunLootDef{const char*jp;const char*perk;};
// 衣装（見た目と小さな特典）。D1: 白鳥丸の船長服（売値 +5%＝Game::sellMul。見た目は潜水・港・結果の色替え）。計画は 8 着＋目標の達成（CostumePlanned）。残りは D2 以降で足す（kCostumes の後ろ）
constexpr int CostumePlanned=8;
inline constexpr DunLootDef kCostumes[]={{"白鳥丸の船長服","売値 +5%"},{"洞窟探検服","空気 +12"},{"研究所の白衣スーツ","ライト +半段"},{"星船の操縦士服","ダッシュの空気 -1"},{"氷の繭スーツ","氷と熱水に 強い"},{"結晶の衣","泡の反射が 長持ち"},{"軌道の宇宙服","重力の乱れに 強い"},{"核の光のスーツ","売値 +8%"}};
// 潜水艇の設計図の欠片（欠片が揃うと建造できる。添字 = 船体の番号 − 1＝submarine.hpp の kHulls の 1〜5）。D1: 漁船改・はくちょう。残りの 4 つは D2 以降の看板の報酬（kDunLoot に足す）で、それまでは工房に「？」と出る
inline constexpr DunLootDef kBlueprints[]={{"漁船改・はくちょうの設計図","倉が広い"},{"エビ型探査艇の設計図","腕とソナー"},{"マンタ型高速艇の設計図","深い区へ速く"},{"深海の鐘の設計図","耐圧"},{"星船の脱出艇の設計図","全部の枠"}};
// スーツの改良部品（兜・空気筒・足ひれ・手袋・背負いの 5 枠）。D1: 手袋（船長の手袋）・D2: 兜（反響ソナーの兜＝暗がりの魚と反響の壁が見える）
inline constexpr DunLootDef kSuitParts[]={{"船長の手袋","網の手"},{"反響ソナーの兜","暗がりを 聞く"},{"防衛の盾","核の回廊の鍵"},{"冷却材の被膜","氷と熱水に 強い"},{"結晶の照準器","泡の反射が 見える"},{"重力の錨","重力の乱れに 強い"},{"姿勢制御","核の回廊の鍵"},{"核の共鳴器","星灯標の空気 +"}};
constexpr int CostumeCount=int(sizeof(kCostumes)/sizeof(kCostumes[0])),BlueprintCount=int(sizeof(kBlueprints)/sizeof(kBlueprints[0])),SuitPartCount=int(sizeof(kSuitParts)/sizeof(kSuitParts[0]));
// ダンジョンごとの報酬（初踏破）。-1=なし
struct DunLootRow{int costume,blueprint,suitPart,suitPart2;};
inline constexpr DunLootRow kDunLoot[DunLootCount]={{0,0,0,-1},{1,-1,1,-1},{2,1,-1,-1},{3,4,2,-1},{4,3,3,-1},{5,-1,4,-1},{6,2,5,6},{7,-1,7,-1}};   // D1 船長服・はくちょう・手袋／D2 洞窟探検服・（設計図なし）・反響ソナーの兜／D3 白衣スーツ・エビ型探査艇・（スーツ部品なし）／D4 操縦士服・星船の脱出艇・防衛の盾／D5 氷の繭スーツ・深海の鐘・冷却材の被膜／D6 結晶の衣・（設計図なし）・結晶の照準器／D7 軌道の宇宙服・マンタ型高速艇・重力の錨と姿勢制御／D8 核の光のスーツ・（設計図なし）・核の共鳴器
// 記録の端末（Note の tag）の数。各ダンジョン 3 本（D1 船倉・機関室・艦橋／D2 入口の洞・広間・坑道／D3 本館・実験棟・橋／D4 格納庫・管制塔・残骸／D5 廊下・冷凍機の部屋・医務室／D6 書庫の塔・閲覧の間・結晶の温室／D7 塔の先端・居住区・発電区画／D8 回廊・核の外郭・信号の間）。ダンジョンごとの先頭の番号は dunNoteBase
constexpr int DunNoteCount=24;
inline constexpr int dunNoteBase(int dun){return dun*3;}   // 保存の dunNotes のビットは、ダンジョン番号×3＋端末の tag
}
