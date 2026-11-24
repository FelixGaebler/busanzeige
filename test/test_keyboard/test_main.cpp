#include <unity.h>
#include <initializer_list>
#include "keyboard_layout.h"

void setUp() {}
void tearDown() {}

static int center(KbPage p, int row, int col, int& x) {
  int n;
  const Key* k = keyRow(p, row, n);
  x = 0;
  for (int i = 0; i < col; i++) x += k[i].w;
  x += k[col].w / 2;
  return KB_TOP + row * KB_ROW_H + KB_ROW_H / 2;
}

void test_lower_q() { TEST_ASSERT_EQUAL('q', keyAt(KbPage::LOWER, 16, 100)); }
void test_upper_Q() { TEST_ASSERT_EQUAL('Q', keyAt(KbPage::UPPER, 16, 100)); }
void test_qwertz_z() {
  int x, y = center(KbPage::LOWER, 0, 5, x);
  TEST_ASSERT_EQUAL('z', keyAt(KbPage::LOWER, x, y));
}
void test_symbols_digit() { TEST_ASSERT_EQUAL('1', keyAt(KbPage::SYMBOLS, 16, 100)); }
void test_special() {
  int found = 0;
  for (KbPage p : {KbPage::LOWER, KbPage::UPPER, KbPage::SYMBOLS, KbPage::SYMBOLS2})
    for (int r = 0; r < KB_ROWS; r++) {
      int n;
      keyRow(p, r, n);
      for (int c = 0; c < n; c++) {
        int x, y = center(p, r, c, x);
        int k = keyAt(p, x, y);
        if (k == KEY_SHIFT || k == KEY_PAGE || k == KEY_BACKSPACE || k == KEY_CANCEL || k == KEY_OK) found++;
      }
    }
  TEST_ASSERT_EQUAL(4 * 5, found);  // each page has all five special keys
}
void test_outside() { TEST_ASSERT_EQUAL(KEY_NONE, keyAt(KbPage::LOWER, 5, 20)); }
void test_rowsFillWidth() {
  for (KbPage p : {KbPage::LOWER, KbPage::UPPER, KbPage::SYMBOLS, KbPage::SYMBOLS2})
    for (int r = 0; r < KB_ROWS; r++) {
      int n, sum = 0;
      const Key* k = keyRow(p, r, n);
      for (int c = 0; c < n; c++) sum += k[c].w;
      TEST_ASSERT_EQUAL(320, sum);
    }
}
void test_allPrintable() {
  for (KbPage p : {KbPage::LOWER, KbPage::UPPER, KbPage::SYMBOLS, KbPage::SYMBOLS2})
    for (int r = 0; r < KB_ROWS; r++) {
      int n;
      keyRow(p, r, n);
      for (int c = 0; c < n; c++) {
        int x, y = center(p, r, c, x);
        int k = keyAt(p, x, y);
        TEST_ASSERT_TRUE((k >= 32 && k <= 126) || (k <= -1 && k >= -5));
      }
    }
}
void test_passwordSymbolsReachable() {
  const char* need = "0123456789!@#$%&*-_+=?.,:;/()'\"<>[]{}~^|\\ ";
  for (const char* c = need; *c; c++) {
    bool ok = false;
    for (KbPage p : {KbPage::SYMBOLS, KbPage::SYMBOLS2, KbPage::LOWER})
      for (int r = 0; r < KB_ROWS && !ok; r++) {
        int n;
        const Key* k = keyRow(p, r, n);
        for (int i = 0; i < n; i++) ok |= k[i].code == *c;
      }
    TEST_ASSERT_TRUE_MESSAGE(ok, c);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_lower_q);
  RUN_TEST(test_upper_Q);
  RUN_TEST(test_qwertz_z);
  RUN_TEST(test_symbols_digit);
  RUN_TEST(test_special);
  RUN_TEST(test_outside);
  RUN_TEST(test_rowsFillWidth);
  RUN_TEST(test_allPrintable);
  RUN_TEST(test_passwordSymbolsReachable);
  return UNITY_END();
}
