#include "guests.h"

static bool isEaster(const tm& t) {  // Sunday and Monday; Gauss, as corrected by Lichtenberg
  const int year = t.tm_year + 1900, month = t.tm_mon + 1;
  const int k = year / 100, m = 15 + (3 * k + 3) / 4 - (8 * k + 13) / 25, s = 2 - (3 * k + 3) / 4, a = year % 19;
  const int d = (19 * a + m) % 30, r = (d + a / 11) / 29, og = 21 + d - r;
  const int sunday = og + 7 - (og - (7 - (year + year / 4 + s) % 7)) % 7;  // as a day in March
  const int today = month == 3 ? t.tm_mday : month == 4 ? t.tm_mday + 31 : 0;
  return today == sunday || today == sunday + 1;
}

static uint32_t shuffle(uint32_t x) {
  x = (x ^ x >> 15) * 2246822519u;
  x = (x ^ x >> 13) * 3266489917u;
  return x ^ x >> 16;
}

Guest guestFor(uint32_t seed, const tm& t) {
  const int month = t.tm_mon + 1, day = t.tm_mday;
  const uint32_t n = shuffle(seed + 77);
  const Guest special = month == 12 && day >= 24 && day <= 26 ? SANTA : month == 10 && day == 31 ? GHOST : isEaster(t) ? BUNNY : PERSON;
  if (special != PERSON) return n % 2 ? special : PERSON;
  return n % 12 ? PERSON : Guest(CAT + n / 12 % 4);
}

const char* const* guestRows(Guest g, int frame) {
  // two steps to the left, then seen from behind
  static const char* const ROWS[GUESTS][3][8] = {
      {{" hh  ", " ss  ", " ccc ", "c cc ", "  cc ", "  pp ", " p  p", "p    "},
       {" hh  ", " ss  ", "  cc ", " ccc ", "  cc ", "  pp ", "  pp ", "  p  "},
       {" hh  ", " hh  ", "cccc ", "cccc ", " cc  ", " pp  ", " pp  ", " pp  "}},
      {{"     ", "     ", "    h", "h h h", "hhh h", "shhhh", " hchh", "h h h"},
       {"     ", "     ", "   h ", "h h h", "hhh h", "shhhh", " hchh", " hh h"},
       {"     ", "    h", " h hh", " hhhh", " hhh ", " hch ", " hhh ", " h h "}},
      {{"     ", "     ", " hh  ", "psh  ", " hh h", " hhhh", " hhh ", "  p p"},
       {"     ", " hh  ", "psh  ", " hh  ", " hh h", " hhhh", " hhh ", "  p  "},
       {"     ", " hh  ", " hh  ", " hh  ", "hhhh ", "hhhh ", " hh  ", " pp  "}},
      {{"     ", " hh  ", "psh  ", " chh ", "cchh ", "cchhh", " chh ", " p p "},
       {"     ", "  hh ", " psh ", " chh ", " cchh", "hcchh", "  chh", "  pp "},
       {"     ", " hh  ", " hh  ", "hhhh ", "hhhh ", "hhhh ", " hh  ", " pp  "}},
      {{"p  p ", " hh  ", "hhhh ", "shsh ", " hh  ", " cc  ", " cc  ", "h  h "},
       {"p  p ", " hh  ", "hhhh ", "shsh ", " hh  ", " cc  ", " cc  ", " hh  "},
       {"p  p ", " hh  ", "hhhh ", "hhhh ", " hh  ", "hcch ", " cc  ", " hh  "}},
      {{"     ", " hhh ", "hshsh", "hhhhh", "hhchh", "hhhhh", "hhhhh", "h h h"},
       {" hhh ", "hshsh", "hhhhh", "hhchh", "hhhhh", "hhhhh", " h h ", "     "},
       {" hhh ", "hhhhh", "hhhhh", "hhhhh", "hhhhh", "hhhhh", "hhhhh", "h h h"}},
      {{" h h ", " h h ", " hhh ", " shh ", "phhh ", "p hhc", " hhh ", "h  h "},
       {" h h ", " h h ", " hhh ", " shh ", "phhh ", "p hhc", " hhh ", " hh  "},
       {" h h ", " h h ", " hhh ", " hhh ", " hhh ", " hch ", " hhh ", " h h "}},
      {{" hhc ", " ccc ", " ss  ", "ccch ", " hhpp", " hhpp", " ccpp", "p  p "},
       {" hhc ", " ccc ", " ss  ", "ccch ", " hhpp", " hhpp", " ccpp", " pp  "},
       {" hh  ", " ccc ", " hhh ", "hpph ", "hppp ", " ppp ", " ccc ", " p p "}}};
  return ROWS[g < GUESTS ? g : PERSON][frame < 0 || frame > 2 ? 0 : frame];
}

uint32_t guestColor(Guest g, char part) {
  static const uint32_t COLORS[GUESTS][4] = {{},  // h, s, c, p; ordinary people are mixed in inkColor() in vehicles.cpp
                                             {0xF08A24, 0x3A2A1A, 0xFFD9A0, 0x000000},
                                             {0xF6C700, 0x2B2B2B, 0xF6C700, 0xE8641B},
                                             {0x3E4B63, 0x9FE3FF, 0xDDE6EE, 0xF39A1E},
                                             {0x4FB84A, 0x101A12, 0x7E57C2, 0xE5484D},
                                             {0xAEBBD6, 0x20263A, 0x5A6484, 0x000000},
                                             {0xA9805A, 0x2B1B12, 0xF3EDE4, 0xE5484D},
                                             {0xD8202A, 0xF1C9A5, 0xD5DEE8, 0x7A5230}};
  const int i = part == 'h' ? 0 : part == 's' ? 1 : part == 'c' ? 2 : 3;
  return COLORS[g < GUESTS ? g : PERSON][i];
}
