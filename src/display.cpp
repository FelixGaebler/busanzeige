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

constexpr int HEAD_H = 35, COLS_Y = 35, ROW_Y = 57;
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

// The board is painted in strips, each in memory first, so nothing flickers: title bar, headings, rows and the small rest.
constexpr int STRIPS = 2 + SHOWN + 1;
static int stripTop(int i) { return i == 0 ? 0 : i == 1 ? COLS_Y : i < STRIPS ? ROW_Y + (i - 2) * ROW_H : 240; }
static uint16_t rowColor(int i) { return i % 2 ? C_ROW2 : C_ROW1; }

static const char* minutesText(const Departure& d, long nowMin) {
  static char mins[12];
  const long m = effectiveMin(d) - nowMin;
  if (d.cancelled) strcpy(mins, "fällt aus");
  else if (m <= 0) strcpy(mins, "jetzt");
  else snprintf(mins, sizeof mins, "%ld", m);
  return mins;
}

static void paintRow(const Departure& d, long nowMin, int xDest, int y) {
  const int base = y + 25;
  // right block first (minutes + delay marker), so the destination can stop before it
  const char* mins = minutesText(d, nowMin);
  char mark[8] = "";
  if (!d.cancelled && delayMin(d) > 0) snprintf(mark, sizeof mark, "+%d", delayMin(d));
  u8f.setFont(F_BOLD);
  int left = X_MIN_R - u8f.getUTF8Width(mins);
  textAt(row, X_MIN_R, base, F_BOLD, d.cancelled ? C_LATE : d.realMin < 0 ? C_GREY : C_TEXT, mins, true);
  if (*mark) {
    u8f.setFont(F_SMALL);
    int mw = u8f.getUTF8Width(mark);
    textAt(row, left - 6, base, F_SMALL, C_LATE, mark, true);
    left -= 6 + mw;
  }
  char line[sizeof d.line];
  strcpy(line, d.line);
  u8f.setFont(F_BOLD);
  fitText(line, LINE_MAX_W);
  textAt(row, X_LINE, base, F_BOLD, C_TEXT, line);
  char dest[sizeof d.dest];
  strcpy(dest, d.dest);
  u8f.setFont(F_REG);
  fitText(dest, left - 10 - xDest);
  textAt(row, xDest, base, F_REG, C_TEXT, dest);
}

// Flakes only from..to: above a letter they look like accents
static void paintSnow(int step, int from, int to) {
  static const uint8_t FLAKES[][3] = {{14, 5, 2}, {47, 24, 1}, {71, 9, 1}, {98, 3, 2}, {123, 27, 2}, {149, 7, 1}, {166, 19, 2}, {188, 4, 1},
                                      {203, 25, 1}, {219, 11, 2}, {236, 28, 1}, {250, 6, 2}};  // x, y, size
  for (const auto& f : FLAKES) {
    const int r = f[2], x = f[0] * 320 / 256, y = 2 + (f[1] - 2 + step * r / 2) % 28;  // the large ones fall faster
    if (x - r < from || x + r > to) continue;
    row.fillRect(x - r, y, 2 * r + 1, 1, C_WHITE);
    row.fillRect(x, y - r, 1, 2 * r + 1, C_WHITE);
    if (r > 1) row.fillRect(x - 1, y - 1, 3, 3, C_WHITE);
  }
  static const uint8_t ROUND[] = {4, 2, 1, 1};
  for (int i = 0; i <= 20; i++)  // heaps on the lower edge, they overlap
    for (int c = 0; c < 24; c++) {
      const int in = min(c, 23 - c), y = 28 + i * 7 % 4 + (in < 4 ? ROUND[in] : 0);
      row.drawFastVLine(i * 16 - 4 + c, y, HEAD_H - y, C_WHITE);
    }
}

static void paintTitle(const Board& b) {
  row.fillSprite(C_RED);
  textAt(row, 10, 26, F_TITLE, C_WHITE, b.title);
  u8f.setFont(F_TITLE);
  const int titleEnd = 10 + u8f.getUTF8Width(b.title);
  textAt(row, 310, 25, F_BOLD, C_WHITE, b.clock, true);
  u8f.setFont(F_BOLD);
  int left = 310 - u8f.getUTF8Width(b.clock);
  if (b.status == BoardStatus::OFFLINE || b.status == BoardStatus::STALE) {
    const char* text = b.status == BoardStatus::OFFLINE ? "offline" : "veraltet";
    textAt(row, left - 8, 24, F_SMALL, C_WHITE, text, true);
    u8f.setFont(F_SMALL);
    left -= 8 + u8f.getUTF8Width(text);
  }
  if (b.snow >= 0) paintSnow(b.snow, titleEnd + 5, left - 5);
}

static void paintHeadings(int xDest) {
  row.fillSprite(C_HEAD);
  textAt(row, X_LINE, 16, F_SMALL, C_GREY, "Linie");
  textAt(row, xDest, 16, F_SMALL, C_GREY, "Ziel");
  textAt(row, X_MIN_R, 16, F_SMALL, C_GREY, "Min", true);
}

static void paintStrip(int i, const Board& b, const int* rowY, int xDest) {
  const int top = stripTop(i), h = stripTop(i + 1) - top;
  if (i == 0) {
    paintTitle(b);
  } else if (i == 1) {
    paintHeadings(xDest);
  } else {
    row.fillSprite(i < 2 + SHOWN ? rowColor(i - 2) : C_ROW1);
    for (int k = 0; k < b.n; k++) {
      const int y = ROW_Y + (rowY ? rowY[k] : k * ROW_H) - top;
      if (y > -ROW_H && y < h) paintRow(b.rows[k], b.now, xDest, y);
    }
    if (!b.n && i == 4) {
      const char* msg = b.status == BoardStatus::NO_DATA ? "Keine Daten" : "Keine Abfahrten";
      u8f.setFont(F_REG);
      textAt(row, 160 - u8f.getUTF8Width(msg) / 2, 24, F_REG, C_GREY, msg);
    }
  }
}

static void sendStrip(int i) { row.pushSprite(0, stripTop(i), 0, 0, 320, stripTop(i + 1) - stripTop(i)); }
static void drawStrip(int i, const Board& b, const int* rowY, int xDest) {
  paintStrip(i, b, rowY, xDest);
  sendStrip(i);
}

int destX(const Board& b) {
  int x = X_DEST;
  u8f.setFont(F_BOLD);
  for (int i = 0; i < b.n; i++) x = max(x, X_LINE + min(int(u8f.getUTF8Width(b.rows[i].line)), LINE_MAX_W) + 8);
  return x;
}

void drawBoard(const Board& b) {
  const int x = destX(b);
  for (int i = 0; i < STRIPS; i++) drawStrip(i, b, nullptr, x);
  u8f.begin(tft);
}

void drawTitle(const Board& b) {
  drawStrip(0, b, nullptr, 0);
  u8f.begin(tft);
}

void drawRows(const Board& b, const int* rowY, int x) {
  for (int i = 1; i < STRIPS; i++) drawStrip(i, b, rowY, x);
  u8f.begin(tft);
}

static uint16_t color(uint32_t c) { return rgb(c >> 16, c >> 8, c); }
static uint16_t mix(uint16_t a, uint16_t b, int part) {  // part = 0..256 of a
  auto channel = [&](int shift, int mask) { return ((a >> shift & mask) * part + (b >> shift & mask) * (256 - part)) / 256 << shift; };
  return channel(11, 31) | channel(5, 63) | channel(0, 31);
}

void drawCarScene(const Board& b, int at, uint32_t ms, uint32_t seed, Guest guest) {
  static CarImage img;
  const Departure& d = b.rows[at];
  const Car& car = carAt(d.car);
  const uint16_t back = rowColor(at);
  const int x = destX(b);
  u8f.setFont(F_BOLD);
  drawCar(car, d.line, 0, false, seed, img);
  const Scene s = sceneAt(ms, carStop(img.w, x - 4, X_MIN_R - u8f.getUTF8Width(minutesText(d, b.now))), img);
  uint8_t front[CAR_H], track[CAR_H][TILE_W];
  carFront(img, front);
  drawTrack(car, track);
  if (s.open) drawCar(car, d.line, s.open, s.boarded, seed, img, guest);
  uint16_t colors[INKS];
  for (int i = 0; i < INKS; i++) colors[i] = color(inkColor(car, i, seed, false, guest));
  constexpr int TOP = ROW_H - CAR_H * CAR_SCALE;
  auto dots = [&](int px, int line, int w, uint16_t c) { row.fillRect(px, TOP + line * CAR_SCALE, w * CAR_SCALE, CAR_SCALE, c); };

  row.fillSprite(back);
  if (!s.over) paintRow(d, b.now, x, 0);
  for (int line = 0; line < CAR_H; line++) {  // it wipes the row: whatever it has touched is gone
    const int w = s.over ? 0 : s.x + front[line] * CAR_SCALE;
    if (w > 0) row.fillRect(0, line ? TOP + line * CAR_SCALE : 0, w, line ? CAR_SCALE : TOP + CAR_SCALE, back);
  }
  const int solid = s.over ? 0 : ms < 256 ? ms : ms > SCENE_MS - 256 ? SCENE_MS - ms : 256;  // rail or road fade in and out
  for (int line = 0; solid && line < CAR_H; line++)
    for (int c = 0; c < TILE_W; c++)
      if (track[line][c])
        for (int px = c * CAR_SCALE; px < 320; px += TILE_W * CAR_SCALE) dots(px, line, 1, mix(colors[track[line][c]], back, solid));
  for (int line = 0; line < CAR_H; line++)
    for (int c = 0, run; c < img.w; c += run) {
      for (run = 1; c + run < img.w && img.px[line][c + run] == img.px[line][c];) run++;
      if (img.px[line][c]) dots(s.x + c * CAR_SCALE, line, run, colors[img.px[line][c]]);
    }
  for (int line = 0; s.manFrame >= 0 && line < MAN_H; line++)
    for (int c = 0; c < MAN_W; c++)
      if (const Ink k = manInk(manRow(s.manFrame, line, guest)[c], guest)) dots(s.manX + c * CAR_SCALE, CAR_H - 1 - MAN_H + line, 1, colors[k]);
  row.pushSprite(0, ROW_Y + at * ROW_H);
  u8f.begin(tft);
}

// --- over the board ---
static int paintTop = 0;  // where the strip lies that is being painted
uint8_t stripsOf(int top, int bottom) {
  uint8_t out = 0;
  for (int i = 0; i < STRIPS; i++)
    if (top < stripTop(i + 1) && bottom > stripTop(i)) out |= 1 << i;
  return out;
}

void drawOver(const Board* b, uint8_t strips, void (*paint)()) {
  const int x = b ? destX(*b) : 0;
  for (int i = 0; i < STRIPS; i++) {
    if (!(strips >> i & 1)) continue;
    if (b) paintStrip(i, *b, nullptr, x);
    paintTop = stripTop(i);
    paint();
    sendStrip(i);
  }
  u8f.begin(tft);
}

void paintBox(int x, int y, int w, int h, uint32_t c, int alpha) {
  y -= paintTop;
  if (alpha <= 0 || y >= ROW_H || y + h <= 0) return;
  if (alpha >= 256) return row.fillRect(x, y, w, h, color(c));
  for (int py = max(y, 0); py < min(y + h, ROW_H); py++)
    for (int px = max(x, 0); px < min(x + w, 320); px++) row.drawPixel(px, py, mix(color(c), row.readPixel(px, py), alpha));
}

void paintText(int cx, int y, const char* text, uint32_t c) {
  if (y - paintTop < -6 || y - paintTop > ROW_H + 20) return;
  u8f.setFont(F_TITLE);
  textAt(row, cx - u8f.getUTF8Width(text) / 2, y - paintTop, F_TITLE, color(c), text);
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
