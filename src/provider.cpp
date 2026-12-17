#include "provider.h"
#include <time.h>
#include "efa_client.h"
#include "hafas.h"

long utcOffsetMinutes() {
  time_t t = time(nullptr);
  struct tm l, g;
  localtime_r(&t, &l);
  gmtime_r(&t, &g);
  return localMinutes(l.tm_year + 1900, l.tm_mon + 1, l.tm_mday, l.tm_hour, l.tm_min) -
         localMinutes(g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour, g.tm_min);
}

int providerBoard(const Provider& p, const char* lid, const char* csv, Departure* out, int max) {
  switch (p.protocol) {
    case Protocol::HAFAS: return hafasStationBoard(p, lid, csv, out, max);
    case Protocol::EFA: return efaBoard(p.endpoint, lid, csv, utcOffsetMinutes(), out, max);
  }
  return -1;
}

int providerLines(const Provider& p, const char* lid, char out[][LINE_LEN], int max) {
  constexpr int AHEAD = 100;  // look far ahead, so rarer lines can be ticked too
  static Departure deps[AHEAD];
  int n = providerBoard(p, lid, "", deps, AHEAD);
  if (n < 0) return -1;
  n = uniqueLines(deps, n, out, max);
  // EFA also knows the stop's complete line list, but that misses some trains: combine both
  return p.protocol == Protocol::EFA ? efaLines(p.endpoint, lid, out, n, max) : n;
}

int providerSearch(const Provider& p, const char* query, JsonDocument& result) {
  switch (p.protocol) {
    case Protocol::HAFAS: return hafasSearch(p, query, result);
    case Protocol::EFA: return efaSearch(p.endpoint, query, result);
  }
  return -1;
}
