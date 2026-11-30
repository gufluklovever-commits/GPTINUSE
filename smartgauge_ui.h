#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <Preferences.h>
#include "hw/xpt2046_touch.h"

class SmartGaugeUI {
public:
  SmartGaugeUI(TFT_eSPI& display, Xpt2046Touch& touch, Preferences& prefs);
  void begin();
  void tick();
private:
  enum Page:uint8_t { GAUGE=0,DTC=1,SETTINGS=2 };
  enum Setting:uint8_t { SHIFT=0,TEMP_WARN=1,BATT_WARN=2,BRIGHTNESS=3,SKIN=4,UI_COLOR=5,SETTING_COUNT=6 };
  struct Data { int rpm; float temp,volt,tps,speed,pw,advance,lambda,afr,iat,map,fuel; } data_{};
  TFT_eSPI& tft_; Xpt2046Touch& touch_; Preferences& prefs_;
  Page page_=GAUGE; uint8_t skin_=0, uiColor_=0, selectedCard_=0, mapTab_=0, cardItems_[3]={0,1,2};
  uint16_t shiftRpm_=9000; uint8_t tempWarn_=105,battWarn_=118,brightness_=80;
  float mapTpsMax_=72.5f; uint16_t mapRpmMax_=9800;
  int settingCursor_=0; bool moreSetup_=false, dtcRead_=false,dtcStored_=true;
  uint32_t lastDraw_=0,lastTouch_=0,lastSim_=0; bool touchWasDown_=false;
  static const char* itemName(uint8_t i); float itemValue(uint8_t i); const char* itemUnit(uint8_t i);
  void load(); void save(); void updateSimulation(); void draw(); void drawBackground();
  void drawGauge(); void drawLiveValues(); void drawDtc(); void drawMaps(); void drawSettings(); void drawCards(); void drawNav();
  void drawSkinDigital(); void drawSkinBar(); void drawCard(int x,int y,int w,int h,uint8_t slot);
  float sampleMap(const float grid[4][4], float tpsNorm, float rpmNorm) const;
  void adjustMapAxis(bool tpsAxis, int delta);
  void handleTouch(int x,int y); void changeSetting(int delta); void drawSettingRow(int y,const char* label,const char* value,bool selected); void drawAdjustRow(int y,const char* label,const char* value); void applyTheme();
};
