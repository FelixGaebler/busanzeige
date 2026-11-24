#include "display.h"
#include <cstring>

TFT_eSPI tft;
U8g2_for_TFT_eSPI u8f;
static TFT_eSprite row(&tft);

static const uint8_t* F_TITLE = u8g2_font_helvB18_tf;
static const uint8_t* F_BOLD = u8g2_font_helvB14_tf;
static const uint8_t* F_REG = u8g2_font_helvR14_tf;
static const uint8_t* F_SMALL = u8g2_font_helvR10_tf;

constexpr int HEAD_H = 35, COLS_Y = 35, COLS_H = 22, ROW_Y = 57, ROW_H = 36, ROWS = 5;
constexpr int X_LINE = 8, X_DEST = 56, X_DEST_END = 250, X_MIN_R = 312;

void displayBegin() {
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(C_ROW1);
  u8f.begin(tft);
  u8f.setFontMode(1);  // transparent background
  row.setColorDepth(16);
  row.createSprite(320, ROW_H);
}

void textAt(TFT_eSPI& g, int x, int y, const uint8_t* font, uint16_t fg, const char* s, bool right) {
  u8f.begin(g);
  u8f.setFont(font);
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

static void drawRow(int i, const Departure* d, long nowMin) {
  row.fillSprite(i % 2 ? C_ROW2 : C_ROW1);
  if (d) {
    const int base = 25;
    textAt(row, X_LINE, base, F_BOLD, C_TEXT, d->line);
    char dest[sizeof d->dest];
    strcpy(dest, d->dest);
    u8f.setFont(F_REG);
    fitText(dest, X_DEST_END - X_DEST);
    textAt(row, X_DEST, base, F_REG, C_TEXT, dest);
    if (d->cancelled) {
      textAt(row, X_MIN_R, base, F_BOLD, C_LATE, "fällt aus", true);
    } else {
      long m = effectiveMin(*d) - nowMin;
      char buf[8];
      if (m <= 0) strcpy(buf, "jetzt");
      else snprintf(buf, sizeof buf, "%ld", m);
      textAt(row, X_MIN_R, base, F_BOLD, d->realMin < 0 ? C_GREY : C_TEXT, buf, true);
      int delay = delayMin(*d);
      if (delay > 0) {
        u8f.setFont(F_BOLD);
        int w = u8f.getUTF8Width(buf);
        char db[8];
        snprintf(db, sizeof db, "+%d", delay);
        textAt(row, X_MIN_R - w - 6, base, F_SMALL, C_LATE, db, true);
      }
    }
  }
  row.pushSprite(0, ROW_Y + i * ROW_H);
  u8f.begin(tft);
}

void drawBoard(const Departure* d, int n, long nowMin, const char* clock, BoardStatus st) {
  tft.fillRect(0, 0, 320, HEAD_H, C_RED);
  textAt(tft, 10, 26, F_TITLE, C_WHITE, "Abfahrten");
  textAt(tft, 310, 25, F_BOLD, C_WHITE, clock, true);
  if (st == BoardStatus::OFFLINE || st == BoardStatus::STALE) {
    u8f.setFont(F_BOLD);
    int w = u8f.getUTF8Width(clock);
    textAt(tft, 310 - w - 8, 24, F_SMALL, C_WHITE, st == BoardStatus::OFFLINE ? "offline" : "veraltet", true);
  }
  tft.fillRect(0, COLS_Y, 320, COLS_H, C_HEAD);
  textAt(tft, X_LINE, COLS_Y + 16, F_SMALL, C_GREY, "Linie");
  textAt(tft, X_DEST, COLS_Y + 16, F_SMALL, C_GREY, "Ziel");
  textAt(tft, X_MIN_R, COLS_Y + 16, F_SMALL, C_GREY, "Min", true);
  if (n <= 0) {
    for (int i = 0; i < ROWS; i++) drawRow(i, nullptr, nowMin);
    textAt(tft, 160 - 50, ROW_Y + 2 * ROW_H + 24, F_REG, C_GREY, "Keine Daten");
    return;
  }
  for (int i = 0; i < ROWS; i++) drawRow(i, i < n ? &d[i] : nullptr, nowMin);
}

constexpr int BTN_X = 80, BTN_Y = 180, BTN_W = 160, BTN_H = 40;

void button(int x, int y, int w, int h, const char* label, bool primary) {
  tft.fillRoundRect(x, y, w, h, 8, primary ? C_RED : C_HEAD);
  u8f.setFont(F_BOLD);
  int tw = u8f.getUTF8Width(label);
  textAt(tft, x + (w - tw) / 2, y + h / 2 + 7, F_BOLD, primary ? C_WHITE : C_TEXT, label);
}

void drawInfo(const char* ip, const char* ssid) {
  tft.fillScreen(C_ROW1);
  tft.fillRect(0, 0, 320, HEAD_H, C_RED);
  textAt(tft, 10, 26, F_TITLE, C_WHITE, "Info");
  textAt(tft, 16, 70, F_SMALL, C_GREY, "Einstellungen im Browser:");
  char url[40];
  snprintf(url, sizeof url, "http://%s/", ip);
  textAt(tft, 16, 98, F_TITLE, C_TEXT, url);
  textAt(tft, 16, 130, F_SMALL, C_GREY, "WLAN:");
  textAt(tft, 16, 154, F_BOLD, C_TEXT, ssid);
  button(BTN_X, BTN_Y, BTN_W, BTN_H, "WLAN ändern", false);
}

bool infoWifiButtonHit(int x, int y) { return x >= BTN_X && x < BTN_X + BTN_W && y >= BTN_Y && y < BTN_Y + BTN_H; }

void drawMessage(const char* title, const char* text) {
  tft.fillScreen(C_ROW1);
  tft.fillRect(0, 0, 320, HEAD_H, C_RED);
  textAt(tft, 10, 26, F_TITLE, C_WHITE, title);
  textAt(tft, 16, 110, F_REG, C_TEXT, text);
}
