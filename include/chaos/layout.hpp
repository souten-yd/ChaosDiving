#pragma once
#include <array>
#include <cstdint>
namespace chaos {
constexpr int floorDiv(int n,int d){return n>=0?n/d:-((-n+d-1)/d);}
struct MenuLayout {
 bool round=false;
 constexpr int mapY(int y)const{return round?floorDiv(y*6,5)-24:y;}
 constexpr int unmapY(int y)const{return round?floorDiv((y+25)*5-1,6):y;}
};
struct HitBox{int x,y,w,h;constexpr bool contains(int a,int b)const{return a>=x&&a<x+w&&b>=y&&b<y+h;}};
// Shared hit boxes for the visible button rectangles. Gaps never trigger actions.
constexpr HitBox leftBottom{8,194,148,42},rightBottom{164,194,148,42},wideBottom{8,194,304,42};
constexpr int splitButton(int x,int y,HitBox left=leftBottom,HitBox right=rightBottom){
 return left.contains(x,y)?0:right.contains(x,y)?1:-1;
}
constexpr int rowIndex(int x,int y,int rows=2){
 if(x<8||x>=312||y<80)return -1;
 int row=(y-80)/54;
 return row<rows&&(y-80)%54<50?row:-1;
}
constexpr int menuAction(int x,int y,int page){
 int j=rowIndex(x,y);if(j<0)return -1;
 int y0=80+j*54;
 if(page==2){if(HitBox{12,y0+27,188,22}.contains(x,y))return 0;if(HitBox{212,y0+15,96,34}.contains(x,y))return 2;return -1;}
 if(HitBox{112,y0+15,94,34}.contains(x,y))return 1;
 if(HitBox{212,y0+15,96,34}.contains(x,y))return 2;
 if(HitBox{44,y0+15,64,34}.contains(x,y))return 0;
 return -1;
}
enum class HarborAction:uint8_t{Dive,Menu,Fish,Drone,Gear,Book,Sound,Exit,None};
struct HarborButton{HitBox box;HarborAction action;const char* label;};
inline constexpr std::array<HarborButton,8> roundHarbor={{
 {{8,98,148,42},HarborAction::Dive,"DIVE"},{{164,98,148,42},HarborAction::Menu,"MENU"},
 {{8,141,148,42},HarborAction::Fish,"FISH"},{{164,141,148,42},HarborAction::Drone,"DRONE"},
 {{8,184,148,42},HarborAction::Gear,"GEAR"},{{164,184,148,42},HarborAction::Book,"BOOK"},
 {{72,232,88,42},HarborAction::Sound,"SND"},{{164,232,88,42},HarborAction::Exit,"EXIT"}
}};
constexpr HarborAction harborHit(int x,int y){for(auto b:roundHarbor)if(b.box.contains(x,y))return b.action;return HarborAction::None;}
constexpr bool safeCircle(int x,int y,int radius=217){return (x-160)*(x-160)+(y-120)*(y-120)<=radius*radius;}
}
