#pragma once
// 新しい画面の触る場所・丸い画面（StopWatch 466x466）。座標は画面の画素（左上が 0,0・中心 233,233）。
// 名前は CoreS3 の表（screen_hits.hpp の chaos::scr）と同じ。main.cpp の触りは 1 つの本体で、機種ごとに表だけを替える（同じ操作が同じ結果になる）。
// 決まり: 押す場所は 48px 以上・円の内側（半径 217）に収まる・同じ画面の中で重ならない（test_screens.cpp が確かめる）。
// 見本は docs/redesign/v3/screens_round（作り方 tools/make_screens_round.py）。絵は src/screens_round.h。
#include "screen_hits.hpp"
namespace chaos::scrr {
using chaos::scr::Harbor;
constexpr int kSize=466,kCenter=233,kSafe=217;
constexpr bool inSafe(const HitBox&b){   // 四隅が円の内側
 auto in=[](int x,int y){return (x-kCenter)*(x-kCenter)+(y-kCenter)*(y-kCenter)<=kSafe*kSafe;};
 return in(b.x,b.y)&&in(b.x+b.w-1,b.y)&&in(b.x,b.y+b.h-1)&&in(b.x+b.w-1,b.y+b.h-1);
}
// ---- 題・新しい魚・結果: どこでも
constexpr HitBox kTitle{0,0,kSize,kSize},kNewFish{0,0,kSize,kSize},kResult{0,0,kSize,kSize};
// ---- 共通: 下の 2 つ（左＝もどる・右＝その画面の行き先）と、左右の端のページ送り（◀ ▶。ボタン B・A でも同じ）
constexpr HitBox kBack{138,378,92,48},kFootR{236,378,92,48},jPrev{24,185,48,96},jNext{394,185,48,96};
// ---- 港（見本 stopwatch_01_harbor: 上の札・下の 4 つ。工房・図鑑・音・出るは絵の左右の端）
constexpr HitBox hCoins{144,40,62,18},hTide{210,40,112,18},hGain{202,62,62,18};
constexpr HitBox hShop{70,312,74,52},hDive{154,336,74,52},hFish{238,336,74,52},hUki{322,312,74,52};
constexpr HitBox hGear{25,185,48,48},hBook{25,237,48,48},hSound{393,185,48,48},hExit{393,237,48,48};
constexpr HitBox hSkill{150,104,166,48};   // 段と星の記憶の札（押すとスキルの画面）
constexpr Harbor harborAt(int x,int y){
 if(hExit.contains(x,y))return Harbor::Exit;if(hGear.contains(x,y))return Harbor::Gear;if(hBook.contains(x,y))return Harbor::Book;if(hSound.contains(x,y))return Harbor::Sound;
 if(hShop.contains(x,y))return Harbor::Shop;if(hDive.contains(x,y))return Harbor::Dive;if(hFish.contains(x,y))return Harbor::Fish;if(hUki.contains(x,y))return Harbor::Uki;if(hSkill.contains(x,y))return Harbor::Skill;
 return Harbor::None;
}
// ---- 店: 3 皿の札・店を開ける・名物（右下）
constexpr HitBox sCard(int i){return {85+i*102,100,92,88};}
constexpr HitBox sOpen{165,250,136,52},sSpec=kFootR,sCoins{168,58,62,18},sRep{234,58,64,18},sRequest{85,196,296,46},sCoins1{202,58,62,18};
constexpr int shopCard(int x,int y){for(int i=0;i<3;i++)if(sCard(i).contains(x,y))return i;return -1;}
// ---- 工房: 5 行（2 ページ・rig.hpp の rigAt）・強くする・ページ・研究（右下）
constexpr HitBox gRow(int i){return {85,80+i*50,296,48};}
constexpr HitBox gUp{85,330,190,48},gLab=kFootR;   // 押す場所は 48px 以上（行 5 本＋下に 強くする）。頁送りは左右の端の jPrev・jNext（ボタン B・A でも）。頁は 6 つ（workshop_rows.hpp）
constexpr int gearRow(int x,int y){for(int i=0;i<5;i++)if(gRow(i).contains(x,y))return i;return -1;}
// 艇体・艇の部品・スーツ・衣装の頁は 1 頁 6 行（行の高さ 40。素材の札は行の下・強くするの上）
constexpr HitBox gRow6(int i){return {85,78+i*41,296,39};}
constexpr int gearRow6(int x,int y){for(int i=0;i<6;i++)if(gRow6(i).contains(x,y))return i;return -1;}
// ---- 海図: ここから潜る・信号／地図（右下）。前・次の区は jPrev・jNext
constexpr HitBox cGo{285,234,102,56},cScan=kFootR;
// ---- 図鑑: 8 枚・海図・記録・遊び方・目標（右下）
constexpr int kJournalPerPage=8;
constexpr HitBox jCard(int i){return {77+(i%4)*78,90+(i/4)*62,74,58};}
constexpr HitBox jMap{79,272,100,48},jRec{183,272,100,48},jHelp{287,272,100,48},jGoal=kFootR;
constexpr int journalCard(int x,int y){for(int i=0;i<kJournalPerPage;i++)if(jCard(i).contains(x,y))return i;return -1;}
// ---- 目標・研究室: 2 行の札と、その右のボタン
constexpr HitBox rRow(int i){return {79,112+i*88,308,82};}
constexpr HitBox rBtn(int i){return {295,132+i*88,86,48};}
constexpr int rowAt(int x,int y){for(int i=0;i<2;i++)if(rRow(i).contains(x,y))return i;return -1;}
constexpr int rowButton(int x,int y){for(int i=0;i<2;i++)if(rBtn(i).contains(x,y))return i;return -1;}
// ---- 研究室: 上の 3 つの見出し（潜水・店・引き上げ）
constexpr HitBox lTab(int i){return {109+i*84,58,80,48};}
constexpr int labTab(int x,int y){for(int i=0;i<3;i++)if(lTab(i).contains(x,y))return i;return -1;}
// ---- ウキ: 4 つの選び・送り出す（受け取る・強くする）・強化／次（右下）
constexpr HitBox dOpt(int i){return {79+(i%2)*157,92+(i/2)*58,151,54};}
constexpr HitBox dSend{165,264,136,52},dHull=kFootR;
constexpr int droneOpt(int x,int y){for(int i=0;i<4;i++)if(dOpt(i).contains(x,y))return i;return -1;}
// ---- 釣り（F1）。名前と意味は CoreS3 の表と同じ。強化の木の ◀▶ は左右の端（jPrev・jNext。ボタン B・A でも切り替わる）
constexpr HitBox fBack{138,378,92,48},fTree{236,378,92,48},fCast{143,316,180,56},fPrev=jPrev,fNext=jNext,fBuy{143,316,180,52},fAway{143,244,180,48},fField{0,0,kSize,kSize};
// ---- 店の名物: 2 行・店で出す（入／切）・売る
constexpr HitBox spRow(int i){return {85,96+i*102,296,96};}
constexpr HitBox spTog(int i){return {169,138+i*102,112,48};}
constexpr HitBox spSell(int i){return {289,138+i*102,86,48};}
// ---- 嵐の確認: 潜る・やめる
constexpr HitBox stGo{89,236,140,56},stNo{237,236,140,56};
// ---- スキル（名前と意味は CoreS3 の表と同じ）。行は 48px・振り直しは上（残りの点も出す）・強くするは右下（kFootR）
// ---- スキルツリー: 地図（ドラッグ・マスをタップ）・選んだマスの札・覚える。もどる=kBack・全体=kFootR
constexpr HitBox tBack=kBack,tAll=kFootR,tCoins{133,34,200,26},tMap{58,84,350,284},tCard{48,270,370,100},tBuy{292,296,112,58};
// ---- 設定（1 枚目: 音 切・小・大／画質 高・中・軽／カスタム ›。2 枚目: 6 つの項目。戻るは kBack。押す場所は 48px 以上・円の内側）
constexpr HitBox setSnd(int i){return {140+i*72,100,68,48};}
constexpr HitBox setGfx(int i){return {140+i*72,160,68,48};}   // 0 高・1 中・2 軽
constexpr HitBox setCus{153,236,160,48};
constexpr HitBox setTog(int i){return {78+(i%2)*160,110+(i/2)*56,150,48};}   // 0 細かさ・1 光の筋・2 遠景・3 水の色・4 飾り・5 漂う粒
constexpr int setSndAt(int x,int y){for(int i=0;i<3;i++)if(setSnd(i).contains(x,y))return i;return -1;}
constexpr int setGfxAt(int x,int y){for(int i=0;i<3;i++)if(setGfx(i).contains(x,y))return i;return -1;}
constexpr int setTogAt(int x,int y){for(int i=0;i<6;i++)if(setTog(i).contains(x,y))return i;return -1;}
// ---- 遊び方の案内・保存失敗（名前は CoreS3 の表と同じ）
constexpr HitBox gdPrev{79,310,96,52},gdSkip{185,310,96,52},gdNext{291,310,96,52};
constexpr HitBox sfRetry{89,270,140,56},sfExit{237,270,140,56},sfSave{89,270,288,56};
}
