#pragma once
#include <stdint.h>
#ifndef TOUCH_Z_MIN
#define TOUCH_Z_MIN 150
#endif
class Xpt2046Touch {
public:
  Xpt2046Touch(int cs,int clk,int din,int dout);
  void begin(); bool Pressed();
  uint16_t X() const{return x_;} uint16_t Y() const{return y_;}
  void setCal(int xmin,int xmax,int ymin,int ymax,int xres,int yres,bool axis);
private:
  int cs_,clk_,din_,dout_,xmin_=0,xmax_=4095,ymin_=0,ymax_=4095,xres_=320,yres_=240;
  bool axis_=true; uint16_t x_=0,y_=0,z_=0;
  uint16_t read12(uint8_t cmd); uint16_t median5(uint8_t cmd);
};
