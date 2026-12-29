#include "pet.h"
#include <Preferences.h>
#include "config.h"

static Preferences prefs;
static uint8_t clampStat(int v) { return (uint8_t)constrain(v, 0, 100); }

void loadPet(Pet &p) {
  prefs.begin("ivan-pet", true);
  p.hunger = prefs.getUChar("hun", 78);
  p.happiness = prefs.getUChar("hap", 82);
  p.energy = prefs.getUChar("eng", 75);
  p.hygiene = prefs.getUChar("hyg", 88);
  p.evolution = prefs.getUChar("evo", 0);
  p.xp = prefs.getUChar("xp", 0);
  p.ageMinutes = prefs.getUInt("age", 0);
  p.lastTick = prefs.getUInt("tick", millis());
  p.sleeping = prefs.getBool("sleep", false);
  prefs.end();
  p.hunger = clampStat(p.hunger); p.happiness = clampStat(p.happiness);
  p.energy = clampStat(p.energy); p.hygiene = clampStat(p.hygiene);
}

void savePet(const Pet &p) {
  prefs.begin("ivan-pet", false);
  prefs.putUChar("hun", p.hunger); prefs.putUChar("hap", p.happiness);
  prefs.putUChar("eng", p.energy); prefs.putUChar("hyg", p.hygiene);
  prefs.putUChar("evo", p.evolution); prefs.putUChar("xp", p.xp);
  prefs.putUInt("age", p.ageMinutes); prefs.putUInt("tick", p.lastTick);
  prefs.putBool("sleep", p.sleeping);
  prefs.end();
}

void updatePet(Pet &p) {
  uint32_t now = millis();
  if (p.lastTick == 0) p.lastTick = now;
  uint32_t elapsed = now - p.lastTick;
  uint32_t minutes = elapsed / TICK_MS;
  if (!minutes) return;
  minutes = min(minutes, (uint32_t)1440);
  p.lastTick += minutes * TICK_MS;
  p.ageMinutes += minutes;
  p.hunger = clampStat((int)p.hunger - (int)minutes);
  p.hygiene = clampStat((int)p.hygiene - (int)(minutes / 3));
  if (p.sleeping) p.energy = clampStat(p.energy + minutes * 2);
  else p.energy = clampStat((int)p.energy - (int)(minutes / 2));
  if (p.hunger < 25 || p.hygiene < 20) p.happiness = clampStat((int)p.happiness - (int)max(1UL, minutes / 2));
  else p.happiness = clampStat((int)p.happiness - (int)(minutes / 4));
  if (p.evolution == 0 && p.ageMinutes >= 180) p.evolution = 1;
  if (p.evolution == 1 && p.ageMinutes >= 720) p.evolution = 2;
  savePet(p);
}

void doAction(Pet &p, Action a) {
  switch (a) {
    case Action::Feed: p.hunger = clampStat(p.hunger + 28); p.hygiene = clampStat(p.hygiene - 3); p.xp += 2; break;
    case Action::Play:
      if (!p.sleeping && p.energy >= 12) { p.happiness = clampStat(p.happiness + 22); p.energy -= 12; p.hunger = clampStat(p.hunger - 5); p.xp += 3; }
      break;
    case Action::Clean: p.hygiene = clampStat(p.hygiene + 35); p.happiness = clampStat(p.happiness + 4); p.xp += 1; break;
    case Action::Sleep: p.sleeping = true; break;
    case Action::Wake: p.sleeping = false; break;
    case Action::Game:
      if (!p.sleeping && p.energy >= 8) { p.happiness = clampStat(p.happiness + 12); p.energy -= 8; p.xp += 5; }
      break;
  }
  if (p.xp >= 30 && p.evolution < 2) { p.xp -= 30; p.evolution++; }
  savePet(p);
}
