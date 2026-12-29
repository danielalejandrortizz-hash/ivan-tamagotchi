#include "pet.h"
#include <Preferences.h>
#include "config.h"
static Preferences prefs;
static uint8_t clampStat(int v){return (uint8_t)constrain(v,0,100);}
static void awardXP(Pet &p,uint8_t n){p.xp=(uint8_t)min(255,(int)p.xp+n);}
void loadPet(Pet &p){
 prefs.begin("ivan-pet",true);
 p.hunger=prefs.getUChar("hun",72);p.happiness=prefs.getUChar("hap",68);p.energy=prefs.getUChar("eng",64);p.hygiene=prefs.getUChar("hyg",76);p.health=prefs.getUChar("hlth",100);
 p.evolution=prefs.getUChar("evo",0);p.xp=prefs.getUChar("xp",0);p.ageMinutes=prefs.getUInt("age",0);
 p.feedReadyAt=prefs.getUInt("feedAt",0);p.playReadyAt=prefs.getUInt("playAt",0);p.cleanReadyAt=prefs.getUInt("cleanAt",0);
 p.lastTick=millis();p.sleeping=prefs.getBool("sleep",false);prefs.end();
 p.hunger=clampStat(p.hunger);p.happiness=clampStat(p.happiness);p.energy=clampStat(p.energy);p.hygiene=clampStat(p.hygiene);p.health=clampStat(p.health);if(p.evolution>2)p.evolution=2;
}
void savePet(const Pet &p){
 prefs.begin("ivan-pet",false);prefs.putUChar("hun",p.hunger);prefs.putUChar("hap",p.happiness);prefs.putUChar("eng",p.energy);prefs.putUChar("hyg",p.hygiene);prefs.putUChar("hlth",p.health);
 prefs.putUChar("evo",p.evolution);prefs.putUChar("xp",p.xp);prefs.putUInt("age",p.ageMinutes);prefs.putUInt("feedAt",p.feedReadyAt);prefs.putUInt("playAt",p.playReadyAt);prefs.putUInt("cleanAt",p.cleanReadyAt);prefs.putBool("sleep",p.sleeping);prefs.end();
}
void updatePet(Pet &p){
 uint32_t now=millis();if(p.lastTick==0){p.lastTick=now;return;}uint32_t elapsed=now-p.lastTick;if(elapsed<TICK_MS)return;
 uint32_t minutes=min<uint32_t>(elapsed/TICK_MS,1440);p.lastTick+=minutes*TICK_MS;p.ageMinutes+=minutes;
 p.hungerRemainder+=minutes;p.hygieneRemainder+=minutes;p.energyRemainder+=minutes;p.moodRemainder+=minutes;
 uint32_t loss=p.hungerRemainder/7;p.hungerRemainder%=7;p.hunger=clampStat((int)p.hunger-(int)loss);
 loss=p.hygieneRemainder/15;p.hygieneRemainder%=15;p.hygiene=clampStat((int)p.hygiene-(int)loss);
 if(p.sleeping){uint32_t gain=p.energyRemainder/4;p.energyRemainder%=4;p.energy=clampStat((int)p.energy+(int)gain);}
 else{loss=p.energyRemainder/12;p.energyRemainder%=12;p.energy=clampStat((int)p.energy-(int)loss);}
 loss=p.moodRemainder/10;p.moodRemainder%=10;p.happiness=clampStat((int)p.happiness-(int)loss);
 if(p.hunger<18||p.hygiene<15){p.healthRemainder+=minutes;uint32_t damage=p.healthRemainder/10;p.healthRemainder%=10;p.health=clampStat((int)p.health-(int)damage);}
 else if(p.hunger>55&&p.hygiene>55&&p.energy>35){p.healthRemainder+=minutes;uint32_t gain=p.healthRemainder/30;p.healthRemainder%=30;p.health=clampStat((int)p.health+(int)gain);}
 if(p.ageMinutes>=4320&&p.health>25)p.evolution=2;else if(p.ageMinutes>=1440&&p.health>25&&p.evolution<1)p.evolution=1;
}
void doAction(Pet &p,Action a){
 switch(a){
 case Action::Feed:if(p.ageMinutes<p.feedReadyAt||p.hunger>88)break;p.hunger=clampStat(p.hunger+22);p.hygiene=clampStat(p.hygiene-2);p.feedReadyAt=p.ageMinutes+18;awardXP(p,1);break;
 case Action::Play:if(p.sleeping||p.ageMinutes<p.playReadyAt||p.energy<22)break;p.happiness=clampStat(p.happiness+14);p.energy=clampStat(p.energy-18);p.hunger=clampStat(p.hunger-3);p.playReadyAt=p.ageMinutes+12;awardXP(p,2);break;
 case Action::Clean:if(p.ageMinutes<p.cleanReadyAt)break;p.hygiene=clampStat(p.hygiene+24);p.happiness=clampStat(p.happiness+2);p.cleanReadyAt=p.ageMinutes+25;awardXP(p,1);break;
 case Action::Sleep:p.sleeping=true;break;case Action::Wake:p.sleeping=false;break;
 case Action::Game:if(!p.sleeping&&p.energy>=22&&p.ageMinutes>=p.playReadyAt){p.happiness=clampStat(p.happiness+10);p.energy=clampStat(p.energy-15);p.playReadyAt=p.ageMinutes+15;awardXP(p,2);}break;
 }
 savePet(p);
}