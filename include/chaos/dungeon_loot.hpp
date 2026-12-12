// スペシャルダンジョンの報酬の表（WORLD_PLAN 4b・4c・4d・4e）。看板の報酬（衣装・設計図の欠片・スーツの改良部品）は初めて踏破した時に必ず 1 回、2 回目からは素材とお金。
// 番号は保存（Campaign の costumes・blueprints・suitParts のビット）と札（dn_c0 など）の名前に使う。D2 以降は表へ足す。
#pragma once
#include <cstdint>
namespace chaos {
constexpr int DunLootCount=1;
struct DunLootDef{const char*jp;const char*perk;};
// 衣装（見た目と小さな特典）。D1: 白鳥丸の船長服（売値 +5%＝Game::sellMul。見た目は潜水・港・結果の色替え）。計画は 8 着＋目標の達成（CostumePlanned）。残りは D2 以降で足す（kCostumes の後ろ）
constexpr int CostumePlanned=8;
inline constexpr DunLootDef kCostumes[]={{"白鳥丸の船長服","売値 +5%"}};
// 潜水艇の設計図の欠片（欠片が揃うと建造できる。添字 = 船体の番号 − 1＝submarine.hpp の kHulls の 1〜5）。D1: 漁船改・はくちょう。残りの 4 つは D2 以降の看板の報酬（kDunLoot に足す）で、それまでは工房に「？」と出る
inline constexpr DunLootDef kBlueprints[]={{"漁船改・はくちょうの設計図","倉が広い"},{"エビ型探査艇の設計図","腕とソナー"},{"マンタ型高速艇の設計図","深い区へ速く"},{"深海の鐘の設計図","耐圧"},{"星船の脱出艇の設計図","全部の枠"}};
// スーツの改良部品（兜・空気筒・足ひれ・手袋・背負いの 5 枠）。D1: 手袋
inline constexpr DunLootDef kSuitParts[]={{"船長の手袋","網の手"}};
constexpr int CostumeCount=int(sizeof(kCostumes)/sizeof(kCostumes[0])),BlueprintCount=int(sizeof(kBlueprints)/sizeof(kBlueprints[0])),SuitPartCount=int(sizeof(kSuitParts)/sizeof(kSuitParts[0]));
// ダンジョンごとの報酬（初踏破）。-1=なし
struct DunLootRow{int costume,blueprint,suitPart;};
inline constexpr DunLootRow kDunLoot[DunLootCount]={{0,0,0}};
// 記録の端末（Note の tag）の数。D1 は 3 本（船倉・機関室・艦橋）。ダンジョンごとの先頭の番号は dunNoteBase
constexpr int DunNoteCount=3;
}
