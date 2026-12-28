#pragma once
#include <TFT_eSPI.h>
#include <U8g2_for_TFT_eSPI.h>
#include "departures.h"

// true = mounted with the USB port on the other side; flips display and touch together
constexpr bool UPSIDE_DOWN = true;

enum class BoardStatus { OK, OFFLINE, STALE, NO_DATA };
constexpr int SHOWN = 5;

struct Board {  // everything the screen shows
  const char* title = "Abfahrten";
  Departure rows[SHOWN];
  int n = 0;
  long now = 0;
  char clock[6] = "";
  BoardStatus status = BoardStatus::OK;
  int snow = -1;  // in the title bar: how far the flakes have fallen, -1 = none
};

extern TFT_eSPI tft;
extern U8g2_for_TFT_eSPI u8f;

// colors (RGB565)
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
constexpr uint16_t C_RED = rgb(0xA0, 0x30, 0x2C), C_ROW1 = rgb(0xF3, 0xEE, 0xE3), C_ROW2 = rgb(0xE6, 0xDF, 0xD0),
                   C_HEAD = rgb(0xD9, 0xD1, 0xBF), C_TEXT = rgb(0x22, 0x22, 0x22), C_GREY = rgb(0x8A, 0x84, 0x78),
                   C_WHITE = 0xFFFF, C_LATE = rgb(0xC8, 0x1E, 0x1E);

void displayBegin();
void setInverted(bool on);  // per-device: panel variants differ
void drawBoard(const Board& b);
constexpr int ROW_H = 36;
void drawTitle(const Board& b);
int destX(const Board& b);  // left edge of the destinations: moves right when a visible line name needs more room
void drawRows(const Board& b, const int* rowY, int x);  // only the rows, on their way: rowY = where each is, 0 = the top of the first
void drawCarScene(const Board& b, int at, uint32_t ms, uint32_t seed, Guest guest);  // the vehicle stops in that row; seed = who is on board
// Paints something over the board (or over nothing: nullptr), see src/show.cpp. Only where strips has a bit set: 0 = the title bar.
void drawOver(const Board* b, uint8_t strips, void (*paint)());
uint8_t stripsOf(int top, int bottom);
void paintBox(int x, int y, int w, int h, uint32_t color, int alpha = 256);  // these only in paint()
void paintText(int cx, int y, const char* text, uint32_t color);
constexpr int BRIGHT_LEVELS = 5;
void setBacklight(int level);  // 1..BRIGHT_LEVELS
void drawInfo(const char* ip, const char* ssid, int level);
void drawBrightness(int level);  // redraws only the level indicator
enum class InfoHit { NONE, WIFI, DIMMER, BRIGHTER };
InfoHit infoHit(int x, int y);
void drawMessage(const char* title, const char* text);
void drawUpdateProgress(int pct, const char* version);
// small helpers shared with the wifi setup screens
void textAt(TFT_eSPI& g, int x, int y, const uint8_t* font, uint16_t fg, const char* s, bool right = false);
void button(int x, int y, int w, int h, const char* label, bool primary);
