#pragma once
#include <Arduino.h>

struct Pet {
  uint8_t hunger=78, happiness=82, energy=75, hygiene=88, health=100;
  uint8_t evolution=0, xp=0;
  uint32_t ageMinutes=0, lastTick=0;
  uint32_t hungerRemainder=0, hygieneRemainder=0, energyRemainder=0, moodRemainder=0, healthRemainder=0;
  uint32_t feedReadyAt=0, playReadyAt=0, cleanReadyAt=0;
  bool sleeping=false;
};
enum class Action { Feed, Play, Clean, Sleep, Wake, Game };
void loadPet(Pet &p);
void savePet(const Pet &p);
void updatePet(Pet &p);
void doAction(Pet &p,Action action);
