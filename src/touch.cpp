#include "touch.h"
#include "display.h"
#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>

// CYD touch wiring (own SPI bus). Calibration: raw range -> screen; adjust if taps are offset.
constexpr int T_CLK = 25, T_MISO = 39, T_MOSI = 32, T_CS = 33, T_IRQ = 36;
constexpr int RAW_X_MIN = 200, RAW_X_MAX = 3700, RAW_Y_MIN = 240, RAW_Y_MAX = 3800;

static SPIClass touchSpi(VSPI);
static XPT2046_Touchscreen ts(T_CS, T_IRQ);
static bool wasDown = false;
static uint32_t lastPress = 0;

void touchBegin() {
  touchSpi.begin(T_CLK, T_MISO, T_MOSI, T_CS);
  ts.begin(touchSpi);
  ts.setRotation(1);
}

bool touchGet(int& x, int& y) {
  bool down = ts.touched();
  bool fresh = down && !wasDown && millis() - lastPress > 250;
  wasDown = down;
  if (!fresh) return false;
  lastPress = millis();
  TS_Point p = ts.getPoint();
  x = constrain(map(p.x, RAW_X_MIN, RAW_X_MAX, 0, 319), 0, 319);
  y = constrain(map(p.y, RAW_Y_MIN, RAW_Y_MAX, 0, 239), 0, 239);
  if (UPSIDE_DOWN) x = 319 - x, y = 239 - y;
  Serial.printf("touch raw %d/%d -> %d/%d\n", p.x, p.y, x, y);
  return true;
}
