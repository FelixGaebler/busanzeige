#include "seasons.h"

static bool on(const tm& t, int month, int from, int to) { return t.tm_mon + 1 == month && t.tm_mday >= from && t.tm_mday <= to; }

Show showAt(const tm& t) {
  if (secondsToMidnight(t)) return Show::NEW_YEAR;
  if (t.tm_min || t.tm_sec >= 20) return Show::NONE;
  return on(t, 12, 24, 26) ? Show::SLEIGH : on(t, 1, 1, 1) ? Show::NEW_YEAR : Show::NONE;
}

Show showFor(const tm& t) { return on(t, 12, 1, 26) ? Show::SLEIGH : Show::NEW_YEAR; }

int secondsToMidnight(const tm& t) {
  return on(t, 12, 31, 31) && t.tm_hour == 23 && t.tm_min == 59 && t.tm_sec >= 50 ? 60 - t.tm_sec : 0;
}

int newYear(const tm& t) { return on(t, 12, 31, 31) ? t.tm_year + 1901 : on(t, 1, 1, 6) ? t.tm_year + 1900 : 0; }

bool isSnowy(const tm& t) { return on(t, 12, 23, 31) || on(t, 1, 1, 11); }
