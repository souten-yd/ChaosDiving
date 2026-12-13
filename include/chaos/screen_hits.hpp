#pragma once
// 新しい画面（CoreS3 320x240）の触る場所。座標は見本 design/docs/redesign/v3/tools/make_screens.py の枠と同じ。
// 絵（src/screens_v3.h）も触り（main.cpp）も同じ表を使うので、見た目の枠と当たり判定はずれない。test_screens.cpp が見本の数字と突き合わせる。
#include "layout.hpp"
namespace chaos::scr {
// ---- 題: どこでも
constexpr HitBox kTitle{0,0,320,240};
// ---- 港（上の札 y=4/26・下のボタン y=186）
enum class Harbor:uint8_t{None,Exit,Gear,Book,Sound,Shop,Dive,Fish,Uki,Skill};
constexpr HitBox hCoins{4,4,62,18},hExit{70,4,32,18},hTide{104,4,112,18},hGear{222,4,40,18},hBook{268,4,48,18},hSound{268,26,48,18},hGain{4,26,62,18};
constexpr HitBox hShop{4,186,74,50},hDive{82,186,74,50},hFish{160,186,74,50},hUki{238,186,78,50},hSkill{4,48,92,18};   // hSkill: 段と星の記憶の札（押すとスキルの画面）
constexpr Harbor harborAt(int x,int y){
 if(hExit.contains(x,y))return Harbor::Exit;if(hGear.contains(x,y))return Harbor::Gear;if(hBook.contains(x,y))return Harbor::Book;if(hSound.contains(x,y))return Harbor::Sound;
 if(hShop.contains(x,y))return Harbor::Shop;if(hDive.contains(x,y))return Harbor::Dive;if(hFish.contains(x,y))return Harbor::Fish;if(hUki.contains(x,y))return Harbor::Uki;if(hSkill.contains(x,y))return Harbor::Skill;
 return Harbor::None;
}
// ---- 共通の下の帯（◀ 港）
constexpr HitBox kBack{0,206,96,34};
// ---- 店: 3 皿の札・店を開ける・名物
constexpr HitBox sCard(int i){return {12+i*102,62,92,88};}
constexpr HitBox sOpen{212,156,96,44},sSpec{208,36,40,18},sCoins{4,36,62,18},sRep{252,36,64,18},sRequest{12,156,194,44};
constexpr int shopCard(int x,int y){for(int i=0;i<3;i++)if(sCard(i).contains(x,y))return i;return -1;}
// ---- 工房: 5 行（装備 2 ページ・rig.hpp の rigAt）・強くする・研究
constexpr HitBox gRow(int i){return {126,26+i*35,188,31};}
constexpr HitBox gUp{8,160,110,36},gLab{180,3,44,18};   // 頁送りは下の帯の ◀ ▶（図鑑と同じ jPrev・jNext）。頁は 6 つ: 装備 2・艇体・艇の部品・スーツ・衣装（workshop_rows.hpp）
constexpr int gearRow(int x,int y){for(int i=0;i<5;i++)if(gRow(i).contains(x,y))return i;return -1;}
// 艇体・艇の部品・スーツ・衣装の頁は 1 頁 6 行（名前 15px＋効果 13px の 2 段・行は 27px・28px 刻み）。要る物の札は左の欄
constexpr HitBox gRow6(int i){return {126,26+i*28,188,27};}
constexpr int gearRow6(int x,int y){for(int i=0;i<6;i++)if(gRow6(i).contains(x,y))return i;return -1;}
// ---- 海図: ここから潜る
constexpr HitBox cGo{208,152,94,48},cScan{196,3,58,18};   // 前・次の区は図鑑と同じ jPrev・jNext（下の帯）
// ---- 図鑑: 8 枚・ページ送り・目標・海図・記録・遊び方
constexpr int kJournalPerPage=8;
constexpr HitBox jCard(int i){return {6+(i%4)*78,30+(i/4)*62,74,58};}
constexpr HitBox jPrev{96,206,64,34},jNext{160,206,64,34},jGoal{240,206,80,34},jMap{96,3,36,18},jRec{136,3,36,18},jHelp{176,3,48,18};
constexpr int journalCard(int x,int y){for(int i=0;i<kJournalPerPage;i++)if(jCard(i).contains(x,y))return i;return -1;}
// ---- 新しい魚: どこでも
constexpr HitBox kNewFish{0,0,320,240};
// ==== 画面の作り直し 2（見本 tools/make_screens2.py・docs/redesign/v3/screens2）。絵は src/screens2_v3.h
// ---- 共通: 下の帯の右（海図 ▶・工房 ▶・見込み ▶・店 ▶）。ページ送りは図鑑と同じ jPrev・jNext
constexpr HitBox kFootR{240,206,80,34};
// ---- 目標・研究室: 2 行の札と、その右のボタン（受け取る・研究する）
constexpr HitBox rRow(int i){return {6,30+i*88,308,82};}
constexpr HitBox rBtn(int i){return {222,50+i*88,86,42};}
constexpr int rowAt(int x,int y){for(int i=0;i<2;i++)if(rRow(i).contains(x,y))return i;return -1;}
constexpr int rowButton(int x,int y){for(int i=0;i<2;i++)if(rBtn(i).contains(x,y))return i;return -1;}
// ---- 研究室: 上の 3 つの見出し（潜水・店・引き上げ）
constexpr HitBox lTab(int i){return i==0?HitBox{66,3,46,18}:i==1?HitBox{116,3,34,18}:HitBox{154,3,62,18};}
constexpr int labTab(int x,int y){for(int i=0;i<3;i++)if(lTab(i).contains(x,y))return i;return -1;}
// ---- ウキ: 4 つの選び（目的・時間・行き先・外す道具）・送り出す（受け取る・強くする）・右上（強化／次）
constexpr HitBox dOpt(int i){return {6+(i%2)*157,30+(i/2)*58,151,54};}
constexpr HitBox dSend{212,148,102,52},dHull{268,3,48,18};
constexpr int droneOpt(int x,int y){for(int i=0;i<4;i++)if(dOpt(i).contains(x,y))return i;return -1;}
// ---- 釣り（F1）。落とす・引き上げ・水面の間は画面のどこでも触れる（左半分＝左へ寄せる・右半分＝右へ寄せる・水面ではタップで弾く）。
// 下の 3 つ（港・強化・投げる／もう一度）は投げていないときだけ。強化の木は ◀▶ で枝を切り替え・強化する（港は同じ fBack）
constexpr HitBox fBack{4,192,72,44},fTree{80,192,84,44},fCast{168,192,148,44},fPrev{4,4,44,26},fNext{272,4,44,26},fBuy{212,192,104,44},fAway{72,138,176,40},fField{0,0,320,240};
// ---- 店の名物: 2 行・店で出す（入／切）・売る
constexpr HitBox spRow(int i){return {12,58+i*74,296,68};}
constexpr HitBox spTog(int i){return {96,94+i*74,112,26};}
constexpr HitBox spSell(int i){return {216,70+i*74,84,44};}
// ---- 嵐の確認（7 日目の最後の潜水）: 潜る・やめる
constexpr HitBox stGo{40,152,112,48},stNo{168,152,112,48};
// ---- 遊び方の案内（見本 tools/make_screens2.py の gdPrev・gdSkip・gdNext）: もどる（2 ページ目から）・とばす・つぎへ（最後は あそぶ）
constexpr HitBox gdPrev{8,172,96,52},gdSkip{112,172,96,52},gdNext{216,172,96,52};
// ---- 保存失敗: 読めない（もう一度・やめる）／保存できない（もう一度保存）
constexpr HitBox sfRetry{40,152,112,48},sfExit{168,152,112,48},sfSave{40,152,240,48};
// ---- スキルツリー（お金で買う 1 枚の地図）: 上の帯に もどる・所持金・全体、中は地図（ドラッグで動かす・マスをタップ）、下は選んだマスの札と「覚える」
constexpr HitBox tBack{4,3,60,18},tCoins{68,3,120,18},tAll{252,3,64,18},tMap{0,22,320,218},tCard{0,158,320,82},tBuy{222,184,92,50};
// ---- 設定（港の「設定」札から開く。音と画質を 1 枚にまとめる）: 音 切・小・大／画質 高・軽・カスタム／細かさ以外の 5 項目（光の筋・遠景・水の色・飾り・漂う粒）。戻るは kBack
constexpr HitBox setSnd(int i){return {60+i*68,30,64,24};}
constexpr HitBox setGfx(int i){return {60+i*68,58,64,24};}   // 0 高・1 軽・2 カスタム
constexpr HitBox setTog(int i){return {8+(i%2)*156,90+(i/2)*26,148,24};}   // 0 光の筋・1 遠景・2 水の色・3 飾り・4 漂う粒
constexpr int setSndAt(int x,int y){for(int i=0;i<3;i++)if(setSnd(i).contains(x,y))return i;return -1;}
constexpr int setGfxAt(int x,int y){for(int i=0;i<3;i++)if(setGfx(i).contains(x,y))return i;return -1;}
constexpr int setTogAt(int x,int y){for(int i=0;i<5;i++)if(setTog(i).contains(x,y))return i;return -1;}
// ---- 結果の段・売上のまとめ: どこでも
constexpr HitBox kResult{0,0,320,240};
}
