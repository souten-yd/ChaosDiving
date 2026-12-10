#pragma once
// 新しい画面（CoreS3 320x240）の触る場所。座標は見本 design/docs/redesign/v3/tools/make_screens.py の枠と同じ。
// 絵（src/screens_v3.h）も触り（main.cpp）も同じ表を使うので、見た目の枠と当たり判定はずれない。test_screens.cpp が見本の数字と突き合わせる。
#include "layout.hpp"
namespace chaos::scr {
// ---- 題: どこでも
constexpr HitBox kTitle{0,0,320,240};
// ---- 港（上の札 y=4/26・下のボタン y=186）
enum class Harbor:uint8_t{None,Exit,Gear,Book,Sound,Shop,Dive,Fish,Uki};
constexpr HitBox hCoins{4,4,62,18},hExit{70,4,32,18},hTide{104,4,112,18},hGear{222,4,40,18},hBook{268,4,48,18},hSound{268,26,48,18},hGain{4,26,62,18};
constexpr HitBox hShop{4,186,74,50},hDive{82,186,74,50},hFish{160,186,74,50},hUki{238,186,78,50};
constexpr Harbor harborAt(int x,int y){
 if(hExit.contains(x,y))return Harbor::Exit;if(hGear.contains(x,y))return Harbor::Gear;if(hBook.contains(x,y))return Harbor::Book;if(hSound.contains(x,y))return Harbor::Sound;
 if(hShop.contains(x,y))return Harbor::Shop;if(hDive.contains(x,y))return Harbor::Dive;if(hFish.contains(x,y))return Harbor::Fish;if(hUki.contains(x,y))return Harbor::Uki;
 return Harbor::None;
}
// ---- 共通の下の帯（◀ 港）
constexpr HitBox kBack{0,206,96,34};
// ---- 店: 3 皿の札・店を開ける・名物
constexpr HitBox sCard(int i){return {12+i*102,62,92,88};}
constexpr HitBox sOpen{212,156,96,44},sSpec{208,36,40,18},sCoins{4,36,62,18},sRep{252,36,64,18},sRequest{12,156,194,44};
constexpr int shopCard(int x,int y){for(int i=0;i<3;i++)if(sCard(i).contains(x,y))return i;return -1;}
// ---- 工房: 4 行・強くする・研究
constexpr HitBox gRow(int i){return {126,30+i*34,188,30};}
constexpr HitBox gUp{8,160,110,36},gLab{180,3,44,18};
constexpr int gearRow(int x,int y){for(int i=0;i<4;i++)if(gRow(i).contains(x,y))return i;return -1;}
// ---- 海図: ここから潜る
constexpr HitBox cGo{208,152,94,48};
// ---- 図鑑: 8 枚・ページ送り・目標・海図・記録・遊び方
constexpr int kJournalPerPage=8;
constexpr HitBox jCard(int i){return {6+(i%4)*78,30+(i/4)*62,74,58};}
constexpr HitBox jPrev{96,206,64,34},jNext{160,206,64,34},jGoal{240,206,80,34},jMap{96,3,36,18},jRec{136,3,36,18},jHelp{176,3,48,18};
constexpr int journalCard(int x,int y){for(int i=0;i<kJournalPerPage;i++)if(jCard(i).contains(x,y))return i;return -1;}
// ---- 新しい魚: どこでも
constexpr HitBox kNewFish{0,0,320,240};
}
