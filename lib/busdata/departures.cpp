#include "departures.h"
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <cstring>
#include <strings.h>

void copyStr(char* dst, const char* src, size_t size) {
  if (!size) return;
  size_t n = src ? strlen(src) : 0;
  if (n >= size) {
    n = size - 1;
    while (n > 0 && (static_cast<unsigned char>(src[n]) & 0xC0) == 0x80) n--;  // don't split a UTF-8 char
  }
  if (n) memcpy(dst, src, n);
  dst[n] = 0;
}

// days-from-civil (Howard Hinnant)
long localMinutes(int y, int m, int d, int hour, int minute) {
  y -= m <= 2;
  const long era = (y >= 0 ? y : y - 399) / 400;
  const long yoe = y - era * 400;
  const long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  const long days = era * 146097 + doe - 719468;
  return days * 1440 + hour * 60 + minute;
}

static int num(const char* s, int len) {
  int v = 0;
  for (int i = 0; i < len; i++) v = v * 10 + (s[i] - '0');
  return v;
}

long hafasMinutes(const char* date, const char* t) {
  int dayOff = 0;
  if (strlen(t) == 8) {
    dayOff = num(t, 2);
    t += 2;
  }
  return localMinutes(num(date, 4), num(date + 4, 2), num(date + 6, 2), num(t, 2), num(t + 2, 2)) +
         dayOff * 1440L;
}

// EFA calls the same line "S1" in its line list and "S 1" on departures, so spaces don't count
static bool sameLine(const char* a, const char* b, size_t bLen) {
  const char* bEnd = b + bLen;
  for (;; a++, b++) {
    while (*a == ' ') a++;
    while (b < bEnd && *b == ' ') b++;
    if (!*a || b == bEnd) return !*a && b == bEnd;
    if (*a != *b) return false;
  }
}

bool lineAllowed(const char* line, const char* csv) {
  if (!csv || !*csv) return true;
  for (const char* p = csv; *p;) {
    const char* e = strchr(p, ',');
    size_t tl = e ? size_t(e - p) : strlen(p);
    if (sameLine(line, p, tl)) return true;
    if (!e) break;
    p = e + 1;
  }
  return false;
}

void stationBoardFilter(JsonDocument& f) {
  f.clear();
  JsonObject r = f["svcResL"].add<JsonObject>();
  r["err"] = true;
  JsonObject res = r["res"].to<JsonObject>();
  res["common"]["prodL"].add<JsonObject>()["name"] = true;
  JsonObject j = res["jnyL"].add<JsonObject>();
  j["prodX"] = true;
  j["dirTxt"] = true;
  j["date"] = true;
  j["isCncl"] = true;
  j["stbStop"]["dTimeS"] = true;
  j["stbStop"]["dTimeR"] = true;
  j["stbStop"]["dCncl"] = true;
}

int parseStationBoard(JsonDocument& doc, const char* csv, Departure* out, int max) {
  JsonObject r = doc["svcResL"][0];
  const char* err = r["err"] | "";
  if (strcmp(err, "OK")) return -1;
  JsonArray prods = r["res"]["common"]["prodL"];
  int n = 0;
  for (JsonObject j : r["res"]["jnyL"].as<JsonArray>()) {
    if (n >= max) break;
    const char* date = j["date"] | "";
    const char* ts = j["stbStop"]["dTimeS"] | "";
    if (strlen(date) != 8 || (strlen(ts) != 6 && strlen(ts) != 8)) continue;
    const char* name = prods[j["prodX"] | -1]["name"] | "?";
    if (!strncmp(name, "Bus", 3)) {
      name += 3;
      while (*name == ' ') name++;
    }
    Departure& d = out[n];
    copyStr(d.line, name, sizeof d.line);
    if (!lineAllowed(d.line, csv)) continue;  // compare the stored value so web chips and filter agree
    n++;
    copyStr(d.dest, j["dirTxt"] | "", sizeof d.dest);
    d.planMin = hafasMinutes(date, ts);
    const char* tr = j["stbStop"]["dTimeR"] | "";
    d.realMin = (strlen(tr) == 6 || strlen(tr) == 8) ? hafasMinutes(date, tr) : -1;
    d.cancelled = (j["isCncl"] | false) || (j["stbStop"]["dCncl"] | false);
  }
  return n;
}

long effectiveMin(const Departure& d) { return d.realMin >= 0 ? d.realMin : d.planMin; }

int delayMin(const Departure& d) {
  return d.realMin >= 0 && d.realMin > d.planMin ? int(d.realMin - d.planMin) : 0;
}

void sortDepartures(Departure* d, int n) {
  std::stable_sort(d, d + n, [](const Departure& a, const Departure& b) { return effectiveMin(a) < effectiveMin(b); });
}

int addLine(char out[][LINE_LEN], int n, int max, const char* line) {
  if (!*line || n >= max) return n;
  for (int k = 0; k < n; k++)
    if (sameLine(out[k], line, strlen(line))) return n;
  copyStr(out[n], line, LINE_LEN);
  return n + 1;
}

void sortLines(char out[][LINE_LEN], int u) {
  auto less = [](const char* a, const char* b) {
    long na = strtol(a, nullptr, 10), nb = strtol(b, nullptr, 10);
    return na != nb ? na < nb : strcmp(a, b) < 0;
  };
  for (int i = 1; i < u; i++)  // insertion sort: char[8] rows aren't std::sort-able
    for (int k = i; k > 0 && less(out[k], out[k - 1]); k--) {
      char t[LINE_LEN];
      memcpy(t, out[k], LINE_LEN);
      memcpy(out[k], out[k - 1], LINE_LEN);
      memcpy(out[k - 1], t, LINE_LEN);
    }
}

int uniqueLines(const Departure* d, int n, char out[][LINE_LEN], int max) {
  int u = 0;
  for (int i = 0; i < n; i++) u = addLine(out, u, max, d[i].line);
  sortLines(out, u);
  return u;
}

int mergeDepartures(const Departure* const* lists, const int* counts, int nLists, Departure* out, int max) {
  int n = 0;
  for (int l = 0; l < nLists; l++)
    for (int i = 0; i < counts[l]; i++) {
      // keep the max earliest: append while room, else replace the latest if this one is earlier
      if (n < max) {
        out[n++] = lists[l][i];
      } else {
        int latest = 0;
        for (int k = 1; k < n; k++)
          if (effectiveMin(out[k]) > effectiveMin(out[latest])) latest = k;
        if (n && effectiveMin(lists[l][i]) < effectiveMin(out[latest])) out[latest] = lists[l][i];
      }
    }
  sortDepartures(out, n);
  return n;
}

static bool wordByte(unsigned char c) { return isalnum(c) || c >= 0x80; }  // UTF-8 letters like ü count as word

void hideWords(char* s, const char* csv) {
  if (!s || !csv || !*csv) return;
  char out[64], tmp[64];
  copyStr(out, s, sizeof out);
  copyStr(tmp, csv, sizeof tmp);
  for (char* w = strtok(tmp, ","); w; w = strtok(nullptr, ",")) {
    while (*w == ' ') w++;
    size_t n = strlen(w);
    while (n && w[n - 1] == ' ') w[--n] = 0;
    if (!n) continue;
    for (char* p = out; *p;) {
      bool hit = !strncasecmp(p, w, n) && (p == out || !wordByte(p[-1])) && !wordByte(p[n]);
      if (hit) memmove(p, p + n, strlen(p + n) + 1);
      else p++;
    }
  }
  // tidy up: no leading/trailing separators, single spaces
  char clean[64];
  size_t k = 0;
  for (const char* p = out; *p; p++) {
    if (*p == ' ' && (k == 0 || clean[k - 1] == ' ')) continue;
    if ((*p == ',' || *p == '-') && k == 0) continue;
    clean[k++] = *p;
  }
  while (k && (clean[k - 1] == ' ' || clean[k - 1] == ',' || clean[k - 1] == '-')) k--;
  clean[k] = 0;
  if (k) copyStr(s, clean, strlen(s) + 1);
}
