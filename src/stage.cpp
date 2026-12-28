#include "stage.h"
#include <Arduino.h>
#include <time.h>
#include "seasons.h"
#include "show.h"

constexpr uint32_t FRAME_MS = 20, SLIDE_MS = 450, SNOW_MS = 100;

enum class Move { NONE, CAR, SLIDE, SLEIGH, NEW_YEAR };
static Move move = Move::NONE;
static Board shown;            // what the screen shows, or will show at the end of the movement
static bool onScreen = false;  // false = something else is there
static int gap = -1;           // this row is empty: its departure was just taken away
static int carRow = 0, fromY[SHOWN], fromX = 0;
static Guest guest = PERSON;
static uint32_t started = 0, painted = 0, countdown = 0;
static int flakes = 0;

static void start(Move m) {
  move = m;
  started = painted = millis();
}

static tm localNow() {
  time_t t = time(nullptr);
  struct tm tm;
  localtime_r(&t, &tm);
  return tm;
}

bool stageBusy() { return move != Move::NONE; }
void stageStop() { move = Move::NONE, onScreen = false, gap = -1; }

static void change(const Board& next) {  // the rows glide to where they belong now
  bool kept = false, moves = false;
  for (int i = 0, below = SHOWN; i < next.n; i++) {
    int from = 0;
    while (from < shown.n && !sameTrip(next.rows[i], shown.rows[from])) from++;
    if (from < shown.n) kept = true, from += gap >= 0 && from >= gap;
    else from = below++;  // new ones come from below
    fromY[i] = from * ROW_H;
    moves |= from != i;
  }
  fromX = destX(shown);
  shown = next;
  gap = -1;
  if (!kept || !moves) return drawBoard(shown);
  drawTitle(shown);
  start(Move::SLIDE);
}

void stageShow(Board next, const Departure* all, int allCount, bool animate) {
  if (next.snow >= 0) next.snow = flakes;
  if (!onScreen || !animate) {
    stageStop();
    onScreen = animate;
    drawBoard(shown = next);
    return;
  }
  if (stageBusy()) return;
  const int row = leavingRow(shown.rows, shown.n, all, allCount, next.now);
  if (row < 0) return change(next);
  Board now = shown;  // it stays until its vehicle has come
  now.now = next.now, now.status = next.status, now.snow = next.snow, now.title = next.title;
  strcpy(now.clock, next.clock);
  if (gap >= 0) {  // the second one in a row: first the others move up, and the next ones come in
    for (int i = 0; i < next.n && now.n < SHOWN; i++) {
      bool there = false;
      for (int k = 0; k < now.n; k++) there |= sameTrip(next.rows[i], now.rows[k]);
      if (!there) now.rows[now.n++] = next.rows[i];
    }
    return change(now);
  }
  drawBoard(shown = now);
  start(Move::CAR);
  carRow = row;
  guest = guestFor(started, localNow());
}

static void removeRow(int row) {
  shown.n--;
  for (int i = row; i < shown.n; i++) shown.rows[i] = shown.rows[i + 1];
  gap = row;
}

static void startShow(Show show, const tm& t) {
  countdown = secondsToMidnight(t) * 1000;
  start(show == Show::SLEIGH ? Move::SLEIGH : Move::NEW_YEAR);
}

void stageSurprise() {
  if (!onScreen) return;  // or the animations are off
  const tm t = localNow();
  startShow(showFor(t), t);
}

static void idle() {  // is it time for something special? Each only once
  static long second = 0, last = 0;
  const long now = time(nullptr), hour = (now + 10) / 3600;  // the last ten seconds of a year belong to midnight
  if (now == second || hour == last) return;
  second = now;
  const tm t = localNow();
  if (showAt(t) == Show::NONE) return;
  last = hour;
  startShow(showAt(t), t);
}

bool stageLoop() {
  if (!onScreen) return false;
  static bool snowed = false;
  if (shown.snow >= 0 && int(millis() / SNOW_MS % 8400) != flakes) {
    shown.snow = flakes = millis() / SNOW_MS % 8400;  // it snows on, whatever else moves
    snowed = true;
    if (move != Move::SLEIGH && move != Move::NEW_YEAR) drawTitle(shown);
  }
  if (!stageBusy()) return idle(), false;
  if (millis() - painted < FRAME_MS) return false;
  painted = millis();
  const uint32_t t = painted - started;
  if (move == Move::SLEIGH) {
    if (t > 5600) shown.title = "Frohe Weihnachten!";  // left behind by the sleigh
    drawSleigh(shown, min(t, SLEIGH_MS), snowed);
    snowed = false;
    if (t < SLEIGH_MS) return false;
  } else if (move == Move::NEW_YEAR) {
    drawNewYear(t, countdown, newYear(localNow()), shown.rows[0].car, shown.n ? shown.rows[0].line : "");
    if (t < countdown + FIREWORKS_MS) return false;
    onScreen = false;  // paint everything again
  } else if (move == Move::CAR) {
    drawCarScene(shown, carRow, min(t, SCENE_MS), started, guest);
    if (t < SCENE_MS) return false;
    removeRow(carRow);
  } else {
    if (t < SLIDE_MS) {
      const float left = 1 - float(t) / SLIDE_MS, e = left * left * left;  // fast, then gently to a stop
      const int x = destX(shown);
      int y[SHOWN];
      for (int i = 0; i < shown.n; i++) y[i] = i * ROW_H + int((fromY[i] - i * ROW_H) * e);
      drawRows(shown, y, x + int((fromX - x) * e));
      return false;
    }
    drawBoard(shown);
  }
  move = Move::NONE;
  return true;
}
