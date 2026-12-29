#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "config.h"
#include "pet.h"

TFT_eSPI tft;
TFT_eSprite petSprite(&tft);
XPT2046_Touchscreen touch(PIN_TOUCH_CS, PIN_TOUCH_IRQ);
Pet ivan;

static constexpr int SW=240, SH=320;
static constexpr int PET_X=60, PET_Y=76, PET_W=120, PET_H=126;
static constexpr uint32_t FRAME_MS=70, HUD_MS=1000, SAVE_MS=300000, TOUCH_GUARD_MS=260;

enum class Mood : uint8_t { Idle, Blink, Eat, Play, Sleep, Sick, Angry, Happy };
struct Motion {
  Mood mood=Mood::Idle;
  uint32_t until=0;
  uint32_t nextBlink=0;
  float bob=0, velocity=0, tilt=0;
  bool blink=false;
};
Motion motion;
uint32_t lastFrame=0, lastHud=0, lastSave=0, lastTouch=0;
bool baseDirty=true, hudDirty=true, spriteReady=false;
char toast[32]="HOLA, SOY IVAN";
uint32_t toastUntil=0;

struct DockItem { int x,w; const char *label; Action action; uint16_t color; };
DockItem dock[] = {
  {8,52,"COMER",Action::Feed,C_MINT},
  {68,52,"JUGAR",Action::Play,C_PEACH},
  {128,52,"DUCHA",Action::Clean,C_BLUE},
  {188,44,"SUEÑO",Action::Sleep,C_LILAC}
};

static uint16_t mix565(uint16_t a,uint16_t b,uint8_t amount) {
  uint8_t ar=(a>>11)&31, ag=(a>>5)&63, ab=a&31;
  uint8_t br=(b>>11)&31, bg=(b>>5)&63, bb=b&31;
  uint8_t r=ar+((int(br)-ar)*amount)/255;
  uint8_t g=ag+((int(bg)-ag)*amount)/255;
  uint8_t bl=ab+((int(bb)-ab)*amount)/255;
  return (r<<11)|(g<<5)|bl;
}
void setToast(const char *msg,uint32_t duration=2200) {
  snprintf(toast,sizeof(toast),"%s",msg);
  toastUntil=millis()+duration; hudDirty=true;
}
void setMood(Mood m,uint32_t duration=900) {
  motion.mood=m; motion.until=millis()+duration;
}
Mood currentMood() {
  if (ivan.sleeping) return Mood::Sleep;
  if (ivan.health<28) return Mood::Sick;
  if (ivan.happiness<20) return Mood::Angry;
  if ((int32_t)(millis()-motion.until)<0) return motion.mood;
  return Mood::Idle;
}
void drawBackground() {
  tft.fillScreen(C_BG);
  // Calm ambient backdrop: soft orbit and floating decorative points.
  tft.fillCircle(198,88,48,C_GLOW);
  tft.fillCircle(198,88,37,C_BG);
  tft.fillCircle(29,176,2,C_DOT);
  tft.fillCircle(210,188,2,C_DOT);
  tft.fillRoundRect(9,8,222,34,13,C_SURFACE);
  tft.setTextColor(C_TEXT,C_SURFACE);
  tft.drawString("IVAN",20,15,4);
  tft.setTextColor(C_MUTED,C_SURFACE);
  const char *stage=ivan.evolution==0?"BEBE":ivan.evolution==1?"JOVEN":"ESTELAR";
  tft.drawRightString(stage,218,19,2);
  tft.fillRoundRect(9,48,222,158,20,C_SURFACE);
  tft.fillRoundRect(15,54,210,146,16,C_SCENE);
  // Horizon / soft environmental layers.
  tft.fillCircle(190,83,17,C_SUN);
  tft.fillRoundRect(15,160,210,40,15,C_GROUND);
  tft.fillCircle(44,166,19,C_GROUND);
  tft.fillCircle(195,166,23,C_GROUND);
  tft.fillRoundRect(9,211,222,28,12,C_SURFACE);
  tft.fillRoundRect(9,245,222,43,12,C_SURFACE);
  tft.fillRoundRect(9,294,222,26,13,C_SURFACE);
  tft.setTextColor(C_MUTED,C_SURFACE);
  tft.drawString("HAMBRE",17,250,1);
  tft.drawString("ANIMO",17,270,1);
  tft.drawString("ENERGIA",128,250,1);
  tft.drawString("HIGIENE",128,270,1);
  for (auto &d:dock) {
    tft.fillRoundRect(d.x,297,d.w,20,9,C_DOCK);
    tft.fillRoundRect(d.x,297,d.w,20,9,mix565(C_DOCK,d.color,55));
    tft.setTextColor(C_TEXT,mix565(C_DOCK,d.color,55));
    tft.drawCentreString(d.label,d.x+d.w/2,303,1);
  }
  baseDirty=false; hudDirty=true;
}
void drawStat(int x,int y,uint8_t value,uint16_t color) {
  tft.fillRoundRect(x,y,91,5,3,C_TRACK);
  int width=(91*(int)value)/100;
  if(width>0) tft.fillRoundRect(x,y,width,5,3,color);
}
void drawHud() {
  if(baseDirty) drawBackground();
  drawStat(17,261,ivan.hunger,C_PEACH);
  drawStat(17,281,ivan.happiness,C_PINK);
  drawStat(128,261,ivan.energy,C_BLUE);
  drawStat(128,281,ivan.hygiene,C_MINT);
  // Small health pip and level progress.
  tft.fillCircle(213,225,4,ivan.health<28?C_RED:C_MINT);
  tft.setTextColor(C_TEXT,C_SURFACE);
  char line[48];
  if((int32_t)(millis()-toastUntil)<0) snprintf(line,sizeof(line),"%s",toast);
  else if(ivan.sleeping) snprintf(line,sizeof(line),"IVAN ESTA DESCANSANDO");
  else if(ivan.health<28) snprintf(line,sizeof(line),"IVAN NECESITA CUIDADOS");
  else snprintf(line,sizeof(line),"NIVEL %u  ·  %u XP",ivan.evolution+1,ivan.xp);
  tft.fillRoundRect(15,216,190,18,8,C_SURFACE2);
  tft.setTextColor(C_TEXT,C_SURFACE2);
  tft.drawCentreString(line,110,220,1);
  hudDirty=false;
}
void drawPetFrame() {
  const uint32_t now=millis();
  Mood mood=currentMood();
  float target=(mood==Mood::Happy)?-2.0f:(mood==Mood::Angry?2.5f:0.0f);
  motion.tilt += (target-motion.tilt)*0.16f;
  float bobTarget=(mood==Mood::Sleep)?-1.0f:((mood==Mood::Play||mood==Mood::Happy)?-7.0f:0.0f);
  motion.velocity+=(bobTarget-motion.bob)*0.20f;
  motion.velocity*=0.72f;
  motion.bob+=motion.velocity;
  petSprite.fillSprite(C_SCENE);
  int bob=(int)motion.bob;
  uint16_t body=ivan.evolution==0?C_MINT:(ivan.evolution==1?C_BODY:C_STAR);
  if(mood==Mood::Sick) body=mix565(body,C_SICK,100);
  if(mood==Mood::Sleep) body=mix565(body,C_LILAC,80);
  int cx=60, cy=78+bob;
  // Ground shadow and body silhouette.
  petSprite.fillEllipse(cx,116,34,5,C_SHADOW);
  petSprite.fillRoundRect(cx-34,cy-24,68,64,25,body);
  petSprite.fillCircle(cx-27,cy-20,12,body);
  petSprite.fillCircle(cx+27,cy-20,12,body);
  // Face mask.
  petSprite.fillRoundRect(cx-24,cy-5,48,34,14,C_FACE);
  bool eyesClosed=(mood==Mood::Sleep)||motion.blink;
  if(eyesClosed) {
    petSprite.drawLine(cx-15,cy+9,cx-7,cy+9,C_INK);
    petSprite.drawLine(cx+7,cy+9,cx+15,cy+9,C_INK);
  } else {
    int eyeH=(mood==Mood::Angry)?4:7;
    petSprite.fillRoundRect(cx-16,cy+2,9,eyeH,4,C_INK);
    petSprite.fillRoundRect(cx+7,cy+2,9,eyeH,4,C_INK);
    petSprite.fillCircle(cx-13,cy+4,2,TFT_WHITE);
    petSprite.fillCircle(cx+10,cy+4,2,TFT_WHITE);
  }
  petSprite.fillCircle(cx-20,cy+19,4,C_CHEEK);
  petSprite.fillCircle(cx+20,cy+19,4,C_CHEEK);
  if(mood==Mood::Angry) {
    petSprite.drawLine(cx-17,cy-2,cx-7,cy+1,C_INK);
    petSprite.drawLine(cx+7,cy+1,cx+17,cy-2,C_INK);
  }
  if(mood==Mood::Sick) {
    petSprite.drawCircle(cx+28,cy-27,3,C_BLUE);
    petSprite.drawCircle(cx+34,cy-34,2,C_BLUE);
  }
  if(mood==Mood::Sleep) {
    petSprite.setTextColor(C_LILAC,C_SCENE);
    petSprite.drawString("z",cx+34,cy-38,2);
    petSprite.drawString("z",cx+43,cy-49,1);
  }
  if(ivan.evolution>=2) {
    petSprite.fillTriangle(cx-10,cy-28,cx,cy-44,cx+10,cy-28,C_SUN);
    petSprite.drawCircle(cx,cy-33,9,C_SUN);
  }
  petSprite.pushSprite(PET_X,PET_Y);
}
void handleAction(Action action) {
  if(action==Action::Sleep) {
    doAction(ivan,ivan.sleeping?Action::Wake:Action::Sleep);
    setMood(ivan.sleeping?Mood::Sleep:Mood::Happy,1200);
    setToast(ivan.sleeping?"DULCES SUENOS":"QUE BIEN VOLVER");
  } else if(action==Action::Feed) {
    doAction(ivan,action); setMood(Mood::Eat,1000); setToast("ÑAM, QUE RICO");
  } else if(action==Action::Play) {
    if(ivan.sleeping) {setToast("ESTOY DURMIENDO");return;}
    if(ivan.energy<12) {setToast("NECESITO DESCANSAR");return;}
    doAction(ivan,action); setMood(Mood::Happy,1200); setToast("ME LO PASO GENIAL");
  } else {
    doAction(ivan,action); setMood(Mood::Happy,800); setToast("GRACIAS POR CUIDARME");
  }
  hudDirty=true;
}
void handleTouch() {
  if(!touch.touched() || millis()-lastTouch<TOUCH_GUARD_MS) return;
  lastTouch=millis();
  TS_Point p=touch.getPoint();
  int sx=constrain(map(p.x,250,3850,0,SW),0,SW-1);
  int sy=constrain(map(p.y,250,3850,0,SH),0,SH-1);
  if(sy>=294 && sy<320) {
    for(auto &d:dock) if(sx>=d.x && sx<d.x+d.w) {handleAction(d.action);return;}
  }
  // Tap Ivan for affection.
  if(sy>=PET_Y && sy<PET_Y+PET_H && sx>=PET_X && sx<PET_X+PET_W) {
    if(!ivan.sleeping) {
      ivan.happiness=min(100,(int)ivan.happiness+3);
      setMood(Mood::Happy,700); setToast("PURR... ME GUSTA");
      savePet(ivan); hudDirty=true;
    }
  }
}
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BACKLIGHT,OUTPUT); digitalWrite(PIN_BACKLIGHT,HIGH);
  tft.init(); tft.setRotation(0); tft.setTextDatum(TL_DATUM);
  SPI.begin(14,12,13,PIN_TOUCH_CS);
  touch.begin(); touch.setRotation(0);
  loadPet(ivan);
  updatePet(ivan);
  petSprite.setColorDepth(16);
  bool spriteOK=petSprite.createSprite(PET_W,PET_H);
  if(!spriteOK) Serial.println("WARN: sin RAM para sprite; se usara render directo");
  motion.nextBlink=millis()+2400;
  drawBackground(); drawHud(); if(spriteReady) drawPetFrame();
  lastFrame=lastHud=lastSave=millis();
}
void loop() {
  const uint32_t now=millis();
  updatePet(ivan);
  handleTouch();
  if((int32_t)(now-motion.nextBlink)>=0) {
    motion.blink=true; motion.nextBlink=now+120;
  } else if(motion.blink && (int32_t)(now-(motion.nextBlink-120))>=0) {
    motion.blink=false; motion.nextBlink=now+2200+(now%1700);
  }
  if(now-lastFrame>=FRAME_MS) {
    lastFrame=now;
    if(spriteReady) drawPetFrame();
    else { /* Low-memory fallback: no full-screen redraw; sprite allocation is preferred. */ }
  }
  if(hudDirty || now-lastHud>=HUD_MS) {
    lastHud=now; drawHud();
  }
  if(now-lastSave>=SAVE_MS) {
    lastSave=now; savePet(ivan);
  }
  // Deliberately no delay(): all work is scheduled from millis().
}
