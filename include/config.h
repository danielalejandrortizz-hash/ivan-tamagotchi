#pragma once
#include <Arduino.h>

// ESP32-2432S028R (CYD) profile from this repository.
// Verify touch calibration on the exact board revision.
constexpr int PIN_TOUCH_CS=33;
constexpr int PIN_TOUCH_IRQ=36;
constexpr int PIN_BACKLIGHT=21;

// Modern cozy palette, RGB565.
constexpr uint16_t C_BG=0x1083;
constexpr uint16_t C_SURFACE=0x2128;
constexpr uint16_t C_SURFACE2=0x31AD;
constexpr uint16_t C_SCENE=0x1947;
constexpr uint16_t C_DOCK=0x294A;
constexpr uint16_t C_TRACK=0x4228;
constexpr uint16_t C_TEXT=0xFFDF;
constexpr uint16_t C_MUTED=0xBDF7;
constexpr uint16_t C_MINT=0x76F2;
constexpr uint16_t C_BODY=0x6EEC;
constexpr uint16_t C_PEACH=0xFD08;
constexpr uint16_t C_PINK=0xF9B6;
constexpr uint16_t C_BLUE=0x7DDF;
constexpr uint16_t C_LILAC=0xC5BF;
constexpr uint16_t C_SUN=0xFEA0;
constexpr uint16_t C_GLOW=0x214B;
constexpr uint16_t C_GROUND=0x2A8A;
constexpr uint16_t C_DOT=0x7DDF;
constexpr uint16_t C_SHADOW=0x10A2;
constexpr uint16_t C_FACE=0xFFDF;
constexpr uint16_t C_INK=0x18E3;
constexpr uint16_t C_CHEEK=0xF2B5;
constexpr uint16_t C_SICK=0xA4F3;
constexpr uint16_t C_STAR=0xFE8A;
constexpr uint16_t C_RED=0xF986;
constexpr uint32_t TICK_MS=60000UL;
