#include <unity.h>
#include <cstdio>
#include "seasons.h"

void setUp() {}
void tearDown() {}

static tm at(int y, int mo, int d, int h = 12, int mi = 0, int s = 0) {
  tm t{};
  t.tm_year = y - 1900, t.tm_mon = mo - 1, t.tm_mday = d, t.tm_hour = h, t.tm_min = mi, t.tm_sec = s;
  return t;
}
static void same(Show want, const tm& t) {
  char where[40];
  strftime(where, sizeof where, "%Y-%m-%d %H:%M:%S", &t);
  TEST_ASSERT_EQUAL_MESSAGE(int(want), int(showAt(t)), where);
}

void test_when_it_starts() {
  for (int day = 24; day <= 26; day++) same(Show::SLEIGH, at(2026, 12, day, 0)), same(Show::SLEIGH, at(2026, 12, day, 23, 0, 19));
  same(Show::NONE, at(2026, 12, 23, 23)), same(Show::NONE, at(2026, 12, 27, 0));
  same(Show::NONE, at(2026, 12, 25, 12, 0, 20)), same(Show::NONE, at(2026, 12, 25, 12, 1));
  same(Show::NONE, at(2026, 11, 24)), same(Show::NONE, at(2026, 7, 1));
  same(Show::NONE, at(2026, 12, 31, 23, 59, 49)), same(Show::NEW_YEAR, at(2026, 12, 31, 23, 59, 50)), same(Show::NEW_YEAR, at(2026, 12, 31, 23, 59, 59));
  same(Show::NONE, at(2026, 12, 31, 22, 59, 55)), same(Show::NONE, at(2026, 12, 31, 23));
  same(Show::NEW_YEAR, at(2027, 1, 1, 0)), same(Show::NEW_YEAR, at(2027, 1, 1, 17, 0, 5)), same(Show::NONE, at(2027, 1, 2, 0));
}

void test_countdown_and_greeting() {
  TEST_ASSERT_EQUAL(10, secondsToMidnight(at(2026, 12, 31, 23, 59, 50)));
  TEST_ASSERT_EQUAL(1, secondsToMidnight(at(2026, 12, 31, 23, 59, 59)));
  TEST_ASSERT_EQUAL(0, secondsToMidnight(at(2026, 12, 31, 23, 59, 49)));
  TEST_ASSERT_EQUAL(0, secondsToMidnight(at(2027, 1, 1, 0)));
  TEST_ASSERT_EQUAL(0, secondsToMidnight(at(2026, 12, 30, 23, 59, 55)));
  TEST_ASSERT_EQUAL(2027, newYear(at(2026, 12, 31, 23, 59, 55)));  // the same one before and after midnight
  TEST_ASSERT_EQUAL(2027, newYear(at(2027, 1, 1, 0)));
  TEST_ASSERT_EQUAL(2027, newYear(at(2027, 1, 6)));
  TEST_ASSERT_EQUAL(0, newYear(at(2027, 1, 7)));
  TEST_ASSERT_EQUAL(0, newYear(at(2026, 12, 30)));
}

void test_secret_sign_fits_the_season() {
  TEST_ASSERT_EQUAL(int(Show::SLEIGH), int(showFor(at(2026, 12, 1))));
  TEST_ASSERT_EQUAL(int(Show::SLEIGH), int(showFor(at(2026, 12, 26))));
  TEST_ASSERT_EQUAL(int(Show::NEW_YEAR), int(showFor(at(2026, 12, 27))));
  TEST_ASSERT_EQUAL(int(Show::NEW_YEAR), int(showFor(at(2026, 7, 14))));
}

void test_snow() {
  for (int day = 23; day <= 31; day++) TEST_ASSERT_TRUE(isSnowy(at(2026, 12, day)));
  for (int day = 1; day <= 11; day++) TEST_ASSERT_TRUE(isSnowy(at(2027, 1, day)));
  TEST_ASSERT_TRUE(isSnowy(at(2026, 12, 23, 0)));
  TEST_ASSERT_TRUE(isSnowy(at(2027, 1, 11, 23, 59, 59)));
  TEST_ASSERT_FALSE(isSnowy(at(2026, 12, 22, 23, 59, 59)));
  TEST_ASSERT_FALSE(isSnowy(at(2027, 1, 12, 0)));
  TEST_ASSERT_FALSE(isSnowy(at(2027, 2, 5)));
  TEST_ASSERT_FALSE(isSnowy(at(2026, 11, 25)));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_when_it_starts);
  RUN_TEST(test_countdown_and_greeting);
  RUN_TEST(test_secret_sign_fits_the_season);
  RUN_TEST(test_snow);
  return UNITY_END();
}
