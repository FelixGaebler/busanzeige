#pragma once

// On-screen keyboard occupying y KB_TOP..239, KB_ROWS rows, full 320 px width.
constexpr int KB_TOP = 80, KB_ROW_H = 40, KB_ROWS = 4;

enum class KbPage { LOWER, UPPER, SYMBOLS, SYMBOLS2 };
enum : int { KEY_NONE = 0, KEY_SHIFT = -1, KEY_PAGE = -2, KEY_BACKSPACE = -3, KEY_CANCEL = -4, KEY_OK = -5 };

struct Key {
  const char* label;
  int code;  // printable ASCII or KEY_*
  int w;     // px
};

const Key* keyRow(KbPage page, int row, int& count);
int keyAt(KbPage page, int x, int y);  // char, KEY_* or KEY_NONE
