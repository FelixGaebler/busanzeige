#pragma once
#include "display.h"

// See lib/busdata/seasons.h
constexpr uint32_t SLEIGH_MS = 10500, FIREWORKS_MS = 22000;
void drawSleigh(const Board& b, uint32_t ms, bool titleChanged);  // flies over the board, from 0 to SLEIGH_MS
void drawNewYear(uint32_t ms, uint32_t countdown, int year, uint8_t car, const char* line);  // counts down first; year 0 = only fireworks
