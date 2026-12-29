#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "config.h"
#include "pet.h"

TFT_eSPI tft;
XPT2046_Touchscreen touch(PIN_TOUCH_CS, PIN_TOUCH_IRQ);
Pet ivan;
uint32_t lastDraw = 0;
uint32_t lastTouch = 0;
String notice = "¡Hola! Soy Ivan";
uint32_t noticeUntil = 0;

struct Button { int x,y,w,h; const char *label; Action action; };
Button buttons[] = {
  {10,190,104,42,"COMIDA",Action::Feed},
  {122,190,104,42,"JUGAR",Action::Play},
  {10,240,104,42,"LIMPIAR",Action::Clean},
  {122,240,104,42,"DORMIR",Action::Sleep}
};

void rounded(int x,int y,int w,int h,uint16_t c) { tft.fillRoundRect(x,y,w,h,12,c); }
void drawBar(int x,int y,const char *label,uint8_t val,uint16_t color) {
  tft.setTextColor(COLOR_MUTED,COLOR_PANEL); tft.drawString(label,x,y,2);
  tft.fillRoundRect(x+76,y+1,112,9,4,0x39E7);
  tft.fillRoundRect(x+76,y+1,(int)(112*val/100.0f),9,4,color);
}
void drawPet() {
  int bob = (millis()/450)%2 ? 2 : 0;
  uint16_t body = ivan.evolution == 0 ? 0x5DDF : (ivan.evolution == 1 ? 0x7F6D : 0xFC8E);
  if (ivan.sleeping) body = 0x7BFF;
  // Sombra y cuerpo estilo mascota alienígena.
  tft.fillEllipse(120,169,48,8,0x0861);
  tft.fillRoundRect(78,94+bob,84,68,28,body);
  tft.fillCircle(91,106+bob,12,body); tft.fillCircle(149,106+bob,12,body);
  tft.fillRoundRect(92,112+bob,56,36,15,0xFFFF);
  if (ivan.sleeping) {
    tft.drawLine(102,128+bob,113,128+bob,0x1020);
    tft.drawLine(127,128+bob,138,128+bob,0x1020);
    tft.setTextColor(COLOR_ACCENT,COLOR_BG); tft.drawString("Z z",157,89,2);
  } else {
    tft.fillCircle(108,127+bob,5,0x1020); tft.fillCircle(132,127+bob,5,0x1020);
    tft.fillCircle(109,125+bob,2,0xFFFF); tft.fillCircle(133,125+bob,2,0xFFFF);
    tft.drawArc(120,137+bob,9,7,20,160,0x1020,0x1020,true);
  }
  tft.fillCircle(85,139+bob,5,COLOR_PINK); tft.fillCircle(155,139+bob,5,COLOR_PINK);
  if (ivan.evolution == 2) {
    tft.fillTriangle(111,95+bob,120,77+bob,129,95+bob,COLOR_YELLOW);
    tft.drawCircle(120,85+bob,14,COLOR_YELLOW);
  }
}
void drawUI() {
  tft.fillScreen(COLOR_BG);
  rounded(8,7,224,34,COLOR_PANEL);
  tft.setTextColor(COLOR_TEXT,COLOR_PANEL); tft.drawString("IVAN",20,15,4);
  tft.setTextColor(COLOR_MUTED,COLOR_PANEL); tft.drawRightString(ivan.evolution==0?"BEBE":ivan.evolution==1?"JOVEN":"ESTELAR",220,17,2);
  rounded(8,48,224,126,COLOR_PANEL);
  drawPet();
  drawBar(18,58,"HAMBRE",ivan.hunger,COLOR_YELLOW);
  drawBar(18,74,"FELICIDAD",ivan.happiness,COLOR_PINK);
  drawBar(18,90,"ENERGIA",ivan.energy,COLOR_ACCENT);
  drawBar(18,106,"LIMPIEZA",ivan.hygiene,COLOR_GREEN);
  tft.setTextColor(COLOR_MUTED,COLOR_PANEL);
  tft.drawString(String("Edad: ")+String(ivan.ageMinutes/60)+"h  ·  XP "+String(ivan.xp),18,151,2);
  for (auto &b:buttons) {
    uint16_t c = b.action==Action::Feed?0xBDA0:b.action==Action::Play?0x3D7F:b.action==Action::Clean?0x4E8B:0x5A9F;
    rounded(b.x,b.y,b.w,b.h,c);
    tft.setTextColor(TFT_WHITE,c); tft.drawCentreString(b.label,b.x+b.w/2,b.y+14,2);
  }
  rounded(10,291,212,24,0x1926);
  tft.setTextColor(COLOR_TEXT,0x1926);
  String msg = millis()<noticeUntil ? notice : (ivan.sleeping?"Ivan está descansando...":"¡Cuídame para evolucionar!");
  tft.drawCentreString(msg,116,297,2);
}
void showNotice(const String &s) { notice=s; noticeUntil=millis()+2200; }
void handleTouch() {
  if (!touch.touched() || millis()-lastTouch<260) return;
  lastTouch=millis();
  TS_Point p=touch.getPoint();
  // Calibración aproximada para el panel resistivo CYD; ajustar si tu revisión difiere.
  int x=map(p.x, 250, 3850, 0, 320);
  int y=map(p.y, 250, 3850, 0, 240);
  x=constrain(x,0,319); y=constrain(y,0,239);
  // TFT en landscape (320x240): el touch suele venir girado.
  int sx=y, sy=239-x;
  for (auto &b:buttons) if (sx>=b.x && sx<=b.x+b.w && sy>=b.y && sy<=b.y+b.h) {
    if (b.action==Action::Sleep) {
      doAction(ivan,ivan.sleeping?Action::Wake:Action::Sleep);
      showNotice(ivan.sleeping?"Buenas noches, Ivan":"¡Arriba, Ivan!");
    } else if (b.action==Action::Feed) { doAction(ivan,b.action); showNotice("Ñam ñam. ¡Gracias!"); }
    else if (b.action==Action::Play) {
      if (ivan.sleeping) showNotice("Estoy durmiendo...");
      else if (ivan.energy<12) showNotice("Necesito descansar");
      else { doAction(ivan,b.action); showNotice("¡Qué divertido!"); }
    } else { doAction(ivan,b.action); showNotice("¡Mucho más limpio!"); }
    drawUI(); return;
  }
}
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BACKLIGHT,OUTPUT); digitalWrite(PIN_BACKLIGHT,HIGH);
  tft.init(); tft.setRotation(1); tft.setTextDatum(TL_DATUM);
  SPI.begin(14,12,13, PIN_TOUCH_CS);
  touch.begin(); touch.setRotation(1);
  loadPet(ivan);
  updatePet(ivan);
  showNotice("¡Hola! Soy Ivan");
  drawUI();
}
void loop() {
  updatePet(ivan);
  handleTouch();
  if (millis()-lastDraw>500) { lastDraw=millis(); drawUI(); }
  delay(10);
}
