#include <Arduino.h>
#include "display.h"
#include "touch.h"

// Task 3 test harness: fixed sample data
static Departure sample[5];
static uint32_t infoUntil = 0;

static void add(int i, const char* line, const char* dest, long plan, long real, bool cncl) {
  copyStr(sample[i].line, line, 8);
  copyStr(sample[i].dest, dest, 40);
  sample[i].planMin = plan;
  sample[i].realMin = real;
  sample[i].cancelled = cncl;
}

void setup() {
  Serial.begin(115200);
  displayBegin();
  touchBegin();
  add(0, "34", "Bahnhof", 1000, 1000, false);
  add(1, "81", "Suchsdorf", 1004, 1010, false);
  add(2, "51", "Reventloubrücke", 1009, -1, false);
  add(3, "62", "Russee", 1012, -1, true);
  add(4, "11", "Dietrichsdorf über Mönkeberg", 1015, 1015, false);
  drawBoard(sample, 5, 1000, "12:11", BoardStatus::OFFLINE);
}

void loop() {
  int x, y;
  if (touchGet(x, y)) {
    drawInfo("192.168.0.42", "TestWLAN");
    infoUntil = millis() + 5000;
  }
  if (infoUntil && millis() > infoUntil) {
    infoUntil = 0;
    drawBoard(sample, 5, 1000, "12:11", BoardStatus::OFFLINE);
  }
}
