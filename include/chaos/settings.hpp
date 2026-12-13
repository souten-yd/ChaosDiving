#pragma once
// 設定の画面（港から開く・音と画質）の決まり。画面の絵（src/settings_v3.h）・触りと保存（src/main.cpp）・試験（test/test_settings.cpp）が同じ表を使う。
// 画質の項目（ビット）は src/dive_v3.h の v3fw::gfxLevel・gfxCustom と同じ（main.cpp の static_assert が突き合わせる）。
// 潜水の中では替えない（画質は潜水へ入るとき applyGfx が読む）。保存は NVS chaosdiving の gfx（プリセット）・gfxc（項目）・sound。
#include <cstdint>
namespace chaos::gfxset {
// 項目（ビット）。省く見た目は 1 が立っている。GfxHalf は世界を 233 で描いて 2 倍（StopWatch だけ。CoreS3 は効かない）
constexpr uint8_t kHalf=0x20,kShafts=1,kWash=2,kFar=4,kDeco=8,kDrift=16,kMask=0x3F;
enum Level:uint8_t{High=0,Mid=1,Lite=2,Custom=3};
constexpr uint8_t preset(int k){return k==0?uint8_t(0):k==1?kHalf:uint8_t(kHalf|kShafts|kWash|kFar);}   // dive_v3.h の gfxPreset と同じ
struct Gfx{uint8_t level,custom;};
constexpr uint8_t opts(Gfx g){return g.level<=2?preset(g.level):uint8_t(g.custom&kMask);}
// 決まり: プリセットを押す → level=k・custom=preset(k)。項目を押す → いまの項目のそのビットを反転・level=カスタム。カスタム（CoreS3 の札）→ いまの項目のままカスタム
constexpr Gfx pickPreset(int k){return {uint8_t(k),preset(k)};}
constexpr Gfx toggle(Gfx g,uint8_t bit){return {Custom,uint8_t((opts(g)^bit)&kMask)};}
constexpr Gfx pickCustom(Gfx g){return {Custom,opts(g)};}
constexpr bool drawn(Gfx g,uint8_t bit){return (opts(g)&bit)==0;}   // 入＝描く（ビットが立っていない）
// 画面に出す項目。StopWatch は 6 つ（細かさ・光の筋・遠景・水の色・飾り・漂う粒）、CoreS3 は細かさが無いので 5 つ。順は効き目の大きい順（上ほど速くなる）
constexpr uint8_t kItemsRound[6]={kHalf,kShafts,kFar,kWash,kDeco,kDrift};
constexpr uint8_t kItemsFlat[5]={kShafts,kFar,kWash,kDeco,kDrift};
// CoreS3 の見せ方: 中が保存されていたら高として見せる（細かさが無いので中は高と同じ）
constexpr int shownPreset(Gfx g,bool round){return g.level==Custom?-1:(!round&&g.level==Mid)?int(High):int(g.level);}
// プリセットの目安の fps（StopWatch の画面に小さく出す。実測のおおよそ）。浅い所〜中ほど（区 2・8）の値を丸めた。深い所（区 11）はおよそ 3〜4 割落ちる
// 2026-12-13 実測（0.9.30・中と軽は CoreS3 相当）: 高 12.2/11.3/8.5・中 15.8/15.0/10.8・軽 18.0/16.8/12.2（区 2/8/11）
// 2026-12-13 実測（高も CoreS3 相当・なめらか、警告の縁 B）: 高 14.1/13.0/11.1・中 15.6/12.9（揺れ。前は 15.0）/11.7・軽 17.8/16.6/13.6
constexpr int kFps[3]={13,15,17};
// 保存の鍵（NVS 名前空間 chaosdiving）
constexpr const char* kKeyLevel="gfx",*kKeyCustom="gfxc",*kKeySound="sound";
// 札の束（spr_gfx.cds）。港の「設定」の札だけ港の画面が引く。取れないとき（素材が無い）港の札は今までの「音」のままで、押すと音を切り替える
constexpr const char* kPack="spr_gfx.cds",*kPlSet="g_set";
}
