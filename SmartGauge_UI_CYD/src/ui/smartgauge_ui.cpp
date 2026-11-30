#include "ui/smartgauge_ui.h"
#include "config.h"
#include <math.h>

namespace {
constexpr uint16_t BG=0x0841, PANEL=0x10A3, PANEL2=0x18E4, GRID=0x18A4;
uint16_t RED=0xF986, ORANGE=0xFD20, MINT=0x5F7A;
constexpr uint16_t WHITE=0xFFFF, MUTED=0x9CF3;
constexpr uint16_t YELLOW=0xFFE0, DARK=0x0000, BLUE=0x001F;
uint16_t blend565(uint16_t a,uint16_t b,float t){
  t=constrain(t,0.0f,1.0f);
  int ar=(a>>11)&31, ag=(a>>5)&63, ab=a&31;
  int br=(b>>11)&31, bg=(b>>5)&63, bb=b&31;
  return ((int)(ar+(br-ar)*t)<<11)|((int)(ag+(bg-ag)*t)<<5)|(int)(ab+(bb-ab)*t);
}
uint16_t afrTint(float afr){
  // AFR scale: 15.5+ red -> 12.5 green -> 10.0 deep blue.
  if(afr>=15.5f)return 0xF800;
  if(afr>=14.5f)return blend565(0xF800,0xFD20,(15.5f-afr));
  if(afr>=13.5f)return blend565(0xFD20,0xFFE0,14.5f-afr);
  if(afr>=12.5f)return blend565(0xFFE0,0x07E0,13.5f-afr);
  if(afr>=11.25f)return blend565(0x07E0,0x07FF,(12.5f-afr)/1.25f);
  if(afr>=10.0f)return blend565(0x07FF,0x001F,(11.25f-afr)/1.25f);
  return 0x001F;
}
}
SmartGaugeUI::SmartGaugeUI(TFT_eSPI& d,Xpt2046Touch& t,Preferences& p):tft_(d),touch_(t),prefs_(p){}
void SmartGaugeUI::begin(){load();applyTheme();draw();}
void SmartGaugeUI::load(){prefs_.begin("smartui",false);skin_=prefs_.getUChar("skin",0)%3;uiColor_=prefs_.getUChar("uicolor",0)%12;shiftRpm_=constrain(prefs_.getUShort("shift",9000),3000,15000);tempWarn_=constrain(prefs_.getUChar("temp",105),70,130);battWarn_=constrain(prefs_.getUChar("batt",118),100,145);brightness_=constrain(prefs_.getUChar("bright",80),20,100);
  mapTpsMax_=constrain(prefs_.getFloat("mapTps",72.5f),10.0f,100.0f);
  mapRpmMax_=constrain(prefs_.getUShort("mapRpm",9800),1000,15000);
#if BACKLIGHT_DIMMING
  ledcWrite(TFT_BL,(uint32_t)brightness_*255/100);
#endif
  uint8_t a[3]={0,1,2};if(prefs_.getBytesLength("cards")==3&&prefs_.getBytes("cards",a,3)==3)for(int i=0;i<3;i++)cardItems_[i]=a[i]%11;}
void SmartGaugeUI::save(){prefs_.putUChar("skin",skin_);prefs_.putUChar("uicolor",uiColor_);prefs_.putUShort("shift",shiftRpm_);prefs_.putUChar("temp",tempWarn_);prefs_.putUChar("batt",battWarn_);prefs_.putUChar("bright",brightness_);prefs_.putFloat("mapTps",mapTpsMax_);prefs_.putUShort("mapRpm",mapRpmMax_);prefs_.putBytes("cards",cardItems_,3);}
void SmartGaugeUI::applyTheme(){
  // 12 punchy RGB565 palettes: primary edge, secondary highlight, alert.
  static const uint16_t palettes[12][3]={
    {0x5F7A,0xFD20,0xF986}, // mint / orange / red
    {0x07FF,0xF81F,0xF800}, // cyber cyan / magenta / red
    {0x7FE0,0xFFE0,0xF800}, // acid lime / yellow / red
    {0xA81F,0xF81F,0xFD20}, // violet / hot pink / orange
    {0x07E0,0x07FF,0xF800}, // neon green / cyan / red
    {0xFC00,0xFFE0,0xF81F}, // laser orange / yellow / pink
    {0x867F,0x07FF,0xF81F}, // electric purple / cyan / magenta
    {0xFBE0,0xFD20,0xF800}, // gold / orange / red
    {0x051F,0x07FF,0xF81F}, // deep blue / cyan / magenta
    {0xF81F,0xFFE0,0xF800}, // magenta / yellow / red
    {0xAFE5,0x5FEF,0xFD20}, // ice / mint / orange
    {0xFAAA,0xF81F,0xF800}  // coral / pink / red
  };
  MINT=palettes[uiColor_][0]; ORANGE=palettes[uiColor_][1]; RED=palettes[uiColor_][2];
}

const char* SmartGaugeUI::itemName(uint8_t i){static const char* n[]={"COOLANT","VOLTAGE","TPS","SPEED","INJECTOR PW","IGN ADVANCE","LAMBDA 1","INTAKE TEMP","MAP","FUEL LEVEL","GEAR"};return n[i%11];}
const char* SmartGaugeUI::itemUnit(uint8_t i){static const char* u[]={"C","V","%","km/h","ms","deg BTDC","lambda","C","kPa","%","gear"};return u[i%11];}
float SmartGaugeUI::itemValue(uint8_t i){switch(i%11){case 0:return data_.temp;case 1:return data_.volt;case 2:return data_.tps;case 3:return data_.speed;case 4:return data_.pw;case 5:return data_.advance;case 6:return data_.lambda;case 7:return data_.iat;case 8:return data_.map;case 9:return data_.fuel;default:return 4;}}
void SmartGaugeUI::updateSimulation(){uint32_t t=millis();float phase=(t%12000)/12000.0f*6.28318f;data_.rpm=constrain((int)(5200+3900*sin(phase)),850,15000);data_.temp=92+3*sin(phase*.35f);data_.volt=13.8f+.25f*sin(phase*.2f);data_.tps=22+18*(1+sin(phase))*.5f;data_.speed=data_.rpm/105.0f;data_.pw=2.1f+1.1f*(1+sin(phase))*.5f;data_.advance=12+8*sin(phase);data_.lambda=1.00f+.025f*sin(phase*.7f);data_.afr=12.75f+2.75f*sin(phase*.55f);data_.iat=39+3*sin(phase*.3f);data_.map=34+12*(1+sin(phase))*.5f;data_.fuel=76-((t/30000)%20);}
void SmartGaugeUI::tick(){
  updateSimulation();
  uint32_t now=millis();
  bool down=touch_.Pressed();
  if(down&&!touchWasDown_&&now-lastTouch_>180){
    handleTouch(touch_.X(),touch_.Y());
    lastTouch_=now;
  }
  touchWasDown_=down;
  // Refresh only changing value regions. Static artwork is drawn on page changes.
  if(now-lastDraw_>=120){
    if(page_==GAUGE && skin_!=2) drawLiveValues();
    lastDraw_=now;
  }
}
void SmartGaugeUI::drawBackground(){
  tft_.fillScreen(BG);
  if(page_==GAUGE){
    // SKIN1/2/3: DARK CIRCUIT. Keep traces mostly at the outer margins so
    // live digits and the TPS x RPM table remain clean and readable.
    const uint16_t trace=0x2945, glow=0x3D27;
    for(int y=8;y<208;y+=34){
      tft_.drawFastHLine(0,y,7,trace); tft_.drawFastHLine(313,y+8,7,trace);
      tft_.drawLine(7,y,13,y+6,glow); tft_.drawFastVLine(13,y+6,7,trace);
      tft_.drawLine(313,y+8,307,y+14,glow); tft_.drawFastVLine(307,y+14,7,trace);
      tft_.fillCircle(13,y+6,1,MINT); tft_.fillCircle(307,y+14,1,ORANGE);
    }
    // More visible circuit branches in the header/footer gutters.
    for(int x=18;x<310;x+=48){
      tft_.drawFastHLine(x,2,18,trace); tft_.drawFastVLine(x+18,2,5,trace);
      tft_.drawFastHLine(x+18,7,7,glow);
      tft_.drawFastHLine(x,207,12,trace); tft_.drawFastVLine(x+12,202,5,trace);
      tft_.drawCircle(x+27,15,3,glow);
    }
  }else if(page_==DTC){
    // DTC: CARBON TECH. A restrained diagonal weave with a few honeycomb-like
    // edge marks; the central diagnostic panels sit above this texture.
    const uint16_t weave=0x2945, weaveHi=0x39E7;
    for(int y=0;y<216;y+=12){
      for(int x=0;x<320;x+=16){
        int xx=x+((y/12)&1)*8;
        tft_.drawLine(xx,y,xx+5,y+5,weave);
        tft_.drawLine(xx+8,y+5,xx+13,y+10,weaveHi);
      }
    }
    for(int x=4;x<320;x+=32){
      tft_.drawFastVLine(x,4,10,0x4A69); tft_.drawFastHLine(x,14,8,0x4A69);
      tft_.drawFastVLine(x+8,202,10,0x4A69); tft_.drawFastHLine(x,202,8,0x4A69);
    }
  }else{
    // All SETUP sub-pages: CYBER GRID, with fine grid lines and neon corner
    // brackets. Row cards are opaque, preserving contrast for the settings.
    const uint16_t grid=0x2945, corner=0x4A69;
    for(int x=0;x<320;x+=16)tft_.drawFastVLine(x,0,216,grid);
    for(int y=0;y<216;y+=16)tft_.drawFastHLine(0,y,320,grid);
    for(int x=6;x<320;x+=48){
      tft_.drawFastHLine(x,4,12,corner); tft_.drawFastVLine(x,4,8,corner);
      tft_.drawFastHLine(x,208,12,corner); tft_.drawFastVLine(x+12,200,8,corner);
    }
    // Subtle diagonal scan accents in the side gutters.
    for(int y=36;y<192;y+=24){tft_.drawLine(1,y,9,y+8,0x4A69);tft_.drawLine(318,y,310,y+8,0x4A69);}
  }
  tft_.drawFastHLine(0,25,320,RED);tft_.drawFastHLine(0,26,320,ORANGE);
  tft_.drawFastHLine(0,212,320,RED);tft_.drawFastHLine(0,213,320,ORANGE);
}
void SmartGaugeUI::draw(){drawBackground();if(page_==GAUGE)drawGauge();else if(page_==DTC)drawDtc();else drawSettings();drawNav();}
void SmartGaugeUI::drawGauge(){
  if(skin_==2){drawMaps();return;}
  tft_.setTextColor(MINT,BG);tft_.setTextSize(1);tft_.setCursor(10,7);tft_.print("SMARTGAUGE  /  LIVE SIMULATION");
  tft_.setTextColor(WHITE,BG);tft_.setCursor(256,7);tft_.printf("SKIN %d",skin_+1);
  if(skin_==0){drawSkinDigital();drawCards();}
  else {drawSkinBar();drawCards();}
}
void SmartGaugeUI::drawLiveValues(){
  // AFR readout sits in the upper-right corner of the RPM panel on both skins.
  tft_.fillRect(264,41,44,15,BG);
  tft_.setTextSize(1);tft_.setTextColor(afrTint(data_.afr),BG);
  tft_.setCursor(266,43);tft_.printf("%.1f",data_.afr);
  if(skin_==0){
    // Erase only the RPM glyph area; preserve the panel, labels and borders.
    tft_.fillRect(18,56,224,42,BG);
    tft_.setTextColor(WHITE,BG);tft_.setTextSize(5);tft_.setCursor(22,58);tft_.printf("%5d",data_.rpm);
  }else{
    // Update each REV segment independently without repainting the whole screen.
    const int x=18,y=68,w=284,h=22;
    for(int i=0;i<15;i++){
      uint16_t c=i<7?WHITE:i<10?YELLOW:i<13?ORANGE:RED;
      int sx=x+i*19;
      tft_.fillRoundRect(sx,y,16,h,3,(data_.rpm>=i*1000)?c:PANEL2);
      tft_.drawRoundRect(sx,y,16,h,3,0x7BEF);
    }
    tft_.fillRect(16,96,130,28,BG);
    tft_.setTextColor(WHITE,BG);tft_.setTextSize(3);tft_.setCursor(18,98);tft_.printf("%5d",data_.rpm);
  }
  // Card captions and frames remain untouched; only the live numeric field changes.
  const int x[3]={8,114,220};
  for(int i=0;i<3;i++){
    int cx=x[i];
    tft_.fillRect(cx+5,160,82,27,PANEL);
    tft_.setTextColor(WHITE,BG);tft_.setTextSize(2);
    float v=itemValue(cardItems_[i]);
    tft_.setCursor(cx+7,161);
    if(cardItems_[i]==6)tft_.printf("%.2f",v);
    else if(cardItems_[i]==1||cardItems_[i]==4||cardItems_[i]==5)tft_.printf("%.1f",v);
    else tft_.printf("%.0f",v);
  }
}
void SmartGaugeUI::drawSkinDigital(){tft_.drawRoundRect(8,34,304,94,6,MINT);tft_.drawRoundRect(10,36,300,90,5,ORANGE);tft_.setTextColor(MUTED,BG);tft_.setTextSize(1);tft_.setCursor(18,43);tft_.print("ENGINE SPEED / RPM");tft_.setTextColor(MUTED,BG);tft_.setCursor(240,43);tft_.print("AFR");tft_.setTextColor(WHITE,BG);tft_.setTextSize(5);tft_.setCursor(22,58);tft_.printf("%5d",data_.rpm);tft_.setTextColor(MINT,BG);tft_.setTextSize(2);tft_.setCursor(254,83);tft_.print("RPM");tft_.setTextSize(1);tft_.setTextColor(ORANGE,BG);tft_.setCursor(18,112);tft_.printf("SHIFT LIMIT  %u RPM",shiftRpm_);}
void SmartGaugeUI::drawSkinBar(){tft_.drawRoundRect(8,34,304,94,6,MINT);tft_.drawRoundRect(10,36,300,90,5,ORANGE);tft_.setTextColor(MUTED,BG);tft_.setTextSize(1);tft_.setCursor(18,43);tft_.print("REV CONTROL  /  0 - 15000 RPM");tft_.setTextColor(MUTED,BG);tft_.setCursor(240,43);tft_.print("AFR");int x=18,y=68,w=284,h=22;for(int i=0;i<15;i++){uint16_t c=i<7?WHITE:i<10?YELLOW:i<13?ORANGE:RED;int sx=x+i*19;tft_.fillRoundRect(sx,y,16,h,3,(data_.rpm>=i*1000)?c:PANEL2);tft_.drawRoundRect(sx,y,16,h,3,0x7BEF);}tft_.setTextColor(WHITE,BG);tft_.setTextSize(3);tft_.setCursor(18,98);tft_.printf("%5d",data_.rpm);tft_.setTextColor(MINT,BG);tft_.setTextSize(1);tft_.setCursor(220,108);tft_.printf("SHIFT %u",shiftRpm_);}
void SmartGaugeUI::drawCards(){const int x[3]={8,114,220};for(int i=0;i<3;i++)drawCard(x[i],136,92,68,i);}
void SmartGaugeUI::drawCard(int x,int y,int w,int h,uint8_t slot){bool sel=slot==selectedCard_;uint16_t edge=sel?ORANGE:MINT;/* transparent card body: let the page background show through */tft_.drawRoundRect(x,y,w,h,5,edge);tft_.drawRoundRect(x+2,y+2,w-4,h-4,4,sel?RED:0x3268);tft_.setTextColor(MUTED);tft_.setTextSize(1);tft_.setCursor(x+7,y+8);tft_.print(itemName(cardItems_[slot]));tft_.setTextColor(WHITE);tft_.setTextSize(2);tft_.setCursor(x+7,y+25);float v=itemValue(cardItems_[slot]);if(cardItems_[slot]==6)tft_.printf("%.2f",v);else if(cardItems_[slot]==1||cardItems_[slot]==4||cardItems_[slot]==5)tft_.printf("%.1f",v);else tft_.printf("%.0f",v);tft_.setTextColor(MINT);tft_.setTextSize(1);tft_.setCursor(x+7,y+51);tft_.print(itemUnit(cardItems_[slot]));tft_.setTextColor(ORANGE);tft_.setCursor(x+w-19,y+8);tft_.print("+");}
void SmartGaugeUI::drawDtc(){tft_.setTextColor(MINT,BG);tft_.setTextSize(1);tft_.setCursor(10,8);tft_.print("DIAGNOSTIC / TROUBLE CODES");tft_.drawRoundRect(10,34,300,42,5,MINT);tft_.setTextColor(WHITE,BG);tft_.setTextSize(2);tft_.setCursor(20,47);tft_.print(dtcRead_?"SCAN COMPLETE":"READY TO SCAN");tft_.setTextColor(MUTED,BG);tft_.setTextSize(1);tft_.setCursor(20,88);tft_.print("SIMULATED ECU DIAGNOSTIC DATA");tft_.drawRoundRect(10,106,300,66,5,dtcStored_?ORANGE:MINT);tft_.setTextColor(dtcStored_?ORANGE:MINT,BG);tft_.setTextSize(2);tft_.setCursor(22,119);tft_.print(dtcStored_&&dtcRead_?"P0118  /  STORED":"NO ACTIVE CODES");tft_.setTextColor(MUTED,BG);tft_.setTextSize(1);tft_.setCursor(22,150);tft_.print(dtcRead_?"Coolant temperature sensor circuit (demo)":"Press READ to run demo scan");tft_.fillRoundRect(12,179,142,27,5,ORANGE);tft_.fillRoundRect(166,179,142,27,5,RED);tft_.setTextColor(DARK,ORANGE);tft_.setCursor(54,189);tft_.print("READ DTC");tft_.setTextColor(WHITE,RED);tft_.setCursor(207,189);tft_.print("CLEAR");}
// Bilinear interpolation over a 4x4 calibration surface. This samples smooth
// values between the anchor cells instead of snapping to the nearest bin.
float SmartGaugeUI::sampleMap(const float grid[4][4], float tpsNorm, float rpmNorm) const {
  tpsNorm=constrain(tpsNorm,0.0f,1.0f); rpmNorm=constrain(rpmNorm,0.0f,1.0f);
  float gx=tpsNorm*3.0f, gy=rpmNorm*3.0f;
  int x0=(int)floorf(gx), y0=(int)floorf(gy);
  int x1=min(x0+1,3), y1=min(y0+1,3);
  float tx=gx-x0, ty=gy-y0;
  float a=grid[x0][y0]+(grid[x0][y1]-grid[x0][y0])*ty;
  float b=grid[x1][y0]+(grid[x1][y1]-grid[x1][y0])*ty;
  return a+(b-a)*tx;
}

void SmartGaugeUI::adjustMapAxis(bool tpsAxis, int delta) {
  if(tpsAxis) mapTpsMax_=constrain(mapTpsMax_+delta*2.5f,10.0f,100.0f);
  else mapRpmMax_=constrain((int)mapRpmMax_+delta*250,1000,15000);
  save(); draw();
}

void SmartGaugeUI::drawMaps(){
  tft_.fillRect(0,0,320,24,BG);
  // SKIN3: one selectable TPS x RPM table at a time.
  static const float afrGrid[4][4]={
    {14.7f,14.4f,14.2f,14.0f},{14.2f,13.8f,13.4f,13.1f},
    {13.7f,13.1f,12.8f,12.6f},{13.2f,12.8f,12.5f,12.3f}};
  static const float injGrid[4][4]={
    {1.00f,1.25f,1.55f,1.80f},{1.65f,2.10f,2.55f,2.90f},
    {2.40f,3.00f,3.65f,4.10f},{3.10f,3.85f,4.55f,5.10f}};
  static const float ignGrid[4][4]={
    {10.0f,18.0f,25.0f,28.0f},{8.0f,16.0f,23.0f,26.0f},
    {6.0f,13.0f,19.0f,22.0f},{4.0f,10.0f,15.0f,18.0f}};
  const char* tabs[3]={"AFR","INJ","IGN"};
  const uint16_t tabColors[3]={ORANGE,MINT,RED};

  tft_.setTextSize(1);
  tft_.setTextColor(MINT,BG); tft_.setCursor(8,7); tft_.print("TPS MAX");
  tft_.setTextColor(WHITE,BG); tft_.setCursor(52,7); tft_.printf("%.1f",mapTpsMax_);
  tft_.setTextColor(ORANGE,BG); tft_.setCursor(104,7); tft_.print("-/+");
  tft_.setTextColor(MINT,BG); tft_.setCursor(169,7); tft_.print("RPM MAX");
  tft_.setTextColor(WHITE,BG); tft_.setCursor(222,7); tft_.printf("%u",mapRpmMax_);
  tft_.setTextColor(ORANGE,BG); tft_.setCursor(282,7); tft_.print("-/+");

  for(int i=0;i<3;i++){
    int x=8+i*104; bool active=(mapTab_==i);
    uint16_t fill=active?tabColors[i]:PANEL;
    tft_.fillRoundRect(x,29,96,25,5,fill);
    tft_.drawRoundRect(x,29,96,25,5,tabColors[i]);
    tft_.setTextColor(active?DARK:WHITE,fill);
    tft_.setCursor(x+37,38); tft_.print(tabs[i]);
  }

  const float (*grid)[4]=(mapTab_==0)?afrGrid:((mapTab_==1)?injGrid:ignGrid);
  const int cellX=57, cellW=42, cellY=91, cellH=18;
  uint16_t edge=tabColors[mapTab_];
  /* transparent map panel body */
  tft_.drawRoundRect(6,61,308,145,5,edge);
  tft_.setTextColor(edge); tft_.setCursor(12,67);
  if(mapTab_==0)tft_.print("AFR TABLE");
  else if(mapTab_==1)tft_.print("INJECTOR PULSE / ms");
  else tft_.print("IGNITION ADVANCE / deg BTDC");
  tft_.setTextColor(MUTED); tft_.setCursor(12,80); tft_.print("TPS");
  for(int c=0;c<6;c++){
    uint16_t rpm=(uint32_t)mapRpmMax_*c/5;
    int cx=cellX+c*cellW;
    tft_.setTextColor(MUTED);tft_.setCursor(cx+2,80);
    if(rpm>=1000)tft_.printf("%.1fk",rpm/1000.0f);else tft_.printf("%u",rpm);
  }
  for(int r=0;r<6;r++){
    float tps=mapTpsMax_*r/5.0f;
    int ry=cellY+r*cellH;
    tft_.setTextColor(WHITE);tft_.setCursor(12,ry+5);tft_.printf("%.1f",tps);
    for(int c=0;c<6;c++){
      float value=sampleMap(grid,r/5.0f,c/5.0f);
      uint16_t fill;
      if(mapTab_==0)fill=afrTint(value);
      else if(mapTab_==1)fill=blend565(0x001F,0x07FF,constrain((value-1.0f)/4.2f,0.0f,1.0f));
      else fill=blend565(0x001F,0xFFE0,constrain(value/30.0f,0.0f,1.0f));
      int cx=cellX+c*cellW;
      tft_.fillRoundRect(cx,ry,cellW-2,cellH-2,2,fill);
      tft_.drawRoundRect(cx,ry,cellW-2,cellH-2,2,0x7BEF);
      tft_.setTextColor((mapTab_==0&&value<12.0f)?WHITE:DARK,fill);
      tft_.setCursor(cx+4,ry+5);
      if(mapTab_==0)tft_.printf("%.1f",value);
      else if(mapTab_==1)tft_.printf("%.2f",value);
      else tft_.printf("%.1f",value);
    }
  }
  tft_.setTextColor(MUTED,BG);tft_.setCursor(8,210);
  tft_.print("SKIN3  /  TPS x RPM  /  BILINEAR INTERPOLATION");
}

void SmartGaugeUI::drawSettingRow(int y,const char* label,const char* value,bool selected){uint16_t c=selected?ORANGE:MINT;/* transparent setup row body */tft_.drawRoundRect(10,y,300,34,6,c);tft_.drawRoundRect(11,y+1,298,32,5,c);tft_.setTextColor(WHITE);tft_.setTextSize(1);tft_.setCursor(20,y+12);tft_.print(label);tft_.setCursor(21,y+12);tft_.print(label);tft_.setTextColor(MINT);tft_.setCursor(151,y+12);tft_.print(value);}
void SmartGaugeUI::drawAdjustRow(int y,const char* label,const char* value){
  drawSettingRow(y,label,value,false);
  // Large, high-contrast +/- hit targets.
  tft_.fillRoundRect(232,y+3,32,28,5,PANEL2);tft_.drawRoundRect(232,y+3,32,28,5,ORANGE);
  tft_.fillRoundRect(270,y+3,38,28,5,PANEL2);tft_.drawRoundRect(270,y+3,38,28,5,MINT);
  tft_.setTextColor(WHITE,PANEL2);tft_.setTextSize(2);tft_.setCursor(242,y+8);tft_.print("-");tft_.setCursor(281,y+8);tft_.print("+");tft_.setTextSize(1);
}
void SmartGaugeUI::drawSettings(){
  tft_.setTextColor(MINT,BG);tft_.setTextSize(1);tft_.setCursor(10,8);tft_.print(moreSetup_?"MORE SETUP / ADVANCED OPTIONS":"SETUP / QUICK SETTINGS");tft_.setCursor(11,8);tft_.print(moreSetup_?"MORE SETUP / ADVANCED OPTIONS":"SETUP / QUICK SETTINGS");
  char v[28];
  if(!moreSetup_){
    snprintf(v,sizeof(v),"SKIN %u / 3",skin_+1);drawAdjustRow(43,"GAUGE SKIN",v);
    snprintf(v,sizeof(v),"%u %%",brightness_);drawAdjustRow(86,"DISPLAY BRIGHTNESS",v);
    tft_.fillRoundRect(10,135,300,54,7,PANEL);tft_.drawRoundRect(10,135,300,54,7,ORANGE);tft_.drawRoundRect(12,137,296,50,6,MINT);
    tft_.setTextColor(WHITE);tft_.setTextSize(2);tft_.setCursor(91,154);tft_.print("MORE SETUP");
    tft_.setTextColor(MUTED,BG);tft_.setTextSize(1);tft_.setCursor(22,197);tft_.print("SHIFT / WARNINGS / UI COLOR / MORE");
  }else{
    snprintf(v,sizeof(v),"%u RPM",shiftRpm_);drawAdjustRow(38,"SHIFT RPM",v);
    snprintf(v,sizeof(v),"%u C",tempWarn_);drawAdjustRow(76,"TEMP WARNING",v);
    snprintf(v,sizeof(v),"%.1f V",battWarn_/10.0f);drawAdjustRow(114,"BATTERY WARNING",v);
    snprintf(v,sizeof(v),"COLOR %02u / 12",uiColor_+1);drawAdjustRow(152,"UI COLOR THEME",v);
    tft_.fillRoundRect(10,192,62,20,4,PANEL2);tft_.drawRoundRect(10,192,62,20,4,ORANGE);tft_.setTextColor(WHITE,PANEL2);tft_.setCursor(21,199);tft_.print("BACK");
    static const uint16_t swatches[12]={0x5F7A,0x07FF,0x7FE0,0xA81F,0x07E0,0xFC00,0x867F,0xFBE0,0x051F,0xF81F,0xAFE5,0xFAAA};
    for(int i=0;i<12;i++){tft_.fillRoundRect(84+i*18,195,14,12,2,swatches[i]);if(i==uiColor_)tft_.drawRoundRect(82+i*18,193,18,16,3,WHITE);}
    tft_.setTextColor(MUTED,BG);tft_.setCursor(84,184);tft_.print("12 NEON UI THEMES");
  }
}
void SmartGaugeUI::drawNav(){const char* labels[]={"GAUGE","DTC","SETUP"};for(int i=0;i<3;i++){int x=5+i*105;uint16_t c=(page_==i)?ORANGE:MINT;uint16_t fill=(page_==i)?0x5104:PANEL;tft_.fillRoundRect(x,218,98,19,4,fill);tft_.drawRoundRect(x,218,98,19,4,c);tft_.setTextColor(WHITE);tft_.setTextSize(1);tft_.setCursor(x+34,224);tft_.print(labels[i]);}}
void SmartGaugeUI::changeSetting(int d){
  if(!moreSetup_){
    if(settingCursor_==0)skin_=(skin_+1)%3;
    else brightness_=constrain((int)brightness_+d*5,20,100);
  }else{
    switch(settingCursor_){
      case SHIFT:shiftRpm_=constrain((int)shiftRpm_+d*250,3000,15000);break;
      case TEMP_WARN:tempWarn_=constrain((int)tempWarn_+d,70,130);break;
      case BATT_WARN:battWarn_=constrain((int)battWarn_+d,100,145);break;
      case UI_COLOR:uiColor_=(uiColor_+12+(d>0?1:-1))%12;applyTheme();break;
    }
  }
#if BACKLIGHT_DIMMING
  ledcWrite(TFT_BL,(uint32_t)brightness_*255/100);
#endif
  save();
}
void SmartGaugeUI::handleTouch(int x,int y){
  if(y>=216){if(x<108)page_=GAUGE;else if(x<213)page_=DTC;else{page_=SETTINGS;moreSetup_=false;settingCursor_=0;}draw();return;}
  if(page_==GAUGE){
    if(skin_==2){
      if(y<24){if(x<155)adjustMapAxis(true,(x<78)?-1:1);else adjustMapAxis(false,(x<238)?-1:1);return;}
      if(y>=29&&y<=56){mapTab_=constrain(x/104,0,2);draw();return;}
    }else if(y>=136&&y<=205){int slot=constrain((x-8)/106,0,2);selectedCard_=slot;cardItems_[slot]=(cardItems_[slot]+1)%11;save();}
    draw();return;
  }
  if(page_==DTC){if(y>=178){if(x<160){dtcRead_=true;dtcStored_=true;}else{dtcStored_=false;dtcRead_=true;}}draw();return;}
  if(page_==SETTINGS){
    if(!moreSetup_){
      if(y>=43&&y<77){settingCursor_=0;if(x>=230)changeSetting(x<267?-1:1);else changeSetting(1);}
      else if(y>=86&&y<122){settingCursor_=1;if(x>=230)changeSetting(x<267?-1:1);}
      else if(y>=135&&y<190){moreSetup_=true;settingCursor_=0;}
    }else{
      if(y>=38&&y<72){settingCursor_=SHIFT;if(x>=230)changeSetting(x<267?-1:1);}
      else if(y>=76&&y<110){settingCursor_=TEMP_WARN;if(x>=230)changeSetting(x<267?-1:1);}
      else if(y>=114&&y<148){settingCursor_=BATT_WARN;if(x>=230)changeSetting(x<267?-1:1);}
      else if(y>=152&&y<188){settingCursor_=UI_COLOR;if(x>=230)changeSetting(x<267?-1:1);}
      else if(y>=190&&x<65){moreSetup_=false;}
    }
    draw();
  }
}
