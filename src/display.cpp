#include "display.h"
#include "ota.h"  // FW_VERSION
#include <cstring>

TFT_eSPI tft;
U8g2_for_TFT_eSPI u8f;
static TFT_eSprite row(&tft);

static const uint8_t* F_TITLE = u8g2_font_helvB18_tf;
static const uint8_t* F_BOLD = u8g2_font_helvB14_tf;
static const uint8_t* F_REG = u8g2_font_helvR14_tf;
static const uint8_t* F_SMALL = u8g2_font_helvR10_tf;

constexpr int HEAD_H = 35, COLS_Y = 35, COLS_H = 22, ROW_Y = 57, ROW_H = 36, ROWS = 5;
constexpr int X_LINE = 8, X_DEST = 56, X_MIN_R = 312;
constexpr int LINE_MAX_W = 80;  // any 4 characters fit; longer names ("SEV RB73") are cut to leave room for the destination

void setInverted(bool on) {
  tft.invertDisplay(on);
  if (!on) return;
  // the inverted panel variant (CYD with 2 USB ports) looks washed out until the gamma curve is re-selected
  tft.writecommand(0x26);  // GAMMASET
  tft.writedata(2);
  delay(120);
  tft.writecommand(0x26);
  tft.writedata(1);
}

void displayBegin() {
  tft.init();
  tft.setRotation(UPSIDE_DOWN ? 3 : 1);
  tft.fillScreen(C_ROW1);
  u8f.begin(tft);
  u8f.setFontMode(1);  // transparent background
  ledcSetup(0, 5000, 8);  // backlight PWM on TFT_BL
  ledcAttachPin(TFT_BL, 0);
  row.setColorDepth(16);
  row.createSprite(320, ROW_H);
}

void textAt(TFT_eSPI& g, int x, int y, const uint8_t* font, uint16_t fg, const char* s, bool right) {
  u8f.begin(g);
  u8f.setFont(font);
  u8f.setFontMode(1);  // setFont() resets to solid mode (black glyph boxes), so set it after
  u8f.setForegroundColor(fg);
  if (right) x -= u8f.getUTF8Width(s);
  u8f.setCursor(x, y);
  u8f.print(s);
}

// cut UTF-8 text until it fits maxW pixels with the current font
static void fitText(char* s, int maxW) {
  size_t n = strlen(s);
  while (n > 0 && u8f.getUTF8Width(s) > maxW) {
    do n--; while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80);
    s[n] = 0;
  }
}

static void drawRow(int i, const Departure* d, long nowMin, int xDest) {
  row.fillSprite(i % 2 ? C_ROW2 : C_ROW1);
  if (d) {
    const int base = 25;
    // right block first (minutes + delay marker), so the destination can stop before it
    char mins[12], mark[8] = "";
    uint16_t minColor = C_LATE;
    if (d->cancelled) {
      strcpy(mins, "fällt aus");
    } else {
      long m = effectiveMin(*d) - nowMin;
      if (m <= 0) strcpy(mins, "jetzt");
      else snprintf(mins, sizeof mins, "%ld", m);
      minColor = d->realMin < 0 ? C_GREY : C_TEXT;
      if (delayMin(*d) > 0) snprintf(mark, sizeof mark, "+%d", delayMin(*d));
    }
    u8f.setFont(F_BOLD);
    int left = X_MIN_R - u8f.getUTF8Width(mins);
    textAt(row, X_MIN_R, base, F_BOLD, minColor, mins, true);
    if (*mark) {
      u8f.setFont(F_SMALL);
      int mw = u8f.getUTF8Width(mark);
      textAt(row, left - 6, base, F_SMALL, C_LATE, mark, true);
      left -= 6 + mw;
    }
    char line[sizeof d->line];
    strcpy(line, d->line);
    u8f.setFont(F_BOLD);
    fitText(line, LINE_MAX_W);
    textAt(row, X_LINE, base, F_BOLD, C_TEXT, line);
    char dest[sizeof d->dest];
    strcpy(dest, d->dest);
    u8f.setFont(F_REG);
    fitText(dest, left - 10 - xDest);
    textAt(row, xDest, base, F_REG, C_TEXT, dest);
  }
  row.pushSprite(0, ROW_Y + i * ROW_H);
  u8f.begin(tft);
}

void drawBoard(const Departure* d, int n, long nowMin, const char* clock, BoardStatus st, const char* title) {
  tft.fillRect(0, 0, 320, HEAD_H, C_RED);
  u8f.setFont(F_BOLD);
  int right = 310 - u8f.getUTF8Width(clock);  // the title must end left of this
  if (st == BoardStatus::OFFLINE || st == BoardStatus::STALE) {
    const char* label = st == BoardStatus::OFFLINE ? "offline" : "veraltet";
    textAt(tft, right - 8, 24, F_SMALL, C_WHITE, label, true);
    u8f.setFont(F_SMALL);
    right -= 8 + u8f.getUTF8Width(label);
  }
  char t[48];
  strlcpy(t, title, sizeof t);
  u8f.setFont(F_TITLE);
  fitText(t, right - 10 - 10);  // a long stop name gets cut, never runs into the clock
  textAt(tft, 10, 26, F_TITLE, C_WHITE, t);
  textAt(tft, 310, 25, F_BOLD, C_WHITE, clock, true);
  int xDest = X_DEST;  // moves right when a visible line name needs more room
  u8f.setFont(F_BOLD);
  for (int i = 0; i < ROWS && i < n; i++)
    xDest = max(xDest, X_LINE + min(int(u8f.getUTF8Width(d[i].line)), LINE_MAX_W) + 8);
  tft.fillRect(0, COLS_Y, 320, COLS_H, C_HEAD);
  textAt(tft, X_LINE, COLS_Y + 16, F_SMALL, C_GREY, "Linie");
  textAt(tft, xDest, COLS_Y + 16, F_SMALL, C_GREY, "Ziel");
  textAt(tft, X_MIN_R, COLS_Y + 16, F_SMALL, C_GREY, "Min", true);
  if (n <= 0) {
    for (int i = 0; i < ROWS; i++) drawRow(i, nullptr, nowMin, xDest);
    const char* msg = st == BoardStatus::NO_DATA ? "Keine Daten" : "Keine Abfahrten";
    u8f.setFont(F_REG);
    textAt(tft, 160 - u8f.getUTF8Width(msg) / 2, ROW_Y + 2 * ROW_H + 24, F_REG, C_GREY, msg);
    return;
  }
  for (int i = 0; i < ROWS; i++) drawRow(i, i < n ? &d[i] : nullptr, nowMin, xDest);
}

constexpr int BTN_X = 80, BTN_Y = 196, BTN_W = 160, BTN_H = 38;
constexpr int BR_Y = 146, BR_H = 40, BR_MINUS_X = 130, BR_PLUS_X = 262, BR_W = 50;

void setBacklight(int level) {
  static const uint8_t duty[BRIGHT_LEVELS] = {12, 40, 90, 160, 255};
  ledcWrite(0, duty[constrain(level, 1, BRIGHT_LEVELS) - 1]);
}

void button(int x, int y, int w, int h, const char* label, bool primary) {
  tft.fillRoundRect(x, y, w, h, 8, primary ? C_RED : C_HEAD);
  u8f.setFont(F_BOLD);
  int tw = u8f.getUTF8Width(label);
  textAt(tft, x + (w - tw) / 2, y + h / 2 + 7, F_BOLD, primary ? C_WHITE : C_TEXT, label);
}

void drawBrightness(int level) {
  int x0 = BR_MINUS_X + BR_W + 8, w = BR_PLUS_X - 8 - x0, seg = w / BRIGHT_LEVELS;
  tft.fillRect(x0, BR_Y, w, BR_H, C_ROW1);
  for (int i = 0; i < BRIGHT_LEVELS; i++)
    tft.fillRoundRect(x0 + i * seg + 1, BR_Y + 14, seg - 2, 12, 3, i < level ? C_RED : C_HEAD);
}

void drawInfo(const char* ip, const char* ssid, int level) {
  tft.fillScreen(C_ROW1);
  tft.fillRect(0, 0, 320, HEAD_H, C_RED);
  textAt(tft, 10, 26, F_TITLE, C_WHITE, "Info");
  textAt(tft, 310, 24, F_SMALL, C_WHITE, "Version " FW_VERSION, true);
  textAt(tft, 16, 70, F_SMALL, C_GREY, "Einstellungen im Browser:");
  char url[40];
  snprintf(url, sizeof url, "http://%s/", ip);
  textAt(tft, 16, 98, F_TITLE, C_TEXT, url);
  textAt(tft, 16, 128, F_SMALL, C_GREY, "WLAN:");
  char net[33];
  copyStr(net, ssid, sizeof net);
  u8f.setFont(F_BOLD);
  fitText(net, 250);
  textAt(tft, 60, 129, F_BOLD, C_TEXT, net);
  textAt(tft, 16, BR_Y + 26, F_REG, C_TEXT, "Helligkeit");
  button(BR_MINUS_X, BR_Y, BR_W, BR_H, "-", false);
  button(BR_PLUS_X, BR_Y, BR_W, BR_H, "+", false);
  drawBrightness(level);
  button(BTN_X, BTN_Y, BTN_W, BTN_H, "WLAN ändern", false);
}

InfoHit infoHit(int x, int y) {
  if (y >= BTN_Y && y < BTN_Y + BTN_H && x >= BTN_X && x < BTN_X + BTN_W) return InfoHit::WIFI;
  if (y >= BR_Y - 6 && y < BR_Y + BR_H + 6) {  // a little slack: resistive touch is imprecise
    if (x >= BR_MINUS_X - 10 && x < BR_MINUS_X + BR_W + 6) return InfoHit::DIMMER;
    if (x >= BR_PLUS_X - 6) return InfoHit::BRIGHTER;
  }
  return InfoHit::NONE;
}

void drawMessage(const char* title, const char* text) {
  tft.fillScreen(C_ROW1);
  tft.fillRect(0, 0, 320, HEAD_H, C_RED);
  textAt(tft, 10, 26, F_TITLE, C_WHITE, title);
  textAt(tft, 16, 110, F_REG, C_TEXT, text);
}

void drawUpdateProgress(int pct, const char* version) {
  if (pct == 0) {
    char t[40];
    snprintf(t, sizeof t, "Version %s wird geladen", version);
    drawMessage("Update", t);
    textAt(tft, 16, 200, F_SMALL, C_GREY, "Bitte nicht ausschalten.");
    tft.drawRoundRect(16, 130, 288, 24, 6, C_GREY);
  }
  tft.fillRoundRect(19, 133, 282 * pct / 100, 18, 4, C_RED);
}
