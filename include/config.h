#pragma once
#include <Arduino.h>

// Perfil habitual de ESP32-2432S028R (CYD). Algunas revisiones cambian el cableado.
constexpr int PIN_TOUCH_CS = 33;
constexpr int PIN_TOUCH_IRQ = 36;
constexpr int PIN_BACKLIGHT = 21;
constexpr uint16_t COLOR_BG = 0x10A2;
constexpr uint16_t COLOR_PANEL = 0x1926;
constexpr uint16_t COLOR_ACCENT = 0x5DDF;
constexpr uint16_t COLOR_TEXT = 0xFFFF;
constexpr uint16_t COLOR_MUTED = 0x9CF3;
constexpr uint16_t COLOR_PINK = 0xF9B6;
constexpr uint16_t COLOR_GREEN = 0x6F6D;
constexpr uint16_t COLOR_YELLOW = 0xFEE0;
constexpr uint16_t COLOR_RED = 0xF986;
constexpr uint32_t TICK_MS = 60000UL;
