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
    case Protocol::HAFAS: return hafasStationBoard(p.endpoint, lid, csv, out, max);
    case Protocol::EFA: return efaBoard(p.endpoint, lid, csv, utcOffsetMinutes(), out, max);
  }
  return -1;
}

int providerSearch(const Provider& p, const char* query, JsonDocument& result) {
  switch (p.protocol) {
    case Protocol::HAFAS: return hafasSearch(p.endpoint, query, result);
    case Protocol::EFA: return efaSearch(p.endpoint, query, result);
  }
  return -1;
}
