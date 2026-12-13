#pragma once
#include <M5Unified.h>
#include "launcher_keys.h"
#include "launcher_touch.h"
#include <ctime>
#include <sys/time.h>
#include "chaos/layout.hpp"
namespace board{
#if defined(APP_BOARD_STOPWATCH)
constexpr bool round=true;
#elif defined(APP_BOARD_CORES3)
constexpr bool round=false;
#else
#error Select board
#endif
inline bool soundBegin(){return M5.Speaker.begin();}
inline void soundVolume(uint8_t v){M5.Speaker.setVolume(v);M5.Speaker.setChannelVolume(0,96);M5.Speaker.setChannelVolume(1,180);}
inline void soundStop(){M5.Speaker.stop();}
inline void soundStop(uint8_t channel){M5.Speaker.stop(channel);}
inline void soundTone(float hz,uint16_t ms,uint8_t channel){if(ms)M5.Speaker.tone(hz,ms,channel,true);}
inline int ox(){return (M5.Display.width()-320)/2;}
inline int oy(){return (M5.Display.height()-240)/2;}
inline constexpr chaos::MenuLayout menuLayout{round};
inline int menuY(int y){return oy()+menuLayout.mapY(y);}
inline int menuTouchY(int y){return menuLayout.unmapY(y-oy());}
inline void init(){auto cfg=M5.config();M5.begin(cfg);if(!round&&M5.Display.width()<M5.Display.height())M5.Display.setRotation((M5.Display.getRotation()+1)%4);if(round)M5.Imu.setAxisOrder(m5::IMU_Class::axis_y_pos,m5::IMU_Class::axis_x_neg,m5::IMU_Class::axis_z_pos);M5.Display.fillScreen(0);}
inline void restoreClock(){setenv("TZ","UTC0",1);tzset();if(time(nullptr)>=1735689600||!M5.Rtc.isEnabled())return;m5::rtc_datetime_t dt;if(!M5.Rtc.getDateTime(&dt)||dt.date.year<2025||dt.date.year>=2100||dt.date.month<1||dt.date.month>12||dt.date.date<1||dt.date.date>31||dt.time.hours>23||dt.time.minutes>59||dt.time.seconds>59)return;tm t{};t.tm_year=dt.date.year-1900;t.tm_mon=dt.date.month-1;t.tm_mday=dt.date.date;t.tm_hour=dt.time.hours;t.tm_min=dt.time.minutes;t.tm_sec=dt.time.seconds;timeval v={mktime(&t),0};settimeofday(&v,nullptr);}
inline uint64_t clock(){auto t=time(nullptr);return t>0?uint64_t(t):0;}
// 指の座標（OS が保存したタッチの補正 cdtouch をかけた画面の座標）。補正が無ければ生の値のまま。
// 補正をかけていなかったため StopWatch では指が約 26 画素下へずれて届き、港の「潜る」の下側を押しても当たらなかった（2026-12-13）
inline void touchPt(const m5::touch_detail_t&d,int&x,int&y){x=d.x;y=d.y;launcher::touchFix(x,y);}
inline bool heldIn(int x0,int y0,int x1,int y1){auto d=M5.Touch.getDetail();int tx,ty;touchPt(d,tx,ty);int x=tx-ox(),y=menuTouchY(ty);return d.isPressed()&&x>=x0&&x<x1&&y>=y0&&y<y1;}
// 新しい画面（丸い画面）: 画面の画素のままの座標。押した瞬間・押している間
// 画面を押した瞬間の画面の座標（USB の試しの命令の仮想のタップ launcher::vtap も同じ道）
inline bool pressAt(int&sx,int&sy){if(launcher::vtapTake(sx,sy))return true;auto d=M5.Touch.getDetail();if(!d.wasPressed())return false;touchPt(d,sx,sy);return true;}   // 仮想のタップ（vtap）は画面の座標なので補正しない
inline bool tapRaw(int&x,int&y){return pressAt(x,y);}
inline bool heldRaw(const chaos::HitBox&b){auto d=M5.Touch.getDetail();int x,y;touchPt(d,x,y);return d.isPressed()&&b.contains(x,y);}
inline bool touchHeld(){return M5.Touch.getDetail().isPressed();}
inline bool divePoint(int&x,int&y){auto d=M5.Touch.getDetail();int tx,ty;touchPt(d,tx,ty);x=tx-ox();y=ty-oy();if(!round)return x>=0&&x<320&&y>=0&&y<240;int dx=tx-M5.Display.width()/2,dy=ty-M5.Display.height()/2;return dx*dx+dy*dy<=217*217;}
inline bool tapDive(int&x,int&y){int sx,sy;if(!pressAt(sx,sy))return false;x=sx-ox();y=sy-oy();if(!round)return x>=0&&x<320&&y>=0&&y<240;int dx=sx-M5.Display.width()/2,dy=sy-M5.Display.height()/2;return dx*dx+dy*dy<=217*217;}
inline bool tap(int&x,int&y){int sx,sy;if(!pressAt(sx,sy))return false;x=sx-ox();y=menuTouchY(sy);if(!round)return x>=0&&x<320&&y>=0&&y<240;return x>=0&&x<320&&y>=-40&&y<274&&chaos::safeCircle(x,sy-oy());}
}
