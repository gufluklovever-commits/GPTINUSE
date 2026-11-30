#include <Arduino.h>
#include <TFT_eSPI.h>
#include <Preferences.h>
#include "config.h"
#include "hw/xpt2046_touch.h"
#include "ui/smartgauge_ui.h"

static TFT_eSPI tft;
static Xpt2046Touch touch(TOUCH_CS_PIN,TOUCH_CLK_PIN,TOUCH_DIN_PIN,TOUCH_DOUT_PIN);
static Preferences prefs;
static SmartGaugeUI ui(tft,touch,prefs);

void setup(){
  Serial.begin(115200);
  tft.init();
  tft.setRotation(1);                 // 320x240 landscape
  pinMode(TFT_BL,OUTPUT);
#if BACKLIGHT_DIMMING
  ledcAttachChannel(TFT_BL,5000,8,8);
  delayMicroseconds(500);
#else
  digitalWrite(TFT_BL,HIGH);
#endif
  touch.begin();
  touch.setCal(TOUCH_CAL_XMIN,TOUCH_CAL_XMAX,TOUCH_CAL_YMIN,TOUCH_CAL_YMAX,UI_WIDTH,UI_HEIGHT,TOUCH_CAL_AXIS);
  ui.begin();
  Serial.println("SmartGauge UI Only - CYD ready (simulated values)");
}
void loop(){ui.tick();delay(8);}
