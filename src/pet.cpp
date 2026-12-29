#include "pet.h"
#include <Preferences.h>
#include "config.h"

static Preferences prefs;
static uint8_t clampStat(int v){return (uint8_t)constrain(v,0,100);}\nstatic uint32_t maxOne(uint32_t v){return v==0?1:v;}
static void awardXP(Pet &p,uint8_t amount){
  uint16_t total=(uint16_t)p.xp+amount;
  while(total>=40 && p.evolution<2){total-=40;p.evolution++;}
  p.xp=(uint8_t)min<uint16_t>(total,255);
}
void loadPet(Pet &p){
  prefs.begin("ivan-pet",true);
  p.hunger=prefs.getUChar("hun",78); p.happiness=prefs.getUChar("hap",82);
  p.energy=prefs.getUChar("eng",75); p.hygiene=prefs.getUChar("hyg",88);
  p.health=prefs.getUChar("hlth",100); p.evolution=prefs.getUChar("evo",0);
  p.xp=prefs.getUChar("xp",0); p.ageMinutes=prefs.getUInt("age",0);
  p.lastTick=millis(); p.sleeping=prefs.getBool("sleep",false);
  prefs.end();
  p.hunger=clampStat(p.hunger);p.happiness=clampStat(p.happiness);
  p.energy=clampStat(p.energy);p.hygiene=clampStat(p.hygiene);
  p.health=clampStat(p.health);if(p.evolution>2)p.evolution=2;
}
void savePet(const Pet &p){
  prefs.begin("ivan-pet",false);
  prefs.putUChar("hun",p.hunger);prefs.putUChar("hap",p.happiness);
  prefs.putUChar("eng",p.energy);prefs.putUChar("hyg",p.hygiene);
  prefs.putUChar("hlth",p.health);prefs.putUChar("evo",p.evolution);
  prefs.putUChar("xp",p.xp);prefs.putUInt("age",p.ageMinutes);
  prefs.putBool("sleep",p.sleeping);
  prefs.end();
}
void updatePet(Pet &p){
  uint32_t now=millis();
  if(p.lastTick==0){p.lastTick=now;return;}
  uint32_t elapsed=now-p.lastTick;
  if(elapsed<TICK_MS)return;
  // Preserve sub-minute remainder and use fractional accumulators to avoid integer-rate stalls.
  uint32_t minutes=min<uint32_t>(elapsed/TICK_MS,1440);
  p.lastTick+=minutes*TICK_MS;
  p.ageMinutes+=minutes;
  p.hungerRemainder+=minutes;
  p.hygieneRemainder+=minutes;
  p.energyRemainder+=minutes;
  p.moodRemainder+=minutes;
  uint32_t hungerLoss=p.hungerRemainder/1; p.hungerRemainder%=1;
  uint32_t hygieneLoss=p.hygieneRemainder/4; p.hygieneRemainder%=4;
  uint32_t energyUnits=p.energyRemainder/2; p.energyRemainder%=2;
  uint32_t moodLoss=p.moodRemainder/3; p.moodRemainder%=3;
  p.hunger=clampStat((int)p.hunger-(int)hungerLoss);
  p.hygiene=clampStat((int)p.hygiene-(int)hygieneLoss);
  if(p.sleeping)p.energy=clampStat((int)p.energy+(int)minutes*2);
  else p.energy=clampStat((int)p.energy-(int)energyUnits);
  p.happiness=clampStat((int)p.happiness-(int)moodLoss);
  if(p.hunger<25 || p.hygiene<20){
    p.health=clampStat((int)p.health-(int)max<uint32_t>(1,minutes/8));
    p.happiness=clampStat((int)p.happiness-1);
  } else if(p.hunger>65 && p.hygiene>60 && p.energy>45){
    p.healthRemainder+=minutes;\n    uint32_t gain=p.healthRemainder/12; p.healthRemainder%=12;\n    p.health=clampStat((int)p.health+(int)gain);
  }
  if(p.evolution==0 && p.ageMinutes>=180)p.evolution=1;
  if(p.evolution==1 && p.ageMinutes>=720)p.evolution=2;
}
void doAction(Pet &p,Action a){
  switch(a){
    case Action::Feed:
      p.hunger=clampStat(p.hunger+28);p.hygiene=clampStat(p.hygiene-2);
      awardXP(p,2);break;
    case Action::Play:
      if(!p.sleeping && p.energy>=12){
        p.happiness=clampStat(p.happiness+20);p.energy=clampStat(p.energy-12);
        p.hunger=clampStat(p.hunger-5);awardXP(p,3);
      }break;
    case Action::Clean:
      p.hygiene=clampStat(p.hygiene+32);p.happiness=clampStat(p.happiness+4);
      awardXP(p,1);break;
    case Action::Sleep:p.sleeping=true;break;
    case Action::Wake:p.sleeping=false;break;
    case Action::Game:
      if(!p.sleeping && p.energy>=8){
        p.happiness=clampStat(p.happiness+12);p.energy=clampStat(p.energy-8);
        awardXP(p,5);
      }break;
  }
  if(p.hunger>35 && p.hygiene>35)p.health=clampStat(p.health+2);
  savePet(p);
}
