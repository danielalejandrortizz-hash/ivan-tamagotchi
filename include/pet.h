#pragma once
#include <Arduino.h>

struct Pet {
  uint8_t hunger = 78;
  uint8_t happiness = 82;
  uint8_t energy = 75;
  uint8_t hygiene = 88;
  uint8_t evolution = 0;
  uint32_t ageMinutes = 0;
  uint32_t lastTick = 0;
  bool sleeping = false;
  uint8_t xp = 0;
};

enum class Action { Feed, Play, Clean, Sleep, Wake, Game };
void loadPet(Pet &p);
void savePet(const Pet &p);
void updatePet(Pet &p);
void doAction(Pet &p, Action action);
