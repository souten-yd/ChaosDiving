#pragma once
#include <M5Unified.h>
namespace board{
#if defined(APP_BOARD_STOPWATCH)
constexpr bool round=true;
#elif defined(APP_BOARD_CORES3)
constexpr bool round=false;
#else
#error Select board
#endif
inline int ox(){return (M5.Display.width()-320)/2;}
inline int oy(){return (M5.Display.height()-240)/2;}
inline void init(){auto cfg=M5.config();M5.begin(cfg);if(!round)M5.Display.setRotation(1);if(round)M5.Imu.setAxisOrder(m5::IMU_Class::axis_y_pos,m5::IMU_Class::axis_x_neg,m5::IMU_Class::axis_z_pos);M5.Display.fillScreen(0);}
inline bool tap(int&x,int&y){auto d=M5.Touch.getDetail();if(!d.wasPressed())return false;x=d.x-ox();y=d.y-oy();return x>=0&&x<320&&y>=0&&y<240;}
}
